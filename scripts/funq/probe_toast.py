"""Toast 探针：点按钮看浮层出现、文案正确、到时自动消失。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
tabs = funq_common.main_tabs(client)
funq_common.ensure_page(client, "Toast 浮层")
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

client.widget(alias="toast_success_button").click()
time.sleep(0.4)
toast = client.widget(alias="toast_overlay", wait_active=False)
if not toast.properties().get("visible") or "操作已完成" not in toast.properties().get("text"):
    raise SystemExit("成功提示文案不对: %s" % toast.properties().get("text"))

client.widget(alias="toast_warning_button").click()
time.sleep(0.4)
toast = client.widget(alias="toast_overlay", wait_active=False)
if not toast.properties().get("visible") or "请注意" not in toast.properties().get("text"):
    raise SystemExit("警告提示文案不对: %s" % toast.properties().get("text"))

client.widget(alias="toast_error_button").click()
time.sleep(0.4)
text = client.widget(alias="toast_overlay", wait_active=False).properties().get("text")
if "保存失败" not in text:
    raise SystemExit("错误提示文案不对: %s" % text)
print("TOAST OK")
