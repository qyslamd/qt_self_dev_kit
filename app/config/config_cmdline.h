#ifndef QSDK_GALLERY_APP_CONFIG_CMD_LINE_H_
#define QSDK_GALLERY_APP_CONFIG_CMD_LINE_H_

#include <QString>

// 应用启动参数到配置的注入：启动缩放、配置文件路径、--set 覆盖
namespace config_cmdline {

// 首次启动把旧应用名 qwidget_new_ui 的默认配置复制到 qsdk_gallery 路径。
// 显式传了 --config 或新配置已存在时不做迁移。
void MigrateLegacyConfigIfNeeded(int argc, char* argv[]);

// 界面缩放的注入时机很死：QT_SCALE_FACTOR 是平台插件初始化时读的环境变量，
// 必须早于 QApplication。此刻 ConfigManager 还没建起来，只能按固定路径直接
// 读 INI，并手工扫一遍 argv 认 --config 与 --set ui/scale_index=N
void ApplyBootUiScale(int argc, char* argv[]);

// 取命令行指定的配置文件，支持 "--config path" 与 "--config=path"；
// 未指定时返回空串，ConfigManager 走默认路径
QString ConfigFileFromArguments();

// 注入 --set 覆盖：支持 "--set key=value" 与 "--set=key=value"。
// 只影响本次进程，不写配置文件
void ApplyCommandLineOverrides();

}  // namespace config_cmdline

#endif  // QSDK_GALLERY_APP_CONFIG_CMD_LINE_H_
