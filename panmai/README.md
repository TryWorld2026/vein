# 盘脉 · Vein

Windows 平台的磁盘空间可视化与清理工具，以原版 [Leech](https://github.com/cyriltovena/leech)（macOS · Blood + Metal）为效果基准，使用 Blood 实现。

- 界面以中文为主，可切换英文（顶栏 `EN/中` 按钮，或启动时设 `VEIN_LANG=en`）
- 目标平台：Windows 10/11 x64
- 技术栈：Blood 0.0.21 + vendored `pkg/ui`（Win32 / DirectComposition / Direct3D 12 / DirectWrite / UIA）

## 截图

| 地图（液体血管） | 3D 流体检视 |
|---|---|
| ![map](docs/screenshots/map.png) | ![flow](docs/screenshots/flow.png) |

## 功能

1. 扫描时实时绘制的矩形树图（squarified treemap），Win32 `GetFileInformationByHandleEx` 批量读取，多线程扫描
2. 材质着色器：血液/液体质感（`vessel_fs` 血管液面 + 波动、`halo_fs` 光晕、`flow_fs` 3D 流体追踪），HLSL 在运行时由 `d3dcompiler_47.dll` 编译注册到 UI 材质管线
3. 3D 剖切追踪视图（`3D` 按钮 / 拖动旋转 / 点击追踪，可用 `--render ... flow` 无窗口导出帧）
4. 15 类可回收空间分类（Node / Rust / Flutter / Python / Go / Java / Caches / Packages / Models / Trash / Tree 等），最小体积、未修改时长筛选，路径搜索
5. 回收站清理：单个文件夹或批量勾选 → 审阅确认 → `SHFileOperationW` 移入 Windows 回收站（可撤销，不直接删除）；清理前核对目录身份（卷号/文件号/修改时间），目录在扫描后被替换则拒绝并提示重扫
6. 卡片操作与快捷键：`打开`（`Ctrl+O`）、`复制路径`（`Ctrl+Alt+C`），`Esc` 返回上级
7. 安全保护（与上游同步）：裸 Git 仓库及其它 checkout 受保护；`CACHEDIR.TAG` 需校验头与目录项；跳过 reparse point / 云端占位条目时保护祖先缓存；扫描不完整（有被拒目录）时其中的缓存不可清理；Windows 大小写不敏感目录中的 `TARGET` 别名与项目根目录判断
8. Git worktree 检查：本地 Git 状态，或通过 `gh` 查询 GitHub PR 合并状态；只读检查，建议保留或可移除
9. 语言：中文 / English（`tr()` 逐条对照）
10. `--time` 扫描计时与 `--render` 离屏帧导出，用于回归和性能验证

## 构建与运行

```sh
cd panmai
blood check
blood test vein_tests.blood
blood build -o vein.exe
./vein.exe                 # 默认扫描 %USERPROFILE%
./vein.exe "D:\some\dir"   # 扫描指定目录（C:\ 会按整盘模式显示容量条）
```

- 退出：`Esc` 或关闭窗口
- CLI 参数：
  - `--time`：不打开窗口，打印扫描耗时、节点数与被拒目录数
  - `--render <from_s> <to_s> <speed> <every> <mode> [args]`：离屏渲染并把 RGBA 帧写到 stdout（1440×900×4 字节/帧），`mode` 为 `intro` / `flow` / 其他脚本模式
  - `VEIN_LANG=en` 使用英文界面

## 目录

- `main.blood` — 入口、Win32 窗口初始化、扫描线程、离屏渲染、回收站/资源管理器调用
- `scan.blood` — Windows 高速扫描器（Win32 目录批读 + 失败回落）
- `disk.blood` / `bloat.blood` — 磁盘模型、分类规则与回收建议
- `map.blood` / `flow.blood` — 矩形树图布局与 3D 流体追踪
- `app.blood` / `bulk.blood` / `worktrees.blood` — 状态机、批量审阅、worktree 检查
- `look.blood` — 界面绘制（含中英文文案）
- `liquid.blood` — 材质着色器（HLSL）与材质标记
- `shots.blood` — 离屏帧导出
- `recycle_win.c` — 回收站 C shim（`blood_vein_recycle`）
- `windows.blood` — 路径/UTF-16/时间辅助
- `vein_tests.blood` — 36 个测试（布局、分类、筛选、worktree、扫描器、目录身份、缓存保护等）
- `third_party/blood/` — vendored Blood `pkg/ui` 与依赖（MIT），见 [docs/upstream.md](docs/upstream.md)

## 文档

- [docs/windows-feasibility.md](docs/windows-feasibility.md) — 原版深度分析与 Windows 移植可行性
- [docs/upstream.md](docs/upstream.md) — 上游版本基线、Blood 补丁清单与同步步骤

## 许可

本项目移植并复用 [Leech](https://github.com/cyriltovena/leech)（MIT）的架构与设计，`LICENSE` 为原项目许可；vendored Blood 代码许可见 `third_party/blood/LICENSE`。
