"""重复验证脚本：WSL Ubuntu 构建目录跑 5 遍 C++ 单元测试（排除 funq_* UI 探针）。"""

import subprocess
import sys

WSL_REPO = "/home/zhou/works/qt_self_dev_kit"
WSL_BUILD = "build/linux-relwithdebinfo"
ROUNDS = 5
FILTER = "^funq_"


def run_in_wsl(shell_command):
    return subprocess.run(
        ["wsl.exe", "-d", "Ubuntu", "--", "bash", "-lc", shell_command],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )


def test_names():
    command = "cd %s && ctest --test-dir %s -N -E '%s'" % (WSL_REPO, WSL_BUILD, FILTER)
    result = run_in_wsl(command)
    if result.returncode != 0:
        raise SystemExit("WSL 列出测试失败:\n%s" % result.stdout)
    names = []
    for line in result.stdout.splitlines():
        if line.strip().startswith("Test #"):
            names.append(line.split(":", 1)[1].strip())
    if not names:
        raise SystemExit("WSL 没有选中任何单元测试:\n%s" % result.stdout)
    return names


def main():
    names = test_names()
    print("[wsl] 单元测试 %d 个: %s" % (len(names), ", ".join(names)), flush=True)
    failures = []
    for round_no in range(1, ROUNDS + 1):
        print("=== wsl round %d/%d ===" % (round_no, ROUNDS), flush=True)
        command = (
            "cd %s && ctest --test-dir %s --output-on-failure -E '%s' --timeout 60"
            % (WSL_REPO, WSL_BUILD, FILTER)
        )
        result = run_in_wsl(command)
        if result.returncode != 0:
            print(result.stdout)
            failures.append((round_no, result.returncode))
            continue
        summary = [line.strip() for line in result.stdout.splitlines() if "tests passed" in line]
        print("  %s" % (summary[-1] if summary else "ok"), flush=True)
    if failures:
        print("WSL FAILURES: %r" % failures)
        sys.exit(1)
    print("WSL ALL OK: %d tests x %d" % (len(names), ROUNDS))


if __name__ == "__main__":
    main()
