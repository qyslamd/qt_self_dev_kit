"""一键演示探针：应用内的按钮拉起它，它反过来驱动应用。

和应用里的 FunqDemoRunner 配合：

    python probe_demo.py --port 9040 [--delay-action 0.9]

每做一个动作（点控件、切标签）就通过 funq 调浮层（funq-demo-hud）的 reportStatus
报一行进度，然后停 --delay-action 秒再走下一个动作。演示通过设置页控件切换外观，
会写当前配置文件，结束时在 finally 中恢复原值；ctest 下配置文件已隔离。
"""

import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common
from funq_kit.widgets import select_combo_row  # noqa: E402


class Demo:
    def __init__(self, port, delay_action):
        # 演示已有 --delay-action 控制节奏，不再叠加点击涟漪的自动等待
        self.client = funq_common.connect(port, pace=False)
        # 动作之间的停顿：默认 0.9 秒，约等于一次点击涟漪，
        # 先看完这一下再走下一个动作，否则动作连成一片
        self.delay = delay_action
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

    def pause(self):
        # 动作之后的统一停顿：演示节奏只由 --delay-action 决定
        time.sleep(self.delay)

    def act(self, target, note=None):
        # 点一下控件、报一行、停一拍。点击类动作都走这里，
        # 免得延时散在各个调用点，漏掉一处动作就贴成一串
        target.click()
        if note is not None:
            self.report(note)
        self.pause()

    @staticmethod
    def click_count(widget):
        # 「点击次数：N」里只留数字
        digits = "".join(ch for ch in str(widget.properties().get("text")) if ch.isdigit())
        return int(digits) if digits else -1

    def pick_combo(self, alias, index):
        # 真的点两下：先点开下拉框，再点列表里那一项（通用逻辑在 funq_kit）
        select_combo_row(self.client, self.client.widget(alias=alias), index)

    def pick_segmented(self, alias, index):
        # 分段控件按段中心点一下；主题/标签位置这类三态切换都走这里
        widget = self.client.widget(alias=alias, wait_active=False)
        props = widget.properties()
        width, height = props.get("width"), props.get("height")
        count = int(props.get("count") or 3)
        x = int(width * (index + 0.5) / count)
        y = height // 2
        widget.drag_n_drop(src_pos=(x, y), dest_pos=(x, y))

    def pick_accent(self, index):
        # 主题色是色块网格，直接点击对应的色块按钮
        suffix = "::settings-accent-swatch-%d" % index
        path = next((p for p in funq_common.flatten(self.client.widgets_list()) if p.endswith(suffix)), None)
        if path is None:
            raise SystemExit("找不到主题色色块: %s" % suffix)
        self.client.widget(path=path).click()

    def tab_position_name(self):
        # 标签位置以窗口状态为准：设置页的下拉框不会跟着别处改的配置自动刷新，读它不可靠
        pos = self.client.widget(alias="window", wait_active=False).properties().get("tabPosition")
        return {"top": "顶部", "left": "左侧", "right": "右侧"}.get(pos, "顶部")

    def main_tabs(self):
        paths = funq_common.flatten(self.client.widgets_list())
        return self.client.widget(path=next(p for p in paths if p.endswith("main-tabs")))

    def click_tab(self, title, note=None):
        # 用鼠标点标签，而不是直接改 currentIndex：
        # 演示要看到"手点在哪"，涟漪才会落在标签上。
        # 标签条不对外暴露 tabRect，所以向主窗口要一下几何。
        tabs = self.main_tabs()
        index = tabs.tab_texts().index(title)
        rect = self.client.widget(path="MainWindow", wait_active=False).call_slot("TabRect", index)
        center = (rect["x"] + rect["width"] // 2, rect["y"] + rect["height"] // 2)
        # 零距离拖拽＝在这一点上按下再松开，funq 没有"按坐标点击"的命令
        tabs.drag_n_drop(center, tabs, center)
        if note is not None:
            self.report(note)
        self.pause()

    def run(self):
        # 页面是按需创建的：先从首页打开演示要切到的页，标签条里才会有这些标签；
        # 正常用户点首页卡片也是这个路径。最后回到设置页作为演示起点
        for title in ("控件库", "俄罗斯方块"):
            funq_common.ensure_page(self.client, title)
        funq_common.ensure_page(self.client, "设置")

        # 浮层只有在应用里点过「运行自动化演示」才存在。控制台直接跑没有它，
        # 找不到就退回纯控制台输出，不该因此失败
        try:
            self.bridge = self.client.widget(alias="funq_demo_hud", wait_active=False, timeout=2.0)
        except Exception:
            self.bridge = None
            print("没找到演示浮层，进度只打在这个控制台里", flush=True)
        self.report("连上应用，开始驱动")
        self.pause()

        self.click_tab("控件库", "点「控件库」标签")
        funq_common.select_control(self.client, "md3-switch")

        # 需要读回来校验的动作不能交给 act()：手写 click -> 校验 -> 报一行 -> 停一拍
        switch = self.client.widget(alias="controls_md3_switch_preview")
        before = switch.properties().get("checked")
        switch.click()
        after = switch.properties().get("checked")
        if after == before:
            raise SystemExit("点开关后 checked 没有变化：%s" % after)
        self.report("点开关：checked %s -> %s，再点回来" % (before, after))
        self.pause()
        self.act(switch)

        # 计数是页面里的内存状态，第二次演示时已经不是 0 了，只能比增量
        funq_common.select_control(self.client, "md3-button")
        value = self.client.widget(alias="controls_md3_button_count")
        before_count = self.click_count(value)
        self.client.widget(alias="controls_md3_button_preview").click()
        after_count = self.click_count(value)
        if after_count != before_count + 1:
            raise SystemExit("点「主要操作」后计数没有加一：%s -> %s" % (before_count, after_count))
        self.report("点「主要操作」：点击次数 %s -> %s" % (before_count, after_count))
        self.pause()

        # Toast 浮层演示也在控件库里，切到 Toast 预览后点信息提示按钮
        # 0.5 是等浮层出现再读 visible，属于状态等待，不跟着 --delay-action 走
        funq_common.select_control(self.client, "toast")
        self.client.widget(alias="controls_toast_info").click()
        time.sleep(0.5)
        overlay = self.client.widget(alias="toast_overlay", wait_active=False)
        if not overlay.properties().get("visible"):
            raise SystemExit("点 Toast 按钮后浮层没有出现")
        self.report("点 Toast 按钮：浮层已出现，等待自动消失")
        self.pause()
        # Toast 默认活 2.2 秒，等它自己消失再走；这是产品时长，不是节奏参数
        time.sleep(1.2)

        self.click_tab("俄罗斯方块", "点「俄罗斯方块」标签")
        state = self.client.widget(alias="tetris_board").properties().get("state")
        if not state:
            raise SystemExit("读不到棋盘状态")
        self.report("读棋盘状态：%d 字节" % len(str(state)))
        self.pause()

        self.click_tab("设置", "点「设置」标签")
        # 设置页可能停在调试/配置分类，先切回外观，否则主题色色块在隐藏页里点不到
        self.act(self.client.widget(alias="settings_nav_appearance"), "切到设置页「外观」分类")

        # 外观三项演示：切过去停一拍让人看清，再切回来。
        # 用 try/finally 保证探针中途失败也不会把用户的配色和布局留在改过的状态
        theme = self.client.widget(alias="settings_theme", wait_active=False)
        accent = self.client.widget(alias="settings_accent", wait_active=False)
        position = self.client.widget(alias="settings_tab_position", wait_active=False)
        theme_before = int(theme.properties().get("currentIndex"))
        accent_before = accent.properties().get("currentIndex")
        accent_hex_before = accent.properties().get("currentHex")
        position_before = position.properties().get("currentIndex")
        try:
            # 主题三态：点对应分段（系统 / 亮色 / 暗色），从当前态切到另一种
            theme_target = 1 if theme_before != 1 else 2
            w = self.client.widget(alias="settings_theme", wait_active=False)
            tw, th = w.properties().get("width"), w.properties().get("height")
            tx = int(tw * (theme_target + 0.5) / 3)
            ty = th // 2
            w.drag_n_drop(src_pos=(tx, ty), dest_pos=(tx, ty))
            time.sleep(0.5)
            names = ("系统", "亮色", "暗色")
            now_index = int(theme.properties().get("currentIndex"))
            if now_index != theme_target:
                raise SystemExit("点主题分段后 currentIndex=%r，期望 %d" % (now_index, theme_target))
            self.report("主题切到「%s」" % names[now_index])
            self.pause()

            accent_count = accent.properties().get("count") or 1
            self.pick_accent((accent_before + 3) % accent_count)
            self.report("主题色换到「%s」" % accent.properties().get("currentText"))
            self.pause()

            # 标签位置两种切法：先点标题栏三个布局图标，再用设置页分段（图标 + 文字）
            was_pos = self.client.widget(alias="window", wait_active=False).properties().get("tabPosition")
            was = self.tab_position_name()
            was_index = funq_common.TAB_POSITION_INDEX.get(was_pos, 0)
            target_layout = (was_index + 1) % 3
            funq_common.click_segmented(self.client, "layout_button", target_layout)
            time.sleep(1.0)
            now = self.tab_position_name()
            if now == was:
                raise SystemExit("点标题栏布局图标后标签位置没有变化")
            settings_position = self.client.widget(alias="settings_tab_position", wait_active=False)
            if int(settings_position.properties().get("currentIndex")) != target_layout:
                raise SystemExit("标题栏切换标签位置后设置页分段没有同步")
            self.report("点标题栏布局图标，标签从「%s」切到「%s」" % (was, now))
            self.pause()
            funq_common.click_segmented(self.client, "layout_button", was_index)
            time.sleep(1.0)
            if self.tab_position_name() != was:
                raise SystemExit("点标题栏布局图标没有切回原位置")
            self.pause()

            target_pos = (position_before + 1) % 3
            self.pick_segmented("settings_tab_position", target_pos)
            time.sleep(0.8)
            if int(position.properties().get("currentIndex")) != target_pos:
                raise SystemExit("点标签位置分段后 currentIndex=%r，期望 %d"
                                 % (position.properties().get("currentIndex"), target_pos))
            layout_switch = self.client.widget(alias="layout_button", wait_active=False)
            if int(layout_switch.properties().get("currentIndex")) != target_pos:
                raise SystemExit("设置页切换标签位置后标题栏图标没有同步")
            self.report("设置页分段切到「%s」" % self.tab_position_name())
            self.pause()
        finally:
            position.set_property("currentIndex", position_before)
            if accent_hex_before:
                accent.set_property("currentHex", accent_hex_before)
            else:
                accent.set_property("currentIndex", accent_before)
            theme.set_property("currentIndex", theme_before)
            time.sleep(0.8)

        self.report("外观已还原成原样，演示结束")


def delay_seconds(text):
    # 负数会被 time.sleep 直接抛 ValueError，在 argparse 阶段就挡掉
    value = float(text)
    if value < 0:
        raise argparse.ArgumentTypeError("延迟不能为负数")
    return value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=0, help="内嵌服务端端口")
    parser.add_argument("--delay-action", type=delay_seconds, default=0.9,
                        help="每个动作之后的停顿秒数，默认 0.9（约等于一次点击涟漪）")
    args = parser.parse_args()

    port = args.port or int(os.environ.get("QSDK_FUNQ_PORT", os.environ.get("QWIDGET_FUNQ_PORT", "0")) or 0) or None
    Demo(port, args.delay_action).run()
    print("DEMO OK")


if __name__ == "__main__":
    main()
