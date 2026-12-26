"""视觉回归探针：抓取 MD3 控件预览在亮/暗主题下的位图，与 golden 基准比较。

基准图放在 tests/ui/golden/visual/。生成/更新基准：
    FUNQ_UPDATE_GOLDEN=1 python tests/ui/funq_app.py \
        --isolated-config --stop-after-probe --probe tests/ui/probe_visual.py
固定窗口尺寸与 QT_SCALE_FACTOR=1，避免尺寸/DPI 造成基准漂移。
"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402
from funq_kit.visual import check_golden  # noqa: E402

WINDOW_WIDTH = 1180
WINDOW_HEIGHT = 760
CONTROLS = ("md3-button", "md3-checkbox", "md3-switch", "md3-slider", "md3-combo")
THEMES = ((1, "light"), (2, "dark"))


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)
orig_width = int(window.properties().get("width"))
orig_height = int(window.properties().get("height"))


def theme_widget():
    funq_common.ensure_page(client, "设置")
    client.widget(alias="settings_nav_appearance").click()
    check(wait_for(lambda: client.widget(alias="settings_stack").properties().get("currentIndex") == 0,
                   timeout=3.0), "设置页没有停在外观分类")
    return client.widget(alias="settings_theme", wait_active=False)


def set_theme(index, theme_name):
    theme = theme_widget()
    theme.set_property("currentIndex", index)
    check(wait_for(lambda: int(theme.properties().get("currentIndex")) == index, timeout=3.0),
          "主题切换失败: %s" % theme_name)
    dark = index == 2
    check(wait_for(lambda: bool(window.properties().get("darkTheme")) == dark, timeout=4.0),
          "主题没有生效: %s (%r)" % (theme_name, window.properties().get("darkTheme")))
    time.sleep(0.5)


def preview_widget(control_id):
    suffix = "::controls-preview-" + control_id
    path = wait_for(lambda: next((p for p in funq_common.flatten(client.widgets_list())
                                  if p.endswith(suffix)), None), timeout=4.0)
    check(path is not None, "找不到控件预览页: %s" % suffix)
    widget = client.widget(path=path, wait_active=False)
    check(wait_for(lambda: bool(widget.properties().get("visible")), timeout=3.0),
          "控件预览页不可见: %s" % suffix)
    return widget


theme_orig = None
try:
    window.call_slot("ApplyWindowSize", {"width": WINDOW_WIDTH, "height": WINDOW_HEIGHT})
    check(wait_for(lambda: (int(window.properties().get("width")) == WINDOW_WIDTH
                            and int(window.properties().get("height")) == WINDOW_HEIGHT), timeout=5.0),
          "窗口尺寸没有固定到 %dx%d" % (WINDOW_WIDTH, WINDOW_HEIGHT))
    time.sleep(0.3)
    theme_orig = int(theme_widget().properties().get("currentIndex"))

    for index, theme_name in THEMES:
        set_theme(index, theme_name)
        funq_common.ensure_page(client, "控件库")
        time.sleep(0.5)
        for control_id in CONTROLS:
            funq_common.select_control(client, control_id)
            preview = preview_widget(control_id)
            # 等切换动画/重排稳定：连续两次抓图一致
            previous = None
            for _ in range(20):
                blob = preview.grab()
                if previous is not None and blob == previous:
                    break
                previous = blob
                time.sleep(0.15)
            check_golden(preview, "%s_%s" % (theme_name, control_id))
        print("主题 %s 视觉回归通过" % theme_name)
finally:
    if theme_orig is not None:
        try:
            theme = client.widget(alias="settings_theme", wait_active=False)
            if theme is not None:
                theme.set_property("currentIndex", theme_orig)
                time.sleep(0.3)
        except Exception as exc:  # noqa: BLE001 - 还原失败只告警
            print("警告：还原主题失败（%s）" % exc)
    try:
        window.call_slot("ApplyWindowSize", {"width": orig_width, "height": orig_height})
    except Exception as exc:  # noqa: BLE001
        print("警告：还原窗口尺寸失败（%s）" % exc)

print("VISUAL OK")
