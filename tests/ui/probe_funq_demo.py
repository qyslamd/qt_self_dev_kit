"""一键演示探针：应用内按钮拉起 probe_demo，HUD 显示进度并最终通过。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "设置")
client.widget(alias="settings_nav_debug").click()
check(wait_for(lambda: client.widget(alias="settings_stack").properties().get("currentIndex") == 1, timeout=3.0),
      "没有切到调试分类")
time.sleep(0.4)


def suffix_props(suffix):
    hit = next((p for p in funq_common.flatten(client.widgets_list()) if p.endswith(suffix)), None)
    if hit is None:
        return {}
    return client.widget(path=hit, wait_active=False).properties()


def suffix_widget(suffix):
    hit = next((p for p in funq_common.flatten(client.widgets_list()) if p.endswith(suffix)), None)
    check(hit is not None, "找不到控件: %s" % suffix)
    return client.widget(path=hit, wait_active=False)


def find_hud():
    try:
        return client.widget(alias="funq_demo_hud", wait_active=False, timeout=1.0)
    except Exception:
        return None


def status_text():
    return suffix_props("::funq-demo-status").get("text", "")


theme = client.widget(alias="settings_theme", wait_active=False)
accent = client.widget(alias="settings_accent", wait_active=False)
position = client.widget(alias="settings_tab_position", wait_active=False)
scheme = client.widget(alias="settings_color_scheme", wait_active=False)
theme_orig = int(theme.properties().get("currentIndex"))
accent_orig = int(accent.properties().get("currentIndex"))
position_orig = int(position.properties().get("currentIndex"))
scheme_orig = int(scheme.properties().get("currentIndex"))

start = client.widget(alias="funq_demo_start_button")
check(bool(start.properties().get("enabled")), "演示按钮初始不可用")
check(start.properties().get("text") == "运行自动化演示", "演示按钮初始文案不对")

start.click()
# 探针要操作外观控件，而启动按钮在调试分类里；点完立刻切回外观分类，避免外观控件被隐藏
client.widget(alias="settings_nav_appearance").click()
check(wait_for(lambda: start.properties().get("text") == "演示进行中..."
               and start.properties().get("enabled") is False, timeout=3.0),
      "点击后按钮未进入演示中状态")
check(wait_for(lambda: find_hud() is not None, timeout=5.0), "演示浮层没有出现")
hud = find_hud()
check(wait_for(lambda: bool(hud.properties().get("visible")), timeout=3.0), "演示浮层不可见")
check(wait_for(lambda: status_text() in ("启动中...", "运行中", "通过", "失败"), timeout=5.0),
      "演示浮层没有状态文字")
check(wait_for(lambda: status_text() == "运行中", timeout=15.0),
      "演示没有进入运行中: %r" % status_text())
check(wait_for(lambda: status_text() in ("通过", "失败"), timeout=200.0, step=0.5),
      "演示等待超时: %r" % status_text())
final_status = status_text()
log_text = suffix_props("::funq-demo-log").get("plainText", "")
if final_status != "通过":
    diag = {}
    for alias in ("settings_stack", "settings_theme", "settings_color_scheme",
                  "settings_accent", "settings_tab_position"):
        try:
            props = client.widget(alias=alias, wait_active=False).properties()
            diag[alias] = (props.get("enabled"), props.get("visible"), props.get("currentIndex"))
        except Exception as exc:  # noqa: BLE001
            diag[alias] = str(exc)
    raise SystemExit("演示失败: %s\n诊断: %r" % (log_text[-800:], diag))
check("DEMO OK" in log_text, "演示日志缺少 DEMO OK: %s" % log_text[-400:])
check(wait_for(lambda: bool(start.properties().get("enabled"))
               and start.properties().get("text") == "运行自动化演示", timeout=3.0),
      "演示结束后按钮未恢复")

check(int(theme.properties().get("currentIndex")) == theme_orig, "演示后主题未还原")
check(int(accent.properties().get("currentIndex")) == accent_orig, "演示后强调色未还原")
check(int(position.properties().get("currentIndex")) == position_orig, "演示后标签位置未还原")
check(int(scheme.properties().get("currentIndex")) == scheme_orig, "演示后配色方案未还原")

suffix_widget("::funq-demo-close").click()
check(wait_for(lambda: not bool(hud.properties().get("visible")), timeout=3.0),
      "点击关闭后演示浮层未隐藏")

print("FUNQ DEMO OK")
