"""make_brand.py: every picture with Tsunagi's logo or name in it, from assets\\brand (the mark, the icon and Cinzel SemiBold,
the name's font). They take the places of VanaCore's, which a modified version may not use (LICENSING.md, 4).

  pip install pillow
  python tools/make_brand.py
  python app/res/make_steam.py       (the Steam library's pictures, from the ones made here)
"""
import pathlib

from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
BRAND = ROOT / "assets" / "brand"
NAVY, HAIRLINE, IVORY = (11, 18, 32, 255), (230, 180, 121, 150), (255, 240, 220, 255)
CLEAR = (0, 0, 0, 0)


def mark():
    image = Image.open(BRAND / "mark.png").convert("RGBA")
    return image.crop(image.getchannel("A").point(lambda a: 255 if a > 8 else 0).getbbox())


def name(height, tracking=0.16):
    """TSUNAGI, its capitals `height` tall and openly spaced"""
    font = ImageFont.truetype(str(BRAND / "Cinzel-SemiBold.ttf"), round(height / 0.7))
    gap, x = font.size * tracking, 0
    image = Image.new("RGBA", (font.size * 9, font.size * 2), CLEAR)
    draw = ImageDraw.Draw(image)
    for letter in "TSUNAGI":
        draw.text((font.size + x, font.size // 4), letter, font=font, fill=IVORY)
        x += font.getlength(letter) + gap
    return image.crop(image.getchannel("A").getbbox())


def fit(image, width, height):
    scale = min(width / image.width, height / image.height)
    return image.resize((max(1, round(image.width * scale)), max(1, round(image.height * scale))), Image.LANCZOS)


def centred(size, image, back=CLEAR):
    out = Image.new("RGBA", size, back)
    out.alpha_composite(image, ((size[0] - image.width) // 2, (size[1] - image.height) // 2))
    return out


def lockup(width, height):
    """the mark, and the name to its right"""
    rings = fit(mark(), width, height)
    text = name(round(height * 0.42))
    gap = round(height * 0.24)
    out = Image.new("RGBA", (rings.width + gap + text.width, height), CLEAR)
    out.alpha_composite(rings, (0, (height - rings.height) // 2))
    out.alpha_composite(text, (rings.width + gap, (height - text.height) // 2))
    return fit(out, width, height)


def card(size, radius):
    """the navy panel with its amber hairline, drawn at four times the size for a smooth edge"""
    big = Image.new("RGBA", (size[0] * 4, size[1] * 4), CLEAR)
    ImageDraw.Draw(big).rounded_rectangle((4, 4, big.width - 5, big.height - 5), radius * 4, NAVY, HAIRLINE, 8)
    return big.resize(size, Image.LANCZOS)


def save(image, *paths):
    for path in paths:
        image.save(ROOT / path, optimize=True)
        print(path, *image.size)


def icon(*paths):
    small = {n: Image.open(BRAND / f"icon_{n}.png").convert("RGBA") for n in (16, 32, 48)} # (drawn for their size)
    master = Image.open(BRAND / "icon_1024.png").convert("RGBA")
    sizes = [16, 20, 24, 32, 40, 48, 64, 96, 128, 256]
    images = [small.get(n) or master.resize((n, n), Image.LANCZOS) for n in sizes]
    for path in paths:
        images[-1].save(ROOT / path, sizes=[(n, n) for n in sizes], append_images=images[:-1])
        print(path, *sizes)


def main():
    icon("app/res/VanaCore.ico", "src/launcher/VanaCore.ico")
    save(centred((256, 256), fit(mark(), 248, 248)), "app/res/logo.png", "addons/vanacore/vana/logo.png")
    save(centred((1024, 256), lockup(980, 220)), "addons/vanacore/vana/banner.png")
    banner = card((1280, 306), 28)
    banner.alpha_composite(centred(banner.size, lockup(1080, 200)))
    save(banner, "assets/banner.png")
    save(Image.open(BRAND / "icon_1024.png").convert("RGBA"), "assets/logo.png")
    save(centred((1024, 1024), fit(mark(), 780, 780), NAVY).convert("RGB"), "assets/logo_square.png")
    save(fit(mark(), 1000, 1000), "assets/logo_cutout.png")
    save(name(300), "assets/logo_text_transparent.png")
    save(centred((110, 110), fit(mark(), 78, 78)), "installer/logo.png")
    side = Image.new("RGBA", (328, 628), CLEAR)
    rings, text = fit(mark(), 210, 210), fit(name(60), 230, 60)
    side.alpha_composite(rings, ((328 - rings.width) // 2, 205))
    side.alpha_composite(text, ((328 - text.width) // 2, 205 + rings.height + 26))
    save(side, "installer/wizard.png")


if __name__ == "__main__":
    main()
