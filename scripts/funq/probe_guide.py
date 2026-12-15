"""引导页探针：点开始、逐步推进，确认遮罩与气泡按步骤变化。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
tabs = funq_common.main_tabs(client)
funq_common.ensure_page(client, "引导演示")
time.sleep(0.4)

client.widget(alias="guide_start_button").click()
time.sleep(0.8)

overlay = client.widget(alias="tour_overlay", wait_active=False)
if not overlay.properties().get("visible"):
    raise SystemExit("开始引导后遮罩没有显示")

paths = funq_common.flatten(client.widgets_list())
bubble = client.widget(alias="guide_bubble")
title = client.widget(path=bubble.path + "::bubble_title")
text_label = client.widget(path=bubble.path + "::bubble_text")
if "(1/3)" not in (title.properties().get("text") or ""):
    raise SystemExit("第一步标题不对: %s" % title.properties().get("text"))
if "遮罩挖出的洞" not in (text_label.properties().get("text") or ""):
    raise SystemExit("第一步文案不对: %s" % text_label.properties().get("text"))

for expect in ("(2/3)", "(3/3)"):
    client.widget(alias="guide_next").click()
    time.sleep(0.5)
    text = title.properties().get("text") or ""
    if expect not in text:
        raise SystemExit("%s 标题不对: %s" % (expect, text))

# 最后一步的按钮应该是“完成！”，点掉后遮罩隐藏
client.widget(alias="guide_next").click()
time.sleep(0.5)
overlay = client.widget(alias="tour_overlay", wait_active=False)
if overlay.properties().get("visible"):
    raise SystemExit("结束后遮罩仍然可见")
print("GUIDE OK")
