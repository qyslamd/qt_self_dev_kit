"""设置页探针：分类翻页、主题配色、标签外观、自定义光标、窗口大小与调试服务。

覆盖设置页里所有在标准 Qt 之上新增的交互，并在结束时把改动还原，
不把用户配置留在中间状态。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402
from funq_kit.widgets import select_combo_row  # noqa: E402


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)
funq_common.ensure_page(client, "设置")
time.sleep(0.4)


def all_paths():
    return funq_common.flatten(client.widgets_list())


def suffix_widget(suffix, wait_active=False):
    hit = next((p for p in all_paths() if p.endswith(suffix)), None)
    check(hit is not None, "找不到控件: %s" % suffix)
    return client.widget(path=hit, wait_active=wait_active)


def restart_bar_props():
    path = next((p for p in all_paths() if p.endswith("::restartHintBar")), None)
    if path is None:
        return {}
    try:
        return client.widget(path=path, wait_active=False).properties()
    except Exception:  # noqa: BLE001 - 横幅可能在清单与查询之间被移除
        return {}


def set_switch(widget, want):
    if bool(widget.properties().get("checked")) != want:
        widget.click()
    check(wait_for(lambda: bool(widget.properties().get("checked")) == want, timeout=3.0),
          "开关状态没有变成 %r" % want)


# --- 1. 外部控制提示条与客户端计数 -----------------------------------------
notice = client.widget(alias="funq_notice", wait_active=False)
check(wait_for(lambda: bool(notice.properties().get("visible"))), "外部控制提示条没有显示")
notice_text = client.widget(alias="funq_notice_text", wait_active=False).properties().get("text", "")
check("外部自动化工具控制" in notice_text, "提示条文案不对: %s" % notice_text)

initial_clients = int(window.properties().get("automationClientCount") or 0)
check(initial_clients >= 1, "客户端计数应至少为 1: %r" % initial_clients)
extra = None
try:
    extra = funq_common.connect(pace=False)
    check(wait_for(lambda: int(window.properties().get("automationClientCount") or 0) == initial_clients + 1,
                   timeout=3.0), "第二个客户端连上后计数没有增加")
    extra.close()
    extra = None
    check(wait_for(lambda: int(window.properties().get("automationClientCount") or 0) == initial_clients,
                   timeout=3.0), "客户端断开后计数没有回落")
finally:
    if extra is not None:
        try:
            extra.close()
        except Exception:
            pass
print("外部控制提示条与客户端计数正常")

# --- 2. 分类导航与分页 -----------------------------------------------------
check(client.widget(alias="settings_stack").properties().get("currentIndex") == 0,
      "设置页默认应停在外观分类")
for alias, index, scroll_suffix in (
        ("settings_nav_debug", 1, "::settings-nav-debug-content-scroll"),
        ("settings_nav_log", 2, "::settings-nav-log-content-scroll"),
        ("settings_nav_config", 3, "::settings-nav-config-content-scroll"),
        ("settings_nav_appearance", 0, "::settings-nav-appearance-content-scroll"),
):
    client.widget(alias=alias).click()
    check(wait_for(lambda: client.widget(alias="settings_stack").properties().get("currentIndex") == index,
                   timeout=3.0), "点击 %s 后没有切到第 %d 页" % (alias, index))
    check(wait_for(lambda: bool(suffix_widget(scroll_suffix).properties().get("visible")), timeout=3.0),
          "第 %d 页内容区不可见" % index)
    time.sleep(0.2)
print("分类导航与分页正常")

# --- 3. 配置来源卡片 -------------------------------------------------------
client.widget(alias="settings_nav_config").click()
check(wait_for(lambda: client.widget(alias="settings_stack").properties().get("currentIndex") == 3),
      "没有切到配置分类")
time.sleep(0.25)
path_text = client.widget(alias="config_path_label").properties().get("text", "")
check("配置文件：" in path_text and path_text.endswith("qsdk_gallery.ini"),
      "配置路径标签不对: %s" % path_text)
config_path = path_text.split("：", 1)[1].strip()
check(os.path.isfile(config_path), "配置文件不存在: %s" % config_path)
override_text = client.widget(alias="override_label").properties().get("text", "")
check(override_text.startswith("命令行覆盖（--set）："), "覆盖说明标签不对: %s" % override_text)
print("配置来源卡片正常")

# --- 4. 外观：主题与主题色联动 ---------------------------------------------
client.widget(alias="settings_nav_appearance").click()
check(wait_for(lambda: client.widget(alias="settings_stack").properties().get("currentIndex") == 0),
      "没有切回外观分类")
time.sleep(0.25)

theme = client.widget(alias="settings_theme", wait_active=False)
accent = client.widget(alias="settings_accent", wait_active=False)
tab_appearance = client.widget(alias="settings_tab_appearance", wait_active=False)
ui_scale = client.widget(alias="settings_ui_scale", wait_active=False)

theme_orig = int(theme.properties().get("currentIndex"))
accent_orig = int(accent.properties().get("currentIndex"))
accent_hex_orig = str(accent.properties().get("currentHex") or "")
tab_orig = int(tab_appearance.properties().get("currentIndex"))
scale_orig = int(ui_scale.properties().get("currentIndex"))
accent_count = int(accent.properties().get("count") or 0)
check(accent_count >= 48, "主题色选项为空/选项不足: %d" % accent_count)
tab_appearance_count = int(tab_appearance.properties().get("count") or 0)
check(tab_appearance_count == 4, "标签外观预览项应为 4 个: %d" % tab_appearance_count)

try:
    theme.set_property("currentIndex", 2)  # 暗色
    check(wait_for(lambda: bool(window.properties().get("darkTheme")), timeout=4.0),
          "切到暗色主题后 darkTheme 仍为 false")
    check(wait_for(lambda: bool(accent.properties().get("enabled"))),
          "手动主题下主题色应可用")

    if accent_count > 1:
        chrome_before = window.properties().get("chromeColor")
        target_accent = (accent_orig + 1) % accent_count
        accent.set_property("currentIndex", target_accent)
        check(wait_for(lambda: int(accent.properties().get("currentIndex")) == target_accent),
              "主题色没有切到第 %d 项" % target_accent)
        check(wait_for(lambda: window.properties().get("chromeColor") != chrome_before, timeout=4.0),
              "切换主题色后标题栏颜色没有变化")

        # 自定义主题色：currentIndex 变成 -1，样式与标题栏按新 hex 重新生成
        chrome_before_custom = window.properties().get("chromeColor")
        custom_hex = "#123456"
        accent.set_property("currentHex", custom_hex)
        check(wait_for(lambda: str(accent.properties().get("currentHex") or "").lower() == custom_hex),
              "自定义主题色没有写入: %r" % accent.properties().get("currentHex"))
        check(wait_for(lambda: int(accent.properties().get("currentIndex")) == -1),
              "自定义主题色下 currentIndex 应为 -1")
        check(wait_for(lambda: window.properties().get("chromeColor") != chrome_before_custom, timeout=4.0),
              "自定义主题色后标题栏颜色没有变化")

    theme.set_property("currentIndex", 1)  # 亮色
    check(wait_for(lambda: window.properties().get("darkTheme") is False, timeout=4.0),
          "切到亮色主题后 darkTheme 仍为 true")

    theme.set_property("currentIndex", 0)  # 系统
    check(wait_for(lambda: not bool(accent.properties().get("enabled"))),
          "系统主题下主题色应置灰")
finally:
    if accent_hex_orig:
        accent.set_property("currentHex", accent_hex_orig)
    else:
        accent.set_property("currentIndex", accent_orig)
    theme.set_property("currentIndex", theme_orig)
    time.sleep(0.4)
print("主题与主题色联动正常")

# --- 5. 标签外观即时换绘制实现 ---------------------------------------------
tabs = funq_common.main_tabs(client)
try:
    before_grab = tabs.grab()
    target_tab = 1 if tab_orig != 1 else 2
    tab_appearance.set_property("currentIndex", target_tab)
    check(wait_for(lambda: int(tab_appearance.properties().get("currentIndex")) == target_tab),
          "标签外观选择器没有切换")
    time.sleep(0.4)
    after_grab = tabs.grab()
    check(before_grab != after_grab, "切换标签外观后标签条位图没有变化")

    click_target = 3 if target_tab != 3 else 0
    option_path = next((p for p in all_paths()
                        if p.endswith("settings-tab-appearance-option-%d" % click_target)), None)
    check(option_path is not None, "找不到标签外观预览卡片: %d" % click_target)
    client.widget(path=option_path).click()
    check(wait_for(lambda: int(tab_appearance.properties().get("currentIndex")) == click_target, timeout=3.0),
          "点击标签外观预览卡片没有切换")
    time.sleep(0.4)
finally:
    tab_appearance.set_property("currentIndex", tab_orig)
    time.sleep(0.4)
print("标签外观切换正常")

# --- 5b. 标签点击涟漪开关即时生效 -------------------------------------------
ripple_switch = client.widget(alias="settings_tab_ripple", wait_active=False)
ripple_orig = bool(ripple_switch.properties().get("checked"))
try:
    set_switch(ripple_switch, not ripple_orig)
    check(wait_for(lambda: bool(window.properties().get("tabRipple")) == (not ripple_orig), timeout=3.0),
          "切换标签点击涟漪后运行时状态没有跟随")
finally:
    set_switch(ripple_switch, ripple_orig)
    check(wait_for(lambda: bool(window.properties().get("tabRipple")) == ripple_orig, timeout=3.0),
          "恢复标签点击涟漪开关后运行时状态没有还原")
    time.sleep(0.25)
print("标签点击涟漪开关正常")

# --- 5c. 窗口材质分段控件即时生效（关闭 / 云母 / 亚克力） -----------------------
material = client.widget(alias="settings_window_material", wait_active=False)
material_orig = int(material.properties().get("currentIndex"))
material_count = int(material.properties().get("count") or 0)
check(material_count >= 3, "窗口材质分段选项不足: %r" % material_count)
expected_values = {0: "off", 1: "mica", 2: "acrylic"}


def material_active():
    return bool(window.properties().get("backdropActive"))


try:
    for index in (1, 2, 0):
        material.set_property("currentIndex", index)
        check(wait_for(lambda: int(material.properties().get("currentIndex")) == index, timeout=3.0),
              "窗口材质分段没有切到第 %d 项" % index)
        check(wait_for(lambda: window.properties().get("windowMaterial") == expected_values[index], timeout=3.0),
              "窗口材质配置没有跟随: %r != %r" % (window.properties().get("windowMaterial"), expected_values[index]))
        if os.name == "nt":
            should_be_active = index != 0
            check(wait_for(lambda: material_active() == should_be_active, timeout=5.0),
                  "切换窗口材质到 %s 后原生材质状态不对: active=%r effect=%r"
                  % (expected_values[index], window.properties().get("backdropActive"),
                     window.properties().get("backdropEffect")))
            if index == 1:
                check(window.properties().get("backdropEffect") in ("mica", "dwm-blur"),
                      "云母模式实际材质不对: %r" % window.properties().get("backdropEffect"))
            elif index == 2:
                check(window.properties().get("backdropEffect") in ("acrylic-material", "dwm-blur"),
                      "亚克力模式实际材质不对: %r" % window.properties().get("backdropEffect"))
            else:
                check(window.properties().get("backdropEffect") == "", "关闭材质后 backdropEffect 应为空")
        else:
            check(material_active() is False, "非 Windows 平台不应启用原生窗口材质")
finally:
    material.set_property("currentIndex", material_orig)
    check(wait_for(lambda: int(material.properties().get("currentIndex")) == material_orig, timeout=3.0),
          "窗口材质分段没有还原")
    check(wait_for(lambda: window.properties().get("windowMaterial") == expected_values[material_orig], timeout=3.0),
          "窗口材质配置没有还原")
    if os.name == "nt":
        check(wait_for(lambda: material_active() == (material_orig != 0), timeout=5.0),
              "恢复窗口材质后原生材质状态没有还原")
    time.sleep(0.35)
print("窗口材质分段正常")

# --- 5d. 界面字体下拉：随包字体与系统默认即时切换 ---------------------------
font_combo = client.widget(alias="settings_ui_font", wait_active=False)
font_orig = int(font_combo.properties().get("currentIndex"))
font_count = int(font_combo.properties().get("count") or 0)
check(font_count == 3, "界面字体下拉应有 3 项（系统默认 + MiSans + Inter 思源黑体组合）: %r" % font_count)
font_expected = {1: "MiSans", 2: "Inter, Source Han Sans CN"}
font_orig_family = window.properties().get("uiFont")
try:
    for index, family in font_expected.items():
        font_combo.set_property("currentIndex", index)
        check(wait_for(lambda i=index: int(font_combo.properties().get("currentIndex")) == i, timeout=3.0),
              "界面字体下拉没有切到第 %d 项" % index)
        check(wait_for(lambda f=family: window.properties().get("uiFont") == f, timeout=5.0),
              "界面字体没有切到 %s: %r" % (family, window.properties().get("uiFont")))
    font_combo.set_property("currentIndex", 0)
    check(wait_for(lambda: window.properties().get("uiFont") not in font_expected.values(), timeout=5.0),
          "切到系统默认后仍在用随包字体: %r" % window.properties().get("uiFont"))
finally:
    font_combo.set_property("currentIndex", font_orig)
    check(wait_for(lambda: int(font_combo.properties().get("currentIndex")) == font_orig, timeout=3.0),
          "界面字体下拉没有还原")
    check(wait_for(lambda: window.properties().get("uiFont") == font_orig_family, timeout=5.0),
          "界面字体没有还原")
    time.sleep(0.35)
print("界面字体下拉正常")

# --- 6. 自定义指针开关与尺寸 -------------------------------------------------
cursor_switch = client.widget(alias="settings_cursor_enabled", wait_active=False)
cursor_size = client.widget(alias="settings_cursor_size", wait_active=False)
cursor_orig = bool(cursor_switch.properties().get("checked"))
size_orig = int(cursor_size.properties().get("value"))
try:
    set_switch(cursor_switch, False)
    check(wait_for(lambda: window.properties().get("customCursorActive") is False, timeout=3.0),
          "关闭自定义指针后仍处于位图光标状态")
    check(wait_for(lambda: not bool(cursor_size.properties().get("enabled"))),
          "关闭自定义指针后尺寸框应置灰")

    set_switch(cursor_switch, True)
    check(wait_for(lambda: bool(window.properties().get("customCursorActive")), timeout=3.0),
          "开启自定义指针后没有应用位图光标")
    check(wait_for(lambda: bool(cursor_size.properties().get("enabled"))),
          "开启自定义指针后尺寸框应可用")

    target_size = 64 if size_orig != 64 else 32
    cursor_size.set_property("value", target_size)
    check(wait_for(lambda: int(window.properties().get("customCursorSize") or 0) == target_size, timeout=3.0),
          "修改指针尺寸后位图光标尺寸没有跟随")
finally:
    cursor_size.set_property("value", size_orig)
    set_switch(cursor_switch, cursor_orig)
    time.sleep(0.3)
print("自定义指针开关与尺寸正常")

# --- 7. 窗口大小预设与还原 ---------------------------------------------------
window_size = client.widget(alias="settings_window_size", wait_active=False)
size_orig_index = int(window_size.properties().get("currentIndex"))
width_orig = int(window.properties().get("width"))
height_orig = int(window.properties().get("height"))
try:
    select_combo_row(client, window_size, 1)  # 800x600
    check(wait_for(lambda: (int(window.properties().get("width")) == 800
                            and int(window.properties().get("height")) == 600), timeout=5.0),
          "选择 800x600 后窗口尺寸没有变化: %rx%r"
          % (window.properties().get("width"), window.properties().get("height")))
    check(wait_for(lambda: int(window_size.properties().get("currentIndex")) == 1, timeout=3.0),
          "窗口大小下拉没有停在选中预设")
    check(window_size.properties().get("currentText") == "800x600",
          "窗口大小下拉文字不对: %r" % window_size.properties().get("currentText"))
finally:
    window.call_slot("ApplyWindowSize", {"width": width_orig, "height": height_orig})
    check(wait_for(lambda: (int(window.properties().get("width")) == width_orig
                            and int(window.properties().get("height")) == height_orig), timeout=5.0),
          "窗口尺寸没有还原")
    check(wait_for(lambda: int(window_size.properties().get("currentIndex")) == size_orig_index, timeout=3.0),
          "窗口大小下拉没有随尺寸还原")
    time.sleep(0.3)
print("窗口大小预设正常")

# --- 8. 界面缩放与重启提示条 -------------------------------------------------
target_scale = 1 if scale_orig != 1 else 0
try:
    ui_scale.set_property("currentIndex", target_scale)
    check(wait_for(lambda: int(ui_scale.properties().get("currentIndex")) == target_scale),
          "界面缩放下拉没有切换")
    check(wait_for(lambda: bool(restart_bar_props().get("visible")), timeout=3.0),
          "修改需要重启的项后没有弹出重启提示条")
    restart_text = suffix_widget("::restartHintBar-text").properties().get("text", "")
    check("重启" in restart_text, "重启提示文案不对: %r" % restart_text)
    client.widget(alias="restart_later").click()
    check(wait_for(lambda: not bool(restart_bar_props().get("visible")), timeout=3.0),
          "点稍后没有收起重启提示条")
finally:
    ui_scale.set_property("currentIndex", scale_orig)
    if wait_for(lambda: bool(restart_bar_props().get("visible")), timeout=2.0):
        client.widget(alias="restart_later").click()
        wait_for(lambda: not bool(restart_bar_props().get("visible")), timeout=3.0)
    time.sleep(0.3)
print("界面缩放重启提示正常")

# --- 9. 调试卡片：环境变量接管、点击反馈开关 ---------------------------------
client.widget(alias="settings_nav_debug").click()
check(wait_for(lambda: client.widget(alias="settings_stack").properties().get("currentIndex") == 1),
      "没有切到调试分类")
time.sleep(0.25)

funq_switch = client.widget(alias="settings_funq_enabled", wait_active=False)
port_spin = client.widget(alias="settings_funq_port", wait_active=False)
check(funq_switch.properties().get("enabled") is False,
      "QSDK_FUNQ 接管时调试开关应置灰")
check(funq_switch.properties().get("checked") is True,
      "QSDK_FUNQ=1 时调试开关应显示为选中")
check("QSDK_FUNQ" in funq_switch.properties().get("toolTip", ""),
      "调试开关提示未说明环境变量接管")
env_port = int(os.environ.get("QSDK_FUNQ_PORT", os.environ.get("QWIDGET_FUNQ_PORT", "0")) or 0)
if env_port > 0:
    check(port_spin.properties().get("enabled") is False, "环境变量指定端口时端口框应置灰")
    check(int(port_spin.properties().get("value")) == env_port,
          "端口框没有显示环境变量端口: %r != %d" % (port_spin.properties().get("value"), env_port))

feedback_switch = client.widget(alias="settings_click_feedback", wait_active=False)
feedback = client.widget(alias="click_feedback", wait_active=False)
nav_debug = client.widget(alias="settings_nav_debug")
feedback_orig = bool(feedback_switch.properties().get("checked"))


def click_elapsed():
    start = time.time()
    nav_debug.click()
    return time.time() - start


try:
    if feedback_orig:
        feedback_switch.click()
    check(wait_for(lambda: not bool(feedback_switch.properties().get("checked"))),
          "点击反馈开关没有关闭")
    check(wait_for(lambda: feedback.properties().get("feedbackEnabled") is False, timeout=3.0),
          "关闭开关后点击反馈未停用")
    elapsed_off = click_elapsed()
    check(feedback.properties().get("activeCount") == 0 and not feedback.properties().get("visible"),
          "关闭反馈后仍显示了反馈圆")
    check(elapsed_off < 0.08, "关闭反馈后点击仍被等待: %.3fs" % elapsed_off)

    feedback_switch.click()
    check(wait_for(lambda: bool(feedback_switch.properties().get("checked"))),
          "点击反馈开关没有打开")
    check(wait_for(lambda: feedback.properties().get("feedbackEnabled") is True, timeout=3.0),
          "打开开关后点击反馈未启用")
    # 点击反馈只在宿主窗口激活时显示，先把应用拉到前台再测耗时
    window.activate_focus()
    time.sleep(0.25)
    elapsed_on = click_elapsed()
    check(elapsed_on >= 0.075, "打开反馈后点击没有等待反馈结束: %.3fs" % elapsed_on)
    check(elapsed_on - elapsed_off >= 0.04,
          "点击反馈开关前后耗时差异不明显: %.3fs -> %.3fs" % (elapsed_off, elapsed_on))
    check(feedback.properties().get("activeCount") == 0 and not feedback.properties().get("visible"),
          "点击返回后反馈圆未清理")
finally:
    if bool(feedback_switch.properties().get("checked")) != feedback_orig:
        feedback_switch.click()
        wait_for(lambda: bool(feedback_switch.properties().get("checked")) == feedback_orig)
    time.sleep(0.25)

pick_switch = client.widget(alias="settings_pick_enabled", wait_active=False)
pick_orig = bool(pick_switch.properties().get("checked"))
check(wait_for(lambda: bool(window.properties().get("pickModeActive")) == pick_orig, timeout=3.0),
      "启动时 PICK 模式状态与开关不一致")
try:
    set_switch(pick_switch, not pick_orig)
    check(wait_for(lambda: bool(window.properties().get("pickModeActive")) == (not pick_orig), timeout=3.0),
          "切换 PICK 开关后运行时状态没有跟随")
finally:
    set_switch(pick_switch, pick_orig)
    check(wait_for(lambda: bool(window.properties().get("pickModeActive")) == pick_orig, timeout=3.0),
          "恢复 PICK 开关后运行时状态没有还原")
    time.sleep(0.25)
print("调试卡片环境变量、点击反馈开关与 PICK 模式正常")

print("SETTINGS OK")
