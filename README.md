# Blood 重构项目

![盘脉 · Vein](panmai/docs/screenshots/map.png)

每个产品一个独立子文件夹，互不混放。

| 目录 | 产品 | 说明 |
|---|---|---|
| [`panmai/`](panmai/README.md) | 盘脉 · Vein | Windows 磁盘空间可视化与清理（Blood + `pkg/ui`），效果基准为 Leech |

## 约定

- 一个项目一个文件夹；目录名用 ASCII（Blood 包名与构建路径要求），界面/产品名可用中文
- 临时试验与验证产物放在项目目录内或系统临时目录，不留在根目录
- 每个项目自带 `README.md` 记录目标、构建命令与当前阶段
