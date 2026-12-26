"""画面 UI の画像を作る（仮素材。同じ名前・大きさの手描き画像に差し替えてよい）。

使い方（ゲームのルートで）:
    python -I Tools/gen_ui.py

出力: Assets/Textures/UI/
    <名前>_Base.png  形の塗り（白）。ゲームの中で tintColor を掛けて色を付ける
    <名前>_Line.png  輪郭線・下の影・上のつや・下側の陰（こげ茶と白。色は付けない）
    Sparkle.png / Dot.png / Disc.png  塗りだけの小物（白）
    Face_<キャラ>_<Calm|Happy|Sad>.png  キャラの顔アイコン（色付き）
    Mat_<材料>.png  「もふもふ荘」の材料のアイコン（色付き）

ゲームでは Base を奥、Line を手前に同じ大きさで重ねる。
9 スライスで伸ばす画像の帯の幅（sliceBorder）は src/UI/UiKit.cpp の kSkins と揃える。

「AI っぽさ」を消すため、輪郭を手描きのようにわずかに揺らす（形ごとに揺れ方を変える）。
"""

import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "Assets/Textures/UI"

SS = 4  # 大きく描いて縮め、縁をなめらかにする
BROWN = (90, 58, 53)

LINE_HALF = 1.6       # 輪郭線の太さの半分（px）
SHADOW_DROP = 5       # 下の影のずれ（px）
SHADOW_ALPHA = 0.28
SHADE_DEPTH = 7       # 下側の陰の厚み（px）
SHADE_ALPHA = 0.10
GLOSS_INSET = 5       # つやの線の内側への入り（px）
GLOSS_ALPHA = 0.55


# ---------------------------------------------------------------- 形の点列
def rounded_rect(x0, y0, x1, y1, r, steps=20):
    pts = []
    corners = [(x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)]
    for cx, cy, start in corners:
        for i in range(steps + 1):
            a = math.radians(start + 90 * i / steps)
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def circle(cx, cy, r, steps=96):
    return [(cx + r * math.cos(2 * math.pi * i / steps), cy + r * math.sin(2 * math.pi * i / steps)) for i in range(steps)]


def ellipse(cx, cy, rx, ry, steps=96):
    return [(cx + rx * math.cos(2 * math.pi * i / steps), cy + ry * math.sin(2 * math.pi * i / steps)) for i in range(steps)]


def star(cx, cy, outer, inner, points=5):
    pts = []
    for i in range(points * 2):
        r = outer if i % 2 == 0 else inner
        a = math.radians(-90 + 180 * i / points)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def heart(cx, cy, size, steps=120):
    pts = []
    for i in range(steps):
        t = 2 * math.pi * i / steps
        x = 16 * math.sin(t) ** 3
        y = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        pts.append((cx + x * size / 32, cy - y * size / 32))
    return pts


def sparkle(cx, cy, r, steps=120):
    # アステロイド（4つの尖りが内側に反った星）
    pts = []
    for i in range(steps):
        t = 2 * math.pi * i / steps
        pts.append((cx + r * math.cos(t) ** 3, cy + r * math.sin(t) ** 3))
    return pts


def wobble(pts, seed, amp=0.75):
    """輪郭を法線の向きにわずかに揺らす（手描き風）。周長に沿った低い周波数の波を重ねる"""
    rng = random.Random(seed)
    waves = [(f, rng.uniform(0, 2 * math.pi), w) for f, w in ((2, 0.55), (3, 0.3), (5, 0.2), (8, 0.1))]
    n = len(pts)
    lengths = [0.0]
    for i in range(1, n + 1):
        ax, ay = pts[i - 1]
        bx, by = pts[i % n]
        lengths.append(lengths[-1] + math.hypot(bx - ax, by - ay))
    total = lengths[-1]
    out = []
    for i in range(n):
        px, py = pts[i - 1]
        nx_, ny_ = pts[(i + 1) % n]
        tx, ty = nx_ - px, ny_ - py
        tl = math.hypot(tx, ty) or 1.0
        normal = (ty / tl, -tx / tl)
        u = lengths[i] / total
        d = amp * sum(w * math.sin(2 * math.pi * f * u + p) for f, p, w in waves)
        out.append((pts[i][0] + normal[0] * d, pts[i][1] + normal[1] * d))
    return out


# ---------------------------------------------------------------- 描画
def new_mask(w, h):
    return Image.new("L", (w * SS, h * SS), 0)


def fill(mask, pts, round_px=0.0):
    d = ImageDraw.Draw(mask)
    scaled = [(x * SS, y * SS) for x, y in pts]
    d.polygon(scaled, fill=255)
    if round_px > 0:
        # 尖った角を丸める（同じ色の太い線でなぞる）
        d.line(scaled + [scaled[0]], fill=255, width=int(round_px * 2 * SS), joint="curve")


def shifted(mask, dy):
    out = Image.new("L", mask.size, 0)
    out.paste(mask, (0, int(dy * SS)))
    return out


def grow(mask, px):
    size = int(px * SS) * 2 + 1
    return mask.filter(ImageFilter.MaxFilter(size)) if px > 0 else mask.filter(ImageFilter.MinFilter(size))


def shrink(mask, px):
    return mask.filter(ImageFilter.MinFilter(int(px * SS) * 2 + 1))


def subtract(a, b):
    from PIL import ImageChops

    return ImageChops.subtract(a, b)


def multiply(a, b):
    from PIL import ImageChops

    return ImageChops.multiply(a, b)


def layer(color, alpha_mask, alpha):
    img = Image.new("RGBA", alpha_mask.size, color + (0,))
    img.putalpha(alpha_mask.point(lambda v: int(v * alpha)))
    return img


def save(img, name, w, h):
    img.resize((w, h), Image.LANCZOS).save(OUT_DIR / name)


def make_skin(name, w, h, mask):
    """形のマスクから Base と Line を作って保存する"""
    outer = grow(mask, LINE_HALF)
    inner = shrink(mask, LINE_HALF)

    base = Image.new("RGBA", mask.size, (255, 255, 255, 0))
    base.putalpha(mask)

    line = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    shadow = subtract(shifted(outer, SHADOW_DROP), outer)
    line.alpha_composite(layer(BROWN, shadow, SHADOW_ALPHA))
    shade = subtract(inner, shifted(inner, -SHADE_DEPTH)).filter(ImageFilter.GaussianBlur(2 * SS))
    line.alpha_composite(layer(BROWN, multiply(shade, inner), SHADE_ALPHA))
    glossBand = shrink(mask, GLOSS_INSET)
    gloss = subtract(glossBand, shifted(glossBand, 2.5)).filter(ImageFilter.GaussianBlur(0.6 * SS))
    line.alpha_composite(layer((255, 255, 255), gloss, GLOSS_ALPHA))
    ring = subtract(outer, inner)
    line.alpha_composite(layer(BROWN, ring, 1.0))

    save(base, f"{name}_Base.png", w, h)
    save(line, f"{name}_Line.png", w, h)


def make_plain(name, w, h, mask):
    img = Image.new("RGBA", mask.size, (255, 255, 255, 0))
    img.putalpha(mask)
    save(img, f"{name}.png", w, h)


# ---------------------------------------------------------------- キャラの顔アイコン
INK = (74, 48, 44)
CHEEK = (247, 154, 168)
SOCK = (122, 82, 64)      # きつねの耳の先（src/View/Mascot.cpp と揃える）
PANDA = (106, 88, 94)     # パンダの黒いところ
QUILL = (156, 120, 100)   # はりねずみの針


def rgb(value):
    return ((value >> 16) & 255, (value >> 8) & 255, value & 255)


def face_shapes(species, fur, light):
    """頭より奥の形・頭・頭より手前の形を (色, 点列) で返す（128×128）"""
    back, front = [], []
    head = (fur, ellipse(64, 74, 46, 39))
    both = lambda f: [f(-1), f(1)]
    if species == "Rabbit":
        back += [(fur, p) for p in both(lambda s: ellipse(64 + s * 20, 33, 11, 25))]
        back += [(light, p) for p in both(lambda s: ellipse(64 + s * 20, 35, 5.5, 18))]
    elif species == "Cat":
        back += [(fur, p) for p in both(lambda s: [(64 + s * 14, 40), (64 + s * 40, 14), (64 + s * 45, 62)])]
        back += [(CHEEK, p) for p in both(lambda s: [(64 + s * 24, 38), (64 + s * 37, 25), (64 + s * 40, 48)])]
        front += [((217, 139, 80), ellipse(64 + dx, 44, 2.6, 8)) for dx in (-11, 0, 11)]
    elif species == "Bear":
        back += [(fur, p) for p in both(lambda s: ellipse(64 + s * 34, 40, 15, 15))]
        back += [(light, p) for p in both(lambda s: ellipse(64 + s * 34, 41, 8, 8))]
    elif species == "Bird":
        back += [(fur, p) for p in both(lambda s: ellipse(64 + s * 5, 31, 3.6, 11))]
        front += [((138, 122, 120), p) for p in both(lambda s: [(64 + s * x, y) for x, y in ((13, 38), (27, 41), (41, 58), (43, 68), (30, 54), (17, 45))])]
    elif species == "Penguin":
        back += [(fur, p) for p in both(lambda s: ellipse(64 + s * 5, 31, 3.6, 11))]
        front += [(light, p) for p in both(lambda s: ellipse(64 + s * 17, 78, 21, 26))]
    elif species == "Sheep":
        back += [(fur, p) for p in both(lambda s: ellipse(64 + s * 44, 72, 13, 8))]
        front += [(light, circle(x, y, r)) for x, y, r in ((26, 54, 13), (38, 41, 14), (54, 34, 15), (74, 34, 15), (90, 41, 14), (102, 54, 13), (64, 44, 13))]
    elif species == "Fox":
        back += [(fur, p) for p in both(lambda s: [(64 + s * 12, 42), (64 + s * 38, 6), (64 + s * 46, 62)])]
        back += [(light, p) for p in both(lambda s: [(64 + s * 24, 38), (64 + s * 36, 20), (64 + s * 40, 48)])]
        back += [(SOCK, p) for p in both(lambda s: [(64 + s * 29, 18.5), (64 + s * 38, 6), (64 + s * 40.6, 24)])]
        front += [(light, p) for p in both(lambda s: ellipse(64 + s * 25, 92, 20, 16))]
    elif species == "Panda":
        head = (fur, ellipse(64, 74, 48, 39))
        back += [(PANDA, p) for p in both(lambda s: ellipse(64 + s * 35, 40, 15, 15))]
        front += [(PANDA, p) for p in both(lambda s: [(64 + s * (20 + x), 78 + y) for x, y in tilted(12, 15, 0.45)])]
    elif species == "Frog":
        head = (fur, ellipse(64, 80, 49, 34))
        back += [(fur, p) for p in both(lambda s: circle(64 + s * 25, 46, 18))]
        front += [((92, 154, 80), p) for p in both(lambda s: circle(64 + s * 4.5, 76, 1.5))]
    elif species == "Hedgehog":
        spikes = []
        for i in range(27):
            a = math.radians(-215 + 250 * i / 26)
            r = 1.0 if i % 2 else 0.84
            spikes.append((64 + math.cos(a) * 57 * r, 72 + math.sin(a) * 54 * r))
        back += [(QUILL, spikes)]
        head = (fur, ellipse(64, 80, 41, 33))
        front += [(QUILL, [(30, 62), (34, 46), (64, 38), (94, 46), (98, 62), (88, 56), (80, 64), (72, 55), (64, 64), (56, 55), (48, 64), (40, 56)])]
        front += [(fur, p) for p in both(lambda s: circle(64 + s * 33, 52, 8))]
        front += [(CHEEK, p) for p in both(lambda s: circle(64 + s * 33, 52, 4.2))]
    return back, head, front


def tilted(rx, ry, angle):
    """傾けただ円の点列（原点が真ん中）"""
    c, n = math.cos(angle), math.sin(angle)
    return [(x * c + y * n, -x * n + y * c) for x, y in ellipse(0, 0, rx, ry)]


def make_face(face_id, species, fur, light, mood):
    size = (128 * SS, 128 * SS)
    back, head, front = face_shapes(species, rgb(fur), rgb(light))
    union = Image.new("L", size, 0)
    for _, pts in back + [head] + front:
        fill(union, pts, round_px=1.5)
    img = Image.new("RGBA", size, (0, 0, 0, 0))
    img.alpha_composite(layer(BROWN, grow(union, 3.0), 1.0))

    def paint(color, pts, round_px=0.0):
        m = Image.new("L", size, 0)
        fill(m, pts, round_px)
        img.alpha_composite(layer(color, m, 1.0))

    def stroke(color, pts, width):
        d = ImageDraw.Draw(img)
        scaled = [(x * SS, y * SS) for x, y in pts]
        d.line(scaled, fill=color + (255,), width=int(width * SS), joint="curve")
        for x, y in (scaled[0], scaled[-1]):
            r = width * SS / 2
            d.ellipse((x - r, y - r, x + r, y + r), fill=color + (255,))

    def arc(cx, cy, rx, ry, start, end):
        return [(cx + rx * math.cos(math.radians(a)), cy + ry * math.sin(math.radians(a))) for a in range(start, end + 1, 6)]

    for color, pts in back:
        paint(color, pts, 1.5)
    paint(*head)
    for color, pts in front:
        paint(color, pts)
    for s in (-1, 1):
        # 目の場所。かえるは頭の上に飛びだしている
        ex, ey = (25, -32) if species == "Frog" else (19, 0)
        paint(CHEEK, ellipse(64 + s * (37 if species in ("Frog", "Panda") else 31), 90 if species == "Panda" else 88, 7.5, 4.8))
        if mood == "Happy":
            stroke((255, 246, 236) if species == "Panda" else INK, arc(64 + s * ex, 80 + ey, 7, 7, 200, 340), 3.4)
        elif mood == "Sad":
            paint(INK, ellipse(64 + s * ex, 79 + ey, 4.6, 5.2))
            if species == "Panda":
                paint((255, 255, 255), circle(64 + s * ex + 1.5, 77, 1.6))
            stroke(INK, [(64 + s * (ex - 7), 65 + ey), (64 + s * (ex + 6), 70 + ey)] if species != "Frog" else [(64 + s * 17, 38), (64 + s * 31, 42)], 2.6)
        else:
            paint(INK, ellipse(64 + s * ex, 77 + ey, 5.6, 7.4))
            paint((255, 255, 255), circle(64 + s * ex + 2, 74 + ey, 2.1))
    if species in ("Bird", "Penguin"):
        paint((242, 163, 60), ellipse(64, 86, 7.5, 5))
        if mood == "Happy":
            paint((217, 130, 43), ellipse(64, 91, 5, 4))
        mouth_y = None
    elif species == "Frog":    # 横に広い口
        mouth_y = None
        if mood == "Happy":
            paint((176, 72, 84), [(48, 88)] + arc(64, 88, 16, 13, 0, 180) + [(48, 88)], 0.6)
        elif mood == "Sad":
            stroke(INK, arc(64, 98, 13, 6, 200, 340), 2.6)
        else:
            stroke(INK, arc(64, 84, 17, 9, 15, 165), 2.6)
    else:
        if species != "Rabbit":
            paint(rgb(light), ellipse(64, 92, 15, 10.5))
        paint(CHEEK if species == "Rabbit" else INK, ellipse(64, 87, 4.2, 2.9))
        mouth_y = 93
    if mouth_y:
        if mood == "Happy":
            paint((176, 72, 84), [(56, mouth_y)] + arc(64, mouth_y, 8, 8, 0, 180) + [(56, mouth_y)], 0.6)
        elif mood == "Sad":
            stroke(INK, arc(64, mouth_y + 6, 6, 4, 200, 340), 2.4)
        else:
            stroke(INK, arc(60, mouth_y, 4, 3.4, 0, 180), 2.2)
            stroke(INK, arc(68, mouth_y, 4, 3.4, 0, 180), 2.2)
    save(img, f"Face_{face_id}_{mood}.png", 128, 128)


def make_faces():
    # 末尾を _Normal にすると、エンジンが法線マップとして読み込んで色が変わるので使わない
    # 色は src/Character/Characters.cpp と揃える
    faces = [
        ("Minato", "Cat", 0xF5A66B, 0xFFF1DC), ("Shion", "Bear", 0xB98A6B, 0xF3DCC0), ("Haru", "Bird", 0xFFFAF2, 0xFFFFFF),
        ("Tsumugi", "Rabbit", 0xFFF3EE, 0xF9C6CF), ("Luka", "Penguin", 0x5B79A8, 0xFFFFFF), ("Moko", "Sheep", 0xF3CFA6, 0xFFF8EC),
        ("Kohaku", "Fox", 0xEA9A48, 0xFFF6E6), ("Rin", "Panda", 0xFDFBF6, 0xFFFFFF), ("Ame", "Frog", 0x8FCF7A, 0xF4FBD2),
        ("Togemaru", "Hedgehog", 0xF6DFC4, 0xFFF6EA),
    ]
    for face in faces:
        for mood in ("Calm", "Happy", "Sad"):
            make_face(*face, mood)


# ---------------------------------------------------------------- 材料のアイコン
def make_material(name, shapes, strokes=()):
    """shapes = (色, 点列, 丸め) を奥から重ね、全体をこげ茶の線で囲む。strokes = (色, 点列, 太さ)（64×64）"""
    size = (64 * SS, 64 * SS)
    union = Image.new("L", size, 0)
    for _, pts, r in shapes:
        fill(union, pts, round_px=r)
    img = Image.new("RGBA", size, (0, 0, 0, 0))
    img.alpha_composite(layer(BROWN, grow(union, 2.2), 1.0))
    for color, pts, r in shapes:
        m = Image.new("L", size, 0)
        fill(m, pts, r)
        img.alpha_composite(layer(color, m, 1.0))
    d = ImageDraw.Draw(img)
    for color, pts, width in strokes:
        d.line([(x * SS, y * SS) for x, y in pts], fill=color + (255,), width=int(width * SS), joint="curve")
    save(img, f"Mat_{name}.png", 64, 64)


def make_materials():
    def arc(cx, cy, rx, ry, start, end):
        return [(cx + rx * math.cos(math.radians(a)), cy + ry * math.sin(math.radians(a))) for a in range(start, end + 1, 6)]

    white = (255, 255, 255)
    deep = (222, 120, 142)
    make_material("Yarn", [(rgb(0xF7A8B8), circle(30, 31, 22), 0), (rgb(0xF7A8B8), circle(54, 53, 3), 1)],
                  [(deep, arc(30, 31, 9, 21, -70, 70), 2.2), (deep, arc(18, 31, 9, 19, -65, 65), 2.2), (deep, arc(44, 31, 9, 19, 115, 245), 2.2),
                   (deep, [(36, 52), (44, 56), (54, 53)], 2.6)])
    make_material("Nut", [(rgb(0xD9945A), ellipse(32, 38, 16, 19), 0), (rgb(0x9A6A4B), ellipse(32, 22, 19, 11), 0), (rgb(0x9A6A4B), [(31, 8), (34, 8), (33, 14)], 1.5)],
                  [((240, 190, 140), arc(27, 40, 6, 11, 130, 230), 3)])
    make_material("Ribbon", [(rgb(0xE8657E), [(30, 34), (18, 56), (26, 54), (32, 58), (35, 38)], 1), (rgb(0xE8657E), [(34, 34), (46, 56), (38, 54), (33, 58), (30, 38)], 1),
                             (rgb(0xF08A9C), [(30, 28), (8, 14), (8, 42)], 4), (rgb(0xF08A9C), [(34, 28), (56, 14), (56, 42)], 4), (rgb(0xE8657E), circle(32, 28, 7), 0)])
    make_material("Glass", [(rgb(0x9CCBEF), circle(32, 32, 22), 0), (rgb(0xC6E4F8), ellipse(36, 40, 11, 8), 0), (white, ellipse(24, 23, 5.5, 4), 0)])
    make_material("Star", [(rgb(0xFFD66B), star(32, 34, 22, 11), 3)], [(white, [(24, 28), (29, 21)], 3)])
    make_material("Button", [(rgb(0xC6B5F0), circle(32, 32, 22), 0), (rgb(0xDCCFF8), circle(32, 32, 15), 0)]
                  + [(BROWN, circle(32 + dx, 32 + dy, 2.6), 0) for dx in (-5, 5) for dy in (-5, 5)])


# ---------------------------------------------------------------- 各画像
def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    # 9 スライスの板（帯: 左40 上40 右40 下52）
    m = new_mask(128, 136)
    fill(m, wobble(rounded_rect(8, 8, 120, 124, 32), seed=11))
    make_skin("Panel", 128, 136, m)

    # 9 スライスの丸ボタン（帯: 左56 上54 右56 下58）
    m = new_mask(160, 112)
    fill(m, wobble(rounded_rect(8, 8, 152, 100, 46), seed=23))
    make_skin("Pill", 160, 112, m)

    # 丸（バッジ・風・点数の玉）
    m = new_mask(128, 136)
    fill(m, wobble(circle(64, 64, 56), seed=37, amp=0.9))
    make_skin("Circle", 128, 136, m)

    # しっぽ付きの吹き出し（帯: 左72 上42 右42 下80。しっぽは左下の隅に収める）
    m = new_mask(160, 176)
    fill(m, wobble(rounded_rect(8, 8, 152, 128, 32), seed=41))
    fill(m, [(30, 116), (62, 116), (22, 158)], round_px=4)
    make_skin("Bubble", 160, 176, m)

    # しっぽが右下の吹き出し（右の席用。帯: 左42 上42 右72 下80）
    m = new_mask(160, 176)
    fill(m, wobble(rounded_rect(8, 8, 152, 128, 32), seed=43))
    fill(m, [(98, 116), (130, 116), (138, 158)], round_px=4)
    make_skin("BubbleRight", 160, 176, m)

    # 雲（タイトルのボタン。伸ばさずに使う）
    m = new_mask(320, 150)
    fill(m, wobble(rounded_rect(20, 62, 300, 132, 35), seed=53))
    for i, (cx, cy, r) in enumerate([(78, 74, 44), (148, 56, 54), (222, 64, 47), (268, 88, 34), (46, 98, 30)]):
        fill(m, wobble(circle(cx, cy, r), seed=60 + i, amp=0.8))
    make_skin("Cloud", 320, 150, m)

    # 星・ハート・肉球
    m = new_mask(112, 120)
    fill(m, wobble(star(56, 60, 44, 21), seed=71, amp=0.5), round_px=5)
    make_skin("Star", 112, 120, m)

    m = new_mask(112, 116)
    fill(m, wobble(heart(56, 58, 88), seed=83))
    make_skin("Heart", 112, 116, m)

    m = new_mask(112, 116)
    fill(m, wobble(ellipse(56, 74, 30, 25), seed=91))
    for i, (cx, cy, r) in enumerate([(22, 44, 12), (43, 26, 13), (69, 26, 13), (90, 44, 12)]):
        fill(m, wobble(ellipse(cx, cy, r, r * 1.15), seed=95 + i, amp=0.5))
    make_skin("Paw", 112, 116, m)

    # 塗りだけの小物
    m = new_mask(64, 64)
    fill(m, sparkle(32, 32, 29))
    make_plain("Sparkle", 64, 64, m)

    m = new_mask(32, 32)
    fill(m, circle(16, 16, 14))
    make_plain("Dot", 32, 32, m)

    # 大きな丸（ゲージ・背景の丸。縁がぼやけないよう大きめに作る）
    m = new_mask(128, 128)
    fill(m, circle(64, 64, 62, steps=180))
    make_plain("Disc", 128, 128, m)

    make_faces()
    make_materials()

    print("wrote", OUT_DIR)


if __name__ == "__main__":
    main()
