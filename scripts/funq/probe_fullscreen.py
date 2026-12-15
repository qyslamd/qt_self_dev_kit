"""全屏探针：F11 进入退出全屏，并恢复进入前的最大化/普通状态。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)


def props():
    return window.properties()


def press_f11():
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


def check_fullscreen_chrome_hidden(context):
    for suffix in ("::title-bar", "::title-icon", "::pin-button",
                   "::min-button", "::max-button", "::close-button"):
        check(wait_for(lambda s=suffix: not suffix_visible(s), timeout=3.0),
              "%s：全屏时 %s 仍然可见" % (context, suffix))


def check_chrome_visible(context):
    for suffix in ("::title-bar", "::max-button", "::close-button"):
        check(wait_for(lambda s=suffix: suffix_visible(s), timeout=3.0),
              "%s：退出全屏后 %s 没有恢复可见" % (context, suffix))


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


normalize_window()
check(props().get("fullScreen") is False, "初始不应是全屏")
check(props().get("maximized") is False, "测试前应还原为普通窗口")
before = (props().get("x"), props().get("y"), props().get("width"), props().get("height"))

# A. 普通窗口 F11 进入全屏，再按 F11 回到普通窗口，位置和尺寸恢复
press_f11()
check(wait_state(True, False), "普通窗口按 F11 没有进入全屏：%r" % props())
check_fullscreen_chrome_hidden("普通窗口进入全屏")
check(max_checked() is False, "全屏时最大化按钮不应保持选中")
press_f11()
check(wait_state(False, False), "全屏按 F11 没有回到普通窗口：%r" % props())
check_chrome_visible("普通窗口退出全屏")
time.sleep(0.4)
after = (props().get("x"), props().get("y"), props().get("width"), props().get("height"))
check(after == before, "退出全屏后普通窗口几何未恢复：%r -> %r" % (before, after))
print("普通窗口 F11 进入/退出全屏正常，几何已恢复")

# B. 最大化窗口 F11 进入全屏，退出后恢复最大化状态
max_button = client.widget(path=next(
    p for p in funq_common.flatten(client.widgets_list())
    if p.endswith("::max-button")))
max_button.click()
check(wait_state(False, True), "最大化按钮没有让窗口最大化：%r" % props())
time.sleep(0.5)
press_f11()
check(wait_state(True, False), "最大化窗口按 F11 没有进入全屏：%r" % props())
check_fullscreen_chrome_hidden("最大化窗口进入全屏")
press_f11()
check(wait_state(False, True), "全屏退出后没有恢复最大化：%r" % props())
check_chrome_visible("最大化窗口退出全屏")
check(wait_for(lambda: max_checked() is True), "恢复最大化后最大化按钮未选中")
print("最大化窗口 F11 进入/退出全屏后保持最大化")

# 收尾：还原普通窗口，避免影响后续探针
normalize_window()
check(props().get("fullScreen") is False and props().get("maximized") is False,
      "收尾还原普通窗口失败：%r" % props())
print("FULLSCREEN OK")
