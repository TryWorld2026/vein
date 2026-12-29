# 参与贡献

感谢考虑为盘脉 Vein 做贡献。本文档说明开发环境、验证要求、提交规范与审查流程。

## 开始之前

- 先搜索已有 [Issues](https://github.com/TryWorld2026/vein/issues) 与 [Pull Requests](https://github.com/TryWorld2026/vein/pulls)，避免重复。
- 小型修复和文档改进可以直接提交 PR；较大的功能、界面重构、清理范围变化或安全模型调整，请先开 Issue 讨论方案。
- **安全漏洞不要公开提交 Issue**，请按 [SECURITY.md](SECURITY.md) 私下报告。
- 参与本项目即表示同意遵守 [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)。
- 在公开 Issue、PR、截图和日志中隐去个人路径、用户名、文件内容、令牌等敏感信息。

## 开发环境

- Windows 10/11 x64，显卡支持 Direct3D 12 与 DirectComposition
- [Blood](https://github.com/anomalyco/blood/releases) `0.0.25` 工具链（CI 使用该版本）
- 可选：Inno Setup 6（构建安装包）、`git` 与 `gh`（Git worktree 检查功能）
- vendored `pkg/ui` 已包含在 `third_party/blood/`，无需单独安装

## 构建与测试

在仓库根目录运行：

```sh
blood check
blood test vein_tests.blood
blood build -o vein.exe
./vein.exe . --time
```

提交前至少确认：

- `blood check` 无错误
- `blood test vein_tests.blood` 全部通过
- `blood build -o vein.exe` 成功，且 `./vein.exe . --time` 能完成扫描
- 涉及安装器或发布脚本时，运行 `powershell -ExecutionPolicy Bypass -File installer/build.ps1`（需要 Inno Setup 6）
- 涉及界面或无障碍时，运行 `powershell -ExecutionPolicy Bypass -File installer/verify-a11y.ps1`（UIA 检查真实窗口按钮名称、语言切换与忙碌态开关）
- 涉及 MFT 或扫描器时，在管理员 PowerShell 中运行 `powershell -ExecutionPolicy Bypass -File installer/verify-mft.ps1 -Root <目录> -Strict -Runs 1`（`-SkipAdminCheck` 仅校验回退契约）

额外要求：

- **界面或交互变更**：在本机 Windows 上手动验证，并在 PR 中附截图或录屏。
- **清理、回收站、路径或权限变更**：必须覆盖边界场景（两步确认、身份核对、回收站失败、权限不足、长路径、受保护目录等），并在 `vein_tests.blood` 中补充或更新可重复的测试。应用不得静默永久删除文件。
- **界面文案**：所有新增文案需同时提供中文与英文（`look.blood` 的 `tr()`），保持中英对照。
- **第三方代码**：`third_party/blood/` 是上游 Blood 的裁剪副本。非必要不要改动；确需本地补丁时保持最小 diff，并在 [docs/upstream.md](docs/upstream.md) 记录原因与文件。
- **生成物与发布**：不要提交 `vein.exe`、`dist/`、`.blood/` 等生成物，不要手动修改 Release 资产。Release 由维护者推送 `v*` 标签后通过 CI 构建、写入版本信息并生成 `SHA256SUMS.txt`。
- **版本号**：除非维护者要求，不要在功能 PR 中修改版本号。
- **CHANGELOG**：用户可见变更请在 PR 描述中说明，由维护者在发布时汇总到 [CHANGELOG.md](CHANGELOG.md)。

## 提交规范

- 从最新 `main` 创建主题分支，例如 `fix/recycle-permission`、`feat/browse-filter`、`docs/contributing`。
- 提交信息采用 Conventional Commits 风格，常用前缀：`fix:`、`feat:`、`docs:`、`test:`、`refactor:`、`chore:`、`ci:`；一条提交聚焦一个主题。
- 避免把重构与行为变更混在同一个 PR；保持 diff 聚焦，便于审查。
- 不要包含密钥、个人数据、未脱敏截图或来源不明的二进制文件。
- 贡献按项目 [MIT 许可](LICENSE) 发布。

## 审查与发布

- 所有 PR 需要维护者审查并通过 CI（`windows` job）后才能合并。
- 维护者可能要求补充测试、拆分变更或调整安全行为说明。
- 签名状态与校验方式见 [CODE_SIGNING.md](CODE_SIGNING.md)。当前 Release 不提供 Authenticode 签名；所有 Release 由 GitHub Actions 从仓库中已审查的提交生成，不接受未审查的本地二进制。

### 维护者流程

- `main` 已启用分支保护（含 `enforce_admins`）：所有改动（含版本号与 CHANGELOG）都通过 PR 合入，禁止直接推送与 force push。
- PR 需要与 `main` 同步并通过 `windows` 检查；可使用 `gh pr merge --auto --squash` 在检查通过后自动合并。
- 合并后在工作区的 `main` 上于合并提交打 `v*` 标签并推送，触发 Release 工作流。
