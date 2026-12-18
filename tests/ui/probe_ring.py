"""环形导航页探针：验证 DonutMenu、RadialNavigator、RadialNavigatorV1 三个页签并存与按钮交互。"""

import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "环形菜单")
time.sleep(0.6)

tabbar = client.widget(alias="ring_tabbar", wait_active=False)
expected_tabs = ["DonutMenu", "RadialNavigator", "RadialNavigatorV1"]
check(tabbar.tab_texts() == expected_tabs, "页签列表不对: %r" % tabbar.tab_texts())
check(bool(client.widget(alias="donut_menu", wait_active=False).properties().get("visible")),
      "默认页签应显示 DonutMenu")

# --- RadialNavigator：点中心开关展开，再点第一个扇区 ---
tabbar.set_current_tab("RadialNavigator")
nav = client.widget(alias="radial_navigator", wait_active=False)
status = client.widget(alias="radial_status", wait_active=False)
check(wait_for(lambda: bool(nav.properties().get("visible"))), "RadialNavigator 页签不可见")
check(wait_for(lambda: bool(status.properties().get("visible"))), "RadialNavigator 状态栏不可见")
nav.click()  # 中心开关：默认收起，点一下展开
time.sleep(1.4)

props = nav.properties()
width, height = props.get("width"), props.get("height")
check(width and height, "RadialNavigator 尺寸异常: %r" % props)
radius = (min(width, height) / 2.0) * 0.95
radius = (radius + radius * 0.55) / 2.0
angle = math.radians(180.0 + 360.0 / 8 * 0.5)
x = int(width / 2 + radius * math.cos(angle))
y = int(height / 2 - radius * math.sin(angle))
nav.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
check(wait_for(lambda: "buttonClicked(0)" in (status.properties().get("text") or "")),
      "RadialNavigator 扇区点击未回显: %r" % status.properties().get("text"))
print("  RadialNavigator: %s" % status.properties().get("text"))

# --- RadialNavigatorV1：默认展开，点第一个圆形按钮 ---
tabbar.set_current_tab("RadialNavigatorV1")
v1 = client.widget(alias="radial_v1_navigator", wait_active=False)
v1_status = client.widget(alias="radial_v1_status", wait_active=False)
check(wait_for(lambda: bool(v1.properties().get("visible"))), "RadialNavigatorV1 页签不可见")
props = v1.properties()
width, height = props.get("width"), props.get("height")
check(width and height, "RadialNavigatorV1 尺寸异常: %r" % props)
radius = min(width, height) * 0.38
x = int(width / 2 + radius * math.cos(math.radians(90.0)))
y = int(height / 2 - radius * math.sin(math.radians(90.0)))
v1.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
check(wait_for(lambda: "onClicked(0)" in (v1_status.properties().get("text") or "")),
      "RadialNavigatorV1 按钮点击未回显: %r" % v1_status.properties().get("text"))
print("  RadialNavigatorV1: %s" % v1_status.properties().get("text"))

# --- 切回 DonutMenu 页签 ---
tabbar.set_current_tab("DonutMenu")
check(wait_for(lambda: bool(client.widget(alias="donut_menu", wait_active=False).properties().get("visible"))),
      "切回 DonutMenu 后控件不可见")

print("RING OK")
