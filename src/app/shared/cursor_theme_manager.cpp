#include "shared/cursor_theme_manager.h"

#include <algorithm>
#include <cstring>

#include <QApplication>
#include <QDebug>
#include <QEvent>
#include <QFile>
#include <QImage>
#include <QPixmap>
#include <QString>
#include <QVariant>
#include <QWidget>

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"

namespace {

// 记录控件被替换前的系统光标形状，关闭主题时按它还原
constexpr char kOriginalShapeProperty[] = "_qwidget_cursor_shape";
const char kCursorBase[] = ":/resources/cursors/";

// 每个 Qt 光标形状对应的 .cur 文件；其余形状保持系统光标。
const QHash<Qt::CursorShape, QString>& ShapeFiles() {
    static const QHash<Qt::CursorShape, QString> kFiles = {
        {Qt::ArrowCursor, QStringLiteral("Arrow.cur")},
        {Qt::UpArrowCursor, QStringLiteral("UpArrow.cur")},
        {Qt::CrossCursor, QStringLiteral("Crosshair.cur")},
        {Qt::WaitCursor, QStringLiteral("Wait.cur")},
        {Qt::IBeamCursor, QStringLiteral("IBeam.cur")},
        {Qt::SizeVerCursor, QStringLiteral("SizeNS.cur")},
        {Qt::SizeHorCursor, QStringLiteral("SizeWE.cur")},
        {Qt::SizeBDiagCursor, QStringLiteral("SizeNESW.cur")},
        {Qt::SizeFDiagCursor, QStringLiteral("SizeNWSE.cur")},
        {Qt::SizeAllCursor, QStringLiteral("SizeAll.cur")},
        {Qt::PointingHandCursor, QStringLiteral("Hand.cur")},
        {Qt::ForbiddenCursor, QStringLiteral("No.cur")},
        {Qt::WhatsThisCursor, QStringLiteral("Help.cur")},
        {Qt::BusyCursor, QStringLiteral("AppStarting.cur")},
    };
    return kFiles;
}

int ClampSize(int size_px) {
    return qBound(kConfigCursorMinSize, size_px, kConfigCursorMaxSize);
}

// 从 .cur 中取最接近目标宽度的条目；不在这里缩放，保留热点的原始比例。
QPixmap ExtractCurAtSize(const QString& path, int target_px, int* hot_x, int* hot_y) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QPixmap();
    }
    const QByteArray all = file.readAll();
    if (all.size() < 22) {
        return QPixmap();
    }

    const auto* data = reinterpret_cast<const quint8*>(all.constData());
    const quint16 type = static_cast<quint16>(data[2] | (data[3] << 8));
    const quint16 count = static_cast<quint16>(data[4] | (data[5] << 8));
    if (type != 2 || count == 0) {
        return QPixmap();
    }

    int best_index = -1;
    int best_width = 0;
    for (int i = 0; i < count; ++i) {
        const int entry_offset = 6 + i * 16;
        if (entry_offset + 16 > all.size()) {
            break;
        }
        const int width = data[entry_offset] == 0 ? 256 : data[entry_offset];
        if (width >= target_px && (best_index < 0 || width < best_width)) {
            best_index = i;
            best_width = width;
        }
    }
    if (best_index < 0) {
        for (int i = 0; i < count; ++i) {
            const int entry_offset = 6 + i * 16;
            if (entry_offset + 16 > all.size()) {
                break;
            }
            const int width = data[entry_offset] == 0 ? 256 : data[entry_offset];
            if (width > best_width) {
                best_index = i;
                best_width = width;
            }
        }
    }
    if (best_index < 0) {
        return QPixmap();
    }

    const int entry_offset = 6 + best_index * 16;
    *hot_x = data[entry_offset + 4] | (data[entry_offset + 5] << 8);
    *hot_y = data[entry_offset + 6] | (data[entry_offset + 7] << 8);

    const quint32 bytes_in_res = static_cast<quint32>(data[entry_offset + 8]) | (static_cast<quint32>(data[entry_offset + 9]) << 8) |
                                 (static_cast<quint32>(data[entry_offset + 10]) << 16) | (static_cast<quint32>(data[entry_offset + 11]) << 24);
    const quint32 image_offset = static_cast<quint32>(data[entry_offset + 12]) | (static_cast<quint32>(data[entry_offset + 13]) << 8) |
                                 (static_cast<quint32>(data[entry_offset + 14]) << 16) | (static_cast<quint32>(data[entry_offset + 15]) << 24);
    if (static_cast<quint64>(image_offset) + bytes_in_res > static_cast<quint64>(all.size())) {
        return QPixmap();
    }

    const quint8* image = data + image_offset;
    if (bytes_in_res >= 8 && image[0] == 0x89 && image[1] == 'P' && image[2] == 'N' && image[3] == 'G') {
        const QImage png = QImage::fromData(image, static_cast<int>(bytes_in_res), "PNG");
        return png.isNull() ? QPixmap() : QPixmap::fromImage(png);
    }

    if (bytes_in_res < 40) {
        return QPixmap();
    }
    const quint32 header_size = static_cast<quint32>(image[0]) | (static_cast<quint32>(image[1]) << 8) | (static_cast<quint32>(image[2]) << 16) |
                                (static_cast<quint32>(image[3]) << 24);
    const qint32 width =
        static_cast<qint32>(static_cast<quint32>(image[4]) | (static_cast<quint32>(image[5]) << 8) | (static_cast<quint32>(image[6]) << 16) |
                            (static_cast<quint32>(image[7]) << 24));
    const qint32 height =
        static_cast<qint32>(static_cast<quint32>(image[8]) | (static_cast<quint32>(image[9]) << 8) | (static_cast<quint32>(image[10]) << 16) |
                            (static_cast<quint32>(image[11]) << 24));
    const quint16 bit_count = static_cast<quint16>(image[14] | (image[15] << 8));
    if (header_size < 40 || width <= 0 || height <= 0 || bit_count != 32) {
        return QPixmap();
    }

    const int actual_height = height / 2;
    const int xor_bytes = width * actual_height * 4;
    const quint64 xor_offset = static_cast<quint64>(image_offset) + header_size;
    if (xor_offset + static_cast<quint64>(xor_bytes) > static_cast<quint64>(all.size())) {
        return QPixmap();
    }

    QImage bitmap(width, actual_height, QImage::Format_ARGB32);
    const quint8* src = data + xor_offset;
    for (int y = 0; y < actual_height; ++y) {
        std::memcpy(bitmap.scanLine(y), src + static_cast<qint64>(actual_height - 1 - y) * width * 4, static_cast<size_t>(width) * 4);
    }

    bool has_alpha = false;
    for (int y = 0; y < actual_height && !has_alpha; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(bitmap.constScanLine(y));
        for (int x = 0; x < width; ++x) {
            if (qAlpha(line[x]) != 0) {
                has_alpha = true;
                break;
            }
        }
    }
    if (!has_alpha) {
        const int and_offset = static_cast<int>(xor_offset) + xor_bytes;
        const int and_stride = ((width + 31) / 32) * 4;
        if (static_cast<qint64>(and_offset) + static_cast<qint64>(and_stride) * actual_height <= all.size()) {
            for (int y = 0; y < actual_height; ++y) {
                const quint8* mask = data + and_offset + (actual_height - 1 - y) * and_stride;
                QRgb* line = reinterpret_cast<QRgb*>(bitmap.scanLine(y));
                for (int x = 0; x < width; ++x) {
                    const bool transparent = (mask[x / 8] >> (7 - (x % 8))) & 1;
                    line[x] = transparent ? 0 : (line[x] | 0xFF000000);
                }
            }
        }
    }
    return QPixmap::fromImage(bitmap);
}

QCursor LoadCursorFromCur(const QString& path, int target_px) {
    int hot_x = 0;
    int hot_y = 0;
    QPixmap pixmap = ExtractCurAtSize(path, target_px, &hot_x, &hot_y);
    if (pixmap.isNull()) {
        return QCursor();
    }

    if (pixmap.width() != target_px) {
        const qreal scale = static_cast<qreal>(target_px) / pixmap.width();
        hot_x = qRound(hot_x * scale);
        hot_y = qRound(hot_y * scale);
        pixmap = pixmap.scaled(target_px, target_px, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return QCursor(pixmap, hot_x, hot_y);
}

}  // namespace

CursorThemeManager::CursorThemeManager(QObject* parent) : QObject(parent) {}

CursorThemeManager::~CursorThemeManager() {
    if (enabled_) {
        ApplyEnabled(false);
    }
}

void CursorThemeManager::Start() {
    auto& config = ConfigManager::instance();
    size_px_ = ClampSize(config.get<int>(QString::fromLatin1(kConfigCursorSize), kConfigCursorDefaultSize));
    connect(&config, &ConfigManager::configChanged, this, &CursorThemeManager::OnConfigChanged);
    ApplyEnabled(config.get<bool>(QString::fromLatin1(kConfigCursorEnabled), kConfigCursorDefaultEnabled));
}

void CursorThemeManager::OnConfigChanged(const QString& key) {
    auto& config = ConfigManager::instance();
    if (key == QLatin1String(kConfigCursorEnabled)) {
        ApplyEnabled(config.get<bool>(key, kConfigCursorDefaultEnabled));
        return;
    }
    if (key == QLatin1String(kConfigCursorSize)) {
        const int size_px = ClampSize(config.get<int>(key, kConfigCursorDefaultSize));
        if (size_px == size_px_) {
            return;
        }
        size_px_ = size_px;
        if (enabled_) {
            RebuildCursors();
            ApplyAll();
        }
    }
}

void CursorThemeManager::ApplyEnabled(bool enabled) {
    if (enabled == enabled_) {
        return;
    }
    enabled_ = enabled;
    if (enabled_) {
        RebuildCursors();
        qApp->installEventFilter(this);
        ApplyAll();
        return;
    }

    qApp->removeEventFilter(this);
    RestoreAll();
    cursors_.clear();
}

void CursorThemeManager::RebuildCursors() {
    cursors_.clear();
    const QString base = QString::fromLatin1(kCursorBase);
    for (auto it = ShapeFiles().constBegin(); it != ShapeFiles().constEnd(); ++it) {
        const QCursor cursor = LoadCursorFromCur(base + it.value(), size_px_);
        if (cursor.shape() == Qt::BitmapCursor) {
            cursors_.insert(it.key(), cursor);
        }
    }
    if (cursors_.isEmpty()) {
        qWarning() << "自定义光标资源加载失败，保持系统光标";
    }
}

void CursorThemeManager::ApplyAll() {
    for (QWidget* widget : QApplication::allWidgets()) {
        ApplyToWidget(widget);
    }
}

void CursorThemeManager::ApplyToWidget(QWidget* widget) {
    if (widget == nullptr) {
        return;
    }

    Qt::CursorShape shape = widget->cursor().shape();
    if (shape == Qt::BitmapCursor) {
        const QVariant original = widget->property(kOriginalShapeProperty);
        if (!original.isValid()) {
            return;
        }
        shape = static_cast<Qt::CursorShape>(original.toInt());
    } else {
        widget->setProperty(kOriginalShapeProperty, static_cast<int>(shape));
    }

    const auto it = cursors_.constFind(shape);
    if (it == cursors_.constEnd()) {
        return;
    }
    if (widget->cursor() != it.value()) {
        widget->setCursor(it.value());
    }
}

void CursorThemeManager::RestoreAll() {
    for (QWidget* widget : QApplication::allWidgets()) {
        RestoreWidget(widget);
    }
}

void CursorThemeManager::RestoreWidget(QWidget* widget) {
    if (widget == nullptr) {
        return;
    }
    const QVariant original = widget->property(kOriginalShapeProperty);
    if (!original.isValid()) {
        return;
    }
    if (widget->cursor().shape() == Qt::BitmapCursor) {
        widget->setCursor(QCursor(static_cast<Qt::CursorShape>(original.toInt())));
    }
    widget->setProperty(kOriginalShapeProperty, QVariant());
}

bool CursorThemeManager::eventFilter(QObject* watched, QEvent* event) {
    if (enabled_ && (event->type() == QEvent::Polish || event->type() == QEvent::Show || event->type() == QEvent::CursorChange)) {
        if (auto* widget = qobject_cast<QWidget*>(watched)) {
            ApplyToWidget(widget);
        }
    }
    return QObject::eventFilter(watched, event);
}
