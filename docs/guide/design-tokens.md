# 设计令牌与界面缩放

## 为什么要令牌

写到这里时，界面的"尺度"是散的：开关旋钮 160ms、悬停按钮 220ms、引导遮罩
260ms、点击反馈 90ms，各写在各的文件里；Toast 的成功/警告/错误色和反馈圆点的
黄色是硬编码 hex；圆角只有 6/10/12 三个值，却散落在十几条 QSS 规则里。

结果不是不好看，是**改不动**：想把所有悬停动画统一调快一点，得翻五个文件。
令牌表就是把这类"设计决定"收成一份常量。

## MD3 主题链

- `src/theme/md3_palette.*`：用 `material-color-utilities` 的 HCT / `SchemeFidelity`
  从主题色（MD3 source color）生成 `Md3Palette`，包含全部 MD3 角色、`success` /
  `warning` 扩展角色、预合成 state layer 和固定暗色媒体角色。
- `theme_style::ThemePalette` 的 `md3` 是唯一事实来源；旧的 `surface` /
  `ink` / `accent` 等字段是给它现有自绘控件用的兼容别名，全部由 `md3` 派生。
- `ResolveThemePalette` 按“深浅 + source color + 窗口材质”缓存结果，避免在
  `paintEvent` 里重复跑 HCT / scheme 计算。
- `system` 模式仍从系统取深浅色与系统强调色，但只把系统强调色当作 source color，
  所有界面角色重新由 MD3 生成，不再直接映射系统 `QPalette`。

## 表在哪

`src/theme/theme_style.h` 中的 `design_tokens` 命名空间，与颜色主题共用同一份头文件：

| 类别 | 取值 |
| --- | --- |
| 间距 | `kSpaceXs` 4、`kSpaceSm` 8、`kSpaceMd` 12、`kSpaceLg` 18、`kSpaceXl` 24 |
| 圆角 | `kRadiusXs` 4、`kRadiusSm` 6、`kRadiusMd` 8、`kRadiusLg` 12 |
| 字号 | `kFontCaption` 12、`kFontBody` 13、`kFontTitle` 16、`kFontHeading` 20 |
| 动效 | `kDurationFast` 120、`kDurationNormal` 160、`kDurationSlow` 220、`kDurationGuide` 260、`kDurationClickFeedback` 90、`kDurationFadeIn` 140、`kDurationFadeOut` 200 |

颜色语义已经统一迁到 MD3：`theme/md3_palette.*` 用 `material-color-utilities`
从主题色生成 `Md3Palette`，主题、QSS 和自绘控件都从这份角色表取值。

间距一律 4 的倍数，字号只有四档，动效只有几档——这是刻意的约束，档位一多就
等于没有体系。

## 两处消费方式

**QSS**：`ApplyStyleTokens` 在套用样式表前把 `@space-*`、`@radius-*`、
`@font-*` 换成具体像素值，把 MD3 角色换成具体颜色。主题类 token 统一用
`@md-*` 命名，与 `Md3Palette` / MaterialDynamicColors 一一对应：
`@md-primary` / `@md-on-primary` / `@md-primary-container`、
`@md-secondary-container`、`@md-surface` / `@md-surface-container*` /
`@md-on-surface` / `@md-on-surface-variant`、`@md-outline` /
`@md-outline-variant`、`@md-error` / `@md-error-container`、
`@md-success*` / `@md-warning*`（MD3 之外按同一套 HCT role 规则扩展）等；
`@md-primary-hover` / `@md-primary-pressed` / `@md-surface-hover` /
`@md-disabled-container` / `@md-disabled-content` 是按 MD3 状态层与禁用规则
预先合成的颜色。媒体查看器固定暗色，用 `@md-media-*` 取自同一 source color
的深色 scheme。

窗口材质开启时另有 `@glass-canvas` / `@glass-card` / `@glass-soft` / `@glass-panel`
四个玻璃令牌，颜色来自 MD3 surface / container 角色，只额外调整透明度（见
[qwindowkit.md](qwindowkit.md)）；下拉箭头图标的
`@icon-arrow-up` / `@icon-arrow-down` 按深浅主题替换成两套 SVG 路径：

旧的 `@accent-*` / `@surface` / `@ink` / `@base-*` 等 token 仍在
`ApplyStyleTokens` 中保留为兼容别名，值同样由 MD3 派生，但新样式统一写
`@md-*`。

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
`theme/theme_style.cpp` 的 `ApplyStyleTokens` 里，新增令牌只需加一行。

**代码**：自绘控件（开关、悬停按钮、Toast、点击反馈、引导遮罩）直接读
`ThemePalette::md3` 或 `design_tokens`；按钮、进度、Toast 不再自己硬编码语义色。
例如点击反馈的保持时长来自 `design_tokens::kDurationClickFeedback`，反馈圆取
应用 QPalette 的 `Link`（`MakeQPalette` 把它设为 MD3 `tertiary`，与 `primary`
互补），并配一圈反差描边。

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

QSS 里已经没有主题相关裸色：危险按钮、关闭悬停、表格选中、主按钮、
图片查看器也都走 `@md-*` 令牌；只保留 `@glass-*` 的透明度作为 Windows
云母/亚克力的平台扩展。
