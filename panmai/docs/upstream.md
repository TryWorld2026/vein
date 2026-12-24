# 上游同步记录

Vein 是 [Leech](https://github.com/cyriltovena/leech) 的 Windows 移植，并依赖 Blood 的 `pkg/ui`。
本文件记录同步时的上游版本与本地补丁，方便下次对齐上游。

## 当前基线

| 上游 | 版本 / 提交 | 位置 |
|---|---|---|
| `cyriltovena/leech` | `main` @ `6be0d4ef`（2026-12 最新） | 纯逻辑与界面代码移植到 `panmai/*.blood` |
| `anomalyco/blood` | `main` @ `5103af7e` | 裁剪 vendored 到 `third_party/blood/pkg/`（`abi`、`verify`、`ui`、`ui.{authority,doc,handoff,render_plan,tokens}`） |

## 同步 Leech 上游

1. `git clone --depth 1 https://github.com/cyriltovena/leech "$TEMP/leech-ref"`。
2. 对照上游改动逐文件移植：`app`、`bloat`、`bulk`、`disk`、`flow`、`look`、`map`、`shots`、`worktrees`、`scan`、`liquid`、`main`、`*_tests`。
3. 命名空间由 `leech` 改为 `vein`，包名 `vein`，入口 `vein.main`。
4. `scan.blood` 为 Windows 原生实现（`GetFileInformationByHandleEx` 批量读取，失败回落到 `std.sys.Fs`），保持不变。
5. `liquid.blood` 的着色器需维护 MSL（上游）与 HLSL（Windows）两套；HLSL 入口为 `vessel_fs` / `halo_fs` / `flow_fs`，通过 `MaterialHost` 注册到 `pkg/ui`。
6. 本地差异：默认根目录 `%USERPROFILE%`、`windows_root` 路径规范化、回收站接入（`recycle_win.c` + `RecycleHost`）、`VEIN_LANG=en` 语言开关、i18n `tr()`。
7. 跑 `blood check`、`blood test vein_tests.blood`、`blood build`，并 GUI 冒烟（地图/3D/回收站）。

## 同步 Blood vendored 包

1. 稀疏克隆上游：`git clone --depth 1 --filter=blob:none --sparse https://github.com/anomalyco/blood.git`，
   `git sparse-checkout set std pkg/ui pkg/abi pkg/verify`（`pkg/ui` 自带 `authority`、`doc`、`handoff`、`render_plan`、`tokens` 子包）。
2. 覆盖 `panmai/third_party/blood/pkg/{abi,verify,ui}`，更新 `workspace.blood` 成员列表与 `third_party/blood/LICENSE`。
3. 重新应用 Windows 材质补丁（仅 3 个文件；与上游 diff 约 180 行）：
   - `pkg/ui/win/d3d12_win.c`：为材质着色器增加独立 PSO 管线（`material_pso[8]`、`MAT_VS_SRC`、`MAT_PS_PRELUDE`、`quad_pso_for`、`ui_gpu_register_material`、`compile_hlsl`）。`DrawCB`/`QuadInst` 维持与上游 ABI 一致。
   - `pkg/ui/win/shell_win.c`：`blood_ui_register_material` 返回槽位号 `1..8`（失败返回 0），与上游 `liquid.blood` 的 `Skin.register` 契约一致。
   - `pkg/ui/win/ui_win.h`：声明 `ui_gpu_register_material`。
4. `blood check` + `blood build`，用 `./vein.exe "$DIR" --render 0.2 0.33 10 5 flow`（stdout 应为帧数 × W×H×4 字节）验证着色器编译成功。
