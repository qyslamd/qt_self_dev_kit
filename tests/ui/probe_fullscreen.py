"""全屏探针：F11 进入退出全屏，验证两种标签布局的标题栏显隐规则与状态恢复。

水平标签全屏：保留标题栏与标签条，只隐藏系统菜单入口和窗口按钮。
垂直标签全屏：隐藏整条标题栏，侧栏标签保持可见。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)

SYSTEM_CONTROLS = ("::title-icon", "::pin-button", "::min-button",
                   "::max-button", "::close-button")


def props():
    return window.properties()


def press_f11():
    window.activate_focus()
    window.shortcut("F11")


def wait_state(fullscreen, maximized):
    return wait_for(lambda: (props().get("fullScreen") == fullscreen
                             and props().get("maximized") == maximized), timeout=5.0)


def max_checked():
    paths = funq_common.flatten(client.widgets_list())
    hit = next((p for p in paths if p.endswith("::max-button")), None)
    if hit is None:
        return None
    return bool(client.widget(path=hit, wait_active=False).properties().get("checked"))


def suffix_visible(suffix):
    paths = funq_common.flatten(client.widgets_list())
    hit = next((p for p in paths if p.endswith(suffix)), None)
    if hit is None:
        return False
    return bool(client.widget(path=hit, wait_active=False).properties().get("visible"))


def expect_visible(suffix, visible, context):
    check(wait_for(lambda: suffix_visible(suffix) == visible, timeout=3.0),
          "%s：%s 可见性应为 %r" % (context, suffix, visible))


def check_system_controls(visible, context):
    for suffix in SYSTEM_CONTROLS:
        expect_visible(suffix, visible, context)


def normalize_window():
    if props().get("fullScreen"):
        press_f11()
        check(wait_state(False, props().get("maximized")), "退出全屏失败")
    if props().get("maximized"):
        button = client.widget(path=next(
            p for p in funq_common.flatten(client.widgets_list())
            if p.endswith("::max-button")))
        button.click()
        check(wait_state(False, False), "还原普通窗口失败")
    time.sleep(0.4)


def has_path(suffix):
    return any(p.endswith(suffix) for p in funq_common.flatten(client.widgets_list()))


def switch_tab(title):
    tabs = funq_common.main_tabs(client)
    check(tabs.properties().get("visible"), "全屏下标签条不可见，无法切页")
    tabs.set_current_tab(title)
    check(wait_for(lambda: funq_common.main_tabs(client).tab_texts()[
        funq_common.main_tabs(client).properties().get("currentIndex")] == title),
        "全屏下切到标签 %s 失败" % title)


funq_common.ensure_page(client, "设置")
time.sleep(0.4)
check(len(funq_common.main_tabs(client).tab_texts()) >= 2, "切页测试需要至少两个标签")
normalize_window()
# 上一轮探针若在垂直标签状态下中断，配置会把应用直接拉成垂直启动；
# 先自愈切回水平再断言初始布局（与收尾处的还原是同一套动作）
while has_path("::tab-side-panel"):
    before_pos = props().get("tabPosition")
    client.widget(alias="layout_button").click()
    check(wait_for(lambda: props().get("tabPosition") != before_pos), "启动时未能切换标签位置")
    time.sleep(0.4)
check(props().get("fullScreen") is False, "初始不应是全屏")
check(props().get("maximized") is False, "测试前应还原为普通窗口")
before = (props().get("x"), props().get("y"), props().get("width"), props().get("height"))

# A. 水平标签：普通窗口 F11 进入全屏，标题栏与标签条保留，只隐藏系统按钮
check(not has_path("::tab-side-panel"), "初始应为水平标签布局")
press_f11()
check(wait_state(True, False), "普通窗口按 F11 没有进入全屏：%r" % props())
expect_visible("::title-bar", True, "水平标签全屏")
expect_visible("::main-tabs", True, "水平标签全屏")
check_system_controls(False, "水平标签全屏")
check(max_checked() is False, "全屏时最大化按钮不应保持选中")
switch_tab("首页")
switch_tab("设置")
press_f11()
check(wait_state(False, False), "全屏按 F11 没有回到普通窗口：%r" % props())
expect_visible("::title-bar", True, "水平标签退出全屏")
expect_visible("::main-tabs", True, "水平标签退出全屏")
check_system_controls(True, "水平标签退出全屏")
time.sleep(0.4)
after = (props().get("x"), props().get("y"), props().get("width"), props().get("height"))
check(after == before, "退出全屏后普通窗口几何未恢复：%r -> %r" % (before, after))
print("水平标签：全屏保留标题栏与标签，隐藏系统按钮，切页正常")

# B. 最大化窗口 F11 进入全屏，退出后恢复最大化状态
max_button = client.widget(path=next(
    p for p in funq_common.flatten(client.widgets_list())
    if p.endswith("::max-button")))
max_button.click()
check(wait_state(False, True), "最大化按钮没有让窗口最大化：%r" % props())
time.sleep(0.5)
press_f11()
check(wait_state(True, False), "最大化窗口按 F11 没有进入全屏：%r" % props())
expect_visible("::title-bar", True, "最大化进入全屏")
expect_visible("::main-tabs", True, "最大化进入全屏")
check_system_controls(False, "最大化进入全屏")
press_f11()
check(wait_state(False, True), "全屏退出后没有恢复最大化：%r" % props())
expect_visible("::title-bar", True, "最大化退出全屏")
check_system_controls(True, "最大化退出全屏")
check(wait_for(lambda: max_checked() is True), "恢复最大化后最大化按钮未选中")
print("最大化窗口 F11 进入/退出全屏后保持最大化")

# C. 垂直标签：左右两侧都验证，全屏隐藏整条标题栏，侧栏标签保持可见并可切页
normalize_window()
for side_name, label in (("left", "左侧"), ("right", "右侧")):
    before_pos = props().get("tabPosition")
    client.widget(alias="layout_button").click()
    check(wait_for(lambda: has_path("::tab-side-panel")
                   and props().get("tabPosition") == side_name),
          "切换到%s垂直标签失败: %r -> %r" % (label, before_pos, props().get("tabPosition")))
    time.sleep(0.5)
    expect_visible("::title-bar", True, "%s垂直标签普通状态" % label)
    expect_visible("::tab-side-panel", True, "%s垂直标签普通状态" % label)
    expect_visible("::main-tabs", True, "%s垂直标签普通状态" % label)
    check_system_controls(True, "%s垂直标签普通状态" % label)
    press_f11()
    check(wait_state(True, False), "%s垂直标签按 F11 没有进入全屏：%r" % (label, props()))
    expect_visible("::title-bar", False, "%s垂直标签全屏" % label)
    expect_visible("::tab-side-panel", True, "%s垂直标签全屏" % label)
    expect_visible("::main-tabs", True, "%s垂直标签全屏" % label)
    check_system_controls(False, "%s垂直标签全屏" % label)
    switch_tab("首页")
    switch_tab("设置")
    press_f11()
    check(wait_state(False, False), "%s垂直标签全屏按 F11 没有退出：%r" % (label, props()))
    expect_visible("::title-bar", True, "%s垂直标签退出全屏" % label)
    expect_visible("::tab-side-panel", True, "%s垂直标签退出全屏" % label)
    expect_visible("::main-tabs", True, "%s垂直标签退出全屏" % label)
    check_system_controls(True, "%s垂直标签退出全屏" % label)
    print("%s垂直标签：全屏隐藏整条标题栏，侧栏标签可见且切页正常" % label)

# 收尾：切回水平标签并还原普通窗口
while has_path("::tab-side-panel"):
    before_pos = props().get("tabPosition")
    client.widget(alias="layout_button").click()
    check(wait_for(lambda: props().get("tabPosition") != before_pos), "还原水平标签布局失败")
    time.sleep(0.4)
check(has_path("::main-tabs") and not has_path("::tab-side-panel"), "还原水平标签布局失败")
normalize_window()
check(props().get("fullScreen") is False and props().get("maximized") is False,
      "收尾还原普通窗口失败：%r" % props())
print("FULLSCREEN OK")
