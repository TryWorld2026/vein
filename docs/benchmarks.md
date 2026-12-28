# 扫描性能与准确度基准（NTFS MFT vs Win32 Walker）

本文件记录在开发机真实磁盘上测得的默认扫描速度与准确度，便于回归对比和向用户说明 MFT 加速的边界。所有数据都可以用仓库自带脚本复现：

```powershell
# 需要管理员 PowerShell（读取真实 $MFT）
powershell -ExecutionPolicy Bypass -File installer\verify-mft.ps1 -Root C:\ -Strict -Runs 1 -ReportJson bench-c.json
powershell -ExecutionPolicy Bypass -File installer\verify-mft.ps1 -Root C:\Users -Strict -Runs 1 -ReportJson bench-users.json
```

脚本在同一目录上先后运行真实 MFT（`--mft`）与 Win32 目录枚举（`--walker`），对比文件数、文件夹数、拒绝计数、总字节、可回收字节与全部清理项（路径与体积）。

## 环境

| 项目 | 值 |
|---|---|
| CPU | 13th Gen Intel Core i5-13500H（12 核 / 16 线程） |
| 内存 | 15.5 GB |
| 系统 | Windows 11 专业工作站版 10.0.26300 |
| 构建 | Blood 0.0.25；`v0.2.6` + MFT 重解析点修复（提交 `047f458`） |
| 权限 | 管理员（启用真实 `--mft` 路径） |
| 日期 | 2026-12-28 |

## 结果

| 扫描根 | 模式 | 耗时 | 文件 | 文件夹 | 字节 | 可回收字节 | 清理项 |
|---|---|---:|---:|---:|---:|---:|---:|
| `C:\`（整卷，约 94 万文件） | MFT | 6.42 s | 939,878 | 187,233 | 111.71 GB | 2.12 GB | 180 |
| `C:\` | Walker | 16.60 s | 941,362 | 187,215 | 111.99 GB | 2.12 GB | 180 |
| `C:\Users`（约 55 万文件） | MFT | 6.64 s | 554,258 | 70,119 | 33.85 GB | 2.11 GB | 175 |
| `C:\Users` | Walker | 3.45 s | 554,243 | 70,119 | 33.84 GB | 2.11 GB | 175 |

## 解读

- **整卷扫描**：MFT 直读 `$MFT` 约 **2.59×** 于 Walker（6.42 s 对 16.60 s）。文件/文件夹数在脚本默认 0.3% 容差内（两次扫描相隔十几秒，NTFS 元数据与实时变动会造成少量差异），可回收字节完全一致，清理项数量一致。
- **固定成本**：读取整卷 `$MFT`（约 100 万条 FILE 记录，跨多个区间）约需 6.4 s，与目标子树大小无关。因此中等规模的子目录（如 `C:\Users` 55 万文件）MFT 反而比 Walker 慢；这也是子目录默认走 Walker、仅在总览页开启“子目录 MFT”或显式 `--mft` 时才使用 MFT 的原因。
- **硬链接归属**：`C:\` 对比中有 2 个清理项（含 1,136 个硬链接的 uv 虚拟环境 `.venv-docx`、`.venv-html-to-docx`）体积口径不同——同一文件硬链接到多个目录时，MFT 与 Walker 的遍历顺序不同，首个“归属”清理项可能不同。单独扫描这两个目录时两种模式逐字节一致（各 27,031,195 bytes）。
- **合成夹具**：CI 的 `MFT equivalence (elevated)` 步骤在小型夹具上做 `-Strict` 零容差对比（250 文件 / 32 目录，含硬链接、junction、>260 字符长路径、含空格与特殊字符/非 ASCII 的文件名、隐藏文件、空文件、≥1 MiB 大文件以及 `node_modules` 清理项），MFT 与 Walker 完全一致。
- **尚未做**：未在同机与 WizTree / TreeSize 等商业工具对比（本机未安装）。竞品对比需要安装第三方工具并在相同根目录、相同热/冷缓存条件下分别统计耗时与峰值内存。
