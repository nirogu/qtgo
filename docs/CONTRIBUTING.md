# Contributing to QtGo

Bug reports, documentation improvements and code changes are welcome.
Please follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Report a bug

For security vulnerabilities, follow the [security policy](SECURITY.md)
and keep the details private.

For other bugs, search existing issues first. If you open a new issue,
describe what you expected, what happened and how to reproduce it.
Include your operating system and QtGo version or commit.

For a game bug, include the board size, rules or variant, and whether
you played against the computer or another person. A short sequence of
moves that reproduces the problem is especially helpful.

## Build and test

Follow the [local build instructions](../README.md#build-and-run-locally).
Make sure `gnugo` is on your `PATH` for the integration tests.

Run these commands from the project root.

| Command | What it checks |
| --- | --- |
| `make check` | Game logic and settings |
| `make check-integration` | Go gameplay with GNU Go |
| `make check-widgets` | Qt widgets using the offscreen platform |
| `make check-all` | The application build and all three test suites |

## Reproduce CI locally

CI checks formatting and runs `make lint` with Clang-Tidy warnings treated
as errors. It runs all three test suites with GCC, Clang and a GCC build
using AddressSanitizer and UndefinedBehaviorSanitizer.

Run `make clean` before switching compilers or flags because Make does
not track those changes. To reproduce the sanitizer job, run

```sh
make clean
make -j2 WERROR=0 CXX=g++ check-all \
  CXXFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
```

### Packaging

Run `bash .github/scripts/check-package.sh` from the repository root with
GNU tar, GNU Go, AppStream, desktop-file-utils, rsvg-convert and groff
installed. The script regenerates `arch/qtgo.tar`, verifies the checksum
in `arch/PKGBUILD` and builds and tests the extracted sources. It installs
into a temporary directory, validates the installed files and checks that
uninstall removes them.

If packaged files changed, follow the [repackaging instructions](../README.md#repackage-local-changes)
and commit the refreshed checksum with your changes.

## Submit a pull request

- Keep the change focused. Follow the existing C++ style in
  [`.clang-format`](../.clang-format). With clang-format installed, run
  `make format-check` to check formatting without editing files, or
  `make format` to reformat the application and tests in place.
- When changing behavior, add or update tests in [`tests/`](../tests/).
  Run `make check-all` before submitting code changes.
- Explain what changed, why and how you tested it. Link any related
  issue. For visible interface changes, a screenshot helps reviewers.

## Maintenance

Run `make lint` with clang-tidy installed to check the application and tests.
See the [release guide](RELEASING.md) for packaging and publication.
