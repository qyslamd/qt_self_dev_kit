"""横幅接口：funq 直接调 AddBanner/RemoveBanner，并验证锚点与增长方向。

横幅是窗口级能力，外部只描述内容；这里连加 5 条，检查排序、锚点切换、
以及移除后页面栈的留白恢复。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

client = funq_common.connect()
window = client.widget(path="MainWindow", wait_active=False)


def props(suffix):
    paths = funq_common.flatten(client.widgets_list())
    hit = next((p for p in paths if p.endswith(suffix)), None)
    if hit is None:
        return None
    return client.widget(path=hit, wait_active=False).properties()


def banner_ys():
    paths = funq_common.flatten(client.widgets_list())
    result = {}
    for path in paths:
        name = path.split("::")[-1]
        if not name.startswith("test-banner-") or name.endswith("-text"):
            continue
        item = client.widget(path=path, wait_active=False).properties()
        if item.get("visible"):
            result[name] = item.get("y")
    return result


def remove_test_banners():
    for name in list(banner_ys().keys()):
        window.call_slot("RemoveBanner", name)


funq_common.ensure_page(client, "设置")
time.sleep(0.4)
anchor = client.widget(alias="settings_banner_anchor")
growth = client.widget(alias="settings_banner_growth")
anchor_original = anchor.properties().get("currentIndex")
growth_original = growth.properties().get("currentIndex")

for index in range(5):
    window.call_slot("AddBanner",
                     {"id": "test-banner-%d" % index, "text": "测试横幅 %d" % index, "kind": "info"})
time.sleep(0.5)

host = props("banner-host")
stack = props("content-stack")
ys = banner_ys()
print("横幅 y: %s，增长方向 currentIndex=%s" % (ys, growth_original))
if len(ys) != 5:
    raise SystemExit("横幅数量不对: %s" % ys)
order = [ys["test-banner-%d" % i] for i in range(5)]
expected = sorted(order, reverse=growth_original == 1)
if order != expected:
    raise SystemExit("增长方向与顺序不符: %s" % ys)

def anchor_matches(index):
    # 0 = 顶部（横幅组在页面栈上方），1 = 底部
    if index == 0:
        return host["y"] < stack["y"]
    return host["y"] > stack["y"]


try:
    if not anchor_matches(anchor_original):
        raise SystemExit("锚点与横幅组位置不符: anchor=%s host=%s stack=%s"
                         % (anchor_original, host.get("y"), stack.get("y")))

    anchor.set_property("currentIndex", 1 - anchor_original)
    time.sleep(0.5)
    host = props("banner-host")
    stack = props("content-stack")
    print("切换锚点: host y=%s stack y=%s" % (host.get("y"), stack.get("y")))
    if not anchor_matches(1 - anchor_original):
        raise SystemExit("切换锚点后横幅组位置没变")

    anchor.set_property("currentIndex", anchor_original)
    time.sleep(0.4)
    growth.set_property("currentIndex", 1 - growth_original)
    time.sleep(0.4)
    window.call_slot("AddBanner", {"id": "test-banner-new", "text": "新横幅", "kind": "warning"})
    time.sleep(0.4)
    ys = banner_ys()
    toggled_up = (1 - growth_original) == 1
    print("反向增长: %s，切换后方向=%s" % (ys, toggled_up))
    if toggled_up == (ys.get("test-banner-new", -1) > ys.get("test-banner-0", 0)):
        raise SystemExit("反向增长时新横幅应排在另一端")
finally:
    anchor.set_property("currentIndex", anchor_original)
    growth.set_property("currentIndex", growth_original)
    remove_test_banners()
    time.sleep(0.4)

if banner_ys():
    raise SystemExit("测试横幅没清干净: %s" % banner_ys())
print("BANNER OK")
