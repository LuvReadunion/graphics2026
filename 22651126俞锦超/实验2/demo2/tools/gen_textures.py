#!/usr/bin/env python3
"""生成实验所需的纹理图片（纯 Python，无第三方依赖）。

输出:
    assets/checker.png  球体贴图：8x8 双色棋盘格，用于展示 UV 映射
    assets/grid.png     地面贴图：绿色网格线，平铺后形成太阳下的网格地面

PNG 使用 8 位 RGB、无交错、filter=0，方便项目内的纹理加载器解析。
运行: python3 tools/gen_textures.py
"""

import os
import struct
import zlib

ASSET_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets")


def write_png(path, width, height, rgb_rows):
    """把逐行 RGB 字节写入 PNG 文件（filter 固定为 0）。"""
    def chunk(tag, data):
        body = tag + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(row) for row in rgb_rows)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def make_checker(size=512, cells=8):
    """双色棋盘格：青绿色 / 深蓝色，边缘略带暗线，映射到球体上非常直观。"""
    color_a = (38, 216, 196)
    color_b = (24, 76, 132)
    edge = (12, 24, 40)
    cell = size // cells
    rows = []
    for y in range(size):
        row = []
        for x in range(size):
            cx, cy = x // cell, y // cell
            color = color_a if (cx + cy) % 2 == 0 else color_b
            # 每格边缘压暗 3 像素，像拼块一样，方便观察纹理随球面弯曲
            lx, ly = x % cell, y % cell
            if lx < 3 or ly < 3 or lx >= cell - 3 or ly >= cell - 3:
                shade = 0.45
                color = tuple(int(c * shade) for c in color)
            row.extend(color)
        rows.append(row)
    return rows


def make_grid(size=256):
    """深色底 + 绿色网格线；纹理平铺到地面后形成约 1 米一格的网格。"""
    bg = (9, 20, 16)
    minor = (18, 58, 40)
    major = (80, 230, 145)
    rows = []
    for y in range(size):
        row = []
        for x in range(size):
            # 纹理边界为主网格线，内部每 64 像素一条细网格线
            is_major = x < 2 or y < 2 or x >= size - 2 or y >= size - 2
            is_minor = (x % 64 == 0) or (y % 64 == 0)
            if is_major:
                color = major
            elif is_minor:
                color = minor
            else:
                color = bg
            row.extend(color)
        rows.append(row)
    return rows


def main():
    os.makedirs(ASSET_DIR, exist_ok=True)
    write_png(os.path.join(ASSET_DIR, "checker.png"), 512, 512, make_checker())
    write_png(os.path.join(ASSET_DIR, "grid.png"), 256, 256, make_grid())
    print("wrote", os.path.join(ASSET_DIR, "checker.png"))
    print("wrote", os.path.join(ASSET_DIR, "grid.png"))


if __name__ == "__main__":
    main()
