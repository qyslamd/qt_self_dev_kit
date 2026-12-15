"""连接内嵌 funq 服务端与通用轮询辅助。"""

import os
import sys
import time


def _ensure_funq_importable():
    """优先用随仓/随包带的 funq，避免误用到系统 site-packages 里的同名包。"""
    here = os.path.abspath(__file__)
    # src/funq_kit/python/funq_kit/session.py -> 仓库根
    repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(here)))))
    candidates = []
    for sub in ("client", "server"):
        path = os.path.join(repo, "3rdparty", "funq-master", sub)
        if os.path.isdir(path):
            candidates.append(path)
    # 随 exe 拷贝时 session.py 在 bin/funq/funq_kit/ 下，bin/funq/ 里有 funq 包
    bundle_root = os.path.dirname(os.path.dirname(here))
    if os.path.isdir(os.path.join(bundle_root, "funq", "client")):
        candidates.append(bundle_root)
    for path in reversed(candidates):
        if path not in sys.path:
            sys.path.insert(0, path)


def connect(port=None, aliases=None, alias_file=None, port_env=None):
    """连上正在跑的被测程序。

    port 为空时读环境变量 port_env（再退回 QWIDGET_FUNQ_PORT / FUNQ_PORT / 9001）。
    aliases 直接传别名表路径（兼容旧写法）；alias_file 也可传。
    """
    _ensure_funq_importable()
    from funq.client import FunqClient

    if port is None:
        raw = os.environ.get(port_env, "") if port_env else ""
        if not raw:
            raw = os.environ.get("FUNQ_PORT") or os.environ.get("QWIDGET_FUNQ_PORT") or "9001"
        port = int(raw)
    alias_path = aliases if aliases is not None else alias_file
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


def check(cond, msg):
    if not cond:
        raise SystemExit("FAIL: %s" % msg)


def wait_for(probe, timeout=4.0, step=0.1):
    """轮询 probe() 直到返回真值，超时返回 None。"""
    deadline = time.time() + timeout
    while True:
        value = probe()
        if value:
            return value
        if time.time() >= deadline:
            return None
        time.sleep(step)
