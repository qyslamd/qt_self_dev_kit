"""环形导航页探针：验证五种环形控件的页签切换、属性与交互回显。"""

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


def drag_inspector_slider(alias, target, prop, scale, label):
    """把属性面板里的滑块从 80% 拖到 20%，断言目标控件属性和滑块值同步变化。"""
    slider = client.widget(alias=alias, wait_active=False)
    props = slider.properties()
    width, height = props.get("width"), props.get("height")
    check(width and height, "%s 尺寸异常: %r" % (label, props))
    before = target.properties().get(prop)
    check(before is not None, "%s 属性 %s 读不到初值" % (label, prop))
    slider.drag_n_drop(src_pos=(width * 8 // 10, height // 2), dest_pos=(width * 2 // 10, height // 2))

    def synced():
        value = target.properties().get(prop)
        slider_value = slider.properties().get("value")
        if value is None or slider_value is None:
            return False
        return (abs(float(value) - float(before)) > 1e-9
                and abs(float(value) - float(slider_value) / scale) < 1e-5)

    check(wait_for(synced), "%s 拖拽未同步：prop=%r slider=%r（原值 %r）"
          % (label, target.properties().get(prop), slider.properties().get("value"), before))
    print("  %s: %r" % (label, target.properties().get(prop)))

tabbar = client.widget(alias="ring_tabbar", wait_active=False)
expected_tabs = ["DonutMenu", "RadialNavigator", "RadialNavigatorV1", "MultiRingMenu", "BaguaWheel"]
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

# 改宽窗口后扇区仍按新尺寸居中绘制，命中测试也要跟着新圆心走（不能停在旧缓存路径上）
win = client.widget(alias="window", wait_active=False)
orig_w, orig_h = int(win.properties().get("width")), int(win.properties().get("height"))
try:
    win.resize(orig_w + 120, orig_h)
    time.sleep(0.6)
    wide = nav.properties()
    wide_w, wide_h = wide.get("width"), wide.get("height")
    check(wide_w and wide_h, "改宽窗口后 RadialNavigator 尺寸异常: %r" % wide)
    radius = (min(wide_w, wide_h) / 2.0) * 0.95
    radius = (radius + radius * 0.55) / 2.0
    angle = math.radians(180.0 + 360.0 / 8 * 1.5)
    x = int(wide_w / 2 + radius * math.cos(angle))
    y = int(wide_h / 2 - radius * math.sin(angle))
    nav.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
    check(wait_for(lambda: "buttonClicked(1)" in (status.properties().get("text") or "")),
          "改宽窗口后 RadialNavigator 扇区命中错位: %r" % status.properties().get("text"))
finally:
    win.resize(orig_w, orig_h)
    time.sleep(0.5)
print("  RadialNavigator 改宽窗口后命中正常")

# RadialNavigator 属性面板：五个滑块 + 动画开关
drag_inspector_slider("radial_outer_slider", nav, "outerRadiusRatio", 1000.0, "outerRadiusRatio")
drag_inspector_slider("radial_inner_slider", nav, "innerRadiusRatio", 1000.0, "innerRadiusRatio")
drag_inspector_slider("radial_start_angle_slider", nav, "drawingStartAngle", 1.0, "drawingStartAngle")
drag_inspector_slider("radial_switch_radius_slider", nav, "switchRadiusRatio", 1000.0, "switchRadiusRatio")
drag_inspector_slider("radial_duration_slider", nav, "animationDuration", 1.0, "animationDuration")
animated_switch = client.widget(alias="radial_animated_switch", wait_active=False)
check(animated_switch.properties().get("checked") is True, "RadialNavigator 动画开关默认应为开")
animated_switch.click()
check(wait_for(lambda: nav.properties().get("animated") is False), "RadialNavigator animated 未变为 false")
animated_switch.click()
check(wait_for(lambda: nav.properties().get("animated") is True), "RadialNavigator animated 未恢复 true")
print("  RadialNavigator animated: true")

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

# RadialNavigatorV1 属性面板：五个滑块 + 点击外部收起开关
drag_inspector_slider("radial_v1_base_slider", v1, "baseRadiusRatio", 1000.0, "baseRadiusRatio")
drag_inspector_slider("radial_v1_item_slider", v1, "itemSizeRatio", 1000.0, "itemSizeRatio")
drag_inspector_slider("radial_v1_start_angle_slider", v1, "startAngle", 1.0, "startAngle")
drag_inspector_slider("radial_v1_duration_slider", v1, "animationDuration", 1.0, "animationDuration")
drag_inspector_slider("radial_v1_stagger_slider", v1, "staggerMs", 1.0, "staggerMs")
outside_switch = client.widget(alias="radial_v1_outside_switch", wait_active=False)
check(outside_switch.properties().get("checked") is False, "RadialNavigatorV1 演示页外部点击开关默认应关闭")
outside_switch.click()
check(wait_for(lambda: v1.properties().get("dismissOnOutsideClick") is True),
      "RadialNavigatorV1 dismissOnOutsideClick 未变为 true")
outside_switch.click()
check(wait_for(lambda: v1.properties().get("dismissOnOutsideClick") is False),
      "RadialNavigatorV1 dismissOnOutsideClick 未恢复 false")
print("  RadialNavigatorV1 dismissOnOutsideClick: false")

# --- MultiRingMenu：中环可勾选项、外环功能项、旋转与中心开关 ---
tabbar.set_current_tab("MultiRingMenu")
menu = client.widget(alias="multi_ring_menu", wait_active=False)
menu_status = client.widget(alias="multi_ring_status", wait_active=False)
check(wait_for(lambda: bool(menu.properties().get("visible"))), "MultiRingMenu 页签不可见")
check(wait_for(lambda: bool(menu_status.properties().get("visible"))), "MultiRingMenu 状态栏不可见")
check(bool(menu.properties().get("open")), "MultiRingMenu 默认应展开")

props = menu.properties()
width, height = props.get("width"), props.get("height")
check(width and height, "MultiRingMenu 尺寸异常: %r" % props)
cx, cy = width / 2.0, height / 2.0
radius = min(width, height) / 2.0 - 10.0


def point(ratio, angle_deg):
    rad = math.radians(angle_deg)
    return int(round(cx + radius * ratio * math.cos(rad))), int(round(cy - radius * ratio * math.sin(rad)))


# 中环第 0 项：默认未勾选，点一下变 true
x, y = point((0.46 + 0.70) / 2.0, 30.0 + 30.0)
menu.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
check(wait_for(lambda: "ButtonToggled(0, true)" in (menu_status.properties().get("text") or "")),
      "MultiRingMenu 勾选项未回显: %r" % menu_status.properties().get("text"))
print("  MultiRingMenu toggle: %s" % menu_status.properties().get("text"))

# 外环第 0 项（总索引 6）：引导
x, y = point((0.76 + 1.00) / 2.0, 0.0 + 22.5)
menu.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
check(wait_for(lambda: "ButtonClicked(6)" in (menu_status.properties().get("text") or "")
               and "引导" in (menu_status.properties().get("text") or "")),
      "MultiRingMenu 外环点击未回显: %r" % menu_status.properties().get("text"))
print("  MultiRingMenu item: %s" % menu_status.properties().get("text"))

# 内环顶部控制键：向左旋转 15 度
x, y = point((0.21 + 0.40) / 2.0, 90.0)
menu.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
check(wait_for(lambda: "ControlClicked(RotateLeft)" in (menu_status.properties().get("text") or "")),
      "MultiRingMenu 旋转控制未回显: %r" % menu_status.properties().get("text"))
check(wait_for(lambda: abs(float(menu.properties().get("rotationDegrees", 0.0)) - 15.0) < 0.1),
      "MultiRingMenu 旋转角度不对: %r" % menu.properties().get("rotationDegrees"))
print("  MultiRingMenu rotate: %s" % menu_status.properties().get("text"))

# 中心开关：收起再展开，旋转角度保持
menu.drag_n_drop(src_pos=(int(cx), int(cy)), dest_pos=(int(cx), int(cy)))
check(wait_for(lambda: not bool(menu.properties().get("open"))), "MultiRingMenu 未收起")
time.sleep(0.6)
menu.drag_n_drop(src_pos=(int(cx), int(cy)), dest_pos=(int(cx), int(cy)))
check(wait_for(lambda: bool(menu.properties().get("open"))), "MultiRingMenu 未重新展开")
time.sleep(0.6)
check(abs(float(menu.properties().get("rotationDegrees", 0.0)) - 15.0) < 0.1,
      "MultiRingMenu 收起后旋转角度丢失: %r" % menu.properties().get("rotationDegrees"))

# --- BaguaWheel：坐标平移 + 旋转绘制、自动旋转和显示开关 ---
tabbar.set_current_tab("BaguaWheel")
wheel = client.widget(alias="bagua_wheel", wait_active=False)
bagua_status = client.widget(alias="bagua_status", wait_active=False)
check(wait_for(lambda: bool(wheel.properties().get("visible"))), "BaguaWheel 页签不可见")
check(wait_for(lambda: bool(bagua_status.properties().get("visible"))), "BaguaWheel 状态栏不可见")
check(bool(wheel.properties().get("autoRotate")), "BaguaWheel 默认应自动旋转")
check(bool(wheel.properties().get("showSolarTerms")), "BaguaWheel 默认应显示二十四节气")
check(bool(wheel.properties().get("showTrigrams")), "BaguaWheel 默认应显示八卦")

start_angle = float(wheel.properties().get("rotationDegrees", 0.0))
check(wait_for(lambda: abs(float(wheel.properties().get("rotationDegrees", 0.0)) - start_angle) > 0.5, timeout=3.0),
      "BaguaWheel 自动旋转角度没有变化: %r" % wheel.properties().get("rotationDegrees"))

auto_switch = client.widget(alias="bagua_auto_switch", wait_active=False)
auto_switch.click()
check(wait_for(lambda: wheel.properties().get("autoRotate") is False), "BaguaWheel 自动旋转未关闭")
stopped_angle = float(wheel.properties().get("rotationDegrees", 0.0))
time.sleep(0.4)
check(abs(float(wheel.properties().get("rotationDegrees", 0.0)) - stopped_angle) < 0.05,
      "BaguaWheel 关闭自动旋转后角度仍在变化")
auto_switch.click()
check(wait_for(lambda: wheel.properties().get("autoRotate") is True), "BaguaWheel 自动旋转未恢复")

drag_inspector_slider("bagua_speed_slider", wheel, "rotationSpeed", 1.0, "rotationSpeed")

solar_switch = client.widget(alias="bagua_solar_switch", wait_active=False)
solar_switch.click()
check(wait_for(lambda: wheel.properties().get("showSolarTerms") is False), "BaguaWheel 二十四节气未隐藏")
solar_switch.click()
check(wait_for(lambda: wheel.properties().get("showSolarTerms") is True), "BaguaWheel 二十四节气未恢复")

trigram_switch = client.widget(alias="bagua_trigram_switch", wait_active=False)
trigram_switch.click()
check(wait_for(lambda: wheel.properties().get("showTrigrams") is False), "BaguaWheel 八卦未隐藏")
trigram_switch.click()
check(wait_for(lambda: wheel.properties().get("showTrigrams") is True), "BaguaWheel 八卦未恢复")

earlier_switch = client.widget(alias="bagua_earlier_switch", wait_active=False)
check(wheel.properties().get("earlierHeaven") is False, "BaguaWheel 默认应为后天八卦")
earlier_switch.click()
check(wait_for(lambda: wheel.properties().get("earlierHeaven") is True), "BaguaWheel 未切到先天八卦")
check(wait_for(lambda: "先天八卦" in (bagua_status.properties().get("text") or "")),
      "BaguaWheel 切到先天八卦后状态栏未更新: %r" % bagua_status.properties().get("text"))
earlier_switch.click()
check(wait_for(lambda: wheel.properties().get("earlierHeaven") is False), "BaguaWheel 未恢复后天八卦")

traditional_switch = client.widget(alias="bagua_traditional_switch", wait_active=False)
check(wheel.properties().get("useTraditionalColors") is False, "BaguaWheel 默认应使用主题色")
traditional_switch.click()
check(wait_for(lambda: wheel.properties().get("useTraditionalColors") is True), "BaguaWheel 未切到传统五行色")
traditional_switch.click()
check(wait_for(lambda: wheel.properties().get("useTraditionalColors") is False), "BaguaWheel 未恢复主题色")
print("  BaguaWheel: 自动旋转/速度/显示/先后天八卦/五行色开关均正常")

# --- 切回 DonutMenu 页签 ---
tabbar.set_current_tab("DonutMenu")
check(wait_for(lambda: bool(client.widget(alias="donut_menu", wait_active=False).properties().get("visible"))),
      "切回 DonutMenu 后控件不可见")

print("RING OK")
