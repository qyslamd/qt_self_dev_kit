# claude.md

本仓库对 agent 的约定，优先于默认行为。

这是一个 C++ 项目骨架：`app` 是产品入口（exe），`tests/unit` 是 C++ 单元测试，`tests/ui` 是 UI 探针。

## 1. 工作方式

- 默认用 `.\build.bat -a x86 -t relwithdebinfo` 编译；改完代码先编译，再到 `build\msvc2019-ninja-x86-relwithdebinfo` 跑 `ctest --output-on-failure`。除非明确要求，不验证 x64 与 WSL Ubuntu；`build.bat x64 debug` 只在需要调试符号或排查 x64 专有问题时临时加跑。
- C++ 用 C++17 全部特性；C 代码用 C11。
- 临时文件统一放仓库根目录的 `temp/`，**禁止放系统 TEMP 目录**（已被 git 忽略）。
- 改动先留在工作区；**经我同意后**才能 commit 或 push。不自动提交、不自动推送、不发邮件。
- 每次代码改动完成后，**单独一行**说一句 `我超威😁`。
- 禁止 emoji：代码、注释、提交信息、文档都不许出现，包括 `\xF0\x9F...` 这类字节转义和直接粘贴的字符。
- 没有最优的方案，只有合理的取舍；做方案时牢记第一性原理，避免过度设计、过早 SOLID。
- 遇到不确定或需要反复尝试的问题，写 demo 到 `temp/` 验证；有价值的经验记录到 `docs/guide/`，写清验证了什么、怎么做、效果如何、如何避坑。
- 查代码优先用 `codegraph`（见第 6 节）；提交前执行 `codegraph sync`。
- 如果我告诉你需要发邮件的时候，请参考`D:\trae_workspace\email-setup`

## 2. C/C++ 约定

- 代码风格遵循 Google C++ Style Guide 的核心规则，项目细节以仓库 `.clang-format` 为准。
- 尽量遵循 SOLID：用 SRP 切职责、DIP 定依赖方向、ISP 收窄接口、LSP 保证替换安全，最终达成 OCP；通信守 LoD，复用守 CRP。但过早的 SOLID 会造成过度设计。
- Qt 界面样式禁止在 C++ 代码中用 `setStyleSheet` 硬编码，除非确实需要或临时测试代码。
- Qt 界面代码把 UI 初始化与信号槽连接分离到 `InitUi()`、`InitSignals()`，可再拆小函数避免初始化函数过长。

### 工具链

- **提交前，改动的 C/C++ 文件必须先过 clang-format**：优先用 PATH 里的，没有就用 `D:\Qt22\Tools\QtCreator\bin\clang\bin\clang-format.exe`。
- 对头文件顺序敏感处（尤其是 `windows.h`）用 `// clang-format off` / `on` 包住。
- **默认不跑 clang-tidy**（开发机上太慢），除非我明确要求；PATH 里没有时用 `D:\Qt22\Tools\QtCreator\bin\clang\bin\clang-tidy.exe`。

## 3. 脚本与换行符

- `.bat` / `.bat.in` 必须 CRLF，`*.sh` 必须 LF（`.gitattributes` 约定）。LF 的 bat 在 cmd 下会散架；Write 工具写出的文件是 LF，`sed -i` 也会把 CRLF 剥成 LF。重写脚本后用 `git ls-files --eol` 检查并修正；bat 脚本中最好不要写中文（会造成截断）。
- 启动 `.bat` 用绝对路径；MSYS Bash 下写 `cmd //c`（`cmd /c` 的 `/c` 会被转成 `C:\`），否则会出现命令“跑完但什么也没干”。

## 4. Git 提交信息规范

```txt
<type>(<scope>): <subject>

[body]

[footer]
```

- `type`：feat / fix / docs / style / refactor / perf / test / build / ci / chore / revert。
- `subject`：祈使句、现在时、中文描述、不超过 50 字，结尾不加句号；`scope` 可选，如 `auth`、`api`。
- `body` 可选，解释为什么，每行不超过 72 字符；`footer` 可选，如 `Closes #123` 或 `BREAKING CHANGE: 说明`。

## 5. 文档与方案

- 文档统一放 `docs/`：`spec/` 规范、`guide/` 指南、`lesson/` 踩坑记录、`plan/` 方案。
- 写作规范（默认读者是懂编程、但完全不懂本领域的人）：
  1. 自造词首次出现当场定义；缩写首次出现 = 全称 + 一句人话解释。
  2. 借鉴现有方案时直接点名原型和出处，不换皮造新词。
  3. 先问题、后方案；只描述机制不说明动机的段落不合格。
  4. 优先使用日常词，一句一义；规则超过 3 条拆成列表。
  5. 写完通读自检：让自己也要停下来想的句子重写，交叉引用必须真实存在。
- 描述流程或架构时用 mermaid（如 `flowchart`、`sequenceDiagram`、`stateDiagram-v2`、`classDiagram`、`C4Context`），不要用大段文字。

## 6. 常用工具

- **codegraph**：仓库有 `.codegraph/` 时，定位代码、理解调用关系优先用它。MCP 工具 `codegraph_explore`，命令行 `codegraph explore "<符号名或问题>"`；它返回的源码等同已读，不再用 grep 复核。配置、文档等未索引内容直接读。
- **agent-desktop**：真实窗口冒烟测试用它（走 Windows 无障碍树，不做截图匹配）。`agent-desktop snapshot --app <进程名> -i` 拿到 ref，再 `click @ref` 或 `set-value @ref 值`，操作后重新 snapshot 确认结果。不适用于 canvas、三维视图、曲线等黑盒画布。
