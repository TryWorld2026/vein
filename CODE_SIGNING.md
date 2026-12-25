# Code signing policy

Free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

## Project and signing scope

- **Project:** Vein (盘脉), a Windows 10/11 x64 disk space visualizer and cleanup tool.
- **Repository:** <https://github.com/TryWorld2026/vein>
- **License:** MIT (`LICENSE`). Third-party MIT components and notices are listed in `THIRD_PARTY_NOTICES.md`.
- **Artifacts to be signed:** `vein.exe` and `Vein-Setup-<version>.exe` (Inno Setup installer), built from source in this repository on GitHub-hosted runners by `.github/workflows/ci.yml`.
- **Metadata:** PE `ProductName` is `Vein`; `FileVersion` and `ProductVersion` match the release version. `installer/stamp-version.ps1` writes the version resource during the build.
- **Provenance:** releases are built from the source, build scripts, and CI configuration in this repository. No prebuilt or proprietary binaries are included. Release assets include `SHA256SUMS.txt`.
- **Current status:** v0.1.7 and earlier releases are unsigned. Signing will be enabled after the SignPath Foundation application is approved; once enabled, each signed release will be built by CI and approved by the Approver below.

## Upstream provenance

Vein is an independent Windows repository that creates a Windows port of the MIT-licensed [Leech](https://github.com/cyriltovena/leech) and uses the MIT-licensed [Blood](https://github.com/anomalyco/blood) toolchain and vendored `pkg/ui` platform layer. All source code used to build the signed artifacts is present in this repository; copyright and license notices for Leech and Blood are preserved in `LICENSE` and `THIRD_PARTY_NOTICES.md`.

## Team roles

This is currently a single-maintainer project:

- **Authors** (trusted to modify source without additional review): [@TryWorld2026](https://github.com/TryWorld2026)
- **Reviewers** (review every pull request from non-committers before merge): [@TryWorld2026](https://github.com/TryWorld2026)
- **Approvers** (approve every signing request): [@TryWorld2026](https://github.com/TryWorld2026)

MFA is enabled for both the GitHub account and the SignPath account before any signing request is approved. If additional maintainers join, this section will be updated before they participate in signing.

## Privacy policy

This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.

- Vein has no telemetry, analytics, accounts, ads, or automatic update check. It does not collect or transmit personal data.
- The only optional networked feature is the Git worktree online check: when the user explicitly triggers it and `git`/`gh` are available, Vein may invoke the local `gh` CLI to query GitHub repository and pull-request status. If the user does not trigger it, no network request is made. Credentials remain with the local `gh` installation.
- The Inno Setup installer does not send information over the network.
- The third-party components included in the build (Blood platform layer and Leech-derived code) do not add telemetry or network collection.

If network behavior changes in a future release, this policy and the installer notice will be updated before that release is published.

## System changes and uninstallation

- The installer creates the application directory (default `{autopf}\Vein`), a Start Menu shortcut, an optional desktop shortcut, and an uninstall entry. It does not require administrator rights by default; the user may choose an elevated install.
- The uninstaller removes installed files, shortcuts, and the uninstall entry. Vein does not maintain a separate user database.
- Vein reads disk contents. It only moves user-selected files/folders to the Windows Recycle Bin after explicit confirmation, and the Git worktree check is read-only. It does not modify system configuration without a corresponding visible action.

## Verifying a signed release

After signing is enabled, verify a downloaded artifact with PowerShell:

```powershell
Get-AuthenticodeSignature .\Vein-Setup-0.1.7.exe | Format-List Status, SignerCertificate
```

A valid release should show `Status : Valid` and a signer certificate issued to SignPath Foundation. You can also compare the file hash with the release's `SHA256SUMS.txt`.
