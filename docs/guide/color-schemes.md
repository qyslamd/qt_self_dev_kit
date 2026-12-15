# 配色方案

## 要解决的问题

原来的颜色只有一条来源：一个强调色推导出 hover / pressed / selected / text，
画布又是 `@accent`，内容卡片写死在 QSS 里。这种模型表达不了"黑底 + 银灰 + 荧光绿"
这类独立搭配——它们不是同一个色相调出来的。

现在分成两种来源：

| 模式 | 谁来定颜色 | 谁在用 |
| --- | --- | --- |
| `auto` | 主题（浅/深）+ 强调色推导 | 现有界面，行为不变 |
| 内置方案 | 一张内置表，显式给几个锚点，其余按规则推导 | 用户只能选，不能配 |

配置键 `appearance/color_scheme`，默认 `auto`；`system` 主题下配色方案不生效（设置页置灰），仅在手动 `light` / `dark` 时可用；也可以
`QWIDGET_COLOR_SCHEME=night-neon` 临时覆盖。改方案即时生效，和主题、强调色
同一节奏（重套一套样式表）。

## 数据模型

`src/app/shared/theme_style.h`：

```cpp
struct ColorScheme {
    QString id, name;
    bool explicit_roles;   // false = auto
    bool dark_base;        // 底座层用深色还是浅色
    QColor canvas;         // 窗口底色
    QColor surface;        // 内容卡片
    QColor surface_alt;    // 次要表面
    QColor border, ink, ink_muted;
    QColor accent, accent_hover, accent_pressed, accent_text;
};
```

`ResolveThemePalette(theme, accent, scheme)` 把它解析成 `ThemePalette`：
显式给的直接用，留空的按规则推：

| 角色 | 留空时的推导 |
| --- | --- |
| `surface` | canvas 提亮 3%（深色底座）/ 压暗 3%（浅色） |
| `surface_alt` | surface 再提亮/压暗 4% |
| `ink` | surface 的对比色（`TextOn`） |
| `ink_muted` | ink 与 surface 混合 62% |
| `border` | ink 与 surface 混合 18% |
| `accent_hover` | accent 提亮 8% |
| `accent_pressed` | accent 压暗 10% |
| `accent_text` | accent 的对比色 |

解析结果同时喂给两个地方：`QPalette`（自绘控件读）与 QSS 的
`@canvas` / `@surface` / `@surface-alt` / `@border` / `@ink` / `@ink-muted`
token（`@accent-*` 照旧）。

## 内置方案：霓虹夜色

```cpp
{"night-neon", "霓虹夜色", true, true,
 QColor("#0F1618"),  // canvas
 QColor("#151F21"),  // surface
 QColor(),           // surface_alt 推导
 QColor(), QColor(), QColor(),
 QColor("#CFFA48"),  // accent
 QColor("#B0BBBC"),  // accent_hover：银灰
 QColor(), QColor()}
```

银灰放在 `accent_hover` 而不是 `surface_alt`，原因是文字对比度：一个 `ink`
没法同时适配"深色画布"和"浅色次要表面"。放在 accent_hover 上，悬停背景变银灰，
前景仍是 `accent_text`（荧光绿的对比色，深色），对比度成立；`surface_alt`
则保持深色，卡片文字继续用浅色 ink。

## 覆盖范围

- **QPalette**：显式方案按角色填 Window/Base/AlternateBase/Text/Mid/Highlight…
  首页卡片、提示气泡这类自绘控件自动跟随
- **项目层 QSS**：主要表面、边框、文字用 `@surface` / `@border` / `@ink` 等 token
- **底座层 QSS**：按钮、输入框、菜单、滚动条等全部换成 `@base-*` 与语义
  状态 token（`@base-surface`、`@base-control`、`@base-border`、`@base-ink`、
  `@base-hover`、`@danger`、`@success` 等），底座层和项目层同名不同值的语义
  （主文字 `#333333` 对 `#1f2933`）用前缀区分。样式表只保留一份
  （`styles/app.qss` + `styles/base/*.qss`），深浅与方案差异都在令牌取值里
- **横幅**：三种 kind 的底色与文字也走方案——info 用强调色染底、warning 用
  警告色染底、action 用次要表面，文字按底色取对比色；重启提示的两个按钮
  同样由方案给色（`@banner-action-primary-*` / `@banner-action-secondary-*`）
- **不再跟方案走的部分**：只剩与主题无关的固定色，例如关闭按钮红
  `#e81123`、危险按钮红底 `#D13438`、主按钮蓝色渐变与表格选中半透明蓝

## 验证

```bat
run_qwidget_new_ui.bat --set appearance/color_scheme=night-neon
```

实机取像素：画布 `#0F1618`、卡片 `#151F21`、侧栏/标题栏 `#CFFA48`、卡片文字
为浅色。auto 模式下同样三处仍是指定强调色与白色卡片，说明 token 化没有改变
原有观感。

`funq` 侧可以查设置页：`settings_color_scheme` 的 `currentIndex` 对应当前方案；
选中内置方案后 `settings_theme` / `settings_accent` 的 `enabled` 为 false。
注意禁用控件不会进入 active 状态，探针查它要用 `wait_active=False`。
