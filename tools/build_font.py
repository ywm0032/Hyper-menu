from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
root = Path(__file__).resolve().parents[1]
out = root / "resources"
out.mkdir(exist_ok=True)
font = ImageFont.truetype(str(root / "tools" / "assets" / "RobotoMono.ttf"), 20)
atlas = Image.new("RGBA", (512, 256), (0, 0, 0, 0))
draw = ImageDraw.Draw(atlas)
chars = list(range(32, 127))
cellw, cellh = 24, 32
ascent, descent = font.getmetrics()
rows = ['info face="Hyper Studio Mono" size=20 bold=0 italic=0 charset="" unicode=1 stretchH=100 smooth=1 aa=1 padding=0,0,0,0 spacing=0,0',
        f'common lineHeight={ascent+descent} base={ascent} scaleW=512 scaleH=256 pages=1 packed=0',
        'page id=0 file="studio-mono.png"', f'chars count={len(chars)}']
for i, code in enumerate(chars):
    c = chr(code)
    l, t, r, b = font.getbbox(c, anchor="ls")
    w, h = max(0, r-l), max(0, b-t)
    x, y = (i % 20)*cellw, (i // 20)*cellh
    if w and h:
        draw.text((x-l, y-t), c, font=font, anchor="ls", fill=(255,255,255,255))
    advance = round(font.getlength(c))
    rows.append(f'char id={code} x={x} y={y} width={w} height={h} xoffset={l} yoffset={ascent+t} xadvance={advance} page=0 chnl=15')
rows.append('kernings count=0')
atlas.save(out / "studio-mono.png")
(out / "studio-mono.fnt").write_text("\n".join(rows)+"\n", encoding="utf-8")
