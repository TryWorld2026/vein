# 更新日志

本项目的显著变更记录在此文件中。格式参考 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)，版本号遵循 [语义化版本](https://semver.org/lang/zh-CN/)。

## [0.2.1] - 2026-12-27

### Added

- **重复文件检测**：新增 `重复` 视图，按大小分组后用 SHA-256 比对全部同大小候选，内容相同的文件成组按可释放空间排序；可打开一组选择保留副本，其余移入回收站（受保护文件夹与 `.git` 元数据会被拒绝，硬链接名称随物理副本一起处理，扫描后被修改的文件会被拒绝）；离开视图后自动重新扫描刷新磁盘图
- **重复文件命令行**：`vein --duplicates ROOT [--json]` 输出重复组与路径；`--render` 新增 `dupes` 模式用于离屏截图/视频
- **测试**：新增重复检测分组、清理流程（保留选择、硬链接、部分失败、受保护路径、消失后刷新）3 项，测试总数 62 → 65

### Changed

- **扫描队列**：扫描输出通道改为有界队列（64 批）并对取消后的队列进行排空，避免慢消费时积压并防止工作线程阻塞
- **扫描器**：新增 `Scan.collect_files` 全量文件收集模式（每条目携带路径、大小与卷/文件 ID），供重复检测使用
- **性能**：移除 64 KB 目录缓冲区的 `Copy`，避免 FFI 调用与结构复制时的整块拷贝

## [0.2.0] - 2026-12-27

### Added

- **保护文件夹**：卡片上的`保护`/`取消保护`按钮，保护规则按路径持久化到设置文件 `protect=`，保护文件夹及其子项不可移入回收站
- **文件夹身份**：身份核对改为卷序列号 + 文件 ID（`FileIdInfo`），目录内容变化后不再因修改时间误阻止移除；重扫同一目录仍校验身份
- **命令行**：`--version`、`--scan ROOT`、`--scan ROOT --json`
- **诊断日志**：`%LOCALAPPDATA%\Vein\logs\vein.log`，超过 512 KB 轮转为 `vein.log.old`
- **安装版右键菜单（可选）**：安装向导可选为文件夹及文件夹空白处添加“用盘脉打开”（HKCU，卸载时移除）
- **便携版右键菜单**：`vein --context-menu install|remove` 为当前用户添加或移除文件夹与文件夹空白处的右键菜单项（HKCU，不写系统目录）
- **CI**：增加 `blood lint` 检查与 `--version` 冒烟测试

### Changed

- **扫描**：工作线程 8 → 16；≥ 1 MB 文件走 `CreateFileW` 直读快速路径；长路径目录使用 `\\?\` 扩展长度句柄；只为需要的条目拼接路径
- **性能**：搜索输入 0.12 秒防抖；实时扫描期间布局重算节流（视图增长 2% 或 0.6 秒）；静止动画跳过帧计算；移除逐项线性查找为别名索引
- **稳定性**：设置文件改为原子写入（临时文件 + 替换）；任务拆分为多个工作线程，慢速 `git`/`gh`/更新检查不再阻塞删除、定位与提权
- **文档**：README 补充保护、日志、命令行、右键菜单说明；测试计数 59 → 62
- **测试**：新增诊断日志轮转回归测试（超过 512 KB 时旧日志移到 `vein.log.old`，新文件只留新行）

## [0.1.11] - 2026-12-26

### Added

- 自更新：启动时与顶栏检查 GitHub 最新 Release；发现新版后显示更新按钮，下载安装包并按 `SHA256SUMS.txt` 校验，确认校验通过后静默安装并重启
- 新增更新版本比较与状态测试（测试总数 58 → 59）

## [0.1.10] - 2026-12-26

### Added

- 面包屑折叠菜单：路径层级过多时点击 `… ›` 展开被折叠的父级目录，可直接跳转到任一层级；再次点击、点击空白或按 `Esc` 收起
- 新增面包屑折叠菜单测试（测试总数 57 → 58）

## [0.1.9] - 2026-12-25

### Added

- 扫描可取消：扫描进度实时显示文件数、文件夹数、已读逻辑字节与耗时；`取消扫描` 停止读取并保留已找到的部分结果
- 回收站操作条：右侧面板显示回收站项目数与逻辑占用，可打开回收站或经两步确认清空（永久删除），移动/清空后自动刷新统计
- 文件夹选择与拖放：顶栏 `选择文件夹…` 打开系统选择器，拖入文件夹也可切换扫描根目录；盘符列表支持可移动盘与 RAM 盘
- 记住上次文件夹、界面语言与窗口大小，写入 `%LOCALAPPDATA%\Vein\settings.txt`；首次启动跟随 Windows 显示语言
- 新增扫描取消、设置读写、文件夹选择与回收站操作测试（测试总数 51 → 57）

### Fixed

- 扫描期间拖入新文件夹会立即切换扫描根目录；后台操作进行中拖入会给出提示；拖入文件或无效内容会立即刷新提示，扫描期间也能在底栏看到提示
- 回收站读取失败时明确显示不可用，不再误显示为空回收站；清空回收站在独立工作线程中初始化 COM，避免部分系统上清空失败
- 窄窗口下文件夹选择、盘符、搜索与布局切换控件自适应收缩，避免重置按钮出现时挤出面板

### Changed

- README 改为以英文为主，同时提供中文版 `README.zh-CN.md`；安装包同时包含中英文 README

## [0.1.8] - 2026-12-25

### Added

- 补齐标准开源项目文件：贡献指南、行为准则、安全策略、Issue / PR 模板、变更日志与仓库自动化配置

### Changed

- 升级 Blood 工具链到 `0.0.23`（CI 使用同版本）
- 签名状态说明更正：[CODE_SIGNING.md](CODE_SIGNING.md) 记录 SignPath Foundation 申请未通过、当前 Release 不提供 Authenticode 签名，以及构建来源与 SHA-256 校验方式

### Fixed

- 同步 Leech Windows 修复：整盘容量条区分逻辑大小与卷使用量；跳过子目录不再把扫描根目录标为系统目录；Trash 内含 Git checkout 时仍保留 Trash 条目

### Security

- 启用 GitHub 私密漏洞报告、依赖与密钥扫描相关仓库设置（由仓库配置管理，不改变应用行为）

## [0.1.7] - 2026-12-25

### Added

- 推送 `v*` 标签后，CI 自动检查、测试、构建、写入版本信息、生成 `SHA256SUMS.txt` 并创建 GitHub Release
- 安装包与 Release 资产附带 `LICENSE`、`THIRD_PARTY_NOTICES.md`（以及后续的 `CODE_SIGNING.md`）

### Fixed

- 修正 `vein.exe` 的文件版本与产品版本元数据，使其与安装包版本一致（`0.1.7`）
- 修正 README 命令行 `ROOT` 参数说明（省略时默认扫描 `%USERPROFILE%`），补充 SHA-256 校验与 SmartScreen 提示

## [0.1.6] - 2026-12-25

### Changed

- 底栏补充三个视图的用途说明：浏览（全部文件）、清理（15 类可重建内容）、树（只读检查 Git worktree 分支与 PR）

## [0.1.5] - 2026-12-24

### Fixed

- 恢复浏览地图单击文件夹直接进入，不再需要先点「进入」；仍支持 `Ctrl+点击` 文件夹选中后移至回收站，进入文件夹后右侧顶部也可直接移除当前文件夹

## [0.1.4] - 2026-12-24

### Fixed

- 修复受管理员保护的文件夹被误报“已取消移到回收站”：权限不足时明确提示原因并保留文件，可在界面内以管理员身份重新打开后重试
- 区分正常回收、取消 UAC 与批量失败的提示

## [0.1.3] - 2026-12-24

### Changed

- 安装器默认勾选并创建桌面快捷方式（`盘脉 Vein.lnk`）

## [0.1.2] - 2026-12-24

### Fixed

- 修复 D 盘安装版文件夹删除入口不明显的问题

### Changed

- 浏览模式地图点击直接选中文件夹/文件，可在卡片中进入文件夹或两步确认移至回收站

## [0.1.1] - 2026-12-24

### Added

- Inno Setup 安装包 `Vein-Setup-0.1.1.exe`：暖黑品牌样式、图标与品牌色、开始菜单 / 桌面快捷方式、卸载入口
- CI 自动构建 Windows 安装包

### Changed

- `vein.exe` 以 GUI 子系统启动，不再弹出控制台窗口；标题栏改为暖黑配色并显示水滴图标
- 便携版 `vein.exe` 仍可直接运行

## [0.1.0] - 2026-12-24

首个公开版本：通用磁盘浏览 / 清理 / Git worktree 三视图，液体显示与 3D 流体检视。

### Added

- **扫描**：Win32 批量读取、固定盘切换、类型统计、最大文件 Top 200
- **安全清理**：两步确认、句柄级 `FileIdInfo` + `FileBasicInfo` 身份核对、`IFileOperation` 回收站（长路径 PIDL 支持、失败不静默永久删除）、worktree / Trash / 根目录保护
- **硬链接**：每个 ≥ 1 MB 名字独立显示与移除，字节归属自动转移
- **界面**：中英双语、3D 材质 HLSL 管线、离屏渲染与计时参数
- **质量**：`blood check` 0 错误、41 项测试通过

[Unreleased]: https://github.com/TryWorld2026/vein/compare/v0.2.1...HEAD
[0.2.1]: https://github.com/TryWorld2026/vein/compare/v0.2.0...v0.2.1
[0.2.0]: https://github.com/TryWorld2026/vein/compare/v0.1.11...v0.2.0
[0.1.11]: https://github.com/TryWorld2026/vein/compare/v0.1.10...v0.1.11
[0.1.10]: https://github.com/TryWorld2026/vein/compare/v0.1.9...v0.1.10
[0.1.9]: https://github.com/TryWorld2026/vein/compare/v0.1.8...v0.1.9
[0.1.8]: https://github.com/TryWorld2026/vein/compare/v0.1.7...v0.1.8
[0.1.7]: https://github.com/TryWorld2026/vein/compare/v0.1.6...v0.1.7
[0.1.6]: https://github.com/TryWorld2026/vein/compare/v0.1.5...v0.1.6
[0.1.5]: https://github.com/TryWorld2026/vein/compare/v0.1.4...v0.1.5
[0.1.4]: https://github.com/TryWorld2026/vein/compare/v0.1.3...v0.1.4
[0.1.3]: https://github.com/TryWorld2026/vein/compare/v0.1.2...v0.1.3
[0.1.2]: https://github.com/TryWorld2026/vein/compare/v0.1.1...v0.1.2
[0.1.1]: https://github.com/TryWorld2026/vein/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/TryWorld2026/vein/releases/tag/v0.1.0
