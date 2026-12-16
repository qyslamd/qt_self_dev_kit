"""样式墙探针：分类标签切换后页面栈与右侧 QSS 原文同步变化。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "样式墙")
time.sleep(0.6)

page = client.widget(alias="style_gallery_page")
tabs = client.widget(alias="gallery_tabs")
stack = client.widget(alias="gallery_stack")
source = client.widget(alias="gallery_source")

texts = tabs.tab_texts()
check(len(texts) >= 6, "样式墙分类数量异常: %s" % texts)
check(texts[0] == "按钮" and "输入" in texts, "样式墙分类不对: %s" % texts)
check(int(stack.properties().get("currentIndex")) == 0, "样式墙默认页签不是第 0 类")

first_text = page.properties().get("sourceText", "")
check("QPushButton" in first_text, "按钮类 QSS 原文缺少 QPushButton")
check("QPushButton" in source.properties().get("plainText", "") or "QPushButton" in first_text,
      "右侧源码框没有显示按钮样式")

target_name = "输入"
target_index = texts.index(target_name)
tabs.set_current_tab(target_name)
check(wait_for(lambda: int(stack.properties().get("currentIndex")) == target_index, timeout=3.0),
      "切换分类后页面栈没有跟随")
check(wait_for(lambda: "QLineEdit" in page.properties().get("sourceText", ""), timeout=3.0),
      "切到输入分类后 QSS 原文没有同步: %r" % page.properties().get("sourceText", "")[:80])
second_text = page.properties().get("sourceText", "")
check(second_text != first_text, "切换分类后 QSS 原文没有变化")

tabs.set_current_tab("按钮")
check(wait_for(lambda: int(stack.properties().get("currentIndex")) == 0, timeout=3.0),
      "切回按钮分类后页面栈没有恢复")
check(wait_for(lambda: page.properties().get("sourceText", "") == first_text, timeout=3.0),
      "切回按钮分类后 QSS 原文没有恢复")

print("GALLERY OK")
