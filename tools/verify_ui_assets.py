from pathlib import Path
from PIL import Image
import json
import re
root=Path(__file__).resolve().parents[1]
files=json.loads((root/"mod.json").read_text())["resources"]["files"]
assert len(files)==len(set(files))
for path in files:
    p=root/path
    assert p.is_file(),path
    if p.suffix==".png":
        with Image.open(p) as im:
            im.verify()
source=(root/"src/main.cpp").read_text()
for name in re.findall(r'"(hm-[^"]+\.(?:png|fnt))"_spr',source):
    assert "resources/"+name in files,name
assert "CCClippingNode::create" not in source
assert (root/"resources/hm-brand.png").read_bytes()==(root/"logo.png").read_bytes()
for name in ["hm-feature","hm-peek-left","hm-peek-right","hm-ui-regular","hm-ui-bold"]:
    with Image.open(root/"resources"/(name+".png")) as im:
        assert im.getchannel("A").getextrema()[1]>0,name
print("UI textures, fonts, resource paths and stencil-free rendering checks passed")

# Check genuine transparent corners and a continuous glow falloff.
with Image.open(root/"resources/hm-feature.png") as im:
    a=im.getchannel("A")
    assert a.getpixel((0,0))==0 and a.getpixel((im.width//2,im.height//2))==255
with Image.open(root/"resources/hm-edge-top.png") as im:
    a=im.getchannel("A");x=im.width//2
    assert a.getpixel((x,0))>180 and a.getpixel((x,im.height-1))==0
    assert len(set(a.getpixel((x,y)) for y in range(im.height)))>24
assert "RailViewport" in source and "roundedAsset" in source

# Approved surfaces use a constant interior fill; only edge ambient varies.
for name in ["profile","log","rail","studio","welcome","button","button-active","square-active","feature","float-nav"]:
    with Image.open(root/"resources"/("hm-"+name+".png")) as im:
        assert im.getpixel((im.width//2,im.height//3))==im.getpixel((im.width//2,im.height*2//3)),name
        assert im.getchannel("A").getpixel((0,0))==0,name
for name in ["ambient","ambient-wide","ambient-narrow"]:
    with Image.open(root/"resources"/("hm-"+name+".png")) as im:
        a=im.getchannel("A")
        assert a.getpixel((im.width//2,0))>80 and a.getpixel((im.width//2,im.height//2))==0,name
        assert len(set(a.getpixel((im.width//2,y)) for y in range(im.height)))>24,name

for name in ["home","bolt","bag","type","code","calendar","settings","design","logic","document","flame","star"]:
    with Image.open(root/"resources"/("hm-"+name+".png")) as im:
        assert im.size==(144,144),name
        assert im.getchannel("A").getextrema()==(0,255),name
assert "rebaseRail" in source
