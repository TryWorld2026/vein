# 上游同步记录

Vein 是 [Leech](https://github.com/cyriltovena/leech) 的 Windows 移植，并依赖 Blood 的 `pkg/ui`。
本文件记录同步时的上游版本与本地补丁，方便下次对齐上游。

自动提醒：`.github/workflows/upstream-sync.yml` 每周一（UTC 03:20）及手动触发时读取下表中的 Leech 基线提交，与 `cyriltovena/leech@main` 对比；若有新提交会创建或更新一个带 `upstream-sync` 标签的 Issue（同步完成后更新基线并关闭该 Issue）。代码移植仍为手动流程。

## 当前基线

| 上游 | 版本 / 提交 | 位置 |
|---|---|---|
| `cyriltovena/leech` | `main` @ `3726081e`（2027-01-01，已评估 120 个提交） | 纯逻辑与界面代码移植到仓库根目录 `*.blood` |
| `anomalyco/blood` | 工具链 `0.0.25`（CI 与 `workspace.blood` 固定）；vendored 包基线 `5103af7e`（0.0.22 时期；默认分支现为 `dev`） | 裁剪 vendored 到 `third_party/blood/pkg/`（`abi`、`verify`、`ui`、`ui.{authority,doc,handoff,render_plan,tokens}`） |

## 2027-01-01 上游同步评估（0ce413d1 → 3726081e）

已评估上游 120 个提交 / 64 个文件；本次只并入与 Vein 架构契合的缺陷修复，不引入平台专属、重复实现或纯功能增量：

- `30f24a2` / `0bf0927`（选择性移植）：worktree 的 GitHub origin 尾部斜杠识别、git status 警告/超时/不完整结果与 detached HEAD 判定；保留 Vein 的 PATH `git`/`gh` 调用。
- `ab77cf4` / `8a14ccc`（适配）：部分扫描的 `skipped` 计数、面板与 `--time` 提示、不完整 worktree 过滤；保留 Vein 原生 MFT/walker 与中英文 i18n。

未移植：Windows Direct3D 着色器（`direct3d.blood`/`packaging/material_windows.c`）、文件夹选择器、Transfusion 自动更新、NTFS 缓存复核、Cargo target 配置解析、图标/版本资源等——Vein 已有等价或更完整的本地实现，或属于新功能；macOS/Linux 打包、菜单栏、Vulkan/WGSL 与站点/CI 变更不适用。

## 2026-12-25 同步记录（6134bd2b → 0ce413d1）

已并入的 Leech Windows 修复：
- `1c8d52b8`：区分逻辑扫描大小与卷使用量；`look.blood` 的 `tube_widths()` 在 Windows 整盘容量条不再叠加逻辑大小，面板与 `--time` 增加说明
- `a2fc3b49`（测试 `3c090ee6` 适配为根目录 skipped 单元测试）：跳过子目录只标记祖先不完整，不把根目录标成 `SYSTEM`
- `13692484`：Trash 内含 Git checkout 时仍保留 Trash 条目，不因 Git 过滤隐藏大小

未移植：`691af1a8`（macOS 大文件审查与移入 Trash；Vein 浏览模式已有文件移除）；其余为站点/文档/CI/发布说明。测试 48 → 51 项。

Blood：工具链升级到 `0.0.23` 并验证 `blood check` / `blood test` / `blood build`；vendored `pkg/ui` 仍基于 `5103af7e`，未整体同步。Blood 默认分支现为 `dev`，`v0.0.23` 相对该基线有 101 个 `pkg/ui` 提交，且本地补丁涉及文件均被上游修改，后续按需评估。

## 2026-12 同步记录（6be0d4ef → 6134bd2b）

已并入的 Leech 更新：
- 安全：清理前用 `FolderId`（卷号/文件号/修改时间）核对扫描时的目录，路径被替换则拒绝并提示重扫；`OpenFolder` / `CopyPath` 动作与 `Ctrl+O` / `Ctrl+Alt+C` 快捷键
- 扫描：`CACHEDIR.TAG` 校验头与目录项身份；跳过挂载/云占位条目（Windows 上为 reparse point/cloud attributes）时保护祖先缓存；不完整扫描中的缓存不进入可清理列表
- 分类：裸 Git 仓库（`HEAD`/`refs`/`objects`）按 Git 目录处理并保护；缓存内的独立 checkout 不保护同级缓存；`Cargo.toml` 仅普通文件生效；CMake 排除非文件 Cargo 标记；Windows 大小写不敏感的 `TARGET` 别名与 Windows 项目根目录大小写判断
- 测试新增 9 项（共 38 项），适配 Windows（去掉 `ln -s`/`chmod` 依赖，改用磁盘合并与真实文件验证）

保留的本地 Windows 实现（不随上游改）：原生 Win32 快速扫描、HLSL 材质着色器、Windows 回收站（启用）、`%USERPROFILE%` 默认根目录、中英 i18n。

## 本地产品化扩展（Stage A，2026-12）

在保持上游逻辑不变的前提下，Vein 在 Windows 上新增了通用磁盘查看能力（不来自 Leech，需要本地维护）：

- **固定盘切换**：`recycle_win.c` 的 `blood_vein_fixed_drives`（`GetLogicalDriveStringsW` + `DRIVE_FIXED`）与 `main.blood` 的 `DriveHost.fixed_drives`；`Msg.Drive(path)` 切换根目录并重扫。
- **类型与计数累计**：`bloat.blood` 的 `file_type_of` / `type_label`（`TYPE_COUNT = 9` 类扩展名归并）；`scan.blood` 的 `Batch.add_kid_full` 记录每个文件的类型、大小和身份；`disk.blood` 在 `Node` 上累计 `files` / `types` / `identity`，`Disk.remove` 同步扣减，`add_type` / `add_tally` 向上传播；硬链接去重后计入类型；`settle_links` 按字典序最小路径归因，`remove` 将字节转移给剩余别名，别名在各界面标明硬链接。
- **浏览模式**：`app.blood` 的 `browse`（默认 true）、三视图切换（`浏览` / `清理` / `树`）、`Msg.Browse`、`rebuild_big_files`（≥ 1 MB 的前 200 项）；`look.blood` 的 `browse_panel`（文件卡片、空间类型条、最大文件列表）；`Disk.files_in` / `Disk.type_bytes`（最大文件由 `App.big_files` 维护）。浏览模式下地图单击文件夹直接进入（保持丝滑导航），点击文件显示卡片；`Ctrl+点击`（`Msg.SelectAt`）选中文件夹并显示卡片（`移至回收站`两步确认可直接移除文件夹），进入文件夹后右侧顶部也可移除当前文件夹。
- **任意项安全移除**：`Disk.can_remove`（有身份的文件夹或 ≥ 1 MB 文件，排除根、worktree、Trash）；`Bulk.move_folders` / `App.Drain` 统一走 `Disk.trash_job` + `FolderId` 核对。`Disk.is_protected` 独立于视图/筛选保护 worktree 与 Trash 子树；`Disk.remove` 清除整个子树并更新 owner items；`App.after_trash` 将已删子树内的焦点上移并清空选择。
- **回收站安全**：`recycle_win.c` 使用 `IFileOperation`（`FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI | FOF_WANTNUKEWARNING`）；长路径通过 Shell PIDL 逐级组合构造 `IShellItem`；无法进入回收站时返回错误并在界面提示而不是静默永久删除；`same_folder` / `path_identity` 统一通过句柄的 `FileIdInfo` + `FileBasicInfo` 取身份（NTFS/ReFS 一致），零身份 fail-closed。
- **worktree 检查**：`worktrees.blood` 在 Windows 通过 PATH 调用 `git` / `gh`（不再硬编码 Program Files 路径）。
- **测试**：`vein_tests.blood` 扩到 48 项（类型映射、累计与扣减、硬链接别名归因与移除、句柄级身份核对、浏览导航、地图文件夹点击进入与 Ctrl+点击选中移除、文件移除边界、子树清理与焦点上移、worktree/Trash 保护、视图切换等；固定盘列表与回收站 C shim 通过外部工具验证，没有纳入单元测试）。

## 同步 Leech 上游

1. `git clone --depth 1 https://github.com/cyriltovena/leech "$TEMP/leech-ref"`。
2. 对照上游改动逐文件移植：`app`、`bloat`、`bulk`、`disk`、`flow`、`look`、`map`、`shots`、`worktrees`、`scan`、`liquid`、`main`、`*_tests`。
3. 命名空间由 `leech` 改为 `vein`，包名 `vein`，入口 `vein.main`。
4. `scan.blood` 为 Windows 原生实现（`GetFileInformationByHandleEx` 批量读取，失败回落到 `std.sys.Fs`），保持不变。
5. `liquid.blood` 的着色器需维护 MSL（上游）与 HLSL（Windows）两套；HLSL 入口为 `vessel_fs` / `halo_fs` / `flow_fs`，通过 `MaterialHost` 注册到 `pkg/ui`。
6. 本地差异：默认根目录 `%USERPROFILE%`、`windows_root` 路径规范化、回收站接入（`recycle_win.c` + `RecycleHost` + `same_folder` 身份校验）、`VEIN_LANG=en` 语言开关、i18n `tr()`。上游按 macOS 禁用的新快捷键/按钮（`OpenFolder`、`CopyPath`）在 Windows 上保持启用。
7. 跑 `blood check`、`blood test vein_tests.blood`、`blood build`，并 GUI 冒烟（地图/3D/回收站）。

## 同步 Blood vendored 包

1. 稀疏克隆上游：`git clone --depth 1 --filter=blob:none --sparse https://github.com/anomalyco/blood.git`，
   `git sparse-checkout set std pkg/ui pkg/abi pkg/verify`（`pkg/ui` 自带 `authority`、`doc`、`handoff`、`render_plan`、`tokens` 子包）。
2. 覆盖 `third_party/blood/pkg/{abi,verify,ui}`，更新 `workspace.blood` 成员列表与 `third_party/blood/LICENSE`。
3. 重新应用本地补丁（材质 3 个文件 + sealed field accessor 补丁；按 `git diff` 实际行数为准）：
   - `pkg/ui/win/d3d12_win.c`：为材质着色器增加独立 PSO 管线（`material_pso[8]`、`MAT_VS_SRC`、`MAT_PS_PRELUDE`、`quad_pso_for`、`ui_gpu_register_material`、`compile_hlsl`）；注册的源码在 D3D12 设备重建后自动重放，缺失 PSO 的材质 quad 会被跳过而不是回退到 quad 着色器。`DrawCB`/`QuadInst` 维持与上游 ABI 一致。
  - `pkg/ui/win/shell_win.c`：`blood_ui_register_material` 返回槽位号 `1..8`（失败返回 0），与上游 `liquid.blood` 的 `Skin.register` 契约一致。
  - `pkg/ui/win/ui_win.h`：声明 `ui_gpu_register_material`。
  - `pkg/ui/doc/contract.blood`：增加 `Document.snap` 零分配边界对齐 accessor；`pkg/ui/render_plan/contract.blood`：增加 `Fence.serial` accessor；`pkg/ui/editor.blood`、`pkg/ui/routing/ephemera.blood` 及对应测试改用 `Document.rev()` / `to_str()` / `snap()` / `len()`，消除 12 条 `sealed_field_read` 报错。
4. `blood check`（0 错误）+ `blood build`，用 `./vein.exe "$DIR" --render 0.2 0.33 10 5 flow`（stdout 应为帧数 × W×H×4 字节）验证着色器编译成功。
