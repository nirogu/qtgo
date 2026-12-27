# Releasing QtGo

## Prepare the release

1. Choose a version such as `1.2` or `1.2.1`. Use the same version without
   a leading `v` in the following files.
   - Set `pkgver` in `arch/PKGBUILD` and reset `pkgrel` to 1.
   - Update the quoted version and release date in `CITATION.cff`.
   - Add the latest release first in the [AppStream metadata](../desktop/io.github.nirogu.qtgo.metainfo.xml).
   - Add a dated entry and comparison link to the [changelog](../CHANGELOG.md).
2. Review merged pull request labels. GitHub groups generated notes by
   `enhancement`, `bug`, `dependencies` and `documentation`. Unmatched pull
   requests appear under Other changes.
3. From the repository root, run the checks below. Install GNU Go,
   clang-format, clang-tidy, AppStream and the Arch packaging tools including
   `pacman-contrib` first.

```sh
make format-check
make check-all
make lint
appstreamcli validate --no-net desktop/*.metainfo.xml
make dist
(cd arch && updpkgsums && makepkg -Ccf)
```

Review the updated checksum and commit it with the release changes.
Merge into `main` and verify that CI passes for the release commit.

## Publish

From a clean checkout of that commit, replace the example version and run

```sh
git tag -a v1.2 -m "QtGo 1.2"
git push origin v1.2
```

Pushing the tag starts the [release workflow](../.github/workflows/release.yml).
It builds and tests QtGo, then publishes a GitHub release with generated
notes, a Linux x86-64 archive and a SHA-256 checksum.

Review the published notes and download both assets into the same directory.
Run `sha256sum -c qtgo-v1.2-linux-x86_64.tar.gz.sha256` with the actual version.
If publication failed before the release was created, run the Release
workflow manually with the existing tag.
