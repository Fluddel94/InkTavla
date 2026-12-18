# Releasing

How a version of InkTavla is released. Every release follows the same
steps; the update button and the web installer rely on them (tag name,
file names), so they are not changed without a reason.

## Versions

- Versions follow [Semantic Versioning](https://semver.org/):
  `MAJOR.MINOR.PATCH`. While the version is `0.x`, new functions or changed
  settings raise MINOR (`0.2.0`), fixes only raise PATCH (`0.1.1`).
  `1.0.0` is a deliberate milestone.
- The version of the firmware is `kFirmwareVersion` in
  `lib/core/src/core/version.h`. Between releases it is the next MINOR
  version with `-dev` (after `0.2.0`: `0.3.0-dev`), so a development build
  never shows a version that was already released. The update button
  compares versions by Semantic Versioning: `0.3.0-dev` is newer than
  `0.2.0` and older than `0.3.0`.
- [CHANGELOG.md](../CHANGELOG.md) follows
  [Keep a Changelog](https://keepachangelog.com/) and is kept by hand.
  Entries describe what changed for users since the last release, under
  `## [Unreleased]` with `Added`, `Changed`, `Fixed`, `Removed`; steps in
  between that came and went are not listed.

## Steps

1. **Release commit.** In one commit and nothing else:
   - `version.h`: `kFirmwareVersion` set to `X.Y.Z` (no `-dev`).
   - `CHANGELOG.md`: `## [Unreleased]` becomes `## [X.Y.Z] - YYYY-MM-DD`
     (the planned day of publishing), with a new empty `## [Unreleased]`
     above it. Check the section for duplicates and order; a short
     introduction above the first heading is fine. This section becomes
     the text of the release.
   - Station list of the DB departures: if its date
     (`kStationListDate` in `lib/widgets/src/widgets/db/station_list.cpp`)
     is more than about six months old, decide whether to renew it first
     ([how](widgets/db.md#station-list)); not required for a release.
   - `python tools/png_strip.py --check` finds nothing (no personal
     metadata in images or 3D models of the repository; CI checks it too).
   - Commit message exactly: `chore(release): X.Y.Z`. Push it to `main`.
2. **Release workflow.** Actions → *Release* → *Run workflow* (branch
   `main`). The workflow (`.github/workflows/release.yml`):
   - stops if `version.h` still ends in `-dev`, if `CHANGELOG.md` has no
     section `## [X.Y.Z] - …`, or if the tag `vX.Y.Z` or a release of it
     exists already;
   - runs all checks, tests and the device build of the CI workflow for
     this commit;
   - attests where `firmware.bin` and `firmware-full.bin` come from (this
     workflow, this commit; [artifact attestations](https://docs.github.com/en/actions/concepts/security/artifact-attestations))
     and writes `SHA256SUMS`;
   - creates a **draft release** `vX.Y.Z` with the three files and the
     section of the version from `CHANGELOG.md` as its text. A version with
     a suffix (`X.Y.Z-rc.1`) becomes a pre-release.

   Firmware is never built on a computer for a release: a build embeds the
   paths of the build tools, which on a PC contain the user name
   (`C:/Users/<name>/.platformio/…`). The CI runner uses neutral paths.
3. **Publish.** Releases → the draft: check the text (images above the
   text go by the tag address, see below), then *Publish release*.
   - Publishing creates the tag `vX.Y.Z` on exactly the commit that was
     built, even if `main` moved on in between. Tags are never moved or
     deleted; a mistake is fixed with a new PATCH version. The update
     button only recognises tags of exactly this form and only offers the
     latest release.
   - Do not change the files of the release: the update button downloads
     `firmware.bin`, the web installer workflow takes `firmware-full.bin`
     and checks its attestation, so a file uploaded by hand stops it. See
     [Files of a build and of a release](../CONTRIBUTING.md#firmware-files-and-the-web-installer).
   - A draft that is not wanted is deleted (Releases → the draft →
     *Delete*); then the workflow can run again.
   - After publishing, the workflow "Web installer"
     (`.github/workflows/pages.yml`) runs by itself and publishes the
     installer with this version on GitHub Pages. It skips pre-releases,
     also when started by hand.
   - Images in the text: link them by the tag address
     (`https://raw.githubusercontent.com/<owner>/<repo>/vX.Y.Z/docs/images/…`);
     the address works once the tag exists.
   - Setting up Pages once: Settings → Pages → Source "GitHub Actions";
     then Settings → Environments → `github-pages` → "Deployment branches
     and tags" → add a rule of type *Tag* with the pattern `v*`. Without
     it the run fails with "Tag … is not allowed to deploy to
     github-pages"; after adding it, re-run the failed job.
4. **Next development version.** The first commit after the release
   that changes the firmware sets `kFirmwareVersion` to the next
   development version, normally `X.(Y+1).0-dev`.
