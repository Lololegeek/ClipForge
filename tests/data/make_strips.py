"""Draws feed_strips.png: a kill feed with white names on coloured strips, as in Valorant. Every name is made up.

    pip install pillow && python tests/data/make_strips.py
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

TEAL, RED = (82, 175, 155), (226, 82, 86)
FONT = ImageFont.truetype(r"C:\Windows\Fonts\bahnschrift.ttf", 17)
RIGHT = 748


def strips(size, rows, seed):
    rnd = random.Random(seed)
    picture = Image.new("RGBA", size, (214, 198, 180, 255))
    scene = ImageDraw.Draw(picture)
    for _ in range(25):
        x, y = rnd.randrange(size[0]), rnd.randrange(size[1])
        points = [(x, y), (x + rnd.randrange(40, 260), y - 60), (x + 90, y + rnd.randrange(40, 200))]
        scene.polygon(points, fill=tuple(rnd.randrange(120, 255) for _ in "rgb"))
    y = 75
    for killer, killer_side, victim, victim_side in rows:
        middle = int(RIGHT - FONT.getlength(victim) - 58)
        left = int(middle - FONT.getlength(killer) - 190)
        layer = Image.new("RGBA", size)
        draw = ImageDraw.Draw(layer)
        draw.rectangle([left, y, middle, y + 33], fill=(*killer_side, 225))
        draw.rectangle([middle, y, RIGHT, y + 33], fill=(*victim_side, 225))
        for portrait in (left, RIGHT - 38):
            for _ in range(30):
                a, b = portrait + rnd.randrange(30), y + rnd.randrange(26)
                draw.ellipse([a, b, a + 9, b + 7], fill=tuple(rnd.randrange(40, 240) for _ in "rgb"))
        picture = Image.alpha_composite(picture, layer)
        draw = ImageDraw.Draw(picture)
        draw.text((left + 44, y + 17), killer, font=FONT, fill="white", anchor="lm")
        gun = int(left + 56 + FONT.getlength(killer))
        draw.polygon([(gun, y + 13), (gun + 70, y + 10), (gun + 92, y + 13), (gun + 48, y + 17), (gun + 36, y + 26), (gun, y + 22)], fill="white")
        draw.text((middle + 10, y + 17), victim, font=FONT, fill="white", anchor="lm")
        y += 39
    return picture.convert("RGB")


if __name__ == "__main__":
    rows = [
        ("Zephyr", TEAL, "Kraken77", RED),
        ("Talon", TEAL, "Orion", RED),
        ("Zephyr", TEAL, "Blue Comet", RED),
        ("Zephyr", TEAL, "FIREFLY", RED),
        ("Brimstone", RED, "Zephyr", TEAL),
    ]
    strips((768, 388), rows, 5).save(Path(__file__).parent / "feed_strips.png")
