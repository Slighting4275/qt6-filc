# Contributing to Qt 6 on Fil-C

The entire port is in alpha. Expect bugs, including in configurations that have passed smoke tests. Start with the [shared desktop build guide](README.md#shared-qtbase-build) and check the [Qt module status](docs/qt-module-status.md) for tested configurations and current limits.

## Questions and alpha testing

Use [Q&A](https://github.com/Slighting4275/qt6-filc/discussions/categories/q-a) for build and usage questions. Share alpha testing results in [Show and tell](https://github.com/Slighting4275/qt6-filc/discussions/categories/show-and-tell), including what worked.

A good first contribution is to run the shared desktop smoke test on a Linux distribution you use. Follow the [shared build instructions](README.md#shared-qtbase-build), then run:

```bash
build/qt-filc build-smoke
build/desktop-smoke/qt-filc-smoke
```

Post the Qt port commit, Linux distribution and release, Fil-C version, display server, GPU or software renderer, and what passed or failed in Show and tell. If you can reproduce a failure, open a GitHub issue and link it from your test report.

## Report a bug

Use [GitHub Issues](https://github.com/Slighting4275/qt6-filc/issues) as the primary tracker. Search for an existing report before opening a [bug report](https://github.com/Slighting4275/qt6-filc/issues/new?template=bug_report.yml). If you already filed it on GitLab, link the existing report from the GitHub issue so the history stays easy to follow.

Include:

- The qt6-filc commit (`git rev-parse HEAD`) and the Fil-C version (`${FILC_ROOT:-/opt/fil}/bin/fil++ --version`). If you built Fil-C from source, include its commit and any local patches.
- The Linux distribution and release, and the build profile (for example, static QtBase or shared desktop), including any settings you changed.
- The expected and actual behavior, exact steps and commands to reproduce it, and relevant log excerpts. Remove secrets and private data before posting logs.
- For graphics issues, say whether you used X11 or Wayland and name the GPU or software renderer.

## Send a patch

1. Fork either the [GitHub repository](https://github.com/Slighting4275/qt6-filc) or the [GitLab repository](https://gitlab.com/exalted6165/qt6-filc). Create a topic branch from its current `main`.
2. Keep the change focused. Describe what changed, why, and which configurations it affects. Link the GitHub issue if there is one.
3. Push your branch to your fork, then open a [GitHub pull request](https://github.com/Slighting4275/qt6-filc/compare) or a [GitLab merge request](https://gitlab.com/exalted6165/qt6-filc/-/merge_requests/new) targeting `main`. Use one host for review. On GitLab, select the **Patch** description template.
4. List the exact test commands and the build profile you used. Say what passed, failed, or was skipped. If you ran no tests, explain why.
