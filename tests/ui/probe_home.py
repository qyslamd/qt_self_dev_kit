"""首页特殊卡片探针：一次打开所有页面、批量添加 50 个测试页面与重复提示。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "首页")
time.sleep(0.4)


def all_paths():
    return funq_common.flatten(client.widgets_list())


def suffix_widget(suffix, wait_active=False):
    hit = next((p for p in all_paths() if p.endswith(suffix)), None)
    check(hit is not None, "找不到控件: %s" % suffix)
    return client.widget(path=hit, wait_active=wait_active)


tabs = funq_common.main_tabs(client)
expected_pages = ("引导演示", "俄罗斯方块", "环形菜单", "磁贴网格", "控件库", "仪表盘", "样式表外观",
                 "文档中心", "日志", "关于", "设置")
check("首页" in tabs.tab_texts(), "首页标签不存在")

# --- 1. 添加所有页面 ---------------------------------------------------------
suffix_widget("::home-card-add_all").click()
check(wait_for(lambda: all(title in funq_common.main_tabs(client).tab_texts()
                          for title in expected_pages), timeout=8.0),
      "点击添加所有页面后标签不全: %s" % funq_common.main_tabs(client).tab_texts())

funq_common.ensure_page(client, "首页")
time.sleep(0.4)
suffix_widget("::home-card-add_all").click()
overlay = client.widget(alias="toast_overlay", wait_active=False)
check(wait_for(lambda: bool(overlay.properties().get("visible")), timeout=3.0),
      "重复添加所有页面没有弹出 Toast")
check(wait_for(lambda: "所有测试页面已经添加" in overlay.properties().get("text", ""), timeout=3.0),
      "重复添加所有页面的提示文案不对: %r" % overlay.properties().get("text"))
print("首页「添加所有页面」正常")

# --- 2. 测试添加 50 个页面 ---------------------------------------------------
before_count = len(funq_common.main_tabs(client).tab_texts())
suffix_widget("::home-card-test_add_50_pages").click()
check(wait_for(lambda: len(funq_common.main_tabs(client).tab_texts()) == before_count + 50, timeout=10.0),
      "点击测试添加 50 页后标签数量不对")
texts = funq_common.main_tabs(client).tab_texts()
check("测试Tab-0" in texts and "测试Tab-49" in texts, "批量测试页标题缺失")

suffix_widget("::home-card-test_add_50_pages").click()
check(wait_for(lambda: "50个测试页面已经添加" in overlay.properties().get("text", ""), timeout=3.0),
      "重复添加 50 页的提示文案不对: %r" % overlay.properties().get("text"))
check(bool(overlay.properties().get("visible")), "重复添加 50 页提示不可见")
print("首页「测试添加50个页面」正常")

print("HOME OK")
