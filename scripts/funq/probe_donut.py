"""环形菜单探针：funq 驱动 DonutMenu，覆盖全部可设置属性与信号回显。

属性覆盖 18 个 Q_PROPERTY：数值 3（OuterRadius / HoleRatio / SliceOpacity）、
文本 2（CenterTitle / CenterSubtitle）、布尔 3（IsEditMode / AllowContextEdit /
ReserveSubRing）、颜色 9（*Brush 系）走写读往返；Items 是 QVector<DonutItem>，
funq 的 QtJson 序列化不了自定义 metatype（读回恒 null），改经页面预设下拉
驱动，用切片点击回显的 label（取自 Items）验证内容。
交互：中心点击回显 CenterInvoked，外环绕圈坐标点击回显 SegmentInvoked。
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


def check(cond, msg):
    if not cond:
        raise SystemExit("FAIL: %s" % msg)


client = funq_common.connect()
funq_common.ensure_page(client, "环形菜单")
time.sleep(0.8)

menu = client.widget(alias="donut_menu")
status = client.widget(alias="donut_status")


def status_text():
    return status.properties().get("text") or ""


def roundtrip(name, value):
    menu.set_property(name, value)
    back = menu.properties().get(name)
    check(back == value, "属性 %s 写 %r 读回 %r" % (name, value, back))


# --- A. 属性往返：数值 / 文本 / 布尔 / 颜色 --------------------------------
print("A. 属性往返")
roundtrip("OuterRadius", 180.0)
roundtrip("HoleRatio", 0.35)
roundtrip("SliceOpacity", 0.75)
roundtrip("CenterTitle", "FUNQ")
roundtrip("CenterSubtitle", "probe")
roundtrip("AllowContextEdit", True)
roundtrip("ReserveSubRing", True)
roundtrip("IsEditMode", True)
roundtrip("IsEditMode", False)  # 必须还原：编辑模式会吞掉切片点击
for prop in COLOR_PROPS:
    menu.set_property(prop, "#3366cc")
    back = menu.properties().get(prop)
    # QtJson 序列化 QColor 可能带 alpha 前缀（#ff3366cc），两种格式都收
    check(back is not None and back.lower() in ("#3366cc", "#ff3366cc"),
          "颜色属性 %s 读回 %r" % (prop, back))
print("  数值/文本/布尔/颜色 %d 项全部写读一致" % (3 + 2 + 3 + len(COLOR_PROPS)))

# --- B. 中心点击 → CenterInvoked ------------------------------------------
print("B. 中心点击")
menu.click()  # 几何中心即中心洞
time.sleep(0.4)
text = status_text()
check("CenterInvoked" in text, "中心点击未回显 CenterInvoked: %r" % text)
print("  status: %s" % text)

# --- C. Items 预设切换 + 外环切片点击回显 ---------------------------------
# Items 是 QVector<DonutItem>：funq 的 QtJson 序列化不认识自定义 metatype
# （QMetaProperty::read 返回 invalid，读回恒 null），无法直接写读往返。
# 改经页面预设下拉驱动 Items，再用切片点击回显的 label（取自 Items）验证内容。
print("C. Items 预设与切片点击")
combo = client.widget(alias="donut_preset_combo")
props = menu.properties()
width, height = props.get("width"), props.get("height")
cx, cy = width // 2, height // 2
# 点击半径取环带中线：外缘 OutRadius、内缘 OutRadius*HoleRatio
r_out = props.get("OuterRadius", 150.0)
r_in = r_out * props.get("HoleRatio", 0.42)
radius = int((r_out + r_in) / 2)


def sweep(want):
    """绕圈 30° 步进坐标点击外环，返回首个回显 SegmentInvoked 的文案。"""
    for deg in range(0, 360, 30):
        x = cx + int(radius * math.cos(math.radians(deg)))
        y = cy + int(radius * math.sin(math.radians(deg)))
        menu.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))  # 同点拖 = press+release 坐标点击
        time.sleep(0.2)
        text = status_text()
        if "SegmentInvoked" in text and want in text:
            return text
    return None


# 预设 2 = 1 片「合并 PDF」占满整环：任一角度都应命中且 label 来自 Items
combo.set_property("currentIndex", 2)
text = sweep("合并 PDF")
check(text is not None, "预设 1 片后绕圈点击未回显「合并 PDF」，最后 status=%r" % status_text())
print("  1 片预设: %s" % text)

# 还原默认预设（5 顶层含分组），普通片点击回显 SegmentInvoked + 各自 label
combo.set_property("currentIndex", 0)
text = sweep("SegmentInvoked")
check(text is not None, "默认预设绕圈点击未回显 SegmentInvoked，最后 status=%r" % status_text())
print("  默认预设: %s" % text)

print("DONUT OK")
