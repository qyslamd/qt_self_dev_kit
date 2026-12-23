"""ribbon_gallery 的 funq launcher 薄配置：拉起 SARibbon 壳示例并执行探针。"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(HERE))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from funq_kit import launcher  # noqa: E402

IS_WINDOWS = os.name == "nt"

CONFIG = launcher.AppConfig(
    exe_name="ribbon_gallery.exe" if IS_WINDOWS else "ribbon_gallery",
    run_script="run_ribbon_gallery.bat" if IS_WINDOWS else "ribbon_gallery",
    default_port=9051,
    enable_env="QSDK_FUNQ",
    port_env="QSDK_FUNQ_PORT",
    repo_root=REPO_ROOT,
    config_file_name="ribbon_gallery.ini",
)


if __name__ == "__main__":
    launcher.main(config=CONFIG)
