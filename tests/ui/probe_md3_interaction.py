"""MD3 控件真实交互探针：用点击、拖拽、键盘操作控件，而不是改属性。

覆盖控件库里的 Md3Button / Md3CheckBox / Md3RadioButton / Md3Switch /
Md3Slider / Md3LineEdit / Md3ComboBox / Md3SegmentedButton。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402
from funq_kit.widgets import select_combo_row  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "控件库")
time.sleep(0.5)


def widget_by_suffix(suffix, timeout=4.0):
    path = wait_for(lambda: next((p for p in funq_common.flatten(client.widgets_list())
                                  if p.endswith(suffix)), None), timeout=timeout)
    check(path is not None, "找不到控件: %s" % suffix)
    widget = client.widget(path=path, wait_active=False)
    check(wait_for(lambda: bool(widget.properties().get("visible")), timeout=timeout),
          "控件不可见: %s" % suffix)
    return widget


def select(control_id):
    funq_common.select_control(client, control_id)
    preview = widget_by_suffix("::controls-preview-" + control_id)
    time.sleep(0.25)
    return preview


def click_at(widget, fx, fy):
    props = widget.properties()
    w, h = int(props.get("width") or 0), int(props.get("height") or 0)
    check(w > 0 and h > 0, "控件尺寸无效: %r" % props)
    x, y = int(w * fx), int(h * fy)
    widget.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
    time.sleep(0.2)


# --- Md3Button：真实点击计数 --------------------------------------------------
select("md3-button")
button = client.widget(alias="controls_md3_button_preview", wait_active=False)
count_label = client.widget(alias="controls_md3_button_count", wait_active=False)


def click_count():
    text = str(count_label.properties().get("text") or "")
    digits = "".join(ch for ch in text if ch.isdigit())
    return int(digits) if digits else -1


before = click_count()
button.click()
check(wait_for(lambda: click_count() == before + 1, timeout=2.0), "按钮点击后计数没有加一")
print("Md3Button 真实点击正常")

# --- Md3CheckBox：点击切换 ----------------------------------------------------
select("md3-checkbox")
checkbox = client.widget(alias="controls_md3_checkbox_preview", wait_active=False)
before = bool(checkbox.properties().get("checked"))
checkbox.click()
check(wait_for(lambda: bool(checkbox.properties().get("checked")) == (not before), timeout=2.0),
      "复选框点击后 checked 没有翻转")
print("Md3CheckBox 点击切换正常")

# --- Md3RadioButton：点击第二项，互斥切换 --------------------------------------
select("md3-radio")
radio_0 = widget_by_suffix("::controls-md3-radio-0")
radio_1 = widget_by_suffix("::controls-md3-radio-1")
radio_0.click()
check(wait_for(lambda: bool(radio_0.properties().get("checked")), timeout=2.0), "单选框第 0 项没有选中")
click_at(radio_1, 0.25, 0.5)
check(wait_for(lambda: bool(radio_1.properties().get("checked"))
               and not bool(radio_0.properties().get("checked")), timeout=2.0),
      "点击单选框第 1 项后没有互斥切换")
print("Md3RadioButton 点击切换正常")

# --- Md3Switch：点击开关 ------------------------------------------------------
select("md3-switch")
switch = client.widget(alias="controls_md3_switch_preview", wait_active=False)
before = bool(switch.properties().get("checked"))
switch.click()
check(wait_for(lambda: bool(switch.properties().get("checked")) == (not before), timeout=2.0),
      "开关点击后 checked 没有翻转")
switch.click()
check(wait_for(lambda: bool(switch.properties().get("checked")) == before, timeout=2.0),
      "开关二次点击没有回到原状态")
print("Md3Switch 点击切换正常")

# --- Md3Slider：拖拽轨道改值 --------------------------------------------------
select("md3-slider")
slider = client.widget(alias="controls_md3_slider_preview", wait_active=False)
start_value = int(slider.properties().get("value") or 0)
props = slider.properties()
w, h = int(props.get("width") or 0), int(props.get("height") or 0)
check(w > 0 and h > 0, "滑块尺寸无效")
slider.drag_n_drop(src_pos=(int(w * 0.75), h // 2), dest_pos=(int(w * 0.25), h // 2))
check(wait_for(lambda: abs(int(slider.properties().get("value") or 0) - start_value) >= 10, timeout=3.0),
      "拖动滑块后 value 没有明显变化: %r -> %r" % (start_value, slider.properties().get("value")))
print("Md3Slider 拖拽改值正常")

# --- Md3LineEdit：键盘全选后键入 ----------------------------------------------
select("md3-line-edit")
line_edit = widget_by_suffix("::controls-md3-line-edit-preview")
line_edit.activate_focus()
time.sleep(0.15)
client.send_command("shortcut", keysequence="Ctrl+A", oid=line_edit.oid)
line_edit.keyclick("md3-test")
check(wait_for(lambda: line_edit.properties().get("text") == "md3-test", timeout=3.0),
      "输入框键盘输入没有生效: %r" % line_edit.properties().get("text"))
print("Md3LineEdit 键盘输入正常")

# --- Md3ComboBox：点开菜单并选行 ----------------------------------------------
select("md3-combo")
combo = client.widget(alias="controls_md3_combo_preview", wait_active=False)
combo.set_property("currentIndex", 0)
check(wait_for(lambda: int(combo.properties().get("currentIndex")) == 0, timeout=2.0), "下拉初值设置失败")
select_combo_row(client, combo, 2)
check(wait_for(lambda: int(combo.properties().get("currentIndex")) == 2, timeout=3.0),
      "下拉菜单点选第 2 行后没有更新: %r" % combo.properties().get("currentIndex"))
print("Md3ComboBox 弹出菜单点选正常")

# --- Md3SegmentedButton：点击第 3 段 ------------------------------------------
select("md3-segmented")
segmented = widget_by_suffix("::controls-md3-segmented-preview")
segmented.click()  # 只激活焦点；具体点段用坐标
time.sleep(0.15)
count = int(segmented.properties().get("count") or 3)
props = segmented.properties()
w, h = int(props.get("width") or 0), int(props.get("height") or 0)
check(w > 0 and h > 0, "分段按钮尺寸无效")
target_index = 2
x = int(w * (target_index + 0.5) / count)
y = h // 2
segmented.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))
check(wait_for(lambda: int(segmented.properties().get("currentIndex")) == target_index, timeout=3.0),
      "点击分段按钮第 3 段后没有切换: %r" % segmented.properties().get("currentIndex"))
print("Md3SegmentedButton 点击切换正常")

print("MD3 INTERACTION OK")
