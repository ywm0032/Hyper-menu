"""Build the native flat surfaces and cached alpha masks. Icons come from build_lucide."""
from math import atan2, exp, hypot, tau
from colorsys import hsv_to_rgb
from pathlib import Path
from shutil import copyfile

from PIL import Image, ImageDraw, ImageFilter

out = Path(__file__).resolve().parents[1] / "resources"
out.mkdir(exist_ok=True)
white = (255, 255, 255, 255)


def save(name, image):
    image.save(out / f"hm-{name}.png", optimize=True)


def rounded(name, colour, edge=None, size=(96, 96), radius=34):
    # 34/96 matches the nine-slice caps in roundedAsset.
    scale = 4
    w, h = (s * scale for s in size)
    im = Image.new("RGBA", (w, h))
    ImageDraw.Draw(im).rounded_rectangle(
        (0, 0, w - 1, h - 1), radius * scale, fill=colour, outline=edge, width=6
    )
    save(name, im.resize(size, Image.Resampling.LANCZOS))


copyfile(out.parent / "logo.png", out / "hm-brand.png")
save("dim", Image.new("RGBA", (4, 4), (7, 4, 10, 255)))
rounded("panel", (17, 14, 22, 211), (61, 55, 69, 202))
rounded("shell", (9, 7, 13, 232), (52, 45, 61, 217))
rounded("button", (29, 27, 34, 229), (65, 60, 72, 222))
rounded("accent", white)
rounded("feature", white)
rounded("avatar-frame", (14, 12, 19, 215), (66, 60, 77, 235))
rounded("switch-on", white, size=(92, 48), radius=24)
rounded("switch-off", (83, 80, 95, 207), size=(92, 48), radius=24)
rounded("dot", white, radius=48)


def halo(name, w, h, padding, radius, blur):
    # Neutral shadows behind the launcher and notices.
    mask = Image.new("L", (w + 2 * padding, h + 2 * padding))
    ImageDraw.Draw(mask).rounded_rectangle(
        (padding, padding, padding + w - 1, padding + h - 1), radius, fill=255
    )
    image = Image.new("RGBA", mask.size, white)
    image.putalpha(mask.filter(ImageFilter.GaussianBlur(blur)))
    save(name, image)


halo("orb-halo", 76, 76, 26, 38, 10)


def ambient(name, w, h):
    # Distance from one rounded screen perimeter. Two co-centred soft
    # falloffs keep the corners luminous without a narrow perimeter stroke.
    image = Image.new("RGBA", (w, h))
    pixels = image.load()
    radius = .095 * h
    for y in range(h):
        v = y / (h - 1)
        dy = min(y, h - 1 - y)
        for x in range(w):
            dx = min(x, w - 1 - x)
            qx, qy = radius - dx, radius - dy
            d = radius - hypot(max(qx, 0), max(qy, 0)) - min(max(qx, qy), 0)
            distance = max(0, d) / h
            falloff = .65 * exp(-.5 * (distance / .032)**2) + .35 * exp(-.5 * (distance / .077)**2)
            corner = exp(-.5 * ((dx * dx + dy * dy) / (.085 * h)**2))
            side = exp(-.5 * (dx / (.115 * h))**2)
            power = .265 + .18 * v**3 + .28 * side + .43 * corner
            pixels[x, y] = (255, 255, 255, round(255 * min(1, power * falloff)))
    save(name, image)


ambient("ambient", 640, 360)
ambient("ambient-wide", 864, 360)
ambient("ambient-narrow", 520, 360)

# Wheel, slider and high-contrast marker are cached textures. The native
# picker changes just the sprite tint and marker positions during a drag.
def picker():
    n = 384
    wheel = Image.new("RGBA", (n, n))
    pixels = wheel.load()
    for y in range(n):
        for x in range(n):
            dx, dy = x + .5 - n / 2, n / 2 - y - .5
            distance = hypot(dx, dy)
            coverage = min(1, n / 2 + .5 - distance)
            if coverage > 0:
                rgb = hsv_to_rgb((atan2(dy, dx) / tau) % 1, min(1, distance * 2 / n), 1)
                pixels[x, y] = (*[round(255 * v) for v in rgb], round(255 * coverage))
    save("wheel", wheel)
    ramp = Image.new("RGBA", (256, 4))
    for x in range(256):
        for y in range(4):
            ramp.putpixel((x, y), (x, x, x, 255))
    save("value", ramp)
    ring = Image.new("RGBA", (256, 256))
    pen = ImageDraw.Draw(ring)
    for inset, colour in ((0, (0, 0, 0, 205)), (9, white), (28, (0, 0, 0, 205)), (36, (0, 0, 0, 0))):
        pen.ellipse((inset, inset, 255-inset, 255-inset), fill=colour)
    save("ring", ring.resize((80, 80), Image.Resampling.LANCZOS))


picker()
