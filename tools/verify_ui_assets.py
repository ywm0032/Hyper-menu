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
