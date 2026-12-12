"""用内嵌的 funq 服务端起主程序并连上：不注入、不碰真实鼠标。

    python scripts/funq/funq_app.py                 # 起在 9001 并确认可连
    python scripts/funq/funq_app.py --port 9002
    python scripts/funq/funq_app.py --kill          # 先杀掉在跑的实例
    python scripts/funq/funq_app.py --probe scripts/funq/probe_smoke.py

对应环境变量：QWIDGET_FUNQ=1 / QWIDGET_FUNQ_PORT=<port>。
不传 --probe 时只负责起程序 + 确认端口通，脚本自己退出、程序留在后台；
传了 --probe 就在连接确认之后再执行那个探针文件（探针照旧自己 connect）。
"""

import argparse
import glob
import os
import socket
import subprocess
import sys
import time

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
RUN_SCRIPT = "run_app.bat"  # 旧命名，找不到时按 run_*.bat 发现
EXE_NAME = "qwidget_new_ui.exe"
DEFAULT_PORT = 9001


def find_run_script(build_dir=None):
    """找启动脚本：优先 run_<exe名>.bat，其次旧名 run_app.bat，最后任一 run_*.bat。"""
    bin_dir = os.path.join(build_dir, "bin") if build_dir else None
    if bin_dir is not None:
        if not os.path.isdir(bin_dir):
            raise SystemExit("找不到构建产物目录: %s" % bin_dir)
        patterns = [os.path.join(bin_dir, "run_%s.bat" % os.path.splitext(EXE_NAME)[0]),
                    os.path.join(bin_dir, RUN_SCRIPT),
                    os.path.join(bin_dir, "run_*.bat")]
    else:
        roots = os.path.join(REPO_ROOT, "build", "msvc2019-ninja-*", "bin")
        patterns = [os.path.join(roots, "run_%s.bat" % os.path.splitext(EXE_NAME)[0]),
                    os.path.join(roots, RUN_SCRIPT),
                    os.path.join(roots, "run_*.bat")]
    for pattern in patterns:
        found = sorted(glob.glob(pattern))
        if found:
            return found[0]
    raise SystemExit("build 目录下没有 run_*.bat，先构建 qwidget_new_ui")


def running_instances():
    """返回正在运行的 qwidget_new_ui.exe 的 PID 列表（Windows 用 tasklist）。"""
    try:
        out = subprocess.check_output(
            ["tasklist", "/FI", "IMAGENAME eq %s" % EXE_NAME, "/FO", "CSV"],
            stderr=subprocess.STDOUT).decode("mbcs", "replace")
    except Exception:
        return []
    pids = []
    for line in out.splitlines():
        parts = [p.strip('"') for p in line.split('","')]
        if len(parts) >= 2 and parts[0].lower() == EXE_NAME.lower():
            try:
                pids.append(int(parts[1]))
            except ValueError:
                pass
    return pids


def kill_pids(pids):
    if not pids:
        return
    subprocess.call(["taskkill", "/F"] + sum([["/PID", str(p)] for p in pids], []),
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def kill_instances():
    pids = running_instances()
    if not pids:
        return
    subprocess.call(["taskkill", "/F"] + sum([["/PID", str(p)] for p in pids], []),
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(20):
        if not running_instances():
            return
        time.sleep(0.2)
    raise SystemExit("旧实例杀不掉：%s" % pids)


def port_open(port, timeout=0.3):
    try:
        with socket.create_connection(("127.0.0.1", port), timeout=timeout):
            return True
    except OSError:
        return False


def start_app(run_script, port):
    env = os.environ.copy()
    env["QWIDGET_FUNQ"] = "1"
    env["QWIDGET_FUNQ_PORT"] = str(port)
    # .bat 不能直接被 CreateProcess 执行，必须经 cmd
    command = ["cmd", "/c", run_script]
    subprocess.Popen(command, cwd=os.path.dirname(run_script), env=env,
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def wait_port(port, timeout=30.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        if port_open(port):
            return True
        time.sleep(0.3)
    return False


def connect_and_report(port):
    import funq_common  # 同目录，脚本自身目录已在 sys.path 上

    client = funq_common.connect(port)
    paths = funq_common.flatten(client.widgets_list())
    print("已连接 127.0.0.1:%d，当前控件 %d 个" % (port, len(paths)))
    return client


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=DEFAULT_PORT)
    parser.add_argument("--build", help="构建目录（默认为 build/msvc2019-ninja-*）")
    parser.add_argument("--kill", action="store_true", help="先杀掉在跑的实例")
    parser.add_argument("--probe", help="连接确认后要执行的探针文件")
    parser.add_argument("--skip-if-running", action="store_true",
                        help="已有实例在跑时以 77 退出（ctest 视为 SKIP）")
    parser.add_argument("--stop-after-probe", action="store_true",
                        help="探针结束后停掉本次拉起的实例")
    parser.add_argument("--timeout", type=float, default=30.0,
                        help="等待端口就绪的秒数")
    args = parser.parse_args()

    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

    if port_open(args.port):
        raise SystemExit("端口 %d 已被占用：可能已经有实例在跑，先 --kill 或换端口"
                         % args.port)

    pids = running_instances()
    if pids:
        if args.skip_if_running and not args.kill:
            print("已有实例在运行（PID %s），跳过" % pids)
            sys.exit(77)
        if not args.kill:
            raise SystemExit("已有实例在运行（PID %s）。先关掉它，或加 --kill" % pids)
        kill_instances()

    before_pids = set(running_instances())
    run_script = find_run_script(args.build)
    start_app(run_script, args.port)
    if not wait_port(args.port, args.timeout):
        raise SystemExit("等了 %.0f 秒端口仍未就绪：看程序是否崩了" % args.timeout)

    client = connect_and_report(args.port)

    try:
        if args.probe:
            # 探针自己会连一次，先放开这条连接；端口经环境变量告诉探针
            client.close()
            os.environ["QWIDGET_FUNQ_PORT"] = str(args.port)
            probe = os.path.abspath(args.probe)
            if not os.path.isfile(probe):
                raise SystemExit("探针不存在: %s" % probe)
            print("执行探针: %s" % probe)
            with open(probe, "rb") as fh:
                code = compile(fh.read(), probe, "exec")
            exec(code, {"__name__": "__main__", "__file__": probe})
    finally:
        # 探针失败也要收尾，否则残留实例会让后续运行卡在端口占用上
        if args.stop_after_probe:
            started = sorted(set(running_instances()) - before_pids)
            if started:
                print("停止本次拉起的实例: %s" % started)
                kill_pids(started)


if __name__ == "__main__":
    main()
