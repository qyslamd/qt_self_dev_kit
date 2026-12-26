"""视觉回归辅助：抓图 PNG 解码、像素对比、基准图读写与失败 diff 留档。

只依赖 Python 标准库；支持 QWidget::grab() 产出的 8 位 RGB/RGBA PNG。
"""

import io
import os
import struct
import sys
import zlib

DEFAULT_CHANNEL_TOLERANCE = 16
DEFAULT_MAX_DIFF_RATIO = 0.02
GOLDEN_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                          "golden", "visual")


def _env_flag(name):
    return os.environ.get(name, "").strip().lower() in ("1", "true", "yes", "on")


def decode_png(blob):
    if blob[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("grab 结果不是 PNG")
    pos = 8
    idat = b""
    width = height = depth = ctype = 0
    while pos < len(blob):
        length, = struct.unpack(">I", blob[pos:pos + 4])
        kind = blob[pos + 4:pos + 8]
        body = blob[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, ctype = struct.unpack(">IIBB", body[:10])
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break
    if depth != 8 or ctype not in (2, 6):
        raise ValueError("不支持的 PNG 格式 depth=%d type=%d" % (depth, ctype))
    channels = 4 if ctype == 6 else 3
    raw = zlib.decompress(idat)
    stride = width * channels
    rows = []
    prev = bytearray(stride)
    offset = 0
    for _ in range(height):
        filter_type = raw[offset]
        offset += 1
        line = bytearray(raw[offset:offset + stride])
        offset += stride
        if filter_type == 1:
            for x in range(channels, stride):
                line[x] = (line[x] + line[x - channels]) & 0xFF
        elif filter_type == 2:
            for x in range(stride):
                line[x] = (line[x] + prev[x]) & 0xFF
        elif filter_type == 3:
            for x in range(stride):
                left = line[x - channels] if x >= channels else 0
                line[x] = (line[x] + ((left + prev[x]) >> 1)) & 0xFF
        elif filter_type == 4:
            for x in range(stride):
                a = line[x - channels] if x >= channels else 0
                b = prev[x]
                c = prev[x - channels] if x >= channels else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[x] = (line[x] + pred) & 0xFF
        elif filter_type != 0:
            raise ValueError("不支持的 PNG filter: %d" % filter_type)
        rows.append(bytes(line))
        prev = line
    return {"width": width, "height": height, "channels": channels, "rows": rows}


def _encode_png(width, height, rows):
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(row) for row in rows)
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 6))
            + chunk(b"IEND", b""))


def _rgb_row(row, channels):
    if channels == 3:
        return row
    out = bytearray()
    for x in range(0, len(row), 4):
        out += row[x:x + 3]
    return bytes(out)


def compare_images(actual, expected, channel_tolerance=DEFAULT_CHANNEL_TOLERANCE,
                   max_diff_ratio=DEFAULT_MAX_DIFF_RATIO):
    if actual["width"] != expected["width"] or actual["height"] != expected["height"]:
        return {
            "ok": False,
            "reason": "尺寸不同: actual=%dx%d expected=%dx%d" % (
                actual["width"], actual["height"], expected["width"], expected["height"]),
            "width": actual["width"],
            "height": actual["height"],
            "diff_pixels": actual["width"] * actual["height"],
            "total_pixels": actual["width"] * actual["height"],
            "diff_ratio": 1.0,
            "max_channel_diff": 255,
            "mean_abs_diff": 255.0,
        }
    width = actual["width"]
    height = actual["height"]
    total = max(1, width * height)
    ac = actual["channels"]
    ec = expected["channels"]
    diff_pixels = 0
    max_channel_diff = 0
    sum_abs = 0
    diff_rows = []
    for y in range(height):
        a = _rgb_row(actual["rows"][y], ac)
        e = _rgb_row(expected["rows"][y], ec)
        diff_row = bytearray(width * 3)
        for x in range(width):
            base = x * 3
            d0 = abs(a[base] - e[base])
            d1 = abs(a[base + 1] - e[base + 1])
            d2 = abs(a[base + 2] - e[base + 2])
            md = max(d0, d1, d2)
            if md > max_channel_diff:
                max_channel_diff = md
            sum_abs += d0 + d1 + d2
            if md > channel_tolerance:
                diff_pixels += 1
                diff_row[base], diff_row[base + 1], diff_row[base + 2] = 255, 0, 0
            else:
                gray = (a[base] * 30 + a[base + 1] * 59 + a[base + 2] * 11) // 100
                shade = 40 + (gray * 120) // 255
                diff_row[base], diff_row[base + 1], diff_row[base + 2] = shade, shade, shade
        diff_rows.append(bytes(diff_row))
    ratio = float(diff_pixels) / float(total)
    mean_abs = float(sum_abs) / float(total * 3)
    return {
        "ok": diff_pixels == 0 or ratio <= max_diff_ratio,
        "reason": "",
        "width": width,
        "height": height,
        "diff_pixels": diff_pixels,
        "total_pixels": total,
        "diff_ratio": ratio,
        "max_channel_diff": max_channel_diff,
        "mean_abs_diff": mean_abs,
        "diff_rows": diff_rows,
    }


def _failure_dir(name):
    root = os.getcwd()
    out_dir = os.path.join(root, "temp", "funq-visual-failures", name)
    if os.path.isdir(out_dir):
        import shutil
        shutil.rmtree(out_dir, ignore_errors=True)
    os.makedirs(out_dir, exist_ok=True)
    return out_dir


def check_golden_blob(blob, name, golden_dir=None, channel_tolerance=None, max_diff_ratio=None):
    """把一张 PNG 抓图与 golden 基准比较；返回比较结果，失败时写现场并抛 SystemExit。"""
    golden_dir = golden_dir or GOLDEN_DIR
    if channel_tolerance is None:
        channel_tolerance = int(os.environ.get("FUNQ_VISUAL_TOLERANCE", DEFAULT_CHANNEL_TOLERANCE))
    if max_diff_ratio is None:
        max_diff_ratio = float(os.environ.get("FUNQ_VISUAL_MAX_DIFF_RATIO", DEFAULT_MAX_DIFF_RATIO))
    golden_path = os.path.join(golden_dir, name + ".png")
    if _env_flag("FUNQ_UPDATE_GOLDEN"):
        os.makedirs(golden_dir, exist_ok=True)
        with open(golden_path, "wb") as fh:
            fh.write(blob)
        print("已更新视觉基准: %s (%d bytes)" % (golden_path, len(blob)))
        return {"ok": True, "updated": True}
    if not os.path.isfile(golden_path):
        raise SystemExit(
            "FAIL: 缺少视觉基准 %s；设置 FUNQ_UPDATE_GOLDEN=1 后运行探针生成" % golden_path)
    actual = decode_png(blob)
    with open(golden_path, "rb") as fh:
        expected = decode_png(fh.read())
    result = compare_images(actual, expected, channel_tolerance, max_diff_ratio)
    if result["ok"]:
        print("视觉回归 OK: %-28s diff=%d/%d (%.3f%%) max=%d mean=%.2f" % (
            name, result["diff_pixels"], result["total_pixels"], result["diff_ratio"] * 100.0,
            result["max_channel_diff"], result["mean_abs_diff"]))
        return result
    out_dir = _failure_dir(name)
    with open(os.path.join(out_dir, "actual.png"), "wb") as fh:
        fh.write(blob)
    with open(golden_path, "rb") as fh:
        golden_blob = fh.read()
    with open(os.path.join(out_dir, "expected.png"), "wb") as fh:
        fh.write(golden_blob)
    if result.get("diff_rows"):
        with open(os.path.join(out_dir, "diff.png"), "wb") as fh:
            fh.write(_encode_png(result["width"], result["height"], result["diff_rows"]))
    detail = result.get("reason") or (
        "差异像素 %d/%d (%.3f%%) 超过阈值 %.3f%%，最大通道差 %d，平均差 %.2f，通道容差 %d" % (
            result["diff_pixels"], result["total_pixels"], result["diff_ratio"] * 100.0,
            max_diff_ratio * 100.0, result["max_channel_diff"], result["mean_abs_diff"],
            channel_tolerance))
    raise SystemExit("FAIL: 视觉回归 %s: %s；现场已保存: %s" % (name, detail, out_dir))


def check_golden(widget, name, golden_dir=None, channel_tolerance=None, max_diff_ratio=None):
    """抓取 widget 并与 golden 基准比较。"""
    return check_golden_blob(widget.grab(), name, golden_dir=golden_dir,
                             channel_tolerance=channel_tolerance, max_diff_ratio=max_diff_ratio)


if __name__ == "__main__":
    # 供人工比较两张 PNG：python visual.py actual.png expected.png
    if len(sys.argv) != 3:
        raise SystemExit("usage: visual.py <actual.png> <expected.png>")
    act = decode_png(open(sys.argv[1], "rb").read())
    exp = decode_png(open(sys.argv[2], "rb").read())
    res = compare_images(act, exp)
    print({k: v for k, v in res.items() if k != "diff_rows"})
