## 变更说明

<!-- 说明这个 PR 解决什么问题、如何实现，以及关联的 Issue（例如 Closes #123）。 -->

## 变更类型

- [ ] 修复（fix）
- [ ] 新功能（feat）
- [ ] 文档 / 工程配置（docs / chore）
- [ ] 重构 / 性能（refactor / perf）
- [ ] 测试（test）

## 验证

- [ ] `blood check` 无错误
- [ ] `blood test vein_tests.blood` 全部通过
- [ ] 已构建并运行 `./vein.exe . --time` 冒烟
- [ ] 涉及界面或交互：已在本机 Windows 手动验证，并附截图或录屏
- [ ] 涉及清理 / 回收站：已验证两步确认、身份核对、回收站路径与权限不足等失败场景
- [ ] 涉及安装器或发布脚本：已运行 `installer/build.ps1` 验证

请粘贴关键命令输出或测试结果：

```text

```

## 安全与兼容性

- 是否改变删除范围、身份校验、路径处理、权限提升或对外联网行为？如有，请说明影响与防护。
- 是否引入新依赖、更新 `third_party/blood/`，或修改 `package.blood` / FFI 符号？

## Checklist

- [ ] 已阅读 [CONTRIBUTING.md](CONTRIBUTING.md) 并遵守 [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)
- [ ] 变更聚焦，未包含生成物、个人路径、密钥或无关格式化
- [ ] 新增界面文案同时提供中文与英文
- [ ] 如修改了 `third_party/blood/`，已在 [docs/upstream.md](docs/upstream.md) 记录原因与补丁
- [ ] 我同意本次贡献按项目 MIT 许可发布
