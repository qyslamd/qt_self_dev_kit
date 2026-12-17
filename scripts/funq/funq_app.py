"""本仓的 funq launcher 薄配置：具体拉起/等端口/执行逻辑在 funq_kit.launcher。"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(HERE))
_KIT_DIR = os.path.join(REPO_ROOT, "src")
if os.path.isdir(_KIT_DIR) and _KIT_DIR not in sys.path:
    sys.path.insert(0, _KIT_DIR)
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from funq_kit import launcher  # noqa: E402

IS_WINDOWS = os.name == "nt"

CONFIG = launcher.AppConfig(
    exe_name="qwidget_new_ui.exe" if IS_WINDOWS else "qwidget_new_ui",
    run_script="run_qwidget_new_ui.bat" if IS_WINDOWS else "qwidget_new_ui",
    default_port=9001,
    enable_env="QWIDGET_FUNQ",
    port_env="QWIDGET_FUNQ_PORT",
    repo_root=REPO_ROOT,
)


if __name__ == "__main__":
    launcher.main(config=CONFIG)
