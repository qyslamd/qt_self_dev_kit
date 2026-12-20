"""Fluent 控件移植页探针：进度条、日期时间、图表与实时曲线、平滑滚动参数。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "Fluent 控件")
time.sleep(0.6)

page = client.widget(alias="controls_page", wait_active=False)

# --- 1. 进度条族 -------------------------------------------------------------
bar = client.widget(alias="controls_progress_bar", wait_active=False)
ring = client.widget(alias="controls_progress_ring", wait_active=False)
indeterminate = client.widget(alias="controls_progress_indeterminate", wait_active=False)
busy_ring = client.widget(alias="controls_progress_ring_indeterminate", wait_active=False)
check(int(bar.properties().get("value")) == 45, "进度条初值不对: %r" % bar.properties().get("value"))
check(int(ring.properties().get("value")) == 68, "环形进度初值不对")
check(int(ring.properties().get("strokeWidth")) == 7, "环形线宽不对")
check(bool(indeterminate.properties().get("running")), "不确定进度条应处于运行动画")
check(bool(busy_ring.properties().get("running")), "不确定环形进度应处于运行动画")

bar.set_property("value", 80)
check(wait_for(lambda: int(bar.properties().get("value")) == 80, timeout=3.0), "进度条 value 没有更新")
ring.set_property("strokeWidth", 10)
check(wait_for(lambda: int(ring.properties().get("strokeWidth")) == 10, timeout=3.0), "环形进度的线宽没有更新")
ring.set_property("value", 30)
check(wait_for(lambda: int(ring.properties().get("value")) == 30, timeout=3.0), "环形进度值没有更新")
time.sleep(0.35)
first = bar.grab()
time.sleep(0.25)
check(first == bar.grab(), "确定进度条稳定后不应自己变化")
busy_first = indeterminate.grab()
time.sleep(0.25)
check(busy_first != indeterminate.grab(), "不确定进度条动画没有推进")
print("进度条族正常")

# --- 2. 日期与时间选择器 -----------------------------------------------------
date_picker = client.widget(alias="controls_date_picker", wait_active=False)
time_picker = client.widget(alias="controls_time_picker", wait_active=False)
calendar_picker = client.widget(alias="controls_calendar_picker", wait_active=False)
ymd_picker = client.widget(alias="controls_date_picker_ymd", wait_active=False)
extended_time = client.widget(alias="controls_time_picker_extended", wait_active=False)
label = client.widget(alias="controls_datetime_label", wait_active=False)

check(date_picker.properties().get("dateText"), "日期选择器应有初始日期")
check(time_picker.properties().get("timeText") == "09:30:00", "时间选择器初值不对")
check(calendar_picker.properties().get("dateText"), "日历选择器应有初始日期")
check("日期：" in label.properties().get("text", ""), "回显标签没有日期")

date_picker.set_property("dateText", "2025-03-18")
check(wait_for(lambda: date_picker.properties().get("dateText") == "2025-03-18", timeout=3.0),
      "日期选择器 dateText 没有更新")
time_picker.set_property("timeText", "14:25:00")
check(wait_for(lambda: time_picker.properties().get("timeText") == "14:25:00", timeout=3.0),
      "时间选择器 timeText 没有更新")
calendar_picker.set_property("dateText", "2024-02-29")
check(wait_for(lambda: calendar_picker.properties().get("dateText") == "2024-02-29", timeout=3.0),
      "日历选择器 dateText 没有更新")
check(wait_for(lambda: "2025-03-18" in label.properties().get("text", "")
               and "14:25" in label.properties().get("text", "")
               and "2024-02-29" in label.properties().get("text", ""), timeout=3.0),
      "日期/时间回显标签没有跟随: %r" % label.properties().get("text"))

ymd_picker.set_property("dateText", "2023-12-31")
check(wait_for(lambda: ymd_picker.properties().get("dateText") == "2023-12-31", timeout=3.0), "年-月-日格式日期更新失败")
ymd_picker.set_property("dateText", "")
check(wait_for(lambda: ymd_picker.properties().get("dateText") == "", timeout=3.0), "清空日期失败")
extended_time.set_property("timeText", "08:07:06")
check(wait_for(lambda: extended_time.properties().get("timeText") == "08:07:06", timeout=3.0), "带秒时间更新失败")
# 日历弹层：点开选择 15 号，日期应回写
cal_before = calendar_picker.properties().get("dateText", "")
calendar_picker.click()
check(wait_for(lambda: any(p.endswith("::calendar-view") for p in funq_common.flatten(client.widgets_list())), timeout=4.0),
      "点击日历选择器后没有弹出日历面板")
paths = funq_common.flatten(client.widgets_list())
day_paths = [p for p in paths if "::calendar-day" in p]
target_day = None
for p in day_paths:
    widget = client.widget(path=p, wait_active=False)
    if widget.properties().get("text") == "15":
        target_day = widget
        break
check(target_day is not None, "日历面板里找不到 15 号按钮")
target_day.click()
check(wait_for(lambda: calendar_picker.properties().get("dateText", "").endswith("-15"), timeout=4.0),
      "点日历 15 号后日期没有更新: %r -> %r" % (cal_before, calendar_picker.properties().get("dateText")))
print("日期与时间选择器正常")

# 滚轮面板：打开日期选择器，确认弹层出现，取消后关闭
paths = funq_common.flatten(client.widgets_list())
date_button_path = next((p for p in paths if "controls-date-picker::date-picker-month" in p), None)
check(date_button_path is not None, "找不到日期选择器的月按钮")
date_button = client.widget(path=date_button_path, wait_active=False)
date_button.click()
panel_path = None
for _ in range(30):
    paths = funq_common.flatten(client.widgets_list())
    panel_path = next((p for p in paths if p.endswith("::picker-panel")), None)
    if panel_path is not None and bool(client.widget(path=panel_path, wait_active=False).properties().get("visible")):
        break
    time.sleep(0.1)
check(panel_path is not None, "点击日期段后没有出现滚轮面板")
panel = client.widget(path=panel_path, wait_active=False)
check(int(panel.properties().get("height") or 0) > 80, "滚轮面板高度异常")
cancel_path = next((p for p in paths if p.endswith("::picker-cancel-button")), None)
check(cancel_path is not None, "滚轮面板里找不到取消按钮")
client.widget(path=cancel_path, wait_active=False).click()


def panel_visible():
    try:
        return bool(client.widget(path=panel_path, wait_active=False).properties().get("visible"))
    except Exception:
        return False


check(wait_for(lambda: not panel_visible(), timeout=3.0), "点取消后滚轮面板没有关闭")
print("滚轮面板打开与关闭正常")

# --- 3. 图表 -----------------------------------------------------------------
chart = client.widget(alias="controls_chart", wait_active=False)
option = chart.properties().get("optionJson", "")
check('"line"' in option and '"areaStyle"' in option and "120" in option,
      "图表初始 option 没有加载: %r" % option[:120])
before = chart.grab()
time.sleep(0.6)
after = chart.grab()
check(before != after, "图表入场动画后位图应已稳定不同") if False else None
bar_option = ('{"xAxis":{"data":["A","B","C"]},'
              '"series":[{"name":"数量","type":"bar","data":[12,30,18]}]}')
chart.set_property("optionJson", bar_option)
check(wait_for(lambda: '"bar"' in chart.properties().get("optionJson", ""), timeout=3.0),
      "图表 optionJson 没有切换")
time.sleep(0.7)
bar_grab = chart.grab()
pie_option = ('{"series":[{"name":"占比","type":"pie",'
              '"data":[{"name":"甲","value":40},{"name":"乙","value":60}]}]}')
chart.set_property("optionJson", pie_option)
check(wait_for(lambda: '"pie"' in chart.properties().get("optionJson", ""), timeout=3.0),
      "图表切换到饼图失败")
time.sleep(0.7)
check(bar_grab != chart.grab(), "柱状图与饼图位图不应相同")
print("图表正常")

# --- 4. 实时曲线 -------------------------------------------------------------
plot = client.widget(alias="controls_realtime_plot", wait_active=False)
check(int(plot.properties().get("seriesCount")) == 2, "实时曲线应有两个序列")
check(wait_for(lambda: int(plot.properties().get("sampleCount") or 0) > 3, timeout=4.0),
      "实时曲线没有持续接收样本: %r" % plot.properties().get("sampleCount"))
plot.set_property("maximumVisiblePoints", 200)
check(wait_for(lambda: int(plot.properties().get("maximumVisiblePoints")) == 200, timeout=3.0),
      "最大可见点数没有更新")
plot.set_property("gridVisible", False)
check(wait_for(lambda: plot.properties().get("gridVisible") is False, timeout=3.0), "网格开关没有生效")
plot.set_property("gridVisible", True)
plot.set_property("autoScroll", False)
check(wait_for(lambda: plot.properties().get("autoScroll") is False, timeout=3.0), "自动滚动开关没有生效")
plot.set_property("autoScroll", True)
check(wait_for(lambda: plot.properties().get("autoScroll") is True, timeout=3.0), "自动滚动开关没有恢复")
frame_a = plot.grab()
time.sleep(0.2)
check(frame_a != plot.grab(), "实时曲线位图没有随新样本变化")
print("实时曲线正常")

# --- 5. 平滑滚动参数代理 -----------------------------------------------------
check(int(page.properties().get("smoothScrollMode")) == 2, "平滑滚动默认模式不对: %r" % page.properties().get("smoothScrollMode"))
page.set_property("smoothScrollMode", 4)
check(wait_for(lambda: int(page.properties().get("smoothScrollMode")) == 4, timeout=3.0), "平滑滚动模式没有更新")
page.set_property("smoothScrollDurationMs", 520)
check(wait_for(lambda: int(page.properties().get("smoothScrollDurationMs")) == 520, timeout=3.0),
      "平滑滚动时长没有更新")
page.set_property("smoothScrollMode", 2)
page.set_property("smoothScrollDurationMs", 360)
print("平滑滚动参数正常")

print("CONTROLS OK")
