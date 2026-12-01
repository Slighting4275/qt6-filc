#!/usr/bin/env python3
"""Link the V8 external-reference probe without the generated snapshot."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import resource
import shlex
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--unoptimized", action="store_true",
                        help="Compile probe sources at -O0")
    parser.add_argument("gn_output", type=Path, help="Configured x64 Fil-C GN output")
    parser.add_argument("v8_source", type=Path, help="V8 source used by the GN build")
    args = parser.parse_args()
    gn_output = args.gn_output.resolve()
    source = args.v8_source.resolve()
    test_dir = Path(__file__).resolve().parent
    filc_root = Path(os.environ.get("FILC_ROOT", "/opt/fil"))
    assembler = os.environ.get("FILC_SARCASM", filc_root / "bin/sarcasm")

    objects = Path("obj/v8/v8_base_without_compiler")
    jumbo = sorted((gn_output / "gen/v8").glob("v8_base_without_compiler_jumbo_*.cc"))
    stem = jumbo[0].stem if jumbo else "external-reference"
    command = subprocess.check_output(
        ["ninja", "-t", "commands", "-s", objects / f"{stem}.o"],
        cwd=gn_output, text=True,
    )
    flags = shlex.split(command)
    flags.remove("-MD")
    depfile = flags.index("-MF")
    del flags[depfile:depfile + 2]
    if args.unoptimized:
        flags.append("-O0")

    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    with tempfile.TemporaryDirectory(
        prefix="v8-external-reference-", dir=gn_output,
    ) as scratch:
        out = Path(scratch)

        def compile_unit(unit):
            obj = out / unit.with_suffix(".o").name
            compile_flags = flags.copy()
            compile_flags[compile_flags.index("-c") + 1] = unit
            compile_flags[compile_flags.index("-o") + 1] = obj
            if unit.parent == test_dir:
                # Exercise the private table initializers in isolation.
                compile_flags.append("-fno-access-control")
            subprocess.run(
                [*compile_flags, "-ffunction-sections", "-fdata-sections"],
                cwd=gn_output, check=True,
            )
            return obj

        with ThreadPoolExecutor(max_workers=3) as executor:
            compiled = list(executor.map(compile_unit, (
                source / "src/codegen/external-reference.cc",
                source / "src/codegen/external-reference-table.cc",
                source / "src/interpreter/bytecodes.cc",
                source / "src/runtime/runtime.cc",
                test_dir / "fixture.cc",
                test_dir / "accessors.cc",
                test_dir / "bytecode-sizes.cc",
            )))
        subprocess.run(
            [assembler, "--x86_64", test_dir / "call.s", "-o", out / "call.o"],
            check=True,
        )
        executable = out / "fixture"
        subprocess.run([
            filc_root / "bin/fil++", "-Wl,--gc-sections", *compiled, out / "call.o",
            gn_output / "obj/v8/libv8_libbase.a", "-pthread", "-ldl", "-lrt",
            "-o", executable,
        ], check=True)
        result = subprocess.run([executable])
        return result.returncode if result.returncode >= 0 else 128 - result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
