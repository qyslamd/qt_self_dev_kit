"""控件工具箱探针：开关、悬停按钮、Material 3 按钮、下拉各操作一次并断言状态。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


client = funq_common.connect()
paths = funq_common.flatten(client.widgets_list())
tabs = funq_common.main_tabs(client)
funq_common.ensure_page(client, "控件工具箱")
time.sleep(0.4)

switch = client.widget(alias="toolbox_switch")
if switch.properties().get("checked"):
    switch.click()
    time.sleep(0.2)
switch.click()
time.sleep(0.3)
if not switch.properties().get("checked"):
    raise SystemExit("开关没有被点亮")

client.widget(alias="toolbox_primary").click()
time.sleep(0.2)
client.widget(alias="toolbox_secondary").click()
time.sleep(0.3)
paths = funq_common.flatten(client.widgets_list())
count_label = client.widget(
    path=next(p for p in paths if p.endswith("toolbox-value") and "toolbox-card-1" in p))
if "2" not in count_label.properties().get("text"):
    raise SystemExit("按钮点击计数不对: %s" % count_label.properties().get("text"))

client.widget(alias="toolbox_combo").set_property("currentIndex", 1)
time.sleep(0.3)
paths = funq_common.flatten(client.widgets_list())
combo_label = client.widget(
    path=next(p for p in paths if p.endswith("toolbox-value") and "toolbox-card-2" in p))
if "深色" not in combo_label.properties().get("text"):
    raise SystemExit("下拉选择没有同步: %s" % combo_label.properties().get("text"))

for alias in ("toolbox_md3_filled", "toolbox_md3_tonal", "toolbox_md3_elevated",
              "toolbox_md3_outlined", "toolbox_md3_text"):
    client.widget(alias=alias).click()
    time.sleep(0.12)
md3_label = client.widget(alias="toolbox_md3_value").properties().get("text") or ""
if "5" not in md3_label:
    raise SystemExit("Md3Button 点击计数不对: %s" % md3_label)
if client.widget(alias="toolbox_md3_disabled", wait_active=False).properties().get("enabled"):
    raise SystemExit("Md3Button 禁用态按钮不应可用")

print("TOOLBOX OK")
