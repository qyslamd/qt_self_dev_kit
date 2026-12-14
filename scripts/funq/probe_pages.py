"""页面接口：funq 直接批量 AddPage / RemovePage，规模不少于 50 个标签。

页面控件只能由应用层构造，所以 funq 侧调的是 MainWindow::AddTestPages；
关闭走 MainWindowBase::RemovePage（objectName / 标题 / 下标都支持）。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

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
