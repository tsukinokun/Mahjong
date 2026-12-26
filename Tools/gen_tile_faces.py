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


def stick(draw, cx, cy, color, h=34, w=11):
    s = SCALE
    draw.rounded_rectangle(((cx - w / 2) * s, (cy - h / 2) * s, (cx + w / 2) * s, (cy + h / 2) * s),
                           radius=w * 0.45 * s, fill=color)
    draw.line(((cx - w / 2) * s, cy * s, (cx + w / 2) * s, cy * s), fill=IVORY, width=2 * s)


# 筒子・索子の配置（セルに対する割合）と色
PIN_LAYOUT = {
    2: [(0.5, 0.27, BLUE), (0.5, 0.73, GREEN)],
    3: [(0.25, 0.2, BLUE), (0.5, 0.5, RED), (0.75, 0.8, GREEN)],
    4: [(0.3, 0.27, BLUE), (0.7, 0.27, GREEN), (0.3, 0.73, GREEN), (0.7, 0.73, BLUE)],
    5: [(0.27, 0.22, BLUE), (0.73, 0.22, GREEN), (0.5, 0.5, RED), (0.27, 0.78, GREEN), (0.73, 0.78, BLUE)],
    6: [(0.3, 0.18, GREEN), (0.7, 0.18, GREEN), (0.3, 0.55, RED), (0.7, 0.55, RED), (0.3, 0.82, RED), (0.7, 0.82, RED)],
    7: [(0.22, 0.13, GREEN), (0.5, 0.22, GREEN), (0.78, 0.31, GREEN),
        (0.3, 0.6, RED), (0.7, 0.6, RED), (0.3, 0.84, RED), (0.7, 0.84, RED)],
    8: [(x, y, BLUE) for y in (0.14, 0.38, 0.62, 0.86) for x in (0.3, 0.7)],
    9: [(x, y, c) for y, c in ((0.2, BLUE), (0.5, RED), (0.8, GREEN)) for x in (0.22, 0.5, 0.78)],
}
PIN_RADIUS = {2: 22, 3: 18, 4: 20, 5: 17, 6: 16, 7: 13, 8: 14, 9: 15}

SOU_LAYOUT = {
    2: [(0.5, 0.28, GREEN), (0.5, 0.72, GREEN)],
    3: [(0.5, 0.28, GREEN), (0.3, 0.72, GREEN), (0.7, 0.72, GREEN)],
    4: [(0.3, 0.28, GREEN), (0.7, 0.28, GREEN), (0.3, 0.72, GREEN), (0.7, 0.72, GREEN)],
    5: [(0.25, 0.28, GREEN), (0.75, 0.28, GREEN), (0.5, 0.5, RED), (0.25, 0.72, GREEN), (0.75, 0.72, GREEN)],
    6: [(x, y, GREEN) for y in (0.28, 0.72) for x in (0.22, 0.5, 0.78)],
    7: [(0.5, 0.17, RED)] + [(x, y, GREEN) for y in (0.5, 0.82) for x in (0.22, 0.5, 0.78)],
    8: [(x, y, GREEN) for y in (0.28, 0.72) for x in (0.17, 0.39, 0.61, 0.83)],
    9: [(x, y, RED if x == 0.5 else GREEN) for y in (0.17, 0.5, 0.83) for x in (0.22, 0.5, 0.78)],
}


def draw_man(n, red=False):
    img = new_cell()
    d = ImageDraw.Draw(img)
    text_center(d, CELL_W / 2, CELL_H * 0.3, KANJI_NUMBERS[n - 1], 52, RED if red else BLACK)
    text_center(d, CELL_W / 2, CELL_H * 0.72, "萬", 54, RED)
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
        # 1索は鳥の代わりに大きな竹1本と赤い印
        stick(d, CELL_W / 2, CELL_H * 0.55, GREEN, h=90, w=26)
        circle(d, CELL_W / 2, CELL_H * 0.2, 16, RED)
        return img
    h = 34 if n != 9 and n != 7 else 30
    for x, y, c in SOU_LAYOUT[n]:
        stick(d, CELL_W * x, CELL_H * y, RED if red else c, h=h)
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
