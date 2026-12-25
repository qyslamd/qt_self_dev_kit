"""本仓探针的公共前戏：加载 funq_kit 通用库并补齐页面导航。"""

import contextlib
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(HERE))

# funq_kit 就在脚本目录下；随 exe 拷贝时目录结构相同
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from funq_kit.session import check, flatten, wait_for  # noqa: E402,F401
from funq_kit.widgets import scroll_into_view as _scroll_into_view  # noqa: E402
import funq_kit.session as _session  # noqa: E402

# 默认别名表：随源码维护，新增页面/控件时同步补一条
ALIAS_FILE = os.path.join(HERE, "funq_target.alias")


def connect(port=None, aliases=None, pace=True):
    """连上本仓被测程序；端口默认读 QSDK_FUNQ_PORT。"""
    return _session.connect(port=port, aliases=aliases, alias_file=ALIAS_FILE,
                            port_env="QSDK_FUNQ_PORT", pace=pace)


# 页面是按需创建的：先在标签条里找，找不到就去首页点对应卡片
PAGE_IDS = {
    "引导演示": "guide",
    "俄罗斯方块": "tetris",
    "环形菜单": "donut",
    "磁贴网格": "tilegrid",
    "控件库": "controls",
    "仪表盘": "gauges",
    "样式表外观": "stylesheet",
    "文档中心": "docs",
    "关于": "about",
    "日志": "logs",
    "设置": "settings",
}
PAGE_ORDER = [
    "引导演示", "俄罗斯方块", "环形菜单", "磁贴网格", "控件库", "仪表盘",
    "样式表外观", "文档中心", "日志", "关于", "设置",
]

TAB_POSITION_INDEX = {"top": 0, "left": 1, "right": 2}
TAB_POSITION_NAMES = {0: "top", 1: "left", 2: "right"}


def select_control(client, control_id):
    """在控件库里切换到指定控件；control_id 是目录项 objectName 的后缀。"""
    paths = flatten(client.widgets_list())
    suffix = "::controls-catalog-" + control_id
    path = next((p for p in paths if p.endswith(suffix)), None)
    if path is None:
        raise SystemExit("找不到控件目录项: %s" % control_id)
    widget = client.widget(path=path, wait_active=False)
    viewport = next((p for p in paths if p.endswith("::controls-catalog-scroll::qt_scrollarea_viewport")), None)
    vbar = next((p for p in paths
                 if p.endswith("::controls-catalog-scroll::qt_scrollarea_vcontainer::QScrollBar")), None)
    if viewport is not None and vbar is not None:
        _scroll_into_view(widget, client.widget(path=vbar, wait_active=False),
                          client.widget(path=viewport, wait_active=False))
    widget.click()
    time.sleep(0.15)


def click_segmented(client, alias, index):
    """点击 Md3SegmentedButton 指定分段；分段等宽时按整体宽高估算中心点。"""
    widget = client.widget(alias=alias, wait_active=False)
    props = widget.properties()
    width, height = props.get("width"), props.get("height")
    count = int(props.get("count") or 3)
    x = int(width * (index + 0.5) / count)
    y = height // 2
    widget.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))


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


@contextlib.contextmanager
def preserved_combo(client, alias):
    """记下一个下拉框的 currentIndex，退出时（包括异常与 Ctrl+C）写回去。

    tab_position 这类即时生效项一改就落盘，探针中途断言失败会把用户配置留在中间态；
    用 with 包住就不用每处手写还原。读不到原值时只告警并跳过还原，
    不要让还原本身把探针弄挂。
    """
    original = None
    try:
        original = int(client.widget(alias=alias, wait_active=False).properties().get("currentIndex"))
    except Exception as exc:  # noqa: BLE001 - 页可能没开、别名可能失效
        print("警告：读不到 %s 的当前值，跳过还原（%s）" % (alias, exc))

    try:
        yield original
    finally:
        if original is None:
            return
        try:
            client.widget(alias=alias, wait_active=False).set_property("currentIndex", original)
            time.sleep(0.4)
            print("已还原 %s → currentIndex=%d" % (alias, original))
        except Exception as exc:  # noqa: BLE001 - 还原失败只告警，不掩盖原始异常
            print("警告：还原 %s 失败（%s）" % (alias, exc))


def close_page(client, page_object_name):
    """点标签上的小叉关掉某一页。页面名形如 guide-page，带滚动容器时叉名为 <页名>-scroll。"""
    paths = flatten(client.widgets_list())
    hits = [p for p in paths
            if p.endswith("tab-close-" + page_object_name)
            or p.endswith("tab-close-" + page_object_name + "-scroll")]
    if not hits:
        raise SystemExit("找不到关闭按钮: %s" % page_object_name)
    client.widget(path=hits[0]).click()
