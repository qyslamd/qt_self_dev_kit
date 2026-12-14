# 配置与设置页

## 结论

配置框架移植自 eph205 的 `src/app/core/config`：`QSettings(INI)` 后端 + 注册默认值 +
命令行一次性覆盖 + 变更信号。设置页把常用的几项做成了 UI，写入同一份配置。

验证过的内容：

- `--set appearance/theme=dark --set appearance/accent=#B91C1C` 启动后
  主题变深、强调色变红，设置页「配置来源」能看到这两条覆盖
- 设置页改外观三项，界面当场变，不弹重启提示条
- 改 funq 的两个键才需要重启，内容区浮出提示条

## 配置项

定义在 `src/app/core/config/config_defs.h`：

| 键 | 默认值 | 说明 |
| --- | --- | --- |
| `appearance/theme` | `light` | `light` / `dark`，重启生效 |
| `appearance/accent` | `#0F766E` | 强调色 hex，设置页只能选内置预设，重启生效 |
| `appearance/color_scheme` | `auto` | `auto` = 主题与强调色推导；其余为内置方案 id（如 `night-neon`），重启生效 |
| `appearance/tab_position` | `top` | `top`（标签进标题栏，Chrome 风格）/ `left`（左侧可收起抽屉，悬停展开），即时生效 |
| `appearance/tab_appearance` | `chrome` | `chrome`（圆角胶囊）/ `puzzle`（拼图块），即时生效 |
| `appearance/custom_tooltip` | `true` | 自绘提示气泡；关掉回退到系统默认，即时生效 |
| `appearance/banner_anchor` | `top` | 横幅组贴内容列顶部还是底部，即时生效 |
| `appearance/banner_growth` | `down` | 新横幅加在组内下方还是上方，即时生效 |
| `ui/scale_index` | `0` | 界面缩放：0 跟随系统，1..4 依次 125%/150%/175%/200%，重启生效 |
| `dev/funq_enabled` | `false` | 内嵌 funq 测试服务端开关，重启生效 |
| `dev/funq_port` | `9001` | funq 端口，只监听 127.0.0.1 |

配置文件默认在
`%LOCALAPPDATA%/<组织名>/<应用名>/config/<应用名>.ini`，设置页「配置来源」里会
显示实际路径。

## 命令行覆盖

```bat
run_qwidget_new_ui.bat --set appearance/theme=dark
run_qwidget_new_ui.bat --set=appearance/accent=#B91C1C
run_qwidget_new_ui.bat --config D:\tmp\my.ini
```

- `--set key=value` / `--set=key=value`：只影响本次进程，不写配置文件
- `--config <file>`：整份配置改用指定 INI
- 覆盖值在设置页「配置来源」里逐条列出

环境变量也保留，优先级高于配置：`QWIDGET_THEME`、`QWIDGET_ACCENT`、
`QWIDGET_FUNQ`、`QWIDGET_FUNQ_PORT`。测试脚本用环境变量，不改用户配置。

## 设置页

- 外观：主题（浅色/深色）、强调色（内置预设，带色块）、标签位置（顶部/左侧）、
  标签外观（胶囊/拼图）、自绘提示气泡、界面缩放（跟随系统 / 125% / 150% / 175% / 200%，需重启）
- 调试服务：启用内嵌 funq、端口
- 配置来源：INI 路径、当前命令行覆盖、`--set` 用法提示

需要重启的项在标题旁挂橙色「重启生效」徽章（与 eph205 同款）；改动写入
配置并立即 `sync()` 落盘。

**主题与强调色是重启生效的。** 早先做过运行时重套样式表：订阅 `configChanged`
后重跑 `ApplyStyleSheet`、重算标签条 palette、重染标签图标。单看耗时是可以接受
的（实测 64~95 毫秒，其中约 60 毫秒花在 `setStyleSheet` 让所有控件重新抛光），
但样式墙这类页面藏着编辑器、九个滚动区之后，**只要页面不可见、控件处于
"躲起来"的状态，重新抛光就会明显卡住**。所以回到重启生效。

仍即时生效的两项：

- 标签位置：立即重建中央区，当前页保持不变
- 标签外观：只换绘制实现，标签条本身不重建，重绘一次即可

## 重启提示（与 eph205 一致）

改动 `kConfigRestartRequiredKeys` 里的任一键后，内容区顶部浮出提示条（排在调试
提示之下）：

- 文案「有设置需要重启才能生效」
- 「立即重启」：先 `sync()`，再 `QProcess::startDetached` 拉起新进程并退出本进程
- 「稍后」：收起提示条，本次不再打扰

提示条和调试提示共用内容区顶部的横幅区：进布局、不浮层。横幅出现时页面往下顶，
换来的是不会被侧栏浮层盖住，也不用跟着窗口尺寸手算几何。徽章与提示条的配色、
objectName（`settingsRowBadge` / `restartHintBar` / `restartNowButton` /
`restartLaterButton`）都与 eph205 保持一致。

## 样式表分层

- 底座层：`qss/base/*.qss`，拷自 eph205 的
  `src/style/resources/styles/`，按 widget → button → input → itemview →
  scrollbar → container → menu → progress → label 的顺序拼接。
  **不含 tab.qss**：标签条是自绘 `QProxyStyle`，底座那套会盖掉它
- 项目层：`qss/app.qss`，本仓标题栏、侧栏、设置页等规则，最后加载，
  objectName 选择器覆盖底座
- 两层都只有一份文件，深浅主题的差异全部由令牌取值表达（`@accent-*`、
  `@base-*`、`@canvas` / `@surface` / `@ink` 等），由 `style_sheet.cpp` 按
  主题与配色方案替换；源文件在 `src/app/resources/styles/`，POST_BUILD 整体
  拷到 exe 旁的 `qss/` 下
- **只改 QSS 不会触发拷贝**：拷贝挂在 exe 的 POST_BUILD 上，没有源码改动时
  `build.bat` 只会输出 "ninja: no work to do"，跑的仍是旧样式。要么动一下
  任意源文件再编，要么手动执行
  `cmake -E copy_directory src/app/resources/styles <构建目录>/bin/qss`

## 加一种标签外观

标签形状走的是接口，不是枚举：`TabAppearance`（`shell/tabbar_style.h`）只声明
`Shape`（选中/悬停要填充的轮廓）和 `Separator`（未选中时的分隔线），
`ChromeTabAppearance` 与 `PuzzleTabAppearance` 各实现一份。

新外观的步骤：

1. 在 `tabbar_style.cpp` 里派生一个 `TabAppearance` 子类
2. 在 `ReloadTabAppearance()` 里加一个分支，按配置值挑实现
3. 在设置页的下拉框、`config_defs.h` 的取值常量里各加一项

绘制代码不需要动：`TabBarStyle::DrawTabShape` 只负责取 palette 里的颜色、
调 `SharedAppearance().Shape(...)`、填充。

外观实现是进程内共享的一份（`g_appearance`），因为同一时刻只有一条标签条。
换外观只替换这份实现，不重建样式对象——早期版本试过 `setStyle` 换样式，
`setStyle` 之后旧样式仍被 Qt 持有，再手动 `deleteLater` 会崩。
