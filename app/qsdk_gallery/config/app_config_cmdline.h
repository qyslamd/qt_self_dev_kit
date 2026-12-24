#ifndef QSDK_GALLERY_APP_CONFIG_CMD_LINE_H_
#define QSDK_GALLERY_APP_CONFIG_CMD_LINE_H_

// 应用专属启动参数策略。--config / --set 的共享解析由 ConfigManager 提供
namespace app_config_cmdline {

// 界面缩放的注入时机很死：QT_SCALE_FACTOR 是平台插件初始化时读的环境变量，
// 必须早于 QApplication。此刻 ConfigManager 还没建起来，只能按固定路径直接
// 读 INI，并手工扫一遍 argv 认 --config 与 --set ui/scale_index=N
void ApplyBootUiScale(int argc, char* argv[]);

}  // namespace app_config_cmdline

#endif  // QSDK_GALLERY_APP_CONFIG_CMD_LINE_H_
