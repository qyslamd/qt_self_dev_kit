"""funq 探针的公共前戏：把 funq 的 client 挂进 sys.path，并连上内嵌服务端。

内嵌模式下没有注入，Python 位数也不需要和被测程序一致——纯 TCP + JSON。
"""

import os
import sys

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))

for _sub in ("client", "server"):
    _dir = os.path.join(REPO_ROOT, "3rdparty", "funq-master", _sub)
    if _dir not in sys.path:
        sys.path.insert(0, _dir)


# 默认别名表：随源码维护，新增页面/控件时同步补一条
ALIAS_FILE = os.path.join(REPO_ROOT, "src", "funq_target.alias")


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
