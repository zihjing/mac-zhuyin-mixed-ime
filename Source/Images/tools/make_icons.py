#!/usr/bin/env python3
"""Draws every icon of AutoIME (自動輸入法) and writes it into Source/Images.

    python make_icons.py <NotoSansTC[wght].ttf> [--preview <dir>]

The glyphs come from Noto Sans TC (SIL Open Font License), the variable font
from https://github.com/google/fonts/tree/main/ofl/notosanstc. The font is not
kept in this repository; download it and pass its path.

What is written:
  Bopomofo.tiff, Bopomofo@2x.tiff            menu bar icon of the main mode
  PlainBopomofo.tiff, PlainBopomofo@2x.tiff  menu bar icon of 傳統注音
  Images.xcassets/AppIcon.appiconset/*.png   the app's icon
  Images.xcassets/AlertIcon.imageset/*.png   the icon shown in alerts

The design: a graphite plate whose left half carries a white ㄅ and whose right
half is a white panel carrying a graphite A (Zhuyin and English side by side).
傳統注音 has no mixed input, so its icon is the ㄅ alone on a two-tone plate.

With --preview, enlarged copies on light and dark backgrounds are written to
the given folder so the result can be looked at without a Mac.

Requires Pillow.
"""
import argparse
import os

from PIL import Image, ImageDraw, ImageFilter, ImageFont

GRAPHITE = (52, 58, 66, 255)
GRAPHITE_LIGHT = (88, 96, 106, 255)
WHITE = (255, 255, 255, 255)

HERE = os.path.dirname(os.path.abspath(__file__))
IMAGES = os.path.dirname(HERE)


class Painter:
    def __init__(self, font_path):
        self.font_path = font_path

    def font(self, size, weight):
        f = ImageFont.truetype(self.font_path, int(round(size)))
        f.set_variation_by_axes([weight])
        return f

    def glyph(self, image, text, cx, cy, size, weight, fill):
        """Draws text with its ink box centred on (cx, cy)."""
        draw = ImageDraw.Draw(image)
        f = self.font(size, weight)
        left, top, right, bottom = draw.textbbox((0, 0), text, font=f)
        draw.text((cx - (left + right) / 2, cy - (top + bottom) / 2), text, font=f, fill=fill)


def rounded_mask(size, box, radius):
    mask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(mask).rounded_rectangle(box, radius=radius, fill=255)
    return mask


def vertical_gradient(size, top, bottom):
    column = Image.new("RGBA", (1, size))
    for y in range(size):
        t = y / (size - 1)
        column.putpixel((0, y), tuple(int(round(a + (b - a) * t)) for a, b in zip(top, bottom)))
    return column.resize((size, size))


def draw_mixed(painter, image, box, radius, color, heavy):
    """The main design inside box = (x0, y0, x1, y1) of image.

    heavy: thicker, larger glyphs for the 16 px menu bar icon.
    """
    x0, y0, x1, y1 = box
    side = x1 - x0
    size = image.width
    inset = side / 16
    panel = rounded_mask(
        size, (x0 + side / 2, y0 + inset, x1 - inset - 1, y1 - inset - 1), radius * 0.6
    )
    image.paste(Image.new("RGBA", image.size, WHITE), (0, 0), panel)
    # ㄅ is drawn a little larger than A: its strokes are thinner and it has
    # more empty space inside, so at equal size it looks smaller.
    latin_size = side * (0.60 if heavy else 0.56)
    zhuyin_size = side * (0.63 if heavy else 0.61)
    painter.glyph(image, "ㄅ", x0 + side * 0.268, y0 + side * 0.5, zhuyin_size, 900, WHITE)
    painter.glyph(image, "A", x0 + side * 0.72, y0 + side * 0.5, latin_size, 900, color)


def draw_plain(painter, image, box, heavy):
    x0, y0, x1, y1 = box
    side = x1 - x0
    painter.glyph(
        image, "ㄅ", x0 + side * 0.5, y0 + side * 0.5, side * 0.80, 800 if heavy else 700, WHITE
    )


def menu_icon(painter, pixels, plain):
    """A menu bar icon: the plate fills the whole canvas."""
    scale = 16
    size = 32 * scale
    box = (0, 0, size, size)
    radius = size * 0.2
    fill = Image.new("RGBA", (size, size), GRAPHITE)
    if plain:
        ImageDraw.Draw(fill).polygon([(size, 0), (size, size), (0, size)], fill=GRAPHITE_LIGHT)
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    image.paste(fill, (0, 0), rounded_mask(size, (0, 0, size - 1, size - 1), radius))
    heavy = pixels <= 16
    if plain:
        draw_plain(painter, image, box, heavy)
    else:
        draw_mixed(painter, image, box, radius, GRAPHITE, heavy)
    return image.resize((pixels, pixels), Image.LANCZOS)


def app_icon_master(painter):
    """The app icon at 1024 px, on Apple's grid: an 824 px plate with a shadow."""
    scale = 2
    size = 1024 * scale
    x0 = y0 = 100 * scale
    x1 = y1 = 924 * scale
    radius = 185 * scale
    plate = rounded_mask(size, (x0, y0, x1 - 1, y1 - 1), radius)

    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    shadow.paste(Image.new("RGBA", (size, size), (0, 0, 0, 80)), (0, 10 * scale), plate)
    image.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(10 * scale)))

    gradient = vertical_gradient(size, (66, 73, 82, 255), (40, 45, 52, 255))
    image.paste(gradient, (0, 0), plate)
    draw_mixed(painter, image, (x0, y0, x1, y1), radius, (46, 52, 60, 255), heavy=False)
    return image.resize((1024, 1024), Image.LANCZOS)


def save_tiff(image, path):
    # Like the files this replaces: 8-bit RGB plus alpha, uncompressed, 72 dpi.
    # One difference: Pillow writes plain (unassociated) alpha, the old files
    # had premultiplied alpha. The TIFF says which one it is.
    image.save(path, format="TIFF", compression="raw", dpi=(72, 72))


def on_background(image, color, zoom):
    big = image.resize((image.width * zoom, image.height * zoom), Image.NEAREST)
    canvas = Image.new("RGBA", (big.width + 2 * zoom, big.height + 2 * zoom), color)
    canvas.alpha_composite(big, (zoom, zoom))
    return canvas


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("font", help="path to the Noto Sans TC variable font")
    parser.add_argument("--preview", help="folder for enlarged preview pictures")
    args = parser.parse_args()
    painter = Painter(args.font)

    menu = {}
    for name, plain in (("Bopomofo", False), ("PlainBopomofo", True)):
        for suffix, pixels in (("", 16), ("@2x", 32)):
            icon = menu_icon(painter, pixels, plain)
            menu[name + suffix] = icon
            save_tiff(icon, os.path.join(IMAGES, name + suffix + ".tiff"))

    master = app_icon_master(painter)
    app_dir = os.path.join(IMAGES, "Images.xcassets", "AppIcon.appiconset")
    for pixels in (16, 32, 64, 128, 256, 512, 1024):
        master.resize((pixels, pixels), Image.LANCZOS).save(
            os.path.join(app_dir, "%dX%d.png" % (pixels, pixels)), optimize=True
        )
    alert_dir = os.path.join(IMAGES, "Images.xcassets", "AlertIcon.imageset")
    for filename, pixels in (("64X64.png", 64), ("128X128.png", 128), ("192x192.png", 192)):
        master.resize((pixels, pixels), Image.LANCZOS).save(
            os.path.join(alert_dir, filename), optimize=True
        )

    if args.preview:
        os.makedirs(args.preview, exist_ok=True)
        light, dark = (236, 236, 236, 255), (38, 38, 40, 255)
        tiles = []
        for key in ("Bopomofo", "Bopomofo@2x", "PlainBopomofo", "PlainBopomofo@2x"):
            zoom = 16 if menu[key].width == 16 else 8
            tiles.append([on_background(menu[key], bg, zoom) for bg in (light, dark)])
        width = sum(pair[0].width for pair in tiles)
        sheet = Image.new("RGBA", (width, tiles[0][0].height * 2), WHITE)
        x = 0
        for pair in tiles:
            sheet.paste(pair[0], (x, 0))
            sheet.paste(pair[1], (x, pair[0].height))
            x += pair[0].width
        sheet.save(os.path.join(args.preview, "menu-icons-enlarged.png"))

        # The menu icons at their real size, the way a menu bar shows them.
        bar = Image.new("RGBA", (360, 88), WHITE)
        for row, bg in enumerate((light, dark)):
            ImageDraw.Draw(bar).rectangle((0, row * 44, 360, row * 44 + 43), fill=bg)
            for col, key in enumerate(("Bopomofo@2x", "PlainBopomofo@2x", "Bopomofo", "PlainBopomofo")):
                icon = menu[key]
                bar.alpha_composite(icon, (30 + col * 80, row * 44 + (44 - icon.height) // 2))
        bar.save(os.path.join(args.preview, "menu-icons-actual-size.png"))

        app = Image.new("RGBA", (512 + 256 + 128 + 64 + 32 + 16 + 140, 552), light)
        x = 20
        for pixels in (512, 256, 128, 64, 32, 16):
            app.alpha_composite(master.resize((pixels, pixels), Image.LANCZOS), (x, 20))
            x += pixels + 20
        app.save(os.path.join(args.preview, "app-icon.png"))

    print("icons written to", IMAGES)


if __name__ == "__main__":
    main()
