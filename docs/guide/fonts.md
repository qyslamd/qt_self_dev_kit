# 界面字体与随包字体

## 要解决的问题

界面字体既要能随程序分发、在不同机器上长得一样，又要允许用户按喜好换字体或
退回系统默认。系统里装了什么字体不归我们管，所以设置页不罗列系统字体，只列
随程序带的三套字体和一个「系统默认」选项。

## 随包字体

源文件放在 `src/app/resources/fonts/`，不编进 qrc。构建后由 POST_BUILD 拷到
exe 旁的 `fonts/`，和 `qss/`、`funq/`、`docs/` 一样属于运行时资源。

| 配置值 | 设置页名称 | 字体文件 | 许可 |
| --- | --- | --- | --- |
| `misans` | MiSans | `MiSans-Regular.ttf`、`MiSans-Demibold.ttf` | `LICENSE-MiSans.txt`（小米 MiSans 字体许可） |
| `inter` | Inter | `Inter-Regular.ttf`、`Inter-SemiBold.ttf` | `LICENSE-Inter.txt`（SIL OFL 1.1） |
| `source-han-sans` | 思源黑体 CN | `SourceHanSansCN-Regular.ttf`、`SourceHanSansCN-Bold.ttf` | `LICENSE-SourceHanSans.txt`（SIL OFL 1.1） |
| `default` | 系统默认 | 不加载任何随包字体 | 无 |

- MiSans 与源文件取自同机 `qlitemd` 仓库的 `apps/qt_md_viewer/resources/fonts/`
  （MiSans 4.009）。
- Inter 取自 `Inter-4.1.zip` 的 `extras/ttf/` 静态字重（Regular + SemiBold）。
- 思源黑体 CN 取自 `SourceHanSansCN.zip` 的 Regular + Bold；这两个文件的族名
  都是 `Source Han Sans CN`，Qt 能把 400/700 两个字重归到同一族。

## 配置项

`appearance/ui_font`，默认 `misans`。可选值：

- `default`：不设置随包字体，回退到系统默认字体族；
- `misans` / `inter` / `source-han-sans`：只注册对应的一组字体并设为全局默认。

设置页「外观」卡片的「界面字体」下拉对应这个键，修改后立即生效，不需要重启。
`MainWindowBase` 监听该键并重新执行 `ApplyAppearance()`。

## 加载与回退

`theme_style::UiFontFamily()` 是唯一入口：

1. 第一次调用时记下系统默认字体族（此时应用还没被改成随包字体）；
2. 读取 `appearance/ui_font`；值为 `default` 直接返回系统默认字体族；
3. 否则只注册当前选中字体对应的 ttf，成功则返回该字体族名；
4. 字体文件缺失时返回系统默认字体族，界面不会出现方框；
5. 解析结果按配置值缓存在静态表里，换回同一字体不再重复注册。

`ApplyStyleSheet()` 把返回的族名同时写进 `qApp` 的动态属性 `uiFontFamily`、
设为 `app.setFont()` 的默认字体；`MainWindowBase` 暴露只读属性 `uiFont` 供
funq 断言当前实际生效的字体族。

其他用到固定字体族的地方也从同一入口取：

- 八卦轮外圈文字：`BaguaWheel` 的 `DrawRadialText` 用 `UiFontFamily()`；
- 文档中心正文：`docs_reader_style.cpp` 从 `uiFontFamily` 生成 `@FONT_FAMILY`；
- Markdown 字体度量：`qt_md_font_metrics.cpp` 优先用 `uiFontFamily`，保证排版
  量出来的宽度和实际绘制字体一致。

## 许可与署名

关于页底部列出随包字体及许可。MiSans 字体知识产权许可允许在任何平台、任何
商业项目中免费内嵌使用，条件是在软件中注明使用了 MiSans 字体并保留版权声明
和协议；Inter 与思源黑体 CN 使用 SIL OFL 1.1，许可全文随 `fonts/` 分发。

## 验证

- 构建后检查 `bin/fonts/` 下有两套 MiSans、两套 Inter、两套思源黑体 CN 与
  三个许可文件；
- 在设置页依次切换系统默认、MiSans、Inter、思源黑体 CN，界面字形即时变化；
- 临时移走 `fonts/` 再启动，程序不崩、界面回退系统字体；
- `funq_settings` 断言四档切换后 `window.uiFont` 依次为 `MiSans`、
  `Inter`、`Source Han Sans CN` 以及非随包的系统字体族；
- `funq_docs`、`funq_home`、`funq_smoke`、`docs_reader_style_test` 通过。

## 坑

1. **只改字体文件不会触发复制。** 复制挂在 exe 的 POST_BUILD 上，没有源码改动时
   `build.bat` 只输出 `ninja: no work to do`，输出目录的 `fonts/` 仍是旧的。
2. **字体不编进 qrc。** 三套字体合计约 37MB，进 qrc 会拖慢资源编译、撑大 exe；
   exe 同级 `fonts/` 与启动期注册更合适。
3. **Qt5 在 Windows 上按字体文件登记的族名建库。** 例如 MiSans-Demibold 注册成
   `MiSans Demibold`、Inter-SemiBold 注册成 `Inter SemiBold`，和 Regular 不是
   同一个族；代码里仍以 Regular 的族名为准，字重 600 走 Qt 字体匹配或合成。
4. **安装打包时要带上 `fonts/`。** 当前仓库只负责构建目录输出；以后接安装包，
   记得把 `fonts/` 目录列入安装文件。
