"""环形菜单能力探针：验证只有手绘 QWidget 才做得出来的效果。

和 probe_donut.py 不同，这个探针不看控件树，而是把菜单 grab 成位图后按像素断言，
因为「圆环切片」「悬停弹出」「扇出子环」「进度弧」这些东西在控件树里根本没有对应节点。

  A. 自绘与留白      环带像素不透明、四角留白（普通 QWidget 背景做不到这种轮廓）
  B. 径向命中测试    同一坐标系的中心/环带/环外分别命中不同结果
  C. 悬停弹出        光标停在切片上后，外半径之外的空白处出现切片像素
  D. 分组扇出        分组切片展开后子环带出现像素，点子切片回显 SubSegmentInvoked
  E. 进度环          进入进度模式后中心环带出现像素，进度推进时位图变化，成功后回落
  F. 打开动画        连续抓帧，至少两帧不同，最终稳定
  G. 切片不透明度    滑块压低后切片色向底色靠拢（grab 已把底色合进来，alpha 恒为 255，只能按 RGB 判）
  H. 预留子环        切到无分组预设后打开开关，控件边长按 kSubRingSpace 增大

用法：python scripts/funq/funq_app.py --probe scripts/funq/probe_donut_capability.py
"""

import math
import os
import struct
import sys
import time
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import wait_for  # noqa: E402
from funq_kit.widgets import scroll_into_view as kit_scroll_into_view  # noqa: E402
from funq_kit.widgets import select_combo_row  # noqa: E402


def check(cond, msg):
    if not cond:
        raise SystemExit("FAIL: %s" % msg)


# --- 最小 PNG 解码：只支持 QWidget::grab 会给出的 8 位 RGB/RGBA -------------
def decode_png(blob):
    check(blob[:8] == b"\x89PNG\r\n\x1a\n", "grab 结果不是 PNG")
    pos = 8
    idat = b""
    width = height = depth = ctype = 0
    while pos < len(blob):
        length, = struct.unpack(">I", blob[pos:pos + 4])
        kind = blob[pos + 4:pos + 8]
        body = blob[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, ctype = struct.unpack(">IIBB", body[:10])
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break
    check(depth == 8 and ctype in (2, 6), "不支持的 PNG 格式 depth=%d type=%d" % (depth, ctype))
    channels = 4 if ctype == 6 else 3
    raw = zlib.decompress(idat)
    stride = width * channels
    rows = []
    prev = bytearray(stride)
    offset = 0
    for _ in range(height):
        filter_type = raw[offset]
        offset += 1
        line = bytearray(raw[offset:offset + stride])
        offset += stride
        if filter_type == 1:
            for x in range(channels, stride):
                line[x] = (line[x] + line[x - channels]) & 0xFF
        elif filter_type == 2:
            for x in range(stride):
                line[x] = (line[x] + prev[x]) & 0xFF
        elif filter_type == 3:
            for x in range(stride):
                left = line[x - channels] if x >= channels else 0
                line[x] = (line[x] + ((left + prev[x]) >> 1)) & 0xFF
        elif filter_type == 4:
            for x in range(stride):
                a = line[x - channels] if x >= channels else 0
                b = prev[x]
                c = prev[x - channels] if x >= channels else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[x] = (line[x] + pred) & 0xFF
        rows.append(bytes(line))
        prev = line
    return {"width": width, "height": height, "channels": channels, "rows": rows}


def pixel(image, x, y):
    if not (0 <= x < image["width"] and 0 <= y < image["height"]):
        return 0, 0, 0, 0
    row = image["rows"][y]
    step = image["channels"]
    base = x * step
    if step == 4:
        return row[base], row[base + 1], row[base + 2], row[base + 3]
    return row[base], row[base + 1], row[base + 2], 255


def distance(left, right):
    return max(abs(left[i] - right[i]) for i in range(3))


client = funq_common.connect()
funq_common.ensure_page(client, "环形菜单")
time.sleep(0.9)

menu = client.widget(alias="donut_menu")
status = client.widget(alias="donut_status")

_startup = funq_common.flatten(client.widgets_list())
scroll_viewport = client.widget(
    path=next(p for p in _startup if p.endswith("::donut-scroll::qt_scrollarea_viewport")), wait_active=False)
scroll_vbar = client.widget(
    path=next(p for p in _startup if p.endswith("::donut-scroll::qt_scrollarea_vcontainer::QScrollBar")),
    wait_active=False)


def status_text():
    return status.properties().get("text") or ""


def leaf_path(name):
    """按对象名最后一段找控件路径：动作按钮各自有名字，不靠 -1/-2 后缀猜。"""
    hits = [p for p in funq_common.flatten(client.widgets_list()) if p.split("::")[-1] == name]
    check(hits, "找不到控件 %s" % name)
    return hits[0]


def action(name):
    return client.widget(path=leaf_path(name))


def scroll_into_view(widget):
    kit_scroll_into_view(widget, scroll_vbar, scroll_viewport)


def press(name):
    """像用户一样点一下面板上的动作按钮（先滚到视口里）。"""
    button = action(name)
    scroll_into_view(button)
    props = button.properties()
    w, h = props.get("width", 120), props.get("height", 28)
    button.drag_n_drop(src_pos=(w // 2, h // 2), dest_pos=(w // 2, h // 2))
    time.sleep(0.15)


def geometry():
    props = menu.properties()
    side = props.get("width")
    radius = props.get("OuterRadius")
    inner = radius * props.get("HoleRatio")
    return side, side / 2.0, radius, inner


def polar(radius, index, count):
    """切片中心角：12 点起顺时针，第 index 片在 index * 2π/count。"""
    angle = 2.0 * math.pi * index / count
    side, center, _, _ = geometry()
    return int(round(center + radius * math.sin(angle))), int(round(center - radius * math.cos(angle)))


def click_menu(x, y):
    menu.drag_n_drop(src_pos=(int(x), int(y)), dest_pos=(int(x), int(y)))


def hover_at(point):
    """从中心拖到目标点：按下后必然产生 mouseMove，角标会跟着停在切片上。

    funq 没有单独的「移鼠标」命令，同点按下/松开会绕过 mouseMove，
    所以悬停类效果只能用一段零距离的拖拽来复现。
    """
    _, center, _, _ = geometry()
    menu.drag_n_drop(src_pos=(int(center), int(center)), dest_pos=(int(point[0]), int(point[1])))


def grab():
    image = decode_png(menu.grab())
    props = menu.properties()
    # 抓图是设备像素，控件坐标是逻辑像素；按宽高比换算，UI 缩放下也对得上
    image["scale_x"] = image["width"] / float(props.get("width"))
    image["scale_y"] = image["height"] / float(props.get("height"))
    return image


def sample(image, x, y):
    return pixel(image, int(round(x * image["scale_x"])), int(round(y * image["scale_y"])))


_BG = {}


def background():
    """菜单外的底色：控件本身不画背景，grab 出来的是父级底色。"""
    if "rgb" not in _BG:
        _BG["rgb"] = sample(grab(), 2, 2)
    return _BG["rgb"]


def painted(rgba):
    """和底色拉开色差才算这一处被画了东西；背景是不透明的，不能只看 alpha。"""
    return distance(rgba, background()) > 5


def slice_count():
    """选一次预设，从状态栏读「N 个切片」：Items 是自定义 metatype，funq 读不回来。"""
    text = status_text()
    if "个切片" in text:
        return int(text.split("个切片")[0].split("：")[-1])
    return 0


# --- A. 自绘与留白 ----------------------------------------------------------
print("A. 自绘与轮廓")
# 先把光标移出环带：悬停会把切片弹出 10 px，边缘采样就不准了
click_menu(2, 2)
time.sleep(0.4)
image = grab()
side, center, radius, inner = geometry()
ring = sample(image, *polar((radius + inner) / 2.0, 0, 6))
check(painted(ring), "环带中心应被画上切片，实测 %r（控件 %r，半径 %r）" % (ring, side, radius))
corner = sample(image, 2, 2)
check(distance(corner, ring) > 3, "四角应与环带画出不同内容：corner=%r ring=%r" % (corner, ring))
in_edge = sample(image, *polar(radius - 4, 0, 6))
out_edge = sample(image, *polar(radius + 6, 0, 6))
far_edge = sample(image, *polar(radius + 20, 0, 6))
check(distance(in_edge, ring) < 24, "外半径以内应是切片：r=%r 处 %r（切片 %r）" % (radius - 4, in_edge, ring))
check(distance(out_edge, ring) > 15, "外半径之外不应还是切片色：r=%r 处 %r" % (radius + 6, out_edge))
check(distance(far_edge, background()) < 4, "再远一点应回到底色：r=%r 处 %r" % (radius + 20, far_edge))
print("  切片填充到外半径为止：r=%d 是切片、r=%d 是投影、r=%d 已回到底色"
      % (radius - 4, radius + 6, radius + 20))

# --- B. 径向命中测试 -------------------------------------------------------
print("B. 径向命中测试")
# 先测环外：此时状态栏还没有任何点击回显，容易被看出来的变化就是「不应有新回显」
start = status_text()
click_menu(2, 2)
time.sleep(0.3)
check(status_text() == start, "点环外空白不应产生回显：%r → %r" % (start, status_text()))

click_menu(center, center)
check(wait_for(lambda: "CenterInvoked" in status_text()), "点中心洞应回显 CenterInvoked：%r" % status_text())

click_menu(*polar((radius + inner) / 2.0, 1, 6))
check(wait_for(lambda: "SegmentInvoked" in status_text()),
      "点环带中线应命中切片：%r" % status_text())
check("SegmentInvoked(1)" in status_text(),
      "第 1 片非分组切片应命中 index=1：%r" % status_text())
print("  环外无回显、中心命中 CenterInvoked、环带命中 SegmentInvoked")

# --- C. 悬停弹出 -----------------------------------------------------------
print("C. 悬停弹出")
# 悬停态靠鼠标位置驱动：先把光标停在中心（环带外只剩投影）量个基准，再移到切片上
pop_index = 1
probe_point = polar(radius + 5, pop_index, 6)
click_menu(center, center)
time.sleep(0.35)
park = sample(grab(), *probe_point)
hover_at(polar((radius + inner) / 2.0, pop_index, 6))
popped = None
popped_rgba = inner_rgba = None
for _ in range(14):
    time.sleep(0.12)
    image = grab()
    after = sample(image, *probe_point)
    # 悬停切片整体吃强调色：弹出点应与同一片的环内像素同色，而不是投影灰
    inner_now = sample(image, *polar(radius - 6, pop_index, 6))
    if distance(after, park) > 10 and distance(after, inner_now) < 30:
        popped, popped_rgba, inner_rgba = image, after, inner_now
        break
check(popped is not None,
      "光标留在切片上后，外半径之外应出现弹出的切片像素（r=%r 处采样 %r，环内 %r，基准 %r）"
      % (radius + 5, sample(grab(), *probe_point),
         sample(grab(), *polar(radius - 6, pop_index, 6)), park))
print("  切片沿中线外移，外半径外 5 px 处出现像素 %r（环内同色 %r）" % (popped_rgba, inner_rgba))

# --- D. 分组扇出 -----------------------------------------------------------
print("D. 分组扇出")
band_radius = radius + 32  # 子环带 ≈ 外半径 + 16 .. + 62
expanded = None
for attempt in range(4):
    hover_at(polar((radius + inner) / 2.0, 0, 6))  # 第 0 片是「文档」分组
    for _ in range(14):
        time.sleep(0.12)
        image = grab()
        if painted(sample(image, *polar(band_radius, 0, 6))):
            expanded = image
            break
    if expanded is not None:
        break
    # 收回再试：同点点击不产生 mouseMove，得把光标拖回中心 TrackGroups 才收得起
    menu.drag_n_drop(src_pos=polar((radius + inner) / 2.0, 0, 6),
                     dest_pos=(int(center), int(center)))
    time.sleep(0.3)
check(expanded is not None, "分组切片没有扇出子环：r=%r 处始终为空" % band_radius)

click_menu(*polar(band_radius, 0, 4))
check(wait_for(lambda: "SubSegmentInvoked" in status_text()),
      "点扇出的小环切片应回显 SubSegmentInvoked：%r" % status_text())
print("  子环带出现像素，子切片点击回显：%s" % status_text())

# 离开后收回：光标从子环拖回中心（同点点击没有 mouseMove，收不起来）
menu.drag_n_drop(src_pos=polar(band_radius, 0, 4), dest_pos=(int(center), int(center)))
check(wait_for(lambda: not painted(sample(grab(), *polar(band_radius, 0, 6))), timeout=4.0),
      "光标离开分组后子环应收起")
print("  离开分组后子环收起")

# --- E. 进度环 -------------------------------------------------------------
print("E. 进度环")
ring_point = (center, center - 36)  # kRingRadius = 36，12 点方向探针
# 普通状态下中心是白圆，先量基准；进度的轨道/圆弧把这块换掉才算进了进度环
center_before = sample(grab(), *ring_point)
press("donut-progress-button")
check(wait_for(lambda: "BeginProgress" in status_text()), "「进度：开始」未进入进度模式：%r" % status_text())
# 收拢阶段（0.38s）里只有白盘，等轨道真画出来再抓
check(wait_for(lambda: distance(sample(grab(), *ring_point), center_before) > 10),
      "进度环轨道应替换普通中心圆：%r（原基准 %r）" % (sample(grab(), *ring_point), center_before))
first = grab()
time.sleep(0.35)
second = grab()
check(first["rows"] != second["rows"], "进度推进时位图应变化（两帧完全相同说明没在画）")
check(wait_for(lambda: "自动成功" in status_text() or "回调" in status_text(), timeout=6.0),
      "进度到 100%% 应自动成功并回显回调：%r" % status_text())
check(wait_for(lambda: not painted(sample(grab(), *ring_point)), timeout=4.0),
      "进度结束收尾后进度环应淡出")
print("  进度环替换中心圆 → 推进中位图变化 → 自动成功后淡出")

# --- F. 打开动画 -----------------------------------------------------------
print("F. 打开动画")
press("donut-open-button")
frames = []
for _ in range(6):
    time.sleep(0.06)
    frames.append(grab()["rows"])
distinct = len({tuple(f) for f in frames})
check(distinct >= 2, "打开动画应产生过渡帧，实测只有 %d 种帧" % distinct)
check(wait_for(lambda: len({tuple(grab()["rows"])}) == 1, timeout=3.0), "打开动画未在 3 秒内稳定")
print("  连续抓帧出现 %d 种画面后稳定" % distinct)

# --- G. 切片不透明度 -------------------------------------------------------
print("G. 切片不透明度")
# grab 把父级底色合成了进来，alpha 通道恒为 255：不透明度只能看切片 RGB 向底色靠拢
slider = client.widget(alias="donut_opacity_slider")
scroll_into_view(slider)
points = [polar(inner + 4, i, 6) for i in range(6)]  # 环带内缘填色区，躲开标签和描边
bg = background()


def ring_dists():
    image = grab()
    return [distance(sample(image, *p), bg) for p in points]


before = ring_dists()
props = slider.properties()
sw, sh = props.get("width"), props.get("height")
# 先点一下滑块（同点按下，拿到焦点），再发 Home：QAbstractSlider 收 Home 直接回最小值。
# 不能靠点滑轨定位——Windows 样式下滑轨点击是 pageStep(10) 步进再按住重复，
# 落点和值完全不成比例（实测点 10% 处只从 960 退到 920）
slider.drag_n_drop(src_pos=(sw // 2, sh // 2), dest_pos=(sw // 2, sh // 2))
client.send_command("shortcut", keysequence="Home", oid=slider.oid)
check(wait_for(lambda: menu.properties().get("SliceOpacity") < 0.35),
      "滑块没有把 SliceOpacity 拖低：%r" % menu.properties().get("SliceOpacity"))
time.sleep(0.2)
after = ring_dists()
check(sum(after) + 12 < sum(before),
      "不透明度下降后切片色应明显向底色靠拢：%r → %r" % (before, after))
print("  环带 6 点到色底的距离和 %d → %d（SliceOpacity=%s）"
      % (sum(before), sum(after), menu.properties().get("SliceOpacity")))

# --- H. 预留子环 -----------------------------------------------------------
print("H. 预留子环")
# 默认预设里有分组，sizeHint 会恒定预留子环，开关就看不出边长变化；
# 先切到无分组预设，边长才完全由 ReserveSubRing 决定（342 ↔ 466）
combo = client.widget(alias="donut_preset_combo")
scroll_into_view(combo)
select_combo_row(client, combo, 1)
check(wait_for(lambda: menu.properties().get("width") < 400),
      "切到无分组预设后控件应回到无子环边长：%r" % menu.properties().get("width"))
width_before = menu.properties().get("width")
switch = client.widget(alias="donut_subring_switch")
scroll_into_view(switch)
switch.click()
check(wait_for(lambda: menu.properties().get("ReserveSubRing") == True), "开关未打开 ReserveSubRing")
check(wait_for(lambda: menu.properties().get("width") > width_before + 100),
      "预留子环后控件应加宽两倍 kSubRingSpace：%r → %r"
      % (width_before, menu.properties().get("width")))
print("  控件边长 %r → %r" % (width_before, menu.properties().get("width")))

print("DONUT CAPABILITY OK")
