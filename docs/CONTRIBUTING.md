# Contributing to QtGo

Bug reports, documentation improvements and code changes are welcome.
Please follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Report a bug

For security vulnerabilities, follow the [security policy](SECURITY.md)
and keep the details private.

See [Getting help](SUPPORT.md#still-need-help) for the issue tracker
and what to include in a bug report.

## Build and test

Follow the [instructions for building from source](../README.md#build-from-source).
Only the integration suite needs [GNU Go on your PATH](SUPPORT.md#why-is-go-disabled).
Without it, run `make check check-widgets`.

Run these commands from the project root.

| Command | What it checks |
| --- | --- |
| `make check` | [Game logic and settings](../tests/tests.cpp) |
| `make check-integration` | [Go gameplay with GNU Go](../tests/integration.cpp) |
| `make check-widgets` | [Qt widgets](../tests/widgets.cpp) using the offscreen platform |
| `make check-all` | The application build and all three test suites |

## Reproduce CI locally

Run `make format-check` with clang-format and `make lint` with clang-tidy.
CI treats clang-tidy warnings as errors. It runs all three test suites
with GCC, Clang and a GCC build
using AddressSanitizer and UndefinedBehaviorSanitizer.

Run `make clean` before switching compilers or flags because Make does
not track those changes. To reproduce the sanitizer job, run

```sh
make clean
make -j2 WERROR=0 CXX=g++ check-all \
  CXXFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
```

## Packaging

If you edit a file included by the [Makefile](../Makefile) in
`make dist`, regenerate the archive and refresh the checksum before
running the packaging check. This includes edits to `docs/qtgo.6`.
Markdown and screenshots are outside the archive.

On Arch Linux, use GNU tar and `updpkgsums` from `pacman-contrib`.

```sh
make dist
(cd arch && updpkgsums && makepkg -Ccf)
```

Review and commit the updated `arch/PKGBUILD` with your changes.

Run `bash .github/scripts/check-package.sh` from the repository root with
GNU tar, GNU Go, AppStream, desktop-file-utils, rsvg-convert and groff
installed. The script regenerates `arch/qtgo.tar`, verifies the checksum
in `arch/PKGBUILD` and builds and tests the extracted sources. It installs
into a temporary directory, validates the installed files and checks that
uninstall removes them.

## Cleanup

`make clean` removes the application and test executables.
`make distclean` also removes the distribution archive, local QtGo
packages and source packages, and the `arch/src` and `arch/pkg` build
directories. It keeps `arch/PKGBUILD`.

## Submit a pull request

- Keep the change focused. Follow the existing C++ style in
  [`.clang-format`](../.clang-format). With clang-format installed, run
  `make format-check` to check formatting without editing files, or
  `make format` to reformat the application and tests in place.
- When changing behavior, add or update tests in [`tests/`](../tests/).
  Run `make check-all` before submitting code changes.
- Explain what changed, why and how you tested it. Link any related
  issue. For visible interface changes, a screenshot helps reviewers.

For changes to controls, follow the [accessibility checklist](ACCESSIBILITY.md#contributor-expectations)
and update the [manual](qtgo.6) alongside the README.

See the [release guide](RELEASING.md) for packaging and publication.
