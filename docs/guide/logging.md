# 日志系统

## 结论

日志能力分成两层，核心不依赖 Qt，界面不绑定宿主：

- `src/logging/log_*`：Qt-free 核心（`log_core`、`log_pattern`、`log_redactor`、`log_types`），
  负责级别、格式、滚动文件、保留清理、启动期缓冲和脱敏，只链 spdlog 与标准库。
- `src/logging/log_store/qt_log_sink/logger`：Qt 桥，负责路径计算、配置热更新、
  `qInstallMessageHandler` 与线程安全历史存储。
- `src/logging/log_panel`：可选日志面板（普通 `QWidget`）；应用把它按需挂在 `logs` 页面。

验证过的内容：

- 启动早于 `Logger::Init()` 的 `qWarning` / `LOG_*` 进入启动缓冲，Init 时带原始时间戳
  与 `[启动期]` 标记回放，不丢配置迁移等早期线索；
- 修改 `log/level`、`log/format/*`、`log/redact` 即时生效，文件滚动参数重启生效；
- 日志文件默认在 `AppLocalDataLocation/logs/<应用名>.log`，可用 `log/dir` 覆盖，不引入
  日志专用环境变量；
- 日志面板支持级别/模块/文本/正则过滤、大小写、跟随末尾、复制、清空、打开目录；
  清空只影响面板，关闭再打开从 `LogStore` 快照回放；
- 设置页「日志」分类提供完整格式开关编辑器（七项复选框 + 恢复默认）与文件策略；
- 敏感信息（password / token / Authorization / 命令行凭据 / URL 密码）在进入任何 sink
  前统一脱敏为 `***`；启动缓冲同样脱敏。

## 配置

键定义在 `src/config/config_defs.h`，默认值随 `ConfigManager` 一起注册；完整表格见
`docs/guide/config.md`。常用项：

- `log/level`：`debug / info / warn / error / fatal`，默认 `info`，非法值回落 `info`；
- `log/dir`：空表示默认目录；非空相对路径以 `AppLocalDataLocation` 为基准；
- `log/redact`：默认 `true`；仅配置文件或 `--set log/redact=false` 可临时关闭，
  设置页不提供关闭按钮；
- `log/format/time|level|thread|module|source|func|message`：七项格式开关，即时生效；
- `log/max_file_size`、`log/max_file_count`、`log/keep_days`：重启生效，保留清理只删当前
  应用前缀的 `.log`。

示例：

```bat
run_qsdk_gallery.bat --set log/level=debug --set log/format/thread=true
run_qsdk_gallery.bat --set log/dir=logs/custom
```

## 启动与关闭顺序

1. `app/qsdk_gallery/main.cpp` 设好 organization/applicationName 后先调用
   `Logger::InstallMessageHandler()`，让配置迁移等早期 Qt 警告进入启动缓冲；
2. `QApplication`、`ConfigManager` 与 `--set` 覆盖就绪后调用 `Logger::Init()`，随后记录
   版本、Qt 版本、配置文件/日志目录与命令行（经脱敏）；
3. 退出时记录退出日志并调用 `Logger::Shutdown()`。

## 脱敏与异常退出

- 脱敏由核心 `RedactingSink` 包装所有 sink（文件、控制台、UI 历史），启动缓冲也走同一套
  默认规则；规则表见 `src/logging/log_redactor.cpp`。
- 正常退出 `Flush()` + `Shutdown()`；Qt fatal 记录后 flush 再 `abort()`。
- `Logger::WriteEmergencyRecord(reason, detail)` 用固定栈缓冲和已打开 fd 写
  `<应用名>-crash.log`，不分配内存、不取 spdlog 锁；硬崩溃只保证这条紧急记录，不保证
  异步队列中尚未落盘的普通日志。

## 日志面板与设置页

- 首页卡片「日志」打开 `logs` 页面（`LogPanel`）；设置页「日志」分类的「打开日志面板」
  也切到该页；
- 面板控件 objectName：`log-level-*`、`log-module-filter`、`log-search-edit`、
  `log-regex-button`、`log-case-button`、`log-follow-button`、`log-copy-button`、
  `log-clear-button`、`log-open-dir-button`、`log-count-label`；
- 面板正文使用固定宽度字体 + 当前界面字体链作为回退（拉丁字符等宽、中文跟随
  `appearance/ui_font`），应用字体切后即时刷新；
- 输出按级别着色：Debug 用 `ink_muted`、Info 用 `ink`、Warn 用 `md3.warning`、
  Error/Fatal 用 `md3.error`（Fatal 加粗），颜色取自主题令牌，深浅主题即时跟随；
- 设置页控件 objectName：`settings-log-level`、`settingsLogFmtTime` … `settingsLogFmtMessage`、
  `settings-log-format-reset`、`settingsLogKeepDays`、`settingsLogMaxSize`、
  `settingsLogMaxCount`；「等级示例日志」五个按钮 `settings-log-test-debug/info/warn/error/fatal`
  可一键输出五档示例日志，方便肉眼核对等级配色（Debug 需先把日志级别切到 Debug）；
- 关键路径日志：启动/退出、页面打开与关闭、funq 服务/拾取开启、修改需重启配置、
  页面不存在/创建失败等，方便从日志面板追问界面行为；
- 面板/设置页的 UI 探针见 `tests/ui/probe_logs.py`。
