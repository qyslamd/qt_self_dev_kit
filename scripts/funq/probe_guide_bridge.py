"""引导桥接探针：不点页面按钮，直接通过 funq 的 call_slot 高亮任意控件。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
tabs = client.widget(path=next(p for p in paths if p.endswith("main-tabs")))
tabs.set_current_tab("控件工具箱")
time.sleep(0.4)

target_path = client.aliases["toolbox_primary"]
target = client.widget(alias="toolbox_primary")
target_size = (target.properties().get("width"), target.properties().get("height"))

bridge = client.widget(alias="guide_bridge")
result = bridge.call_slot("showHighlight", {
    "path": target_path,
    "title": "外部高亮",
    "text": "funq 直接调 showHighlight，高亮任意控件",
})
if not result.get("ok"):
    raise SystemExit("showHighlight 失败: %s" % result.get("message"))
rect = result.get("rect") or {}
if rect.get("width") != target_size[0] or rect.get("height") != target_size[1]:
    raise SystemExit("返回矩形与目标尺寸不一致: %s vs %s" % (rect, target_size))

time.sleep(0.5)
overlay = client.widget(alias="guide_bridge_overlay", wait_active=False)
if not overlay.properties().get("visible"):
    raise SystemExit("桥接高亮后遮罩没有显示")
paths = funq_common.flatten(client.widgets_list())
title = client.widget(path=next(p for p in paths if p.endswith("guide-bubble-title") and "guide-bridge-overlay" in p))
if "外部高亮" not in title.properties().get("text"):
    raise SystemExit("气泡标题不对: %s" % title.properties().get("text"))

# 按 objectName 也支持
result = bridge.call_slot("showHighlight", {"name": "toolbox-secondary", "title": "按名字", "text": "name 方式"})
if not result.get("ok"):
    raise SystemExit("按 objectName 高亮失败: %s" % result.get("message"))

bridge.call_slot("hideHighlight", {})
time.sleep(0.4)
if client.widget(alias="guide_bridge_overlay", wait_active=False).properties().get("visible"):
    raise SystemExit("hideHighlight 后遮罩仍然可见")
print("GUIDE BRIDGE OK")
