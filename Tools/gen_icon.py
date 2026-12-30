"""ゲームのアイコンを作る。

使い方（ゲームのルートで）:
    python -I Tools/gen_icon.py

出力: image/Icon.png（512px）と image/Icon.ico（exe とウィンドウ用。16〜256px）

ミナトは描き下ろさず、キャラ選びの画面に出てくる3Dの姿を切り抜いたもの（image/IconMinato.png）を使う。
牌もゲームの絵柄（gen_tile_faces.py）をそのまま使う。
小さい大きさでは牌の字がつぶれるので、顔だけを大きくした絵に切り替える。
"""

import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "Tools"))    # -I だと同じフォルダが読めないため
sys.dont_write_bytecode = True    # Tools に __pycache__ を残さない
import gen_tile_faces

OUT_DIR = ROOT / "image"

SIZE = 1024    # この大きさで描いて縮める
CHOCO = (90, 58, 53)
LAVENDER = (198, 181, 240)
LAVENDER_LIGHT = (222, 211, 248)
MILK = (255, 253, 247)
LINE = 20

SMALL = (16, 20, 24)    # 顔だけの絵にする大きさ
LARGE = (32, 40, 48, 64, 128, 256)


def sticker(img, width):
    """白いふちと、こげ茶の細い線を付ける（ゲームの文字のふち取りと同じ見せ方）"""
    pad = width * 3
    big = Image.new("RGBA", (img.width + pad * 2, img.height + pad * 2), (0, 0, 0, 0))
    big.alpha_composite(img, (pad, pad))
    alpha = big.getchannel("A")

    def grown(px):
        soft = alpha.filter(ImageFilter.GaussianBlur(px))    # ぼかして薄い所まで拾うと、丸く太る
        return soft.point(lambda v: max(0, min(255, (v - 8) * 12)))

    out = Image.new("RGBA", big.size, (0, 0, 0, 0))
    out.paste(CHOCO + (255,), (0, 0), grown(width * 0.95))
    out.paste(MILK + (255,), (0, 0), grown(width * 0.55))
    out.alpha_composite(big)
    return out, pad


def minato(width):
    img = Image.open(OUT_DIR / "IconMinato.png").convert("RGBA")
    img = img.resize((width, round(img.height * width / img.width)), Image.BICUBIC)
    alpha = img.getchannel("A").filter(ImageFilter.GaussianBlur(4)).point(lambda v: max(0, min(255, (v - 128) * 6 + 128)))
    img = ImageEnhance.Brightness(img.convert("RGB")).enhance(1.12).convert("RGBA")
    img.putalpha(alpha)
    return sticker(img, 18)


def tile():
    """手前の「中」。ふちに背の色が見える"""
    w, h, r = 270, 362, 44
    face = gen_tile_faces.draw_honor(6).resize((w, h), Image.LANCZOS)
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), r, fill=255)
    out = Image.new("RGBA", (w + 80, h + 110), (0, 0, 0, 0))
    d = ImageDraw.Draw(out)
    d.rounded_rectangle((40 - 16, 40 - 16, 40 + w + 16, 40 + h + 34 + 16), r + 16, fill=CHOCO)
    d.rounded_rectangle((40, 40, 40 + w - 1, 40 + h + 34), r, fill=gen_tile_faces.BACK)
    out.paste(face, (40, 40), mask)
    return out.rotate(-9, Image.BICUBIC, expand=True)


def icon(width, x, y, with_tile):
    ground = Image.new("RGBA", (SIZE, SIZE), LAVENDER + (255,))
    ImageDraw.Draw(ground).ellipse((92, 40, 932, 880), fill=LAVENDER_LIGHT)    # うしろの明るい丸
    cat, pad = minato(width)
    ground.alpha_composite(cat.crop((max(0, pad - x), max(0, pad - y), cat.width, cat.height)), (max(0, x - pad), max(0, y - pad)))
    if with_tile:
        ground.alpha_composite(tile(), (590, 540))

    # 角丸の台に切り取り、いちばん外の線を引く
    out = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    ImageDraw.Draw(out).rounded_rectangle((16, 16, SIZE - 17, SIZE - 17), 232, fill=CHOCO)
    inside = Image.new("L", (SIZE, SIZE), 0)
    ImageDraw.Draw(inside).rounded_rectangle((16 + LINE, 16 + LINE, SIZE - 17 - LINE, SIZE - 17 - LINE), 212, fill=255)
    out.paste(ground, (0, 0), inside)
    return out


def main():
    large = icon(930, 24, 188, True)
    small = icon(1130, -20, 120, False)
    large.resize((512, 512), Image.LANCZOS).save(OUT_DIR / "Icon.png")
    frames = [(small if s in SMALL else large).resize((s, s), Image.LANCZOS) for s in SMALL + LARGE]
    frames[-1].save(OUT_DIR / "Icon.ico", sizes=[f.size for f in frames], append_images=frames[:-1])
    print(f"wrote image/Icon.png and image/Icon.ico ({len(frames)} sizes)")


if __name__ == "__main__":
    main()
