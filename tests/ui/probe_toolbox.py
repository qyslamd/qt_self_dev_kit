"""控件库探针：Md3Switch、Md3Button、Md3ComboBox 与属性面板各操作一次并断言状态。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "控件库")
time.sleep(0.4)

funq_common.select_control(client, "md3-switch")
switch = client.widget(alias="controls_md3_switch_preview")
if switch.properties().get("checked"):
    switch.click()
    time.sleep(0.2)
switch.click()
time.sleep(0.3)
if not switch.properties().get("checked"):
    raise SystemExit("开关没有被点亮")

funq_common.select_control(client, "md3-button")
count_label = client.widget(alias="controls_md3_button_count")
before_text = str(count_label.properties().get("text") or "")
before = int("".join(ch for ch in before_text if ch.isdigit()) or -1)
client.widget(alias="controls_md3_button_preview").click()
time.sleep(0.25)
after_text = str(count_label.properties().get("text") or "")
after = int("".join(ch for ch in after_text if ch.isdigit()) or -1)
if after != before + 1:
    raise SystemExit("按钮点击计数不对: %s -> %s" % (before_text, after_text))

funq_common.select_control(client, "md3-combo")
combo = client.widget(alias="controls_md3_combo_preview")
combo.set_property("currentIndex", 1)
time.sleep(0.25)
if int(combo.properties().get("currentIndex")) != 1:
    raise SystemExit("下拉选择没有同步: %s" % combo.properties().get("currentIndex"))

funq_common.select_control(client, "md3-slider")
slider = client.widget(alias="controls_md3_slider_preview")
paths = funq_common.flatten(client.widgets_list())
prop_path = next((p for p in paths if p.endswith("::controls-prop-value")), None)
if prop_path is None:
    raise SystemExit("属性面板里找不到 value 滑块")
client.widget(path=prop_path, wait_active=False).set_property("value", 20)
time.sleep(0.25)
if int(slider.properties().get("value")) != 20:
    raise SystemExit("属性修改没有应用到预览: %s" % slider.properties().get("value"))

print("TOOLBOX OK")
