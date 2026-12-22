"""仪表盘与自绘进度条探针：数值读写、忙碌态动画与主题适配。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402
from funq_kit.widgets import scroll_into_view as kit_scroll_into_view  # noqa: E402


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)
funq_common.ensure_page(client, "仪表盘")
time.sleep(0.6)

arc = client.widget(alias="gauges_arc", wait_active=False)
ring = client.widget(alias="gauges_ring", wait_active=False)
half = client.widget(alias="gauges_half", wait_active=False)
needle = client.widget(alias="gauges_needle", wait_active=False)
attitude = client.widget(alias="gauges_attitude", wait_active=False)

circle = client.widget(alias="gauges_progress_circle", wait_active=False)
dot = client.widget(alias="gauges_progress_dot", wait_active=False)
hourglass = client.widget(alias="gauges_progress_hourglass", wait_active=False)
water = client.widget(alias="gauges_progress_water", wait_active=False)
win10 = client.widget(alias="gauges_progress_win10", wait_active=False)
busy_switch = client.widget(alias="gauges_busy_switch", wait_active=False)

_startup_paths = funq_common.flatten(client.widgets_list())
scroll_viewport = client.widget(
    path=next(p for p in _startup_paths if p.endswith("::gauges-page-scroll::qt_scrollarea_viewport")),
    wait_active=False)
scroll_vbar = client.widget(
    path=next(p for p in _startup_paths
              if p.endswith("::gauges-page-scroll::qt_scrollarea_vcontainer::QScrollBar")),
    wait_active=False)


def scroll_to(widget):
    kit_scroll_into_view(widget, scroll_vbar, scroll_viewport)


# --- 1. 初值与属性 -----------------------------------------------------------
check(abs(float(arc.properties().get("value")) - 72.0) < 0.1,
      "ArcGauge 初值不对: %r" % arc.properties().get("value"))
check(abs(float(ring.properties().get("value")) - 68.0) < 0.1, "RingGauge 初值不对")
check(abs(float(half.properties().get("value")) - 58.0) < 0.1, "HalfGauge 初值不对")
check(abs(float(needle.properties().get("value")) - 62.0) < 0.1, "NeedleGauge 初值不对")
check(abs(float(attitude.properties().get("pitch")) - 8.0) < 0.1, "姿态仪俯仰初值不对")
check(abs(float(attitude.properties().get("roll")) + 18.0) < 0.1, "姿态仪横滚初值不对")

check(int(circle.properties().get("value")) == 68, "CircleProgress 初值不对")
check(int(dot.properties().get("value")) == 55, "DotCircleProgress 初值不对")
check(int(hourglass.properties().get("value")) == 42, "HourglassProgress 初值不对")
check(int(water.properties().get("value")) == 72, "WaterProgress 初值不对")
check(int(win10.properties().get("value")) == 80, "Win10Progress 初值不对")
check(not bool(circle.properties().get("busy")), "CircleProgress 初始不应是忙碌态")

# --- 2. 数值变化后位图跟随 ---------------------------------------------------
arc_before = arc.grab()
arc.set_property("value", 30)
check(wait_for(lambda: abs(float(arc.properties().get("value")) - 30.0) < 0.1, timeout=3.0),
      "ArcGauge 的 value 没有更新")
time.sleep(0.25)
check(arc_before != arc.grab(), "ArcGauge 数值变化后位图没有变化")

scroll_to(circle)
time.sleep(0.2)
circle_before = circle.grab()
circle.set_property("value", 80)
check(wait_for(lambda: int(circle.properties().get("value")) == 80, timeout=3.0),
      "CircleProgress 的 value 没有更新")
time.sleep(0.25)
check(circle_before != circle.grab(), "CircleProgress 数值变化后位图没有变化")
print("仪表盘与进度条数值正常")

# --- 2.5 属性面板 -----------------------------------------------------------
gauge_selector = client.widget(alias="gauges_inspector_selector", wait_active=False)
gauge_stack = client.widget(alias="gauges_inspector_stack", wait_active=False)
check(int(gauge_selector.properties().get("count")) == 5, "仪表盘属性选择器选项数不对")
check(int(gauge_stack.properties().get("currentIndex")) == 0, "仪表盘属性面板默认页不对")
gauge_selector.set_property("currentIndex", 1)
check(wait_for(lambda: int(gauge_stack.properties().get("currentIndex")) == 1, timeout=3.0),
      "仪表盘属性面板切换失败")
gauge_selector.set_property("currentIndex", 0)

scale_slider = client.widget(alias="gauges_arc_scale_major", wait_active=False)
arc_inspector_before = arc.grab()
scale_slider.set_property("value", 3)
check(wait_for(lambda: int(scale_slider.properties().get("value")) == 3, timeout=3.0),
      "ArcGauge ScaleMajor 滑块没有更新")
time.sleep(0.3)
check(arc_inspector_before != arc.grab(), "调整 ScaleMajor 后 ArcGauge 位图没有变化")

progress_selector = client.widget(alias="gauges_progress_selector", wait_active=False)
progress_stack = client.widget(alias="gauges_progress_stack", wait_active=False)
check(int(progress_selector.properties().get("count")) == 5, "进度属性选择器选项数不对")
progress_selector.set_property("currentIndex", 1)
check(wait_for(lambda: int(progress_stack.properties().get("currentIndex")) == 1, timeout=3.0),
      "进度属性面板切换失败")
progress_selector.set_property("currentIndex", 0)
circle_width = client.widget(alias="gauges_circle_line_width", wait_active=False)
circle_inspector_before = circle.grab()
circle_width.set_property("value", 18)
check(wait_for(lambda: int(circle_width.properties().get("value")) == 18, timeout=3.0),
      "CircleProgress LineWidth 滑块没有更新")
time.sleep(0.3)
check(circle_inspector_before != circle.grab(), "调整 LineWidth 后 CircleProgress 位图没有变化")
print("属性面板正常")

# --- 3. 水波常态动画 ---------------------------------------------------------
water_before = water.grab()
time.sleep(0.25)
check(water_before != water.grab(), "WaterProgress 的波浪动画没有推进")

# --- 4. 忙碌态切换 -----------------------------------------------------------
scroll_to(busy_switch)
time.sleep(0.2)
busy_switch.click()
check(wait_for(lambda: all(bool(w.properties().get("busy")) for w in
                           (circle, dot, hourglass, water, win10)), timeout=4.0),
      "打开忙碌态后进度控件 busy 应为 true")
circle_busy_before = circle.grab()
time.sleep(0.25)
check(circle_busy_before != circle.grab(), "CircleProgress 忙碌态动画没有推进")

scroll_to(busy_switch)
busy_switch.click()
check(wait_for(lambda: not any(bool(w.properties().get("busy")) for w in
                               (circle, dot, hourglass, water, win10)), timeout=4.0),
      "关闭忙碌态后进度控件 busy 应为 false")
check(wait_for(lambda: int(circle.properties().get("value")) == 80, timeout=3.0),
      "退出忙碌态后 CircleProgress 原值没有恢复: %r" % circle.properties().get("value"))
check(wait_for(lambda: int(water.properties().get("value")) == 72, timeout=3.0),
      "退出忙碌态后 WaterProgress 原值没有恢复")
print("忙碌态切换正常")

# --- 5. 主题适配：切亮/暗后静态仪表位图应变化 ---------------------------------
theme_orig = None
try:
    scroll_to(arc)
    time.sleep(0.3)
    before_theme = arc.grab()
    funq_common.ensure_page(client, "设置")
    time.sleep(0.4)
    client.widget(alias="settings_nav_appearance", wait_active=False).click()
    time.sleep(0.25)
    theme = client.widget(alias="settings_theme", wait_active=False)
    theme_orig = int(theme.properties().get("currentIndex"))
    target = 1 if bool(window.properties().get("darkTheme")) else 2
    theme.set_property("currentIndex", target)
    check(wait_for(lambda: bool(window.properties().get("darkTheme")) == (target == 2), timeout=4.0),
          "切换主题后 darkTheme 没有跟随")
    funq_common.ensure_page(client, "仪表盘")
    time.sleep(0.4)
    scroll_to(arc)
    time.sleep(0.4)
    after_theme = arc.grab()
    check(before_theme != after_theme, "切换亮/暗主题后 ArcGauge 位图没有变化")
    print("主题适配正常")
finally:
    if theme_orig is not None:
        funq_common.ensure_page(client, "设置")
        time.sleep(0.4)
        client.widget(alias="settings_nav_appearance", wait_active=False).click()
        time.sleep(0.25)
        theme = client.widget(alias="settings_theme", wait_active=False)
        theme.set_property("currentIndex", theme_orig)
        time.sleep(0.4)

print("GAUGES OK")
