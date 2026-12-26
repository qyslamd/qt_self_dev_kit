"""通用探针 launcher：拉起被测程序、等端口、执行探针、收尾。"""

import argparse
import glob
import io
import json
import os
import shutil
import signal
import socket
import subprocess
import sys
import time
import traceback
from dataclasses import dataclass


@dataclass
class AppConfig:
    exe_name: str
    run_script: str
    default_port: int = 9001
    enable_env: str = "FUNQ_EMBED"
    port_env: str = "FUNQ_EMBED_PORT"
    repo_root: str = ""
    config_file_name: str = "qsdk_gallery.ini"


def _windows_run_script(bin_dir, run_script_name):
    patterns = [
        os.path.join(bin_dir, run_script_name),
        os.path.join(bin_dir, "run_app.bat"),
        os.path.join(bin_dir, "run_*.bat"),
    ]
    for pattern in patterns:
        found = sorted(glob.glob(pattern))
        if found:
            return found[0]
    return None


def _find_in_bin_dir(config, bin_dir):
    if os.name == "nt":
        return _windows_run_script(bin_dir, config.run_script)
    candidate = os.path.join(bin_dir, config.exe_name)
    return candidate if os.path.isfile(candidate) else None


def find_run_script(config, build_dir=None):
    if build_dir:
        build_dir = os.path.abspath(build_dir)
        bin_dir = os.path.join(build_dir, "bin")
        if not os.path.isdir(bin_dir):
            raise SystemExit("找不到构建产物目录: %s" % bin_dir)
        script = _find_in_bin_dir(config, bin_dir)
    else:
        roots = os.path.join(config.repo_root, "build", "*", "bin")
        candidates = []
        for bin_dir in sorted(glob.glob(roots)):
            found = _find_in_bin_dir(config, bin_dir)
            if found:
                candidates.append(found)
        # 多个构建目录共存时取最近一次构建的产物，避免跑到旧二进制
        script = max(candidates, key=os.path.getmtime) if candidates else None
    if not script:
        target = config.run_script if os.name == "nt" else config.exe_name
        raise SystemExit("build 目录下没有 %s，先构建 %s" % (target, config.exe_name))
    return script


def running_instances(exe_name):
    if os.name != "nt":
        try:
            out = subprocess.check_output(
                ["pgrep", "-x", exe_name], stderr=subprocess.DEVNULL).decode("utf-8", "replace")
        except Exception:
            return []
        pids = []
        for line in out.splitlines():
            try:
                pids.append(int(line.strip()))
            except ValueError:
                pass
        return pids
    try:
        out = subprocess.check_output(
            ["tasklist", "/FI", "IMAGENAME eq %s" % exe_name, "/FO", "CSV"],
            stderr=subprocess.STDOUT).decode("mbcs", "replace")
    except Exception:
        return []
    pids = []
    for line in out.splitlines():
        parts = [p.strip('"') for p in line.split('","')]
        if len(parts) >= 2 and parts[0].lower() == exe_name.lower():
            try:
                pids.append(int(parts[1]))
            except ValueError:
                pass
    return pids


def kill_pids(pids):
    if not pids:
        return
    if os.name != "nt":
        for pid in pids:
            try:
                os.kill(pid, signal.SIGTERM)
            except OSError:
                pass
        return
    subprocess.call(["taskkill", "/F"] + sum([["/PID", str(p)] for p in pids], []),
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def kill_instances(exe_name):
    pids = running_instances(exe_name)
    if not pids:
        return
    kill_pids(pids)
    for _ in range(20):
        if not running_instances(exe_name):
            return
        time.sleep(0.2)
    raise SystemExit("旧实例杀不掉：%s" % pids)


def find_listening_pid(port):
    """按监听端口找被测进程 PID，避免并行探针互相误判/误杀。"""
    if os.name != "nt":
        return None
    try:
        out = subprocess.check_output(["netstat", "-ano", "-p", "tcp"],
                                      stderr=subprocess.DEVNULL).decode("mbcs", "replace")
    except Exception:
        return None
    suffix = ":%d" % port
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 5 or parts[0].upper() != "TCP":
            continue
        local, remote, pid_text = parts[1], parts[2], parts[4]
        if local.endswith(suffix) and remote == "0.0.0.0:0" and pid_text.isdigit():
            return int(pid_text)
    return None


def port_open(port, timeout=0.3):
    try:
        with socket.create_connection(("127.0.0.1", port), timeout=timeout):
            return True
    except OSError:
        return False


def wait_port(port, timeout=30.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        if port_open(port):
            return True
        time.sleep(0.3)
    return False


def _isolated_config_path(config, port):
    root = config.repo_root or os.getcwd()
    # 每个端口一份独立目录，文件名保持应用默认名，探针里的路径断言也能复用
    directory = os.path.join(root, "temp", "funq-config", "port-%d" % port)
    os.makedirs(directory, exist_ok=True)
    return os.path.join(directory, config.config_file_name or "qsdk_gallery.ini")


def _app_log_path(config, port, probe_path=None):
    root = config.repo_root or os.getcwd()
    directory = os.path.join(root, "temp", "funq-logs")
    os.makedirs(directory, exist_ok=True)
    stem = os.path.splitext(os.path.basename(probe_path or "app"))[0] or "app"
    return os.path.join(directory, "%s-port%d.log" % (stem, port))


def start_app(run_script, port, config, extra_args=None, log_path=None):
    env = os.environ.copy()
    env[config.enable_env] = "1"
    env[config.port_env] = str(port)
    args = list(extra_args or [])
    if run_script.lower().endswith((".bat", ".cmd")):
        command = ["cmd", "/c", run_script] + args
    else:
        command = [run_script] + args
    log_fh = None
    if log_path:
        os.makedirs(os.path.dirname(log_path), exist_ok=True)
        log_fh = open(log_path, "wb")
    stdout = log_fh if log_fh is not None else subprocess.DEVNULL
    stderr = subprocess.STDOUT if log_fh is not None else subprocess.DEVNULL
    proc = subprocess.Popen(command, cwd=os.path.dirname(run_script) or None, env=env,
                            stdout=stdout, stderr=stderr)
    return proc, log_fh, log_path


def connect_and_report(port, config):
    from .session import connect, flatten

    client = connect(port=port, port_env=config.port_env, pace=False)
    paths = flatten(client.widgets_list())
    print("已连接 127.0.0.1:%d，当前控件 %d 个" % (port, len(paths)))
    return client


def _safe_filename(path):
    safe = path.replace("::", "__")
    for ch in '<>:"/\\|?*':
        safe = safe.replace(ch, "_")
    return safe or "widget"


def _capture_failure_artifacts(config, port, probe_path, config_path, error_text, log_path=None):
    """探针失败时保留现场：异常文本、配置、程序日志、控件树和可见顶层窗口截图。"""
    root = config.repo_root or os.getcwd()
    stem = os.path.splitext(os.path.basename(probe_path or "probe"))[0]
    out_dir = os.path.join(root, "temp", "funq-failures", "%s-port%d" % (stem, port))
    if os.path.isdir(out_dir):
        shutil.rmtree(out_dir, ignore_errors=True)
    os.makedirs(out_dir, exist_ok=True)
    try:
        with io.open(os.path.join(out_dir, "error.txt"), "w", encoding="utf-8") as fh:
            fh.write("probe: %s\nport: %d\n\n%s\n" % (probe_path, port, error_text or ""))
        if config_path and os.path.isfile(config_path):
            shutil.copyfile(config_path, os.path.join(out_dir, "config.ini"))
        if log_path and os.path.isfile(log_path):
            shutil.copyfile(log_path, os.path.join(out_dir, "app.log"))
        if not port_open(port, timeout=0.5):
            raise RuntimeError("端口未监听，无法抓取界面现场")
        from .session import connect, flatten

        client = connect(port=port, port_env=config.port_env, pace=False)
        try:
            with io.open(os.path.join(out_dir, "widgets.json"), "w", encoding="utf-8") as fh:
                json.dump(client.widgets_list(with_properties=True), fh,
                          ensure_ascii=False, indent=2, sort_keys=True)
            grabbed = []
            for path in flatten(client.widgets_list()):
                if "::" in path:
                    continue
                try:
                    widget = client.widget(path=path, wait_active=False, timeout=1.0)
                    if not bool(widget.properties().get("visible", False)):
                        continue
                    blob = widget.grab()
                    if not blob:
                        continue
                    filename = _safe_filename(path) + ".png"
                    with open(os.path.join(out_dir, filename), "wb") as fh:
                        fh.write(blob)
                    grabbed.append(filename)
                except Exception:  # noqa: BLE001 - 单个窗口抓不到不影响其它现场
                    continue
            with io.open(os.path.join(out_dir, "captured.txt"), "w", encoding="utf-8") as fh:
                fh.write("\n".join(grabbed) + "\n")
        finally:
            client.close()
    except Exception as exc:  # noqa: BLE001 - 现场抓取失败不能掩盖原始异常
        try:
            with io.open(os.path.join(out_dir, "capture-error.txt"), "a", encoding="utf-8") as fh:
                fh.write("%s: %s\n" % (type(exc).__name__, exc))
        except OSError:
            pass
    print("失败现场已保存: %s" % out_dir)
    return out_dir


def main(argv=None, config=None):
    if config is None:
        raise SystemExit("funq_kit.launcher.main() 需要 AppConfig")
    parser = argparse.ArgumentParser(description="用内嵌的 funq 服务端起被测程序并执行探针")
    parser.add_argument("--port", type=int, default=config.default_port)
    parser.add_argument("--build", help="构建目录（默认为 build/msvc2019-ninja-*）")
    parser.add_argument("--kill", action="store_true", help="先杀掉在跑的实例")
    parser.add_argument("--probe", help="连接确认后要执行的探针文件")
    parser.add_argument("--skip-if-running", action="store_true",
                        help="已有实例在跑时以 77 退出（ctest 视为 SKIP）")
    parser.add_argument("--stop-after-probe", action="store_true",
                        help="探针结束后停掉本次拉起的实例")
    parser.add_argument("--isolated-config", action="store_true",
                        help="用 temp/funq-config/port-<端口>/<应用默认名>.ini 临时配置启动，不改真实用户 INI")
    parser.add_argument("--timeout", type=float, default=30.0,
                        help="等待端口就绪的秒数")
    args = parser.parse_args(argv)

    if args.kill:
        kill_instances(config.exe_name)
    if port_open(args.port):
        if args.skip_if_running and not args.kill:
            print("端口 %d 已被占用，跳过" % args.port)
            sys.exit(77)
        raise SystemExit("端口 %d 已被占用：可能已经有实例在跑，先 --kill 或换端口" % args.port)

    before_pids = set(running_instances(config.exe_name))
    run_script = find_run_script(config, args.build)
    config_path = None
    extra_args = []
    if args.isolated_config:
        config_path = _isolated_config_path(config, args.port)
        if os.path.exists(config_path):
            os.remove(config_path)
        # 先建空文件：QSettings 会按默认值读取，probe_settings 也会检查配置文件存在
        with open(config_path, "w", encoding="utf-8"):
            pass
        extra_args = ["--config", config_path]
        print("临时配置: %s" % config_path)
    log_path = _app_log_path(config, args.port, args.probe)
    app_process, log_fh, log_path = start_app(run_script, args.port, config, extra_args, log_path=log_path)
    if not wait_port(args.port, args.timeout):
        pid = find_listening_pid(args.port)
        if pid:
            kill_pids([pid])
        if log_fh is not None:
            try:
                log_fh.close()
            except OSError:
                pass
        message = "等了 %.0f 秒端口仍未就绪：看程序是否崩了（程序日志: %s）" % (args.timeout, log_path)
        if args.probe:
            _capture_failure_artifacts(config, args.port, os.path.abspath(args.probe), config_path,
                                       message, log_path)
        raise SystemExit(message)
    app_pid = find_listening_pid(args.port)

    client = connect_and_report(args.port, config)
    failure_dir = None

    try:
        if args.probe:
            client.close()
            os.environ[config.port_env] = str(args.port)
            probe = os.path.abspath(args.probe)
            if not os.path.isfile(probe):
                raise SystemExit("探针不存在: %s" % probe)
            print("执行探针: %s" % probe)
            with open(probe, "rb") as fh:
                code = compile(fh.read(), probe, "exec")
            try:
                exec(code, {"__name__": "__main__", "__file__": probe})
            except SystemExit as exc:
                if exc.code in (None, 0):
                    raise
                failure_dir = _capture_failure_artifacts(config, args.port, probe, config_path,
                                                         traceback.format_exc(), log_path)
                raise
            except BaseException:
                failure_dir = _capture_failure_artifacts(config, args.port, probe, config_path,
                                                         traceback.format_exc(), log_path)
                raise
    finally:
        if args.stop_after_probe:
            if os.name != "nt" and app_process is not None:
                # 非 Windows 直接拉起被测程序，用 Popen 句柄确保进程退出并被回收
                if app_process.poll() is None:
                    print("停止本次拉起的实例: [%d]" % app_process.pid)
                    kill_pids([app_process.pid])
                    try:
                        app_process.wait(timeout=3.0)
                    except Exception:
                        try:
                            app_process.kill()
                            app_process.wait(timeout=3.0)
                        except Exception:
                            pass
            elif app_pid:
                print("停止本次拉起的实例: [%d]" % app_pid)
                kill_pids([app_pid])
            else:
                started = sorted(set(running_instances(config.exe_name)) - before_pids)
                if started:
                    print("停止本次拉起的实例: %s" % started)
                    kill_pids(started)
        if log_fh is not None:
            try:
                log_fh.close()
            except OSError:
                pass
        if failure_dir and log_path and os.path.isfile(log_path):
            try:
                shutil.copyfile(log_path, os.path.join(failure_dir, "app.log"))
            except OSError:
                pass
        if config_path is not None and args.stop_after_probe:
            try:
                os.remove(config_path)
            except OSError:
                pass
