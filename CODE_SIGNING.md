# Code signing and release verification

Vein currently does **not** provide Authenticode code signing. The project's application to the [SignPath Foundation](https://signpath.org/) was not approved, so releases do not contain a trusted publisher signature.

Do not expect `Status : Valid` from `Get-AuthenticodeSignature`: current `vein.exe` and `Vein-Setup-<version>.exe` artifacts are unsigned (including v0.2.10).

However, every release from v0.2.3 onward also ships `SHA256SUMS.txt.sig`, an ECDSA P-256 signature (SHA-256 digest, DER encoded) over `SHA256SUMS.txt`. The in-app updater verifies this signature against the public key embedded in `update_win.c` before trusting any checksum or downloading an installer. The matching public key is committed as [`release-signing-public.pem`](release-signing-public.pem).

## Release provenance

- **Project:** Vein (盘脉), a Windows 10/11 x64 disk space visualizer and cleanup tool.
- **Repository:** <https://github.com/TryWorld2026/vein>
- **License:** MIT (`LICENSE`). Third-party MIT components and notices are listed in `THIRD_PARTY_NOTICES.md`.
- **Build:** `vein.exe` and `Vein-Setup-<version>.exe` (Inno Setup installer) are built from source in this repository on GitHub-hosted runners by `.github/workflows/ci.yml` when a `v*` tag is pushed (or by the maintainer with `installer/build.ps1`).
- **Metadata:** PE `ProductName` is `Vein`; `FileVersion` and `ProductVersion` match the release version. `installer/stamp-version.ps1` writes the version resource during the build.
- **Provenance:** all source code used to build release artifacts is present in this repository; no prebuilt or proprietary binaries are included. Release assets include `SHA256SUMS.txt` and `SHA256SUMS.txt.sig`.
- **Signing status:** unsigned. The SignPath Foundation application was rejected, and the project does not use a self-signed certificate or claim a trusted publisher. If a trusted signing route becomes available, this file and the release notes will be updated before any signed release is published.

## Verifying an unsigned release

Download `SHA256SUMS.txt` from the same GitHub Release, then compare hashes in PowerShell:

```powershell
Get-FileHash .\Vein-Setup-<version>.exe -Algorithm SHA256
Get-Content .\SHA256SUMS.txt
Get-AuthenticodeSignature .\Vein-Setup-<version>.exe | Format-List Status, SignerCertificate
```

The first output must match the matching line in `SHA256SUMS.txt`. `Get-AuthenticodeSignature` is expected to report `NotSigned` for current releases. To verify the checksum signature offline with OpenSSL:

```sh
openssl dgst -sha256 -verify release-signing-public.pem -signature SHA256SUMS.txt.sig SHA256SUMS.txt
```

It should print `Verified OK`.

Windows SmartScreen may show "Windows protected your PC" for unsigned executables; click "More info" → "Run anyway" only after verifying the hash and source.

## Upstream provenance

Vein is an independent Windows repository that creates a Windows port of the MIT-licensed [Leech](https://github.com/cyriltovena/leech) and uses the MIT-licensed [Blood](https://github.com/anomalyco/blood) toolchain and vendored `pkg/ui` platform layer. All source code used to build the artifacts is present in this repository; copyright and license notices for Leech and Blood are preserved in `LICENSE` and `THIRD_PARTY_NOTICES.md`.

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
