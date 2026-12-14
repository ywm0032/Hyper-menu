"""Pack larger, padded glyphs for the native menu and the editable source view."""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
out = root / "resources"
out.mkdir(exist_ok=True)


def bake(name, family, source, pixels, weight, density=1):
    pixels *= density
    font = ImageFont.truetype(str(root / "tools" / "assets" / source), pixels)
    if source in ("Inter.ttf", "RobotoMono.ttf"):
        axes = font.get_variation_axes()
        font.set_variation_by_axes([
            weight if "Weight" in str(axis["name"]) else axis["default"] for axis in axes
        ])
    ascent, descent = font.getmetrics()
    # Leave a full gutter on every side, including at the smaller mip levels.
    columns = 14
    atlas = Image.new("RGBA", (1024 * density, 512 * density))
    cell_w, cell_h, margin = atlas.width // columns, atlas.height // 7, 7 * density
    draw = ImageDraw.Draw(atlas)
    rows = [
        f'info face="{family}" size={pixels} bold={int(weight >= 600)} italic=0 charset="" unicode=1 stretchH=100 smooth=1 aa=1 padding=0,0,0,0 spacing=0,0',
        f'common lineHeight={ascent + descent} base={ascent} scaleW={atlas.width} scaleH={atlas.height} pages=1 packed=0',
        f'page id=0 file="{name}.png"', 'chars count=95'
    ]
    for i, code in enumerate(range(32, 127)):
        c = chr(code)
        l, t, r, b = font.getbbox(c, anchor="ls")
        w, h = r - l, b - t
        x, y = i % columns * cell_w + margin, i // columns * cell_h + margin
        assert w + 2 * margin <= cell_w and h + 2 * margin <= cell_h and y + h < atlas.height
        if w and h:
            draw.text((x-l, y-t), c, font=font, anchor="ls", fill="white")
            # Preserve advances and baselines. Cocos uses each glyph's rectangle
            # to centre a run, so transparent side bearings belong in offsets.
            left, top, right, bottom = atlas.crop((x, y, x+w, y+h)).getchannel("A").getbbox()
            x, y, l, t = x+left, y+top, l+left, t+top
            w, h = right-left, bottom-top
        rows.append(f'char id={code} x={x} y={y} width={w} height={h} xoffset={l} yoffset={ascent+t} xadvance={round(font.getlength(c))} page=0 chnl=15')
    rows.append('kernings count=0')
    atlas.save(out / f"{name}.png", optimize=True)
    (out / f"{name}.fnt").write_text("\n".join(rows)+"\n", encoding="utf-8")


bake("studio-mono", "Hyper Studio Mono", "RobotoMono.ttf", 42, 400)
bake("hm-ui-regular", "Inter", "Inter.ttf", 48, 400)
bake("hm-ui-bold", "Inter", "Inter.ttf", 48, 700)
bake("hm-ui-display", "Inter Display", "Inter.ttf", 48, 700, density=2)
bake("hm-light", "Inter Light", "Inter.ttf", 48, 300)
bake("hm-black", "Inter Black", "Inter.ttf", 48, 900)
bake("hm-mono-bold", "Roboto Mono Bold", "RobotoMono.ttf", 42, 700)
