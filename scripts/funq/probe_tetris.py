"""俄罗斯方块自动对局探针：读状态 -> 本地算落点 -> 发键盘，验证 funq 能玩。

用固定种子开局，按“聚合高度 / 消行 / 空洞 / 起伏”的经典权重挑落点，
每一步只通过键盘事件驱动，不调用游戏内部方法。
"""

import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import funq_common  # noqa: E402

SEED = 20261212
MAX_PIECES = 20

# 与模型一致的 4x4 方块掩码（bit = row * 4 + col）
BASE_MASKS = {
    "I": 0x00F0,
    "O": 0x0033,
    "T": 0x0072,
    "S": 0x0036,
    "Z": 0x0063,
    "J": 0x0071,
    "L": 0x0074,
}


def rotate_cw(mask):
    result = 0
    for row in range(4):
        for col in range(4):
            if mask & (1 << ((3 - col) * 4 + row)):
                result |= 1 << (row * 4 + col)
    return result


def rotations(piece):
    masks = [BASE_MASKS[piece]]
    for _ in range(3):
        masks.append(BASE_MASKS[piece] if piece == "O" else rotate_cw(masks[-1]))
    return masks


def cells_of(mask):
    return [(row, col) for row in range(4) for col in range(4)
            if mask & (1 << (row * 4 + col))]


def collides(grid, cells, x, y):
    for row, col in cells:
        by = y + row
        bx = x + col
        if bx < 0 or bx >= 10 or by >= 20:
            return True
        if by >= 0 and grid[by][bx] != "0":
            return True
    return False


def evaluate(grid, cells, x):
    if collides(grid, cells, x, 0):
        return None
    y = 0
    while not collides(grid, cells, x, y + 1):
        y += 1

    placed = [list(row) for row in grid]
    for row, col in cells:
        placed[y + row][x + col] = "X"

    remaining = [row for row in placed if "0" in row]
    cleared = 20 - len(remaining)
    while len(remaining) < 20:
        remaining.insert(0, ["0"] * 10)

    heights = []
    holes = 0
    for col in range(10):
        first = None
        for row in range(20):
            if remaining[row][col] != "0":
                first = row
                break
        if first is None:
            heights.append(0)
            continue
        heights.append(20 - first)
        for row in range(first + 1, 20):
            if remaining[row][col] == "0":
                holes += 1

    aggregate = sum(heights)
    bumpiness = sum(abs(heights[i] - heights[i + 1]) for i in range(9))
    score = (-0.51 * aggregate + 0.76 * cleared
             - 0.36 * holes - 0.18 * bumpiness)
    return score


def plan(state):
    masks = rotations(state["piece"])
    grid = state["rows"]
    best = None
    for rotation, mask in enumerate(masks):
        cells = cells_of(mask)
        for x in range(0, 8):
            score = evaluate(grid, cells, x)
            if score is None:
                continue
            if best is None or score > best[0]:
                best = (score, rotation, x)
    return best


def send_keys(board, keys):
    """按 4 键一块发送；QKeySequence 最多 4 个组合键，最后一块带硬降。"""
    for start in range(0, len(keys), 4):
        chunk = keys[start:start + 4]
        board.shortcut(",".join(chunk))
        time.sleep(0.45)


def main():
    client = funq_common.connect()
    paths = funq_common.flatten(client.widgets_list())
    tabs = client.widget(path=next(p for p in paths if p.endswith("main-tabs")))
    if "俄罗斯方块" not in tabs.tab_texts():
        raise SystemExit("标签页里没有俄罗斯方块")
    tabs.set_current_tab("俄罗斯方块")
    time.sleep(0.4)

    paths = funq_common.flatten(client.widgets_list())
    board = client.widget(path=next(p for p in paths if p.endswith("tetris-board")))
    board.call_slot("StartWithSeed", SEED)
    time.sleep(0.3)

    for index in range(MAX_PIECES):
        state = json.loads(board.properties()["state"])
        print("piece %d: %s rot=%d x=%d score=%d lines=%d"
              % (index + 1, state["piece"], state["rotation"], state["x"],
                 state["score"], state["lines"]))
        if state["over"]:
            raise SystemExit("游戏在自动对局中结束（第 %d 块）" % (index + 1))

        choice = plan(state)
        if choice is None:
            raise SystemExit("找不到合法落点")
        _, rotation, target_x = choice

        # QKeySequence 最多容纳 4 个组合键，键序列要分块；每块之间等
        # shortcut 的按下/释放流程跑完，避免两条命令交错丢键
        delta = target_x - state["x"]
        keys = ["Up"] * rotation
        keys += ["Left"] * (-delta) if delta < 0 else ["Right"] * delta
        keys.append("Space")
        send_keys(board, keys)
        time.sleep(0.25)

    state = json.loads(board.properties()["state"])
    print("final: score=%d lines=%d level=%d over=%d"
          % (state["score"], state["lines"], state["level"], state["over"]))
    if state["over"]:
        raise SystemExit("自动对局结束时仍在游戏结束状态")
    if state["score"] <= 0:
        raise SystemExit("分数没有增长")
    if state["lines"] <= 0:
        raise SystemExit("自动对局没有消行")
    print("TETRIS OK")


if __name__ == "__main__":
    main()
