"""页面接口：funq 直接批量 AddPage / RemovePage，规模不少于 50 个标签。

页面控件只能由应用层构造，所以 funq 侧调的是 MainWindow::AddTestPages；
关闭走 MainWindowBase::RemovePage（objectName / 标题 / 下标都支持）。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import wait_for  # noqa: E402

COUNT = 50

client = funq_common.connect()
window = client.widget(path="MainWindow", wait_active=False)

before = len(funq_common.main_tabs(client).tab_texts())
names = window.call_slot("AddTestPages", COUNT)
time.sleep(1.0)
texts = funq_common.main_tabs(client).tab_texts()
print("加页: %d -> %d" % (before, len(texts)))
if not isinstance(names, list) or len(names) != COUNT:
    raise SystemExit("AddTestPages 返回值不对: %s" % names)
if len(texts) != before + COUNT:
    raise SystemExit("标签数不对: %d != %d" % (len(texts), before + COUNT))

paths = funq_common.flatten(client.widgets_list())
close_buttons = [p for p in paths if "::tab-close-test-page-" in p]
if len(close_buttons) != COUNT:
    raise SystemExit("关闭按钮数量不对: %d" % len(close_buttons))
if any(p.endswith("tab-close-home-page") for p in paths):
    raise SystemExit("首页挂上了关闭按钮")

# 标签溢出：左右（竖排时上下）箭头可见并能滚动标签条，切到末尾标签会自动滚过去
tabs = funq_common.main_tabs(client)
next_button = client.widget(path=next(p for p in paths if p.endswith("::tab-scroll-next")), wait_active=False)
prev_button = client.widget(path=next(p for p in paths if p.endswith("::tab-scroll-prev")), wait_active=False)
if not next_button.properties().get("visible") or not next_button.properties().get("enabled"):
    raise SystemExit("50 个标签下滚动箭头应可见且可向后滚")
if prev_button.properties().get("enabled"):
    raise SystemExit("未滚动时向前箭头不应可用")
axis = "y" if any(p.endswith("::tab-side-panel") for p in paths) else "x"
start_pos = int(tabs.properties().get(axis))
next_button.click()
if not wait_for(lambda: int(tabs.properties().get(axis)) < start_pos, timeout=2.0):
    raise SystemExit("点滚动箭头后标签条没有位移: %s=%s" % (axis, tabs.properties().get(axis)))
if not prev_button.properties().get("enabled"):
    raise SystemExit("滚动后向前箭头应可用")
prev_button.click()
if not wait_for(lambda: int(tabs.properties().get(axis)) == start_pos, timeout=2.0):
    raise SystemExit("点向前箭头后标签条没有回到起点: %s=%s" % (axis, tabs.properties().get(axis)))
tabs.set_current_tab(tabs.tab_texts()[-1])
if not wait_for(lambda: int(tabs.properties().get(axis)) < start_pos, timeout=2.0):
    raise SystemExit("切换到末尾标签后标签条没有自动滚过去")
print("标签溢出滚动正常")

if window.call_slot("RemovePage", "首页"):
    raise SystemExit("首页被关掉了")

# 先按下标关最后一个，其余按 objectName 关
if not window.call_slot("RemovePage", len(texts) - 1):
    raise SystemExit("按下标关页失败")
for name in names[:-1]:
    if not window.call_slot("RemovePage", name):
        raise SystemExit("按 objectName 关页失败: %s" % name)
time.sleep(1.0)

texts = funq_common.main_tabs(client).tab_texts()
print("关页后标签数: %d" % len(texts))
if len(texts) != before:
    raise SystemExit("关完后标签数不对: %s" % texts)
if "首页" not in texts:
    raise SystemExit("首页不见了")
print("PAGES OK")
