# Contributing to QtGo

Bug reports, documentation improvements and code changes are welcome.
Please follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Report a bug

[Report a bug](SUPPORT.md#still-need-help) or
[report a security vulnerability privately](SECURITY.md).

## Build and test

Install the [build dependencies](../README.md#build-from-source) and
the Qt offscreen platform plugin. From the project root, run

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Launch `./build/dev/qtgo` on Linux, `build/dev/qtgo.exe` on Windows or
`open build/dev/QtGo.app` on macOS. The development preset treats
compiler warnings as errors. To relax this, configure with
`cmake --preset dev -DQTGO_WARNINGS_AS_ERRORS=OFF`.

The integration suite requires [GNU Go](SUPPORT.md#why-is-go-disabled)
on your PATH during configuration and testing. If you install it later,
configure again to enable the suite. Add `-DQTGO_REQUIRE_GNUGO=ON`
at configuration time to require all three suites.

| Run one suite | What it checks |
| --- | --- |
| `ctest --preset dev -R unit` | [Gomoku, SGF, GTP and settings](../tests/unit.cpp) |
| `ctest --preset dev -R integration` | [Go gameplay](../tests/integration.cpp) |
| `ctest --preset dev -R widgets` | [Offscreen interface tests](../tests/widgets/) |

## Submit a pull request

- Explain the change, why it helps and how you tested it. Link related
  issues and include a screenshot for visible changes.
- For code changes, [build and test](#build-and-test) and run the
  [formatting and lint checks](#reproduce-ci-locally). Add or update
  [tests](../tests/) when behavior changes.
- For control changes, follow the [accessibility checklist](#accessibility-checklist)
  and update the [User Manual](MANUAL.md), [man page](qtgo.6) and [README](../README.md).
- For installation changes, run the [packaging check](#packaging).

## Accessibility checklist

- Try the affected task using only the keyboard. Check that focus is
  visible, each action is reachable and closing a dialog returns you
  to play.
- Provide a cue besides color for new game information. Describe tasks
  in words so players can follow them without seeing screenshots.
- Check [screen reader feedback](ACCESSIBILITY.md#follow-moves-with-a-screen-reader).
- In your pull request, describe what you tried, any assistive technology
  you used and any barriers or gaps in testing.

## Reproduce CI locally

Install clang-format and clang-tidy. CI treats clang-tidy warnings as errors.

```sh
cmake --build --preset dev --target format-check lint
```

Use the `format` target to apply [the project style](../.clang-format) in place.

To test with GCC, AddressSanitizer and UndefinedBehaviorSanitizer, run

```sh
cmake --preset sanitizers -DQTGO_REQUIRE_GNUGO=ON
cmake --build --preset sanitizers
ctest --preset sanitizers
```

To test with Clang in a separate build directory, run

```sh
cmake --preset dev -B build/clang -DCMAKE_CXX_COMPILER=clang++ -DQTGO_REQUIRE_GNUGO=ON
cmake --build build/clang
ctest --test-dir build/clang --output-on-failure
```

## Code coverage

Project-wide line, branch, function and region coverage must each reach
80%. Install matching versions of Clang, its profiling runtime and LLVM
(`llvm-profdata` and `llvm-cov`). With GNU Go on your PATH, run

```sh
cmake --preset coverage
cmake --build --preset coverage
```

Open `build/coverage/coverage.html` to inspect individual lines and
branches, or download the `coverage` artifact from GitHub Actions.

## Install or remove a local build

On Linux, after [building from source](../README.md#build-from-source), run
`cmake --install build/release --prefix "$HOME/.local"` to install
for your account. Launch `~/.local/bin/qtgo`.

Run `cmake --build --preset release --target uninstall` to remove the
most recent local installation. Keep the build directory until you
uninstall. Staging a package with `DESTDIR` clears that build's local
uninstall record. Use your package manager to remove packaged installations.

## Packaging

### Windows and macOS

Use a native x64 MSVC developer shell with Inno Setup 6+ on Windows
or an Apple Silicon Mac with Xcode on macOS 26. Packaging requires CMake
3.27+ and Ninja. The commands below download the official Qt desktop kit,
build GNU Go and collect license notices in `build/bundle`. Ordinary
development builds continue to use your installed Qt and GNU Go.

From the repository root in Bash, run the following. On macOS add
`-DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=26.0`
to the configure command.

```sh
mkdir -p build/bundle
(
  cd build/bundle &&
  cmake -P ../../packaging/Qt.cmake &&
  cmake -P ../../packaging/GnuGo.cmake &&
  cmake -P ../../packaging/QtNotices.cmake
)
export PATH="$PWD/build/bundle/qt/bin:$PATH"
cmake --preset release -DCMAKE_PREFIX_PATH="$PWD/build/bundle/qt" \
  -DQTGO_BUNDLE_DIR="$PWD/build/bundle"
cmake --build --preset release
cpack --config build/release/CPackConfig.cmake -B build/installers
```

Use an empty staging directory for `cmake --install build/release --prefix ...`.
The packaging step installs shared libraries and native sound plugins and
applies an ad hoc signature to the assembled Mac app. When updating Qt,
check the archive names in [Qt.cmake](../packaging/Qt.cmake) and update
the version and SHA-256 hashes for both kits and their sources in
[QtArchives.cmake](../packaging/QtArchives.cmake). Start with a clean
bundle directory and release build when changing kits.
GNU Go uses the Flatpak source pin. Its build recipe also adapts upstream
CMake and fixes an empty sort that can crash scoring under Clang.

### Linux

Run `bash .github/scripts/check-package.sh` from the repository root to
check installation, desktop metadata and removal. This requires AppStream,
desktop-file-utils, rsvg-convert and groff in addition to the build tools.

For a local DEB or RPM, [build the release preset](../README.md#build-from-source)
on the target distribution. Install `dpkg-dev` and `file` for DEB, or
`rpm-build` for RPM. Run
`cpack --config build/release/CPackConfig.cmake -G DEB -B build/packages`
or replace `DEB` with `RPM`.

On Arch with `base-devel` installed, run `bash .github/scripts/prepare-source.sh`
in a clean checkout, then `(cd dist && makepkg -Cfs)`. The recipe and checksum
come from the current commit.

Use the [release workflow](RELEASING.md#test-packages) to test all packages,
including Flatpak, without publishing.
