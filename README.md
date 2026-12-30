# Vein (盘脉)

[![HOL Blood scan](https://img.shields.io/endpoint?url=https%3A%2F%2Fhol.org%2Fapi%2Fregistry%2Fbadges%2Fblood%2Fawesome-vein-for-windows)](https://hol.org/registry/blood-lang/awesome-vein-for-windows/trust?utm_source=hol_marketplace&utm_medium=blood_badge&utm_campaign=blood&utm_content=awesome-vein-for-windows&utm_term=awesome_blood)

**English** | [简体中文](README.zh-CN.md)

[![CI](https://github.com/TryWorld2026/vein/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/TryWorld2026/vein/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/TryWorld2026/vein)](https://github.com/TryWorld2026/vein/releases/latest)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Platform: Windows 10/11 x64](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-0078D6.svg)](#requirements)

**Vein (盘脉)** is a native Windows disk-space visualizer and cleanup tool written in [Blood](https://github.com/anomalyco/blood) and ported from [Leech](https://github.com/cyriltovena/leech). It scans with Win32 APIs, renders a treemap and 3D flow view with Direct3D 12, and moves selected items to the Recycle Bin after folder-identity verification. Documentation is available in English and [Chinese](README.zh-CN.md). On first launch the UI follows the Windows display language (Chinese on Chinese Windows, English otherwise); the chosen language, last folder, and window size are remembered in `%LOCALAPPDATA%\\Vein\\settings.txt`. The top-bar `EN / 中` toggle switches language immediately, and `VEIN_LANG=en|zh` overrides startup.

- Repository: <https://github.com/TryWorld2026/vein>
- UI language: follows the Windows display language on first launch; remembers your choice; switchable via the top-bar toggle or `VEIN_LANG`
- Platform: Windows 10/11 x64
- Upstream baseline: Leech `main` @ `0ce413d1` (Windows-related fixes synced); Blood toolchain `0.0.25` + vendored `pkg/ui` (`5103af7e`, Win32 / DirectComposition / Direct3D 12 / DirectWrite / UIA)

## Download

Windows 10/11 x64 installers and executables are published on [Releases](https://github.com/TryWorld2026/vein/releases/latest):

- **Installer (recommended)**: download `Vein-Setup-<version>.exe`. The setup wizard creates a Start Menu shortcut and includes an uninstaller.
- **Portable**: download `vein.exe` and run it directly.

Every release includes `SHA256SUMS.txt` for verifying SHA-256 checksums:

```powershell
(Get-FileHash .\Vein-Setup-0.2.11.exe -Algorithm SHA256).Hash.ToLower()
```

Current v0.2.11 builds are not Authenticode-signed (the SignPath Foundation application was not approved); each release also ships an ECDSA P-256 signature over `SHA256SUMS.txt` (`SHA256SUMS.txt.sig`), verified automatically by Vein's updater. On first launch Windows SmartScreen may show "Windows protected your PC": choose "More info" → "Run anyway". See [CODE_SIGNING.md](CODE_SIGNING.md) for signing status, provenance, and verification.

## Code signing and verification

Vein releases currently have no Authenticode code signing. The SignPath Foundation application was not approved, so the project does not claim to be signed by SignPath or any trusted publisher. All releases are built by GitHub Actions from commits in this repository; verify downloaded files with the bundled `SHA256SUMS.txt`, whose ECDSA P-256 signature `SHA256SUMS.txt.sig` is checked by the in-app updater using the key in `update_win.c`.

- **Signing status, provenance, and verification**: [CODE_SIGNING.md](CODE_SIGNING.md)
- **Privacy policy**: Vein does not collect or upload telemetry or usage data. At startup and when the user checks for updates, Vein requests GitHub release metadata to compare the installed version; an installer is downloaded only after the user confirms Update and is verified against the release's `SHA256SUMS.txt`. When the user explicitly triggers the online Git worktree check and `gh` is available locally, it queries GitHub PR status through the local `gh` CLI. This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.

## Screenshots

| Map (liquid vessels) | 3D flow inspection |
|---|---|
| ![map](docs/screenshots/map.png?v=3) | ![flow](docs/screenshots/flow.png?v=3) |

## Features

- **Live scan and treemap**: on local NTFS drives when running as administrator (volume roots by default; subfolders via the Overview `Subfolder MFT` toggle or `--mft`), reads the `$MFT` directly (resident/nonresident `$DATA`, extension attributes, metadata records skipped) and falls back to the Win32 scanner otherwise; the fallback uses batch directory reads via `GetFileInformationByHandleEx`, 16 scanner workers with a 1 MB direct `CreateFileW` path for large files, and long-path (`\\?\`) extended-length directory handles. The treemap grows while the scan is running; progress shows files, folders, logical bytes, and elapsed time, and `Cancel scan` stops reading while keeping what was found. The footer labels the active or last scan as `MFT` or `Walker` (`MFT 加速` / `标准扫描` in Chinese). The `Scan` API also offers `disable_mft()` (force the Win32 walker) and `used_mft()`
- **Protected folders**: Protect any folder card with its `Protect` button to add a path rule (settings file `protect=` entries); protected folders and everything below them cannot be moved to the Recycle Bin, persist across rescans, and can be unprotected from the card.
- **Drive switching, overview homepage, and MFT speed-up**: the top bar lists local fixed, removable, and RAM drives (`C:` `D:` `E:` … from `GetLogicalDriveStringsW`, filtered with `DRIVE_FIXED`, `DRIVE_REMOVABLE`, and `DRIVE_RAMDISK`); one click switches the scan root and starts a rescan. Launching Vein with no arguments — or clicking `Overview` (`总览`) in the top bar — opens the Overview homepage: total free/total capacity across drives, one card per fixed drive showing capacity, scan stats, and `MFT` marker, and explicit `Browse` / `Cleanup` / `Dupes` buttons per drive (clicks made during an active scan are recorded and run right after it finishes). Completed whole-drive scans populate their Overview card automatically. When not elevated, the Overview page offers `Enable MFT fast scan` (`以管理员身份加速扫描`), which relaunches the current root via UAC elevation in a new process. One root is scanned at a time.
- **Folder picker and drag-and-drop**: `Choose folder…` opens the native Windows folder picker, or drop a folder onto the window to scan it directly. Files and special locations are rejected with a clear message.
- **Browse mode**: the `Browse` tab shows the folder structure and files ≥ 1 MB of the current disk (search and filter results update after a 0.12 s typing pause; the treemap layout is recomputed during a live scan when the view has grown 2% or after 0.6 s instead of every frame). Click a folder on the map to enter it directly, or click a file to open its card (`Open`, `Copy Path`, `Move to Trash`). `Ctrl+click` a folder to select it and move it directly to Trash; after entering a folder, the top of the right panel can also remove the current folder (breadcrumbs navigate up and down as well). The right side shows a live space-by-type breakdown (Video / Images / Audio / Archives / Documents / Code / Programs / Disk images / Other) and the global top 200 largest files (≥ 1 MB). Folders with recorded identity and files ≥ 1 MB can be removed; files smaller than 1 MB only count toward totals and are not individually removable.
- **Duplicate files**: the `Dupes` tab scans every file of the current root (or just a chosen subfolder via `Dupes here` in Browse), groups same-size files, pre-filters large candidates with head/tail SHA-256 and fully hashes only lookalikes, and lists equal-content groups largest reclaimable space first. A per-session hash cache (`volume + file id + size + mtime`) avoids re-hashing unchanged files on repeat scans. A running scan can be cancelled and keeps the groups already found; open a group to pick the copy to keep (protected folders and `.git` metadata are refused; hard links move together), then confirm moving the other copies to the Recycle Bin; the disk map refreshes when leaving the view. Zero-byte files and hard-link duplicates are handled, and files edited after the scan are rejected by the identity/time check.
- **Four views**: `Browse` (general disk viewer) / `Cleanup` (15 reclaimable categories, filters, batch cleanup) / `Dupes` (duplicate file detection and cleanup) / `Trees` (Git worktree check)
- **Liquid materials**: `vessel_fs` (vessel surface + waves + glass shoulder), `halo_fs` (halo), and `flow_fs` (3D fluid) are three HLSL shaders compiled at runtime by the system `d3dcompiler_47.dll` and registered with the UI material pipeline
- **3D cutaway view**: open with the `3D` button, drag to rotate, click to trace a file or folder, and use `Flat` to return to the treemap
- **15 reclaimable categories**: `node_modules`, Rust builds, Web builds, Python environments, Go caches, Java builds, Flutter builds, CMake builds, Terraform, Package downloads, Xcode, AI models, App caches, Trash, and Git worktrees; filter by minimum size, untouched age, and path search
- **Cleanup**: any folder or file ≥ 1 MB in Browse, or a single folder or batch selection in Cleanup → two-step confirmation (batch selections are reviewed first) → `IFileOperation` move to the Windows Recycle Bin (undoable, never a direct permanent delete, supports long paths). `Trees` (worktrees) and the `Trash` category are never removed directly. Administrator-protected folders show an explicit permission error and offer `Reopen as administrator` to retry.
- **Recycle Bin strip**: the right panel shows the Recycle Bin's current item count and logical size, with `Open Recycle Bin` and a two-step `Empty Recycle Bin` confirmation (permanent deletion). Totals refresh after moves, emptying, or opening the app; after emptying, Vein compares free space before and after and reports what actually changed.
- **Remembered settings**: language, last scanned folder (when it still exists), and window size are saved to `%LOCALAPPDATA%\\Vein\\settings.txt`; an explicit command-line root overrides the remembered folder.
- **Card actions**: `Open`, `Copy Path`, `Reveal`, `Open containing folder` (File Explorer), `Protect`/`Unprotect` for folders, and `Move to Trash`
- **Git worktree checks**: reads local Git state, or queries GitHub PR merge status through `gh`; read-only checks with keep/remove recommendations
- **Bilingual UI**: every UI string has a Chinese and English counterpart
- **Command line**: `--version` prints the version, `--scan <folder>` and `--scan <folder> --json` print a non-interactive scan summary (with `--walker` to force the Win32 walker, `--mft` to opt subfolders into MFT, and `mode` `"mft"`/`"walker"` in JSON), `--duplicates <folder>` and `--duplicates <folder> --json` print equal-content file groups, `--context-menu install|remove` adds or removes the current-user Explorer folder context menu entry for the portable executable, `--render` exports frame sequences, and `--time` prints scan statistics for regression and performance comparisons
- **Installer context menu (optional)**: the setup wizard can add `Open with Vein` to the Explorer right-click menu for folders and folder backgrounds (per-user registry entries, removed on uninstall)
- **Diagnostic log**: job, scan, removal, and update results append to `%LOCALAPPDATA%\Vein\logs\vein.log` (rotated to `vein.log.old` past 512 KB); no telemetry leaves the machine
- **Folder identity**: identity checks use the NTFS volume serial and file ID via handle-level `FileIdInfo`; a rescan of an unchanged folder still validates, while modification time no longer blocks removing a folder whose contents changed

## Relationship to Leech

Vein is not a look-alike UI rewrite: it ports Leech's logic and UI code (`app`, `bloat`, `bulk`, `disk`, `flow`, `look`, `map`, `shots`, `worktrees`, `liquid`, etc.) to Windows and follows upstream `0ce413d1`. Differences are concentrated in the platform layer:

| Area | Leech (macOS) | Vein (Windows) |
|---|---|---|
| Scanning | POSIX / FSEvents paths | Native Win32 fast scanner + `std.sys.Fs` fallback |
| Material rendering | Metal MSL | Direct3D 12 HLSL (same visual design and material ABI) |
| Recycle Bin | macOS Trash | `IFileOperation` (`FOF_ALLOWUNDO \| FOF_WANTNUKEWARNING`) + folder/file identity checks |
| Root path | Home directory / `/` by default | `%USERPROFILE%` / `C:\` whole-disk mode by default, with fixed-drive switching in the top bar |
| Views | Cleanup categories as the primary view | Adds general `Browse` (all files/folders, type stats, top 200 largest files, file-level removal) alongside `Cleanup` / `Trees` |
| UI language | English | Chinese by default, switchable to English |

## Requirements

- Windows 10/11 x64 with a GPU that supports Direct3D 12 / DirectComposition
- Blood toolchain to build (verified with `0.0.25`)
- Optional: `git` (local worktree checks) and `gh` (GitHub PR merge-status checks)
- Network access is limited to GitHub release metadata (startup update check), optional installer download after confirmation, and optional `gh` PR checks; `pkg/ui` and its dependencies are vendored under `third_party/blood/`

## Build and run

```sh
git clone https://github.com/TryWorld2026/vein.git
cd vein
blood check
blood lint *.blood
blood test vein_tests.blood
blood build -o vein.exe
powershell -ExecutionPolicy Bypass -File installer/build.ps1   # rebuild vein.exe (writes 0.2.11 PE version info), installer, and dist/SHA256SUMS.txt (requires Inno Setup 6)
```

To stamp PE version information separately when building and running `vein.exe`:

```powershell
powershell -ExecutionPolicy Bypass -File installer/stamp-version.ps1 -Exe vein.exe -Version 0.2.11
```

Pushing a `v*` tag triggers CI to run checks, tests, build, stamp version information, generate `SHA256SUMS.txt`, and create a GitHub Release.

```sh
./vein.exe                  # scan %USERPROFILE% by default
./vein.exe "D:\some\dir"    # scan a specific directory
./vein.exe "C:\"            # whole-disk mode (capacity bar in the top panel)
```

### Controls and shortcuts

| Action | Description |
|---|---|
| Top-bar path | Click breadcrumbs to switch folders / go up |
| Drive `C:` `D:` … | Switch the scan root to that fixed or removable drive |
| `Choose folder…` / drop a folder | Pick any local folder, or drop a folder onto the window, to switch the scan root |
| `Browse` / `Cleanup` / `Trees` | General viewer / reclaimable-space cleanup / Git worktree checks |
| Map click | Browse mode: click a folder to enter it, click a file to open its card; `Ctrl+click` a folder to select it and move it to Trash from the card (after entering, the right panel top can also remove the current folder). Cleanup mode: click a category cell to select it and act from the card; red shows the cleanable share. |
| `Esc` | Go up one folder |
| `Ctrl+R` | Rescan the current root |
| `Ctrl+O` | Open the selected/focused folder in File Explorer |
| `Ctrl+Alt+C` | Copy the path of the selected/focused item |
| `Flat` / `3D` | Switch between the map and 3D cutaway view; drag to rotate and click to trace in 3D |
| Category rows / search box | Filter by category, minimum size, untouched age, and path keywords (click the search box to type; no shortcut) |
| Checkboxes + `Cleanup` | Batch review, then two-step confirmation to move items to the Recycle Bin |
| Cancel scan button | Stop the current scan while keeping the folder tree found so far |
| Recycle Bin strip | Open the Recycle Bin or empty it after an explicit two-step confirmation; the strip shows count and logical size |
| `EN / 中` | Toggle the UI language immediately; the choice is remembered on the next launch |
| Close window | Exit |

### Command-line arguments

```text
vein.exe                                open the window and scan %USERPROFILE%
vein.exe ROOT                           open the window and scan ROOT
vein.exe --scan ROOT [--json] [--walker] [--mft]  non-interactive scan summary (JSON includes "mode": "mft"|"walker")
vein.exe ROOT --time [--walker] [--mft]           scan only; print mode, file/node/category sizes and timings
vein.exe --duplicates ROOT [--json]     scan only; print equal-content file groups
vein.exe ROOT --render FROM TO [SPEED [EVERY [intro|flow|dupes]]]
```

- Example `--time` output:

  ```text
  mode walker
  10 files, 19 nodes, 0 private, 55 MB, 38 MB bloat in 2 items
  read 5 ms, finish 0 ms
  Sizes are logical file lengths, not estimates of space freed.
    0 linked worktrees
    28 MB  1  node_modules
    9 MB   1  Rust builds
  ```

- `--render`: complete the scan first, then replay the script from `FROM` to `TO` seconds (`SPEED` multiplier, `EVERY` writes every Nth frame, mode `intro`, `flow`, or `dupes`) and write raw **BGRA 2880×1800** frames to stdout (1440×900 logical points × 2 DPI). Rendering never performs cleanup actions.

  ```sh
  ./vein.exe "D:\some\dir" --render 0 5 2 1 intro \
    | ffmpeg -f rawvideo -pix_fmt bgra -s 2880x1800 -r 60 -i - out.mp4
  ```

- `VEIN_LANG=en`: start in English (equivalent to clicking `EN` in the top bar)

## Security model

- **Two-step confirmation**: `Move to Trash` → `Confirm move to Trash`, or batch selection first goes through a review list
- **Folder identity verification**: `FolderId` (volume serial, file ID, modification time) is recorded during scanning and re-checked before moving. If a folder was replaced, is inaccessible, or its identity is missing, the move is refused and the UI asks for a rescan. Regular files ≥ 1 MB also record file identity and verify it before moving to the Recycle Bin.
- **Failure classification**: `recycle_problem(code)` maps C-side return codes to UI messages: `5` access denied, `32` in use, `-3` content protected / Shell aborted, `-1` user cancelled, `-2` identity changed, otherwise `recycle-failed:<code>`
- **Removable scope**: only folders with recorded identity or files ≥ 1 MB. The scan root, Git worktrees, and the `Trash` category cannot be removed directly (protection is independent of the current view or filter). Regular files go to the Recycle Bin after two-step confirmation and can be restored at any time.
- **Undoable**: removal uses the Windows Recycle Bin via `IFileOperation` (`FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING`). If an item cannot enter the Recycle Bin, an error is returned and shown in the UI instead of silently permanently deleting it. Long paths are assembled level-by-level as Shell PIDLs and sent to the Recycle Bin.
- **Permission handling**: before moving, the target is preflighted for `DELETE` access. When access is denied (for example, protected folders under `Program Files`), the UI reports "Access denied" and keeps the folder instead of falsely reporting "cancelled". It offers `Reopen as administrator` (relaunch with UAC elevation on the original root; keeps the prompt on denial or failure). If a child item cannot be deleted and the Shell aborts, the UI reports protected or in-use content and also offers an elevated retry. Cancelling UAC keeps "administrator privileges not obtained" and does not move any folder.
- **Hard links**: multiple names of the same file share one physical allocation. Every name ≥ 1 MB is shown with a hard-link marker and can be moved to the Recycle Bin individually. Removing one name transfers byte ownership to the remaining names; bytes are subtracted from totals only after the last name is removed.
- **Cache protection** (synced with upstream): `CACHEDIR.TAG` must pass header and directory-identity validation; skipped reparse points / cloud placeholders protect ancestor caches; when a scan is incomplete (denied directories exist), caches inside it do not enter the cleanup list.
- **Git protection**: bare repositories (`HEAD`/`refs`/`objects`) are handled as Git directories; an independent checkout inside a cache does not protect sibling caches; case variants of `.git` are also recognized.
- **Classification boundaries**: `Cargo.toml` counts only as a regular file (directories do not count); CMake builds exclude non-file Cargo markers; `TARGET` aliases on case-insensitive Windows volumes are detected via the volume flag (`FILE_CASE_SENSITIVE_INFO`).
- **Path case**: Windows project-root checks exclude `AppData`, `Windows`, `Program Files`, etc. case-insensitively.

## Development and testing

```sh
blood check                    # 0 errors
blood lint *.blood             # 0 warnings
blood test vein_tests.blood    # run unit tests
blood build -o vein.exe
powershell -ExecutionPolicy Bypass -File installer\verify-a11y.ps1   # UIA accessibility checks against the real window
```

- Test coverage: layout (squarify), classification rules, filters, worktrees, the Win32 scanner, `CACHEDIR.TAG`, folder/file identity checks (handle-level `FileIdInfo`/`FileBasicInfo`), file types and count accumulation, hard-link alias attribution and removal, duplicate detection (content grouping, lookalikes, zero-byte files), duplicate cleanup (keep selection, hard links, protected paths, partial failures, stale refresh), subtree cleanup and focus lifting after removal, worktree/Trash/protect-rule protection, path/case rules, shortcut actions, and self-update version/state handling

## Layout

```text
vein/
├── README.md / README.zh-CN.md  English and Chinese documentation
├── main.blood          entry point, window init, scan threads, folder picker/drop, offscreen rendering, Recycle Bin/Explorer/clipboard calls
├── scan.blood          native Windows fast scanner (Win32 directory batch reads + fallback)
├── windows.blood       path/UTF-16/time/case/alias helpers
├── disk.blood          disk model: classification, roles, cache protection, folder identity
├── bloat.blood         15 cleanup rules, Windows project-root checks, Cargo aliases
├── map.blood           treemap layout (squarify)
├── flow.blood          3D flow layout and tracing
├── app.blood           state machine, messages, and background jobs
├── bulk.blood          batch selection, review, and Recycle Bin jobs
├── dups.blood          duplicate file detection: size buckets, SHA-256 grouping, session hash cache, protect checks
├── settings.blood      persisted language, last folder, window size, and protect rules, written atomically (%LOCALAPPDATA%\\Vein\\settings.txt)
├── look.blood          UI rendering and bilingual strings
├── liquid.blood        HLSL material shaders and material markers
├── shots.blood         offscreen frame export (intro / flow / dupes)
├── worktrees.blood     Git worktree checks and recommendations
├── log.blood           local diagnostic log (%LOCALAPPDATA%\\Vein\\logs\\vein.log, 512 KB rotation)
├── recycle_win.c       Windows Shell C shim (IFileOperation + long-path PIDL walking, Recycle Bin open/empty, incoming and outgoing drop paths, folder picker, drive enumeration, permission preflight and UAC reopen)
├── update.blood        self-update state, release version ordering, and FFI wrappers
├── update_win.c        Windows update worker (WinHTTP release lookup, installer download, SHA-256 verification, installer launch)
├── window_win.c        Windows window chrome (warm-black title bar, droplet icon) and GUI subsystem entry
├── installer/          Inno Setup script, brand assets, version-stamping script, build.ps1, verify-mft.ps1 (MFT vs walker check), and verify-a11y.ps1 (UIA accessibility check)
├── CODE_SIGNING.md     signing status, provenance, verification, and privacy notes
├── vein_tests.blood    unit tests
├── package.blood       package manifest (FFI symbols, dependencies)
├── workspace.blood     workspace members
├── docs/               windows-feasibility.md, upstream.md, screenshots/
├── .github/            CI, Issue/PR templates, CODEOWNERS, and Dependabot
├── CONTRIBUTING.md     development setup, commit conventions, and review process
├── CODE_OF_CONDUCT.md  Contributor Covenant 2.1 code of conduct
├── SECURITY.md         vulnerability reporting, supported versions, and security boundaries
├── CHANGELOG.md        version history
└── third_party/blood/  vendored Blood pkg/ui and dependencies (with local Windows material patches; see docs/upstream.md)
```

## Documentation

- [README.zh-CN.md](README.zh-CN.md) — Chinese README
- [docs/windows-feasibility.md](docs/windows-feasibility.md) — original analysis and Windows port feasibility
- [docs/upstream.md](docs/upstream.md) — upstream baselines, Blood patch list, next sync steps
- [docs/winget.md](docs/winget.md) — WinGet package manifests, first submission, and automatic release updates
- [docs/benchmarks.md](docs/benchmarks.md) — MFT vs Win32 walker scan benchmark and accuracy results
- [CODE_SIGNING.md](CODE_SIGNING.md) — signing status, provenance, and SHA-256 verification
- [CONTRIBUTING.md](CONTRIBUTING.md) — development setup, test requirements, commit conventions, and review process
- [SECURITY.md](SECURITY.md) — vulnerability reporting, supported versions, and security boundaries
- [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) — community code of conduct
- [CHANGELOG.md](CHANGELOG.md) — version history

## Known limitations

- macOS-specific path rules (`/Library`, `.app`/Xcode, etc.) never match on Windows; the `~/.Trash` name rule is retained (`C:\Users\*\ .Trash` is classified as `Trash` and protected if present). The Recycle Bin strip's `Empty Recycle Bin` action states that emptying is permanent.
- Hard links: multiple names of one file count only one physical allocation; each name ≥ 1 MB is displayed with a hard-link marker and can be moved separately (ownership transfers to remaining names); hard links smaller than 1 MB participate only in folder totals and are not listed individually.
- Long paths over `MAX_PATH` (260) on local drives are supported for scanning, browsing, and Recycle Bin moves (Shell PIDLs built level by level); UNC long-path removal is not supported. Recycle failures are shown with a reason in the UI, and administrator-protected folders can be retried with one click after reopening as administrator.
- Online worktree checks rely on `git`/`gh` on `PATH`; if missing or offline, the corresponding status is marked incomplete and does not block scanning or cleanup.
- The drive list, folder picker, drop target, Recycle Bin strip, and folder actions depend on the Windows Shell; failures to open or empty the Recycle Bin, pick a folder, or reveal items are shown in the UI.
- Upstream Leech continues to change; a weekly CI workflow (`.github/workflows/upstream-sync.yml`) checks for new commits and opens/updates an `upstream-sync` issue, while code sync itself is manual following `docs/upstream.md`.
- Update checks require access to GitHub Releases; offline or failed checks are shown as Retry in the header (and stay silent on startup) without blocking scanning or cleanup.
- UI and state tests are in `vein_tests.blood`; vendored `pkg/ui` tests are not part of the default run.
- General disk viewing phase A: one root at a time (switch drives with the drive buttons or Overview; Overview summarizes completed whole-drive scans; cross-disk migration is not available yet); largest-file list floor is 1 MB and cap is 200 entries; space types are grouped by extension; NTFS MFT acceleration applies by default to local NTFS volume roots under administrator, and to subfolders when the Overview `Subfolder MFT` toggle or `--mft` is used (subfolders default to the Win32 walker because reading the whole volume MFT has a fixed cost; non-NTFS or non-elevated scans use the walker); no content search yet; the folder context menu entry is added by the installer's optional task or by `vein --context-menu install` (removed with `remove`).
- Duplicate detection pre-filters same-size candidates with a 64 KiB head+tail SHA-256 and fully hashes only the remaining lookalikes over 128 KiB (full hashes are cached per session by volume, file ID, size and mtime); each group shows one physical copy per hard-link set; a running duplicate scan can be cancelled and keeps groups already found; failed or protected copies stay in the group for retry instead of being dropped.
- Non-interactive `--scan --json` is a compact summary (`mode` `"mft"` or `"walker"`, root, file and folder counts, denied count, bytes, reclaimable bytes, and cleanup items); `--walker` forces the Win32 walker and `--mft` opts subfolders into MFT; `--duplicates --json` lists groups with every copy path. Neither opens the window.
- Windows builds only; Linux and other platforms are not maintained.

## Contributing

Bug reports, feature suggestions, and pull requests are welcome:

- Development setup, test requirements, and commit conventions: [CONTRIBUTING.md](CONTRIBUTING.md)
- Community code of conduct: [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)
- Do not report security issues publicly; report them privately following [SECURITY.md](SECURITY.md)
- User-visible changes: [CHANGELOG.md](CHANGELOG.md)
- Issue templates for bug reports and feature suggestions are shown automatically; when submitting a PR, fill out the verification and security checklist in the template.

## License

- This project ports and reuses the architecture and design of [Leech](https://github.com/cyriltovena/leech) (MIT); `LICENSE` is the original project license. Vendored Blood code is licensed under `third_party/blood/LICENSE`; release packages include `THIRD_PARTY_NOTICES.md` summarizing third-party licenses.


[![BloodPkg](https://bloodpkg.org/badge/tryworld2026/vein.svg)](https://bloodpkg.org/pkg/tryworld2026/vein/)