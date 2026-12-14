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
        # 演示要看清每一步：涟漪本身 0.9 秒，步间隔取它的两倍多，
        # 先看完这一下、脑子反应过来，下一步再开始，否则动作连成一片
        self.delay = 2.2 if slow else 0.05
        self.bridge = None
        self.step = 0

    def report(self, text):
        self.step += 1
        # 控制台直接跑时也有东西看；被应用按钮拉起时同一行还会打到浮层
        print("%d. %s" % (self.step, text), flush=True)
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

    def pick_combo(self, alias, index):
        # 真的点两下：先点开下拉框，再点列表里那一项。
        # 下拉列表是独立顶层窗口，路径挂在该 combo 下面
        combo = self.client.widget(alias=alias)
        combo.click()
        time.sleep(0.45)
        view = self.client.widget(path=combo.path + "::QComboBoxPrivateContainer::QComboBoxListView",
                                  wait_active=False, timeout=3.0)
        entries = view.model().items().items
        target = next(e for e in entries if e.row == index)
        view.click_item(target)
        time.sleep(0.45)

    def tab_position_name(self):
        # 标签位置以界面为准：标题栏里挂的就是顶部，侧栏里挂的就是左侧。
        # 设置页的下拉框不会跟着别处改的配置自动刷新，读它不可靠
        paths = funq_common.flatten(self.client.widgets_list())
        return "左侧" if any(p.endswith("tab-side-panel") for p in paths) else "顶部"

    def main_tabs(self):
        paths = funq_common.flatten(self.client.widgets_list())
        return self.client.widget(path=next(p for p in paths if p.endswith("main-tabs")))

    def click_tab(self, title):
        # 用鼠标点标签，而不是直接改 currentIndex：
        # 演示要看到"手点在哪"，涟漪才会落在标签上。
        # 标签条不对外暴露 tabRect，所以向主窗口要一下几何。
        tabs = self.main_tabs()
        index = tabs.tab_texts().index(title)
        rect = self.client.widget(path="MainWindow", wait_active=False).call_slot("TabRect", index)
        center = (rect["x"] + rect["width"] // 2, rect["y"] + rect["height"] // 2)
        # 零距离拖拽＝在这一点上按下再松开，funq 没有"按坐标点击"的命令
        tabs.drag_n_drop(center, tabs, center)

    def run(self):
        # 浮层只有在应用里点过「运行自动化演示」才存在。控制台直接跑没有它，
        # 找不到就退回纯控制台输出，不该因此失败
        try:
            self.bridge = self.client.widget(alias="funq_demo_hud", wait_active=False, timeout=2.0)
        except Exception:
            self.bridge = None
            print("没找到演示浮层，进度只打在这个控制台里", flush=True)
        self.report("连上应用，开始驱动")

        self.click_tab("控件工具箱")
        self.report("点「控件工具箱」标签")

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

        self.click_tab("Toast 浮层")
        self.report("点「Toast 浮层」标签")
        self.client.widget(alias="toast_info_button").click()
        time.sleep(0.5)
        overlay = self.client.widget(alias="toast_overlay", wait_active=False)
        if not overlay.properties().get("visible"):
            raise SystemExit("点 Toast 按钮后浮层没有出现")
        self.report("点 Toast 按钮：浮层已出现，等待自动消失")
        time.sleep(1.2)

        self.click_tab("俄罗斯方块")
        self.report("点「俄罗斯方块」标签")
        state = self.client.widget(alias="tetris_board").properties().get("state")
        if not state:
            raise SystemExit("读不到棋盘状态")
        self.report("读棋盘状态：%d 字节" % len(str(state)))

        self.click_tab("设置")
        self.report("点「设置」标签")

        # 外观三项演示：切过去停一拍让人看清，再切回来。
        # 用 try/finally 保证探针中途失败也不会把用户的配色和布局留在改过的状态
        theme = self.client.widget(alias="settings_theme", wait_active=False)
        accent = self.client.widget(alias="settings_accent", wait_active=False)
        position = self.client.widget(alias="settings_tab_position", wait_active=False)
        theme_before = bool(theme.properties().get("checked"))
        accent_before = accent.properties().get("currentIndex")
        position_before = position.properties().get("currentIndex")
        try:
            theme.click()
            time.sleep(0.45)
            self.report("主题切到「%s」" % ("深色" if theme.properties().get("checked") else "浅色"))

            accent_count = accent.properties().get("count") or 1
            self.pick_combo("settings_accent", (accent_before + 3) % accent_count)
            self.report("强调色换到「%s」" % accent.properties().get("currentText"))

            # 标签位置两种切法：先点标题栏那个按钮（带涟漪），再用设置页下拉
            was = self.tab_position_name()
            layout_button = self.client.widget(alias="layout_button")
            layout_button.click()
            time.sleep(1.0)
            now = self.tab_position_name()
            if now == was:
                raise SystemExit("点布局按钮后标签位置没有变化")
            self.report("点标题栏按钮，标签从「%s」切到「%s」" % (was, now))
            layout_button = self.client.widget(alias="layout_button")
            layout_button.click()
            time.sleep(1.0)
            if self.tab_position_name() != was:
                raise SystemExit("再点一次没有切回原位置")

            self.pick_combo("settings_tab_position", 1 - position_before)
            time.sleep(0.8)
            self.report("设置页下拉切到「%s」" % self.tab_position_name())
        finally:
            position.set_property("currentIndex", position_before)
            accent.set_property("currentIndex", accent_before)
            theme.set_property("checked", theme_before)
            time.sleep(0.8)

        self.report("外观已还原成原样，演示结束")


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
