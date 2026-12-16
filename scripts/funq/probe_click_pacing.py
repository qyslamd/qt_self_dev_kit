"""funq 点击节奏探针：每次点击返回前应等到点击涟漪播放结束。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

client = funq_common.connect()
tabs = funq_common.main_tabs(client)
if "首页" in tabs.tab_texts():
    tabs.set_current_tab("首页")
    time.sleep(0.2)

card = client.widget(alias="home_card_about")
ripple = client.widget(alias="click_ripple", wait_active=False)
start = time.time()
card.click()
elapsed = time.time() - start
props = ripple.properties()
if elapsed < 0.8:
    raise SystemExit("点击返回太快，未等涟漪播放结束：%.2fs" % elapsed)
if props.get("activeCount", 0) != 0 or props.get("visible"):
    raise SystemExit("点击返回时涟漪仍在播放：%r" % props)
print("CLICK PACING OK: %.2fs" % elapsed)
