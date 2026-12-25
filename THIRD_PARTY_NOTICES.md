# Third-Party Notices / 第三方许可说明

Vein（盘脉）包含或移植了以下开源项目的代码：

## Leech

- 项目：<https://github.com/cyriltovena/leech>
- 用途：Vein 的架构、逻辑与界面代码以 Leech 为基准移植到 Windows。
- 许可：MIT License。完整许可与版权声明见本发行包中的 `LICENSE`（与 Leech 上游许可一致）。

## Blood（vendored `/ third_party/blood`）

- 项目：<https://github.com/anomalyco/blood>
- 用途：使用 Blood 编译器构建，并复用 `pkg/ui`（含 `ui.tokens` 等）的 Win32 / DirectComposition / Direct3D 12 / DirectWrite / UIA 平台层。
- 许可：MIT License，全文如下（也见 `third_party/blood/LICENSE`）：

```text
MIT License

Copyright (c) 2026 Anomaly

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
