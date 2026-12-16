"""引导页探针：嵌在页面栈里的 TourHomePage 列出真实 UI 主题，点卡片后逐步推进。

每个主题的步骤目标都是当前项目的真实控件（标签条、工具箱、设置页、环形菜单），
进入步骤时切到对应页面再高亮；遮罩为实操模式（点遮罩不挡下层控件）。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "引导演示")
time.sleep(0.6)


def widget_text(path):
    try:
        return client.widget(path=path, wait_active=False).properties().get("text") or ""
    except Exception:
        return ""


def find_card(title):
    paths = funq_common.flatten(client.widgets_list())
    for path in paths:
        last = path.split("::")[-1]
        if not (last == "tourCard" or last.startswith("tourCard-")):
            continue
        title_path = path + "::tourCardTitle"
        if title_path in paths and widget_text(title_path) == title:
            return path
    return None


def find_bubble():
    paths = funq_common.flatten(client.widgets_list())
    for path in paths:
        if path.split("::")[-1] != "bubble_self":
            continue
        try:
            w = client.widget(path=path, wait_active=False, timeout=1.0)
        except Exception:
            continue
        if w.properties().get("visible"):
            return path
    return None


def current_tab():
    tabs = funq_common.main_tabs(client)
    return tabs.tab_texts()[tabs.properties().get("currentIndex")]


EXPECTED_TOPICS = {
    "窗口导航": ("首页", 3),
    "控件工具箱": ("控件工具箱", 3),
    "设置与主题": ("设置", 4),
    "环形菜单": ("环形菜单", 3),
}

paths = funq_common.flatten(client.widgets_list())
home_page = next((p for p in paths if p.endswith("::guide-page")), None)
if home_page is None:
    raise SystemExit("引导页没有嵌进页面栈")

for title, (expect_page, expect_steps) in EXPECTED_TOPICS.items():
    card = find_card(title)
    if card is None:
        raise SystemExit("引导主页缺少主题卡片: %s" % title)
    client.widget(path=card).click()
    time.sleep(0.8)

    overlay = client.widget(alias="tour_overlay", wait_active=False)
    if not overlay.properties().get("visible"):
        raise SystemExit("%s：点卡片后遮罩没有显示" % title)
    if overlay.properties().get("highlightCount") != 1:
        raise SystemExit("%s：第一步没有高亮到真实控件 count=%r"
                         % (title, overlay.properties().get("highlightCount")))
    if current_tab() != expect_page:
        raise SystemExit("%s：进入第一步后当前页应为 %s，实际 %s"
                         % (title, expect_page, current_tab()))

    bubble = find_bubble()
    if bubble is None:
        raise SystemExit("%s：找不到气泡" % title)
    title_path = bubble + "::bubble_title"
    text_path = bubble + "::bubble_text"
    if "(1/%d)" % expect_steps not in widget_text(title_path):
        raise SystemExit("%s：标题不对 %r" % (title, widget_text(title_path)))
    if not widget_text(text_path):
        raise SystemExit("%s：第一步气泡说明为空" % title)

    for step in range(2, expect_steps + 1):
        next_path = bubble + "::bubble_next"
        client.widget(path=next_path, wait_active=False).click()
        time.sleep(0.45)
        overlay = client.widget(alias="tour_overlay", wait_active=False)
        if not overlay.properties().get("visible"):
            raise SystemExit("%s：第 %d 步遮罩意外隐藏" % (title, step))
        if overlay.properties().get("highlightCount") != 1:
            raise SystemExit("%s：第 %d 步没有高亮到真实控件 count=%r"
                             % (title, step, overlay.properties().get("highlightCount")))
        if "(%d/%d)" % (step, expect_steps) not in widget_text(title_path):
            raise SystemExit("%s：第 %d 步标题不对 %r" % (title, step, widget_text(title_path)))

    # 最后一步再点「完成！」结束，遮罩隐藏；引导页仍在栈里，返回后卡片还在
    client.widget(path=bubble + "::bubble_next", wait_active=False).click()
    time.sleep(0.5)
    if client.widget(alias="tour_overlay", wait_active=False).properties().get("visible"):
        raise SystemExit("%s：结束后遮罩仍然可见" % title)

    funq_common.ensure_page(client, "引导演示")
    time.sleep(0.4)
    if find_card(title) is None:
        raise SystemExit("%s：结束引导后引导主页卡片丢失" % title)

# 自动演示：勾选后进入实操主题，倒计时应可见并自动推进到下一步
funq_common.ensure_page(client, "引导演示")
time.sleep(0.5)
paths = funq_common.flatten(client.widgets_list())
auto_path = next(p for p in paths if p.endswith("tourHomePanel::tourAutoCheck"))
auto_check = client.widget(path=auto_path)
auto_check.click()
time.sleep(0.2)
if not auto_check.properties().get("checked"):
    raise SystemExit("自动演示复选框没有勾上")
card = find_card("控件工具箱")
if card is None:
    raise SystemExit("自动演示：找不到控件工具箱卡片")
client.widget(path=card).click()
time.sleep(0.8)
bubble = find_bubble()
if bubble is None:
    raise SystemExit("自动演示：找不到气泡")
countdown = client.widget(path=bubble + "::bubble_countdown")
if not countdown.properties().get("visible"):
    raise SystemExit("自动演示：倒计时没有显示")
title = client.widget(path=bubble + "::bubble_title")
deadline = time.time() + 7.0
advanced = False
while time.time() < deadline:
    if "(2/3)" in (title.properties().get("text") or ""):
        advanced = True
        break
    time.sleep(0.2)
if not advanced:
    raise SystemExit("自动演示没有自动推进，标题=%r" % title.properties().get("text"))
client.widget(path=bubble + "::bubble_skip", wait_active=False).click()
time.sleep(0.4)
funq_common.ensure_page(client, "引导演示")
time.sleep(0.4)
paths = funq_common.flatten(client.widgets_list())
auto_check = client.widget(path=next(p for p in paths if p.endswith("tourHomePanel::tourAutoCheck")))
if auto_check.properties().get("checked"):
    auto_check.click()
    time.sleep(0.2)
print("自动演示：倒计时与自动推进正常")

# 全部演示：嵌入引导页点「全部演示」后不应被隐藏，跳过演示再切回仍可见
funq_common.ensure_page(client, "引导演示")
time.sleep(0.4)
paths = funq_common.flatten(client.widgets_list())
auto_check = client.widget(path=next(p for p in paths if p.endswith("tourHomePanel::tourAutoCheck")))
if not auto_check.properties().get("checked"):
    auto_check.click()
    time.sleep(0.2)
client.widget(path=next(p for p in paths if p.endswith("tourAllBtn"))).click()
time.sleep(0.8)
overlay = client.widget(alias="tour_overlay", wait_active=False)
if not overlay.properties().get("visible"):
    raise SystemExit("全部演示：点按钮后遮罩没有显示")
bubble = find_bubble()
if bubble is None:
    raise SystemExit("全部演示：找不到气泡")
client.widget(path=bubble + "::bubble_skip", wait_active=False).click()
time.sleep(0.5)
funq_common.ensure_page(client, "引导演示")
time.sleep(0.5)
paths = funq_common.flatten(client.widgets_list())
guide_path = next((p for p in paths if p.endswith("::guide-page")), None)
if guide_path is None or not client.widget(path=guide_path, wait_active=False).properties().get("visible"):
    raise SystemExit("全部演示结束后切回引导演示页，页面被隐藏")
panel_path = next((p for p in paths if p.endswith("::tourHomePanel")), None)
if panel_path is None or not client.widget(path=panel_path, wait_active=False).properties().get("visible"):
    raise SystemExit("全部演示结束后切回引导演示页，引导面板不可见")
print("全部演示：嵌入引导页保持可见")

print("GUIDE OK")
