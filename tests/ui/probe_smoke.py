"""冒烟探针：连上内嵌 funq 服务端，检查标签条（位置由配置决定），切到「设置」页。

走 funq 的 QTest 模拟，不动真实鼠标/前台窗口，可以和人同时用电脑。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


def wait_stable(timeout=6.0):
    """等布局重建收尾：旧中央区要等 deleteLater 才消失，这期间 funq 会给
    新的加上 -1 后缀，路径名不稳定。"""
    deadline = time.time() + timeout
    paths = funq_common.flatten(client.widgets_list())
    while time.time() < deadline:
        paths = funq_common.flatten(client.widgets_list())
        if not any("central-area-" in p for p in paths):
            return paths
        time.sleep(0.15)
    return paths


def find_path(paths, name):
    for path in paths:
        if path.endswith(name):
            return path
    raise SystemExit("缺少控件: %s" % name)


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)
paths = funq_common.flatten(client.widgets_list())
print("控件路径 %d 个：" % len(paths))

# 页面是按需创建的：先把清单里的页面都从首页卡片打开，后续断言才有一致的标签序列
for title in funq_common.PAGE_ORDER:
    funq_common.ensure_page(client, title)
tabs = funq_common.main_tabs(client)
texts = tabs.tab_texts()
print("标签: %s" % texts)
if texts[-2:] != ["关于", "设置"]:
    raise SystemExit("最后两页必须是 关于/设置，实际: %s" % texts)

stack = client.widget(alias="content_stack")

tabs.set_current_tab("设置")
settings_index = len(texts) - 1
if stack.properties().get("currentIndex") != settings_index:
    raise SystemExit("切到设置失败")
print("已切到设置页（currentIndex=%s）" % settings_index)

paths_after = funq_common.flatten(client.widgets_list())
# 主题色在系统主题下置灰（settings_page 的 accent_combo_ 只在手动主题可用）
client.widget(alias="settings_theme", wait_active=False)
for alias in ("settings_accent", "settings_tab_position"):
    client.widget(alias=alias, wait_active=False)
# funq 开关在有 QSDK_FUNQ 环境变量时会被置灰（环境变量优先），不能用默认的
# "等到 enabled" 去找它；它在「调试」分类，先切过去再切回外观，后面用例都在外观页
client.widget(alias="settings_nav_debug").click()
time.sleep(0.3)
client.widget(alias="settings_funq_enabled", wait_active=False)
client.widget(alias="settings_nav_appearance").click()
time.sleep(0.3)

# 标签位置 / 标题栏布局按钮这一段会写真实配置（即时生效并落盘），
# 统一包在 preserved_combo 里：途中断言失败或 Ctrl+C 也会把 tab_position 还原
with funq_common.preserved_combo(client, "settings_tab_position") as original_pos:
    # 标签位置即时生效：顶部 / 左侧 / 右侧循环切换，中央区重建、侧栏底板出现或消失
    position_names = {0: "top", 1: "left", 2: "right"}
    position_labels = {"top": "顶部", "left": "左侧", "right": "右侧"}
    position = client.widget(alias="settings_tab_position")
    for index in (1, 2, 0):
        position.set_property("currentIndex", index)
        paths_pos = wait_stable()
        expected_pos = position_names[index]
        if window.properties().get("tabPosition") != expected_pos:
            raise SystemExit("标签位置没有即时生效: %r != %r"
                             % (window.properties().get("tabPosition"), expected_pos))
        has_side = any(path.endswith("tab-side-panel") for path in paths_pos)
        if has_side != (index != 0):
            raise SystemExit("标签位置 %s 的侧栏显隐不对" % expected_pos)
        tabs_now = client.widget(path=find_path(paths_pos, "main-tabs"))
        if not tabs_now.properties().get("visible"):
            raise SystemExit("切换位置后标签条不可见")
        print("标签位置即时生效：%s（无需重启）" % position_labels[expected_pos])

    # 还原标签位置
    position = client.widget(alias="settings_tab_position")
    position.set_property("currentIndex", original_pos)
    paths_after = wait_stable()
    tabs_back = client.widget(path=find_path(paths_after, "main-tabs"))
    if not tabs_back.properties().get("visible"):
        raise SystemExit("切回原位置后标签条不可见")

    # 标题栏布局图标：顶部 / 左侧 / 右侧三个图标直接切换；竖排时再验证侧栏收起/展开
    before_pos = window.properties().get("tabPosition")
    before_index = funq_common.TAB_POSITION_INDEX[before_pos]
    target_index = (before_index + 1) % 3
    funq_common.click_segmented(client, "layout_button", target_index)
    paths_btn = wait_stable()
    after_pos = window.properties().get("tabPosition")
    expected_next = funq_common.TAB_POSITION_NAMES[target_index]
    if after_pos != expected_next:
        raise SystemExit("标题栏布局图标没有切到目标位置: %r -> %r" % (before_pos, after_pos))
    settings_position = client.widget(alias="settings_tab_position", wait_active=False)
    check(wait_for(lambda: int(settings_position.properties().get("currentIndex")) == target_index, timeout=3.0),
          "标题栏切换标签位置后设置页没有同步")
    vertical_after = after_pos in ("left", "right")
    if vertical_after:
        pin = client.widget(alias="side_pin_button", wait_active=False)
        pin.click()
        time.sleep(0.6)
        if client.widget(alias="side_panel").properties().get("width") > 100:
            raise SystemExit("侧栏固定按钮没有收起侧栏")
        client.widget(alias="side_pin_button", wait_active=False).click()
        time.sleep(0.6)
        if client.widget(alias="side_panel").properties().get("width") < 100:
            raise SystemExit("侧栏固定按钮没有展开侧栏")
    elif any(path.endswith("side-pin-button") for path in paths_btn):
        raise SystemExit("顶部模式不应有侧栏固定按钮")

    # 显式切回原位置并等重建结束，后面的拖动标签断言看到稳定的标签条
    position = client.widget(alias="settings_tab_position")
    position.set_property("currentIndex", original_pos)
    wait_stable()
    layout_switch = client.widget(alias="layout_button", wait_active=False)
    check(wait_for(lambda: int(layout_switch.properties().get("currentIndex")) == original_pos, timeout=3.0),
          "设置页切换标签位置后标题栏图标没有同步")
    time.sleep(0.3)
    print("标题栏图标：布局切换、同步与侧栏收起/展开正常")

# 主题三态即时生效：系统 / 亮色 / 暗色，点分段就切换，不弹重启提示条。
# 这一段会改用户配置，失败也要还原，所以放 try/finally
theme = client.widget(alias="settings_theme", wait_active=False)
theme_before = int(theme.properties().get("currentIndex"))


def click_theme_segment(index):
    w = client.widget(alias="settings_theme", wait_active=False)
    pr = w.properties()
    width, height = pr.get("width"), pr.get("height")
    x = int(width * (index + 0.5) / 3)
    y = height // 2
    w.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
    time.sleep(0.5)


try:
    if not theme.properties().get("enabled"):
        raise SystemExit("主题三态控件应当可用")
    accent = client.widget(alias="settings_accent", wait_active=False)
    click_theme_segment(0)
    if int(theme.properties().get("currentIndex")) != 0:
        raise SystemExit("点「系统」后 currentIndex=%r，期望 0" % theme.properties().get("currentIndex"))
    if accent.properties().get("enabled"):
        raise SystemExit("系统主题下主题色应当禁用")
    first = 2 if theme_before != 2 else 1
    click_theme_segment(first)
    if int(theme.properties().get("currentIndex")) != first:
        raise SystemExit("点主题分段后 currentIndex=%r，期望 %d"
                         % (theme.properties().get("currentIndex"), first))
    if not accent.properties().get("enabled"):
        raise SystemExit("手动主题下主题色应当可用")
    # 重启提示条本身会按需创建：没创建就是不弹，别用 alias 去查（查不到会抛错）
    paths_after = funq_common.flatten(client.widgets_list())
    if any(path.endswith("restartHintBar") for path in paths_after):
        raise SystemExit("主题改动不该弹重启提示条")
    print("主题三态即时生效，未弹重启提示条")
finally:
    theme.set_property("currentIndex", theme_before)
    time.sleep(0.4)

# 标签可拖动：顺序变了，页面要跟着索引走
paths_now = funq_common.flatten(client.widgets_list())
tabs = client.widget(path=find_path(paths_now, "main-tabs"))
texts = tabs.tab_texts()
at_left = any(path.endswith("tab-side-panel") for path in paths_now)
if at_left:
    moves = [((95, 22), (95, 110)), ((95, 34), (95, 122)), ((95, 46), (95, 134))]
else:
    moves = [((48, 18), (240, 18)), ((60, 18), (260, 18)), ((80, 18), (280, 18))]
moved = texts
for src, dst in moves:
    client.drag_n_drop(tabs, src, tabs, dst)
    time.sleep(0.6)
    moved = tabs.tab_texts()
    if moved != texts:
        break
if moved == texts:
    raise SystemExit("拖动标签没有改变顺序")
print("标签顺序已变化: %s -> %s" % (texts, moved))

# 页面跟随新索引：选中「关于」，对应页面应当可见
tabs.set_current_tab("关于")
time.sleep(0.3)
paths_dragged = funq_common.flatten(client.widgets_list())
about = client.widget(alias="about_page")
if not about.properties().get("visible"):
    raise SystemExit("标签顺序变化后页面没有跟上")
print("页面已跟随新索引")

# 关于页顶部的自绘字标：文案可读，说明场景按文案建好了
banner = client.widget(alias="about_banner")
text = banner.properties().get("text")
if text != "QWIDGET":
    raise SystemExit("关于页字标文案不对: %s" % text)
print("关于页字标: %s" % text)

# 关闭与重开：叉掉「关于」，标签里就不该再有它；再点首页卡片能开回来
funq_common.close_page(client, "about-page")
time.sleep(0.5)
texts_closed = funq_common.main_tabs(client).tab_texts()
if "关于" in texts_closed:
    raise SystemExit("关闭后标签里还有「关于」: %s" % texts_closed)
print("关闭「关于」成功，剩余标签: %s" % texts_closed)

funq_common.ensure_page(client, "关于")
texts_reopened = funq_common.main_tabs(client).tab_texts()
if "关于" not in texts_reopened:
    raise SystemExit("重新打开「关于」失败: %s" % texts_reopened)
print("重新打开「关于」成功")

# 回归：关掉一页后，后面标签的叉要按新下标重挂。
# 旧实现不刷新按钮：被删页的叉还留在原位（正好压在下一个标签上），真实鼠标
# 点它只会再次提交那页，剩下的页就关不掉了；同时最后那页的叉因下标越界被隐藏
def close_button_visible(paths, page_name):
    hits = [p for p in paths
            if p.endswith("tab-close-" + page_name)
            or p.endswith("tab-close-" + page_name + "-scroll")]
    if not hits:
        return False
    return bool(client.widget(path=hits[0], wait_active=False).properties().get("visible"))


# 让「关于」「设置」成为最后两个标签，且「关于」在前——关掉中间那页才会暴露问题
funq_common.close_page(client, "about-page")
time.sleep(0.4)
funq_common.close_page(client, "settings-page")
time.sleep(0.4)
funq_common.ensure_page(client, "关于")
funq_common.ensure_page(client, "设置")
funq_common.close_page(client, "about-page")
time.sleep(0.5)
paths_after_close = funq_common.flatten(client.widgets_list())
if close_button_visible(paths_after_close, "about-page"):
    raise SystemExit("关掉「关于」后它的叉还留在标签条上")
if not close_button_visible(paths_after_close, "settings-page"):
    raise SystemExit("关掉「关于」后「设置」的叉消失了")
print("关掉「关于」后，剩下的「设置」叉仍在")

funq_common.close_page(client, "settings-page")
time.sleep(0.5)
texts_final = funq_common.main_tabs(client).tab_texts()
if "关于" in texts_final or "设置" in texts_final:
    raise SystemExit("依次关闭两页后仍剩: %s" % texts_final)
print("依次关闭两页成功，剩余标签: %s" % texts_final)

# 页面接口：funq 直接调 OpenPage/RemovePage，不点卡片也不点叉。
# AddPage 要传 QWidget*，funq 只能用应用层的工厂入口 OpenPage(id 或标题)
window = client.widget(path="MainWindow", wait_active=False)
if not window.call_slot("OpenPage", "about"):
    raise SystemExit("OpenPage(about) 返回失败")
time.sleep(0.4)
if "关于" not in funq_common.main_tabs(client).tab_texts():
    raise SystemExit("OpenPage 后没有「关于」标签")
if not window.call_slot("RemovePage", "about-page-scroll"):
    raise SystemExit("按 objectName 关页返回失败")
time.sleep(0.4)
if "关于" in funq_common.main_tabs(client).tab_texts():
    raise SystemExit("按 objectName 关页后「关于」还在")
if not window.call_slot("OpenPage", "设置"):
    raise SystemExit("按标题 OpenPage 失败")
if not window.call_slot("RemovePage", "设置"):
    raise SystemExit("按标题关页失败")
time.sleep(0.4)
if "设置" in funq_common.main_tabs(client).tab_texts():
    raise SystemExit("按标题关页后「设置」还在")
if window.call_slot("RemovePage", "首页"):
    raise SystemExit("首页不该被关掉")
print("页面接口：按 id/标题开关页面正常")
print("SMOKE OK")
