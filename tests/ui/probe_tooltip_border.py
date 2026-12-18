"""悬停标题栏按钮，量一下气泡的 1 像素描边到底画出来没有。

由 funq_app.py --probe 拉起：真实鼠标移到窗口左上角的「切换标签位置」按钮上，
等气泡出现后截屏，取气泡四条边上的像素，和填充色做对比。
"""

import ctypes
import os
import sys
import time
from ctypes import wintypes

from PIL import ImageGrab

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import funq_common  # noqa: E402

user32 = ctypes.windll.user32
user32.SetProcessDPIAware()

# 标题栏：左侧 10 间距 + 16 图标 + 8 间距，按钮 26x26，标题栏高 36
ANCHOR_OFFSET = (47, 18)


def find_window():
    found = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def callback(hwnd, _):
        if not user32.IsWindowVisible(hwnd):
            return True
        length = user32.GetWindowTextLengthW(hwnd)
        if length == 0:
            return True
        buf = ctypes.create_unicode_buffer(length + 1)
        user32.GetWindowTextW(hwnd, buf, length + 1)
        if "qwidget" in buf.value.lower():
            found.append((hwnd, buf.value))
        return True

    user32.EnumWindows(callback, 0)
    if not found:
        raise SystemExit("找不到主窗口")
    return found[0]


client = funq_common.connect()
hwnd, title = find_window()
rect = wintypes.RECT()
user32.GetWindowRect(hwnd, ctypes.byref(rect))
print("窗口:", title, (rect.left, rect.top, rect.right, rect.bottom), flush=True)

dpi = user32.GetDpiForWindow(hwnd) if hasattr(user32, "GetDpiForWindow") else 96
scale = dpi / 96.0
print("DPI:", dpi, "比例:", scale, flush=True)

ok = user32.SetForegroundWindow(hwnd)
time.sleep(0.4)
print("SetForegroundWindow:", ok, "前台窗口:", user32.GetForegroundWindow(), "目标:", hwnd, flush=True)
anchor = (rect.left + ANCHOR_OFFSET[0], rect.top + ANCHOR_OFFSET[1])
# 先离开再进入：窗口刚激活时鼠标若已经在按钮上，不会有 Enter
user32.SetCursorPos(rect.left + 300, rect.top + 300)
time.sleep(0.3)
user32.SetCursorPos(*anchor)
user32.SetCursorPos(anchor[0] + 1, anchor[1])
print("光标落在", anchor, flush=True)

bubble = None
for path in funq_common.flatten(client.widgets_list()):
    if path.endswith("tooltip-bubble"):
        # 气泡不抢焦点，永远等不到 active，必须 wait_active=False
        bubble = client.widget(path=path, wait_active=False)
        break
if bubble is None:
    raise SystemExit("没有 tooltip-bubble 控件")

props = {}
for _ in range(20):
    time.sleep(0.2)
    props = bubble.properties()
    if props.get("visible") and props.get("text"):
        break
print("气泡属性:", {k: props.get(k) for k in ("x", "y", "width", "height", "visible", "text")}, flush=True)
text = props.get("text")
if not text or not props.get("visible"):
    raise SystemExit("气泡没显示，悬停没生效: %r" % props)

screen = ImageGrab.grab(all_screens=True)


def phys(value, origin=0):
    return int(round(origin + (value - origin) * scale))


x, y = phys(props["x"]), phys(props["y"])
w, h = max(1, phys(props["width"])), max(1, phys(props["height"]))
print("气泡物理矩形:", (x, y, w, h), "文字:", text, flush=True)


def px(col, row):
    return screen.getpixel((col, row))[:3]


# funq 报的是 QWidget 的 x/y，和屏幕物理坐标不一定一个口径；
# 直接找气泡那个顶层窗口的 HWND，以它的矩形为准
pid = wintypes.DWORD()
user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
popups = []


@ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
def collect(child, _):
    child_pid = wintypes.DWORD()
    user32.GetWindowThreadProcessId(child, ctypes.byref(child_pid))
    if child_pid.value != pid.value or not user32.IsWindowVisible(child):
        return True
    r = wintypes.RECT()
    user32.GetWindowRect(child, ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    if 0 < w <= 400 and 0 < h <= 200:
        cls = ctypes.create_unicode_buffer(64)
        user32.GetClassNameW(child, cls, 64)
        popups.append((child, cls.value, (r.left, r.top, w, h)))
    return True


user32.EnumWindows(collect, 0)
print("应用的小窗口:", popups, flush=True)
if not popups:
    raise SystemExit("找不到气泡窗口")
# 气泡是最新出现的那个；只有一个候选就直接用
_, popup_class, (bx, by, bw, bh) = popups[-1]
print("气泡窗口", popup_class, (bx, by, bw, bh), flush=True)

accent_hex = os.environ.get("PROBE_ACCENT", "#15803D").lstrip("#")
ACCENT = tuple(int(accent_hex[i:i + 2], 16) for i in (0, 2, 4))


def relative_luminance(color):
    def channel(value):
        value = value / 255.0
        return value / 12.92 if value <= 0.03928 else ((value + 0.055) / 1.055) ** 2.4
    return 0.2126 * channel(color[0]) + 0.7152 * channel(color[1]) + 0.0722 * channel(color[2])


lum = relative_luminance(ACCENT)
EXPECTED_EDGE = (255, 255, 255) if 1.05 / (lum + 0.05) >= (lum + 0.05) / 0.05 else (31, 41, 55)
print("强调色", ACCENT, "亮度 %.3f" % lum, "期望描边", EXPECTED_EDGE, flush=True)

fill = px(bx + 3, by + bh // 2)
print("内缩 3 像素:", fill)
# 尾巴朝上（气泡在锚点下方），顶边中段是尾巴，主体顶边取偏离中线的位置
samples = {
    "左边缘": (bx, by + bh // 2),
    "右边缘": (bx + bw - 1, by + bh // 2),
    "底边": (bx + bw // 2, by + bh - 1),
    "顶边(主体)": (bx + bw // 2 - 20, by + 6),
    "左内缩2像素": (bx + 2, by + bh // 2),
    "底内缩2像素": (bx + bw // 2, by + bh - 3),
}
for name, pos in samples.items():
    print("%s %s -> %s" % (name, pos, px(*pos)))

edges = [px(*samples[name]) for name in ("左边缘", "右边缘", "底边", "顶边(主体)")]
for name, color in zip(("左", "右", "底", "顶"), edges):
    if color != EXPECTED_EDGE:
        raise SystemExit("%s边缘不是 %r: %r" % (name, EXPECTED_EDGE, color))
if fill != ACCENT:
    raise SystemExit("填充不是强调色: %r" % (fill,))
if px(*samples["左内缩2像素"]) != ACCENT:
    raise SystemExit("描边不止 1 像素: %r" % (px(*samples["左内缩2像素"]),))
print("OK: 一圈 1 像素描边 %r" % (EXPECTED_EDGE,), flush=True)
