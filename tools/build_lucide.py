"""Rasterize official Lucide SVG outlines to cached transparent PNGs."""
from pathlib import Path
from PIL import Image, ImageDraw
from svgpathtools import svg2paths2
from shutil import copyfile
root=Path(__file__).resolve().parents[1]
package=root/"tools"/"icon-deps"/"node_modules"/"lucide-static"
out=root/"resources"
mapping={"home":"house","bolt":"zap","bag":"shopping-bag","type":"type","code":"code-xml","calendar":"calendar-days","settings":"settings","gauge":"gauge","layers":"layers","speed":"chevrons-right","expand":"maximize","close":"x","left":"chevron-left","right":"chevron-right","edit":"pencil","check":"check","play":"play","save":"save","download":"download","reset":"rotate-ccw","plus":"plus","trash":"trash-2","search":"search","star":"star","star-fill":"star","flame":"flame","design":"grid-2x2","logic":"workflow","document":"file-text"}
S=12
for key, name in mapping.items():
    src=package/"icons"/(name+".svg")
    if not src.exists():
        aliases={"house":"home","code-xml":"code-2","grid-2x2":"grid"}
        src=package/"icons"/(aliases.get(name,name)+".svg")
    paths, attrs, svg=svg2paths2(str(src))
    assert svg.get("viewBox")=="0 0 24 24",name
    im=Image.new("RGBA",(24*S,24*S))
    d=ImageDraw.Draw(im)
    color=(255,255,255,255)
    sw=round(1.8*S)
    for path in paths:
        for part in path.continuous_subpaths():
            points=[]
            for seg in part:
                # Uniform samples plus rounded joints/caps preserve small details.
                for i in range(33):
                    z=seg.point(i/32)
                    points.append((round(z.real*S),round(z.imag*S)))
            if not points: continue
            if key=="star-fill": d.polygon(points,fill=color)
            d.line(points,fill=color,width=sw,joint="curve")
            r=sw/2
            for x,y in points:
                d.ellipse((x-r,y-r,x+r,y+r),fill=color)
    im=im.resize((144,144),Image.Resampling.LANCZOS)
    assert im.getchannel("A").getextrema()[1]==255,name
    im.save(out/("hm-"+key+".png"),optimize=True)
copyfile(package/"LICENSE",out/"Lucide-LICENSE.txt")
print("Rendered",len(mapping),"official Lucide icons")
