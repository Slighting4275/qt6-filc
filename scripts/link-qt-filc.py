"""Keep Qt plugin metadata readable without loading the Fil-C plugin."""

import mmap
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def plugin_payload(data):
    if data[:6] != b"\x7fELF\x02\x01":
        return None
    if data.find(b".note.qt.metadata\0") >= 0 or data.find(b".qtmetadata\0") >= 0:
        return None

    name = b"qt-project!\0"
    note_header = struct.Struct("<III")
    index = data.find(name)
    while index != -1:
        header = index - note_header.size
        if header >= 0 and header % 8 == 0:
            name_size, size, kind = note_header.unpack_from(data, header)
            start = index + len(name)
            if (name_size == len(name) and kind == 0x74510001 and
                    6 <= size <= len(data) - start and data[start:start + 2] == b"\x01\x06"):
                return data[start:start + size]
        index = data.find(name, index + len(name))
    return None


def restore_metadata(path):
    # Fil-C keeps the metadata payload in its global object but drops the Qt
    # ELF note section. Qt 6 also accepts the original read-only metadata
    # section, so restore that section from the existing bytes.
    with path.open("rb") as binary, mmap.mmap(binary.fileno(), 0, access=mmap.ACCESS_READ) as data:
        payload = plugin_payload(data)
    if payload is None:
        return

    with tempfile.TemporaryDirectory(prefix="filc-qtmetadata.") as scratch:
        section = Path(scratch) / "metadata"
        section.write_bytes(b"QTMETADATA !" + payload)
        subprocess.run(
            ["objcopy", "--add-section", f".qtmetadata={section}",
             "--set-section-flags", ".qtmetadata=readonly,contents", str(path)],
            check=True,
        )


def main(command):
    result = subprocess.run(command)
    if result.returncode:
        return result.returncode
    if "-o" in command:
        output = Path(command[command.index("-o") + 1])
        if output.suffix == ".so":
            restore_metadata(output)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
