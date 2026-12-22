"""文档中心探针：文档树、大纲、跨文档导航、查找条与缩放。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, flatten, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "文档中心")
time.sleep(0.8)

paths = flatten(client.widgets_list())
check(not any(p.endswith("::docsViewerPage-scroll") for p in paths),
      "文档中心不应被外层页面滚动容器包裹")
page = client.widget(alias="docs_page", wait_active=False)
status = client.widget(alias="docs_status_label", wait_active=False)
stats = client.widget(alias="docs_stats_label", wait_active=False)
check(wait_for(lambda: status.properties().get("text") == "guide/mainwindow-base.md", timeout=15.0),
      "初始文档没有加载: %r" % status.properties().get("text"))
check(wait_for(lambda: not bool(page.properties().get("rendering")), timeout=15.0),
      "初始文档仍在渲染")
check("缩放" in stats.properties().get("text", ""), "状态栏缺少缩放信息: %r" % stats.properties().get("text"))
check("阅读" in stats.properties().get("text", ""), "状态栏缺少阅读进度: %r" % stats.properties().get("text"))

docs_list = client.widget(alias="docs_list", wait_active=False)
categories = docs_list.model().items().items
check(len(categories) >= 3, "文档树分类数量异常: %r" % len(categories))
target_item = None
for category in categories:
    for item in category.items:
        if item.value == "设计令牌与界面缩放":
            target_item = item
            break
check(target_item is not None, "文档树里找不到「设计令牌与界面缩放」")
docs_list.click_item(target_item)
check(wait_for(lambda: status.properties().get("text") == "guide/design-tokens.md", timeout=10.0),
      "点击文档树后没有切换文档: %r" % status.properties().get("text"))
check(wait_for(lambda: not bool(page.properties().get("rendering")), timeout=15.0),
      "切换文档后仍在渲染")
check(wait_for(lambda: bool(client.widget(alias="docs_back_button", wait_active=False).properties().get("enabled")),
               timeout=3.0),
      "切换文档后后退按钮仍未启用")

outline = client.widget(alias="docs_outline", wait_active=False)
outline_items = outline.model().items().items
check(len(outline_items) > 0, "切换文档后大纲为空")
print("文档树、大纲与初始文档正常")

client.widget(alias="docs_back_button", wait_active=False).click()
check(wait_for(lambda: status.properties().get("text") == "guide/mainwindow-base.md", timeout=10.0),
      "后退没有回到上一篇文档: %r" % status.properties().get("text"))
check(wait_for(lambda: bool(client.widget(alias="docs_forward_button", wait_active=False).properties().get("enabled")),
               timeout=3.0),
      "后退后前进按钮未启用")
client.widget(alias="docs_forward_button", wait_active=False).click()
check(wait_for(lambda: status.properties().get("text") == "guide/design-tokens.md", timeout=10.0),
      "前进没有回到下一篇文档: %r" % status.properties().get("text"))
print("前进/后退正常")

client.widget(alias="docs_find_button", wait_active=False).click()
find_bar = client.widget(alias="docs_find_bar", wait_active=False)
check(wait_for(lambda: bool(find_bar.properties().get("visible")), timeout=3.0), "点击查找按钮后查找条没有出现")
find_edit = client.widget(alias="docs_find_edit", wait_active=False)
find_edit.set_property("text", "令牌")
check(wait_for(lambda: find_edit.properties().get("text") == "令牌", timeout=3.0), "查找输入框没有内容")
client.widget(alias="docs_find_next_button", wait_active=False).click()
time.sleep(0.3)
client.widget(alias="docs_find_close_button", wait_active=False).click()
check(wait_for(lambda: not bool(find_bar.properties().get("visible")), timeout=3.0), "关闭查找后查找条未隐藏")
print("查找条正常")

zoom_reset = client.widget(alias="docs_zoom_reset_button", wait_active=False)
check(zoom_reset.properties().get("text") == "100%", "初始缩放不是 100%%: %r" % zoom_reset.properties().get("text"))
client.widget(alias="docs_zoom_in_button", wait_active=False).click()
check(wait_for(lambda: zoom_reset.properties().get("text") != "100%", timeout=3.0), "放大后缩放百分比没有更新")
client.widget(alias="docs_zoom_reset_button", wait_active=False).click()
check(wait_for(lambda: zoom_reset.properties().get("text") == "100%", timeout=3.0), "缩放复位失败")
client.widget(alias="docs_zoom_out_button", wait_active=False).click()
check(wait_for(lambda: zoom_reset.properties().get("text") != "100%", timeout=3.0), "缩小后缩放百分比没有更新")
client.widget(alias="docs_zoom_reset_button", wait_active=False).click()
check(wait_for(lambda: zoom_reset.properties().get("text") == "100%", timeout=3.0), "缩小后缩放复位失败")
print("缩放正常")

print("DOCS OK")
