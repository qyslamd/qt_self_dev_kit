"""funq 探针的公共前戏：把 funq 的 client 挂进 sys.path，并连上内嵌服务端。

内嵌模式下没有注入，Python 位数也不需要和被测程序一致——纯 TCP + JSON。
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(HERE))


# 两种跑法：仓库里直接跑（此时从 3rdparty 拿 funq 客户端）；
# 或者随 exe 拷到 build/.../bin/funq/ 下由一键演示拉起（此时 funq 包
# 与别名表就躺在脚本旁边）
for _sub in ("client", "server"):
    _dir = os.path.join(REPO_ROOT, "3rdparty", "funq-master", _sub)
    if os.path.isdir(_dir) and _dir not in sys.path:
        sys.path.insert(0, _dir)
if HERE not in sys.path:
    sys.path.insert(0, HERE)


# 默认别名表：随源码维护，新增页面/控件时同步补一条
ALIAS_FILE = os.path.join(REPO_ROOT, "src", "funq_target.alias")
_LOCAL_ALIAS = os.path.join(HERE, "funq_target.alias")
if not os.path.isfile(ALIAS_FILE) and os.path.isfile(_LOCAL_ALIAS):
    ALIAS_FILE = _LOCAL_ALIAS


def connect(port=None, aliases=None):
    """连上正在跑的被测程序。

    端口默认 9001；funq_app.py --probe 会通过 QWIDGET_FUNQ_PORT 告诉探针
    实际端口，所以探针里直接写 funq_common.connect() 就能跟着启动参数走。

    默认加载 src/funq_target.alias，探针可以用
    client.widget(alias="tetris_board") 这种方式定位控件。
    """
    from funq.client import FunqClient

    if port is None:
        port = int(os.environ.get("QWIDGET_FUNQ_PORT", "9001"))
    alias_path = aliases if aliases is not None else ALIAS_FILE
    if alias_path and os.path.isfile(alias_path):
        return FunqClient(host="localhost", port=port, aliases=alias_path)
    return FunqClient(host="localhost", port=port)


def flatten(tree, prefix=""):
    """widgets_list() 的嵌套树摊成路径列表。"""
    paths = []
    for name, node in tree.items():
        path = "%s::%s" % (prefix, name) if prefix else name
        paths.append(path)
        paths.extend(flatten(node.get("children", {}), path))
    return paths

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
    import time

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
