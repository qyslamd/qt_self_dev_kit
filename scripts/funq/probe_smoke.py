"""冒烟探针：连上内嵌 funq 服务端，检查标签条（位置由配置决定），切到「设置」页。

走 funq 的 QTest 模拟，不动真实鼠标/前台窗口，可以和人同时用电脑。
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


def find_path(paths, name):
    for path in paths:
        if path.endswith(name):
            return path
    raise SystemExit("缺少控件: %s" % name)


client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
print("控件路径 %d 个：" % len(paths))

tabs = client.widget(path=find_path(paths, "main-tabs"))
texts = tabs.tab_texts()
print("标签: %s" % texts)
if texts[-2:] != ["关于", "设置"]:
    raise SystemExit("最后两页必须是 关于/设置，实际: %s" % texts)

stack = client.widget(path=find_path(paths, "content-stack"))

tabs.set_current_tab("设置")
settings_index = len(texts) - 1
if stack.properties().get("currentIndex") != settings_index:
    raise SystemExit("切到设置失败")
print("已切到设置页（currentIndex=%s）" % settings_index)

paths_after = funq_common.flatten(client.widgets_list())
for name in ("settings-theme", "settings-accent", "settings-tab-position", "settings-funq-enabled"):
    find_path(paths_after, name)
print("SMOKE OK")
