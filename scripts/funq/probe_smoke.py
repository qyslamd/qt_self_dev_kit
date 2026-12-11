"""冒烟探针：连上内嵌 funq 服务端，确认窗口控件可见，并切一次导航页。

走 funq 的 QTest 模拟，不动真实鼠标/前台窗口，可以和人同时用电脑。
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
print("控件路径 %d 个：" % len(paths))
for path in paths:
    print("  " + path)

required = ["nav-pricing", "search-box", "page-title"]
for name in required:
    if not any(path.endswith(name) for path in paths):
        raise SystemExit("缺少控件: %s" % name)

target = next(path for path in paths if path.endswith("nav-pricing"))
client.widget(path=target).click()
print("已点击导航: %s" % target)

# funq 的控件树会把隐藏页也列出来，所以按属性判断是否真的切页
if not client.widget(path=target).properties().get("checked"):
    raise SystemExit("点击后导航按钮未选中")
stack = client.widget(path="MainWindow::QWidget::QStackedWidget")
index = stack.properties().get("currentIndex")
if index == 2:
    raise SystemExit("点击后仍停在预订页（currentIndex=2）")
print("已切到第 %s 页" % index)
print("SMOKE OK")
