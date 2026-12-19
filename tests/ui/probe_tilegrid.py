"""磁贴网格探针：验证多尺寸磁贴、自动/自由布局切换、拖拽重排与调试覆盖。"""

import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402
from funq_kit.session import check, wait_for  # noqa: E402


client = funq_common.connect()
funq_common.ensure_page(client, "磁贴网格")
time.sleep(0.6)

canvas = client.widget(alias="tile_grid_canvas", wait_active=False)
status = client.widget(alias="tile_grid_status", wait_active=False)
check(wait_for(lambda: bool(canvas.properties().get("visible"))), "磁贴网格画布不可见")
check(int(canvas.properties().get("tileCount")) == 7,
      "磁贴数量不对: %r" % canvas.properties().get("tileCount"))
check(bool(canvas.properties().get("editEnabled")), "默认应允许拖拽")
check(bool(canvas.properties().get("autoLayout")), "默认应为自动排列")
check(bool(canvas.properties().get("showBaseGrid")), "默认应显示基础网格")
check(not bool(canvas.properties().get("showJudgeGrid")), "默认不应显示判定网格")
check(not bool(canvas.properties().get("showOccupiedGrid")), "默认不应显示已占网格")
check(int(canvas.properties().get("dropStyle")) == 0, "默认落点样式应为填充色块")


def center(alias):
    props = client.widget(alias=alias, wait_active=False).properties()
    return int(props["x"] + props["width"] / 2), int(props["y"] + props["height"] / 2)


def drag_tile(src_alias, dest_pos):
    client.widget(alias=src_alias, wait_active=False).drag_n_drop(dest_widget=canvas, dest_pos=dest_pos)


# --- 点击磁贴回显 ---
client.widget(alias="tile_grid_donut", wait_active=False).click()
check(wait_for(lambda: "TileClicked" in (status.properties().get("text") or "")
               and "环形" in (status.properties().get("text") or "")),
      "磁贴点击未回显: %r" % status.properties().get("text"))

# --- 自动排列：拖到自身无效，回滚并保持原位 ---
dx, dy = center("tile_grid_donut")
drag_tile("tile_grid_donut", (dx + 24, dy))
check(wait_for(lambda: "TileMoveRejected" in (status.properties().get("text") or "")
               and "环形" in (status.properties().get("text") or "")),
      "自动排列拖到自身应回滚: %r" % status.properties().get("text"))
print("  自动排列无效落点回滚正常")

# --- 自动排列：把大磁贴拖到主题磁贴上，重排顺序 ---
tx, ty = center("tile_grid_theme")
drag_tile("tile_grid_hero", (tx, ty))
check(wait_for(lambda: "TileMoved" in (status.properties().get("text") or "")
               and "磁贴网格" in (status.properties().get("text") or "")),
      "自动排列拖拽重排失败: %r" % status.properties().get("text"))
print("  自动排列拖拽重排正常")

# --- 切到自由布局：交换两个 1x1 磁贴 ---
auto_switch = client.widget(alias="tile_grid_auto_switch", wait_active=False)
auto_switch.click()
check(wait_for(lambda: canvas.properties().get("autoLayout") is False), "自动排列开关未切到自由布局")
sx, sy = center("tile_grid_settings")
drag_tile("tile_grid_donut", (sx, sy))
check(wait_for(lambda: "TileMoved" in (status.properties().get("text") or "")
               and "环形" in (status.properties().get("text") or "")),
      "自由布局交换磁贴失败: %r" % status.properties().get("text"))
# 交换后再拖一次应能恢复
sx, sy = center("tile_grid_settings")
drag_tile("tile_grid_donut", (sx, sy))
check(wait_for(lambda: "TileMoved" in (status.properties().get("text") or "")
               and "环形" in (status.properties().get("text") or "")),
      "自由布局再次交换失败: %r" % status.properties().get("text"))
print("  自由布局交换磁贴正常")

auto_switch.click()
check(wait_for(lambda: canvas.properties().get("autoLayout") is True), "自动排列开关未恢复")

# --- 调试覆盖开关与落点样式 ---
base_switch = client.widget(alias="tile_grid_base_switch", wait_active=False)
base_switch.click()
check(wait_for(lambda: canvas.properties().get("showBaseGrid") is False), "基础网格未关闭")
base_switch.click()
check(wait_for(lambda: canvas.properties().get("showBaseGrid") is True), "基础网格未恢复")

judge_switch = client.widget(alias="tile_grid_judge_switch", wait_active=False)
judge_switch.click()
check(wait_for(lambda: canvas.properties().get("showJudgeGrid") is True), "判定网格未开启")
judge_switch.click()
check(wait_for(lambda: canvas.properties().get("showJudgeGrid") is False), "判定网格未关闭")

occupied_switch = client.widget(alias="tile_grid_occupied_switch", wait_active=False)
occupied_switch.click()
check(wait_for(lambda: canvas.properties().get("showOccupiedGrid") is True), "已占网格未开启")
occupied_switch.click()
check(wait_for(lambda: canvas.properties().get("showOccupiedGrid") is False), "已占网格未关闭")

drop_style = client.widget(alias="tile_grid_drop_style", wait_active=False)
for index in (1, 2, 0):
    drop_style.set_property("currentIndex", index)
    check(wait_for(lambda idx=index: int(canvas.properties().get("dropStyle")) == idx),
          "落点样式未切到 %d: %r" % (index, canvas.properties().get("dropStyle")))

edit_switch = client.widget(alias="tile_grid_edit_switch", wait_active=False)
edit_switch.click()
check(wait_for(lambda: canvas.properties().get("editEnabled") is False), "拖拽开关未关闭")
edit_switch.click()
check(wait_for(lambda: canvas.properties().get("editEnabled") is True), "拖拽开关未恢复")
print("  调试覆盖与落点样式正常")

print("TILEGRID OK")
