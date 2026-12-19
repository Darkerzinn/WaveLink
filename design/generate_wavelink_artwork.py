#!/usr/bin/env python3
"""Generate original WaveLink hero artwork and layered Photopea-compatible PSD."""
from pathlib import Path
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from psd_tools import PSDImage
from psd_tools.api.layers import PixelLayer

OUT = Path(__file__).resolve().parent
W, H = 1600, 900

def font(path, size):
    return ImageFont.truetype(path, size)

SANS = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'

def gradient_layer():
    y, x = np.mgrid[0:H, 0:W]
    t = np.clip((x / W) * .60 + (y / H) * .32, 0, 1)[..., None]
    a = np.array([17, 10, 40], dtype=float)
    b = np.array([75, 20, 120], dtype=float)
    rgb = a * (1-t) + b*t
    # Deep midnight vignette gives a polished, high-contrast field.
    vign = np.clip(1 - .34 * (((x-W*.52)/(W*.76))**2 + ((y-H*.50)/(H*.88))**2), .56, 1)[..., None]
    rgb *= vign
    return Image.fromarray(np.uint8(np.clip(rgb,0,255))).convert('RGBA')

def glow_layer():
    im = Image.new('RGBA',(W,H),(0,0,0,0))
    # Colored light pools; blurred independently from the crisp graphic layers.
    for cx,cy,rx,ry,color in [(1120,420,380,300,(220,37,255)),(1430,730,260,220,(108,70,255)),(990,120,230,190,(170,100,255))]:
        mask=Image.new('RGBA',(W,H),(0,0,0,0)); d=ImageDraw.Draw(mask)
        d.ellipse((cx-rx,cy-ry,cx+rx,cy+ry),fill=(*color,68))
        mask=mask.filter(ImageFilter.GaussianBlur(110)); im=Image.alpha_composite(im,mask)
    return im

def wave_layer():
    im=Image.new('RGBA',(W,H),(0,0,0,0)); d=ImageDraw.Draw(im)
    # Decorative flowing signal traces, intentionally original vector-like paths.
    for idx in range(9):
        pts=[]
        for j in range(121):
            x=480+j*9.5
            y=495+idx*17 + math.sin(j*.075+idx*.31)*46 + math.sin(j*.025-idx*.2)*26
            pts.append((x,y))
        alpha=34+idx*4
        d.line(pts,fill=(197,133,255,alpha),width=2)
    # Fine waveform / equalizer centerpiece on right side.
    bars=[20,31,48,65,82,72,54,35,24,39,61,87,105,91,70,44,28,46,74,98,84,59,37,25,43,67,89,76,55,34,21]
    start_x=865; base=566; gap=17
    for i,h in enumerate(bars):
        x=start_x+i*gap
        r=5
        # luminous bar edges with a soft halo kept within this named layer
        d.rounded_rectangle((x-2,base-h-2,x+11,base+2),radius=r,fill=(207,139,255,35))
        col=(237,197,255,194) if i%4==0 else (181,108,255,173)
        d.rounded_rectangle((x,base-h,x+7,base),radius=3,fill=col)
    # Horizon rings and pinpoints imply local wireless audio without product claims.
    for i in range(3):
        box=(1176-i*30,330-i*30,1176+i*30,390+i*30)
        d.arc(box,205,335,fill=(222,179,255,90-i*18),width=2)
    for x,y,a in [(810,280,160),(1470,290,180),(1325,650,140),(1010,680,120),(1510,520,170)]:
        d.ellipse((x-2,y-2,x+2,y+2),fill=(240,218,255,a))
    return im

def brand_layer():
    im=Image.new('RGBA',(W,H),(0,0,0,0)); d=ImageDraw.Draw(im)
    # Compact custom signal emblem: three ascending arcs and a central node.
    cx,cy=250,384
    for i,(rx,ry) in enumerate([(30,34),(51,57),(73,80)]):
        d.arc((cx-rx,cy-ry,cx+rx,cy+ry),215,325,fill=(220,174,255,245-i*16),width=6)
    d.ellipse((cx-7,cy-7,cx+7,cy+7),fill=(255,255,255,255))
    d.text((132,485),'WaveLink',font=font(BOLD,91),fill=(255,255,255,255),stroke_width=0)
    d.rounded_rectangle((139,605,245,611),radius=3,fill=(219,132,255,255))
    d.text((139,636),'LOCAL AUDIO  /  CONNECTED',font=font(SANS,19),fill=(221,202,247,226))
    # restrained eyebrow
    d.text((139,275),'SOUND, IN SYNC',font=font(BOLD,17),fill=(216,174,255,224))
    return im

layers=[('01 • Gradiente roxo',gradient_layer()),('02 • Brilhos e glow',glow_layer()),('03 • Ondas e equalizer',wave_layer()),('04 • Marca e wordmark',brand_layer())]
# Alpha composite in visual stack order (bottom to top).
composite=Image.new('RGBA',(W,H),(0,0,0,0))
for _,layer in layers: composite=Image.alpha_composite(composite,layer)
hero=OUT/'wavelink_hero.png'
composite.convert('RGB').save(hero,optimize=True)
# Square app-store-style icon composed from original shapes, no third-party assets.
icon=Image.new('RGBA',(384,384),(0,0,0,0)); d=ImageDraw.Draw(icon)
d.rounded_rectangle((12,12,372,372),radius=86,fill=(39,13,78,255),outline=(201,131,255,240),width=7)
# subtle radial spot behind the mark
spot=Image.new('RGBA',icon.size,(0,0,0,0)); sd=ImageDraw.Draw(spot); sd.ellipse((48,40,340,338),fill=(184,55,242,95)); spot=spot.filter(ImageFilter.GaussianBlur(48)); icon=Image.alpha_composite(icon,spot); d=ImageDraw.Draw(icon)
cx,cy=192,176
for rx,ry in [(37,43),(65,72),(93,102)]: d.arc((cx-rx,cy-ry,cx+rx,cy+ry),215,325,fill=(239,215,255,245),width=11)
d.ellipse((cx-11,cy-11,cx+11,cy+11),fill='white')
# small magenta sound bars at lower edge
for i,h in enumerate([26,42,60,47,32]):
 x=133+i*30; d.rounded_rectangle((x,293-h,x+12,293),radius=6,fill=(226,131,255,245))
icon.resize((96,96),Image.Resampling.LANCZOS).save(OUT/'CydiaIcon.png',optimize=True)
# Assemble an editable, named four-layer PSD. Pixel layers preserve transparency.
psd=PSDImage.new('RGB',(W,H),color=(17,10,40))
for name,im in layers:
    layer=PixelLayer.frompil(im,psd,name=name)
    psd.append(layer)
psd.save(OUT/'wavelink_artwork.psd')
print(f'Created: {hero}, {OUT / "CydiaIcon.png"}, {OUT / "wavelink_artwork.psd"}')
