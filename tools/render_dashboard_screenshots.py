#!/usr/bin/env python3
"""Render review PNGs for the DARKZ PS2 dashboard using the same 640x448 layout.
The PS2 ELF uses xui_ps2.c/GSKit; this Pillow renderer is a host-side visual
companion for reviewing the exact layout/artwork selected by the build.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/"preview"/"series-dashboard"
ART=ROOT/"build"/"preview_art"
OUT.mkdir(parents=True,exist_ok=True)
try:
    font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",11)
    small=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",8)
    medium=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",15)
except OSError:
    font=small=medium=ImageFont.load_default()
titles=["FORZA HORIZON 5","STUMBLE GUYS","SEA OF THIEVES","HALO INFINITE"]
def rounded(d,xy,fill,r=4,outline=None,w=1): d.rounded_rectangle(xy,radius=r,fill=fill,outline=outline,width=w)
def cover(i,size):
    p=ART/f"{i}_cover.png"
    if p.exists(): return Image.open(p).convert("RGB").resize(size)
    im=Image.new("RGB",size,("#294c36","#394c73","#66502d","#34465c")[i]);return im
def render(selected):
    im=Image.new("RGB",(640,448),(15,18,24));d=ImageDraw.Draw(im)
    d.rectangle((0,0,640,48),fill=(20,23,30))
    d.text((22,11),"XBOX",font=medium,fill=(31,158,54))
    for x,t,c in [(92,"HOME",(248,249,252)),(150,"GAME PASS",(174,181,194)),(242,"JOGOS",(174,181,194)),(302,"SOCIAL",(174,181,194))]:d.text((x,17),t,font=small,fill=c)
    d.line((420,13,420,36),fill=(57,65,79));rounded(d,(440,12,464,36),(16,124,16),3);d.text((448,17),"E",font=small,fill="white");d.text((472,17),"ENZOLAS140",font=small,fill="white")
    d.rectangle((18,59,622,212),fill=(34,39,49))
    hero=ART/f"{selected}_hero.png"
    if hero.exists(): im.paste(Image.open(hero).convert("RGB").resize((294,149)),(326,61))
    else: im.paste(cover(selected,(294,149)),(326,61))
    d.rectangle((18,59,328,212),fill=(34,39,49));d.rectangle((18,59,22,212),fill=(31,158,54))
    d.text((36,76),"DESTAQUE",font=small,fill=(31,158,54));d.text((36,103),titles[selected],font=medium,fill="white")
    d.text((36,137),"Pronto para jogar",font=small,fill=(174,181,194))
    rounded(d,(36,166,148,195),(16,124,16));d.text((53,175),"JOGAR",font=small,fill="white")
    rounded(d,(156,166,276,195),(43,49,61));d.text((170,175),"MAIS INFO",font=small,fill="white")
    d.text((22,225),"ACESSO RAPIDO",font=font,fill="white")
    for x,w,t,c in [(22,140,"GAME PASS",(16,124,16)),(170,140,"BIBLIOTECA",(43,49,61)),(318,140,"AMIGOS",(43,49,61)),(466,152,"CONFIGURACOES",(43,49,61))]:
        rounded(d,(x,242,x+w,284),c);d.text((x+14,257),t,font=small,fill="white")
    d.text((22,302),"RECENTES",font=font,fill="white")
    for i,x in enumerate((24,174,324,474)):
        y=320 if i==selected else 326;w=140 if i==selected else 132;h=91 if i==selected else 82
        rounded(d,(x-2,y-2,x+w+2,y+h+2),(31,158,54) if i==selected else (57,65,79))
        im.paste(cover(i,(w-4,h-4)),(x+2,y+2))
    d.line((18,421,622,421),fill=(57,65,79));d.ellipse((22,429,29,436),fill=(31,158,54))
    d.text((36,426),"SOCIAL  |  REDE CONECTADA",font=small,fill=(174,181,194))
    d.text((270,426),"A: ABRIR   B: VOLTAR   GUIA: MENU",font=small,fill=(117,127,145))
    d.text((480,438),"PREVIEW DO CODIGO / DARKZ",font=small,fill=(117,127,145))
    return im
for i in range(4):
    render(i).save(OUT/f"home_focus_{i+1}.png",optimize=True)
render(0).save(OUT/"DARKZ-Series-Dashboard.png",optimize=True)
print(f"Rendered 5 review screenshots from the build layout: {OUT}")
