"""连接内嵌 funq 服务端与通用轮询辅助。"""

import os
import sys
import time


def _ensure_funq_importable():
    """优先用随仓/随包带的 funq，避免误用到系统 site-packages 里的同名包。"""
    here = os.path.abspath(__file__)
    candidates = []
    # 随 exe 拷贝时 session.py 在 bin/funq/funq_kit/ 下，客户端在 bin/funq/funq/
    bundle_root = os.path.dirname(os.path.dirname(here))
    if os.path.isdir(os.path.join(bundle_root, "funq")):
        candidates.append(bundle_root)
    else:
        # 源码树里从 funq_kit 往上找最近的 3rdparty/funq-master
        current = os.path.dirname(here)
        while True:
            found = False
            for sub in ("client", "server"):
                path = os.path.join(current, "3rdparty", "funq-master", sub)
                if os.path.isdir(path):
                    candidates.append(path)
                    found = True
            if found:
                break
            parent = os.path.dirname(current)
            if parent == current:
                break
            current = parent
    for path in reversed(candidates):
        if path not in sys.path:
            sys.path.insert(0, path)


_CLICK_ACTIONS = frozenset(("widget_click", "drag_n_drop", "headerview_click", "quick_item_click"))
_CLICK_ITEM_ACTIONS = frozenset(("click", "doubleclick", "rightclick", "middleclick"))


def _causes_click_feedback(action, kwargs):
    if action in _CLICK_ACTIONS:
        return True
    if action == "model_item_action":
        return kwargs.get("itemaction") in _CLICK_ITEM_ACTIONS
    return False


def _wait_feedback_idle(feedback, activation_timeout=0.3, total_timeout=2.5, poll=0.03):
    """等本次点击的反馈出现并结束；没有反馈（点在窗口外/已关闭）时短暂等待后放行。"""
    start = time.time()
    seen = False
    while True:
        try:
            props = feedback.properties()
        except Exception:
            return
        if not props.get("feedbackEnabled", True):
            return
        active = int(props.get("activeCount", 0) or 0)
        if active > 0:
            seen = True
        elif seen:
            return
        now = time.time()
        if (not seen and now - start >= activation_timeout) or now - start >= total_timeout:
            return
        time.sleep(poll)


def _install_click_pacing(client):
    try:
        feedback = client.widget(alias="click_feedback", wait_active=False, timeout=1.0)
        if feedback.properties().get("preClickWait", False):
            # 被测程序在服务端已经等点击反馈结束才投递点击，命令返回时反馈已消失
            return
    except Exception:
        return
    raw_send = client.send_command

    def send_command(action, **kwargs):
        result = raw_send(action, **kwargs)
        if _causes_click_feedback(action, kwargs):
            _wait_feedback_idle(feedback)
        return result

    client.send_command = send_command


def connect(port=None, aliases=None, alias_file=None, port_env=None, pace=True):
    """连上正在跑的被测程序。

    port 为空时读环境变量 port_env（再退回 QSDK_FUNQ_PORT / FUNQ_PORT / 9001）。
    aliases 直接传别名表路径（兼容旧写法）；alias_file 也可传。
    pace=True 时客户端会在点击/拖拽命令返回后补等反馈结束；被测程序支持 preClickWait 时由服务端前置处理。
    """
    _ensure_funq_importable()
    from funq.client import FunqClient

    if port is None:
        raw = os.environ.get(port_env, "") if port_env else ""
        if not raw:
            raw = os.environ.get("FUNQ_PORT") or os.environ.get("QSDK_FUNQ_PORT") or os.environ.get("QWIDGET_FUNQ_PORT") or "9001"
        port = int(raw)
    alias_path = aliases if aliases is not None else alias_file
    if alias_path and os.path.isfile(alias_path):
        client = FunqClient(host="localhost", port=port, aliases=alias_path)
    else:
        client = FunqClient(host="localhost", port=port)
    if pace:
        _install_click_pacing(client)
    return client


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
