"""Toast 探针：点按钮看浮层出现、文案正确、到时自动消失。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
tabs = client.widget(path=next(p for p in paths if p.endswith("main-tabs")))
if "Toast 浮层" not in tabs.tab_texts():
    raise SystemExit("标签页里没有 Toast 浮层")
tabs.set_current_tab("Toast 浮层")
time.sleep(0.4)

client.widget(alias="toast_info_button").click()
time.sleep(0.4)
toast = client.widget(alias="toast_overlay", wait_active=False)
if not toast.properties().get("visible"):
    raise SystemExit("点击后浮层没有出现")
if "信息提示" not in toast.properties().get("text"):
    raise SystemExit("浮层文案不对: %s" % toast.properties().get("text"))

# 默认停留 2200ms + 淡出 200ms
time.sleep(2.8)
if client.widget(alias="toast_overlay", wait_active=False).properties().get("visible"):
    raise SystemExit("浮层没有自动消失")

client.widget(alias="toast_error_button").click()
time.sleep(0.4)
text = client.widget(alias="toast_overlay", wait_active=False).properties().get("text")
if "保存失败" not in text:
    raise SystemExit("错误提示文案不对: %s" % text)
print("TOAST OK")
