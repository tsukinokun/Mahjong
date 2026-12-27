"""牌の絵柄のアトラス画像を作る（仮素材。後で差し替えてよい）。

使い方（ゲームのルートで）:
    python Tools/gen_tile_faces.py

出力: Assets/Textures/Tiles/TileAtlas.png（1024x1024、8列 x 5行のセル）
      Assets/Textures/Tiles/TileGlow.png （同じ並び。表を明るく見せるための絵で、背は真っ黒）
セルの並び（src/View/TileFactory.cpp と揃える）:
    0〜33  牌の種類（萬子1〜9, 筒子1〜9, 索子1〜9, 東南西北白發中）
    34〜36 赤5（萬子・筒子・索子）
    37     背（裏面）
    38     側面（上が牌の地の色、下が背の色）
"""

import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT_PATH = ROOT / "External/TsukinoEngine/Tsukino.BuiltIn/Assets/Fonts/NotoSansCJKjp-Regular.otf"
OUT_PATH = ROOT / "Assets/Textures/Tiles/TileAtlas.png"
GLOW_PATH = ROOT / "Assets/Textures/Tiles/TileGlow.png"

ATLAS = 1024
COLS = 8
CELL_W = 128
CELL_H = 172
SCALE = 4  # 大きく描いて縮め、縁をなめらかにする

IVORY = (246, 241, 226)
WHITE = (255, 255, 255)
BACK = (38, 84, 150)
BLACK = (30, 30, 30)
RED = (200, 30, 40)
GREEN = (20, 120, 70)
BLUE = (30, 70, 150)

KANJI_NUMBERS = "一二三四五六七八九"


def font(size):
    return ImageFont.truetype(str(FONT_PATH), size * SCALE)


def new_cell(color=IVORY):
    return Image.new("RGB", (CELL_W * SCALE, CELL_H * SCALE), color)


def text_center(draw, cx, cy, text, size, fill, stroke=2):
    f = font(size)
    draw.text((cx * SCALE, cy * SCALE), text, font=f, fill=fill, anchor="mm",
              stroke_width=stroke * SCALE, stroke_fill=fill)


def circle(draw, cx, cy, r, color):
    s = SCALE
    draw.ellipse(((cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s), outline=color, width=int(r * 0.28 * s))
    ri = r * 0.38
    draw.ellipse(((cx - ri) * s, (cy - ri) * s, (cx + ri) * s, (cy + ri) * s), fill=color)


def stick(draw, cx, cy, color, h=34, w=14, angle=0.0):
    """竹1本。上下の端と真ん中に節があり、節の間は少し細い。angle は傾き（度。正で上が右へ倒れる）"""
    t = math.radians(angle)
    ct, st = math.cos(t), math.sin(t)

    def at(x, y):
        return ((cx + x * ct - y * st) * SCALE, (cy + x * st + y * ct) * SCALE)

    def box(x0, y0, x1, y1, fill):
        draw.polygon([at(x0, y0), at(x1, y0), at(x1, y1), at(x0, y1)], fill=fill)

    def knot(y):
        # 角の丸い節
        r = w * 0.17
        box(-w / 2 + r, y - r, w / 2 - r, y + r, color)
        for x in (-w / 2 + r, w / 2 - r):
            px, py = at(x, y)
            draw.ellipse((px - r * SCALE, py - r * SCALE, px + r * SCALE, py + r * SCALE), fill=color)

    box(-w * 0.38, -h / 2 + 1, w * 0.38, h / 2 - 1, color)
    box(-w * 0.07, -h / 2 + w * 0.42, w * 0.07, -w * 0.3, IVORY)    # 節の間の白い筋
    box(-w * 0.07, w * 0.3, w * 0.07, h / 2 - w * 0.42, IVORY)
    for y in (-h / 2 + w * 0.17, 0, h / 2 - w * 0.17):
        knot(y)


def bird(draw):
    """1索の鳥（尾羽を広げた孔雀）。横向きで、頭は左上"""
    s = SCALE

    def oval(cx, cy, rx, ry, color, angle=0.0):
        t = math.radians(angle)
        pts = []
        for i in range(60):
            a = math.tau * i / 60
            x, y = rx * math.cos(a), ry * math.sin(a)
            pts.append(((cx + x * math.cos(t) - y * math.sin(t)) * s, (cy + x * math.sin(t) + y * math.cos(t)) * s))
        draw.polygon(pts, fill=color)

    def line(points, color, width):
        draw.line([(x * s, y * s) for x, y in points], fill=color, width=int(width * s), joint="curve")

    # 尾羽: 体の後ろから右下へ広がる5枚。先に目玉の模様
    root = (62, 92)
    for deg, length, color in ((8, 48, GREEN), (30, 56, BLUE), (52, 62, GREEN), (74, 62, BLUE), (96, 56, GREEN)):
        a = math.radians(deg)
        tip = (root[0] + length * math.cos(a), root[1] + length * math.sin(a))
        mid = ((root[0] + tip[0]) / 2, (root[1] + tip[1]) / 2)
        oval(mid[0], mid[1], length / 2 + 4, 7.5, color, deg)
        eye = (root[0] + (length - 7) * math.cos(a), root[1] + (length - 7) * math.sin(a))
        oval(eye[0], eye[1], 5.4, 5.4, IVORY)
        oval(eye[0], eye[1], 3.4, 3.4, RED)
    # 首と体
    line([(42, 44), (40, 58), (46, 74)], GREEN, 15)
    oval(56, 84, 25, 18, GREEN, 28)
    # 羽
    oval(62, 82, 17, 9.5, IVORY, 28)
    oval(62, 82, 14.5, 7, RED, 28)
    # 頭・くちばし・目・とさか
    oval(43, 38, 12.5, 12, GREEN)
    draw.polygon([(x * s, y * s) for x, y in ((33, 33), (17, 41), (33, 44))], fill=RED)
    oval(40, 36, 4, 4, IVORY)
    oval(39.4, 36, 2.1, 2.1, BLACK)
    for x, y in ((36, 16), (46, 13), (56, 17)):
        line([(45, 28), (x, y)], GREEN, 2.6)
        oval(x, y, 4, 4, RED)
    # 足
    for x in (46, 56):
        line([(x, 98), (x - 3, 124)], RED, 3.6)
        line([(x - 11, 126), (x - 3, 123), (x + 5, 126)], RED, 3.4)


# 筒子・索子の配置（セルに対する割合）と色
PIN_LAYOUT = {
    2: [(0.5, 0.27, BLUE), (0.5, 0.73, GREEN)],
    3: [(0.23, 0.18, BLUE), (0.5, 0.5, RED), (0.77, 0.82, GREEN)],
    4: [(0.3, 0.27, BLUE), (0.7, 0.27, GREEN), (0.3, 0.73, GREEN), (0.7, 0.73, BLUE)],
    5: [(0.27, 0.22, BLUE), (0.73, 0.22, GREEN), (0.5, 0.5, RED), (0.27, 0.78, GREEN), (0.73, 0.78, BLUE)],
    6: [(0.29, 0.18, GREEN), (0.71, 0.18, GREEN), (0.29, 0.55, RED), (0.71, 0.55, RED), (0.29, 0.82, RED), (0.71, 0.82, RED)],
    7: [(0.19, 0.13, GREEN), (0.5, 0.23, GREEN), (0.81, 0.33, GREEN),
        (0.31, 0.59, RED), (0.69, 0.59, RED), (0.31, 0.84, RED), (0.69, 0.84, RED)],
    8: [(x, y, BLUE) for y in (0.14, 0.38, 0.62, 0.86) for x in (0.29, 0.71)],
    9: [(x, y, c) for y, c in ((0.19, BLUE), (0.5, RED), (0.81, GREEN)) for x in (0.19, 0.5, 0.81)],
}
PIN_RADIUS = {2: 28, 3: 23, 4: 24, 5: 22, 6: 21, 7: 18, 8: 19, 9: 19}

# 索子: (横, 縦, 色)。縦の位置と竹の長さは段の数で決める
SOU_LAYOUT = {
    2: [(0.5, 0.27, GREEN), (0.5, 0.73, GREEN)],
    3: [(0.5, 0.27, GREEN), (0.27, 0.73, GREEN), (0.73, 0.73, GREEN)],
    4: [(0.27, 0.27, GREEN), (0.73, 0.27, GREEN), (0.27, 0.73, GREEN), (0.73, 0.73, GREEN)],
    5: [(0.2, 0.27, GREEN), (0.8, 0.27, GREEN), (0.5, 0.5, RED), (0.2, 0.73, GREEN), (0.8, 0.73, GREEN)],
    6: [(x, y, GREEN) for y in (0.27, 0.73) for x in (0.2, 0.5, 0.8)],
    7: [(0.5, 0.19, RED)] + [(x, y, GREEN) for y in (0.5, 0.81) for x in (0.2, 0.5, 0.8)],
    9: [(x, y, RED if x == 0.5 else GREEN) for y in (0.19, 0.5, 0.81) for x in (0.2, 0.5, 0.8)],
}
SOU_SIZE = {7: (46, 19), 9: (46, 19)}    # 竹の長さと太さ（ほかは SOU_DEFAULT）
SOU_DEFAULT = (66, 20)


def draw_man(n, red=False):
    img = new_cell()
    d = ImageDraw.Draw(img)
    text_center(d, CELL_W / 2, CELL_H * 0.28, KANJI_NUMBERS[n - 1], 66, RED if red else BLACK)
    text_center(d, CELL_W / 2, CELL_H * 0.73, "萬", 72, RED, stroke=1)
    return img


def draw_pin(n, red=False):
    img = new_cell()
    d = ImageDraw.Draw(img)
    if n == 1:
        cx, cy = CELL_W / 2, CELL_H / 2
        circle(d, cx, cy, 46, GREEN)
        circle(d, cx, cy, 26, RED)
        return img
    for x, y, c in PIN_LAYOUT[n]:
        circle(d, CELL_W * x, CELL_H * y, PIN_RADIUS[n], RED if red else c)
    return img


def draw_sou(n, red=False):
    img = new_cell()
    d = ImageDraw.Draw(img)
    if n == 1:
        bird(d)
        return img
    if n == 8:
        # 8索: 上の段は M、下の段は W の形（外の2本はまっすぐ、内の2本は斜め）
        for y, lean in ((0.27, -1), (0.73, 1)):
            for x in (0.13, 0.87):
                stick(d, CELL_W * x, CELL_H * y, GREEN, h=66, w=18)
            for x, side in ((0.365, 1), (0.635, -1)):
                stick(d, CELL_W * x, CELL_H * y, GREEN, h=64, w=18, angle=26 * lean * side)
        return img
    h, w = SOU_SIZE.get(n, SOU_DEFAULT)
    for x, y, c in SOU_LAYOUT[n]:
        stick(d, CELL_W * x, CELL_H * y, RED if red else c, h=h, w=w)
    return img


def draw_honor(index):
    img = new_cell()
    d = ImageDraw.Draw(img)
    chars = "東南西北白發中"
    if index == 4:
        # 白: 何も描かない真っ白な面
        return new_cell(WHITE)
    color = {5: GREEN, 6: RED}.get(index, BLACK)
    text_center(d, CELL_W / 2, CELL_H / 2, chars[index], 86, color, stroke=3)
    return img


def draw_side():
    img = new_cell(IVORY)
    d = ImageDraw.Draw(img)
    d.rectangle((0, int(CELL_H * SCALE * 0.58), CELL_W * SCALE, CELL_H * SCALE), fill=BACK)
    return img


def face_glow(cell):
    """表の絵を少し暗くする（真っ白なところだけはそのまま残し、白がいちばん明るく見えるように）"""
    return cell if cell.getextrema() == ((255, 255),) * 3 else cell.point(lambda v: int(v * 0.78))


def draw_side_glow():
    """側面は、牌の地の色の部分だけを少し明るくする"""
    img = new_cell((0, 0, 0))
    ImageDraw.Draw(img).rectangle((0, 0, CELL_W * SCALE, int(CELL_H * SCALE * 0.58)), fill=(105, 101, 92))
    return img


def save_atlas(cells, path, ground):
    atlas = Image.new("RGB", (ATLAS, ATLAS), ground)
    for i, cell in enumerate(cells):
        small = cell.resize((CELL_W, CELL_H), Image.LANCZOS)
        atlas.paste(small, ((i % COLS) * CELL_W, (i // COLS) * CELL_H))
    path.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(path)
    print(f"wrote {path.relative_to(ROOT)} ({len(cells)} cells)")


def main():
    cells = []
    for n in range(1, 10):
        cells.append(draw_man(n))
    for n in range(1, 10):
        cells.append(draw_pin(n))
    for n in range(1, 10):
        cells.append(draw_sou(n))
    for i in range(7):
        cells.append(draw_honor(i))
    cells += [draw_man(5, True), draw_pin(5, True), draw_sou(5, True)]
    cells.append(new_cell(BACK))
    cells.append(draw_side())

    save_atlas(cells, OUT_PATH, IVORY)
    save_atlas([face_glow(c) for c in cells[:-2]] + [new_cell((0, 0, 0)), draw_side_glow()], GLOW_PATH, (0, 0, 0))


if __name__ == "__main__":
    main()
