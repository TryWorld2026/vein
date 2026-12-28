# WinGet 分发

- PackageIdentifier：`TryWorld2026.Vein`
- 当前状态：首次提交 PR 见 [microsoft/winget-pkgs#519474](https://github.com/microsoft/winget-pkgs/pull/519474)（`TryWorld2026.Vein` 0.2.7）；合并后后续版本由发布流水线自动更新。

## 首次提交（手动一次）

1. 在 GitHub fork `microsoft/winget-pkgs`（只需一次，`komac` / `wingetcreate` 会复用该 fork）。
2. 将下面的清单保存到 fork 的 `manifests/t/TryWorld2026/Vein/0.2.7/` 目录（三个必需文件 + 可选 zh-CN，文件名即清单名），提交 PR。
   （分区目录按 Authoring.md 是 PackageIdentifier 首字母小写，但 `02. Manifest Validation` 流水线对 `TryWorld2026.Vein` 实际期望 `manifests\t\...`，以校验输出的 expected 路径为准。）
   也可以运行 `wingetcreate submit <目录>`（需安装 [winget-create](https://github.com/microsoft/winget-create)）自动校验并开 PR。
   本地校验：`winget validate --manifest <目录>`。

`TryWorld2026.Vein.yaml`：

```yaml
# yaml-language-server: $schema=https://aka.ms/winget-manifest.version.1.6.0.schema.json
PackageIdentifier: TryWorld2026.Vein
PackageVersion: 0.2.7
DefaultLocale: en-US
ManifestType: version
ManifestVersion: 1.6.0
```

`TryWorld2026.Vein.installer.yaml`：

```yaml
# yaml-language-server: $schema=https://aka.ms/winget-manifest.installer.1.6.0.schema.json
PackageIdentifier: TryWorld2026.Vein
PackageVersion: 0.2.7
InstallerLocale: en-US
InstallerType: inno
Scope: user
InstallModes:
  - interactive
  - silent
  - silentWithProgress
UpgradeBehavior: install
InstallerSwitches:
  Silent: /VERYSILENT /SUPPRESSMSGBOXES /NORESTART
  SilentWithProgress: /SILENT /NORESTART
ReleaseDate: '2026-12-28'
Installers:
  - Architecture: x64
    InstallerUrl: https://github.com/TryWorld2026/vein/releases/download/v0.2.7/Vein-Setup-0.2.7.exe
    InstallerSha256: F7F990643E54F130CC43F10D03C478236D50842562D1105C9D6E9EA33EC4F34C
ManifestType: installer
ManifestVersion: 1.6.0
```

`TryWorld2026.Vein.locale.en-US.yaml`：

```yaml
# yaml-language-server: $schema=https://aka.ms/winget-manifest.defaultLocale.1.6.0.schema.json
PackageIdentifier: TryWorld2026.Vein
PackageVersion: 0.2.7
PackageLocale: en-US
Publisher: TryWorld2026
PublisherUrl: https://github.com/TryWorld2026/vein
PublisherSupportUrl: https://github.com/TryWorld2026/vein/issues
Author: TryWorld2026
PackageName: Vein
PackageUrl: https://github.com/TryWorld2026/vein
License: MIT
LicenseUrl: https://github.com/TryWorld2026/vein/blob/main/LICENSE
Copyright: Copyright (c) TryWorld2026
ShortDescription: Native Windows disk-space visualizer and Recycle Bin cleanup tool
Description: Scans local NTFS drives (MFT fast path when elevated), renders a live treemap and 3D flow view on Direct3D 12, finds duplicate files, and moves chosen items to the Recycle Bin after identity checks.
Tags:
  - disk-space
  - disk-cleanup
  - treemap
  - duplicate-files
  - ntfs
  - recycle-bin
  - win32
ReleaseNotesUrl: https://github.com/TryWorld2026/vein/releases/tag/v0.2.7
ManifestType: defaultLocale
ManifestVersion: 1.6.0
```

`TryWorld2026.Vein.locale.zh-CN.yaml`（可选，中文商店文案）：

```yaml
# yaml-language-server: $schema=https://aka.ms/winget-manifest.locale.1.6.0.schema.json
PackageIdentifier: TryWorld2026.Vein
PackageVersion: 0.2.7
PackageLocale: zh-CN
Publisher: TryWorld2026
PackageName: 盘脉 Vein
ShortDescription: Windows 磁盘空间可视化与回收站清理工具
Description: 原生 Windows 磁盘空间分析与清理工具：管理员权限下直读 NTFS $MFT 快速扫描，Direct3D 12 实时矩形树图与 3D 流体视图，支持重复文件查找，移除的条目经身份核对后送入回收站。
Tags:
  - 磁盘空间
  - 磁盘清理
  - 重复文件
  - ntfs
  - 回收站
ManifestType: locale
ManifestVersion: 1.6.0
```

## 后续版本自动更新

清单合并后，在仓库添加 Secret `WINGET_TOKEN`（GitHub classic PAT，勾选 `public_repo` 即可）：

1. 打开仓库 **Settings → Secrets and variables → Actions → New repository secret**；
2. 名称 `WINGET_TOKEN`，值为该 PAT。

之后每次推送 `v*` 标签，CI 的 `release` job 会在创建 GitHub Release 后调用
`vedantmgoyal2009/winget-releaser@v2`（`identifier: TryWorld2026.Vein`，匹配发布资产
`Vein-Setup-<version>.exe`），自动向 `microsoft/winget-pkgs` 提交更新 PR。未配置该 Secret 时该步骤自动跳过，不影响发布。

用户侧安装与升级：

```powershell
winget install --id TryWorld2026.Vein --exact
winget upgrade --id TryWorld2026.Vein --exact
```
