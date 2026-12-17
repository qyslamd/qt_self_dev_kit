"""与具体页面无关的控件操作辅助。"""

import time

from .session import check, wait_for


def global_rect(widget):
    pr = widget.properties()
    x, y = widget.map_position_to(0, 0, None)
    return x, y, pr.get("width", 0), pr.get("height", 0)


def scroll_into_view(widget, scrollbar, viewport, margin=6.0, min_handle=30.0):
    """拖滚动条滑块把目标控件滚到视口中间。

    滚动条垂直方向 margin 与 app QSS 的 QScrollBar margin 保持一致；默认 6px。
    目标已完整落在视口内时不做动作。
    """
    def inside():
        tx, ty, tw, th = global_rect(widget)
        vx, vy, vw, vh = global_rect(viewport)
        return (tx >= vx and tx + tw <= vx + vw
                and ty >= vy and ty + th <= vy + vh)

    if inside():
        return
    bar_props = scrollbar.properties()
    value = bar_props.get("value")
    minimum = bar_props.get("minimum")
    maximum = bar_props.get("maximum")
    page = bar_props.get("pageStep")
    height = bar_props.get("height")
    width = bar_props.get("width")
    check(maximum > minimum, "内容不超过视口，但控件仍不可见")

    _, ty, _, th = global_rect(widget)
    _, vy, _, vh = global_rect(viewport)
    content_top = ty - vy + value
    desired = max(minimum, min(maximum, content_top + th // 2 - vh // 2))
    if desired != value:
        groove = height - 2 * margin
        handle = max(min_handle, page / float(maximum + page) * groove)
        travel = groove - handle

        def handle_y(v):
            return margin + handle / 2.0 + (v - minimum) / float(maximum - minimum) * travel

        x = width // 2
        scrollbar.drag_n_drop(src_pos=(x, int(handle_y(value))), dest_pos=(x, int(handle_y(desired))))
        # 不同平台/样式下滑块几何可能和 QSS margin 算出的位置有偏差，拖拽没滚到位时
        # 兜底直接写滚动值；滚动只是把目标控件带进视口，被测交互仍由真实控件驱动
        if not wait_for(inside, timeout=1.0):
            scrollbar.set_property("value", desired)
    check(wait_for(inside), "滚动条操作后控件仍不可见：rect=%r" % (global_rect(widget),))


def select_combo_row(client, combo, row, retries=3):
    """点开 QComboBox 下拉并点选指定行；弹层布局未定型时重试兜底。"""
    from .session import flatten

    for _ in range(retries):
        combo.click()
        view_path = wait_for(lambda: next(
            (p for p in flatten(client.widgets_list())
             if p == combo.path + "::QComboBoxPrivateContainer::QComboBoxListView"), None))
        check(view_path, "下拉列表未打开")
        view = client.widget(path=view_path, wait_active=False, timeout=3.0)
        check(wait_for(lambda: view.properties().get("visible")), "下拉列表未显示")
        prev = None
        for _ in range(30):
            pr = view.properties()
            geo = (pr.get("x"), pr.get("y"), pr.get("width"), pr.get("height"))
            if geo == prev and pr.get("visible"):
                break
            prev = geo
            time.sleep(0.1)
        time.sleep(0.3)
        entries = view.model().items().items
        target = next((e for e in entries if e.row == row), None)
        check(target is not None, "下拉列表没有第 %d 行：%r" % (row, [e.row for e in entries]))
        view.click_item(target)
        if wait_for(lambda: combo.properties().get("currentIndex") == row, timeout=1.5):
            return
        time.sleep(0.2)
    check(False, "点选下拉第 %d 行失败：currentIndex=%r" % (row, combo.properties().get("currentIndex")))
