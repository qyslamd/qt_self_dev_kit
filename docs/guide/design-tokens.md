# 设计令牌与界面缩放

## 为什么要令牌

写到这里时，界面的"尺度"是散的：开关旋钮 160ms、悬停按钮 220ms、引导遮罩
260ms、点击反馈 90ms，各写在各的文件里；Toast 的成功/警告/错误色和反馈圆点的
黄色是硬编码 hex；圆角只有 6/10/12 三个值，却散落在十几条 QSS 规则里。

结果不是不好看，是**改不动**：想把所有悬停动画统一调快一点，得翻五个文件。
令牌表就是把这类"设计决定"收成一份常量。

## 表在哪

`src/app/shared/design_tokens.h`，命名空间 `design_tokens`：

| 类别 | 取值 |
| --- | --- |
| 间距 | `kSpaceXs` 4、`kSpaceSm` 8、`kSpaceMd` 12、`kSpaceLg` 18、`kSpaceXl` 24 |
| 圆角 | `kRadiusSm` 6、`kRadiusMd` 8、`kRadiusLg` 12 |
| 字号 | `kFontCaption` 12、`kFontBody` 13、`kFontTitle` 16、`kFontHeading` 20 |
| 动效 | `kDurationFast` 120、`kDurationNormal` 160、`kDurationSlow` 220、`kDurationGuide` 260、`kDurationClickFeedback` 90、`kDurationFadeIn` 140、`kDurationFadeOut` 200 |
| 语义色 | `SuccessColor()`、`WarningColor()`、`ErrorColor()`、`InfoColor()`、`AutomationColor(accent, dark)` |

间距一律 4 的倍数，字号只有四档，动效只有几档——这是刻意的约束，档位一多就
等于没有体系。

## 两处消费方式

**QSS**：`ApplyStyleTokens` 在套用样式表前把 `@space-*`、`@radius-*`、
`@font-*` 换成具体像素值，写法和 `@accent-*` 一样。颜色方面除了 `@accent-*`，
还有项目层的 `@canvas` / `@surface` / `@surface-alt` / `@card` / `@border` /
`@ink` / `@ink-muted` / `@ink-soft` / `@ink-faint`、`@titlebar-bg` /
`@titlebar-border`、`@badge-restart-*`、`@info-card-*`、`@code-bg`，底座层的
`@base-surface` / `@base-control` / `@base-hover` / `@base-control-pressed` /
`@base-border` / `@base-ink` / `@base-input-bg` / `@danger` / `@success` 等角色，
以及横幅的 `@banner-info-*` / `@banner-warning-*` / `@banner-action-*`；窗口
材质开启时另有 `@glass-canvas` / `@glass-card` / `@glass-soft` / `@glass-panel`
四个玻璃令牌，按云母/亚克力与深浅主题取不同透明度（见
[qwindowkit.md](qwindowkit.md)），取值
来自主题与配色方案（见 [color-schemes.md](color-schemes.md)）；下拉箭头图标的
`@icon-arrow-up` / `@icon-arrow-down` 按深浅主题替换成两套 SVG 路径：

```css
#about-card {
    border-radius: @radius-lg;
    padding: @space-xl;
}
#about-text {
    font-size: @font-caption;
}
```

Qt 的样式表没有变量语法，只能做字符串替换；替换表在
`shared/theme_style.cpp` 的 `ApplyStyleTokens` 里，新增令牌只需加一行。

**代码**：自绘控件（开关、悬停按钮、Toast、点击反馈、引导遮罩）直接读常量，
不再写魔法数字。例如点击反馈的保持时长从 `90` 改成 `design_tokens::kDurationClickFeedback`，
反馈圆的颜色从固定 `QColor(0xFF, 0xD6, 0x0A)` 改成
`design_tokens::AutomationColor(theme.accent.accent, theme.dark)`：取强调色的互补色，
强调色是黄色时得到蓝色，强调色是蓝色时得到橙色，避免和当前强调色撞色；同时按主题
深浅取不同明度，并配一圈反差描边，落在强调色按钮或普通底色上都看得见。

## 界面缩放

配置键 `ui/scale_index`：0 跟随系统，1..4 依次 125% / 150% / 175% / 200%。
设置页「外观」卡片里有下拉框，改动后弹重启提示条。

实现要点只有一个：**注入时机**。`QT_SCALE_FACTOR` 是平台插件初始化时读的
环境变量，必须早于 `QApplication`；那时 `ConfigManager` 还没建起来，所以
`main.cpp` 里的 `ApplyBootUiScale` 做了三件事：

1. 手工扫 `argv`，认 `--config` 与 `--set ui/scale_index=N`
2. 按固定路径直接读 INI：`AppLocalDataLocation/config/<应用名>.ini`
3. 索引大于 0 时 `qputenv("QT_SCALE_FACTOR", 1.0 + 0.25 * index)`

索引 0 不设环境变量，等于跟随系统 DPI——这也是第一个选项叫「跟随系统」
而不是「100%」的原因：系统本身 150% 时，它仍然是 150%。

## 一个必须处理的坑：重启会把倍率继承过去

「重启」是 `QProcess::startDetached`，新进程**整份继承当前进程的环境**。
上一轮为了缩放注入的 `QT_SCALE_FACTOR` 就在里面，于是出现这个现象：
从「跟随系统」改成 125% 重启生效，再改回「跟随系统」重启，还是 125%
——因为索引 0 只是"不再设置"，没有把继承来的那一条清掉。

处理放在 `PerformRestart`：构造一份子进程环境，摘掉 `QT_SCALE_FACTOR`，
再 `startDetached`。启动段（`ApplyBootUiScale`）因此不需要任何清理逻辑——
索引 0 就是不设，新进程本来也看不到旧值。

这里有个容易白干的坑：`QProcess::startDetached(program, args)` 是**静态**
函数，它用默认环境块，`setProcessEnvironment` 不生效。要传自定义环境必须
用成员版：`setProgram` / `setArguments` / `setProcessEnvironment` 之后调
无参的 `startDetached()`。第一版写成静态版，清理逻辑等于没写，是靠着
启动段的兜底才"看起来正常"的。

eph205 的做法是在重启前对自己 `qunsetenv("QT_SCALE_FACTOR")`，思路一样，
区别有两点：

- 改子进程环境 vs 改自己：本进程的环境保持原样，重启失败退回原界面时
  不会被顺手改掉
- 清理点只有一处（重启），启动段不用再写兜底逻辑

两边都是**无条件**摘掉 `QT_SCALE_FACTOR`，所以如果你在系统里固定设了这个
变量，重启一次会丢——这一点和 eph205 一样，属于已知取舍。

验证：索引 2 启动 1786×1204，改回「跟随系统」并重启后回到 1196×810。

## 验证过什么

- `--set ui/scale_index=2` 启动：窗口物理尺寸 1786×1204，而未设时是 1196×810，
  比例约 1.49，说明注入生效
- 设置页下拉换成 175%：配置写入，重启提示条出现
- QSS 里用到的令牌全部在替换表里（`@space-md`、`@radius-lg` 等），没有漏网的
  未定义令牌——漏了的话 Qt 会静默丢掉那条规则，很难看出问题

## 单份样式表

项目层 `styles/app.qss` 与底座层 `styles/base/*.qss` 都只有一份，不再按
浅色/深色各写一份。深浅主题的差异全部收进 `ThemePalette`：同一个令牌在
`ResolveThemePalette` 的 auto、显式方案分支里取不同值，`ApplyStyleTokens`
替换后再交给 Qt。新增主题差异时只加令牌，不改样式文件结构。

仍然保留在 QSS 里的裸值都是与主题无关的固定色（关闭按钮红 `#e81123`、
危险按钮红底、主按钮蓝色渐变、表格选中半透明蓝等）。
