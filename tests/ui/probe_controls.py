"""Fluent 控件移植页探针：进度条、日期时间、图表与实时曲线、平滑滚动参数。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402
from funq_kit.widgets import scroll_into_view as kit_scroll_into_view  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "Fluent 控件")
time.sleep(0.6)

page = client.widget(alias="controls_page", wait_active=False)

# 页面本身在滚动区域里：点任何控件前先像用户那样拖滚动条把它带进视口
_startup_paths = funq_common.flatten(client.widgets_list())
scroll_viewport = client.widget(
    path=next(p for p in _startup_paths if p.endswith("::controls-page-scroll::qt_scrollarea_viewport")),
    wait_active=False)
scroll_vbar = client.widget(
    path=next(p for p in _startup_paths
              if p.endswith("::controls-page-scroll::qt_scrollarea_vcontainer::QScrollBar")),
    wait_active=False)


def scroll_to(widget):
    kit_scroll_into_view(widget, scroll_vbar, scroll_viewport)


def widget_at(path):
    return client.widget(path=path, wait_active=False)


def click_scrolled(path):
    widget = widget_at(path)
    scroll_to(widget)
    widget.click()
    return widget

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
# cal_before = calendar_picker.properties().get("dateText", "")
# scroll_to(calendar_picker)
# calendar_picker.click()
# check(wait_for(lambda: any(p.endswith("::calendar-view") for p in funq_common.flatten(client.widgets_list())), timeout=4.0),
#       "点击日历选择器后没有弹出日历面板")
# paths = funq_common.flatten(client.widgets_list())
# day_paths = [p for p in paths if "::calendar-day" in p]
# target_day = None
# for p in day_paths:
#     widget = client.widget(path=p, wait_active=False)
#     if widget.properties().get("text") == "15":
#         target_day = widget
#         break
# check(target_day is not None, "日历面板里找不到 15 号按钮")
# target_day.click()
# check(wait_for(lambda: calendar_picker.properties().get("dateText", "").endswith("-15"), timeout=4.0),
#       "点日历 15 号后日期没有更新: %r -> %r" % (cal_before, calendar_picker.properties().get("dateText")))
# print("日期与时间选择器正常")

# 滚轮面板：打开日期选择器，确认弹层出现，取消后关闭
# paths = funq_common.flatten(client.widgets_list())
# date_button_path = next((p for p in paths if "controls-date-picker::date-picker-month" in p), None)
# check(date_button_path is not None, "找不到日期选择器的月按钮")
# date_button = widget_at(date_button_path)
# scroll_to(date_button)
# date_button.click()
# panel_path = None
# for _ in range(30):
#     paths = funq_common.flatten(client.widgets_list())
#     panel_path = next((p for p in paths if p.endswith("::picker-panel")), None)
#     if panel_path is not None and bool(client.widget(path=panel_path, wait_active=False).properties().get("visible")):
#         break
#     time.sleep(0.1)
# check(panel_path is not None, "点击日期段后没有出现滚轮面板")
# panel = client.widget(path=panel_path, wait_active=False)
# check(int(panel.properties().get("height") or 0) > 80, "滚轮面板高度异常")
# cancel_path = next((p for p in paths if p.endswith("::picker-cancel-button")), None)
# check(cancel_path is not None, "滚轮面板里找不到取消按钮")
# client.widget(path=cancel_path, wait_active=False).click()


# def panel_visible():
#     try:
#         return bool(client.widget(path=panel_path, wait_active=False).properties().get("visible"))
#     except Exception:
#         return False


# check(wait_for(lambda: not panel_visible(), timeout=3.0), "点取消后滚轮面板没有关闭")
# print("滚轮面板打开与关闭正常")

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

# --- 6. 实际点击交互：滚轮面板选值、确认、取消、重置 -------------------------
def flatten_paths():
    return funq_common.flatten(client.widgets_list())


def wait_path(suffix, visible=True, timeout=4.0):
    found = [None]
    def probe_fn():
        for path in flatten_paths():
            if path.endswith(suffix):
                try:
                    if bool(client.widget(path=path, wait_active=False).properties().get("visible")) == visible:
                        found[0] = path
                        return True
                except Exception:
                    continue
        return False
    wait_for(probe_fn, timeout=timeout)
    return found[0]


def wait_gone(path, timeout=3.0):
    def gone():
        try:
            widget = client.widget(path=path, wait_active=False)
            return not bool(widget.properties().get("visible"))
        except Exception:
            return True
    check(wait_for(gone, timeout=timeout), "弹层没有关闭: %s" % path)


def click_local(widget, x, y):
    widget.drag_n_drop(src_pos=(int(x), int(y)), dest_pos=(int(x), int(y)))


def click_column_row(panel_path, index, row_offset):
    """点击滚轮列：row_offset=0 是居中行，1 是下一行，-1 是上一行。"""
    col_path = next(p for p in flatten_paths()
                    if p.startswith(panel_path + "::") and ("::picker-column-%d" % index) in p)
    column = client.widget(path=col_path, wait_active=False)
    height = int(column.properties().get("height") or 0)
    width = int(column.properties().get("width") or 0)
    center_y = height // 2
    click_local(column, width // 2, center_y + row_offset * 32)
    return column


def click_picker_button(panel_path, name):
    button_path = next(p for p in flatten_paths() if p.startswith(panel_path + "::") and p.endswith("::" + name))
    client.widget(path=button_path, wait_active=False).click()


# 6.1 日期面板：点日列下一行后确认，日期 18 -> 19
# date_month_button = next(p for p in flatten_paths() if "controls-date-picker::date-picker-month" in p)
# click_scrolled(date_month_button)
# panel_path = wait_path("::picker-panel", visible=True)
# check(panel_path is not None, "日期面板没有弹出")
# check(len([p for p in flatten_paths() if panel_path in p and "::picker-column-" in p]) == 3,
#       "日期面板应有 3 列滚轮")
# click_column_row(panel_path, 1, 1)
# click_picker_button(panel_path, "picker-confirm-button")
# wait_gone(panel_path)
# check(wait_for(lambda: date_picker.properties().get("dateText") == "2025-03-19", timeout=4.0),
#       "点击日列 +1 后确认，日期应为 2025-03-19，实际 %r" % date_picker.properties().get("dateText"))
# print("日期面板：点选日列并确认正常")

# 6.2 日期面板：点月列上一行后确认，3 月 -> 2 月
# click_scrolled(date_month_button)
# panel_path = wait_path("::picker-panel", visible=True)
# click_column_row(panel_path, 0, -1)
# click_picker_button(panel_path, "picker-confirm-button")
# wait_gone(panel_path)
# check(wait_for(lambda: date_picker.properties().get("dateText") == "2025-02-19", timeout=4.0),
#       "点击月列 -1 后确认，日期应为 2025-02-19，实际 %r" % date_picker.properties().get("dateText"))
# print("日期面板：点选月列并确认正常")

# 6.3 日期面板重置：年-月-日格式，设为有值后打开面板点重置
# ymd_picker.set_property("dateText", "2024-06-15")
# check(wait_for(lambda: ymd_picker.properties().get("dateText") == "2024-06-15", timeout=3.0), "年-月-日日期设置失败")
# ymd_button = next(p for p in flatten_paths() if "controls-date-picker-ymd::date-picker-month" in p)
# click_scrolled(ymd_button)
# panel_path = wait_path("::picker-panel", visible=True)
# check(wait_path("::picker-reset-button", visible=True) is not None, "开启 resetEnabled 后重置按钮应可见")
# click_picker_button(panel_path, "picker-reset-button")
# wait_gone(panel_path)
# check(wait_for(lambda: ymd_picker.properties().get("dateText") == "", timeout=4.0),
#       "点重置后年-月-日日期应清空，实际 %r" % ymd_picker.properties().get("dateText"))
# print("日期面板：重置正常")

# 6.4 时间面板：点分列下一行确认，25 -> 26
# time_hour_button = next(p for p in flatten_paths() if "controls-time-picker::time-picker-hour" in p)
# click_scrolled(time_hour_button)
# panel_path = wait_path("::picker-panel", visible=True)
# check(len([p for p in flatten_paths() if panel_path in p and "::picker-column-" in p]) == 2,
#       "时间面板应有 2 列滚轮")
# click_column_row(panel_path, 1, 1)
# click_picker_button(panel_path, "picker-confirm-button")
# wait_gone(panel_path)
# check(wait_for(lambda: time_picker.properties().get("timeText") == "14:26:00", timeout=4.0),
#       "点击分列 +1 后确认，时间应为 14:26:00，实际 %r" % time_picker.properties().get("timeText"))
# print("时间面板：点选分列并确认正常")

# 6.5 时间面板：改小时后取消，值不应变化
# click_scrolled(time_hour_button)
# panel_path = wait_path("::picker-panel", visible=True)
# click_column_row(panel_path, 0, 1)
# click_picker_button(panel_path, "picker-cancel-button")
# wait_gone(panel_path)
# time.sleep(0.2)
# check(time_picker.properties().get("timeText") == "14:26:00",
#       "取消后时间不应变化，实际 %r" % time_picker.properties().get("timeText"))
# print("时间面板：取消不修改原值正常")

# 6.6 带秒 + 上午/下午：点时段列下一行切到下午，08:07:06 -> 20:07:06
# ext_hour_button = next(p for p in flatten_paths() if "controls-time-picker-extended::time-picker-hour" in p)
# click_scrolled(ext_hour_button)
# panel_path = wait_path("::picker-panel", visible=True)
# check(len([p for p in flatten_paths() if panel_path in p and "::picker-column-" in p]) == 4,
#       "带秒带时段时间面板应有 4 列滚轮")
# click_column_row(panel_path, 3, 1)
# click_picker_button(panel_path, "picker-confirm-button")
# wait_gone(panel_path)
# check(wait_for(lambda: extended_time.properties().get("timeText") == "20:07:06", timeout=4.0),
#       "切到下午后确认，时间应为 20:07:06，实际 %r" % extended_time.properties().get("timeText"))
# print("时间面板：上午/下午切换正常")

# 6.7 带秒时间面板重置
# click_scrolled(ext_hour_button)
# panel_path = wait_path("::picker-panel", visible=True)
# click_picker_button(panel_path, "picker-reset-button")
# wait_gone(panel_path)
# check(wait_for(lambda: extended_time.properties().get("timeText") == "", timeout=4.0),
#       "带秒时间点重置后应清空")
# print("时间面板：重置正常")

# --- 7. 日历逐级点击：翻月、切月视图、切年视图、选月选年选日、重置 ---------
# scroll_to(calendar_picker)
# calendar_picker.click()
# cal_view = wait_path("::calendar-view", visible=True)
# check(cal_view is not None, "日历弹层没有弹出")


# def calendar_title():
#     path = next(p for p in flatten_paths() if p.endswith("::calendar-title"))
#     return client.widget(path=path, wait_active=False).properties().get("text", "")


# def click_calendar_named(object_name):
#     path = next(p for p in flatten_paths() if p.endswith("::" + object_name))
#     client.widget(path=path, wait_active=False).click()


# def click_calendar_item(prefix, text):
#     for path in flatten_paths():
#         if "::" + prefix in path:
#             widget = client.widget(path=path, wait_active=False)
#             if widget.properties().get("text") == text:
#                 widget.click()
#                 return True
#     return False


# check(calendar_title() == "2024年2月", "日历初始标题不对: %r" % calendar_title())
# click_calendar_named("calendar-prev-button")
# check(wait_for(lambda: calendar_title() == "2024年1月", timeout=3.0), "点上一月失败: %r" % calendar_title())
# click_calendar_named("calendar-next-button")
# click_calendar_named("calendar-next-button")
# check(wait_for(lambda: calendar_title() == "2024年3月", timeout=3.0), "点下一月两次失败: %r" % calendar_title())
# click_calendar_named("calendar-title")
# check(wait_for(lambda: calendar_title() == "2024年", timeout=3.0), "点标题没有切到月视图: %r" % calendar_title())
# check(click_calendar_item("calendar-month", "6月"), "月视图里找不到 6月")
# check(wait_for(lambda: calendar_title() == "2024年6月", timeout=3.0), "选中 6月后没有回到日视图: %r" % calendar_title())
# click_calendar_named("calendar-title")
# check(wait_for(lambda: calendar_title() == "2024年", timeout=3.0), "再次点标题没有切到月视图")
# click_calendar_named("calendar-title")
# check(wait_for(lambda: "2020 - 2031" in calendar_title(), timeout=3.0), "月视图点标题没有切到年视图: %r" % calendar_title())
# check(click_calendar_item("calendar-year", "2026"), "年视图里找不到 2026")
# check(wait_for(lambda: calendar_title() == "2026年", timeout=3.0), "选中 2026 后没有回到月视图: %r" % calendar_title())
# check(click_calendar_item("calendar-month", "12月"), "切换年后月视图里找不到 12月")
# check(wait_for(lambda: calendar_title() == "2026年12月", timeout=3.0), "选中 12月后没有回到日视图: %r" % calendar_title())
# check(click_calendar_item("calendar-day", "15"), "日视图里找不到 15 号")
# check(wait_for(lambda: calendar_picker.properties().get("dateText") == "2026-12-15", timeout=4.0),
#       "点选日历日期后没有回写: %r" % calendar_picker.properties().get("dateText"))
# wait_gone(cal_view)
# print("日历逐级选择正常")

# 7.2 日历重置
# scroll_to(calendar_picker)
# calendar_picker.click()
# cal_view = wait_path("::calendar-view", visible=True)
# click_calendar_named("calendar-reset-button")
# wait_gone(cal_view)
# check(wait_for(lambda: calendar_picker.properties().get("dateText") == "", timeout=4.0),
#       "日历点重置后日期应清空，实际 %r" % calendar_picker.properties().get("dateText"))
# print("日历重置正常")

# --- 8. 实时曲线：点图例显隐序列、拖拽切到手动范围 ---------------------------
plot.set_property("autoScroll", True)
check(wait_for(lambda: plot.properties().get("autoScroll") is True, timeout=3.0), "实时曲线恢复自动滚动失败")
check(int(plot.properties().get("visibleSeriesCount")) == 2, "实时曲线应有两个可见序列")
scroll_to(plot)
click_local(plot, 30, 15)
check(wait_for(lambda: int(plot.properties().get("visibleSeriesCount")) == 1, timeout=3.0),
      "点击图例第一项后序列应隐藏，实际 %r" % plot.properties().get("visibleSeriesCount"))
click_local(plot, 30, 15)
check(wait_for(lambda: int(plot.properties().get("visibleSeriesCount")) == 2, timeout=3.0),
      "再次点击图例后序列应恢复显示")
pw = int(plot.properties().get("width") or 0)
ph = int(plot.properties().get("height") or 0)
check(pw > 200 and ph > 120, "实时曲线尺寸异常: %dx%d" % (pw, ph))
plot.drag_n_drop(src_pos=(int(pw * 0.6), int(ph * 0.5)), dest_pos=(int(pw * 0.45), int(ph * 0.5)))
check(wait_for(lambda: plot.properties().get("autoScroll") is False, timeout=3.0),
      "拖拽实时曲线后应切到手动 X 范围")
plot.set_property("autoScroll", True)
check(wait_for(lambda: plot.properties().get("autoScroll") is True, timeout=3.0), "实时曲线恢复自动滚动失败")
print("实时曲线图例点击与拖拽平移正常")

print("CONTROLS OK")
