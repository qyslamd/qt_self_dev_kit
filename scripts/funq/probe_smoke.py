"""冒烟探针：连上内嵌 funq 服务端，检查标签条（位置由配置决定），切到「设置」页。

走 funq 的 QTest 模拟，不动真实鼠标/前台窗口，可以和人同时用电脑。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


def wait_stable(timeout=6.0):
    """等布局重建收尾：旧中央区要等 deleteLater 才消失，这期间 funq 会给
    新的加上 -1 后缀，路径名不稳定。"""
    deadline = time.time() + timeout
    paths = funq_common.flatten(client.widgets_list())
    while time.time() < deadline:
        paths = funq_common.flatten(client.widgets_list())
        if not any("central-area-" in p for p in paths):
            return paths
        time.sleep(0.15)
    return paths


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

stack = client.widget(alias="content_stack")

tabs.set_current_tab("设置")
settings_index = len(texts) - 1
if stack.properties().get("currentIndex") != settings_index:
    raise SystemExit("切到设置失败")
print("已切到设置页（currentIndex=%s）" % settings_index)

paths_after = funq_common.flatten(client.widgets_list())
for alias in ("settings_theme", "settings_accent", "settings_tab_position"):
    client.widget(alias=alias)
# funq 开关在有 QWIDGET_FUNQ 环境变量时会被置灰（环境变量优先），不能用默认的
# "等到 enabled" 去找它
client.widget(alias="settings_funq_enabled", wait_active=False)

# 标签位置即时生效：切换后中央区重建，左侧底板出现/消失
position = client.widget(alias="settings_tab_position")
original_pos = position.properties().get("currentIndex")
position.set_property("currentIndex", 1 - original_pos)
paths_pos = wait_stable()
switched_left = any(path.endswith("tab-side-panel") for path in paths_pos)
if switched_left != ((1 - original_pos) == 1):
    raise SystemExit("标签位置没有即时生效")
tabs_now = client.widget(path=find_path(paths_pos, "main-tabs"))
if not tabs_now.properties().get("visible"):
    raise SystemExit("切换位置后标签条不可见")
print("标签位置即时生效：%s（无需重启）" % ("左侧" if switched_left else "顶部"))

# 还原标签位置
position = client.widget(alias="settings_tab_position")
position.set_property("currentIndex", original_pos)
paths_after = wait_stable()
tabs_back = client.widget(path=find_path(paths_after, "main-tabs"))
if not tabs_back.properties().get("visible"):
    raise SystemExit("切回原位置后标签条不可见")

# 标题栏按钮：切换标签位置；左侧模式下再验证侧栏收起/展开
at_left_before = any(p.endswith("tab-side-panel") for p in paths_after)
client.widget(alias="layout_button").click()
paths_btn = wait_stable()
at_left_after = any(p.endswith("tab-side-panel") for p in paths_btn)
if at_left_after == at_left_before:
    raise SystemExit("标题栏布局按钮没有切换标签位置")
side_btn = client.widget(alias="side_rail_button", wait_active=False)
if at_left_after != bool(side_btn.properties().get("visible")):
    raise SystemExit("侧栏按钮可见性与标签位置不一致")
if at_left_after:
    side_btn.click()
    time.sleep(0.6)
    if client.widget(alias="side_panel").properties().get("width") > 100:
        raise SystemExit("侧栏按钮没有收起侧栏")
    client.widget(alias="side_rail_button").click()
    time.sleep(0.6)
    if client.widget(alias="side_panel").properties().get("width") < 100:
        raise SystemExit("侧栏按钮没有展开侧栏")
client.widget(alias="layout_button").click()
time.sleep(0.9)
print("标题栏按钮：布局切换与侧栏收起/展开正常")

# 外观即时生效：主题切过去当场就变，而且不弹重启提示条。
# 这一段会改用户配置，失败也要还原，所以放 try/finally
theme = client.widget(alias="settings_theme")
original = theme.properties().get("currentIndex")
# 拿端口框当"重启生效项"的样本：funq 开关在 ctest 下被环境变量接管、是灰的
port_box = client.widget(alias="settings_funq_port", wait_active=False)
original_port = port_box.properties().get("value")
toggled = False
try:
    theme.set_property("currentIndex", 1 - original)
    time.sleep(0.6)
    if theme.properties().get("currentIndex") == original:
        raise SystemExit("主题没有切过去")
    if client.widget(alias="restart_hint_bar", wait_active=False).properties().get("visible"):
        raise SystemExit("外观改动不该弹重启提示条")
    print("主题即时生效，未弹重启提示条")

    # 改「重启生效」的项（funq 端口）：底部提示条出现，「稍后」能收起来
    port_box.set_property("value", original_port + 1)
    toggled = True
    bar = client.widget(alias="restart_hint_bar")
    if not bar.properties().get("visible"):
        raise SystemExit("改重启项后没有出现重启提示条")
    print("重启提示条已出现")
    client.widget(alias="restart_later").click()
    if bar.properties().get("visible"):
        raise SystemExit("点「稍后」后提示条没有隐藏")
finally:
    theme.set_property("currentIndex", original)
    if toggled:
        port_box.set_property("value", original_port)
    time.sleep(0.4)
    client.widget(alias="restart_later").click()

# 标签可拖动：顺序变了，页面要跟着索引走
paths_now = funq_common.flatten(client.widgets_list())
tabs = client.widget(path=find_path(paths_now, "main-tabs"))
texts = tabs.tab_texts()
at_left = any(path.endswith("tab-side-panel") for path in paths_now)
if at_left:
    moves = [((95, 22), (95, 110)), ((95, 34), (95, 122)), ((95, 46), (95, 134))]
else:
    moves = [((48, 18), (240, 18)), ((60, 18), (260, 18)), ((80, 18), (280, 18))]
moved = texts
for src, dst in moves:
    client.drag_n_drop(tabs, src, tabs, dst)
    time.sleep(0.6)
    moved = tabs.tab_texts()
    if moved != texts:
        break
if moved == texts:
    raise SystemExit("拖动标签没有改变顺序")
print("标签顺序已变化: %s -> %s" % (texts, moved))

# 页面跟随新索引：选中「关于」，对应页面应当可见
tabs.set_current_tab("关于")
time.sleep(0.3)
paths_dragged = funq_common.flatten(client.widgets_list())
about = client.widget(alias="about_page")
if not about.properties().get("visible"):
    raise SystemExit("标签顺序变化后页面没有跟上")
print("页面已跟随新索引")

# 关于页顶部的自绘字标：文案可读，说明场景按文案建好了
banner = client.widget(alias="about_banner")
text = banner.properties().get("text")
if text != "QWIDGET":
    raise SystemExit("关于页字标文案不对: %s" % text)
print("关于页字标: %s" % text)
print("SMOKE OK")
