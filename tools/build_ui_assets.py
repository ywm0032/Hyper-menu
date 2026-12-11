"""Generate original, antialiased Hyper UI assets. No external runtime rendering."""
from pathlib import Path
from math import sin, cos, pi, hypot
from PIL import Image, ImageDraw, ImageFilter, ImageChops
out = Path(__file__).resolve().parents[1] / "resources"
out.mkdir(exist_ok=True)
def save(name, image):
    image.save(out / ("hm-" + name + ".png"), optimize=True)

# A continuous Gaussian alpha falloff, not a series of visible outlines.
# The mask is hollowed to keep the centre transparent and preserve text contrast.
for name, w, h, radius, padding, sigma in [
    ("glow-panel", 440, 245, 14, 18, 5.0),
    ("glow-wide", 480, 245, 14, 18, 5.0),
    ("glow-card", 120, 57, 7, 18, 4.0),
]:
    k=2
    sz=((w+2*padding)*k,(h+2*padding)*k)
    shape=Image.new("L",sz)
    ImageDraw.Draw(shape).rounded_rectangle((padding*k,padding*k,(padding+w)*k-1,(padding+h)*k-1),radius*k,fill=255)
    blurred=shape.filter(ImageFilter.GaussianBlur(sigma*k))
    # Preserve an airy inner fringe, but not an opaque coloured rectangle.
    alpha=ImageChops.subtract(blurred,shape.point(lambda a: int(a*.80))).point(lambda a:min(255,int(a*1.55)))
    image=Image.new("RGBA",sz,(255,255,255,0));image.putalpha(alpha)
    assert 0<alpha.getextrema()[1]<=255 and alpha.getpixel((0,0))==0
    save(name,image)

# A smooth shaded orb and a separate radial Gaussian halo.
n=128
orb=Image.new("RGBA",(n,n)); halo=Image.new("RGBA",(n,n))
for y in range(n):
    for x in range(n):
        dx=(x+0.5-n/2)/(n/2);dy=(y+0.5-n/2)/(n/2);r=hypot(dx,dy)
        a=max(0,min(1,(1-r)*n/2))
        if a:
            shade=max(0,min(1,.38+.47*(1-dy)/2+.18*max(0,1-hypot(dx+.34,dy+.40)*1.35)))
            v=int(255*shade);orb.putpixel((x,y),(v,v,v,int(255*a)))
        # Fade completely at the canvas edge.
        alpha=int(145*pow(2.718281828,-5.8*r*r)*max(0,min(1,(1-r)*10)))
        halo.putpixel((x,y),(255,255,255,alpha))
save("orb",orb);save("orb-halo",halo)

# Consistent rounded stroke icons, original paths on a 24-unit grid.
S=8
def icon(name, fn):
    im=Image.new("RGBA",(24*S,24*S));d=ImageDraw.Draw(im)
    ink=(255,255,255,255)
    def line(points,width=1.8):
        pts=[(round(x*S),round(y*S)) for x,y in points];w=round(width*S)
        d.line(pts,fill=ink,width=w,joint="curve")
        rad=w/2
        for x,y in (pts[0],pts[-1]):d.ellipse((x-rad,y-rad,x+rad,y+rad),fill=ink)
    def ring(x,y,r,width=1.8):
        d.ellipse(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),outline=ink,width=round(width*S))
    def rounded(x,y,w,h,r=2):
        d.rounded_rectangle((x*S,y*S,(x+w)*S,(y+h)*S),r*S,outline=ink,width=round(1.8*S))
    def arc(x,y,r,a,b,width=1.8):
        pts=[(x+r*cos(t*pi/180),y+r*sin(t*pi/180)) for t in [a+(b-a)*i/36 for i in range(37)]]
        line(pts,width)
    def poly(points):
        d.polygon([(round(x*S),round(y*S)) for x,y in points],fill=ink)
    fn(line,ring,rounded,arc,poly)
    save(name,im.resize((72,72),Image.Resampling.LANCZOS))
icon("home",lambda l,c,b,a,p:(l([(3,10),(12,3),(21,10)]),l([(5,9),(5,20),(10,20),(10,14),(14,14),(14,20),(19,20),(19,9)])))
icon("bolt",lambda l,c,b,a,p:l([(13,2),(5,13),(11,13),(10,22),(19,10),(13,10),(13,2)]))
icon("bag",lambda l,c,b,a,p:(b(4,8,16,13,2),a(12,8,4,180,360),l([(8,11),(8,12)]),l([(16,11),(16,12)])))
icon("type",lambda l,c,b,a,p:(l([(4,5),(20,5)]),l([(12,5),(12,20)]),l([(8,20),(16,20)]),l([(4,5),(4,8)]),l([(20,5),(20,8)])))
icon("code",lambda l,c,b,a,p:(l([(8,6),(2.5,12),(8,18)]),l([(16,6),(21.5,12),(16,18)]),l([(14,4),(10,20)])))
icon("calendar",lambda l,c,b,a,p:(b(3,5,18,16,2),l([(3,10),(21,10)]),l([(8,3),(8,7)]),l([(16,3),(16,7)]),l([(8,14),(10,14)]),l([(14,14),(16,14)]),l([(8,17),(10,17)])))
def gear(l,c,b,a,p):
    points=[]
    for i in range(32):
        angle=2*pi*i/32;rr=9 if i%4 in (1,2) else 7
        points.append((12+rr*cos(angle),12+rr*sin(angle)))
    l(points+[points[0]],1.6);c(12,12,3.1,1.6)
icon("settings",gear)
icon("gauge",lambda l,c,b,a,p:(a(12,13,8,180,360),l([(4,13),(4,18),(20,18),(20,13)]),l([(12,13),(16,8)]),c(12,13,1.1,1.4)))
icon("layers",lambda l,c,b,a,p:(l([(12,3),(21,8),(12,13),(3,8),(12,3)]),l([(3,12),(12,17),(21,12)]),l([(3,16),(12,21),(21,16)])))
icon("speed",lambda l,c,b,a,p:(l([(4,5),(11,12),(4,19)]),l([(12,5),(19,12),(12,19)])))
icon("expand",lambda l,c,b,a,p:[(l([(x+sx*4,y),(x,y),(x,y+sy*4)])) for x,y,sx,sy in [(4,4,1,1),(20,4,-1,1),(4,20,1,-1),(20,20,-1,-1)]])
icon("close",lambda l,c,b,a,p:(l([(6,6),(18,18)]),l([(18,6),(6,18)])))
icon("left",lambda l,c,b,a,p:l([(15,5),(8,12),(15,19)]))
icon("right",lambda l,c,b,a,p:l([(9,5),(16,12),(9,19)]))
icon("edit",lambda l,c,b,a,p:(l([(4,20),(5,15),(16,4),(20,8),(9,19),(4,20)]),l([(14,6),(18,10)])))
icon("check",lambda l,c,b,a,p:l([(4,12),(9,17),(20,6)]))
icon("play",lambda l,c,b,a,p:l([(7,4),(20,12),(7,20),(7,4)]))
icon("save",lambda l,c,b,a,p:(l([(4,4),(17,4),(20,7),(20,20),(4,20),(4,4)]),l([(8,4),(8,10),(16,10),(16,4)]),b(8,14,8,6,1)))
icon("download",lambda l,c,b,a,p:(l([(12,3),(12,15)]),l([(7,10),(12,15),(17,10)]),l([(4,16),(4,20),(20,20),(20,16)])))
icon("reset",lambda l,c,b,a,p:(a(12,12,8,-135,155),l([(3,3),(3,9),(9,9)])))
icon("plus",lambda l,c,b,a,p:(l([(12,4),(12,20)]),l([(4,12),(20,12)])))
icon("trash",lambda l,c,b,a,p:(l([(4,7),(20,7)]),l([(9,7),(9,4),(15,4),(15,7)]),l([(6,7),(7,20),(17,20),(18,7)]),l([(10,10),(10,17)]),l([(14,10),(14,17)])))
icon("search",lambda l,c,b,a,p:(c(10,10,6),l([(14.5,14.5),(20,20)])))
def starpoints():
    return [(12+(9 if i%2==0 else 4.2)*cos(-pi/2+i*pi/5),12+(9 if i%2==0 else 4.2)*sin(-pi/2+i*pi/5)) for i in range(10)]
icon("star",lambda l,c,b,a,p:l(starpoints()+[starpoints()[0]],1.6))
icon("star-fill",lambda l,c,b,a,p:p(starpoints()))

# Native UI branding is the exact existing mod logo, not a redrawn variant.
from shutil import copyfile
copyfile(out.parent / "logo.png", out / "hm-brand.png")

# Matte, gently shaded surfaces: no reflections, streaks, liquid glass or fake shine.
def matte(name,w,h,r,top,bottom,border=(75,69,95,105)):
    k=3
    size=(w*k,h*k)
    im=Image.new("RGBA",size)
    d=ImageDraw.Draw(im)
    for y in range(size[1]):
        t=y/max(1,size[1]-1)
        c=tuple(round(a+(b-a)*t) for a,b in zip(top,bottom))
        d.line((0,y,size[0]-1,y),fill=c)
    mask=Image.new("L",size)
    ImageDraw.Draw(mask).rounded_rectangle((0,0,size[0]-1,size[1]-1),r*k,fill=255)
    im.putalpha(ImageChops.multiply(im.getchannel("A"),mask))
    if border:
        edge=Image.new("RGBA",size)
        ImageDraw.Draw(edge).rounded_rectangle((1,1,size[0]-2,size[1]-2),r*k,outline=border,width=k)
        im=Image.alpha_composite(im,edge)
    save(name,im.resize((w*2,h*2),Image.Resampling.LANCZOS))
matte("profile",130,45,8,(53,38,76,255),(28,25,43,255),(99,70,142,100))
matte("log",130,148,8,(32,29,44,255),(22,21,32,255),(73,66,94,90))
matte("rail",280,112,9,(28,26,40,255),(17,16,25,255),(73,66,94,90))
matte("studio",280,74,9,(44,35,59,255),(25,23,37,255),(92,76,119,100))
# Selected card is tinted by the selected accent in Cocos, side cards are muted.
matte("feature",180,61,9,(244,183,255,255),(111,70,165,255),(247,222,255,200))
matte("feature-side",180,61,9,(66,61,84,255),(37,35,53,255),(140,128,177,125))
matte("switch-on",23,12,6,(242,242,242,255),(185,185,185,255),None)
matte("switch-off",23,12,6,(89,86,106,255),(66,64,83,255),None)
knob=Image.new("RGBA",(72,72))
ImageDraw.Draw(knob).ellipse((2,2,69,69),fill=(246,244,252,255))
save("knob",knob.resize((36,36),Image.Resampling.LANCZOS))

matte("nav",228,27,8,(33,30,45,255),(25,23,35,255),(78,72,99,90))
matte("button",96,24,6,(49,45,66,255),(32,30,45,255),(110,102,139,90))
matte("button-active",96,24,6,(245,199,255,255),(152,95,201,255),(244,224,255,150))
matte("icon-tile",28,28,7,(237,198,255,255),(131,91,184,255),(232,213,255,110))
# Side previews are pre-cropped from a full rounded card. No stencil buffer needed.
with Image.open(out / "hm-feature-side.png") as side:
    width,height=side.size
    span=94
    save("peek-left",side.crop((width-span,0,width,height)))
    save("peek-right",side.crop((0,0,span,height)))
icon("flame",lambda l,c,b,a,p:p([(13,1),(15,7),(19,5),(22,13),(20,19),(16,22),(9,22),(4,19),(2,14),(5,8),(8,12),(10,5),(11,10)]))
icon("design",lambda l,c,b,a,p:(b(3,3,18,18,2),l([(12,3),(12,21)]),l([(3,10),(21,10)])))
icon("logic",lambda l,c,b,a,p:(c(12,5,3),c(5,19,3),c(19,19,3),l([(12,8),(12,12),(5,12),(5,16)]),l([(12,12),(19,12),(19,16)])))

# Dedicated aspect-ratio assets avoid distorted corner radii on icon buttons.
matte("square",28,24,7,(45,41,60,255),(28,26,39,255),(104,95,134,80))
matte("square-active",28,24,7,(239,176,255,255),(116,65,163,255),(235,209,255,155))
matte("medium",48,24,7,(45,41,60,255),(28,26,39,255),(104,95,134,80))
matte("medium-active",48,24,7,(239,176,255,255),(116,65,163,255),(235,209,255,155))
matte("badge",25,13,5,(197,146,244,255),(124,78,170,255),None)
matte("avatar-frame",34,34,7,(27,23,40,255),(15,14,23,255),(159,117,222,175))
matte("shell",440,245,14,(18,17,26,249),(11,10,18,249),(151,100,222,185))
matte("shell-wide",480,245,14,(18,17,26,249),(11,10,18,249),(151,100,222,185))
# A neutral, genuinely round dot texture, separate from the switch thumb.
dot=Image.new("RGBA",(96,96))
ImageDraw.Draw(dot).ellipse((1,1,94,94),fill=(255,255,255,255))
save("dot",dot.resize((48,48),Image.Resampling.LANCZOS))
icon("document",lambda l,c,b,a,p:(l([(5,3),(14,3),(20,9),(20,21),(5,21),(5,3)]),l([(14,3),(14,9),(20,9)]),l([(9,12),(16,12)]),l([(9,16),(16,16)])))
# Soft diagonal tonal variation, entirely matte; no glass reflections or streaks.
def tonal(name,w,h,r,base,light,edge,spot=(.12,.15)):
    k=3; size=(w*k,h*k)
    im=Image.new("RGBA",size)
    pix=im.load()
    from math import exp
    for y in range(size[1]):
        v=y/max(1,size[1]-1)
        for x in range(size[0]):
            u=x/max(1,size[0]-1)
            t=min(1,.10+.78*exp(-((u-spot[0])**2*2.7+(v-spot[1])**2*3.0))+.13*v)
            pix[x,y]=tuple(round(a+(b-a)*t) for a,b in zip(base,light))+(255,)
    mask=Image.new("L",size)
    ImageDraw.Draw(mask).rounded_rectangle((0,0,size[0]-1,size[1]-1),r*k,fill=255)
    im.putalpha(mask)
    border=Image.new("RGBA",size)
    ImageDraw.Draw(border).rounded_rectangle((1,1,size[0]-2,size[1]-2),r*k,outline=edge,width=2)
    save(name,Image.alpha_composite(im,border).resize((w*2,h*2),Image.Resampling.LANCZOS))
tonal("feature",180,67,10,(69,44,109),(231,173,255),(233,205,255,150),(.12,.09))
tonal("profile",134,45,9,(27,24,40),(67,43,92),(122,85,170,100),(.92,.1))
tonal("studio",280,74,10,(24,23,36),(51,42,67),(95,80,123,90),(.85,.1))
tonal("log",134,148,9,(24,22,34),(36,31,49),(87,72,112,95),(.85,.95))
tonal("feature-side",180,67,10,(26,24,39),(59,51,81),(105,93,139,120),(.3,.1))
with Image.open(out / "hm-feature-side.png") as side:
    width,height=side.size
    span=94
    save("peek-left",side.crop((width-span,0,width,height)))
    save("peek-right",side.crop((0,0,span,height)))

# Additive screen-edge emission, built from a narrow bright core plus a broad
# Gaussian-blurred light field. No visible stacked outlines.
# Evaluate the Gaussian response of an edge line in floating point before
# quantizing once. This avoids banding from repeated 8-bit mask convolution.
from math import exp
edge=Image.new("RGBA",(48,512))
for y in range(512):
    alpha=round(255*(.51*exp(-.5*(y/16)**2)+.49*exp(-.5*(y/135)**2)))
    for x in range(48):
        edge.putpixel((x,y),(255,255,255,alpha))
save("edge-top",edge)
save("edge-bottom",edge.transpose(Image.Transpose.FLIP_TOP_BOTTOM))
save("edge-left",edge.transpose(Image.Transpose.TRANSPOSE))
save("edge-right",edge.transpose(Image.Transpose.TRANSPOSE).transpose(Image.Transpose.FLIP_LEFT_RIGHT))
tonal("welcome",280,32,9,(23,20,35),(73,45,111),(117,83,168,105),(.9,.12))
# Wide, rounded card surfaces with distinctly rounded corners, not squircles.
tonal("feature",180,52,9,(67,39,108),(220,159,255),(233,205,255,150),(.18,.12))
tonal("feature-side",180,52,9,(26,24,39),(59,51,81),(105,93,139,120),(.3,.1))
with Image.open(out / "hm-feature-side.png") as side:
    width,height=side.size
    span=94
    save("peek-left",side.crop((width-span,0,width,height)))
    save("peek-right",side.crop((0,0,span,height)))

# Rounder assets with transparent corners; nine-slice scaling keeps the arcs
# circular when the viewport or button widths change.
tonal("feature",180,52,12,(67,39,108),(220,159,255),(233,205,255,150),(.18,.12))
matte("rail",280,112,12,(28,26,40,255),(17,16,25,255),(73,66,94,90))
matte("nav",228,27,11,(33,30,45,255),(25,23,35,255),(78,72,99,90))
# Strong, genuinely blurred card emission with broad and narrow passes.
w,h,pad,k=180,52,20,2
sz=((w+2*pad)*k,(h+2*pad)*k)
mask=Image.new("L",sz)
ImageDraw.Draw(mask).rounded_rectangle((pad*k,pad*k,(pad+w)*k-1,(pad+h)*k-1),12*k,fill=255)
rim=ImageChops.subtract(mask,mask.filter(ImageFilter.MinFilter(9)))
narrow=rim.filter(ImageFilter.GaussianBlur(2.5*k))
wide=rim.filter(ImageFilter.GaussianBlur(7*k))
alpha=ImageChops.add(narrow.point(lambda a:min(255,a*3)),wide.point(lambda a:min(255,a*5)))
emitter=Image.new("RGBA",sz,(255,255,255,0));emitter.putalpha(alpha)
save("glow-card",emitter)

# Approved flat style. The H logo remains the original gradient PNG.
# No interior gradients or glowing controls; only screen ambient illumination.
def flat(name,colour,border=None):
    k=4;sz=(48*k,48*k)
    im=Image.new("RGBA",sz)
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((0,0,sz[0]-1,sz[1]-1),radius=17*k,fill=colour,outline=border,width=2 if border else 1)
    save(name,im.resize((96,96),Image.Resampling.LANCZOS))
for name in ("profile","log","rail","studio","welcome","nav","float-nav"):
    flat(name,(16,15,21,225),(48,46,55,230))
for name in ("button","medium","square"):
    flat(name,(28,27,34,245),(54,52,61,245))
for name in ("button-active","medium-active","square-active","icon-tile","badge"):
    flat(name,(240,230,255,255))
flat("avatar-frame",(12,11,18,245),(61,57,72,245))
flat("shell",(10,9,16,225),(45,42,53,225))
flat("shell-wide",(10,9,16,225),(45,42,53,225))
flat("feature",(255,255,255,255),(220,220,220,255))
flat("feature-side",(27,26,33,245),(48,46,55,245))
matte("switch-on",23,12,6,(235,235,235,255),(235,235,235,255),None)
matte("switch-off",23,12,6,(66,64,76,255),(66,64,76,255),None)
# One continuous rounded-corner ambient field, no bright border line.
# Broad signed-distance falloff. Preserve sharp foreground UI by never blurring it.
from math import sqrt,exp
def ambient(name,w,h):
    image=Image.new("RGBA",(w,h))
    p=image.load()
    radius=h*.11
    for y in range(h):
        for x in range(w):
            # Distance to a rounded rectangle, not four overlapping straight strips.
            qx=abs(x-(w-1)/2)-(w/2-radius-2)
            qy=abs(y-(h-1)/2)-(h/2-radius-2)
            d=sqrt(max(qx,0)**2+max(qy,0)**2)+min(max(qx,qy),0)-radius
            spill=exp(-.5*(max(0,-d)/(h*.066))**2)
            # Slightly more ambience at corners and the bottom, without a bright rim.
            corner=min(1,(abs(x-(w-1)/2)/(w/2))**5)
            intensity=.34+.32*corner+.26*(y/max(1,h-1))**2
            alpha=round(255*spill*intensity)
            p[x,y]=(255,255,255,alpha)
    save(name,image)
ambient("ambient",640,360)
ambient("ambient-wide",864,360)
ambient("ambient-narrow",520,360)

# Use a sprite for the full viewport scrim, so opacity is not reset by layer cascade.
Image.new("RGBA",(4,4),(7,6,12,255)).save(out/"hm-dim.png")
# Solid fills with clean neutral boundaries; no panel gradients or button glow.
for name in ("profile","log","rail","studio","welcome","nav","float-nav"):
    flat(name,(18,17,23,241),(65,61,73,235))
for name in ("button","medium","square"):
    flat(name,(27,26,32,255),(62,58,69,245))
for name in ("button-active","medium-active","square-active","icon-tile","badge"):
    flat(name,(255,255,255,255))
