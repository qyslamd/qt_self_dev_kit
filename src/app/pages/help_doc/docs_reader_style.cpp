#include "pages/help_doc/docs_reader_style.h"

#include <QCoreApplication>
#include <QPair>
#include <QVariant>
#include <QtGlobal>

namespace {

QString ReaderFontFamily() {
    QStringList families;
    if (QCoreApplication::instance() != nullptr) {
        families = QCoreApplication::instance()->property("uiFontFamilies").toStringList();
    }
    if (families.isEmpty()) {
        families << QStringLiteral("MiSans");
    }
    QStringList quoted;
    for (const QString& family : families) {
        if (!family.isEmpty()) {
            quoted << QStringLiteral("\"%1\"").arg(family);
        }
    }
    quoted << QStringLiteral("\"Microsoft YaHei\"") << QStringLiteral("\"Segoe UI\"") << QStringLiteral("sans-serif");
    return quoted.join(QStringLiteral(", "));
}

QString CssColor(const QColor& color) {
    if (color.alpha() == 255) {
        return color.name();
    }
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(QString::number(color.alphaF(), 'f', 2));
}

QString HighlightCss(bool dark) {
    if (dark) {
        return QStringLiteral(R"css(
.kw  { color: #ff7b72; }
.ty  { color: #ff7b72; }
.bi  { color: #d2a8ff; }
.fn  { color: #d2a8ff; }
.tt  { color: #d2a8ff; }
.lit { color: #79c0ff; }
.var { color: #ffa657; }
.str { color: #a5d6ff; }
.re  { color: #a5d6ff; }
.num { color: #79c0ff; }
.cmt { color: #8b949e; }
.meta{ color: #79c0ff; }
.attr{ color: #79c0ff; }
.tag { color: #7ee787; }
.sel { color: #79c0ff; }
.sym { color: #ffa657; }
.op  { color: @FG; }
)css");
    }
    return QStringLiteral(R"css(
.kw  { color: #cf222e; }
.ty  { color: #cf222e; }
.bi  { color: #8250df; }
.fn  { color: #8250df; }
.tt  { color: #8250df; }
.lit { color: #0550ae; }
.var { color: #953800; }
.str { color: #0a3069; }
.re  { color: #0a3069; }
.num { color: #0550ae; }
.cmt { color: #6e7781; }
.meta{ color: #0550ae; }
.attr{ color: #0550ae; }
.tag { color: #116329; }
.sel { color: #0550ae; }
.sym { color: #953800; }
.op  { color: @FG; }
)css");
}

QString ReaderCssTemplate() {
    return QStringLiteral(R"css(html { background-color: @BG; }

body {
  background-color: @BG;
  font-family: @FONT_FAMILY;
  font-size: @FONT_SIZEpx;
  line-height: @LINE_HEIGHT;
  color: @FG;
  margin: 0;
}

.md-page {
  max-width: @MEASURE;
  margin: 0 auto;
  padding: 36px 40px 72px 40px;
}

h1 {
  font-size: 1.9em;
  font-weight: 600;
  border-bottom: 1px solid @BORDER;
  padding-bottom: 12px;
  margin: 0 0 20px 0;
}
h2 {
  font-size: 1.4em;
  font-weight: 600;
  margin: 34px 0 12px 0;
}
h3 {
  font-size: 1.15em;
  font-weight: 600;
  margin: 26px 0 10px 0;
}
h4, h5, h6 {
  font-size: 1em;
  font-weight: 600;
  margin: 20px 0 8px 0;
}
p { margin: 0 0 14px 0; }
ul, ol { margin: 0 0 14px 0; padding-left: 24px; }
li { margin: 4px 0; }
a { color: @ACCENT; text-decoration: none; }
table {
  width: 100%;
  border-collapse: collapse;
  margin: 16px 0;
  font-size: 13.5px;
}
th, td {
  text-align: left;
  padding: 8px 10px;
  border: none;
  border-bottom: 1px solid @BORDER;
}
th {
  background: @TABLE_HEAD_BG;
  color: @FG;
  font-weight: 600;
}
blockquote {
  margin: 18px 0;
  padding: 10px 16px;
  border-left: 3px solid @ACCENT;
  background: @QUOTE_BG;
  border-radius: 8px;
  color: @MUTED;
}
code {
  background: @INLINE_CODE_BG;
  padding: 1px 5px;
  border-radius: 4px;
  font-family: "Consolas", "Courier New", monospace;
  font-size: 13px;
  color: @FG;
}
pre {
  background: @CODE_BG;
  padding: 14px 16px;
  border-radius: 8px;
  border: 1px solid @BORDER;
  margin: 18px 0;
  white-space: pre-wrap;
  overflow-x: auto;
}
pre code {
  background: transparent;
  padding: 0;
  border-radius: 0;
  font-size: 12.8px;
  line-height: 1.65;
  color: @FG;
  white-space: pre-wrap;
  word-wrap: break-word;
}
figure {
  margin: 22px 0;
  text-align: center;
}
figure img {
  max-width: 100%;
  height: auto;
  border: 1px solid @BORDER;
  border-radius: 8px;
}
figcaption {
  font-size: 13px;
  color: @MUTED;
  margin-top: 8px;
  text-align: center;
}
figcaption p { margin: 0; }
img { max-width: 100%; }
hr { border: 0; border-top: 1px solid @BORDER; margin: 22px 0; }

.admonition-note,
.admonition-tip,
.admonition-important,
.admonition-warning,
.admonition-caution {
  max-width: none;
  margin: 18px 0;
  padding: 10px 16px;
  border-radius: 8px;
  border-left: 3px solid @BORDER;
  background: @QUOTE_BG;
}
.admonition-title {
  margin: 0 0 4px 0;
  font-weight: 600;
  text-transform: capitalize;
}
.admonition-note { border-left-color: @NOTE_BD; background: @NOTE_BG; }
.admonition-note .admonition-title { color: @NOTE_FG; }
.admonition-tip { border-left-color: @TIP_BD; background: @TIP_BG; }
.admonition-tip .admonition-title { color: @TIP_FG; }
.admonition-important { border-left-color: @IMPORTANT_BD; background: @IMPORTANT_BG; }
.admonition-important .admonition-title { color: @IMPORTANT_FG; }
.admonition-warning { border-left-color: @WARNING_BD; background: @WARNING_BG; }
.admonition-warning .admonition-title { color: @WARNING_FG; }
.admonition-caution { border-left-color: @CAUTION_BD; background: @CAUTION_BG; }
.admonition-caution .admonition-title { color: @CAUTION_FG; }

.callout {
  max-width: none;
  margin: 18px 0;
  padding: 10px 14px;
  border-radius: 8px;
  background: @NOTE_BG;
}
.callout-title {
  margin: 0;
  font-weight: 600;
  color: @NOTE_FG;
}
.callout-title * { color: inherit; }
.callout-icon {
  margin-right: 8px;
  font-size: 16px;
  line-height: 20px;
}
.callout > p { margin: 4px 0 0 0; }
.callout-note { border-left: 3px solid @NOTE_BD; background: @NOTE_BG; }
.callout-note .callout-title { color: @NOTE_FG; }
.callout-info { border-left: 3px solid @NOTE_BD; background: @NOTE_BG; }
.callout-info .callout-title { color: @NOTE_FG; }
.callout-tip { border-left: 3px solid @TIP_BD; background: @TIP_BG; }
.callout-tip .callout-title { color: @TIP_FG; }
.callout-important { border-left: 3px solid @IMPORTANT_BD; background: @IMPORTANT_BG; }
.callout-important .callout-title { color: @IMPORTANT_FG; }
.callout-warning { border-left: 3px solid @WARNING_BD; background: @WARNING_BG; }
.callout-warning .callout-title { color: @WARNING_FG; }
.callout-caution { border-left: 3px solid @CAUTION_BD; background: @CAUTION_BG; }
.callout-caution .callout-title { color: @CAUTION_FG; }
.callout-question { border-left: 3px solid @WARNING_BD; background: @WARNING_BG; }
.callout-question .callout-title { color: @WARNING_FG; }
.callout-danger { border-left: 3px solid @CAUTION_BD; background: @CAUTION_BG; }
.callout-danger .callout-title { color: @CAUTION_FG; }
.callout-success { border-left: 3px solid @TIP_BD; background: @TIP_BG; }
.callout-success .callout-title { color: @TIP_FG; }

section.footnotes {
  display: block;
  margin-top: 24px;
  border-top: 1px solid @BORDER;
  padding-top: 12px;
  font-size: 13px;
  color: @MUTED;
}
section.footnotes ol { margin: 8px 0 0 0; padding-left: 24px; }
section.footnotes li { margin: 4px 0; }
.footnote-backref { text-decoration: none; margin-left: 4px; }
sup { font-size: 75%; line-height: 0; }

.error { color: @ERROR; }

.code-wrap {
  border: 1px solid @BORDER;
  border-radius: 8px;
  margin: 18px 0;
  overflow: hidden;
}
.code-header {
  background: @CODE_BG;
  border-bottom: 1px solid @BORDER;
  padding: 4px 12px;
  font-size: 12px;
  color: @MUTED;
  line-height: 20px;
}
.code-lang { font-family: "Consolas", "Courier New", monospace; }
a.copy-btn {
  float: right;
  padding: 1px 10px;
  background: @BG;
  border: 1px solid @BORDER;
  border-radius: 4px;
  color: @MUTED;
  text-decoration: none;
  font-size: 12px;
  line-height: 18px;
}
.code-wrap pre {
  border: 0;
  border-radius: 0;
  margin: 0;
}

.md-code {
  width: 100%;
  padding: 10px 0;
  background: @CODE_BG;
  border-collapse: collapse;
}
.md-code td {
  border: none;
  padding: 0;
  vertical-align: top;
  font-family: "Consolas", "Courier New", monospace;
  font-size: 12.8px;
  line-height: 1.65;
  color: @FG;
}
.md-code .md-code-ln {
  width: 1%;
  padding: 0 10px 0 12px;
  text-align: right;
  color: @MUTED;
  white-space: nowrap;
}
.md-code .md-code-line {
  padding: 0 12px 0 4px;
  padding-left: 2em;
  text-indent: -2em;
  white-space: pre-wrap;
  word-wrap: break-word;
}

.math-display { display: block; margin: 10px auto; }
.math-src { color: @ERROR; }
.mermaid-wrap { text-align: center; margin: 12px 0; }
img.mermaid { max-width: 100%; height: auto; }
)css");
}

}  // namespace

QColor DocsReaderPageBackground(const theme_style::ThemePalette& palette) {
    return palette.surface;
}

QString DocsReaderStyleSheet(const DocsReaderPreferences& preferences, const theme_style::ThemePalette& palette) {
    const bool dark = palette.dark;
    const QColor surface_alt = palette.surface_alt.isValid() ? palette.surface_alt : palette.surface;
    const QColor code_bg = palette.code_bg.isValid() ? palette.code_bg : surface_alt;

    QString css = ReaderCssTemplate();
    css += HighlightCss(dark);

    const QString note_bd = dark ? QStringLiteral("#1f6feb") : QStringLiteral("#2471A3");
    const QString note_bg = dark ? QStringLiteral("#121d2f") : QStringLiteral("#eef5fb");
    const QString note_fg = dark ? QStringLiteral("#4493f8") : QStringLiteral("#2471A3");
    const QString tip_bd = dark ? QStringLiteral("#238636") : QStringLiteral("#1E8449");
    const QString tip_bg = dark ? QStringLiteral("#0f2417") : QStringLiteral("#e8f6ee");
    const QString tip_fg = dark ? QStringLiteral("#3fb950") : QStringLiteral("#1E8449");
    const QString important_bd = dark ? QStringLiteral("#8957e5") : QStringLiteral("#8E44AD");
    const QString important_bg = dark ? QStringLiteral("#1e1233") : QStringLiteral("#f3ecfb");
    const QString important_fg = dark ? QStringLiteral("#ab7df8") : QStringLiteral("#8E44AD");
    const QString warning_bd = dark ? QStringLiteral("#9e6a03") : QStringLiteral("#E67E22");
    const QString warning_bg = dark ? QStringLiteral("#2b2100") : QStringLiteral("#fdf2e7");
    const QString warning_fg = dark ? QStringLiteral("#d29922") : QStringLiteral("#E67E22");
    const QString caution_bd = dark ? QStringLiteral("#da3633") : QStringLiteral("#C0392B");
    const QString caution_bg = dark ? QStringLiteral("#2d1113") : QStringLiteral("#fbeceb");
    const QString caution_fg = dark ? QStringLiteral("#f85149") : QStringLiteral("#C0392B");

    const int font_size = qBound(10, preferences.font_size, 24);
    const int line_height = qBound(120, preferences.line_height_percent, 240);
    const QString measure = preferences.measure_px <= 0
                                ? QStringLiteral("none")
                                : QStringLiteral("%1px").arg(qBound(480, preferences.measure_px, 1600));

    const QPair<QString, QString> replacements[] = {
        {QStringLiteral("@BG"), CssColor(palette.surface)},
        {QStringLiteral("@FG"), CssColor(palette.ink)},
        {QStringLiteral("@MUTED"), CssColor(palette.ink_muted)},
        {QStringLiteral("@BORDER"), CssColor(palette.border)},
        {QStringLiteral("@ACCENT"), CssColor(palette.accent.accent)},
        {QStringLiteral("@CODE_BG"), CssColor(code_bg)},
        {QStringLiteral("@INLINE_CODE_BG"), CssColor(surface_alt)},
        {QStringLiteral("@TABLE_HEAD_BG"), CssColor(surface_alt)},
        {QStringLiteral("@QUOTE_BG"), CssColor(palette.info_card_bg)},
        {QStringLiteral("@ERROR"), CssColor(palette.danger)},
        {QStringLiteral("@NOTE_BD"), note_bd},
        {QStringLiteral("@NOTE_BG"), note_bg},
        {QStringLiteral("@NOTE_FG"), note_fg},
        {QStringLiteral("@TIP_BD"), tip_bd},
        {QStringLiteral("@TIP_BG"), tip_bg},
        {QStringLiteral("@TIP_FG"), tip_fg},
        {QStringLiteral("@IMPORTANT_BD"), important_bd},
        {QStringLiteral("@IMPORTANT_BG"), important_bg},
        {QStringLiteral("@IMPORTANT_FG"), important_fg},
        {QStringLiteral("@WARNING_BD"), warning_bd},
        {QStringLiteral("@WARNING_BG"), warning_bg},
        {QStringLiteral("@WARNING_FG"), warning_fg},
        {QStringLiteral("@CAUTION_BD"), caution_bd},
        {QStringLiteral("@CAUTION_BG"), caution_bg},
        {QStringLiteral("@CAUTION_FG"), caution_fg},
        {QStringLiteral("@FONT_FAMILY"), ReaderFontFamily()},
        {QStringLiteral("@FONT_SIZE"), QString::number(font_size)},
        {QStringLiteral("@LINE_HEIGHT"), QString::number(line_height / 100.0, 'f', 2)},
        {QStringLiteral("@MEASURE"), measure},
    };
    for (const auto& item : replacements) {
        css.replace(item.first, item.second);
    }
    return css;
}
