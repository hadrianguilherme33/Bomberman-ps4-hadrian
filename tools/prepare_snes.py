"""Native SNES asset conversion from the approved V0.1.5 cels."""
import runpy,struct,random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
root=Path("snes")
old=runpy.run_path("tools/prepare_art.py")
data=bytearray(old["data"]);pals=old["palettes"]
def rgb(c):return tuple(((c>>n)&14)*255//14 for n in (0,4,8))
game=[list(map(rgb,p)) for p in pals]
game[0][3]=(93,93,111);game[0][4]=(115,115,132);game[0][5]=(145,149,164)
game[0][9]=(48,28,29);game[0][10]=(90,49,39);game[0][11]=(135,77,47);game[0][12]=(199,133,69);game[0][13]=(231,174,95)
game[2][1]=(24,25,43)
game[3][4]=(201,205,224);game[3][5]=(255,249,217);game[3][15]=(255,205,114)
def snes(c):return (c[0]*31//255)|((c[1]*31//255)<<5)|((c[2]*31//255)<<10)
def nearest(c,p):return min(range(1,16),key=lambda i:sum((a-b)**2 for a,b in zip(c,p[i])))
def rawtile(pix):return bytes((pix[y*8+x]<<4)|pix[y*8+x+1] for y in range(8) for x in range(0,8,2))
def planar(pix):
    out=bytearray(32)
    for y in range(8):
        for x in range(8):
            c=pix[y*8+x];b=128>>x
            for plane in range(4):
                if c&(1<<plane):out[(plane//2)*16+y*2+plane%2]|=b
    return out
def crop_tile(t):
    return [((data[t*32+y*4+x//2]>>(4 if x%2==0 else 0))&15) for y in range(8) for x in range(8)]
def append_image(im):
    w,h=im.size;start=len(data)//32
    for x in range(0,w,8):
        for y in range(0,h,8):data.extend(rawtile(list(im.crop((x,y,x+8,y+8)).getdata())))
    return start
fontpath="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(size):return ImageFont.truetype(fontpath,size)
fontbase=len(data)//32
for code in range(32,127):
    im=Image.new("L",(8,8));d=ImageDraw.Draw(im)
    d.text((0,-2),chr(code),font=font(9),fill=255)
    im=im.point(lambda c:5 if c>=120 else 0)
    append_image(im)
glyphbase=len(data)//32
for code in range(32,91):
    im=Image.new("L",(16,16));mask=Image.new("L",(16,16));d=ImageDraw.Draw(mask)
    g=chr(code);f=font(15);b=d.textbbox((0,0),g,font=f)
    d.text(((16-(b[2]-b[0]))//2-b[0],(16-(b[3]-b[1]))//2-b[1]),g,font=f,fill=255)
    pts={(x,y) for y in range(16) for x in range(16) if mask.getpixel((x,y))>=120}
    for x,y in pts:
        for dx,dy in ((-1,0),(1,0),(0,-1),(0,1),(1,1)):
            if 0<=x+dx<16 and 0<=y+dy<16:im.putpixel((x+dx,y+dy),1)
    for x,y in pts:im.putpixel((x,y),5 if y<7 else 15)
    append_image(im)
tilecount=len(data)//32
art6=bytearray()
for t in range(tilecount):
    a=crop_tile(t)
    for y in range(8):
        row=[a[y*8+min(7,(2*x+1)*8//12)] for x in range(6)]
        art6.extend((row[x]<<4)|row[x+1] for x in (0,2,4))
frames={}
def add(start,n,h,step=None):
    for i in range(n):frames[start+i*(step or 2*h)]=h
add(740,28,3);add(144,4,2);add(606,3,2);add(518,4,2);add(160,3,3);add(534,4,3)
add(1064,5,2);add(1084,1,2);add(1088,2,2);add(1100,1,3);add(1234,5,2);add(glyphbase,59,2)
spriteidx=[0]*tilecount;spritebytes=bytearray()
for start,h in sorted(frames.items()):
    spriteidx[start]=len(spritebytes)//256+1
    im=Image.new("L",(16,32))
    for y in range(h*8):
        for x in range(12):
            sx=(2*x+1)*16//24;t=start+(sx//8)*h+y//8
            im.putpixel((x,y),crop_tile(t)[(y%8)*8+sx%8])
    for y in range(0,32,8):
        for x in range(0,16,8):spritebytes.extend(planar(list(im.crop((x,y,x+8,y+8)).getdata())))
# Original illustrated world art at 256x224. Contiguous coast, shaded terrain,
# winding paths, five landmarks and a shared color language with the game.
C=[(11,19,35),(22,47,75),(34,87,126),(66,142,170),(124,196,190),
   (32,62,57),(49,108,65),(100,155,77),(171,186,103),(217,172,105),
   (115,84,83),(61,58,84),(151,171,196),(235,239,221),(206,78,53),(253,166,77)]
rng=random.Random(416)
def poly(d,pts,c):d.polygon(pts,fill=c)
def world():
    im=Image.new("P",(256,224));im.putpalette([v for c in C for v in c]+[0]*(768-48))
    d=ImageDraw.Draw(im);d.rectangle((0,0,255,223),fill=2)
    for y in range(0,224,4):
        for x in range((y*7)%17,256,23):
            d.line((x,y,x+5,y),fill=3)
            if (x+y)%3==0:d.point((x+2,y+1),fill=4)
    land=[(15,93),(20,69),(41,53),(54,47),(71,50),(91,37),(111,42),(125,26),(145,32),(158,43),(174,41),(190,53),(206,48),(231,63),(240,84),(230,102),(242,122),(229,143),(218,145),(213,167),(191,181),(166,170),(146,179),(122,164),(106,178),(81,168),(67,155),(45,161),(25,147),(30,130),(18,117)]
    poly(d,[(x+2,y+4) for x,y in land],1);poly(d,land,5);d.line(land+[land[0]],fill=8,width=2)
    inner=[(23,93),(29,70),(54,55),(73,58),(91,45),(110,51),(126,35),(143,42),(160,52),(177,49),(192,61),(207,56),(224,69),(231,85),(222,103),(234,122),(224,136),(211,140),(204,164),(190,172),(166,161),(146,170),(122,155),(106,169),(85,160),(67,146),(46,152),(33,143),(37,129),(26,116)]
    poly(d,inner,7)
    poly(d,[(53,121),(63,95),(93,94),(121,110),(128,144),(107,163),(84,154),(69,141)],6)
    poly(d,[(94,55),(126,35),(153,50),(172,64),(164,91),(143,99),(120,88),(101,82)],12)
    poly(d,[(166,113),(182,91),(205,98),(224,121),(208,148),(188,163),(169,150)],10)
    poly(d,[(190,61),(207,56),(224,69),(231,86),(214,105),(197,98),(182,83)],11)
    for _ in range(1600):
        x=rng.randrange(18,238);y=rng.randrange(42,176);c=im.getpixel((x,y))
        if c in (7,6,12,10,11) and rng.randrange(4)==0:d.point((x,y),fill={7:8,6:5,12:13,10:9,11:10}[c])
    def mountain(x,y,w,h,snow):
        pts=[(x-w,y),(x-w//2,y-h//2),(x-3,y-h),(x+4,y-h+6),(x+w,y)]
        poly(d,pts,11);poly(d,[(x-3,y-h),(x-2,y),(x-w,y),(x-w//2,y-h//2)],12)
        if snow:poly(d,[(x-3,y-h),(x+4,y-h+6),(x+w//2,y-h//3),(x+1,y-h//2),(x-5,y-h//3),(x-w//2,y-h//2)],13)
        d.line([(x-2,y),(x-4,y-5),(x-2,y-11)],fill=10)
    for v in [(112,72,13,23),(128,67,16,30),(146,78,15,29),(159,87,12,19)]:mountain(*v,True)
    def tree(x,y):
        d.line((x,y-3,x,y+2),fill=10);poly(d,[(x,y-11),(x-5,y-3),(x-3,y-3),(x-7,y+1),(x+7,y+1),(x+3,y-3),(x+5,y-3)],5)
        poly(d,[(x,y-10),(x-4,y-3),(x,y-4),(x+2,y-1),(x-4,y)],6)
    for y in range(112,149,10):
        for x in range(70,119,11):
            if im.getpixel((x,y)) in (5,6,7,8):tree(x+rng.randrange(-2,3),y+rng.randrange(-2,3))
    poly(d,[(169,142),(177,128),(183,111),(191,104),(200,110),(206,129),(217,144)],11)
    poly(d,[(169,142),(184,111),(191,104),(188,124),(184,135)],10)
    poly(d,[(184,111),(191,104),(200,110),(197,116),(189,116)],14)
    d.line([(195,114),(190,126),(195,132),(190,141),(200,148),(198,156)],fill=14,width=4)
    d.line([(195,114),(190,126),(195,132),(190,141),(200,148),(198,156)],fill=15,width=1)
    for x,y in [(194,99),(191,94),(198,90),(197,86)]:d.ellipse((x-2,y-1,x+3,y+1),fill=12)
    def castle(x,y,dark=False):
        body=11 if dark else 12;light=10 if dark else 13;roof=14 if not dark else 0
        d.rectangle((x-10,y-12,x+10,y+2),fill=body)
        d.rectangle((x-14,y-17,x-8,y+2),fill=body);d.rectangle((x+8,y-17,x+14,y+2),fill=body)
        for q in (-11,11):
            poly(d,[(x+q-5,y-17),(x+q,y-25),(x+q+5,y-17)],roof)
            d.line((x+q-2,y-15,x+q-2,y),fill=light);d.line((x+q,y-12,x+q,y-8),fill=0)
        d.rectangle((x-5,y-18,x+5,y-3),fill=body);poly(d,[(x-7,y-18),(x,y-29),(x+7,y-18)],roof)
        d.rectangle((x-2,y-5,x+2,y+2),fill=0);d.arc((x-2,y-8,x+2,y-3),180,360,fill=0)
        for a in (-7,7):d.line((x+a,y-9,x+a,y-6),fill=0)
        d.line((x,y-29,x,y-36),fill=0);poly(d,[(x,y-36),(x+8,y-34),(x,y-30)],15 if dark else 14)
        d.line((x-14,y+3,x+14,y+3),fill=5)
    nodes=[(49,105),(97,146),(136,92),(191,153),(215,100)]
    route=[nodes[0],(55,123),(71,135),nodes[1],(120,127),(128,108),nodes[2],(157,106),(170,129),nodes[3],(218,137),(224,116),nodes[4]]
    for a,b in zip(route,route[1:]):d.line((a,b),fill=5,width=4);d.line((a,b),fill=9,width=2)
    castle(49,97);castle(215,93,True)
    for i,(x,y) in enumerate(nodes):
        d.ellipse((x-4,y-4,x+4,y+4),fill=0);d.ellipse((x-3,y-3,x+3,y+3),fill=15 if i==0 else 12);d.point((x-1,y-1),fill=13)
    for x,y in [(11,151),(241,163),(145,189),(71,33)]:
        poly(d,[(x-4,y),(x,y-3),(x+5,y-1),(x+3,y+3),(x-2,y+3)],5);d.line((x-3,y,x+2,y-2),fill=8)
    return im
def lettering(im,s,y,size,fill=13,outline=0):
    mask=Image.new("L",im.size);d=ImageDraw.Draw(mask);f=font(size);b=d.textbbox((0,0),s,font=f);x=(256-(b[2]-b[0]))//2-b[0]
    d.text((x,y-b[1]),s,font=f,fill=255)
    pts={(a,b) for b in range(max(0,y-2),min(224,y+size+4)) for a in range(256) if mask.getpixel((a,b))>=120}
    for a,b in pts:
        for dx,dy in ((-2,0),(2,0),(0,-2),(0,2),(1,2),(-1,2),(-1,-1),(1,-1),(0,3)):
            if 0<=a+dx<256 and 0<=b+dy<224:im.putpixel((a+dx,b+dy),outline)
    for a,b in pts:im.putpixel((a,b),fill if b<y+size//2 else (15 if fill==13 else fill))
mapim=world();lettering(mapim,"MAPA MUNDIAL",7,18)
titleim=world()
# Preserve the full five-world geography below the large title, with darker
# ocean for navigation text. The character sprites remain separate OAM cels.
for y in range(116,224):
    for x in range(256):
        if y>179 or (x*3+y*5)%17<(y-116)//4:titleim.putpixel((x,y),1 if y<197 else 0)
lettering(titleim,"MASTER",10,25);lettering(titleim,"BOMBERMAN",37,31)
def scene(im):
    t=[bytes(32)];lookup={t[0]:0};m=[]
    for y in range(0,256,8):
        for x in range(0,256,8):
            pix=list(im.crop((x,y,x+8,y+8)).getdata()) if y<224 else [0]*64
            b=bytes(planar(pix))
            if b not in lookup:lookup[b]=len(t);t.append(b)
            m.append(lookup[b]|(4<<10))
    assert len(t)<840
    return b"".join(t),struct.pack("<1024H",*m),len(t)
title,ts,tc=scene(titleim);wm,ms,mc=scene(mapim)
titleim.save(root/"title-preview.png");mapim.save(root/"map-preview.png")
split=tilecount//2;spsplit=len(frames)//2
assets={
 "art6a":bytes(art6[:split*24]),"art6b":bytes(art6[split*24:]),
 "spriteDataA":bytes(spritebytes[:spsplit*256]),"spriteDataB":bytes(spritebytes[spsplit*256:]),
 "spriteIndex":struct.pack("<"+"H"*tilecount,*spriteidx),
 "gamePalette":struct.pack("<64H",*[snes(c) for p in game for c in p]),
 "paletteRemap":bytes(0 if i==0 else nearest(game[a][i],game[b]) for a in range(4) for b in range(4) for i in range(16)),
 "titleTiles":title,"titleScreen":ts,"mapTiles":wm,"mapScreen":ms,"scenePalette":struct.pack("<16H",*[snes(c) for c in C])}
hdr=["#ifndef MASTER_NATIVE_H","#define MASTER_NATIVE_H",f"#define NATIVE_TILES {tilecount}",f"#define ART_SPLIT {split}",f"#define SPRITE_SPLIT {spsplit}",f"#define FONT_BASE {fontbase}",f"#define GLYPH_BASE {glyphbase}",f"#define TITLE_TILE_COUNT {tc}",f"#define MAP_TILE_COUNT {mc}"]
asm=['.include "hdr.asm"']
for key,value in assets.items():
    assert len(value)<32768,(key,len(value))
    (root/(key+".bin")).write_bytes(value)
    typ="u16" if key=="spriteIndex" else "u8"
    hdr.append(f"extern const {typ} {key}[];")
    asm.extend([f'.section ".ro_{key}" superfree',f'{key}:',f'.incbin "{key}.bin"','.ends'])
(root/"native.h").write_text("\n".join(hdr+["#endif",""]))
(root/"native.asm").write_text("\n".join(asm)+"\n")
print("Native source tiles:",tilecount,"sprite cels:",len(frames),"title tiles:",tc,"map tiles:",mc)
