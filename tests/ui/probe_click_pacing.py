"""funq 点击节奏探针：每次点击返回前应等到点击反馈实心圆显示结束。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

client = funq_common.connect()
# 点击反馈只在宿主窗口激活时显示，先把应用拉到前台再测节奏
window = client.widget(alias="window", wait_active=False)
window.activate_focus()
time.sleep(0.25)
tabs = funq_common.main_tabs(client)
if "首页" in tabs.tab_texts():
    tabs.set_current_tab("首页")
    time.sleep(0.2)

card = client.widget(alias="home_card_about")
feedback = client.widget(alias="click_feedback", wait_active=False)
start = time.time()
card.click()
elapsed = time.time() - start
props = feedback.properties()
if elapsed < 0.07:
    raise SystemExit("点击返回太快，未等点击反馈显示结束：%.2fs" % elapsed)
if props.get("activeCount", 0) != 0 or props.get("visible"):
    raise SystemExit("点击返回时反馈圆仍然可见：%r" % props)
print("CLICK PACING OK: %.2fs" % elapsed)
