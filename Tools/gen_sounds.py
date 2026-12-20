"""効果音を合成して Assets/Sounds/*.wav に書き出す（仮素材。後で差し替えてよい）。

標準ライブラリだけで動く。実行: python -I Tools\\gen_sounds.py
"""
import math
import random
import struct
import wave
from pathlib import Path

RATE = 44100
OUT = Path(__file__).resolve().parent.parent / "Assets" / "Sounds"


def silence(seconds):
    return [0.0] * int(RATE * seconds)


def tone(freq, seconds, volume=0.5, attack=0.005, decay=6.0, harmonics=((1, 1.0),)):
    """減衰する音。harmonics は (倍音, 強さ) の並び"""
    n = int(RATE * seconds)
    out = []
    for i in range(n):
        t = i / RATE
        env = min(1.0, t / attack) * math.exp(-decay * t)
        s = sum(a * math.sin(2 * math.pi * freq * h * t) for h, a in harmonics)
        out.append(volume * env * s)
    return out


def click(seconds, volume, body_freq, decay, noise_amount, seed):
    """牌がぶつかる音：短い雑音と、硬い物の響き"""
    rng = random.Random(seed)
    n = int(RATE * seconds)
    out = []
    lp = 0.0
    for i in range(n):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        lp += 0.35 * (noise - lp)    # 少し丸めた雑音
        body = math.sin(2 * math.pi * body_freq * t) + 0.5 * math.sin(2 * math.pi * body_freq * 2.7 * t)
        env = math.exp(-decay * t)
        out.append(volume * env * (noise_amount * lp + (1 - noise_amount) * body * math.exp(-decay * 0.6 * t)))
    return out


def mix(*tracks):
    length = max(len(t) for t in tracks)
    out = [0.0] * length
    for track in tracks:
        for i, s in enumerate(track):
            out[i] += s
    return out


def delayed(track, seconds):
    return silence(seconds) + track


def concat(*tracks):
    out = []
    for t in tracks:
        out += t
    return out


def write(name, samples):
    peak = max(1e-9, max(abs(s) for s in samples))
    gain = min(1.0, 0.9 / peak)
    OUT.mkdir(parents=True, exist_ok=True)
    with wave.open(str(OUT / name), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s * gain)) * 32767)) for s in samples))
    print("wrote", OUT / name)


BELL = ((1, 1.0), (2, 0.35), (3, 0.15), (4.2, 0.08))


def main():
    write("TileDraw.wav", click(0.08, 0.35, 2400, 70, 0.7, 1))
    write("TileDiscard.wav", mix(click(0.18, 0.9, 1700, 38, 0.55, 2), delayed(click(0.08, 0.3, 1100, 60, 0.6, 3), 0.012)))
    write("Call.wav", concat(tone(784, 0.11, 0.5, decay=14, harmonics=BELL), tone(1047, 0.25, 0.5, decay=9, harmonics=BELL)))
    write("Riichi.wav", mix(tone(659, 0.5, 0.45, decay=5, harmonics=BELL), delayed(tone(880, 0.5, 0.45, decay=5, harmonics=BELL), 0.09),
                            delayed(tone(1319, 0.7, 0.45, decay=4, harmonics=BELL), 0.18)))
    write("Win.wav", mix(*[delayed(tone(f, 1.2, 0.35, decay=2.6, harmonics=BELL), 0.09 * i) for i, f in enumerate((523, 659, 784, 1047, 1319))]))
    write("RoundDraw.wav", concat(tone(440, 0.3, 0.45, decay=5, harmonics=BELL), tone(330, 0.6, 0.45, decay=3.5, harmonics=BELL)))
    write("Button.wav", click(0.05, 0.4, 3000, 90, 0.4, 4))


if __name__ == "__main__":
    main()
