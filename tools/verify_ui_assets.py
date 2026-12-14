"""Validate exactly what will ship with the private native package."""
import json
import re
from pathlib import Path

from PIL import Image

root = Path(__file__).resolve().parents[1]
out = root / "resources"
manifest = json.loads((root / "mod.json").read_text(encoding="utf-8"))
files = manifest["resources"]["files"]
assert len(files) == len(set(files))
source = "\n".join(p.read_text(encoding="utf-8") for p in (root / "src").iterdir() if p.suffix in (".cpp", ".inc", ".hpp"))
required = set(re.findall(r'"([^"]+\.(?:png|fnt))"_spr', source))
for name in list(required):
    if name.endswith(".fnt"):
        font = (out / name).read_text(encoding="utf-8")
        pages = re.findall(r'page id=\d+ file="([^"]+)"', font)
        glyphs = re.findall(r"^char id=(\d+) x=(\d+) y=(\d+) width=(\d+) height=(\d+)", font, re.M)
        assert len(pages) == 1 and [int(g[0]) for g in glyphs] == list(range(32, 127)), name
        # Sampling around a glyph must never pick up a neighbouring character.
        with Image.open(out / pages[0]) as atlas:
            density = 2 if name == "hm-ui-display.fnt" else 1
            assert atlas.size == (1024 * density, 512 * density), name
            assert f"scaleW={atlas.width} scaleH={atlas.height}" in font, name
            pad = 7 * density
            alpha = atlas.getchannel("A")
            for values in glyphs:
                code, x, y, w, h = map(int, values)
                assert x >= pad and y >= pad and x+w+pad <= atlas.width and y+h+pad <= atlas.height, name
                if code != 32:
                    assert alpha.crop((x, y, x+w, y+h)).getbbox() == (0, 0, w, h), (name, code)
                border = alpha.crop((x-pad, y-pad, x+w+pad, y+h+pad))
                border.paste(0, (pad, pad, w+pad, h+pad))
                assert border.getbbox() is None, (name, code)
        required.update(pages)
for name in ("Lucide-LICENSE.txt", "RobotoMono-OFL.txt", "Inter-OFL.txt", "TouchImage-LICENSE.txt"):
    required.add(name)
    assert (out / name).stat().st_size > 500
expected = {"resources/" + name for name in required}
assert expected == set(files), expected.symmetric_difference(files)
for path in files:
    p = root / path
    assert p.is_file(), path
    if p.suffix == ".png":
        with Image.open(p) as im:
            im.verify()
assert (out / "hm-brand.png").read_bytes() == (root / "logo.png").read_bytes()
assert "CCClippingNode::create" not in source and "RailViewport" in source

# All surfaces are single-colour nine-slices, including the selected controls.
for name in ("panel", "shell", "button", "accent", "feature", "avatar-frame", "switch-on", "switch-off", "dot"):
    with Image.open(out / f"hm-{name}.png") as im:
        w, h = im.size
        interior = im.crop((w // 4, h // 4, 3 * w // 4, 3 * h // 4))
        assert len(interior.getcolors()) == 1, name
        assert im.getpixel((0, 0))[3] == 0, name
        if name in ("panel", "shell"):
            r, g, b, a = im.getpixel((w // 2, h // 2))
            assert max(r, g, b) <= 24 and 170 < a < 240, name

# No one-pixel rim, transparent centre, rounded luminous corners at every ratio.
for name in ("ambient", "ambient-wide", "ambient-narrow"):
    with Image.open(out / f"hm-{name}.png") as im:
        a = im.getchannel("A")
        w, h = im.size
        assert a.getpixel((w // 2, h // 2)) == 0, name
        assert a.getpixel((0, 0)) > a.getpixel((0, h // 2)) > 125, name
        assert a.getpixel((0, 0)) == a.getpixel((w - 1, 0)), name
        for row in ([a.getpixel((w // 2, y)) for y in range(h // 2)],
                    [a.getpixel((x, h // 2)) for x in range(w // 2)]):
            assert len(set(row)) > 24 and row[-1] == 0, name
            assert max(abs(b - c) for b, c in zip(row, row[1:])) <= 8, name

# Check the whole Lucide set and detect an icon missing from the package.
icons = json.loads((root / "tools" / "lucide.json").read_text(encoding="utf-8"))
for name in icons:
    assert f"hm-{name}.png" in required, name
    with Image.open(out / f"hm-{name}.png") as im:
        assert im.size == (144, 144), name
        assert im.getchannel("A").getextrema() == (0, 255), name
print(f"Verified {len(files)} resources, including {len(icons)} Lucide icons")
