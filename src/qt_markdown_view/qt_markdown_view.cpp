#include "qt_markdown_view.h"

#include "html_escape.h"
#include "markdown_render_context.h"
#include "markdown_render_context_internal.h"
#include "markdown_theme.h"
#include "markdown_types.h"
#include "mdhtml_c_client.h"
#include "mermaid_svg_cleanup.h"
#include "qlitehtmlwidget.h"
#include "qt_md_font_metrics.h"
#include "render_cache.h"
#include "render_diagnostics.h"
#include "render_keys.h"
#include "svg_rasterizer.h"

#include <QBuffer>
#include <QClipboard>
#include <QColor>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QKeyEvent>
#include <QKeySequence>
#include <QPalette>
#include <QPointer>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollBar>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <thread>
#include <utility>

class QtMarkdownViewPrivate {
public:
    // 每视图一份渲染状态（缓存/计数/配置）；引擎由同步入口的线程局部
    // 默认实例提供，异步 worker 各自持有
    std::unique_ptr<MarkdownRenderContext> context_;
    // 当前的 mdhtml C ABI job 句柄；取消/换文档时置 cancel
    std::shared_ptr<MdHtmlJobHandle> core_job_;
    std::shared_ptr<MdViewCoreResult> pending_core_result_;
    std::shared_ptr<MdViewCorePrepared> pending_core_prepared_;
    QLiteHtmlWidget* html_ = nullptr;
    QFileSystemWatcher* watcher_ = nullptr;
    // "先删后建"保存时用来等文件回来，见 OnFileChanged
    QTimer* reload_timer_ = nullptr;
    // 缩放合并：连续滚轮/快捷键只应用最后一档
    QTimer* zoom_timer_ = nullptr;
    int reload_attempts_ = 0;
    QString markdown_;
    QString current_file_;
    QString committed_file_;
    QString base_dir_;
    // 资源回调按最后已提交文档的目录校验；派发期间不能提前换掉
    QString committed_base_dir_;
    QString committed_markdown_;
    QString committed_html_;
    bool has_committed_ = false;
    // 占位页只是屏幕上的临时内容；取消派发时用它回滚到已提交页
    bool placeholder_visible_ = false;
    int placeholder_scroll_ = 0;
    // 代码块 id → 原始代码文本，供"复制"链接取用；每次 ApplyDocument 重建
    QHash<QString, QString> code_blocks_;
    // 标题 slug → 元素 id，供页内锚点反查；同样每次 ApplyDocument 重建
    QHash<QString, QString> heading_ids_;
    // 当前文档的图片 token → pin 图；ApplyDocument 开头清空，provider 只读它
    QHash<QString, PinnedImage> document_pixmaps_;
    // 当前文档的 mj: token → 公式/Mermaid 源码
    QHash<QString, MarkdownImageInfo> image_info_;
    // 本次文档的标题大纲；与 heading_ids_ 同源
    QVector<MarkdownHeading> outline_;
    // 本次文档的结构块；与应用到控件的 HTML 同一次渲染产出
    QVector<MarkdownBlock> blocks_;
    // 锚点 → 文档 y。litehtml 的 anchorY 是 DOM 树搜索，滚动处理器按大纲
    // 反查当前章节时不能每帧每个标题各查一次；首次查询一次性填满
    mutable QHash<QString, int> anchor_y_cache_;
    mutable bool anchor_y_cache_dirty_ = true;
    // 缓存对应的布局代数；纯高度 resize 不会改变它，缓存得以保留
    mutable int anchor_y_layout_count_ = -1;
    qreal zoom_ = 1.0;
    bool code_line_numbers_ = false;
    bool formula_rendering_enabled_ = true;
    bool mermaid_rendering_enabled_ = true;
    MarkdownAdmonitionMode admonition_mode_ = MarkdownAdmonitionMode::kMpe;
    MarkdownMermaidBackend mermaid_backend_ = MarkdownMermaidBackend::kAuto;
    MarkdownFormulaBackend formula_backend_ = MarkdownFormulaBackend::kAuto;
    MarkdownSvgBackend svg_backend_ = MarkdownSvgBackend::kResvg;
    MarkdownTheme theme_ = MarkdownTheme::Light;
    // 宿主按主题注入的 CSS；空 = 无文档样式
    std::array<QString, kMarkdownThemeCount> theme_style_sheets_{};
    // 追加层：只在渲染时拼接，不改变 SetThemeStyleSheet 的“整份替换”语义
    std::array<QString, kMarkdownThemeCount> theme_style_sheet_appends_{};
    QColor page_background_ = Qt::transparent;
    bool page_background_set_ = false;
    // 转储时给每次 ApplyDocument 的源/最终 HTML 编号（仅诊断用）
    int dump_apply_index_ = 0;

    // 异步渲染状态。pending_* 只在 GUI 线程读写，提交前不碰已提交表
    quint64 render_request_id_ = 0;
    quint64 active_request_id_ = 0;
    bool rendering_ = false;
    bool pending_notify_reload_ = false;
    bool pending_notify_viewport_ = false;
    bool reload_notify_on_load_ = false;
    std::optional<int> pending_scroll_;
    int pending_total_ = 0;
    int pending_completed_ = 0;
    int pending_in_flight_ = 0;
    MarkdownEngineStatus highlight_engine_status_;
    MarkdownEngineStatus formula_engine_status_;
    MarkdownEngineStatus mermaid_engine_status_;
    QElapsedTimer request_clock_;
    MarkdownRenderTimings pending_timings_;
    MarkdownRenderTimings last_render_timings_;
    MarkdownDocumentStats document_stats_;
    MarkdownRenderHistory render_history_;
};

namespace {

// Public Qt enums mirror the stable C ABI numeric vocabulary.
#define QLITEMD_ASSERT_KIND(markdown_name, c_name)                              \
    static_assert(static_cast<int>(MarkdownBlockKind::markdown_name) == c_name, \
                  "MarkdownBlockKind drifted from mdhtml_c.h: " #c_name)
QLITEMD_ASSERT_KIND(kParagraph, MDHTML_BLOCK_PARAGRAPH);
QLITEMD_ASSERT_KIND(kHeading, MDHTML_BLOCK_HEADING);
QLITEMD_ASSERT_KIND(kBlockQuote, MDHTML_BLOCK_BLOCK_QUOTE);
QLITEMD_ASSERT_KIND(kList, MDHTML_BLOCK_LIST);
QLITEMD_ASSERT_KIND(kListItem, MDHTML_BLOCK_LIST_ITEM);
QLITEMD_ASSERT_KIND(kTaskItem, MDHTML_BLOCK_TASK_ITEM);
QLITEMD_ASSERT_KIND(kCodeBlock, MDHTML_BLOCK_CODE_BLOCK);
QLITEMD_ASSERT_KIND(kMathBlock, MDHTML_BLOCK_MATH_BLOCK);
QLITEMD_ASSERT_KIND(kMermaid, MDHTML_BLOCK_MERMAID);
QLITEMD_ASSERT_KIND(kTable, MDHTML_BLOCK_TABLE);
QLITEMD_ASSERT_KIND(kImage, MDHTML_BLOCK_IMAGE);
QLITEMD_ASSERT_KIND(kHtmlBlock, MDHTML_BLOCK_HTML_BLOCK);
QLITEMD_ASSERT_KIND(kAdmonition, MDHTML_BLOCK_ADMONITION);
QLITEMD_ASSERT_KIND(kFootnoteDef, MDHTML_BLOCK_FOOTNOTE_DEF);
QLITEMD_ASSERT_KIND(kThematicBreak, MDHTML_BLOCK_THEMATIC_BREAK);
QLITEMD_ASSERT_KIND(kOther, MDHTML_BLOCK_OTHER);
#undef QLITEMD_ASSERT_KIND

#define QLITEMD_ASSERT_ADMONITION(markdown_name, c_name)                             \
    static_assert(static_cast<int>(MarkdownAdmonitionKind::markdown_name) == c_name, \
                  "MarkdownAdmonitionKind drifted from mdhtml_c.h: " #c_name)
QLITEMD_ASSERT_ADMONITION(kNone, MDHTML_ADMONITION_KIND_NONE);
QLITEMD_ASSERT_ADMONITION(kNote, MDHTML_ADMONITION_KIND_NOTE);
QLITEMD_ASSERT_ADMONITION(kInfo, MDHTML_ADMONITION_KIND_INFO);
QLITEMD_ASSERT_ADMONITION(kTip, MDHTML_ADMONITION_KIND_TIP);
QLITEMD_ASSERT_ADMONITION(kImportant, MDHTML_ADMONITION_KIND_IMPORTANT);
QLITEMD_ASSERT_ADMONITION(kWarning, MDHTML_ADMONITION_KIND_WARNING);
QLITEMD_ASSERT_ADMONITION(kCaution, MDHTML_ADMONITION_KIND_CAUTION);
QLITEMD_ASSERT_ADMONITION(kDanger, MDHTML_ADMONITION_KIND_DANGER);
QLITEMD_ASSERT_ADMONITION(kSuccess, MDHTML_ADMONITION_KIND_SUCCESS);
QLITEMD_ASSERT_ADMONITION(kQuestion, MDHTML_ADMONITION_KIND_QUESTION);
#undef QLITEMD_ASSERT_ADMONITION

#define QLITEMD_ASSERT_DIAGRAM(markdown_name, c_name)                                \
    static_assert(static_cast<int>(MarkdownMermaidDiagram::markdown_name) == c_name, \
                  "MarkdownMermaidDiagram drifted from mdhtml_c.h: " #c_name)
QLITEMD_ASSERT_DIAGRAM(kUnknown, MDHTML_MERMAID_KIND_UNKNOWN);
QLITEMD_ASSERT_DIAGRAM(kFlowchart, MDHTML_MERMAID_KIND_FLOWCHART);
QLITEMD_ASSERT_DIAGRAM(kSequence, MDHTML_MERMAID_KIND_SEQUENCE);
QLITEMD_ASSERT_DIAGRAM(kClass, MDHTML_MERMAID_KIND_CLASS);
QLITEMD_ASSERT_DIAGRAM(kState, MDHTML_MERMAID_KIND_STATE);
QLITEMD_ASSERT_DIAGRAM(kEr, MDHTML_MERMAID_KIND_ER);
QLITEMD_ASSERT_DIAGRAM(kGantt, MDHTML_MERMAID_KIND_GANTT);
QLITEMD_ASSERT_DIAGRAM(kPie, MDHTML_MERMAID_KIND_PIE);
QLITEMD_ASSERT_DIAGRAM(kJourney, MDHTML_MERMAID_KIND_JOURNEY);
QLITEMD_ASSERT_DIAGRAM(kGitGraph, MDHTML_MERMAID_KIND_GIT_GRAPH);
QLITEMD_ASSERT_DIAGRAM(kMindmap, MDHTML_MERMAID_KIND_MINDMAP);
QLITEMD_ASSERT_DIAGRAM(kTimeline, MDHTML_MERMAID_KIND_TIMELINE);
#undef QLITEMD_ASSERT_DIAGRAM

struct MdViewPreparedAsset {
    QString token;
    MarkdownImageInfo info;
    QImage image;
    QByteArray png;
    int width = 0;
    int height = 0;
};

}  // namespace

// Images rasterized by the wait thread. QImage is safe off the GUI thread;
// QPixmap conversion happens in OnCoreRenderFinished.
struct MdViewCorePrepared {
    QVector<MdViewPreparedAsset> assets;
    QString body_html;
    int formula_failures = 0;
    int mermaid_failures = 0;
    int formula_disk_hits = 0;
    int mermaid_disk_hits = 0;
    int disk_hits = 0;
};

namespace {

// "先删后建"保存的等待节奏：每 100ms 看一次，最多等 5 秒
constexpr int kReloadIntervalMs = 100;
constexpr int kReloadMaxAttempts = 50;

// 缩放：步进 1.1 倍，范围与上游示例一致；再大中文会糊、再小认不出字
constexpr qreal kZoomStep = 1.1;
constexpr qreal kZoomMin = 0.3;
constexpr qreal kZoomMax = 5.0;
// 连续缩放停止多久后应用最后一档：太短会把每格滚轮都排一次
constexpr int kZoomApplyDelayMs = 150;

QUrl BaseUrlForDir(const QString& base_dir) {
    if (base_dir.isEmpty()) {
        return QUrl();
    }
    QUrl base = QUrl::fromLocalFile(base_dir);
    base.setPath(base.path() + QLatin1Char('/'));
    return base;
}

QUrl ResolveImageUrl(const QString& src, const QString& base_dir) {
    const QString unescaped = UnescapeHtml(src);
    const QUrl url = QUrl::fromEncoded(unescaped.toUtf8(), QUrl::TolerantMode);
    if (url.scheme().isEmpty() || url.isRelative()) {
        return BaseUrlForDir(base_dir).resolved(url);
    }
    return url;
}

QByteArray PixmapToPng(const QPixmap& pixmap) {
    if (pixmap.isNull()) {
        return {};
    }
    QByteArray bytes;
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::WriteOnly) || !pixmap.save(&buffer, "PNG")) {
        return {};
    }
    return bytes;
}

QByteArray DecodeDataUriImage(const QUrl& url) {
    const QString text = url.toString();
    if (!text.startsWith(QLatin1String("data:"), Qt::CaseInsensitive)) {
        return {};
    }
    const int comma = text.indexOf(QLatin1Char(','));
    if (comma < 0) {
        return {};
    }
    const QString meta = text.mid(5, comma - 5);
    const QString payload = text.mid(comma + 1);
    QByteArray raw;
    if (meta.contains(QLatin1String(";base64"), Qt::CaseInsensitive)) {
        raw = QByteArray::fromBase64(payload.toLatin1());
    } else {
        raw = QUrl::fromPercentEncoding(payload.toUtf8()).toUtf8();
    }
    if (raw.isEmpty()) {
        return {};
    }
    QImage image;
    if (!image.loadFromData(raw)) {
        return {};
    }
    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) {
        return {};
    }
    return png;
}

QString ExportImageExtension(const QUrl& url) {
    QString suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
    static const QRegularExpression kSafeSuffix(QStringLiteral("^[a-z0-9]+$"));
    if (!kSafeSuffix.match(suffix).hasMatch()) {
        suffix = QStringLiteral("png");
    }
    return suffix;
}

QColor SearchHighlightColor(MarkdownTheme theme) {
    // Keep the document mark in the same color family as the side-panel search
    // results. The alpha keeps the underlying text color readable.
    return theme == MarkdownTheme::Dark ? QColor(255, 214, 102, 90) : QColor(255, 196, 0, 72);
}

QString WrapDocument(const QString& body, const QString& css) {
    // 正文包一层 .md-page：限宽/居中/内边距都在这一层做。qlitehtml 里 body
    // 的尺寸恒等于视口（container_qpainter.cpp 的 hit-test 注释），body 上写
    // max-width 与自动边距不可靠，必须用普通 div
    return QStringLiteral(
               "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
               "<style>%1</style></head><body>"
               "<div class=\"md-page\">%2</div></body></html>")
        .arg(css, body);
}

bool ReadMarkdownFile(const QString& path, QString* text) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    *text = QString::fromUtf8(file.readAll());
    return true;
}

QString AssetKindName(const MdViewCoreAsset& asset) {
    return asset.formula ? QStringLiteral("formula") : QStringLiteral("mermaid");
}

// Keep the adapter's historical mj: token scheme: public APIs, the qlitehtml
// pixmap callback and ExportHtml all key on it.
QString SvgBackendKey(MarkdownSvgBackend backend) {
    return backend == MarkdownSvgBackend::kQtSvg ? QStringLiteral("qtsvg") : QStringLiteral("resvg");
}

QString AssetToken(const MdViewCoreAsset& asset, MarkdownTheme theme, const QColor& formula_color,
                   MarkdownMermaidBackend mermaid_backend, MarkdownFormulaBackend formula_backend,
                   MarkdownSvgBackend svg_backend) {
    if (asset.formula) {
        return MakeImageToken(QStringLiteral("f/"),
                              FormulaRenderKey(asset.source, asset.display, formula_color, formula_backend) +
                                  QStringLiteral("|svg:") + SvgBackendKey(svg_backend));
    }
    return MakeImageToken(QStringLiteral("m/"), MermaidRenderKey(asset.source, theme, mermaid_backend) +
                                                    QStringLiteral("|svg:") + SvgBackendKey(svg_backend));
}

QString AssetDiskKey(const MdViewCoreAsset& asset, MarkdownTheme theme, const QColor& formula_color,
                     MarkdownMermaidBackend mermaid_backend, MarkdownFormulaBackend formula_backend,
                     MarkdownSvgBackend svg_backend) {
    if (asset.formula) {
        return MakeRenderCacheKey(QStringLiteral("formula"), asset.source.trimmed(),
                                  FormulaRenderKey(asset.source, asset.display, formula_color, formula_backend) +
                                      QStringLiteral("|svg:") + SvgBackendKey(svg_backend));
    }
    return MakeRenderCacheKey(
        QStringLiteral("mermaid"), asset.source,
        MermaidRenderVariant(theme, mermaid_backend) + QStringLiteral("|svg:") + SvgBackendKey(svg_backend));
}

bool RasterizeAssetSvg(const MdViewCoreAsset& asset, MarkdownSvgBackend svg_backend, QImage* image, QString* error) {
    QString svg = asset.svg;
    // QtSvg needs the compatibility pass the old Mermaid renderer applied;
    // resvg consumes merman's output as-is.
    if (svg_backend == MarkdownSvgBackend::kQtSvg && !asset.formula) {
        svg = CleanSvg(svg);
        svg = InlineSvgCss(svg, MermaidFontFamily());
        svg = InlineSvgMarkers(svg);
    }
    qreal scale = 2.0;
    constexpr qreal kMaxRasterPixels = 4096.0 * 4096.0;
    const qreal area = qreal(asset.width) * qreal(asset.height);
    if (area > 0.0 && area * scale * scale > kMaxRasterPixels) {
        scale = std::sqrt(kMaxRasterPixels / area);
    }
    return RasterizeSvg(svg.toUtf8(), QSizeF(asset.width, asset.height), scale, MermaidFontFamily(), image, error,
                        svg_backend);
}

QByteArray EncodePngImage(const QImage& image) {
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG")) {
        return {};
    }
    return png;
}

// Runs on the wait thread: turns every core SVG into a QImage, reusing the
// persistent PNG cache when possible, and rewrites asset URLs back to mj:
// tokens. GUI work (QPixmap) is left to OnCoreRenderFinished.
void PrepareCoreAssets(const MdViewCoreResult& result, MarkdownTheme theme, const QColor& formula_color,
                       MarkdownFormulaBackend formula_backend, MarkdownMermaidBackend mermaid_backend,
                       MarkdownSvgBackend svg_backend, const RenderCacheConfig& formula_config,
                       const RenderCacheConfig& mermaid_config, MdViewCorePrepared* prepared) {
    prepared->body_html = result.html;
    for (const MdViewCoreAsset& asset : result.assets) {
        const QString token = AssetToken(asset, theme, formula_color, mermaid_backend, formula_backend, svg_backend);
        MdViewPreparedAsset entry;
        entry.token = token;
        if (asset.formula) {
            entry.info.kind = MarkdownImageKind::kFormula;
            entry.info.source = asset.source;
            entry.info.display = asset.display;
        } else {
            entry.info.kind = MarkdownImageKind::kMermaid;
            entry.info.source = asset.source;
            entry.info.display = false;
        }

        const QString kind_name = AssetKindName(asset);
        const RenderCacheConfig& config = asset.formula ? formula_config : mermaid_config;
        const QString disk_key =
            AssetDiskKey(asset, theme, formula_color, mermaid_backend, formula_backend, svg_backend);
        CachedImage cached;
        if (config.enabled && LoadRenderCacheEntry(config, kind_name, disk_key, &cached) && !cached.isNull()) {
            entry.image = QImage::fromData(cached.png_bytes);
            if (!entry.image.isNull()) {
                entry.png = cached.png_bytes;
                entry.width = cached.layout_width;
                entry.height = cached.layout_height;
                ++prepared->disk_hits;
                if (asset.formula) {
                    ++prepared->formula_disk_hits;
                } else {
                    ++prepared->mermaid_disk_hits;
                }
            }
        }

        if (entry.image.isNull()) {
            QString raster_error;
            if (!RasterizeAssetSvg(asset, svg_backend, &entry.image, &raster_error) || entry.image.isNull()) {
                if (asset.formula) {
                    ++prepared->formula_failures;
                } else {
                    ++prepared->mermaid_failures;
                }
                continue;
            }
            entry.width = qMax(1, asset.width);
            entry.height = qMax(1, asset.height);
            entry.png = EncodePngImage(entry.image);
            if (config.enabled && !entry.png.isEmpty()) {
                StoreRenderCacheEntry(config, kind_name, disk_key, CachedImage{entry.png, entry.width, entry.height});
            }
        }

        prepared->assets.push_back(std::move(entry));
        prepared->body_html.replace(QStringLiteral("qlitemd-asset:") + asset.id, token);
    }
}

struct CoreProgressRelay {
    std::function<void(int, int, int)> deliver;
};

void CoreProgressCallback(void* user_data, int completed, int total, int in_flight) {
    auto* relay = static_cast<CoreProgressRelay*>(user_data);
    if (relay != nullptr && relay->deliver) {
        relay->deliver(completed, total, in_flight);
    }
}

}  // namespace

QString MakeImageToken(const QString& prefix, const QString& cache_key) {
    const QByteArray digest = QCryptographicHash::hash(cache_key.toUtf8(), QCryptographicHash::Sha256).toHex();
    return QStringLiteral("mj:") + prefix + QString::fromLatin1(digest);
}

// 实现见头文件注释（两道闸）。留在自由函数里是为了可测：资源回调是
// qlitehtml 的私有路径，单测从这层进去就够了
QByteArray ReadResourceForUrl(const QUrl& url, const QString& base_dir) {
    // 公式图是 data URI 内联进来的（formula_renderer 产出），这里解码还原。
    // 用 data URI 而不是自定义 scheme，是因为后者会被 qlitehtml 当主机名做
    // 浏览器式扩展（实测 mj://0 → mj://0.0.0.0），回调里对不上号
    static const QString kPngPrefix = QStringLiteral("data:image/png;base64,");
    const QString text = url.toString();
    if (text.startsWith(kPngPrefix)) {
        // 编码后长度先卡一刀：解码后再量就晚了（内存已经吃进去）
        constexpr int kMaxDecodedBytes = 16 * 1024 * 1024;
        const int encoded_len = text.size() - kPngPrefix.size();
        if (encoded_len > (kMaxDecodedBytes / 3 + 1) * 4) {
            qWarning() << "markdown: data URI exceeds the 16MB decode limit";
            return {};
        }
        return QByteArray::fromBase64(text.mid(kPngPrefix.size()).toLatin1());
    }

    if (!url.isLocalFile() || base_dir.isEmpty()) {
        return {};
    }
    const QString base = QFileInfo(base_dir).canonicalFilePath();
    if (base.isEmpty()) {
        return {};
    }
    const QString path = QFileInfo(url.toLocalFile()).canonicalFilePath();
    if (path.isEmpty()) {
        return {};
    }
#ifdef Q_OS_WIN
    const Qt::CaseSensitivity kCase = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity kCase = Qt::CaseSensitive;
#endif
    if (path.compare(base, kCase) != 0 && !path.startsWith(base + QLatin1Char('/'), kCase)) {
        qWarning() << "markdown: local resource outside the document dir, rejected:" << path;
        return {};
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

QtMarkdownView::QtMarkdownView(QWidget* parent) : QWidget(parent), d_ptr(new QtMarkdownViewPrivate) {
    d_func()->context_.reset(new MarkdownRenderContext);
    if (!IsSvgBackendAvailable(d_func()->svg_backend_)) {
        d_func()->svg_backend_ = MarkdownSvgBackend::kQtSvg;
    }
    initUi();
    initSignals();
}

QString CopyTextForLink(const QUrl& url, const QHash<QString, QString>& blocks) {
    if (url.scheme() != QLatin1String("copy")) {
        return QString();
    }
    return blocks.value(url.path());
}

QtMarkdownViewPrivate* QtMarkdownView::d_func() const {
    return d_ptr.data();
}

QString QtMarkdownView::current_file() const {
    return d_func()->committed_file_;
}

bool QtMarkdownView::has_document() const {
    return d_func()->has_committed_;
}

bool QtMarkdownView::is_rendering() const {
    return d_func()->rendering_;
}

QString QtMarkdownView::pending_file() const {
    return d_func()->rendering_ ? d_func()->current_file_ : QString();
}

bool QtMarkdownView::code_line_numbers() const {
    return d_func()->code_line_numbers_;
}

bool QtMarkdownView::formula_rendering_enabled() const {
    return d_func()->formula_rendering_enabled_;
}

bool QtMarkdownView::mermaid_rendering_enabled() const {
    return d_func()->mermaid_rendering_enabled_;
}

MarkdownMermaidBackend QtMarkdownView::mermaid_backend() const {
    return d_func()->mermaid_backend_;
}

MarkdownFormulaBackend QtMarkdownView::formula_backend() const {
    return d_func()->formula_backend_;
}

MarkdownSvgBackend QtMarkdownView::svg_backend() const {
    return d_func()->svg_backend_;
}

MarkdownAdmonitionMode QtMarkdownView::admonition_mode() const {
    return d_func()->admonition_mode_;
}

MarkdownTheme QtMarkdownView::theme() const {
    return d_func()->theme_;
}

qreal QtMarkdownView::zoom() const {
    return d_func()->zoom_;
}

MarkdownDocumentStats QtMarkdownView::document_stats() const {
    return d_func()->document_stats_;
}

MarkdownRenderTimings QtMarkdownView::last_render_timings() const {
    return d_func()->last_render_timings_;
}

MarkdownRenderHistory QtMarkdownView::render_history() const {
    return d_func()->render_history_;
}

const QVector<MarkdownHeading>& QtMarkdownView::outline() const {
    return d_func()->outline_;
}

const QVector<MarkdownBlock>& QtMarkdownView::blocks() const {
    return d_func()->blocks_;
}

// 析构写在 .cpp：成员里只有第三方控件的前向声明，需要完整类型才能生成
QtMarkdownView::~QtMarkdownView() {
    if (d_func()->core_job_) {
        d_func()->core_job_->Cancel();
    }
}

void QtMarkdownView::initUi() {
    setObjectName(QStringLiteral("markdownView"));

    d_func()->html_ = new QLiteHtmlWidget(this);
    d_func()->html_->setObjectName(QStringLiteral("markdownHtml"));
    d_func()->html_->setSearchHighlightColor(SearchHighlightColor(d_func()->theme_));
    // 只换族、保留 QLiteHtmlWidget 默认的 16pt 字号：litehtml 拿默认字号的
    // 点数当像素基准，整份替换成应用字体的 9pt 会把没有显式字号的元素
    // （表格等）压小一档
    QFont document_font = d_func()->html_->defaultFont();
    document_font.setFamily(font().family());
    d_func()->html_->setDefaultFont(document_font);
    d_func()->html_->setResourceHandler([this](const QUrl& url) {
        // provider 未接住的 token 不当作资源加载失败，避免误报
        if (url.scheme() == QLatin1String("mj")) {
            return QByteArray();
        }
        const QByteArray data = ReadResourceForUrl(url, d_func()->committed_base_dir_);
        if (data.isEmpty() && url.scheme() != QLatin1String("data")) {
            emit resourceLoadFailed(url);
        }
        const MarkdownDiagnostics diagnostics = d_func()->context_->diagnostics();
        if (diagnostics.trace) {
            // data URI 的字符串就是整张 PNG，日志里不展开
            const QString label = url.scheme() == QLatin1String("data") ? QStringLiteral("data URI") : url.toString();
            TraceRender(diagnostics, QStringLiteral("resource %1: %2 bytes").arg(label).arg(data.size()));
        }
        return data;
    });
    // 公式/图表图片直供：只处理本模块注册过的 mj: token，其余走 DataCallback
    d_func()->html_->setPixmapCallBack([this](const QUrl& url) {
        if (url.scheme() != QLatin1String("mj")) {
            return QPixmap();
        }
        const QString token = QString::fromLatin1(url.toEncoded());
        const auto it = d_func()->document_pixmaps_.constFind(token);
        if (it == d_func()->document_pixmaps_.constEnd()) {
            qWarning() << "markdown: pixmap provider miss for" << url;
            return QPixmap();
        }
        return it->pixmap;
    });
    // 缩放快捷键与 Ctrl+C 要做成控件的内置能力：Wheel 发到 viewport、
    // KeyPress 发到 widget 本身，两处都装（见 eventFilter）
    d_func()->html_->setFocusPolicy(Qt::StrongFocus);
    d_func()->html_->installEventFilter(this);
    d_func()->html_->viewport()->installEventFilter(this);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(d_func()->html_);
}

void QtMarkdownView::initSignals() {
    // copy: 是代码块的"复制"链接（渲染层产出），在这里就地处理、不往宿主抛：
    // 它不是导航请求，宿主不需要知道
    connect(d_func()->html_, &QLiteHtmlWidget::linkClicked, this, [this](const QUrl& url) {
        if (url.scheme() == QLatin1String("copy")) {
            const QString text = CopyTextForLink(url, d_func()->code_blocks_);
            if (!text.isEmpty()) {
                QGuiApplication::clipboard()->setText(text);
                emit codeCopied();
            }
            return;
        }
        emit linkClicked(url);
    });
    connect(d_func()->html_, &QLiteHtmlWidget::imageClicked, this, &QtMarkdownView::imageClicked);
    connect(d_func()->html_, &QLiteHtmlWidget::imageContextMenuRequested, this,
            &QtMarkdownView::imageContextMenuRequested);

    // 滚动联动只报位置，不在这里反查章节：策略归宿主（见 outline()）
    connect(d_func()->html_->verticalScrollBar(), &QScrollBar::valueChanged, this, &QtMarkdownView::viewportScrolled);

    d_func()->watcher_ = new QFileSystemWatcher(this);
    connect(d_func()->watcher_, &QFileSystemWatcher::fileChanged, this, [this](const QString&) { OnFileChanged(); });

    // 缩放合并：只在停手后排最后一档
    d_func()->zoom_timer_ = new QTimer(this);
    d_func()->zoom_timer_->setSingleShot(true);
    d_func()->zoom_timer_->setInterval(kZoomApplyDelayMs);
    connect(d_func()->zoom_timer_, &QTimer::timeout, this, &QtMarkdownView::ApplyPendingZoom);

    // 不是 singleShot：文件被删后要持续等它回来，见 OnFileChanged
    d_func()->reload_timer_ = new QTimer(this);
    d_func()->reload_timer_->setInterval(kReloadIntervalMs);
    connect(d_func()->reload_timer_, &QTimer::timeout, this, &QtMarkdownView::OnReloadTick);

    // 缩放的键盘快捷键走 QShortcut（WindowShortcut）：eventFilter 那条路要求
    // 焦点先在预览上，而查看窗口刚打开时焦点不在（实测 Ctrl+= 不生效），
    // "窗口激活就能按"才是查看器该有的行为
    auto add_zoom_shortcut = [this](const QKeySequence& keys, qreal factor, bool reset) {
        auto* shortcut = new QShortcut(keys, this);
        shortcut->setContext(Qt::WindowShortcut);
        connect(shortcut, &QShortcut::activated, this,
                [this, factor, reset] { SetZoom(reset ? 1.0 : d_func()->zoom_ * factor); });
    };
    add_zoom_shortcut(QKeySequence::ZoomIn, kZoomStep, false);
    add_zoom_shortcut(QKeySequence::ZoomOut, 1.0 / kZoomStep, false);
    add_zoom_shortcut(QKeySequence(QStringLiteral("Ctrl+=")), kZoomStep, false);
    add_zoom_shortcut(QKeySequence(QStringLiteral("Ctrl+-")), 1.0 / kZoomStep, false);
    add_zoom_shortcut(QKeySequence(QStringLiteral("Ctrl+0")), 1.0, true);
}

bool QtMarkdownView::eventFilter(QObject* watched, QEvent* event) {
    const bool from_html = watched == d_func()->html_ || watched == d_func()->html_->viewport();
    if (from_html && event->type() == QEvent::Wheel) {
        auto* wheel = static_cast<QWheelEvent*>(event);
        if (wheel->modifiers().testFlag(Qt::ControlModifier)) {
            const int delta = wheel->angleDelta().y();
            if (delta != 0) {
                SetZoom(d_func()->zoom_ * (delta > 0 ? kZoomStep : 1.0 / kZoomStep));
                return true;  // 拦下：不拦会同时滚页面
            }
        }
    }
    if (from_html && event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        // QAbstractScrollArea 的默认按键处理会把 Copy 吞掉，选中文本复制不了。
        // 键盘缩放不在这里做——那条路要求焦点先在预览上，走 QShortcut（见
        // initSignals）
        if (key->matches(QKeySequence::Copy)) {
            const QString selected = d_func()->html_->selectedText();
            if (!selected.isEmpty()) {
                QGuiApplication::clipboard()->setText(selected);
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void QtMarkdownView::SetZoom(qreal factor) {
    const qreal next = qBound(kZoomMin, factor, kZoomMax);
    if (qFuzzyCompare(next, d_func()->zoom_)) {
        return;
    }
    // 先改对外状态，连续按键不丢档；控件与重排交给定时器合并
    d_func()->zoom_ = next;
    emit zoomChanged(d_func()->zoom_);
    d_func()->zoom_timer_->start();
}

void QtMarkdownView::SetZoomFactor(qreal factor) {
    SetZoom(factor);
}

void QtMarkdownView::ZoomIn() {
    SetZoom(d_func()->zoom_ * kZoomStep);
}

void QtMarkdownView::ZoomOut() {
    SetZoom(d_func()->zoom_ / kZoomStep);
}

void QtMarkdownView::ResetZoom() {
    SetZoom(1.0);
}

int QtMarkdownView::ScrollPosition() const {
    return d_func()->html_->verticalScrollBar()->value();
}

void QtMarkdownView::SetScrollPosition(int y) {
    // 挂起的缩放会重排，滚动值随之漂移；先落地再设
    FlushPendingZoom();
    d_func()->html_->verticalScrollBar()->setValue(y);
}

int QtMarkdownView::DocumentHeight() const {
    return d_func()->html_ != nullptr ? d_func()->html_->documentHeight() : 0;
}

int QtMarkdownView::ViewportHeight() const {
    if (d_func()->html_ == nullptr) {
        return 0;
    }
    // 滚动条与 DocumentHeight 都是虚拟像素：视口高度要除掉缩放，
    // 否则阅读进度在非 100% 缩放下分母偏大/偏小。
    const qreal zoom = d_func()->html_->zoomFactor();
    if (zoom <= 0.0) {
        return 0;
    }
    return qRound(d_func()->html_->viewport()->height() / zoom);
}

int QtMarkdownView::layout_count() const {
    return d_func()->html_->layoutCount();
}

void QtMarkdownView::ApplyPendingZoom() {
    if (qFuzzyCompare(d_func()->html_->zoomFactor(), d_func()->zoom_)) {
        return;
    }
    d_func()->html_->setZoomFactor(d_func()->zoom_);
    // 锚点缓存不在这里失效：布局代数变了，下次 AnchorY 查询自然会重填
}

void QtMarkdownView::FlushPendingZoom() {
    d_func()->zoom_timer_->stop();
    ApplyPendingZoom();
}

bool QtMarkdownView::LoadFile(const QString& path) {
    const bool notify_reload = d_func()->reload_notify_on_load_;
    d_func()->reload_notify_on_load_ = false;
    QString text;
    if (!ReadMarkdownFile(path, &text)) {
        ClearDocument();
        ShowMessage(QStringLiteral("无法打开文件：%1").arg(path));
        emit loadFailed(path, QStringLiteral("无法打开文件"));
        return false;
    }

    // 换文件才丢缓存：同一文件的重载（watchdog）要留住复用价值；SetContent
    // 是编辑器路径，每次清会把"改一个字重算全部公式"的代价请回来——那条路由
    // 宿主自己按需调 ClearRenderCaches()（或
    // render_context().ClearMemoryCaches()）
    if (path != d_func()->current_file_) {
        d_func()->context_->ClearMemoryCaches();
    }
    d_func()->markdown_ = text;
    d_func()->current_file_ = path;
    d_func()->base_dir_ = QFileInfo(path).absolutePath();
    WatchCurrentFile();
    ApplyDocument(false, notify_reload);
    return true;
}

void QtMarkdownView::SetContent(const QString& markdown, const QString& base_dir) {
    ClearDocument();  // 先清空（它会清 d_func()->markdown_/d_func()->base_dir_），再落新内容
    d_func()->markdown_ = markdown;
    d_func()->base_dir_ = base_dir;
    ApplyDocument();
}

void QtMarkdownView::ShowPlaceholder(const QString& text) {
    // 只在第一次换成占位页时记滚动位置；后续调用读到的已经是占位页的 0
    if (!d_func()->placeholder_visible_) {
        d_func()->placeholder_scroll_ = d_func()->html_->verticalScrollBar()->value();
    }
    d_func()->placeholder_visible_ = true;
    d_func()->zoom_timer_->stop();
    d_func()->html_->setZoomFactorWithoutRender(d_func()->zoom_);
    d_func()->html_->setUrl(BaseUrlForDir(d_func()->base_dir_));
    // qlitehtml 的 vh 在 padding/height 里会退化成裸数值，这里按视口高度
    // 算像素。行盒撑满内容区，单行文字自然垂直居中；高度也把主题背景铺满
    constexpr int kPagePadding = 24;
    const int viewport_height = d_func()->html_->viewport()->height();
    const int content_height = qMax(0, viewport_height - 2 * kPagePadding);
    d_func()->html_->setHtml(WrapDocument(QStringLiteral("<div style=\"height:%1px; line-height:%2px;"
                                                         " text-align:center;\">%3</div>")
                                              .arg(content_height)
                                              .arg(content_height)
                                              .arg(text.toHtmlEscaped()),
                                          CssForTheme(d_func()->theme_)));
}

void QtMarkdownView::ScrollToAnchor(const QString& anchor) {
    if (anchor.isEmpty()) {
        return;
    }
    // 挂起的缩放不落地，anchorY 会按旧布局算、按旧 maximum 钳位
    FlushPendingZoom();
    // 用户写的锚点是 slug（可能是 CJK），元素的 id 是纯 ASCII 的 h-N——查表
    // 换过去（表在 ApplyDocument 里建好）。查不到就原样透传：手写的
    // <a name="x"> 这类锚点还得靠 litehtml 自己找
    d_func()->html_->scrollToAnchor(d_func()->heading_ids_.value(anchor, anchor));
}

std::optional<int> QtMarkdownView::AnchorY(const QString& anchor) const {
    if (d_func()->heading_ids_.constFind(anchor) == d_func()->heading_ids_.constEnd()) {
        return std::nullopt;
    }
    // 用布局代数判新鲜度：纯高度 resize 不重排、代数不变，缓存可以继续用；
    // 宽度/缩放/换文档引起重排后代数变化，查询时自然重填。不依赖信号时序
    const int layout_count = d_func()->html_->layoutCount();
    if (d_func()->anchor_y_cache_dirty_ || d_func()->anchor_y_layout_count_ != layout_count) {
        // 一次性查完整张大表：宿主按滚动位置反查章节时是每帧遍历，逐次下探
        // litehtml 会把 O(n) 次 DOM 搜索压在滚动路径上
        d_func()->anchor_y_cache_.clear();
        for (const MarkdownHeading& heading : d_func()->outline_) {
            const auto id = d_func()->heading_ids_.constFind(heading.anchor);
            if (id == d_func()->heading_ids_.constEnd()) {
                continue;
            }
            const int y = d_func()->html_->anchorY(id.value());
            if (y >= 0) {
                d_func()->anchor_y_cache_.insert(heading.anchor, y);
            }
        }
        d_func()->anchor_y_layout_count_ = layout_count;
        // 布局尚未发生（全都没查到）时保持 dirty，下一次再试
        d_func()->anchor_y_cache_dirty_ = !d_func()->outline_.isEmpty() && d_func()->anchor_y_cache_.isEmpty();
    }
    const auto cached = d_func()->anchor_y_cache_.constFind(anchor);
    if (cached == d_func()->anchor_y_cache_.constEnd()) {
        return std::nullopt;
    }
    return cached.value();
}

void QtMarkdownView::InvalidateAnchorYCache() {
    d_func()->anchor_y_cache_.clear();
    d_func()->anchor_y_cache_dirty_ = true;
}

bool QtMarkdownView::FindText(const QString& text, FindFlags flags, bool* wrapped, bool incremental, int* match_index,
                              int* match_count) {
    if (text.isEmpty()) {
        return false;  // 空串不是"找全部"，是误用；选区与滚动都别动
    }
    // 未落地的缩放会在 150ms 后重排，命中位置随之漂移
    FlushPendingZoom();
    // 控件只在"绕回"时写 wrapped，没绕回就原样留着——宿主拿到的会是个没初始化的
    // 值。这里先清零，把契约补成"每次调用都有效"
    if (wrapped != nullptr) {
        *wrapped = false;
    }
    if (match_index != nullptr) {
        *match_index = -1;
    }
    if (match_count != nullptr) {
        *match_count = 0;
    }
    QTextDocument::FindFlags qt_flags;
    if (flags & FindFlag::FindBackward) {
        qt_flags |= QTextDocument::FindBackward;
    }
    if (flags & FindFlag::FindCaseSensitively) {
        qt_flags |= QTextDocument::FindCaseSensitively;
    }
    if (flags & FindFlag::FindWholeWords) {
        qt_flags |= QTextDocument::FindWholeWords;
    }
    return d_func()->html_->findText(text, qt_flags, incremental, wrapped, match_index, match_count);
}

void QtMarkdownView::ClearSelection() {
    d_func()->html_->clearSelection();
}

bool QtMarkdownView::has_selection() const {
    return !d_func()->html_->selectedText().isEmpty();
}

bool QtMarkdownView::ExportHtml(const QString& html_path, QString* error) const {
    auto fail = [error](const QString& message) {
        if (error != nullptr) {
            *error = message;
        }
        return false;
    };
    if (d_func()->rendering_) {
        return fail(QStringLiteral("文档还在渲染"));
    }
    if (!d_func()->has_committed_ || d_func()->committed_html_.isEmpty()) {
        return fail(QStringLiteral("没有可导出的文档"));
    }
    if (html_path.isEmpty()) {
        return fail(QStringLiteral("导出路径为空"));
    }

    const QFileInfo html_info(html_path);
    const QDir target_dir = html_info.absoluteDir();
    const QString base_name =
        html_info.completeBaseName().isEmpty() ? QStringLiteral("document") : html_info.completeBaseName();
    const QString asset_dir_name = base_name + QStringLiteral("_files");
    const QString asset_dir_path = target_dir.filePath(asset_dir_name);
    const bool asset_dir_existed = QDir(asset_dir_path).exists();
    bool asset_dir_created = false;
    bool fatal_asset = false;
    QHash<QByteArray, QString> written;
    QHash<QString, QString> resolved;

    auto fail_cleaning = [&](const QString& message) {
        if (asset_dir_created && !asset_dir_existed) {
            QDir(asset_dir_path).removeRecursively();
        }
        return fail(message);
    };

    auto write_asset = [&](const QByteArray& bytes, const QString& prefix, const QString& extension) -> QString {
        if (bytes.isEmpty()) {
            return QString();
        }
        const QByteArray digest = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex().left(16);
        if (const auto it = written.constFind(digest); it != written.constEnd()) {
            return it.value();
        }
        const QString file_name = prefix + QString::fromLatin1(digest) + QLatin1Char('.') + extension;
        if (!asset_dir_created) {
            if (!QDir().mkpath(asset_dir_path)) {
                return QString();
            }
            asset_dir_created = true;
        }
        QFile file(QDir(asset_dir_path).filePath(file_name));
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            return QString();
        }
        const QString relative =
            QString::fromLatin1(QUrl::toPercentEncoding(asset_dir_name)) + QLatin1Char('/') + file_name;
        written.insert(digest, relative);
        return relative;
    };

    const auto relative_for_src = [&](const QString& src) -> QString {
        const auto cached = resolved.constFind(src);
        if (cached != resolved.constEnd()) {
            return cached.value();
        }
        QString relative;
        const QUrl url = ResolveImageUrl(src, d_func()->committed_base_dir_);
        if (url.scheme() == QLatin1String("mj")) {
            const QString token = QString::fromLatin1(url.toEncoded());
            const PinnedImage pinned = d_func()->document_pixmaps_.value(token);
            // 新渲图走 worker 编的原始 PNG 直写；跨代缓存命中图无 png，
            // 退回 QPixmap 重编码（与旧行为一致）
            const QByteArray png = !pinned.png_bytes.isEmpty() ? pinned.png_bytes : PixmapToPng(pinned.pixmap);
            if (png.isEmpty()) {
                fatal_asset = true;
                return QString();
            }
            const bool formula = token.startsWith(QLatin1String("mj:f/"));
            relative = write_asset(png, formula ? QStringLiteral("formula-") : QStringLiteral("mermaid-"),
                                   QStringLiteral("png"));
            if (relative.isEmpty()) {
                fatal_asset = true;
                return QString();
            }
        } else if (url.scheme() == QLatin1String("data")) {
            const QByteArray png = DecodeDataUriImage(url);
            if (!png.isEmpty()) {
                relative = write_asset(png, QStringLiteral("image-"), QStringLiteral("png"));
            }
        } else if (url.isLocalFile()) {
            const QByteArray bytes = ReadResourceForUrl(url, d_func()->committed_base_dir_);
            if (!bytes.isEmpty()) {
                relative = write_asset(bytes, QStringLiteral("image-"), ExportImageExtension(url));
            }
        }
        resolved.insert(src, relative);
        return relative;
    };

    static const QRegularExpression kImgSrc(
        QStringLiteral("(<img\\b[^>]*?\\bsrc\\s*=\\s*)([\"'])(.*?)(\\2)"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    QString output;
    output.reserve(d_func()->committed_html_.size());
    int last = 0;
    QRegularExpressionMatchIterator matches = kImgSrc.globalMatch(d_func()->committed_html_);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        output += d_func()->committed_html_.mid(last, match.capturedStart() - last);
        const QString src = match.captured(3);
        const QString relative = relative_for_src(src);
        if (fatal_asset) {
            return fail_cleaning(QStringLiteral("公式/Mermaid 图片写入失败"));
        }
        if (relative.isEmpty()) {
            output += match.captured(0);
        } else {
            output += match.captured(1) + match.captured(2) + relative.toHtmlEscaped() + match.captured(4);
        }
        last = match.capturedEnd();
    }
    output += d_func()->committed_html_.mid(last);

    QSaveFile file(html_path);
    const QByteArray utf8 = output.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(utf8) != utf8.size() || !file.commit()) {
        return fail_cleaning(QStringLiteral("写入 HTML 失败"));
    }
    return true;
}

QPixmap QtMarkdownView::ImagePixmap(const QUrl& url) const {
    if (url.scheme() == QLatin1String("mj")) {
        return d_func()->document_pixmaps_.value(QString::fromLatin1(url.toEncoded())).pixmap;
    }
    QByteArray bytes;
    if (url.scheme() == QLatin1String("data")) {
        bytes = DecodeDataUriImage(url);
    } else if (url.isLocalFile()) {
        bytes = ReadResourceForUrl(url, d_func()->committed_base_dir_);
    }
    if (bytes.isEmpty()) {
        return QPixmap();
    }
    QPixmap pixmap;
    return pixmap.loadFromData(bytes) ? pixmap : QPixmap();
}

std::optional<MarkdownImageInfo> QtMarkdownView::ImageInfo(const QUrl& url) const {
    if (url.scheme() != QLatin1String("mj")) {
        return std::nullopt;
    }
    const auto it = d_func()->image_info_.constFind(QString::fromLatin1(url.toEncoded()));
    if (it == d_func()->image_info_.constEnd()) {
        return std::nullopt;
    }
    return it.value();
}

QVector<QUrl> QtMarkdownView::GeneratedImageUrls() const {
    QVector<QUrl> urls;
    urls.reserve(d_func()->image_info_.size());
    for (auto it = d_func()->image_info_.constBegin(); it != d_func()->image_info_.constEnd(); ++it) {
        urls.append(QUrl(it.key()));
    }
    return urls;
}

void QtMarkdownView::Print(QPrinter* printer) {
    if (printer == nullptr || d_func()->rendering_) {
        return;
    }
    d_func()->html_->print(printer);
}

MarkdownRenderContext& QtMarkdownView::render_context() {
    return *d_func()->context_;
}

const MarkdownRenderContext& QtMarkdownView::render_context() const {
    return *d_func()->context_;
}

void QtMarkdownView::ClearRenderCaches() {
    d_func()->context_->ClearMemoryCaches();
}

void QtMarkdownView::SetPersistentRenderCacheEnabled(bool enabled) {
    MarkdownRenderContextOptions options = d_func()->context_->options();
    if (options.persistent_cache_enabled == enabled) {
        return;
    }
    options.persistent_cache_enabled = enabled;
    d_func()->context_->SetOptions(options);
}

bool QtMarkdownView::persistent_render_cache_enabled() const {
    return d_func()->context_->options().persistent_cache_enabled;
}

void QtMarkdownView::SetRenderCacheDirectory(const QString& dir) {
    MarkdownRenderContextOptions options = d_func()->context_->options();
    if (options.cache_directory == dir) {
        return;
    }
    options.cache_directory = dir;
    d_func()->context_->SetOptions(options);
}

void QtMarkdownView::ClearPersistentRenderCache() {
    ClearRenderCacheDirectory(MakeRenderCacheRootConfig(d_func()->context_->options()));
}

void QtMarkdownView::SetCodeLineNumbers(bool enabled) {
    if (d_func()->code_line_numbers_ == enabled) {
        return;
    }
    d_func()->code_line_numbers_ = enabled;
    ReapplyDocument();
}

void QtMarkdownView::SetFormulaRenderingEnabled(bool enabled) {
    if (d_func()->formula_rendering_enabled_ == enabled) {
        return;
    }
    d_func()->formula_rendering_enabled_ = enabled;
    ReapplyDocument();
}

void QtMarkdownView::SetMermaidRenderingEnabled(bool enabled) {
    if (d_func()->mermaid_rendering_enabled_ == enabled) {
        return;
    }
    d_func()->mermaid_rendering_enabled_ = enabled;
    ReapplyDocument();
}

void QtMarkdownView::SetMermaidBackend(MarkdownMermaidBackend backend) {
    if (d_func()->mermaid_backend_ == backend) {
        return;
    }
    d_func()->mermaid_backend_ = backend;
    ReapplyDocument();
}

void QtMarkdownView::SetFormulaBackend(MarkdownFormulaBackend backend) {
    if (d_func()->formula_backend_ == backend) {
        return;
    }
    d_func()->formula_backend_ = backend;
    ReapplyDocument();
}

void QtMarkdownView::SetSvgBackend(MarkdownSvgBackend backend) {
    if (!IsSvgBackendAvailable(backend)) {
        qWarning() << "markdown: requested SVG backend is unavailable; using QtSvg";
        backend = MarkdownSvgBackend::kQtSvg;
    }
    if (d_func()->svg_backend_ == backend) {
        return;
    }
    d_func()->svg_backend_ = backend;
    ReapplyDocument();
}

void QtMarkdownView::SetAdmonitionMode(MarkdownAdmonitionMode mode) {
    if (d_func()->admonition_mode_ == mode) {
        return;
    }
    d_func()->admonition_mode_ = mode;
    ReapplyDocument();
}

void QtMarkdownView::SetTheme(MarkdownTheme theme) {
    if (d_func()->theme_ == theme) {
        return;
    }
    d_func()->theme_ = theme;
    d_func()->html_->setSearchHighlightColor(SearchHighlightColor(theme));
    ReapplyDocument();
}

void QtMarkdownView::SetThemeStyleSheet(MarkdownTheme theme, const QString& css) {
    const int index = ThemeIndex(theme);
    if (d_func()->theme_style_sheets_[index] == css) {
        return;
    }
    d_func()->theme_style_sheets_[index] = css;
    if (d_func()->theme_ == theme) {
        ReapplyDocument();
    }
}

void QtMarkdownView::AppendThemeStyleSheet(MarkdownTheme theme, const QString& css) {
    const int index = ThemeIndex(theme);
    if (d_func()->theme_style_sheet_appends_[index] == css) {
        return;
    }
    d_func()->theme_style_sheet_appends_[index] = css;
    if (d_func()->theme_ == theme) {
        ReapplyDocument();
    }
}

QString QtMarkdownView::CssForTheme(MarkdownTheme theme) const {
    QString css = d_func()->theme_style_sheets_[ThemeIndex(theme)];
    const QString& append = d_func()->theme_style_sheet_appends_[ThemeIndex(theme)];
    if (append.isEmpty()) {
        return css;
    }
    if (!css.isEmpty() && !css.endsWith(QLatin1Char('\n'))) {
        css += QLatin1Char('\n');
    }
    css += append;
    return css;
}

void QtMarkdownView::SetPageBackground(const QColor& color) {
    if (d_func()->page_background_set_ && d_func()->page_background_ == color) {
        return;
    }
    d_func()->page_background_ = color;
    d_func()->page_background_set_ = true;
    ApplyPageBackground();
}

void QtMarkdownView::ApplyPageBackground() {
    if (d_func()->html_ == nullptr) {
        return;
    }
    const bool transparent = d_func()->page_background_.alpha() == 0;
    auto apply = [&](QWidget* widget) {
        if (widget == nullptr) {
            return;
        }
        QPalette palette = widget->palette();
        palette.setColor(QPalette::Base, d_func()->page_background_);
        palette.setColor(QPalette::Window, d_func()->page_background_);
        widget->setPalette(palette);
        widget->setAutoFillBackground(!transparent);
        widget->setAttribute(Qt::WA_TranslucentBackground, transparent);
    };
    apply(this);
    apply(d_func()->html_);
    apply(d_func()->html_->viewport());
}

MarkdownRendererStatus QtMarkdownView::renderer_status() const {
    MarkdownRendererStatus status = d_func()->context_->status();
    status.highlighter = d_func()->highlight_engine_status_;
    status.formula = d_func()->formula_engine_status_;
    status.mermaid = d_func()->mermaid_engine_status_;
    return status;
}

void QtMarkdownView::ResetRendererStats() {
    d_func()->context_->ResetStats();
    d_func()->render_history_ = MarkdownRenderHistory();
}

MarkdownServiceStatus QtMarkdownView::render_service_status() const {
    MarkdownServiceStatus status;
    mdhtml_service_status core;
    mdhtml_service_status_init(&core);
    if (mdhtml_pipeline_status(SharedMdHtmlPipeline(), &core) != 1) {
        return status;
    }
    status.pending_batches = core.active_jobs;
    status.pending_tasks = core.queued_tasks;
    auto fill_lane = [](const mdhtml_lane_status& lane, const QString& name, MarkdownPoolStatus* out) {
        out->name = name;
        out->workers = lane.workers;
        out->alive = lane.alive;
        out->failed = lane.failed;
        out->queued = lane.queued;
        out->processing = lane.processing;
        out->js_memory_bytes = lane.js_memory_bytes;
    };
    fill_lane(core.highlight, QStringLiteral("highlight"), &status.highlight);
    fill_lane(core.formula, QStringLiteral("formula"), &status.formula);
    fill_lane(core.mermaid, QStringLiteral("mermaid"), &status.mermaid);
    return status;
}

void QtMarkdownView::SetDiagnostics(const MarkdownDiagnostics& diagnostics) {
    d_func()->context_->SetDiagnostics(diagnostics);
}

MarkdownDiagnostics QtMarkdownView::diagnostics() const {
    return d_func()->context_->diagnostics();
}

void QtMarkdownView::ReapplyDocument() {
    // 首次派发尚未提交时也要能换主题/开关：此时 d_func()->markdown_ 里是待提交内容
    if (!has_document() && !d_func()->rendering_) {
        return;
    }
    ApplyDocument(true, false);
}

void QtMarkdownView::ApplyDocument(bool preserve_scroll, bool notify_document_reloaded) {
    ++d_func()->render_history_.requests_started;
    if (d_func()->active_request_id_ != 0) {
        ++d_func()->render_history_.requests_cancelled;
        if (d_func()->core_job_) {
            d_func()->core_job_->Cancel();
        }
    }
    d_func()->request_clock_.start();
    d_func()->pending_timings_ = MarkdownRenderTimings();
    const quint64 request_id = ++d_func()->render_request_id_;
    d_func()->active_request_id_ = request_id;
    d_func()->rendering_ = true;
    d_func()->pending_notify_reload_ = notify_document_reloaded;
    d_func()->pending_notify_viewport_ = preserve_scroll;
    d_func()->pending_scroll_ =
        preserve_scroll ? std::optional<int>(d_func()->html_->verticalScrollBar()->value()) : std::nullopt;
    d_func()->pending_core_result_.reset();
    d_func()->pending_core_prepared_.reset();
    d_func()->pending_total_ = 0;
    d_func()->pending_completed_ = 0;
    d_func()->pending_in_flight_ = 0;
    // 解析/派发放到事件循环，保证 SetContent 返回时宿主已能接 renderFinished
    QTimer::singleShot(0, this, [this, request_id]() {
        if (request_id != d_func()->active_request_id_) {
            return;
        }
        StartRender(request_id);
    });
}

void QtMarkdownView::StartRender(quint64 request_id) {
    if (request_id != d_func()->active_request_id_ || !d_func()->rendering_) {
        return;
    }

    const QColor formula_color = ThemeFormulaColor(d_func()->theme_);
    mdhtml_render_options options;
    mdhtml_render_options_init(&options);
    options.theme = d_func()->theme_ == MarkdownTheme::Dark ? 1 : 0;
    options.formula_color_rgba =
        (static_cast<uint32_t>(formula_color.red()) << 24) | (static_cast<uint32_t>(formula_color.green()) << 16) |
        (static_cast<uint32_t>(formula_color.blue()) << 8) | static_cast<uint32_t>(formula_color.alpha());
    options.formula_enabled = d_func()->formula_rendering_enabled_ ? 1 : 0;
    options.mermaid_enabled = d_func()->mermaid_rendering_enabled_ ? 1 : 0;
    options.code_line_numbers = d_func()->code_line_numbers_ ? 1 : 0;
    options.admonition_mode = d_func()->admonition_mode_ == MarkdownAdmonitionMode::kGithub ? MDHTML_ADMONITION_GITHUB
                                                                                            : MDHTML_ADMONITION_MPE;
    switch (d_func()->mermaid_backend_) {
    case MarkdownMermaidBackend::kNative:
        options.mermaid_backend = MDHTML_MERMAID_NATIVE;
        break;
    case MarkdownMermaidBackend::kQuickjs:
        options.mermaid_backend = MDHTML_MERMAID_QUICKJS;
        break;
    default:
        options.mermaid_backend = MDHTML_MERMAID_AUTO;
        break;
    }
    switch (d_func()->formula_backend_) {
    case MarkdownFormulaBackend::kNative:
        options.formula_backend = MDHTML_FORMULA_NATIVE;
        break;
    case MarkdownFormulaBackend::kQuickjs:
        options.formula_backend = MDHTML_FORMULA_QUICKJS;
        break;
    default:
        options.formula_backend = MDHTML_FORMULA_AUTO;
        break;
    }

    MarkdownRenderContextState& state = MarkdownRenderContextAccess::State(*d_func()->context_);
    const RenderCacheConfig formula_config = MakeRenderCacheConfig(state.options, QStringLiteral("formula"));
    const RenderCacheConfig mermaid_config = MakeRenderCacheConfig(state.options, QStringLiteral("mermaid"));

    d_func()->pending_total_ = 0;
    d_func()->pending_completed_ = 0;
    d_func()->pending_in_flight_ = 0;
    emit renderProgress(request_id, 0, 0, 0);

    QPointer<QtMarkdownView> self(this);
    const MarkdownTheme theme = d_func()->theme_;
    const MarkdownFormulaBackend formula_backend = d_func()->formula_backend_;
    const MarkdownMermaidBackend mermaid_backend = d_func()->mermaid_backend_;
    const MarkdownSvgBackend svg_backend = d_func()->svg_backend_;
    const QByteArray markdown_utf8 = d_func()->markdown_.toUtf8();
    auto progress_relay = std::make_shared<CoreProgressRelay>();
    progress_relay->deliver = [self, request_id](int completed, int total, int in_flight) {
        if (self.isNull()) {
            return;
        }
        QMetaObject::invokeMethod(
            self.data(),
            [self, request_id, completed, total, in_flight] {
                if (self.isNull() || request_id != self->d_func()->active_request_id_ || !self->d_func()->rendering_) {
                    return;
                }
                self->d_func()->pending_total_ = total;
                self->d_func()->pending_completed_ = completed;
                self->d_func()->pending_in_flight_ = in_flight;
                emit self->renderProgress(request_id, completed, total, in_flight);
            },
            Qt::QueuedConnection);
    };
    mdhtml_job* raw_job = mdhtml_render_async(SharedMdHtmlPipeline(), markdown_utf8.constData(), &options,
                                              &CoreProgressCallback, progress_relay.get());
    std::shared_ptr<MdHtmlJobHandle> job;
    if (raw_job != nullptr) {
        job = std::make_shared<MdHtmlJobHandle>(raw_job);
    }
    d_func()->core_job_ = job;

    // The core job owns its own coordinator thread; this thread only waits and
    // rasterizes SVG assets (QImage work is safe off the GUI thread).
    std::thread([self, request_id, job, progress_relay, theme, formula_color, formula_backend, mermaid_backend,
                 svg_backend, formula_config, mermaid_config]() {
        auto result = std::make_shared<MdViewCoreResult>();
        if (job) {
            *result = job->Wait();
        } else {
            result->error = QStringLiteral("failed to start core render job");
        }
        auto prepared = std::make_shared<MdViewCorePrepared>();
        PrepareCoreAssets(*result, theme, formula_color, formula_backend, mermaid_backend, svg_backend, formula_config,
                          mermaid_config, prepared.get());
        if (self.isNull()) {
            return;
        }
        QMetaObject::invokeMethod(
            self.data(),
            [self, request_id, result, prepared] {
                if (!self.isNull()) {
                    self->OnCoreRenderFinished(request_id, result, prepared);
                }
            },
            Qt::QueuedConnection);
    }).detach();
}

void QtMarkdownView::OnCoreRenderFinished(quint64 request_id, std::shared_ptr<MdViewCoreResult> result,
                                          std::shared_ptr<MdViewCorePrepared> prepared) {
    if (request_id != d_func()->active_request_id_ || !d_func()->rendering_) {
        ++d_func()->render_history_.stale_results;
        return;
    }
    if (result->cancelled) {
        return;
    }
    d_func()->core_job_.reset();
    d_func()->pending_core_result_ = std::move(result);
    d_func()->pending_core_prepared_ = std::move(prepared);

    const MdViewCoreStats& stats = d_func()->pending_core_result_->stats;
    d_func()->pending_timings_.parse_ms = stats.parse_ms;
    d_func()->pending_timings_.collect_ms = stats.collect_ms;
    d_func()->pending_timings_.worker_ms = stats.worker_ms;
    d_func()->pending_timings_.worker_max_ms = 0;
    d_func()->pending_timings_.assemble_ms = stats.assemble_ms;

    MarkdownRenderContextState& state = MarkdownRenderContextAccess::State(*d_func()->context_);
    const int highlight_tasks = qMax(0, stats.worker_tasks - stats.formulas - stats.mermaid_blocks);
    state.highlight_stats.renders += highlight_tasks;
    state.formula_stats.renders += qMax(0, stats.formulas - d_func()->pending_core_prepared_->formula_disk_hits);
    state.mermaid_stats.renders += qMax(0, stats.mermaid_blocks - d_func()->pending_core_prepared_->mermaid_disk_hits);
    state.formula_stats.disk_cache_hits += d_func()->pending_core_prepared_->formula_disk_hits;
    state.mermaid_stats.disk_cache_hits += d_func()->pending_core_prepared_->mermaid_disk_hits;
    state.formula_stats.failures += d_func()->pending_core_prepared_->formula_failures;
    state.mermaid_stats.failures += d_func()->pending_core_prepared_->mermaid_failures;
    state.image_stats.image_cache_misses += d_func()->pending_core_prepared_->assets.size();
    state.image_stats.image_cache_hits += d_func()->pending_core_prepared_->disk_hits;
    if (stats.worker_tasks > 0) {
        d_func()->highlight_engine_status_.loaded = true;
    }
    if (stats.formulas > 0) {
        d_func()->formula_engine_status_.loaded = true;
    }
    if (stats.mermaid_blocks > 0) {
        d_func()->mermaid_engine_status_.loaded = true;
    }

    CommitRender(request_id);
}

void QtMarkdownView::CommitRender(quint64 request_id) {
    if (request_id != d_func()->active_request_id_ || !d_func()->rendering_ ||
        d_func()->pending_core_result_ == nullptr || d_func()->pending_core_prepared_ == nullptr) {
        return;
    }
    const MdViewCoreResult& result = *d_func()->pending_core_result_;

    QHash<QString, QString> code_blocks;
    for (const MdViewCoreCodeBlock& block : result.code_blocks) {
        code_blocks.insert(block.id, block.code);
    }
    QHash<QString, QString> heading_ids;
    QVector<MarkdownHeading> outline;
    for (const MdViewCoreHeading& heading : result.outline) {
        MarkdownHeading converted;
        converted.level = heading.level;
        converted.text = heading.text;
        converted.anchor = heading.anchor;
        outline.append(converted);
        heading_ids.insert(converted.anchor, heading.id);
    }
    QVector<MarkdownBlock> blocks;
    blocks.reserve(static_cast<int>(result.document_blocks.size()));
    for (const MdViewCoreBlock& block : result.document_blocks) {
        MarkdownBlock converted;
        converted.kind = static_cast<MarkdownBlockKind>(block.kind);
        converted.ordinal = block.ordinal;
        converted.parent = block.parent;
        converted.section = block.section;
        converted.level = block.level;
        converted.admonition = static_cast<MarkdownAdmonitionKind>(block.admonition);
        converted.mermaid_kind = static_cast<MarkdownMermaidDiagram>(block.mermaid_kind);
        converted.inline_flags = block.inline_flags;
        converted.children = block.children;
        converted.language = block.language;
        blocks.append(converted);
    }
    QHash<QString, PinnedImage> pixmaps;
    QHash<QString, MarkdownImageInfo> image_info;
    for (const MdViewPreparedAsset& asset : d_func()->pending_core_prepared_->assets) {
        pixmaps.insert(asset.token, PinnedImage{QPixmap::fromImage(asset.image), asset.png});
        image_info.insert(asset.token, asset.info);
    }

    const QString final_html = WrapDocument(d_func()->pending_core_prepared_->body_html, CssForTheme(d_func()->theme_));

    d_func()->document_stats_.source_chars = d_func()->markdown_.size();
    d_func()->document_stats_.html_chars = final_html.size();
    d_func()->document_stats_.headings = outline.size();
    d_func()->document_stats_.code_blocks = result.code_blocks.size();
    d_func()->document_stats_.formulas = result.stats.formulas;
    d_func()->document_stats_.mermaid_blocks = result.stats.mermaid_blocks;

    const MarkdownDiagnostics diagnostics = d_func()->context_->diagnostics();
    if (diagnostics.trace) {
        TraceRender(diagnostics, QStringLiteral("render %1: source=%2 chars, html=%3 chars")
                                     .arg(request_id)
                                     .arg(d_func()->markdown_.size())
                                     .arg(final_html.size()));
    }
    if (DumpEnabled(diagnostics, QStringLiteral("apply/source.md"))) {
        const int index = ++d_func()->dump_apply_index_;
        DumpRenderArtifact(diagnostics, QStringLiteral("apply/%1-source.md").arg(index), d_func()->markdown_.toUtf8());
        DumpRenderArtifact(diagnostics, QStringLiteral("apply/%1-final.html").arg(index), final_html.toUtf8());
    }

    // 先 setUrl 再 setHtml：setHtml 会立刻渲染，顺序反了首帧的相对图片与相对
    // 链接会按错误的基准解析
    d_func()->html_->setUrl(BaseUrlForDir(d_func()->base_dir_));
    d_func()->code_blocks_ = std::move(code_blocks);
    d_func()->heading_ids_ = std::move(heading_ids);
    d_func()->outline_ = std::move(outline);
    d_func()->blocks_ = std::move(blocks);
    d_func()->document_pixmaps_ = std::move(pixmaps);
    d_func()->image_info_ = std::move(image_info);
    d_func()->committed_file_ = d_func()->current_file_;
    d_func()->committed_base_dir_ = d_func()->base_dir_;
    d_func()->committed_markdown_ = d_func()->markdown_;
    d_func()->committed_html_ = final_html;
    d_func()->has_committed_ = !d_func()->markdown_.isEmpty() || !d_func()->current_file_.isEmpty();
    d_func()->placeholder_visible_ = false;
    d_func()->placeholder_scroll_ = 0;
    d_func()->zoom_timer_->stop();
    d_func()->html_->setZoomFactorWithoutRender(d_func()->zoom_);
    QElapsedTimer layout_clock;
    layout_clock.start();
    d_func()->html_->setHtml(final_html);
    d_func()->pending_timings_.layout_ms = layout_clock.elapsed();
    if (d_func()->pending_scroll_.has_value()) {
        d_func()->html_->verticalScrollBar()->setValue(*d_func()->pending_scroll_);
    }
    const int scroll = d_func()->html_->verticalScrollBar()->value();
    d_func()->pending_timings_.total_ms = d_func()->request_clock_.isValid() ? d_func()->request_clock_.elapsed() : 0;
    d_func()->last_render_timings_ = d_func()->pending_timings_;
    ++d_func()->render_history_.requests_finished;
    InvalidateAnchorYCache();
    d_func()->rendering_ = false;
    d_func()->active_request_id_ = 0;
    d_func()->pending_core_result_.reset();
    d_func()->pending_core_prepared_.reset();
    d_func()->pending_total_ = 0;
    d_func()->pending_completed_ = 0;
    d_func()->pending_in_flight_ = 0;
    const bool notify_reload = d_func()->pending_notify_reload_;
    const bool notify_viewport = d_func()->pending_notify_viewport_;
    d_func()->pending_notify_reload_ = false;
    d_func()->pending_notify_viewport_ = false;
    d_func()->pending_scroll_.reset();

    const QPointer<QtMarkdownView> guard(this);
    emit outlineChanged();
    if (guard.isNull()) {
        return;
    }
    emit renderStatusChanged();
    if (guard.isNull()) {
        return;
    }
    emit renderFinished(request_id);
    if (guard.isNull()) {
        return;
    }
    if (notify_reload) {
        emit documentReloaded();
        if (guard.isNull()) {
            return;
        }
    }
    if (notify_viewport) {
        emit viewportScrolled(scroll);
    }
}

void QtMarkdownView::CancelPendingRender() {
    if (d_func()->active_request_id_ != 0) {
        ++d_func()->render_history_.requests_cancelled;
        if (d_func()->core_job_) {
            d_func()->core_job_->Cancel();
        }
    }
    d_func()->core_job_.reset();
    ++d_func()->render_request_id_;
    d_func()->active_request_id_ = 0;
    d_func()->rendering_ = false;
    d_func()->pending_notify_reload_ = false;
    d_func()->pending_notify_viewport_ = false;
    d_func()->pending_scroll_.reset();
    d_func()->pending_core_result_.reset();
    d_func()->pending_core_prepared_.reset();
    d_func()->pending_total_ = 0;
    d_func()->pending_completed_ = 0;
    d_func()->pending_in_flight_ = 0;
    // 回滚到屏幕上仍显示的已提交代，避免下一次 Reapply/热重载把取消的
    // 待提交文档又拉回来
    d_func()->markdown_ = d_func()->committed_markdown_;
    d_func()->current_file_ = d_func()->committed_file_;
    d_func()->base_dir_ = d_func()->committed_base_dir_;
    WatchCurrentFile();
    // 占位页盖住了已提交文档：取消时把屏幕也一起回滚
    if (d_func()->placeholder_visible_) {
        d_func()->placeholder_visible_ = false;
        d_func()->zoom_timer_->stop();
        d_func()->html_->setZoomFactorWithoutRender(d_func()->zoom_);
        d_func()->html_->setUrl(BaseUrlForDir(d_func()->committed_base_dir_));
        d_func()->html_->setHtml(d_func()->committed_html_);
        d_func()->html_->verticalScrollBar()->setValue(d_func()->placeholder_scroll_);
        d_func()->placeholder_scroll_ = 0;
    }
}

void QtMarkdownView::ShowMessage(const QString& text) {
    // 错误页是新的已提交状态：旧文档的 copy/锚点/大纲不能继续指向看不见的页
    const bool had_outline = !d_func()->outline_.isEmpty();
    d_func()->committed_markdown_.clear();
    d_func()->committed_file_.clear();
    d_func()->committed_base_dir_.clear();
    d_func()->committed_html_.clear();
    d_func()->has_committed_ = false;
    d_func()->placeholder_visible_ = false;
    d_func()->placeholder_scroll_ = 0;
    d_func()->code_blocks_.clear();
    d_func()->heading_ids_.clear();
    d_func()->outline_.clear();
    d_func()->blocks_.clear();
    d_func()->document_pixmaps_.clear();
    d_func()->image_info_.clear();
    InvalidateAnchorYCache();
    // 错误页同样走 setHtml：先落地挂起缩放，避免先按旧缩放排一次
    d_func()->zoom_timer_->stop();
    d_func()->html_->setZoomFactorWithoutRender(d_func()->zoom_);
    d_func()->html_->setHtml(WrapDocument(QStringLiteral("<p class=\"error\">%1</p>").arg(text.toHtmlEscaped()),
                                          CssForTheme(d_func()->theme_)));
    if (had_outline) {
        emit outlineChanged();
    }
    emit renderStatusChanged();
}

void QtMarkdownView::ClearDocument() {
    CancelPendingRender();
    d_func()->markdown_.clear();
    d_func()->base_dir_.clear();
    d_func()->current_file_.clear();
    // 已提交的 d_func()->code_blocks_/d_func()->heading_ids_/d_func()->outline_/pixmap 保持到下一代替换：
    // 旧 HTML 还在屏幕上，copy:/锚点/图片必须继续可用
    d_func()->reload_attempts_ = 0;
    if (d_func()->reload_timer_ != nullptr) {
        d_func()->reload_timer_->stop();
    }
    if (d_func()->watcher_ != nullptr && !d_func()->watcher_->files().isEmpty()) {
        d_func()->watcher_->removePaths(d_func()->watcher_->files());
    }
}

void QtMarkdownView::WatchCurrentFile() {
    if (d_func()->watcher_ == nullptr) {
        return;
    }
    if (!d_func()->watcher_->files().isEmpty()) {
        d_func()->watcher_->removePaths(d_func()->watcher_->files());
    }
    if (!d_func()->current_file_.isEmpty() && !d_func()->watcher_->addPath(d_func()->current_file_)) {
        // 监视不上（文件不存在、或系统 inotify/watch 名额满了）就等于没有热重载，
        // 说一声比静默失效强
        emit loadFailed(d_func()->current_file_, QStringLiteral("无法监视文件变化，热重载不可用"));
    }
}

void QtMarkdownView::OnFileChanged() {
    if (d_func()->current_file_.isEmpty()) {
        return;
    }

    // 编辑器保存常是"先删后建"，watcher 会因此丢掉这个文件；等它落盘再挂回去。
    // 单次延时重试在慢盘、大文件、改名保存的编辑器上会扑空，而扑空之后就再没有
    // 任何机会挂回去（热重载从此静默失效），所以这里是有界轮询
    if (d_func()->watcher_ != nullptr && !d_func()->watcher_->files().contains(d_func()->current_file_)) {
        if (!d_func()->reload_timer_->isActive()) {
            d_func()->reload_attempts_ = 0;
            d_func()->reload_timer_->start();
        }
        return;
    }

    // 重载读不到内容时保留原样，免得存盘的一瞬间看到空白页。滚动位置也留着：
    // 一次保存就把人弹回页首，看长文档时很难受
    QString text;
    if (!ReadMarkdownFile(d_func()->current_file_, &text)) {
        emit loadFailed(d_func()->current_file_, QStringLiteral("重载失败，保留原内容"));
        return;
    }
    d_func()->markdown_ = text;
    ApplyDocument(true, true);
}

void QtMarkdownView::OnReloadTick() {
    if (d_func()->current_file_.isEmpty()) {
        d_func()->reload_timer_->stop();
        return;
    }
    if (QFile::exists(d_func()->current_file_)) {
        d_func()->reload_timer_->stop();
        d_func()->reload_notify_on_load_ = true;
        if (!LoadFile(d_func()->current_file_)) {
            d_func()->reload_notify_on_load_ = false;
        }
        return;
    }
    if (++d_func()->reload_attempts_ >= kReloadMaxAttempts) {
        d_func()->reload_timer_->stop();
        emit loadFailed(d_func()->current_file_, QStringLiteral("文件已不在，停止监视"));
    }
}
