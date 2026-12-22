"""外壳探针：标题栏置顶与最小化恢复、侧栏固定/悬停抽屉。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)


def all_paths():
    return funq_common.flatten(client.widgets_list())


def has_suffix(suffix):
    return any(p.endswith(suffix) for p in all_paths())


def suffix_widget(suffix, wait_active=False):
    hit = next((p for p in all_paths() if p.endswith(suffix)), None)
    check(hit is not None, "找不到控件: %s" % suffix)
    return client.widget(path=hit, wait_active=wait_active)


def set_tab_position(target):
    # 标题栏布局按钮按 顶部 -> 左侧 -> 右侧 -> 顶部 循环，最多点两次就能切到任意位置
    for _ in range(3):
        if window.properties().get("tabPosition") == target:
            time.sleep(0.4)
            return
        before = window.properties().get("tabPosition")
        client.widget(alias="layout_button").click()
        check(wait_for(lambda: window.properties().get("tabPosition") != before, timeout=4.0),
              "布局按钮没有切换标签位置")
        time.sleep(0.4)
    check(window.properties().get("tabPosition") == target,
          "无法切到标签位置 %s" % target)


# 初始若在竖排标签布局，先切回顶部方便断言系统按钮；结束时还原
original_tab_pos = window.properties().get("tabPosition")
if original_tab_pos != "top":
    set_tab_position("top")

if bool(window.properties().get("fullScreen")):
    window.activate_focus()
    window.shortcut("F11")
    check(wait_for(lambda: not bool(window.properties().get("fullScreen")), timeout=4.0),
          "退出全屏失败")
if bool(window.properties().get("maximized")):
    suffix_widget("::max-button").click()
    check(wait_for(lambda: not bool(window.properties().get("maximized")), timeout=4.0),
          "还原普通窗口失败")
    time.sleep(0.4)

# --- 1. 标题栏置顶 -----------------------------------------------------------
pin = suffix_widget("::pin-button")
pin_orig = bool(pin.properties().get("checked"))
try:
    if pin_orig:
        pin.click()
        check(wait_for(lambda: not bool(pin.properties().get("checked"))
                       and window.properties().get("alwaysOnTop") is False, timeout=3.0),
              "取消置顶失败")
    pin.click()
    check(wait_for(lambda: bool(pin.properties().get("checked")), timeout=3.0),
          "点击置顶按钮后按钮未选中")
    check(wait_for(lambda: window.properties().get("alwaysOnTop") is True, timeout=3.0),
          "点击置顶按钮后窗口未置顶")
    pin.click()
    check(wait_for(lambda: not bool(pin.properties().get("checked"))
                   and window.properties().get("alwaysOnTop") is False, timeout=3.0),
          "再次点击置顶按钮后窗口未取消置顶")
finally:
    if bool(pin.properties().get("checked")) != pin_orig:
        pin.click()
        wait_for(lambda: bool(pin.properties().get("checked")) == pin_orig, timeout=3.0)
    time.sleep(0.25)
print("标题栏置顶正常")

# --- 2. 最小化按钮与恢复 -----------------------------------------------------
min_button = suffix_widget("::min-button")
min_button.click()
check(wait_for(lambda: window.properties().get("minimized") is True, timeout=4.0),
      "点击最小化按钮后窗口未最小化")
check(bool(window.call_slot("RestoreWindow", {})), "恢复窗口槽返回失败")
check(wait_for(lambda: window.properties().get("minimized") is False
               and window.properties().get("visible") is True, timeout=4.0),
      "恢复后窗口仍处于最小化")
time.sleep(0.4)
print("最小化与恢复正常")

# --- 3. 左侧标签：侧栏固定、收起、悬停展开 -----------------------------------
try:
    client.widget(alias="layout_button").click()
    check(wait_for(lambda: has_suffix("::tab-side-panel") and window.properties().get("tabPosition") == "left",
                   timeout=4.0),
          "切换到左侧标签失败")
    time.sleep(0.5)
    side = client.widget(alias="side_panel", wait_active=False)
    check(int(side.properties().get("x")) == 0, "左侧标签面板应贴左边")
    side_pin = client.widget(alias="side_pin_button")
    check(wait_for(lambda: bool(side_pin.properties().get("checked")), timeout=3.0),
          "侧栏默认应为固定展开状态")
    pinned_width = int(side.properties().get("width"))
    check(pinned_width >= 120, "侧栏固定宽度异常: %r" % pinned_width)
    check(window.properties().get("sidePanelDrawer") is False, "固定展开的侧栏不应是悬浮抽屉")

    side_pin.click()
    check(wait_for(lambda: not bool(side_pin.properties().get("checked")), timeout=3.0),
          "取消固定侧栏后按钮未取消选中")
    check(wait_for(lambda: int(side.properties().get("width")) <= 80, timeout=4.0),
          "取消固定侧栏后没有收成窄栏: %r" % side.properties().get("width"))
    rail_width = int(side.properties().get("width"))
    check(wait_for(lambda: window.properties().get("sidePanelDrawer") is False, timeout=3.0),
          "收起后的窄轨不应标记为悬浮抽屉")

    check(bool(window.call_slot("HoverSidePanel", True)), "悬停事件投递失败")
    check(wait_for(lambda: int(side.properties().get("width")) >= pinned_width - 4, timeout=4.0),
          "悬停窄栏后侧栏没有展开: %r" % side.properties().get("width"))
    check(wait_for(lambda: window.properties().get("sidePanelDrawer") is True, timeout=3.0),
          "悬停展开的侧栏应标记为悬浮抽屉（毛玻璃下需要不透明底）")
    check(bool(window.call_slot("HoverSidePanel", False)), "离开事件投递失败")
    check(wait_for(lambda: int(side.properties().get("width")) <= rail_width + 4, timeout=4.0),
          "离开后侧栏没有收回窄栏: %r" % side.properties().get("width"))
    check(wait_for(lambda: window.properties().get("sidePanelDrawer") is False, timeout=3.0),
          "离开收起后侧栏应退出悬浮抽屉状态")

    side_pin.click()
    check(wait_for(lambda: bool(side_pin.properties().get("checked")), timeout=3.0),
          "重新固定侧栏后按钮未选中")
    check(wait_for(lambda: int(side.properties().get("width")) >= pinned_width - 4, timeout=4.0),
          "重新固定侧栏后没有展开: %r" % side.properties().get("width"))
    check(wait_for(lambda: window.properties().get("sidePanelDrawer") is False, timeout=3.0),
          "重新固定后侧栏不应是悬浮抽屉")

    # 右侧竖排：标签面板贴中央区右边，固定宽度与悬停逻辑保持一致
    set_tab_position("right")
    side = client.widget(alias="side_panel", wait_active=False)
    check(int(side.properties().get("x")) > 0, "右侧标签面板应贴右边")
    check(int(side.properties().get("width")) >= pinned_width - 4,
          "右侧标签面板默认宽度异常: %r" % side.properties().get("width"))
    side_pin = client.widget(alias="side_pin_button")
    side_pin.click()
    check(wait_for(lambda: int(side.properties().get("width")) <= 80, timeout=4.0),
          "右侧侧栏取消固定后没有收成窄栏")
    check(bool(window.call_slot("HoverSidePanel", True)), "右侧侧栏悬停事件投递失败")
    check(wait_for(lambda: int(side.properties().get("width")) >= pinned_width - 4, timeout=4.0),
          "右侧侧栏悬停后没有展开")
    check(bool(window.call_slot("HoverSidePanel", False)), "右侧侧栏离开事件投递失败")
    check(wait_for(lambda: int(side.properties().get("width")) <= 80, timeout=4.0),
          "右侧侧栏离开后没有收回窄栏")
    side_pin.click()
    check(wait_for(lambda: bool(side_pin.properties().get("checked")), timeout=3.0),
          "右侧侧栏重新固定后按钮未选中")
finally:
    set_tab_position(original_tab_pos)
print("侧栏固定与悬停抽屉正常")

# --- 4. 顶层标签：鼠标中键关闭 ---------------------------------------------
# 中键点击的是标签条中心，先切到顶部横向布局，结束后再还原用户原来的位置
set_tab_position("top")
funq_common.ensure_page(client, "设置")
funq_common.ensure_page(client, "关于")
funq_common.ensure_page(client, "设置")
time.sleep(0.5)
tabs = funq_common.main_tabs(client)
texts = tabs.tab_texts()
bar_w = int(tabs.properties().get("width"))
bar_h = int(tabs.properties().get("height"))
center_x, center_y = bar_w // 2, bar_h // 2
center_index = -1
for i in range(len(texts)):
    rect = window.call_slot("TabRect", i)
    if (rect["x"] <= center_x <= rect["x"] + rect["width"]
            and rect["y"] <= center_y <= rect["y"] + rect["height"]):
        center_index = i
        break
check(center_index >= 0, "找不到标签条中心的标签")
closed_title = texts[center_index]
check(closed_title != "首页", "标签条中心不应是首页: %r" % (texts,))
tabs.click(btn="middle")
check(wait_for(lambda: closed_title not in funq_common.main_tabs(client).tab_texts(), timeout=4.0),
      "鼠标中键点击没有关闭标签: %r -> %r" % (texts, funq_common.main_tabs(client).tab_texts()))
set_tab_position(original_tab_pos)
print("顶层标签鼠标中键关闭正常")

print("SHELL OK")
