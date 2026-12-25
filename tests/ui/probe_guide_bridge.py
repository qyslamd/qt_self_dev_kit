"""引导桥接探针：不点页面按钮，直接通过 funq 的 call_slot 高亮任意控件。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
tabs = funq_common.main_tabs(client)
funq_common.ensure_page(client, "控件库")
time.sleep(0.4)

target_path = client.aliases["controls_md3_button_preview"]
target = client.widget(alias="controls_md3_button_preview")
target_size = (target.properties().get("width"), target.properties().get("height"))

bridge = client.widget(alias="tour_bridge")
result = bridge.call_slot("showHighlight", {
    "path": target_path,
    "title": "外部高亮",
    "text": "funq 直接调 showHighlight，高亮任意控件",
})
if not result.get("ok"):
    raise SystemExit("showHighlight 失败: %s" % result.get("message"))
# rect 是 "x,y 宽x高" 字符串
size_text = (result.get("rect") or "").split(" ")[-1]
if size_text != "%dx%d" % (target_size[0], target_size[1]):
    raise SystemExit("返回矩形与目标尺寸不一致: %s vs %s" % (result.get("rect"), target_size))
if result.get("count") != 1:
    raise SystemExit("高亮数量应为 1，实际 %s" % result.get("count"))

time.sleep(0.5)
overlay = client.widget(alias="tour_overlay", wait_active=False)
if not overlay.properties().get("visible"):
    raise SystemExit("桥接高亮后遮罩没有显示")
title = client.widget(path="tourOverlay::bubble_self::bubble_title")
if "外部高亮" not in (title.properties().get("text") or ""):
    raise SystemExit("气泡标题不对: %s" % title.properties().get("text"))

# 按 objectName 也支持
result = bridge.call_slot("showHighlight", {"name": "controls-md3-button-preview", "title": "按名字", "text": "name 方式"})
if not result.get("ok"):
    raise SystemExit("按 objectName 高亮失败: %s" % result.get("message"))

bridge.call_slot("hideHighlight", {})
time.sleep(0.4)
if client.widget(alias="tour_overlay", wait_active=False).properties().get("visible"):
    raise SystemExit("hideHighlight 后遮罩仍然可见")
print("GUIDE BRIDGE OK")
