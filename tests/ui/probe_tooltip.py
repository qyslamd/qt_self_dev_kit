"""自绘提示气泡探针：真实 ToolTip 事件走拦截路径，关闭配置后回退 Qt 默认。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "设置")
client.widget(alias="settings_nav_appearance").click()
time.sleep(0.4)

switch = client.widget(alias="settings_custom_tooltip")
bubble = client.widget(alias="tooltip_bubble", wait_active=False)
orig = bool(switch.properties().get("checked"))
target = "settings-custom-tooltip"
target_tip = switch.properties().get("toolTip", "")
check(bool(target_tip), "目标控件没有设置 toolTip")


def set_switch(want):
    if bool(switch.properties().get("checked")) != want:
        switch.click()
    check(wait_for(lambda: bool(switch.properties().get("checked")) == want, timeout=3.0),
          "自绘提示开关没有变成 %r" % want)


try:
    set_switch(True)
    result = bubble.call_slot("TriggerFor", target)
    check(isinstance(result, dict) and result.get("visible") is True,
          "开启自绘提示后没有显示气泡: %r" % (result,))
    check(result.get("text") == target_tip, "气泡文案不对: %r != %r" % (result.get("text"), target_tip))
    props = bubble.properties()
    check(props.get("visible") is True, "气泡控件不可见")
    check(props.get("text") == target_tip, "气泡控件文案不对: %r" % props.get("text"))
    check(int(props.get("width") or 0) > 0 and int(props.get("height") or 0) > 0,
          "气泡尺寸异常: %rx%r" % (props.get("width"), props.get("height")))

    # 点击另一个控件会触发应用级过滤器的 MouseButtonPress 收起逻辑
    client.widget(alias="settings_nav_appearance").click()
    check(wait_for(lambda: not bool(bubble.properties().get("visible")), timeout=3.0),
          "点击后气泡没有收起")

    # 顶层标签 tooltip：QTabBar 的 tabToolTip 也走自绘气泡
    window = client.widget(alias="window", wait_active=False)
    tabs = funq_common.main_tabs(client)
    texts = tabs.tab_texts()
    center_x = int(tabs.properties().get("width")) // 2
    center_index = 0
    for i in range(len(texts)):
        rect = window.call_slot("TabRect", i)
        if rect["x"] <= center_x <= rect["x"] + rect["width"]:
            center_index = i
            break
    expected_tab_tip = texts[center_index]
    result = bubble.call_slot("TriggerFor", "main-tabs")
    check(isinstance(result, dict) and result.get("visible") is True,
          "顶层标签悬停没有显示气泡: %r" % (result,))
    check(result.get("text") == expected_tab_tip,
          "顶层标签气泡文案不对: %r != %r" % (result.get("text"), expected_tab_tip))
    print("顶层标签提示正常")

    # 长提示换行不省略：文本属性保持完整，气泡高度随行数增加
    single_height = int(props.get("height") or 0)
    long_tip = "关闭之后回退到系统默认的提示样式，适合展示较长的一段说明文字，不会再用省略号截断内容。"
    switch.set_property("toolTip", long_tip)
    try:
        result = bubble.call_slot("TriggerFor", target)
        check(result.get("text") == long_tip, "长提示文案被截断: %r" % (result.get("text"),))
        long_props = bubble.properties()
        check(int(long_props.get("height") or 0) > single_height,
              "长提示没有换行增高: %r <= %r" % (long_props.get("height"), single_height))
    finally:
        switch.set_property("toolTip", target_tip)
    print("长提示换行正常")

    set_switch(False)
    result = bubble.call_slot("TriggerFor", target)
    check(isinstance(result, dict) and result.get("visible") is False,
          "关闭自绘提示后仍显示了气泡: %r" % (result,))
    check(not bool(bubble.properties().get("visible")), "关闭后气泡仍然可见")
finally:
    set_switch(orig)
    time.sleep(0.25)

print("TOOLTIP OK")
