"""一键演示探针：应用内的按钮拉起它，它反过来驱动应用。

和应用里的 FunqDemoRunner 配合：

    python probe_demo.py --port 9040 [--slow]

每走一步都通过 funq 调浮层（funq-demo-hud）的 reportStatus，
右下角浮层里的进度据此一行行往下走。脚本只动内存里的控件状态，
不写配置文件，演示失败也不会留下痕迹。
"""

import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common


class Demo:
    def __init__(self, port, slow):
        self.client = funq_common.connect(port)
        # 演示要看清楚每一步，回归测试不需要
        self.delay = 0.6 if slow else 0.05
        self.bridge = None
        self.step = 0

    def report(self, text):
        self.step += 1
        if self.bridge is not None:
            try:
                self.bridge.call_slot("reportStatus", {"index": self.step, "text": text})
            except Exception:
                # 回传失败不该拖垮演示本身，界面看不到进度而已
                pass
        time.sleep(self.delay)

    @staticmethod
    def click_count(widget):
        # 「点击次数：N」里只留数字
        digits = "".join(ch for ch in str(widget.properties().get("text")) if ch.isdigit())
        return int(digits) if digits else -1

    def main_tabs(self):
        paths = funq_common.flatten(self.client.widgets_list())
        return self.client.widget(path=next(p for p in paths if p.endswith("main-tabs")))

    def run(self):
        self.bridge = self.client.widget(alias="funq_demo_hud", wait_active=False)
        self.report("连上应用，开始驱动")

        tabs = self.main_tabs()

        tabs.set_current_tab("控件工具箱")
        self.report("切到「控件工具箱」")

        switch = self.client.widget(alias="toolbox_switch")
        before = switch.properties().get("checked")
        switch.click()
        after = switch.properties().get("checked")
        if after == before:
            raise SystemExit("点开关后 checked 没有变化：%s" % after)
        self.report("点开关：checked %s -> %s，再点回来" % (before, after))
        switch.click()

        # 计数是页面里的内存状态，第二次演示时已经不是 0 了，只能比增量
        value = self.client.widget(alias="toolbox_value")
        before_count = self.click_count(value)
        self.client.widget(alias="toolbox_primary").click()
        after_count = self.click_count(value)
        if after_count != before_count + 1:
            raise SystemExit("点「主要操作」后计数没有加一：%s -> %s" % (before_count, after_count))
        self.report("点「主要操作」：点击次数 %s -> %s" % (before_count, after_count))

        tabs.set_current_tab("Toast 浮层")
        self.report("切到「Toast 浮层」")
        self.client.widget(alias="toast_info_button").click()
        time.sleep(0.5)
        overlay = self.client.widget(alias="toast_overlay", wait_active=False)
        if not overlay.properties().get("visible"):
            raise SystemExit("点 Toast 按钮后浮层没有出现")
        self.report("点 Toast 按钮：浮层已出现，等待自动消失")
        time.sleep(1.2)

        tabs.set_current_tab("俄罗斯方块")
        self.report("切到「俄罗斯方块」")
        state = self.client.widget(alias="tetris_board").properties().get("state")
        if not state:
            raise SystemExit("读不到棋盘状态")
        self.report("读棋盘状态：%d 字节" % len(str(state)))

        tabs.set_current_tab("设置")
        self.report("切回设置页：演示结束")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=0, help="内嵌服务端端口")
    parser.add_argument("--slow", action="store_true", help="每步放慢，方便演示")
    args = parser.parse_args()

    port = args.port or int(os.environ.get("QWIDGET_FUNQ_PORT", "0")) or None
    Demo(port, args.slow).run()
    print("DEMO OK")


if __name__ == "__main__":
    main()
