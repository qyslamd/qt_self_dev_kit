"""Toast 探针：在控件工具箱里点按钮，看浮层出现、文案正确、到时自动消失。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.widgets import scroll_into_view as kit_scroll_into_view  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "控件工具箱")
time.sleep(0.4)

# 页面在滚动区域里：点 Toast 按钮前先把它滚进视口
_paths = funq_common.flatten(client.widgets_list())
scroll_viewport = client.widget(
    path=next(p for p in _paths if p.endswith("::toolbox-page-scroll::qt_scrollarea_viewport")),
    wait_active=False)
scroll_vbar = client.widget(
    path=next(p for p in _paths
              if p.endswith("::toolbox-page-scroll::qt_scrollarea_vcontainer::QScrollBar")),
    wait_active=False)


def click_toast(alias):
    button = client.widget(alias=alias, wait_active=False)
    kit_scroll_into_view(button, scroll_vbar, scroll_viewport)
    button.click()


click_toast("toolbox_toast_info")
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

click_toast("toolbox_toast_success")
time.sleep(0.4)
toast = client.widget(alias="toast_overlay", wait_active=False)
if not toast.properties().get("visible") or "操作已完成" not in toast.properties().get("text"):
    raise SystemExit("成功提示文案不对: %s" % toast.properties().get("text"))

click_toast("toolbox_toast_warning")
time.sleep(0.4)
toast = client.widget(alias="toast_overlay", wait_active=False)
if not toast.properties().get("visible") or "请注意" not in toast.properties().get("text"):
    raise SystemExit("警告提示文案不对: %s" % toast.properties().get("text"))

click_toast("toolbox_toast_error")
time.sleep(0.4)
text = client.widget(alias="toast_overlay", wait_active=False).properties().get("text")
if "保存失败" not in text:
    raise SystemExit("错误提示文案不对: %s" % text)
print("TOAST OK")
