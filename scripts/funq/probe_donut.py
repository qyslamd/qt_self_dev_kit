"""环形菜单探针：全程用 UI 交互驱动页面控件，验证 DonutMenu 全部可设置属性与信号回显。

funq 的意图是像用户一样操作界面——点击、拖拽、按键——而不是直接给属性赋值。
本探针对菜单不调 set_property，全部经页面控件驱动，再读回菜单属性与状态栏回显断言：

  A. 滑块拖拽 ×3    → OuterRadius / HoleRatio / SliceOpacity（菜单值与滑块值同步）
  B. 按键输入 ×2    → CenterTitle / CenterSubtitle（Ctrl+A 全选后逐字键入）
  C. 中心点击       → CenterInvoked 回显
  D. 绕圈坐标点击   → 默认预设 SegmentInvoked 回显
  E. 点开预设下拉、点列表行 → Items 切片数回显 + 单片 label 回显
  F. 开关点击 ×3    → IsEditMode / AllowContextEdit / ReserveSubRing
  G. 色块点击 → 取色对话框键入 hex 与 alpha spin → OK，×9 → 9 个 *Brush 颜色

Items 是 QVector<DonutItem>，funq 的 QtJson 序列化不了自定义 metatype
（QMetaProperty::read 返回 invalid，读回恒 null），改经预设下拉驱动 Items，
用切片点击回显的 label（取自 Items）验证内容。
"""

import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

COLOR_PROPS = [
    "SliceBrush",
    "SliceBorderBrush",
    "CenterBrush",
    "AccentBrush",
    "OnAccentBrush",
    "Foreground",
    "SecondaryForeground",
    "DangerBrush",
    "SuccessBrush",
]

# 每个色块经取色对话框写入的目标色（RGB, alpha）；OK 后菜单里是 #AARRGGBB
# 对话框 hex 输入框只能输 6 位 RGB，alpha 得单独走 alpha spinbox
COLOR_TARGETS = [
    ("#3366CC", 0xFF),
    ("#CC3366", 0xFF),
    ("#66CC33", 0xFF),
    ("#CC9933", 0x80),
    ("#33CCCC", 0xFF),
    ("#9933CC", 0xFF),
    ("#3399FF", 0xFF),
    ("#FF6633", 0xFF),
    ("#669933", 0xFF),
]


def check(cond, msg):
    if not cond:
        raise SystemExit("FAIL: %s" % msg)


def wait_for(probe, timeout=4.0, step=0.1):
    """轮询 probe() 直到返回真值，超时返回 None。

    funq 的事件命令是投递式的，回显要等应用的事件循环消化完，统一靠它取齐。
    """
    deadline = time.time() + timeout
    while True:
        value = probe()
        if value:
            return value
        if time.time() >= deadline:
            return None
        time.sleep(step)


client = funq_common.connect()
funq_common.ensure_page(client, "环形菜单")
time.sleep(0.8)

menu = client.widget(alias="donut_menu")
status = client.widget(alias="donut_status")

_startup_paths = funq_common.flatten(client.widgets_list())
scroll_viewport = client.widget(
    path=next(p for p in _startup_paths if p.endswith("::donut-scroll::qt_scrollarea_viewport")),
    wait_active=False)
scroll_vbar = client.widget(
    path=next(p for p in _startup_paths if p.endswith("::donut-scroll::qt_scrollarea_vcontainer::QScrollBar")),
    wait_active=False)


def status_text():
    return status.properties().get("text") or ""


def global_rect(w):
    pr = w.properties()
    x, y = w.map_position_to(0, 0, None)
    return x, y, pr.get("width", 0), pr.get("height", 0)


def inside_viewport(w):
    tx, ty, tw, th = global_rect(w)
    vx, vy, vw, vh = global_rect(scroll_viewport)
    return (tx >= vx and tx + tw <= vx + vw
            and ty >= vy and ty + th <= vy + vh)


def scroll_into_view(w):
    """像用户那样拖面板右侧滚动条的滑块，把控件滚到视口中间再操作它。"""
    if inside_viewport(w):
        return
    bar_props = scroll_vbar.properties()
    value, minimum, maximum = bar_props.get("value"), bar_props.get("minimum"), bar_props.get("maximum")
    page, height, width = bar_props.get("pageStep"), bar_props.get("height"), bar_props.get("width")
    check(maximum > minimum, "面板内容不超过视口，但控件仍不可见")

    _, ty, _, th = global_rect(w)
    _, vy, _, vh = global_rect(scroll_viewport)
    content_top = ty - vy + value  # 换算成面板内容坐标，与当前滚动值无关
    desired = content_top + th // 2 - vh // 2
    desired = max(minimum, min(maximum, desired))
    if desired == value:
        check(wait_for(lambda: inside_viewport(w)), "滚动条已在目标位置但控件仍不可见")
        return

    # 与 app.qss 的 pageScroll 滚动条一致：垂直 margin 6px；滑块长度按
    # pageStep / (maximum + pageStep) 估算，把滑块中心从当前值拖到目标值
    margin = 6.0
    groove = height - 2 * margin
    handle = max(30.0, page / float(maximum + page) * groove)
    travel = groove - handle

    def handle_y(v):
        return margin + handle / 2.0 + (v - minimum) / float(maximum - minimum) * travel

    x = width // 2
    scroll_vbar.drag_n_drop(src_pos=(x, int(handle_y(value))), dest_pos=(x, int(handle_y(desired))))
    check(wait_for(lambda: inside_viewport(w)),
          "拖动滚动条后控件仍不可见：rect=%r" % (global_rect(w),))
    check(wait_for(lambda: scroll_vbar.properties().get("value") != value), "滚动条值未变化")


# --- A. 滑块拖拽：数值 3 项 -------------------------------------------------
print("A. 滑块拖拽")


def drag_slider(alias, prop, scale):
    w = client.widget(alias=alias)
    scroll_into_view(w)
    pr = w.properties()
    sw, sh = pr.get("width"), pr.get("height")
    before = menu.properties().get(prop)
    check(before is not None, "属性 %s 读不到初值" % prop)
    # press 落在滑轨 10% 处，拖到 90% 处松开
    w.drag_n_drop(src_pos=(sw // 10, sh // 2), dest_pos=(9 * sw // 10, sh // 2))

    def synced():
        m = menu.properties().get(prop)
        s = w.properties().get("value")
        # 页面接线：外半径直写滑块值，洞比例/不透明度按 kRatioScale=1000 折算
        return (m is not None and s is not None and abs(m - before) > 1e-9
                and abs(m - s / scale) < 1e-6)

    check(wait_for(synced), "%s 拖拽未生效或与滑块不同步：menu=%r slider=%r（原值 %r）"
          % (prop, menu.properties().get(prop), w.properties().get("value"), before))


drag_slider("donut_outer_slider", "OuterRadius", 1.0)
drag_slider("donut_hole_slider", "HoleRatio", 1000.0)
drag_slider("donut_opacity_slider", "SliceOpacity", 1000.0)
print("  OuterRadius / HoleRatio / SliceOpacity 均随拖拽写入")

# --- B. 按键输入：文本 2 项 -------------------------------------------------
print("B. 中心文案按键输入")
for alias, prop, text in (("donut_title_edit", "CenterTitle", "FUNQ"),
                          ("donut_subtitle_edit", "CenterSubtitle", "RING")):
    w = client.widget(alias=alias)
    scroll_into_view(w)
    # Ctrl+A 走 QKeySequence 真按键全选，再逐字键入覆盖原文
    client.send_command("shortcut", keysequence="Ctrl+A", oid=w.oid)
    w.keyclick(text)
    check(wait_for(lambda: menu.properties().get(prop) == text),
          "%s 键入 %r 未生效：menu=%r edit=%r"
          % (prop, text, menu.properties().get(prop), w.properties().get("text")))
    check(w.properties().get("text") == text,
          "%s 输入框文本 %r != %r" % (prop, w.properties().get("text"), text))
print("  CenterTitle / CenterSubtitle 键入回读一致")

# --- C. 中心点击 → CenterInvoked --------------------------------------------
print("C. 中心点击")
menu.click()  # 几何中心即中心洞
check(wait_for(lambda: "CenterInvoked" in status_text()),
      "中心点击未回显 CenterInvoked：%r" % status_text())
print("  status: %s" % status_text())


def sweep(want):
    """绕圈 30° 步进坐标点击环带中线，返回首个命中的回显文案。

    半径、圆心每轮都按菜单当前几何重算：拖过外半径/洞比例、预留子环改过
    widget 边长之后，静态坐标就不可靠了。
    """
    p = menu.properties()
    cx, cy = p.get("width") // 2, p.get("height") // 2
    r_out = p.get("OuterRadius", 150.0)
    r_in = r_out * p.get("HoleRatio", 0.42)
    radius = int((r_out + r_in) / 2)
    for deg in range(0, 360, 30):
        x = cx + int(radius * math.cos(math.radians(deg)))
        y = cy + int(radius * math.sin(math.radians(deg)))
        # 同点拖 = press+release 坐标点击
        menu.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
        time.sleep(0.2)
        text = status_text()
        if "SegmentInvoked" in text and want in text:
            return text
    return None


# --- D. 默认预设绕圈点击（初始 currentIndex=0，5 顶层含分组） ---------------
print("D. 默认预设绕圈点击")
text = sweep("SegmentInvoked")
check(text is not None,
      "默认预设绕圈点击未回显 SegmentInvoked，最后 status=%r" % status_text())
print("  默认预设: %s" % text)

# --- E. 预设下拉点选「1 项」+ 单片绕圈点击 ----------------------------------
# Items 无法 funq 往返（见文件头），改经预设下拉驱动，用切片 label 验证内容
print("E. 预设下拉选「1 项」")


def select_preset(row):
    """点开预设下拉并点选指定行；弹层布局未定型时 click_item 可能点错行，重试兜底。"""
    combo = client.widget(alias="donut_preset_combo")
    scroll_into_view(combo)
    for _ in range(3):
        combo.click()  # 点开下拉，列表是挂在 combo 下的独立容器
        view_path = wait_for(lambda: next(
            (p for p in funq_common.flatten(client.widgets_list())
             if p == combo.path + "::QComboBoxPrivateContainer::QComboBoxListView"), None))
        check(view_path, "预设下拉未打开")
        view = client.widget(path=view_path, wait_active=False, timeout=3.0)
        check(wait_for(lambda: view.properties().get("visible")), "下拉列表未显示")
        # 等几何连续两次一致、再静置一小会，让 click_item 的 visualRect 算准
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
    check(False, "点选预设第 %d 行失败：currentIndex=%r status=%r"
          % (row, combo.properties().get("currentIndex"), status_text()))


select_preset(2)  # 「1 项」预设
check(wait_for(lambda: "1 个切片" in status_text()),
      "预设切换未回显切片数：%r" % status_text())
text = sweep("合并 PDF")
check(text is not None,
      "1 片预设绕圈点击未回显「合并 PDF」，最后 status=%r" % status_text())
print("  1 片预设: %s" % text)

# --- F. 开关点击：布尔 3 项 -------------------------------------------------
print("F. 交互开关点击")
edit_switch = client.widget(alias="donut_edit_switch")
scroll_into_view(edit_switch)
check(menu.properties().get("IsEditMode") == False, "初始 IsEditMode 应为 False")
edit_switch.click()
check(wait_for(lambda: menu.properties().get("IsEditMode") == True),
      "点击后 IsEditMode 未开启")
check(edit_switch.properties().get("checked") == True, "开关 checked 未同步")
edit_switch.click()
check(wait_for(lambda: menu.properties().get("IsEditMode") == False),
      "再点 IsEditMode 未关闭")

ctx_switch = client.widget(alias="donut_context_switch")
scroll_into_view(ctx_switch)
check(menu.properties().get("AllowContextEdit") == True,
      "初始 AllowContextEdit 应为 True")
ctx_switch.click()
check(wait_for(lambda: menu.properties().get("AllowContextEdit") == False),
      "点击后 AllowContextEdit 未关闭")

sub_switch = client.widget(alias="donut_subring_switch")
scroll_into_view(sub_switch)
check(menu.properties().get("ReserveSubRing") == False,
      "初始 ReserveSubRing 应为 False")
sub_switch.click()
check(wait_for(lambda: menu.properties().get("ReserveSubRing") == True),
      "点击后 ReserveSubRing 未开启")
check(sub_switch.properties().get("checked") == True, "开关 checked 未同步")
print("  IsEditMode 开→关、AllowContextEdit 开→关、ReserveSubRing 关→开")

# --- G. 配色：色块 → 取色对话框键入 hex → OK -------------------------------
print("G. 配色取色对话框")


def color_dialog():
    return next((p for p in funq_common.flatten(client.widgets_list())
                 if p.split("::")[-1] == "QColorDialog"), None)


color_paths = sorted(
    (p for p in funq_common.flatten(client.widgets_list())
     if p.split("::")[-1].startswith("donut-color-")),
    key=lambda p: int(p.split("::")[-1].rsplit("-", 1)[1]))
check(len(color_paths) == len(COLOR_PROPS),
      "色块数量 %d != %d" % (len(color_paths), len(COLOR_PROPS)))

for prop, (rgb, alpha), path in zip(COLOR_PROPS, COLOR_TARGETS, color_paths):
    btn = client.widget(path=path)
    scroll_into_view(btn)
    bpr = btn.properties()
    bw, bh = bpr.get("width", 126), bpr.get("height", 24)
    btn.drag_n_drop(src_pos=(bw // 2, bh // 2), dest_pos=(bw // 2, bh // 2))
    dlg = wait_for(color_dialog)
    check(dlg, "%s：取色对话框未打开" % prop)

    hexedit = client.widget(path=dlg + "::QColorShower::QLineEdit")
    client.send_command("shortcut", keysequence="Ctrl+A", oid=hexedit.oid)
    hexedit.keyclick(rgb)
    check(wait_for(lambda: hexedit.properties().get("text") == rgb),
          "%s：hex 未键入 %s，框内 %r"
          % (prop, rgb, hexedit.properties().get("text")))

    # hex 框只收 6 位 RGB，alpha 由 QColorShower 最后一个 spinbox（H/S/V/R/G/B/A
    # 里的 A）单独驱动；直接键入 8 位 hex 会被输入框截断
    spin_paths = []
    for p in funq_common.flatten(client.widgets_list()):
        if (p.startswith(dlg + "::QColorShower::QSpinBox")
                and not p.endswith("qt_spinbox_lineedit") and p not in spin_paths):
            spin_paths.append(p)
    check(len(spin_paths) == 7, "%s：alpha spinbox 数量异常 %r" % (prop, spin_paths))
    alpha_spin = client.widget(path=spin_paths[-1], wait_active=False)
    alpha_edit = client.widget(path=spin_paths[-1] + "::qt_spinbox_lineedit")
    client.send_command("shortcut", keysequence="Ctrl+A", oid=alpha_edit.oid)
    alpha_edit.keyclick(str(alpha))
    check(wait_for(lambda: alpha_spin.properties().get("value") == alpha),
          "%s：alpha spin 未设成 %d，当前 %r"
          % (prop, alpha, alpha_spin.properties().get("value")))

    ok = client.widget(path=dlg + "::QDialogButtonBox::QPushButton")
    opr = ok.properties()
    check(opr.get("text") == "OK", "%s：首选按钮不是 OK 而是 %r"
          % (prop, opr.get("text")))
    ow, oh = opr.get("width", 80), opr.get("height", 24)
    ok.drag_n_drop(src_pos=(ow // 2, oh // 2), dest_pos=(ow // 2, oh // 2))

    def accepted():
        back = menu.properties().get(prop)
        return back is not None and back.lower() == rgb.lower()

    check(wait_for(accepted), "%s：OK 后颜色未写入，读回 %r"
          % (prop, menu.properties().get(prop)))
    check(wait_for(lambda: color_dialog() is None),
          "%s：取色对话框未关闭" % prop)
    argb = "#%02X%s" % (alpha, rgb[1:].upper())
    check("%s = %s" % (prop, argb) in status_text(),
          "%s：状态回显 %r" % (prop, status_text()))
    check(btn.properties().get("text") == argb,
          "%s：色块文本 %r != %r" % (prop, btn.properties().get("text"), argb))
print("  9 个颜色（含非 FF alpha）全部经取色对话框写入并回显")

print("DONUT OK")
