# Releasing QtGo

## Prepare the release

1. Choose a numeric version in `MAJOR.MINOR` or `MAJOR.MINOR.PATCH` format.
   Use it without a leading `v` in the following files.
   - Set the project version in `CMakeLists.txt` for the app and packages.
   - Update the quoted version and release date in `CITATION.cff`.
   - Add the latest release first in the [AppStream metadata](../desktop/io.github.nirogu.qtgo.metainfo.xml).
   - Add a dated entry and comparison link to the [changelog](../CHANGELOG.md).
2. Review the changelog entry under `## [VERSION] - YYYY-MM-DD`. The release
   workflow uses its contents as the GitHub release notes and stops if the
   entry is missing or empty. Use absolute URLs for links in the entry.
3. Preview the release notes with `bash .github/scripts/check-release-metadata.sh vX.Y`,
   replacing `vX.Y` with the intended tag. This checks the working tree before
   the tag exists. Fix any reported discrepancies before tagging.
4. Compare the [screenshots](screenshots/) with the current interface.
   Refresh outdated images before building and point the corresponding
   AppStream image URLs at the new tag.
5. [Build and test](CONTRIBUTING.md#build-and-test) with
   `-DQTGO_REQUIRE_GNUGO=ON`. Run the [formatting and lint checks](CONTRIBUTING.md#reproduce-ci-locally)
   and `appstreamcli validate --no-net desktop/*.metainfo.xml`.
6. Open the offline manual with `F1` in the rebuilt app. Check its
   topics, search results and embedded screenshots. Preview the terminal
   manual with `man -l docs/qtgo.6`.
7. Merge into `main` and verify that CI passes for the release commit.

## Test packages

In **Actions -> Release -> Run workflow**, select the branch and leave
the tag blank. This builds and tests the packages without publishing.
Download the artifacts from the run to inspect them. Check that the
[Windows and macOS](../README.md#windows-and-macos) and
[Linux](../README.md#install-on-linux-x86-64) instructions match
the package names and target distributions.

## Publish

From a clean checkout of the release commit on `main`, replace `X.Y` with
the version in `CMakeLists.txt` and run the following commands.

```sh
version=X.Y
git tag -a "v${version:?}" -m "QtGo $version" &&
  git push origin "refs/tags/v${version}"
```

The [release workflow](../.github/workflows/release.yml) checks the tag,
runs CI and tests each package before publishing the seven installers and
`SHA256SUMS`. Download those eight files into one directory and run
`sha256sum -c SHA256SUMS`.

Keep the linked GNU Go and Qt source archives and corresponding build
recipes available for as long as the packages are offered. If an upstream
link moves, update the release notes or host the exact sources alongside
the binaries.

If publication failed before the release was created, run **Release**
manually with the existing tag.
