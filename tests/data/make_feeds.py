"""Draws the made-up kill feeds read by KillTests (python tests/data/make_feeds.py). Needs Pillow."""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).parent


def scene(width, height, seed):
    """Something busy behind the text, like a game."""
    rng = random.Random(seed)
    small = Image.new("RGB", (width // 40, height // 40))
    small.putdata([(rng.randint(30, 150),) * 2 + (rng.randint(30, 150),) for _ in range(small.width * small.height)])
    return small.resize((width, height), Image.BICUBIC)


def feed(name, rows, seed, size=(768, 389), font=17):
    """rows: (killer, colour, victim, colour). A weapon-like shape stands between the names."""
    image = scene(*size, seed)
    draw = ImageDraw.Draw(image, "RGBA")
    face = ImageFont.truetype("seguisb.ttf", font)
    for i, (killer, a, victim, b) in enumerate(rows):
        y, right = 40 + i * 34, size[0] - 24
        x = right - draw.textlength(victim, face)
        weapon = x - 70
        left = weapon - 14 - draw.textlength(killer, face)
        draw.rectangle((left - 10, y - 4, right + 10, y + 25), fill=(10, 14, 20, 150))
        draw.text((left, y), killer, font=face, fill=a)
        draw.rectangle((weapon, y + 8, weapon + 52, y + 13), fill="white")
        draw.rectangle((weapon + 6, y + 13, weapon + 13, y + 20), fill="white")
        draw.text((x, y), victim, font=face, fill=b)
    image.save(HERE / name)


GREEN, RED, WHITE = "#7fe0c0", "#ff6b6b", "#ffffff"
feed("feed_kill.png", [("Zephyr", GREEN, "Kraken77", RED), ("NovaStar", GREEN, "Mirage", RED), ("Talon", RED, "Zephyr", GREEN)], 1)
feed("feed_death.png", [("Talon", RED, "NovaStar", GREEN), ("Zephyr", GREEN, "Kraken77", RED)], 2)
banner = scene(844, 324, 3)
ImageDraw.Draw(banner).text((422, 160), "ELIMINATED Kraken77", font=ImageFont.truetype("seguisb.ttf", 26), fill="white", anchor="mm")
banner.save(HERE / "banner_kill.png")
