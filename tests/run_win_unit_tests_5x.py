"""重复验证脚本：Windows 本地构建目录跑 5 遍 C++ 单元测试（排除 funq_* UI 探针）。"""

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build" / "msvc2019-ninja-x86-relwithdebinfo"
ROUNDS = 5
FILTER = "^funq_"

LIST_CMD = ["ctest", "--test-dir", str(BUILD), "-N", "-E", FILTER]
RUN_CMD = [
    "ctest",
    "--test-dir", str(BUILD),
    "--output-on-failure",
    "-E", FILTER,
    "--timeout", "60",
]


def test_names():
    result = subprocess.run(LIST_CMD, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode != 0:
        raise SystemExit("Windows 列出测试失败:\n%s" % result.stdout)
    names = []
    for line in result.stdout.splitlines():
        if line.strip().startswith("Test #"):
            names.append(line.split(":", 1)[1].strip())
    if not names:
        raise SystemExit("Windows 没有选中任何单元测试:\n%s" % result.stdout)
    return names


def main():
    names = test_names()
    print("[windows] 单元测试 %d 个: %s" % (len(names), ", ".join(names)), flush=True)
    failures = []
    for round_no in range(1, ROUNDS + 1):
        print("=== windows round %d/%d ===" % (round_no, ROUNDS), flush=True)
        result = subprocess.run(RUN_CMD, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if result.returncode != 0:
            print(result.stdout)
            failures.append((round_no, result.returncode))
            continue
        summary = [line.strip() for line in result.stdout.splitlines() if "tests passed" in line]
        print("  %s" % (summary[-1] if summary else "ok"), flush=True)
    if failures:
        print("WINDOWS FAILURES: %r" % failures)
        sys.exit(1)
    print("WINDOWS ALL OK: %d tests x %d" % (len(names), ROUNDS))


if __name__ == "__main__":
    main()
