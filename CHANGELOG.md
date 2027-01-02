# 更新日志

本项目的显著变更记录在此文件中。格式参考 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)，版本号遵循 [语义化版本](https://semver.org/lang/zh-CN/)。

## [0.2.13] - 2027-01-02

### Fixed

- **修复 WinGet 静默安装被“安装模式”对话框阻塞的问题**：`installer/vein.iss` 移除 `PrivilegesRequiredOverridesAllowed` 中的 `dialog`，只保留 `commandline`；此前允许 `dialog` 时，未带 `/SUPPRESSMSGBOXES` 的静默安装会停在安装模式选择框，导致 WinGet 的 `08. Installation Validation` 长时间超时。`/ALLUSERS` 与 `/CURRENTUSER` 仍可通过命令行覆盖。

### Changed

- 版本号升至 `0.2.13`（`package.blood`、安装器脚本、README 中英文、`CODE_SIGNING.md` 同步）。

## [0.2.12] - 2027-01-01

### Fixed

- **worktree 检查更稳健**：识别带尾部 `/` 的 GitHub origin；`git status` 的 stderr 警告或超时不再被当作干净/完整检查，而是保守显示“本地状态不完整 / 检查未完成”；处理 detached HEAD 与无法确认分支，并将缺少 origin 与 Git 失败分开提示。
- **部分扫描报告**：新增跳过条目计数，面板、空地图与 `--time` 输出显示部分扫描的跳过/读取错误统计；Windows 根扫描不完整时不再列出不完整的 worktree 条目。

### Changed

- **上游基线更新**：评估并选择性同步 Leech `0ce413d1` → `3726081e`（120 个提交），仅并入与 Vein 架构契合的缺陷修复；保留原生 MFT/walker、HLSL 着色器、文件夹选择器、更新器与回收站安全模型。
- 文档校正 Blood 工具链基线为 `0.0.25`（与 `workspace.blood` / CI 一致）。

## [0.2.11] - 2026-12-28

### Changed

- 维护版本：自 0.2.10 起无功能性改动，仅将版本号升至 0.2.11 并走完整发布链路（含 HOL Blood 扫描上报与 ECDSA 签名），用于持续端到端验证 0.2.8 起的更新器与分发流程。

## [0.2.10] - 2026-12-28

### Added

- **HOL Blood 扫描接入 CI**：新增 `.github/workflows/blood-scan.yml`，在推送 `main`、推送 `v*` 标签和 PR 时运行 `hashgraph-online/blood-scanner`（action v0.12.2，锁 commit）；启用 `report_to_hol: true` 上报扫描结果（路径、行号、findings，不含文件内容），`v*` 标签的报告会请 HOL 对 release 做独立检查。
- `workspace.blood` 固定 `toolchain: "0.0.25"`；`package.blood` 增加 `version: "0.2.10"`（Blood 编译器据此写入 PE `VERSIONINFO`，与 `stamp-version.ps1` 一致），消除 HOL 扫描的 `TOOLCHAIN_UNPINNED` 与 `VERSION_MISSING` 提示。

### Changed

- 版本号升至 0.2.10（README、CODE_SIGNING 同步）；WinGet 首次提交仍为 0.2.8 清单（`microsoft/winget-pkgs#519474`）。

## [0.2.9] - 2026-12-28

### Changed

- 维护版本：无功能变更，更新版本号并端到端验证 0.2.8 起更新器的 `/AUTOSTART=1` 升级后自动重新打开流程与发布流水线。

## [0.2.8] - 2026-12-28

### Fixed

- **静默安装不再在装完后自动启动程序**：Inno Setup 的 `[Run]` 启动项此前没有 `skipifsilent`，导致 `winget` / MDM 等静默安装后仍会拉起一个 GUI 进程，WinGet 的无人值守安装验证（`08. Installation Validation`）因此超时并判定失败；现仅在交互式安装、或安装器收到内置更新器传入的 `/AUTOSTART=1` 时启动程序，内置更新器 `blood_vein_update_install` 已同步传入该参数，升级后仍会自动重新打开窗口。（旧版 ≤0.2.7 的更新器不传该参数，因此从 ≤0.2.7 升级到 0.2.8 时更新后需手动打开一次；0.2.8 之后的版本自动重开。）
- WinGet 清单增补 `AppsAndFeaturesEntries`（`DisplayName: 盘脉 Vein`），与安装器写入的 ARP 项保持一致。

## [0.2.7] - 2026-12-28

### Added

- **CI 真管理员 MFT 等价性校验**：`windows` job 新增 `MFT equivalence (elevated)` 步骤，在管理员 runner 上用包含硬链接、junction、长路径（>260 字符）、含空格/特殊字符/非 ASCII 名称、隐藏文件、空文件、≥1 MB 大文件与 `node_modules` 清理项的夹具运行 `installer/verify-mft.ps1 -Strict -Runs 1`（真实 `--mft` 路径）；原有 `-SkipAdminCheck` 性能门禁步骤保留，继续验证回退契约。
- **UIA 无障碍验证脚本 `installer/verify-a11y.ps1` 与 CI 步骤**：在隔离的 `%LOCALAPPDATA%` 下启动真实窗口，用 UIA 校验窗口标题、所有按钮的非空无障碍名称、语言切换后名称实时刷新，以及扫描进行中（busy）通过 InvokePattern 点击总览页“子目录 MFT”开关仍能生效并持久化（回归守卫），随后取消扫描并确认窗口正常关闭。
- **WinGet 分发准备**：新增 `docs/winget.md`（`TryWorld2026.Vein` 首次提交清单与步骤），发布 job 新增可选 `Publish to WinGet` 步骤（配置 `WINGET_TOKEN` Secret 后，推送 `v*` 标签自动以 `winget-releaser` 提交更新 PR；未配置时自动跳过）。
- **扫描基准文档**：新增 `docs/benchmarks.md`，记录真实 `C:\` 与 `C:\Users` 上 MFT（6.4 s）对 Walker（16.6 s）的实测耗时、容差与硬链接口径说明，并给出可复现命令。

### Fixed

- **修复 MFT 模式把 junction/重解析点目录当作普通文件夹统计的问题**：`$FILE_NAME` 的 flags 字段不携带 Win32 的 `FILE_ATTRIBUTE_REPARSE_POINT`（`0x400`，目录上为 `0x10000000` 等），v0.2.6 改为优先 `$FILE_NAME` flags 后 MFT 会把 junction 计入文件夹数；现以 `$STANDARD_INFORMATION` 的 `FileAttributes` 为准（`$FILE_NAME` 仅作缺少 `$STANDARD_INFORMATION` 时的回退），并保留 `FILE` 记录头目录位强制写入 `0x10`。夹具严格对比与 `C:\Users` 全量严格对比均通过（junction 在 MFT 与 Walker 两侧一致跳过）。

## [0.2.6] - 2026-12-27

### Added

- **MFT 快扫支持任意本地 NTFS 子目录（`--mft` 显式开启）**：放开本地驱动器路径限制（`mft_root_supported`），C 侧按目标目录的 MFT 记录号筛选子树并按父记录排序，`mft_used` 延至记录全部解析成功后再置位。实测直读整卷 `$MFT` 有固定约 3–8 秒耗时（子目录实测 `E:\CodingXM\ Vein` 5600 文件：MFT 3.0–5.4s 对比 Walker 0.12–0.15s，文件/目录/字节数完全一致），中小子目录反而比 Walker 慢，因此子目录默认仍走 Walker，需要时通过总览页开关、CLI `--mft`（或 `Scan.enable_sub_mft()`）开启；盘符根目录在管理员下默认仍优先 MFT。`installer/verify-mft.ps1` 的 MFT 侧改为显式传 `--mft`，现可直接对比验证子目录（`-Root C:\path\to\dir`）。另补充 `node_modules` 列表不完整（含目录联接重解析点）时不计入清理项的保护逻辑回归测试。
- **总览页子目录 MFT 开关**：总览标题栏新增“子目录 MFT：开/关”切换按钮（`Msg.ToggleSubMft`），通过 `settings.txt` 的 `sub_mft=` 持久化；开启后 GUI 扫描子文件夹且进程为管理员时调用 `Scan.enable_sub_mft()` 走 MFT 直读，非管理员自动回退 Walker。
- **重复文件会话内哈希缓存**：新增 `DupCache`，以 `卷号 + 文件ID + 大小 + 修改时间（秒与纳秒）` 为键缓存预筛哈希与完整 SHA-256（上限 65,536 条，缺失标识的文件不缓存）；GUI 后台查重线程跨扫描共享缓存，重复查重未变更文件不再重复读盘算哈希，文件大小或 mtime 变化自动失效重算。

### Changed

- **Lint 与代码整理**：`github_at` 改用 `GhApiReq` 结构体参数消除 `swappable_str_params`；新增 `blood-lint.json` 放行 `large_copy_struct` 规则（布局/扫描热路径的 `Cell`/`Node`/`Listed` 按值复制是有意设计），CI 根目录 `blood lint *.blood` 零提示输出。
- **每周上游检查 CI**：新增 `.github/workflows/upstream-sync.yml`（每周一 UTC 03:20 及手动触发），对比 `docs/upstream.md` 记录的 Leech 基线与 `cyriltovena/leech@main`，有新提交时创建或更新带 `upstream-sync` 标签的单一 Issue（不自动改代码）。
- README 去掉写死的测试数量，同步更新 MFT 适用范围、查重缓存与上游检查说明。

### Fixed

- **修复扫描进行中无法切换“子目录 MFT”开关的问题**：`App.act` 在 `a.busy` 时的消息白名单漏掉了 `ToggleSubMft`，导致首次扫描期间鼠标点击与无障碍 UIA InvokePattern 调用都被静默忽略；现已加入白名单（仅影响下一次扫描并立即更新按钮文案与持久化设置），补充忙碌态回归测试并在真实窗口 UIA Invoke 下验证通过。

## [0.2.5] - 2026-12-27

### Fixed

- **修复直接读取卷上的 MFT 时未还原扇区尾部 USN 修正（update sequence fixup）的问题**：裸读 `\\.\C:` 返回的每个扇区最后 2 字节是 USN 序列号而非真实数据，未还原则跨扇区边界的文件大小、时间戳等字段被污染（出现超大异常字节数）；现解析 `$MFT` 记录头和每条记录前先校验并还原 USA 修正，校验失败跳过该记录。
- **修复 MFT 扫描把带缓存 `RECALL_ON_OPEN`（`0x40000`）标志的目录/文件整批漏掉的问题**：OneDrive 等云同步目录（如 `C:\Users\<用户>`）在原始 MFT 属性中带有 `0x40000`，而 Win32 实时目录枚举返回的实时属性不带它；原 MFT 沿用 `win_skip` 跳过了这些标志，导致整棵用户目录子树（数十万文件）漏扫；现 `mft_skip` 只跳过真正的重解析点（`0x400`）和离线（`0x1000`）项，与实时目录枚举对齐（`C:\` 全盘实测 177/177 清理项零缺失，可回收字节完全一致）。
- **修正 `installer/verify-mft.ps1` 的对比判定**：`-Strict` 表示清理项零缺失/零多余（`ItemTolerance=0`），数值对比统一使用相对容差而非字节级完全相等；默认文件/目录数容差 `0.003`（覆盖 NTFS 元数据与扫描间实时变动），`denied` 允许绝对差 128（MFT 直读卷不触发目录 ACL 拒绝）；MFT 临时导出文件读取失败时也会清理。

- **修复 MFT 加速扫描漏扫几乎所有文件的问题**：`mft_win.c` 解析 `$FILE_NAME` 时误将文件名长度（1 字节，偏移 `+64`）与命名空间（1 字节，偏移 `+65`）作为 16 位整数合并读取，导致 Win32/POSIX 名称长度被放大 256 倍并全部未通过长度校验（C 盘仅余 1 个文件）；现分别按 `v[64]`、`v[65]` 读取。同时修正最后修改时间偏移：`$STANDARD_INFORMATION` 取 `+8`（原先误读 `+16` 的最后访问时间），`$FILE_NAME` 取 `+16`（原先误读 `+24`），与 Win32 目录枚举的修改时间保持一致。
- **修复 MFT 加速扫描把子目录当成普通文件的问题**：NTFS `$STANDARD_INFORMATION`/`$FILE_NAME` 的 `FileAttributes` 字段不存放 `FILE_ATTRIBUTE_DIRECTORY`（`0x10`）位，原实现直接用该字段判断目录类型，导致 `Windows`、`Users` 等所有子目录被当成文件跳过；现改用 `FILE` 记录头 `flags` 位（bit 1）作为权威目录标志强制写入 `0x10`。
- **修复 MFT 模式下异常目录引用可能导致扫描整数溢出崩溃的问题**：NTFS 陈旧目录项或 MFT 记录号复用可能让目录的父引用形成环，向上累加字节的循环找不到根节点直至溢出；现 MFT 建树通过已访问记录集合和祖先链检查拒绝成环目录，同时 `Disk.add_bytes`/`add_type`/`add_tally` 的祖先遍历加入步数上限兜底。
- **构建工具链升级到 Blood 0.0.25**：CI 安装步骤、README 与开发文档同步更新为 `0.0.25`（已在本地 0.0.25 下通过 lint 与测试验证）。

## [0.2.4] - 2026-12-27

### Added

- **扫描模式可视与 MFT 加速入口**：状态栏标明当前/上次扫描使用 `MFT 加速`/`MFT` 还是 `标准扫描`/`Walker`；非管理员在总览页可点击`以管理员身份加速扫描`/`Enable MFT fast scan`（通过 UAC 在新进程以管理员身份重新打开当前根目录）；`Scan` 新增 `disable_mft()` 与 `used_mft()` 接口
- **全部磁盘总览首页**：无参数启动默认进入总览页（顶栏也有`总览`/`Overview`按钮）；展示所有固定盘的总剩余/总容量、每张盘卡片（扫描状态、MFT 标记、文件数、可清理体积）以及三个明确入口：`浏览`/`清理`/`查重`（分别进入对应视图并扫描该盘；扫描进行中点击会记录意图并在当前扫描结束后执行）；全盘扫描结果自动回填到总览卡片
- **CLI 扫描模式标识与强制回退**：`--scan ROOT --json` 增加 `"mode": "mft" | "walker"` 字段；`--scan ROOT [--walker]` 与 `ROOT --time --walker` 支持强制使用 Win32 目录枚举器，`--time` 输出首行标明 `mode mft` 或 `mode walker`
- **MFT 等价性验证脚本**：新增 `installer/verify-mft.ps1`，在同一目录/卷上分别用 MFT 与 `--walker` 扫描，对比文件/目录/拒绝计数、总字节、可回收字节及清理项路径与体积，报告平均耗时与加速比；支持 `-Strict`、`-SkipAdminCheck`（供 CI 验证脚本本身）和 `-ReportJson`，非管理员默认返回退出码 2
- **测试与 CI**：测试总数为 73（新增非管理员加速提权守卫、总览三模式路由与意图挂起、总览卡片扫描统计回填及离屏渲染）；CI Smoke test 校验 `--walker` JSON 模式，性能门禁步骤用 `-SkipAdminCheck -Strict` 验证 `verify-mft.ps1`

## [0.2.3] - 2026-12-27

### Added

- **NTFS MFT 快速扫描**：以管理员身份扫描驱动器根目录时直接读取 `$MFT`（支持驻留/非驻留 `$DATA`、扩展属性、数据流与元数据记录跳过），非管理员、子目录扫描或其他文件系统自动回退到 Win32 扫描器
- **磁盘总览**：浏览页显示各固定磁盘的已用/总容量与剩余空间，点击切换磁盘，清理与定期刷新
- **按子目录查重**：浏览页`查重`按钮只扫描当前选中目录；重复页显示当前范围并提供`整盘查找`按钮
- **Release 校验和签名**：发布流程用 ECDSA P-256 为 `SHA256SUMS.txt` 生成 `SHA256SUMS.txt.sig`，内置更新器验签后才信任校验和并下载安装包；缺失或签名无效分别返回明确错误
- **扫描性能门禁**：CI 在每次构建后扫描 2000 文件样本，超过 15 秒即失败

### Fixed

- 修复发布构建中校验和与安装包可能被替换而无法检测的问题（通过签名校验和）
- 补充 `mft_win.c` 元数据记录过滤与编译告警修复

## [0.2.2] - 2026-12-27

### Added

- **取消重复扫描**：重复文件扫描面板新增取消按钮，取消后保留已找到的分组并标明扫描被取消；命令行与界面测试新增取消与预筛覆盖，测试总数 65 → 68
- **清空回收站后校验**：清空后比较卷的可用空间，报告实际释放字节、此前回收站占用，以及空间未增加时的提示（不假定回收站大小一定转化为可用空间）

### Changed

- **重复文件预筛**：对 >128 KiB 的同大小候选先计算首尾 64 KiB 的 SHA-256，只有相同前缀的候选才完整哈希，减少 I/O
- **扫描首批输出**：扫描器在首次批次达到 4 条目或 64 文件后立即发送，让窗口更早显示结果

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

[Unreleased]: https://github.com/TryWorld2026/vein/compare/v0.2.2...HEAD
[0.2.2]: https://github.com/TryWorld2026/vein/compare/v0.2.1...v0.2.2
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
