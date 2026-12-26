"""别名健康检查：验证 funq_target.alias 语法正确且每个别名都能解析到控件。

会先把本应用所有页面和设置子页打开（别名表里的路径大多属于按需创建的页面），
再逐个用 widget_by_path 解析。少数只在特定布局/交互中才存在的别名列在
OPTIONAL_ALIASES 中，允许当前状态下缺失，但会打印提醒。
"""

import io
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check  # noqa: E402

ALIAS_FILE = funq_common.ALIAS_FILE

# 这些别名依赖运行时状态，默认状态不存在属正常：
# - 左右侧标签布局、引导演示进行中、HUD 演示进行中、Toast 首次弹出、重启提示条弹出
OPTIONAL_ALIASES = {
    "tabs_left",
    "side_panel",
    "side_pin_button",
    "guide_bubble",
    "guide_next",
    "guide_prev",
    "guide_skip",
    "tour_overlay",
    "funq_demo_hud",
    "toast_overlay",
    "restart_hint_bar",
    "restart_now",
    "restart_later",
}


def parse_alias_file(path):
    aliases = {}
    with io.open(path, "r", encoding="utf-8") as fh:
        for lineno, raw in enumerate(fh, start=1):
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            check("=" in line, "别名表第 %d 行缺少 '=': %s" % (lineno, line))
            name, target = [part.strip() for part in line.split("=", 1)]
            check(name and target, "别名表第 %d 行格式不对: %s" % (lineno, line))
            check(name not in aliases, "别名表第 %d 行重复定义 %s" % (lineno, name))
            aliases[name] = target
    return aliases


aliases = parse_alias_file(ALIAS_FILE)
check(len(aliases) > 0, "别名表为空")

client = funq_common.connect()

# 打开所有页面，确保按需创建的页面控件都在对象树里
for title in funq_common.PAGE_ORDER:
    try:
        funq_common.ensure_page(client, title)
        time.sleep(0.05)
    except Exception as exc:  # noqa: BLE001 - 页面打不开时下面的别名解析会给出更具体的失败项
        print("警告：打开页面 %s 失败（%s）" % (title, exc))

# 设置页各分类内容都创建出来
try:
    for nav_alias in ("settings_nav_appearance", "settings_nav_debug", "settings_nav_log", "settings_nav_config"):
        client.widget(alias=nav_alias, wait_active=False).click()
        time.sleep(0.1)
except Exception as exc:  # noqa: BLE001
    print("警告：切换设置分类失败（%s）" % exc)

missing = []
optional_missing = []
for name in sorted(aliases):
    target = aliases[name]
    try:
        client.send_command("widget_by_path", path=target)
    except Exception as exc:  # noqa: BLE001 - 任意解析失败都算不可用
        if name in OPTIONAL_ALIASES:
            optional_missing.append((name, str(exc)))
        else:
            missing.append((name, target, str(exc)))

if optional_missing:
    print("可选别名当前未创建（正常）: %s" % ", ".join(name for name, _ in optional_missing))
check(not missing, "以下别名解析失败:\n" + "\n".join(
    "  %s -> %s (%s)" % (name, target, err) for name, target, err in missing))
print("ALIAS HEALTH OK: %d 个别名，其中可选未创建 %d 个" % (len(aliases), len(optional_missing)))
