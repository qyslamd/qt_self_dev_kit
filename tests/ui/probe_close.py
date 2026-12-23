"""关闭按钮探针：点标题栏关闭按钮后应用退出、funq 端口随之释放。"""

import os
import socket
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


client = funq_common.connect()
port = int(os.environ.get("QSDK_FUNQ_PORT", os.environ.get("QWIDGET_FUNQ_PORT", "0")) or 0)
if port <= 0:
    raise SystemExit("缺少 QSDK_FUNQ_PORT，无法确认应用退出")

paths = funq_common.flatten(client.widgets_list())
hit = next((p for p in paths if p.endswith("::close-button")), None)
if hit is None:
    raise SystemExit("找不到标题栏关闭按钮")
button = client.widget(path=hit)
if not button.properties().get("enabled") or not button.properties().get("visible"):
    raise SystemExit("标题栏关闭按钮不可用")

try:
    button.click()
except Exception:
    # 应用在点击响应返回前就退出时连接会断，退出本身正是预期
    pass

deadline = time.time() + 6.0
while time.time() < deadline:
    try:
        sock = socket.create_connection(("127.0.0.1", port), timeout=0.2)
        sock.close()
    except OSError:
        print("CLOSE OK")
        sys.exit(0)
    time.sleep(0.2)
raise SystemExit("点击关闭按钮后应用仍在运行，funq 端口 %d 仍可连接" % port)
