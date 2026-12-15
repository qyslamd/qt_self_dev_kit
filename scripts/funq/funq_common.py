"""本仓探针的公共前戏：加载 funq_kit 通用库并补齐页面导航。"""

import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(HERE))

# 源码树直接跑时从 src/funq_kit/python 导入；随 exe 拷贝时 funq_kit 就在脚本旁
_KIT_DIR = os.path.join(REPO_ROOT, "src", "funq_kit", "python")
if os.path.isdir(_KIT_DIR) and _KIT_DIR not in sys.path:
    sys.path.insert(0, _KIT_DIR)
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from funq_kit.session import check, flatten, wait_for  # noqa: E402,F401
import funq_kit.session as _session  # noqa: E402

# 默认别名表：随源码维护，新增页面/控件时同步补一条
ALIAS_FILE = os.path.join(REPO_ROOT, "src", "funq_target.alias")
_LOCAL_ALIAS = os.path.join(HERE, "funq_target.alias")
if not os.path.isfile(ALIAS_FILE) and os.path.isfile(_LOCAL_ALIAS):
    ALIAS_FILE = _LOCAL_ALIAS


def connect(port=None, aliases=None):
    """连上本仓被测程序；端口默认读 QWIDGET_FUNQ_PORT。"""
    return _session.connect(port=port, aliases=aliases, alias_file=ALIAS_FILE,
                            port_env="QWIDGET_FUNQ_PORT")


# 页面是按需创建的：先在标签条里找，找不到就去首页点对应卡片
PAGE_IDS = {
    "引导演示": "guide",
    "控件工具箱": "toolbox",
    "Toast 浮层": "toast",
    "俄罗斯方块": "tetris",
    "环形菜单": "donut",
    "样式墙": "gallery",
    "关于": "about",
    "设置": "settings",
}
PAGE_ORDER = ["引导演示", "控件工具箱", "Toast 浮层", "俄罗斯方块", "样式墙", "关于", "设置"]


def main_tabs(client):
    paths = flatten(client.widgets_list())
    return client.widget(path=next(p for p in paths if p.endswith("main-tabs")))


def ensure_page(client, title):
    """切到某个页面；没开过就先回首页点它的卡片。"""
    tabs = main_tabs(client)
    if title in tabs.tab_texts():
        tabs.set_current_tab(title)
        return tabs
    # 卡片在首页上：先回首页，卡片才是可见的（funq 点控件要先可见）
    if "首页" in tabs.tab_texts():
        tabs.set_current_tab("首页")
        time.sleep(0.3)
    client.widget(alias="home_card_" + PAGE_IDS[title]).click()
    time.sleep(0.5)
    return main_tabs(client)


def close_page(client, page_object_name):
    """点标签上的小叉关掉某一页。页面名形如 guide-page。"""
    paths = flatten(client.widgets_list())
    hits = [p for p in paths if p.endswith("tab-close-" + page_object_name)]
    if not hits:
        raise SystemExit("找不到关闭按钮: %s" % page_object_name)
    client.widget(path=hits[0]).click()
