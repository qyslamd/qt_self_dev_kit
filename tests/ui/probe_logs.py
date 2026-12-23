"""日志探针：日志面板的过滤/清空/重开回放，以及设置页完整格式开关编辑器。"""

import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
window = client.widget(alias="window", wait_active=False)


def all_paths():
    return funq_common.flatten(client.widgets_list())


def by_name(name, wait_active=False):
    hit = next((p for p in all_paths() if p == name or p.endswith("::" + name)), None)
    check(hit is not None, "找不到控件: %s" % name)
    return client.widget(path=hit, wait_active=wait_active)


def count_entries():
    text = by_name("log-count-label").properties().get("text", "")
    match = re.search(r"\d+", str(text))
    return int(match.group(0)) if match else -1


funq_common.ensure_page(client, "日志")
time.sleep(0.5)

# --- 1. 面板基本控件与历史快照 --------------------------------------------
for name in ("log-panel", "log-list-view", "log-level-debug", "log-level-info",
             "log-level-warn", "log-level-error", "log-level-fatal", "log-module-filter",
             "log-search-edit", "log-regex-button", "log-case-button", "log-follow-button",
             "log-copy-button", "log-clear-button", "log-open-dir-button"):
    by_name(name, wait_active=False)

total = count_entries()
check(total > 0, "日志面板应有启动期历史日志，实际 count=%r" % total)
check(bool(by_name("log-follow-button").properties().get("checked")), "跟随末尾应默认开启")
print("日志面板与历史快照正常，共 %d 条" % total)

# --- 2. 搜索过滤 ----------------------------------------------------------
search = by_name("log-search-edit")
search.set_property("text", "应用启动")
check(wait_for(lambda: 0 < count_entries() < total, timeout=3.0),
      "搜索过滤后条数未变化: %r" % count_entries())
search.set_property("text", "")
check(wait_for(lambda: count_entries() == total, timeout=3.0),
      "清空搜索后条数未恢复: %r != %d" % (count_entries(), total))

# --- 3. 级别过滤与至少保留一个级别 ----------------------------------------
info_btn = by_name("log-level-info")
info_btn.click()
check(wait_for(lambda: not bool(info_btn.properties().get("checked")), timeout=2.0),
      "Info 级别没有取消勾选")
check(wait_for(lambda: count_entries() < total, timeout=3.0),
      "关闭 Info 级别后条数未减少: %r" % count_entries())
info_btn.click()
check(wait_for(lambda: bool(info_btn.properties().get("checked")), timeout=2.0),
      "Info 级别没有恢复勾选")
check(wait_for(lambda: count_entries() == total, timeout=3.0),
      "恢复 Info 级别后条数未恢复: %r != %d" % (count_entries(), total))

# 取消其余级别，只剩一个时再点它必须保持勾选
for name in ("log-level-debug", "log-level-warn", "log-level-error", "log-level-fatal"):
    button = by_name(name, wait_active=False)
    if bool(button.properties().get("checked")):
        button.click()
        time.sleep(0.12)
last = by_name("log-level-info")
last.click()
time.sleep(0.2)
check(bool(last.properties().get("checked")), "最后一个级别不能被取消勾选")
for name in ("log-level-debug", "log-level-warn", "log-level-error", "log-level-fatal"):
    button = by_name(name, wait_active=False)
    if not bool(button.properties().get("checked")):
        button.click()
        time.sleep(0.1)
check(wait_for(lambda: count_entries() == total, timeout=3.0),
      "恢复全部级别后条数未恢复: %r != %d" % (count_entries(), total))
print("搜索与级别过滤正常")

# --- 4. 清空只影响 UI，关页重开从 LogStore 回放 -----------------------------
by_name("log-clear-button").click()
check(wait_for(lambda: count_entries() == 0, timeout=3.0),
      "清空后条数应为 0，实际 %r" % count_entries())
funq_common.close_page(client, "logs-page")
time.sleep(0.3)
funq_common.ensure_page(client, "日志")
time.sleep(0.5)
replayed = count_entries()
check(replayed > 0, "关闭再打开日志页没有回放历史: %r" % replayed)
print("清空与重开回放正常，回放 %d 条" % replayed)

# --- 5. 设置页日志分类与完整格式开关编辑器 --------------------------------
funq_common.ensure_page(client, "设置")
time.sleep(0.4)
client.widget(alias="settings_nav_log").click()
check(wait_for(lambda: client.widget(alias="settings_stack").properties().get("currentIndex") == 2, timeout=3.0),
      "点击日志分类后没有切到日志页")
time.sleep(0.3)

for name in ("settings-log-level", "settings-log-dir", "settings-log-open-dir",
             "settings-log-open-panel", "settings-log-redact-status",
             "settings-log-test-debug", "settings-log-test-info", "settings-log-test-warn",
             "settings-log-test-error", "settings-log-test-fatal",
             "settingsLogFmtTime", "settingsLogFmtLevel", "settingsLogFmtThread",
             "settingsLogFmtModule", "settingsLogFmtSource", "settingsLogFmtFunc",
             "settingsLogFmtMessage", "settings-log-format-reset",
             "settingsLogKeepDays", "settingsLogMaxSize", "settingsLogMaxCount"):
    by_name(name, wait_active=False)

fmt_names = ("settingsLogFmtTime", "settingsLogFmtLevel", "settingsLogFmtThread",
             "settingsLogFmtModule", "settingsLogFmtSource", "settingsLogFmtFunc",
             "settingsLogFmtMessage")
fmt_defaults = (True, True, False, True, False, False, True)
original_checks = {name: bool(by_name(name, wait_active=False).properties().get("checked"))
                   for name in fmt_names}
level_combo = by_name("settings-log-level", wait_active=False)
original_level = int(level_combo.properties().get("currentIndex"))

try:
    # 逐项切换即时写配置
    time_check = by_name("settingsLogFmtTime")
    time_check.click()
    check(wait_for(lambda: bool(time_check.properties().get("checked")) != original_checks["settingsLogFmtTime"],
                   timeout=2.0), "格式开关点击后状态没有变化")

    # 恢复默认：七项回到默认值
    by_name("settings-log-format-reset").click()
    for name, default in zip(fmt_names, fmt_defaults):
        check(wait_for(lambda n=name, d=default: bool(by_name(n, wait_active=False).properties().get("checked")) == d,
                       timeout=2.0),
              "恢复默认后 %s 状态不对" % name)

    # 级别下拉
    level_combo.set_property("currentIndex", (original_level + 1) % 5)
    check(wait_for(lambda: int(level_combo.properties().get("currentIndex")) != original_level, timeout=2.0),
          "日志级别下拉没有切换")
    level_combo.set_property("currentIndex", original_level)
    check(wait_for(lambda: int(level_combo.properties().get("currentIndex")) == original_level, timeout=2.0),
          "日志级别下拉没有恢复")
finally:
    # 还原格式开关并恢复原值
    for name, want in original_checks.items():
        widget = by_name(name, wait_active=False)
        if bool(widget.properties().get("checked")) != want:
            widget.click()
            time.sleep(0.1)
    # 恢复原始级别
    level_combo.set_property("currentIndex", original_level)
    time.sleep(0.2)

# 打开日志面板按钮；先点几个等级示例日志，确认能进入日志列表
for name in ("settings-log-test-info", "settings-log-test-warn",
             "settings-log-test-error", "settings-log-test-fatal"):
    by_name(name).click()
    time.sleep(0.1)
by_name("settings-log-open-panel").click()
check(wait_for(lambda: "日志" in funq_common.main_tabs(client).tab_texts(), timeout=3.0),
      "点击打开日志面板后没有出现日志页")
time.sleep(0.4)
search = by_name("log-search-edit")
search.set_property("text", "示例日志")
check(wait_for(lambda: count_entries() > 0, timeout=3.0),
      "等级示例日志没有进入日志面板: %r" % count_entries())
search.set_property("text", "")
print("设置页日志格式编辑器正常")

print("LOGS OK")
