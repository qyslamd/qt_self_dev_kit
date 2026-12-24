# 配置与设置页

## 结论

配置框架移植自 eph205 的 `src/core/config`：`QSettings(INI)` 后端 + 注册默认值 +
命令行一次性覆盖 + 变更信号。设置页把常用的几项做成了 UI，写入同一份配置。
共享库只提供 `ConfigManager`、默认值注册与 override 能力；`--config`、`--set`、
启动缩放和环境变量由 `app/qsdk_gallery/config/` 处理。

验证过的内容：

- `--set appearance/theme=dark --set appearance/accent=#B91C1C` 启动后
  主题变深、主题色变红，设置页「配置来源」能看到这两条覆盖
- 设置页改外观两项（主题 / 主题色），界面当场变，不弹重启提示条
- 主题三态（系统 / 亮色 / 暗色）直接切换都即时生效；选系统时随系统深浅色实时切
- 改 funq 的两个键、界面缩放才需要重启，内容区浮出提示条；PICK 拾取模式即时生效

## 配置项

核心键定义在 `src/config/config_defs.h`；页面专属键（`docs/reader/*`）和应用启动键
（`ui/scale_index`）定义在 `app/qsdk_gallery/config/app_config_defs.h`，由 app 在启动时注册默认值：

| 键 | 默认值 | 说明 |
| --- | --- | --- |
| `appearance/theme` | `system` | `system` 使用系统调色板与系统深浅色（主题色不生效） / `light` / `dark`；即时生效 |
| `appearance/accent` | `#0078D4` | 主题色 hex（MD3 source color），设置页可选 Windows 11 强调色调色板（48 色预设）或通过颜色选择对话框自定义任意 RGB 颜色；即时生效 |
| `appearance/tab_position` | `top` | `top`（标签进标题栏，Chrome 风格）/ `left`（左侧可收起抽屉，悬停展开）/ `right`（右侧可收起抽屉，悬停展开），即时生效 |
| `appearance/tab_appearance` | `chrome` | `chrome`（圆角胶囊）/ `puzzle`（拼图块）/ `bookmark`（书签）/ `firefox`（独立圆角按钮），即时生效 |
| `appearance/tab_ripple` | `false` | 标签点击涟漪：点击标签时从落点扩散一圈主题色波纹，即时生效 |
| `appearance/window_material` | `off` | 窗口材质：`off` 关闭 / `mica` 云母 / `acrylic` 亚克力；Win11 使用对应原生材质，Win10 或设置失败退回 `dwm-blur`；开启后页面容器、卡片、自绘磁贴/面板使用对应档位的玻璃令牌，控件与弹层保持实色，即时生效 |
| `appearance/ui_font` | `misans` | 界面字体：`default` 系统默认（不加载随包字体）/ `misans` / `inter-source-han`（Inter 英文 + 思源黑体中文）；只注册选中的随包字体，即时生效 |
| `appearance/custom_tooltip` | `true` | 自绘提示气泡；关掉回退到系统默认，即时生效 |
| `appearance/banner_anchor` | `top` | 横幅组贴内容列顶部还是底部，即时生效 |
| `appearance/banner_growth` | `down` | 新横幅加在组内下方还是上方，即时生效 |
| `ui/scale_index` | `0` | 界面缩放：0 跟随系统，1..4 依次 125%/150%/175%/200%，重启生效 |
| `dev/funq_enabled` | `false` | 内嵌 funq 测试服务端开关，重启生效 |
| `dev/funq_port` | `9001` | funq 端口，只监听 127.0.0.1 |
| `dev/pick_enabled` | `false` | 控件拾取模式（PICK）开关，即时生效；按住 Ctrl+Shift 左键点击控件，在控制台输出路径与属性 |
| `log/level` | `info` | `debug` / `info` / `warn` / `error` / `fatal`，非法值回落 `info`；即时生效 |
| `log/dir` | 空 | 日志目录；空表示 `AppLocalDataLocation/logs`，相对路径以 AppLocalDataLocation 为基准；重启生效 |
| `log/format/time` 等七项 | 见下 | 日志格式开关，即时生效；`time/level/module/message` 默认开，`thread/source/func` 默认关 |
| `log/max_file_size` | `10485760` | 单文件字节数（默认 10 MB）；重启生效 |
| `log/max_file_count` | `20` | 滚动文件份数；重启生效 |
| `log/keep_days` | `7` | 启动清理早于 N 天的当前应用日志；重启生效 |
| `log/redact` | `true` | 敏感信息脱敏；仅配置/`--set` 可临时关闭，设置页不提供关闭按钮 |

配置文件默认在
`%LOCALAPPDATA%/<组织名>/<应用名>/config/<应用名>.ini`（当前为 `qsdk_gallery`），设置页
「配置来源」里会显示实际路径。首次启动若新配置不存在且旧应用名
`qwidget_new_ui` 的默认配置存在，会先复制旧 INI 到新路径，避免改名后配置丢失。

## 命令行覆盖

```bat
run_qsdk_gallery.bat --set appearance/theme=dark
run_qsdk_gallery.bat --set=appearance/accent=#B91C1C
run_qsdk_gallery.bat --config my.ini
```

- `--set key=value` / `--set=key=value`：只影响本次进程，不写配置文件；被覆盖的键在
  本次进程内忽略 `set()`，避免外部驱动通过界面操作污染用户配置
- `--config <file>`：整份配置改用指定 INI（ctest 的 funq 探针用它在 `temp/funq-config/` 下隔离测试配置）
- 覆盖值在设置页「配置来源」里逐条列出

环境变量也保留，优先级高于配置：`QWIDGET_THEME`、`QWIDGET_ACCENT`（库主题入口），
`QSDK_FUNQ`、`QSDK_FUNQ_PORT`（应用；过渡期兼容旧名 `QWIDGET_FUNQ`、
`QWIDGET_FUNQ_PORT`）。测试脚本用环境变量，不改用户配置。

## 设置页

- 外观（按语义从上到下）：主题（系统 / 亮色 / 暗色三态分段控件）、主题色（QGroupBox + 9 列色块网格 + 自定义颜色入口，选中色块带勾选标记）、窗口材质（关闭/云母/亚克力三态分段控件）、
  界面字体（系统默认 / MiSans / Inter + 思源黑体）、界面缩放（跟随系统 / 125% / 150% / 175% / 200%，需重启）、标签位置（图标加文字的顶部 / 左侧 / 右侧三态分段控件，与标题栏三个布局图标双向同步）、
  标签外观（QGroupBox 内用 QPainter 绘制胶囊/拼图/书签/Firefox 预览卡片选择）、标签点击涟漪、横幅位置（顶部/底部分段控件）、横幅增长（向下/向上分段控件）、
  自绘提示气泡、自定义鼠标指针、指针大小、窗口大小
- 调试服务：启用内嵌 funq、端口、外部点击反馈、控件拾取模式（PICK）、一键自动化演示
- 日志：日志级别、当前日志目录/打开目录/打开日志面板、完整格式开关编辑器（七项复选框 + 恢复默认）、
  脱敏状态（只读说明）、文件策略（保留天数/单文件大小/文件数量，均带重启徽章）
- 配置来源：INI 路径、当前命令行覆盖、`--set` 用法提示

需要重启的项在标题旁挂橙色「重启生效」徽章（与 eph205 同款）；改动写入
配置并立即 `sync()` 落盘。界面缩放、funq 服务端与日志文件策略/目录需要重启；
PICK 模式与日志级别/格式/脱敏是运行期即时生效。日志系统详见 `docs/guide/logging.md`。

**主题、主题色与界面字体都是即时生效的。** `ThemeManager` 统一监听 `ConfigManager`
的主题相关键（`appearance/theme`、`appearance/accent`、`appearance/ui_font`、
`appearance/window_material`），把同一轮事件循环里的多次修改合并为一次
`ApplyStyleSheet`；窗口壳收到 `ThemeApplied` 后只刷新自己的局部 palette、标签条和
缓存图标（延后是为了不在设置页自己的信号栈里重抛光它正在用的控件）。单次切换实测
64~95 毫秒，其中约 60 毫秒是 `setStyleSheet` 让所有控件重新抛光。早先因为不可见
页面里的 QScintilla 与九个滚动区会让抛光明显变卡，曾回退成重启生效；现在按「语义
优先」改回即时。

**跟随系统是实时的。** 配置值为 `system` 时，`ThemeManager` 监听共享的
`system_theme::Watcher`（内部持有唯一的 `QWK::StyleAgent`），系统深浅色或强调色
变化时合并刷新一次全局主题；配置为 `light` / `dark` 时不受系统影响。设置页用一个
自绘三态分段控件「系统 | 亮色 | 暗色」直接写 `appearance/theme` 的三个值。

**系统主题只取系统深浅色与 source color**：应用仍保存平台原始调色板用于
深浅判断和主题色兜底，但 `system` 模式下的所有颜色角色都由 MD3
`SchemeFidelity` 从系统 accent 重新生成，不再把系统 QPalette 角色直接映射成
界面颜色。`system` 模式下「主题色」分组框置灰并忽略手动配置；切到手动
「亮色/暗色」后才启用（配置值会保留，切回手动时恢复）。

- **Windows**：共享的 `system_theme::Watcher` 持有唯一的 `QWK::StyleAgent`，
  复用 QWK 的 `systemTheme()` / `systemAccentColor()` 及变化信号；系统强调色作为
  MD3 source color 重新生成整套角色。标题栏/侧栏固定取 MD3
  `@md-surface-container`，不再跟随 DWM `ColorPrevalence` 改成系统强调色。
- **Linux**：QWK `StyleAgent` 在 Linux 上没有主题变化钩子且 `systemTheme` 为
  Unknown，应用用捕获的系统 `QPalette` 兜底：深浅按窗口色亮度判断、主题色取
  `Highlight`，并监听 `ThemeChange` / `ApplicationPaletteChange` 去抖刷新。
  这里只保留了配置兜底代码，Linux 未接入构建与 CI，不作为正式支持平台。
  macOS 暂不在本仓适配范围。

仍即时生效的其余几项：

- 标签位置：立即重建中央区，当前页保持不变
- 标签外观：只换绘制实现，标签条本身不重建，重绘一次即可
- 标签点击涟漪：只是 `TabBarStyle` 里的绘制开关，切换后重绘一次；默认关闭
- 窗口材质：通过 QWK 的 `setWindowAttribute` 套用原生材质（`mica` 对应 Mica，`acrylic` 对应 `acrylic-material`，失败或 Win10 退回 `dwm-blur`），并按分层切换透明/半透明样式（见 `docs/guide/qwindowkit.md`）；非 Windows 平台选项照常保存但不生效

## 重启提示（与 eph205 一致）

改动 `app/qsdk_gallery/config/app_config_defs.h` 里 `kConfigRestartRequiredKeys` 的任一键后，内容区顶部浮出提示条（排在调试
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
  scrollbar → tab → container → menu → progress → label 的顺序拼接。
  `tab.qss` 只匹配 `QTabWidget` 内部的页签条；主窗口顶部标签栏是自绘
  `QProxyStyle`，不吃这套规则，不会被盖掉。`QTabWidget` 面板自身透明无边框、
  无圆角，背景与圆角交给外层页面容器；页签做成独立软底胶囊（悬停 `@glass-card`、
  选中 `@glass-soft`），在普通表面和窗口材质上都不会出现嵌套卡片的方形边角
- 项目层：`qss/app.qss`，本仓标题栏、侧栏、设置页等规则，最后加载，
  objectName 选择器覆盖底座
- 两层都只有一份文件，深浅主题的差异全部由 MD3 角色令牌表达（`@md-primary*`、
  `@md-surface*`、`@md-on-surface*`、`@md-outline*` 等），由 `theme_style.cpp`
  按主题替换；旧 `@accent-*` / `@base-*` 等只作为兼容别名保留。基础样式源文件在
  `src/resources/styles/base/`，产品样式在 `app/qsdk_gallery/resources/styles/app.qss`，POST_BUILD
  分别拷到 exe 旁的 `qss/base/` 与 `qss/app.qss`
- **只改 QSS 不会触发拷贝**：拷贝挂在 exe 的 POST_BUILD 上，没有源码改动时
  `build.bat` 只会输出 "ninja: no work to do"，跑的仍是旧样式。要么动一下
  任意源文件再编，要么重新执行构建脚本

## 加一种标签外观

标签形状走的是接口，不是枚举：`TabAppearance`（`shell/tabbar_style.h`）只声明
`Shape`（选中/悬停要填充的轮廓）和 `Separator`（未选中时的分隔线），
`ChromeTabAppearance`、`PuzzleTabAppearance`、`BookmarkTabAppearance` 与
`FirefoxTabAppearance` 各实现一份。
书签外观的底边中央剪出 V 形缺口，选中缺口最深、悬停次之；横排与竖排共用同一形状。

`TabBarStyle` 自己持有外观实现（`std::unique_ptr<TabAppearance>`），
`SetAppearance()` 替换外观并重绘所属标签条；主窗口在配置变化时调用
`CreateTabAppearanceFromConfig()` 重建外观交回给样式对象。外观不再放在全局单例，
多个标签条可以各自持有不同外观。颜色仍统一来自标签条 palette。

设置页的「标签外观」是 `TabAppearancePicker`（QGroupBox）：每张预览卡片用
`PaintTabAppearancePreview()` 调真实 `TabAppearance::Shape` 画一组示例标签，
和实际标题栏标签共用同一套形状与 palette。

`ChromeTabAppearance` 的横排轮廓没有套用同一套矩形外扩：选中与悬停分成两条独立
路径，都按标签所在位置（首、中、末、唯一）决定左右各借多少圆角空间。选中路径
顶部内缩 2px；悬停路径不内缩，末位标签左邻被选中时还会再向左多借半格，避免 hover
轮廓压到选中标签的圆角。竖排仍走单独的 `ChromeVerticalPath`。

新外观的步骤：

1. 在 `tabbar_style.cpp` 里派生一个 `TabAppearance` 子类
2. 在 `CreateTabAppearance()` 里加一个分支，按配置值挑实现
3. 在 `config_defs.h` 的取值常量、`TabAppearancePicker` 的选项列表里各加一项

绘制代码不需要动：`TabBarStyle::DrawTabShape` 只负责取 palette 里的颜色、
调 `appearance_->Shape(...)`、填充；预览卡片也会自动复用新外观。

点击涟漪是独立的交互动效，不属于 `TabAppearance`：它需要鼠标事件、按标签裁剪的
动画绘制与重绘节拍，所以放在 `TabBarStyle` 里，按 `appearance/tab_ripple` 开合。
动画由 `QTabBar::tabBarClicked` 触发、从按下位置（取不到时用标签中心）向外扩散，
颜色取被点标签的前景色并随进度淡出，胶囊、拼图、书签与页内 Firefox 标签条都能叠加。
