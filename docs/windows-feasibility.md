# 原版深度分析与 Windows 移植可行性

参考版本：cyriltovena/leech `main`（2026-12-23，MIT，4,064 行 Blood，15 个文件）。
分析环境：Windows 11 x64，`blood 0.0.21`（store 含 `std`、`pkg/ui`），`pkg/ui` 源码检出于 `anomalyco/blood` HEAD。

## 1. 原版架构

```mermaid
flowchart TB
    Scan["scan.blood<br/>getattrlistbulk 并行扫描"] --> Disk["disk.blood<br/>目录树 / 去重 / 分类 / 筛选"]
    Disk --> Map["map.blood<br/>squarify + 液体物理 Cell.flow"]
    Disk --> Flow["flow.blood<br/>3D 图层 / 仿射投影"]
    Disk --> Work["worktrees.blood<br/>git + gh 检查"]
    Disk --> Bloat["bloat.blood<br/>15 类缓存识别"]
    Disk --> Bulk["bulk.blood<br/>回收站批量清理"]
    Map --> Look["look.blood<br/>ui.View 绘制"]
    Flow --> Look
    Look --> Liquid["liquid.blood<br/>3 个 MSL 自定义材质"]
    App["app.blood<br/>状态机 / 布局 / msgs"] --> Look
    App --> Flow
    App --> Bulk
    Main["main.blood<br/>窗口循环 / 通道 / 后台作业"] --> App
    Main --> Scan
    Shots["shots.blood<br/>--render 帧脚本"] --> App
```

### 模块清单

| 文件 | 行数 | 职责 | 移植性质 |
|---|---:|---|---|
| `scan.blood` | 276 | `getattrlistbulk` 并行目录扫描，每批 512 条或 30ms 产出 `Batch` | **重写**：Win32 FFI |
| `disk.blood` | 322 | 节点树、乱序父节点合并、祖先字节传播、bloat/worktree 保护、筛选测量 | 直接复用 |
| `map.blood` | 253 | `squarify` 布局、最小面积/最大分区常量、液体波动 `Cell.flow`、命中测试 | 直接复用 |
| `flow.blood` | 166 | 3D 图层栈、仿射平面、展开动画 | 直接复用 |
| `liquid.blood` | 423 | 注册 3 个 Metal 片段着色器（`vessel_fs` / `halo_fs` / `flow_fs`），失败时回退平面矩形 | **重写**：HLSL + D3D12 管线注册 |
| `look.blood` | 768 | 全部界面绘制：顶栏、面板、树图、标签、底栏、筛选器 | 复用 + 字体/中文/英文文案改造 |
| `app.blood` | 597 | 状态机、消息枚举、窗口布局、扫描合并预算 5ms、亿级字节格式化 | 复用 + i18n |
| `bloat.blood` | 110 | 15 类缓存识别（标记位 + `classify` 规则） | 复用 + Windows 规则 |
| `bulk.blood` | 67 | 批量回收到废纸篓的审阅与执行状态 | 复用 + 中文文案 |
| `worktrees.blood` | 113 | 本地 git 状态 + GitHub PR 检查，结论判定 | 复用 + 路径/命令适配 |
| `shots.blood` | 151 | `--render` 帧导出、演示脚本回放 | 复用（依赖 headless 渲染） |
| `main.blood` | 176 | 入口、参数、通道、后台线程、窗口事件循环 | 复用 + Windows 动作 |
| `leech_tests.blood` | 631 | 纯逻辑/布局/扫描测试 | 大部分复用 |
| `package.blood` | 11 | 依赖 `ui`（固定 rev）与 `ui.tokens` | 重新配置 |

### 关键机制

- **扫描**：`std.tasks.parallel_for(2..8 线程)`，通过 `Channel<Work>` 工作窃取；`getattrlistbulk` 一次返回名称、大小、修改时间、inode、link count、APFS clone id。结果以 `Batch` 流入主线程，主线程每帧最多花 5ms 合并，保证动画流畅。
- **实时树图**：`map.blood` 按面积 `MIN_AREA=70`、`MAX_PARTS=160`、递归深度 8、间隙 5/3/2pt 划分；每个 `Cell` 有浅水波三模态物理（重力 700、波速 `sqrt(g*k*tanh(k*deep))`），过渡/缩放/泳动都是纯 CPU 计算后每帧 `paint_rect`。
- **液体质感**：`liquid.blood` 中 3 段 MSL（`vessel_fs` 玻璃管/水面/气泡/血液颜色/选中高亮，`halo_fs` 光晕，`flow_fs` 3D 平面），通过 `blood_mac_register_material(host, slot, source, entry)` 注册到 `paint_rect.material = 1..3`。注册失败自动回退纯色矩形。
- **3D 视图**：`flow.blood` 把当前路径拆成最多 3 层嵌套平面，进行仿射投影和 0.82s 展开动画；`shots.blood` 的 `intro` 与 `script` 提供了逐帧演示与验收基准。
- **工作区检查**：`worktrees.blood` 只用 `git` 与 `gh` 命令行（6s/10s 超时），检查锁、冲突标记、上游偏离、PR 状态，给出 "Keep"/"Review for removal" 结论。

## 2. Windows 差异逐项

| 能力 | 原版实现 | Windows 方案 | 风险 |
|---|---|---|---|
| 目录枚举 | `getattrlistbulk`（名称+大小+时间+inode+link+clone 一次取回） | `FindFirstFileExW`（`FIND_FIRST_EX_LARGE_FETCH`）或 `NtQueryDirectoryFile` FFI；`GetFileInformationByHandle` 取 file index / link count | 中：FFI 结构体布局需仔细；NTFS 无 APFS clone，克隆共享统计需放弃（改为 0 或 hardlink 近似） |
| 云占位/稀疏/重解析点 | `DATALESS` 标志跳过；跳过挂载卷 | `FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS` 跳过；跳过 `FILE_ATTRIBUTE_REPARSE_POINT`（junction/symlink）避免环路 | 低 |
| 卷空间 | `statfs` | `GetDiskFreeSpaceExW` FFI | 低 |
| 路径根 | `/System/Volumes/Data` 特殊处理 | 盘符枚举（`GetLogicalDriveStringsW`）+ "此电脑"根视图；路径统一规范化 | 中：原代码大量用 `/` 拼接（`below`、`last_part`、`chain_name`、`/worktrees/` 判定） |
| 回收站 | `/usr/bin/trash` | `IFileOperation`（`FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING`）；超长路径通过 Shell PIDL 逐级组合构造 `IShellItem` | 中 |
| 定位文件 | `/usr/bin/open -R` | `explorer.exe /select,"path"` | 低 |
| 字体 | New York 衬线（macOS 私有字体） | 随包分发宋体/思源宋体（数字与品牌）+ 微软雅黑 UI 字体；DirectWrite 支持 `FACE_USER` | 低 |
| 自定义着色器 | Metal MSL + `blood_mac_register_material` | **`pkg/ui` Windows 后端没有材质管线注册 API**（`win/d3d12_win.c`、`win/shell_win.c` 中零处 material/register）；需给 `pkg/ui` 打补丁或 fork：在 D3D12 后端增加按 slot 创建 PSO、动态/离线编译 HLSL，并把 3 段 MSL 移植为 HLSL | **高：最关键风险点** |
| 无材质时的表现 | — | `paint_rect.blood` 文档明确：后端无材质管线时回退普通矩形；即不做补丁界面仍可用，但**失去血液/水波/光晕质感** | 与"效果一致"目标冲突，必须解决 |
| 扫描无权限 | `denied` 计数 + "全盘访问"提示 | 同样累计 `ERROR_ACCESS_DENIED`；文案改为权限提示 | 低 |
| Git/gh | `/usr/bin/git`、`core.hooksPath=/dev/null`、`/worktrees/` | `std.sys.command("git")` 走 PATH；hooksPath 用 `NUL` 或去掉；分隔符兼容 `\` | 低 |
| 缓存规则 | `Library/Caches`、`.Trash`、Pods、Xcode 等 macOS 规则 | 保留跨平台规则（node_modules/target/Cargo/Gradle/Maven/pip 等），新增 Windows 规则（`%LOCALAPPDATA%\Temp`、NuGet、pnpm/npm/yarn 缓存、Visual Studio 缓存等）；删除 macOS 专属项 | 中：属于平台语义，非 1:1 |
| 中英切换 | 全英文硬编码，无 i18n | 抽 `lang.blood` 文案表（中/英），启动读取设置；字体需支持中文 | 低-中 |
| 构建 | `blood build leech.main --release`，固定 toolchain 0.0.20 / ui rev `cad111e0` | 本地 `blood 0.0.21`；Windows 上 `blood toolchain` 下载不可用（`BLOOD_TOOLCHAIN=local`）；`pkg/ui` 需用打了材质补丁的 fork | 低-中 |
| 帧导出 | `--render` 走 headless 表面输出 BGRA | `pkg/ui/win/shell_win.c` 导出 `blood_ui_*`（open/present_frame/font/screenshot/read_pixels），需实测 `SurfaceMode.Headless` 路径 | 低 |

## 3. 可行性结论

**可以做到与原版一致的效果**，前提是接受"扫描层重写 + `pkg/ui` Windows 后端补材质管线"这两项工作。其余 ~70% 代码可直接复用。

| 阶段 | 内容 | 可行性信心 |
|---|---|---|
| M0 | 在本机跑通 `pkg/ui` Windows 后端最小窗口（含 `blood_ui_open` / 事件 / `present_frame` / headless 截图） | **已验证**：`vein.exe` 编译 13.6s，窗口 900×600 打开，D3D12 + DirectWrite 中文「盘脉」显示正常；headless 截图待验证 |
| M1 | Win32 扫描层 + `disk` 逻辑 + 测试（`--time` 无窗口模式） | 高 |
| M2 | 界面静态复刻 + 中英 i18n + 字体（`--render` 对比原版帧） | 高 |
| M3 | 实时扫描合并、`map` 液体波动、3D `flow` 视图 | 高 |
| M4 | `liquid` 三段着色器在 D3D12 上 1:1 还原 | 中：需要 fork/补丁 `pkg/ui`，把 `register_material` 接到 D3D12 PSO，MSL→HLSL |
| M5 | 回收站、定位、worktree/GitHub 检查、Windows 缓存规则 | 中 |

## 4. 验收方式

1. `--time`：扫描同一棵测试目录树，与原版对比文件数/字节数/耗时。
2. `--render`：固定帧脚本导出画面，与原版 `docs/leech.png` 及帧脚本逐帧对比布局与着色。
3. 实机交互：PTY/桌面手动走查窗口缩放、点击下钻、3D 拖拽、清理流程。
4. 单元测试：移植 `leech_tests.blood` 的纯逻辑部分，并补充 Windows 扫描层测试。
