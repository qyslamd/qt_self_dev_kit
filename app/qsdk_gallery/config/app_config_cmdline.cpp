#include "app_config_cmdline.h"

#include "app_config_defs.h"
#include "config/config_defs.h"
#include "config/config_manager.h"

#include <QFileInfo>
#include <QSettings>

namespace app_config_cmdline {

void ApplyBootUiScale(int argc, char* argv[]) {
    QString config_file;
    int override_index = -1;
    const QString scale_key = QString::fromLatin1(kConfigUiScaleIndex) + QLatin1Char('=');

    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("--config") && i + 1 < argc) {
            config_file = QString::fromLocal8Bit(argv[++i]);
            continue;
        }
        if (arg.startsWith(QLatin1String("--config="))) {
            config_file = arg.mid(QStringLiteral("--config=").size());
            continue;
        }
        QString value;
        if (arg == QLatin1String("--set") && i + 1 < argc) {
            value = QString::fromLocal8Bit(argv[++i]);
        } else if (arg.startsWith(QLatin1String("--set="))) {
            value = arg.mid(QStringLiteral("--set=").size());
        }
        if (!value.startsWith(scale_key)) {
            continue;
        }
        bool ok = false;
        const int index = value.mid(scale_key.size()).toInt(&ok);
        if (ok && index >= 0 && index <= kConfigUiScaleIndexMax) {
            override_index = index;
        }
    }

    const QString path =
        config_file.isEmpty() ? ConfigManager::defaultConfigFilePath() : QFileInfo(config_file).absoluteFilePath();
    const int index = override_index >= 0
                          ? override_index
                          : QSettings(path, QSettings::IniFormat)
                                .value(QString::fromLatin1(kConfigUiScaleIndex), kConfigUiScaleIndexDefault)
                                .toInt();
    // 索引 0 什么都不设：跟随系统。上一轮注入的变量由重启那段负责摘掉，
    // 这里不需要再兜底——见 MainWindowBase::PerformRestart
    if (index > 0) {
        const double scale = 1.0 + 0.25 * qMin(index, kConfigUiScaleIndexMax);
        qputenv("QT_SCALE_FACTOR", QByteArray::number(scale));
    }
}

}  // namespace app_config_cmdline
