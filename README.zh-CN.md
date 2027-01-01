# 盘脉 · Vein

[English](README.md) | **简体中文**

[![CI](https://github.com/TryWorld2026/vein/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/TryWorld2026/vein/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/TryWorld2026/vein)](https://github.com/TryWorld2026/vein/releases/latest)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Platform: Windows 10/11 x64](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-0078D6.svg)](#环境要求)

**盘脉 (Vein)** 是 Windows 平台的磁盘空间可视化与清理工具，使用 [Blood](https://github.com/anomalyco/blood) 编写，以 [Leech](https://github.com/cyriltovena/leech)（macOS · Blood + Metal）为基准移植。它通过 Win32 API 扫描磁盘，使用 Direct3D 12 渲染矩形树图与 3D 流体检视，并在核对目录/文件身份后将被选项目移入 Windows 回收站。文档提供 [English](README.md) 与简体中文版本；首次启动跟随 Windows 显示语言（中文 Windows 显示中文，其他语言显示英文），界面语言、上次文件夹与窗口大小保存在 `%LOCALAPPDATA%\\Vein\\settings.txt`。顶栏 `EN / 中` 可立即切换语言，`VEIN_LANG=en|zh` 可覆盖启动语言。

- 仓库：<https://github.com/TryWorld2026/vein>
- 界面语言：首次启动跟随 Windows 显示语言；记住用户选择；可通过顶栏或 `VEIN_LANG` 切换
- 目标平台：Windows 10/11 x64
- 上游基线：Leech `main` @ `3726081e`（Windows 相关修复已同步），Blood 工具链 `0.0.25` + vendored `pkg/ui`（`5103af7e`，Win32 / DirectComposition / Direct3D 12 / DirectWrite / UIA）

## 下载

Windows 10/11 x64 安装包与可执行文件见 [Releases](https://github.com/TryWorld2026/vein/releases/latest)：

- **安装版（推荐）**：下载 `Vein-Setup-<版本>.exe`，运行安装向导，自动创建开始菜单快捷方式并附带卸载程序
- **便携版**：下载 `vein.exe` 后直接运行

每个 Release 附带 `SHA256SUMS.txt`，可核对下载文件的 SHA-256：

```powershell
(Get-FileHash .\Vein-Setup-0.2.12.exe -Algorithm SHA256).Hash.ToLower()
```

当前 v0.2.12 构建未做 Authenticode 签名（SignPath Foundation 申请未通过），但每个 Release 附带 `SHA256SUMS.txt` 的 ECDSA P-256 签名（`SHA256SUMS.txt.sig`），内置更新器会自动验签；首次运行可能被 SmartScreen 提示为“Windows 已保护你的电脑”：点击“更多信息”→“仍要运行”即可。签名状态、构建来源与校验方式见 [CODE_SIGNING.md](CODE_SIGNING.md)。

## 代码签名与校验

Vein 当前 Release 不提供 Authenticode 代码签名；SignPath Foundation 的免费签名申请未通过，因此不宣称由 SignPath 或任何受信任发布者签名。所有 Release 由 GitHub Actions 从本仓库提交构建，请使用附带的 `SHA256SUMS.txt` 校验下载文件；其 ECDSA P-256 签名 `SHA256SUMS.txt.sig` 由应用内更新器使用 `update_win.c` 中的公钥校验。

- **签名状态、构建来源与校验**：[CODE_SIGNING.md](CODE_SIGNING.md)
- **Privacy policy**：Vein 不收集、不上传遥测或使用数据；启动时与用户手动检查更新时会请求 GitHub Release 元数据比较版本，仅当用户确认更新后才下载安装包并按发布页的 `SHA256SUMS.txt` 校验；仅当用户主动触发 Git worktree 在线检查且本机有 `gh` 时，才通过本地 `gh` 查询 GitHub PR 状态。This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.

## 截图

| 地图（液体血管） | 3D 流体检视 |
|---|---|
| ![map](docs/screenshots/map.png?v=3) | ![flow](docs/screenshots/flow.png?v=3) |

## 功能

- **实时扫描与矩形树图**：以管理员身份扫描本地 NTFS 驱动器根目录（子文件夹默认走 Walker，可在总览页点击“子目录 MFT”开关或加 `--mft` 显式开启）时直接读取 `$MFT`（支持驻留/非驻留 `$DATA`、扩展属性，跳过元数据记录），否则回退到 Win32 扫描器；回退路径使用 `GetFileInformationByHandleEx` 批量读取目录、16 个扫描工作线程、大文件（≥ 1 MB）直读 `CreateFileW` 快速路径与长路径（`\\?\`）扩展长度目录句柄。扫描过程中树图实时生长；进度显示文件数、文件夹数、已读逻辑字节与耗时，`取消扫描` 会停止读取并保留已扫描结果。底部状态栏标明当前/上次扫描使用 `MFT 加速`/`MFT` 还是 `标准扫描`/`Walker`；扫描 API 提供 `disable_mft()`（强制 Win32 目录枚举）与 `used_mft()`
- **保护文件夹**：在文件夹卡片上点击`保护`即可添加路径规则（写入设置文件 `protect=`）；被保护的文件夹及其下所有子项无法移至回收站，跨重新扫描保留，可在卡片上`取消保护`
- **盘符切换、全部磁盘总览首页与 MFT 加速**：顶栏列出本机固定磁盘、可移动盘与 RAM 盘（`C:` `D:` `E:` …，由 `GetLogicalDriveStringsW` 枚举并过滤 `DRIVE_FIXED`、`DRIVE_REMOVABLE`、`DRIVE_RAMDISK`），一键切换根目录重新扫描。无参数启动默认进入总览首页（顶栏也有 `总览`/`Overview` 按钮）：展示跨盘总剩余/总容量，每个固定盘一张卡片（容量、扫描统计与 MFT 标记），以及明确的 `浏览` / `清理` / `查重` 入口按钮（扫描进行中点击会记录意图，在当前扫描结束后自动执行）；已完成的全盘扫描会自动回填对应卡片。非管理员在总览页可点击`以管理员身份加速扫描`（`Enable MFT fast scan`），通过 UAC 在新进程以管理员身份重新打开当前根目录。一次只扫描一个根目录
- **文件夹选择与拖放**：点击 `选择文件夹…` 打开系统文件夹选择器，或直接把文件夹拖到窗口即可扫描该目录；文件与特殊位置会给出明确提示
- **浏览模式**：`浏览` 标签展示当前磁盘的文件夹结构与 ≥ 1 MB 文件（搜索与筛选在停止输入 0.12 秒后更新；实时扫描期间仅当视图增长 2% 或经过 0.6 秒才重算布局，而非每帧重算），点击地图上的文件夹直接进入，点击文件显示卡片（`打开`、`复制路径`、`移至回收站`）；`Ctrl+点击`文件夹可选中并直接`移至回收站`，进入文件夹后右侧顶部也可移除当前文件夹（也可点击面包屑进入上级/下级）；右侧实时显示空间类型分布（视频/图片/音频/压缩包/文档/代码/程序/磁盘镜像/其他）与全局最大文件 Top 200（≥ 1 MB）；可移除有身份的文件夹或 ≥ 1 MB 文件，小于 1 MB 的文件只计入统计、不单独移除
- **重复文件**：`重复` 标签扫描当前根目录（或在浏览页通过`查重`只扫描所选子目录）的全部文件，先按大小分组，对 >128 KiB 的候选先用首尾 64 KiB SHA-256 预筛，只对剩余可疑文件完整计算哈希，按可释放空间从大到小列出内容相同的文件组；会话内哈希缓存（按`卷号 + 文件ID + 大小 + 修改时间`标识）让重复查重时未修改的文件无需重算哈希。运行中的扫描可以取消并保留已找到的分组；打开一组可选择保留哪一份（受保护文件夹与 `.git` 元数据会被拒绝；硬链接一起移动），确认后将其余副本移入回收站；离开重复视图时自动重新扫描刷新磁盘图。零字节文件与硬链接重复会被正确处理，扫描后被修改的文件会因身份/时间校验被拒绝。
- **四视图**：`浏览`（通用磁盘查看）/ `清理`（15 类可回收空间、筛选、批量清理）/ `重复`（重复文件检测与清理）/ `树`（Git worktree 检查）
- **液体材质**：`vessel_fs`（血管液面 + 波动 + 玻璃肩部）、`halo_fs`（光晕）、`flow_fs`（3D 流体）三套 HLSL 着色器，由系统 `d3dcompiler_47.dll` 运行时编译并注册到 UI 材质管线
- **3D 剖切视图**：`3D` 按钮进入，拖动旋转、点击追踪文件或文件夹，`平面` 返回树图
- **15 类可回收空间**：`node_modules`、Rust 构建、Web 构建、Python 环境、Go 缓存、Java 构建、Flutter 构建、CMake 构建、Terraform、Package downloads、Xcode、AI models、App caches、Trash、Git worktrees；支持最小体积、未修改时长筛选与路径搜索
- **清理**：浏览模式下的任意文件夹或 ≥ 1 MB 文件、或清理模式下单个文件夹/批量勾选 → 两步确认（批量先审阅）→ `IFileOperation` 移入 Windows 回收站（可撤销，不直接删除，支持长路径）；`树`（worktree）与 `Trash` 分类不直接删除；受管理员保护的目录会明确提示权限不足，并可在界面内`以管理员身份重新打开`后重试
- **回收站操作条**：右侧面板显示回收站当前项目数与逻辑占用，可`打开回收站`或两步确认后`清空回收站`（永久删除）；移动、清空或重新打开应用后刷新统计；清空后会比较清空前后可用空间并报告实际变化
- **记住设置**：语言、上次扫描的文件夹（仍存在时）、窗口大小与保护规则以原子写入方式保存到 `%LOCALAPPDATA%\\Vein\\settings.txt`；命令行显式指定的目录优先于记住的目录
- **卡片操作**：`打开`、`复制路径`、`定位`、`打开所在文件夹`（文件资源管理器）、文件夹的`保护`/`取消保护`，以及 `移至回收站`
- **Git worktree 检查**：读取本地 Git 状态，或通过 `gh` 查询 GitHub PR 合并状态；只读检查，给出保留/可移除建议
- **中英双语**：全部界面文案逐条对照
- **命令行**：`--version` 打印版本，`--scan <目录> [--walker]` 与 `--scan <目录> --json [--walker]` 输出非交互式扫描摘要（JSON 含 `mode` 字段，`--walker` 强制 Win32 目录枚举，`--mft` 开启子文件夹 MFT），`--duplicates <目录>` 与 `--duplicates <目录> --json` 输出内容相同的文件组，`--context-menu install|remove` 为便携版添加或移除当前用户资源管理器文件夹右键菜单项，`--render` 导出帧序列，`--time` 打印扫描统计，便于回归与性能比较
- **安装版右键菜单（可选）**：安装向导可勾选“在文件夹右键菜单添加‘用盘脉打开’”，为文件夹与文件夹空白处添加当前用户注册表项，卸载时移除
- **诊断日志**：任务、扫描、移除与更新结果追加写入 `%LOCALAPPDATA%\Vein\logs\vein.log`（超过 512 KB 轮转为 `vein.log.old`）；不向外部上传遥测
- **目录身份**：身份核对使用 NTFS 卷序列号与句柄级 `FileIdInfo` 文件 ID；重新扫描未改动目录仍会校验，目录内容变化但身份未变时修改时间不再阻止移除

## 与 Leech 的关系

Vein 不是重写界面风格的仿制品，而是把 Leech 的逻辑与界面代码（`app`、`bloat`、`bulk`、`disk`、`flow`、`look`、`map`、`shots`、`worktrees`、`liquid` 等）移植到 Windows，并跟随上游 `3726081e`。差异集中在平台层：

| 方面 | Leech（macOS） | Vein（Windows） |
|---|---|---|
| 扫描 | POSIX / FSEvents 路径 | 原生 Win32 快速扫描 + 回退 `std.sys.Fs` |
| 材质渲染 | Metal MSL | Direct3D 12 HLSL（同一套视觉效果与材质 ABI） |
| 删除到回收站 | macOS Trash | `IFileOperation`（`FOF_ALLOWUNDO \| FOF_WANTNUKEWARNING`）+ 目录/文件身份核对 |
| 根路径 | 默认主目录 / `/` | 默认 `%USERPROFILE%` / `C:\` 整盘模式，顶栏固定盘切换 |
| 视图 | 清理分类聚焦 | 增加通用 `浏览`（全部文件/文件夹、类型统计、最大文件 Top 200、文件级移除）与 `清理` / `树` 三视图 |
| 界面语言 | 英文 | 中文为主，可切英文 |

## 环境要求

- Windows 10/11 x64，支持 Direct3D 12 / DirectComposition 的显卡
- 构建需要 Blood 工具链（已在 `0.0.25` 验证）
- 可选：`git`（本地 worktree 检查）、`gh`（GitHub PR 合并状态检查）
- 联网仅用于 GitHub Release 元数据（启动更新检查）、用户确认后的安装包下载，以及可选的 `gh` PR 检查；`pkg/ui` 及其依赖已 vendored 到 `third_party/blood/`

## 构建与运行

```sh
git clone https://github.com/TryWorld2026/vein.git
cd vein
blood check
blood lint *.blood
blood test vein_tests.blood
blood build -o vein.exe
powershell -ExecutionPolicy Bypass -File installer/build.ps1   # 重建 vein.exe（写入 0.2.12 PE 版本信息）、安装包与 dist/SHA256SUMS.txt（需 Inno Setup 6）
```

单独构建并运行 `vein.exe` 时，可用 `installer/stamp-version.ps1` 写入 PE 版本信息：

```powershell
powershell -ExecutionPolicy Bypass -File installer/stamp-version.ps1 -Exe vein.exe -Version 0.2.12
```

推送 `v*` 标签会触发 CI 执行检查、测试、构建、版本写入、生成 `SHA256SUMS.txt` 并自动创建 GitHub Release。

```sh
./vein.exe                  # 默认扫描 %USERPROFILE%
./vein.exe "D:\some\dir"    # 扫描指定目录
./vein.exe "C:\"            # 整盘模式（顶栏显示容量条）
```

### 操作与快捷键

| 操作 | 说明 |
|---|---|
| 顶栏路径 | 点击面包屑切换目录/返回上级 |
| 盘符 `C:` `D:` … | 切换扫描根目录到对应固定磁盘或可移动盘 |
| `选择文件夹…` / 拖入文件夹 | 选择任意本地文件夹，或把文件夹拖到窗口，切换扫描根目录 |
| `浏览` / `清理` / `树` | 通用查看 / 可回收空间清理 / Git worktree 检查 |
| 地图点击 | 浏览模式：点击文件夹直接进入，点击文件查看卡片，`Ctrl+点击`文件夹选中后可在卡片中移至回收站（进入后右侧顶部也可移除当前文件夹）；清理模式：点击分类块选中并在卡片中处理；红色表示可清理部分 |
| `Esc` | 返回上级 |
| `Ctrl+R` | 重新扫描当前根目录 |
| `Ctrl+O` | 在资源管理器中打开当前选中/聚焦的文件夹 |
| `Ctrl+Alt+C` | 复制选中/聚焦项路径 |
| `平面` / `3D` | 地图与 3D 剖切视图切换；3D 中拖动旋转、点击追踪 |
| 分类行 / 搜索框 | 按类别、最小体积、未修改时长过滤，支持路径关键词（搜索框点击输入，无快捷键） |
| 勾选框 + `清理` | 批量审阅后两步确认移入回收站 |
| 取消扫描按钮 | 停止当前扫描并保留已找到的目录树 |
| 回收站操作条 | 打开回收站，或经明显两步确认后清空；显示项目数与逻辑大小 |
| `EN / 中` | 立即切换界面语言；选择在下次启动时保留 |
| 关闭窗口 | 退出 |

### 命令行参数

```text
vein.exe                                打开窗口，扫描 %USERPROFILE%
vein.exe ROOT                           打开窗口，扫描指定目录
vein.exe --scan ROOT [--json] [--walker] [--mft]  非交互式扫描摘要（JSON 含 mode，--walker 强制 Win32 扫描，--mft 开启子目录 MFT）
vein.exe ROOT --time [--walker] [--mft]           只扫描，首行打印 mode，随后打印文件/节点/分类体积与耗时
vein.exe --duplicates ROOT [--json]     只扫描，列出内容相同的文件组
vein.exe ROOT --render FROM TO [SPEED [EVERY [intro|flow|dupes]]]
```

- `--time` 示例输出：

  ```text
  mode walker
  10 files, 19 nodes, 0 private, 55 MB, 38 MB bloat in 2 items
  read 5 ms, finish 0 ms
  Sizes are logical file lengths, not estimates of space freed.
    0 linked worktrees
    28 MB  1  node_modules
    9 MB   1  Rust builds
  ```

- `--render`：先完整扫描，再按 `FROM..TO` 秒回放脚本（`SPEED` 倍速，`EVERY` 每隔多少帧写一帧，模式 `intro`、`flow` 或 `dupes`），把原始 **BGRA 2880×1800** 帧写到 stdout（1440×900 逻辑点 × 2 DPI）。渲染不会执行任何清理任务。

  ```sh
  ./vein.exe "D:\some\dir" --render 0 5 2 1 intro \
    | ffmpeg -f rawvideo -pix_fmt bgra -s 2880x1800 -r 60 -i - out.mp4
  ```

- `VEIN_LANG=en`：以英文启动（等价于点击顶栏 `EN`）

## 安全模型

- **两步确认**：`移至回收站` → `确认移至回收站`，或批量勾选后先进入审阅列表
- **目录身份核对**：扫描时记录 `FolderId`（卷号、文件号、修改时间），移动前再次核对；目录在扫描后被替换、不可访问或身份缺失时拒绝执行并提示重新扫描。≥ 1 MB 的普通文件同样记录文件身份并在移入回收站前核对
- **失败分类**：`recycle_problem(code)` 把 C 侧返回码译为界面提示：`5` 权限不足、`32` 被占用、`-3` 内容受保护/Shell 中止、`-1` 用户取消、`-2` 身份变化、其余 `recycle-failed:错误码`
- **可移除范围**：仅限记录了身份的文件夹或 ≥ 1 MB 的文件；根目录、Git worktree、`Trash` 分类不可直接移除（保护与当前视图/筛选无关）；普通文件在两步确认后进入回收站，可随时恢复
- **可撤销**：通过 Windows 回收站删除，使用 `IFileOperation`（`FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING`）；若无法进入回收站会返回错误并在界面提示，不会静默永久删除；长路径通过 Shell PIDL 逐级组合送入回收站
- **权限不足**：移入前先对目标请求 `DELETE` 权限做预检；无权限（如 `Program Files` 下的受保护目录）时显示“权限不足”并保留目录，不再误报“已取消”。界面提供`以管理员身份重新打开`按钮（UAC 提权后打开原根目录，拒绝或失败时保留提示）；若目录内有子项无法删除导致 Shell 中止，提示内容受保护或被占用，同样提供提权重试。取消 UAC 保持“未获得管理员权限”，目录不会被移动
- **硬链接**：同一文件的多个名字共享一份物理字节；`≥ 1 MB` 的每个名字都会显示并标明硬链接，可分别移入回收站。移除一个名字时字节归属自动转移给剩余名字，全部名字删除后才从统计中扣除
- **缓存保护**（与上游同步）：`CACHEDIR.TAG` 必须通过头部与目录项身份校验；遇到被跳过的 reparse point / 云端占位条目时保护祖先缓存；扫描不完整（存在被拒目录）时其中的缓存不进入可清理列表
- **Git 保护**：裸仓库（`HEAD`/`refs`/`objects`）按 Git 目录处理；缓存内的独立 checkout 不保护同级缓存；`.git` 大小写变体同样识别
- **分类边界**：`Cargo.toml` 仅普通文件生效（目录不生效）；CMake 构建排除非文件 Cargo 标记；Windows 大小写不敏感卷上的 `TARGET` 别名通过卷标志（`FILE_CASE_SENSITIVE_INFO`）判断
- **路径大小写**：Windows 项目根目录判断对 `AppData`、`Windows`、`Program Files` 等做大小写不敏感排除

## 开发与测试

```sh
blood check                    # 0 错误
blood lint *.blood             # 0 警告
blood test vein_tests.blood    # 运行单元测试
blood build -o vein.exe
powershell -ExecutionPolicy Bypass -File installer\verify-a11y.ps1   # 对真实窗口做 UIA 无障碍检查
```

- 测试覆盖：布局（squarify）、分类规则、筛选、worktree、Win32 扫描器、`CACHEDIR.TAG`、目录/文件身份核对（句柄级 `FileIdInfo`/`FileBasicInfo`）、文件类型与计数累计、硬链接别名归因与移除、重复检测（内容分组、同大小不同内容、零字节文件）、重复清理（保留选择、硬链接、受保护路径、部分失败、刷新）、移除后子树清理与焦点上移、worktree/Trash/保护规则、路径/大小写规则、快捷键动作、自更新版本与状态处理

## 目录

```text
vein/
├── README.md / README.zh-CN.md  英文与中文文档
├── main.blood          入口、窗口初始化、扫描线程、文件夹选择/拖放、离屏渲染、回收站/资源管理器/剪贴板调用
├── scan.blood          Windows 原生高速扫描器（Win32 目录批读 + 失败回落）
├── windows.blood       路径/UTF-16/时间/大小写/别名辅助
├── disk.blood          磁盘模型：分类、角色、缓存保护、目录身份
├── bloat.blood         15 类回收规则、Windows 项目根判断、Cargo 别名
├── map.blood           矩形树图布局（squarify）
├── flow.blood          3D 流体布局与追踪
├── app.blood           状态机、消息与后台任务
├── bulk.blood          批量勾选、审阅与回收站任务
├── dups.blood          重复文件检测：大小分组、SHA-256 比对、会话内哈希缓存与保护检查
├── settings.blood      保存语言、上次文件夹、窗口大小与保护规则，原子写入（%LOCALAPPDATA%\\Vein\\settings.txt）
├── look.blood          界面绘制与中英文文案
├── liquid.blood        HLSL 材质着色器与材质标记
├── shots.blood         离屏帧导出（intro / flow / dupes）
├── worktrees.blood     Git worktree 检查与建议
├── log.blood           本地诊断日志（%LOCALAPPDATA%\\Vein\\logs\\vein.log，512 KB 轮转）
├── recycle_win.c       Windows Shell C shim（IFileOperation + 长路径 PIDL、回收站打开/清空、拖放目标、文件夹选择器、盘符枚举、权限预检与 UAC 重开）
├── update.blood        自更新状态、Release 版本比较与 FFI 封装
├── update_win.c        Windows 更新工作线程（WinHTTP Release 查询、安装包下载、SHA-256 校验、启动安装器）
├── window_win.c        Windows 窗口外观（暖黑标题栏、水滴图标）与 GUI 子系统入口
├── installer/          Inno Setup 安装脚本、品牌资源、版本信息脚本、build.ps1、MFT 对照脚本 verify-mft.ps1 与 UIA 无障碍验证脚本 verify-a11y.ps1
├── CODE_SIGNING.md     签名状态、构建来源、校验方式与隐私说明
├── vein_tests.blood    单元测试
├── package.blood       包清单（FFI 符号、依赖）
├── workspace.blood     workspace 成员
├── docs/               windows-feasibility.md、upstream.md、screenshots/
├── .github/            CI、Issue / PR 模板、CODEOWNERS 与 Dependabot
├── CONTRIBUTING.md     开发环境、提交规范与审查流程
├── CODE_OF_CONDUCT.md  Contributor Covenant 2.1 行为准则
├── SECURITY.md         漏洞报告渠道、支持版本与安全边界
├── CHANGELOG.md        版本变更记录
└── third_party/blood/  vendored Blood pkg/ui 与依赖（含本地 Windows 材质补丁，见 docs/upstream.md）
```

## 文档

- [README.md](README.md) — English README
- [docs/windows-feasibility.md](docs/windows-feasibility.md) — 原版深度分析与 Windows 移植可行性
- [docs/upstream.md](docs/upstream.md) — 上游版本基线、Blood 补丁清单、下次同步步骤
- [docs/winget.md](docs/winget.md) — WinGet 包清单、首次提交步骤与后续版本自动更新
- [docs/benchmarks.md](docs/benchmarks.md) — NTFS MFT 与 Win32 Walker 扫描性能及准确度基准
- [CODE_SIGNING.md](CODE_SIGNING.md) — 签名状态、构建来源与 SHA-256 校验方式
- [CONTRIBUTING.md](CONTRIBUTING.md) — 开发环境、测试要求、提交规范与审查流程
- [SECURITY.md](SECURITY.md) — 漏洞报告渠道、支持版本与安全边界
- [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) — 社区行为准则
- [CHANGELOG.md](CHANGELOG.md) — 版本变更记录

## 已知限制

- macOS 专属路径规则（`/Library`、`.app`/Xcode 等）在 Windows 上不会命中；`~/.Trash` 名称规则仍保留（`C:\Users\*\ .Trash` 若存在也会归入 `Trash` 并受保护）；回收站操作条的`清空回收站`会明确提示永久删除
- hard link：同一文件的多个名字只计一份字节；≥ 1 MB 的每个名字都会显示并标明硬链接，可分别移除（字节自动归属剩余名字）；小于 1 MB 的硬链接只参与所在文件夹统计，不单独显示
- 本地盘符上超过 `MAX_PATH`（260）的长路径支持扫描、浏览与移入回收站（Shell PIDL 逐级组合）；UNC 长路径回收不受支持；回收失败会在界面提示原因，受管理员保护的目录可一键以管理员身份重新打开重试
- worktree 在线检查依赖 PATH 中的 `git`/`gh`；未找到或网络不可用时对应状态显示为不完整，不阻塞扫描与清理
- 盘符列表、文件夹选择器、拖放目标、回收站操作条与文件夹操作依赖 Windows Shell；打开/清空回收站、选择文件夹或定位失败会在界面提示
- 上游 Leech 持续更新；每周定时 CI（`.github/workflows/upstream-sync.yml`）会检查新提交并创建/更新 `upstream-sync` Issue 提醒，代码移植仍需按 `docs/upstream.md` 手动完成
- 更新检查需要访问 GitHub Releases；离线或检查失败时顶栏显示重试（启动检查保持静默），不阻塞扫描与清理
- 界面与状态测试位于 `vein_tests.blood`；vendored `pkg/ui` 自带测试未纳入默认运行
- 通用磁盘查看阶段 A：一次一个根目录（用盘符按钮或总览页切换；总览首页按已完成的全盘扫描汇总各盘卡片，暂不支持跨盘迁移）；最大文件列表下限 1 MB、上限 200 项；空间类型按扩展名归并；NTFS MFT 加速在管理员下默认用于本地 NTFS 盘符根目录，子文件夹可在总览页开启“子目录 MFT”或加 `--mft` 开启（直读整卷 MFT 有固定耗时，中小子目录用 Walker 更快；非 NTFS 或非管理员扫描自动回退 Win32 枚举，`--walker` 强制关闭 MFT）；暂无内容搜索；右键菜单项由安装版的可选任务添加，或便携版执行 `vein --context-menu install` 添加（`remove` 移除）。
- 重复文件检测对同大小候选先用首尾 64 KiB SHA-256 预筛，仅对 >128 KiB 的剩余可疑文件完整计算哈希（完整哈希在会话内按卷号、文件 ID、大小和修改时间缓存）；每组按硬链接集合只显示一份物理副本；运行中的重复扫描可取消并保留已找到的分组；失败或受保护的副本会留在组内以便重试，而不是被丢弃
- 非交互式 `--scan --json` 输出紧凑扫描摘要（含 `mode`：`"mft"` 或 `"walker"`）；`--walker` 强制使用 Win32 目录枚举，`--mft` 开启子目录 MFT；`--duplicates --json` 列出重复组及每一份路径。两者都不会打开窗口
- 仅提供 Windows 构建；Linux/其他平台未维护

## 参与贡献

欢迎提交 Bug、功能建议与 Pull Request：

- 开发环境、测试要求与提交规范见 [CONTRIBUTING.md](CONTRIBUTING.md)
- 社区行为准则见 [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)
- 安全问题请勿公开提交 Issue，按 [SECURITY.md](SECURITY.md) 私下报告
- 用户可见变更见 [CHANGELOG.md](CHANGELOG.md)
- 提交 Issue 时会自动显示 Bug 报告 / 功能建议模板；提交 PR 时请填写模板中的验证与安全检查项

## 许可

- 本项目移植并复用 [Leech](https://github.com/cyriltovena/leech)（MIT）的架构与设计，`LICENSE` 为原项目许可；vendored Blood 代码许可见 `third_party/blood/LICENSE`；发行包中附 `THIRD_PARTY_NOTICES.md` 汇总第三方许可。
