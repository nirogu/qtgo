# Releasing QtGo

## Prepare the release

1. Choose a numeric version in `MAJOR.MINOR` or `MAJOR.MINOR.PATCH` format.
   Use it without a leading `v` in the following files.
   - Set the project version in `CMakeLists.txt` for the About dialog.
   - Set `pkgver` in `arch/PKGBUILD` and reset `pkgrel` to 1.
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
7. Follow the [packaging instructions](CONTRIBUTING.md#packaging) to refresh
   the checksum, build the Arch package and run the packaging check.
   Commit the updated checksum with the release changes.
8. Merge into `main` and verify that CI passes for the release commit.
   The workflow rejects tags pointing outside the history of `main`.

## Publish

From a clean checkout of that commit, read the version from the Arch
package and confirm it matches the intended release.

```sh
version=$(sed -n 's/^pkgver=//p' arch/PKGBUILD)
printf 'Release tag: v%s\n' "$version"
```

Create and push the tag in the same shell.

```sh
git tag -a "v${version:?}" -m "QtGo $version" &&
  git push origin "refs/tags/v${version}"
```

Pushing the tag starts the [release workflow](../.github/workflows/release.yml).
It builds and tests QtGo, then publishes a GitHub release with the changelog
entry, a Linux x86-64 archive and a SHA-256 checksum. The archive contains
`qtgo`, `LICENSE` and `README.md`. If the workflow changes the build platform
or asset names, update the [README](../README.md) and release notes together.

Review the published notes and download both assets into the same directory.
In that directory, verify the archive with the same `version` variable.

```sh
sha256sum -c "qtgo-v${version:?}-linux-x86_64.tar.gz.sha256"
```

If publication failed before the release was created, run the Release
workflow manually with the existing tag.
