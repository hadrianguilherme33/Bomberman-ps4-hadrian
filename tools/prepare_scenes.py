"""Compile the NEW generated world illustration and approved character cels
into Mega Drive tile/palette assets. Game sprite data stays in its own bank."""
from pathlib import Path
import base64,zlib,struct,runpy
from PIL import Image, ImageDraw, ImageFont
old=runpy.run_path("tools/prepare_art.py")
data=old["data"];game_pals=old["palettes"]
raw=zlib.decompress(base64.b64decode(Path("assets/world-v016.b64").read_text()))
assert len(raw)==9375
palettes=[]
for p in range(3):
    pal=[0]
    for i in range(15):
        r,g,b=raw[(p*15+i)*3:(p*15+i+1)*3]
        assert max(r,g,b)<=7
        pal.append((b*2<<8)|(g*2<<4)|r*2)
    palettes.append(pal)
# Fourth palette for the original two character recolors and the shared lettering.
palettes.append([0,0x202,0x422,0x644,0x888,0xccc,0xeee,0x6ce,
                 0x840,0xec4,0x226,0x22e,0x048,0x08e,0x6ce,0xeee])
def rgb(c):
    return tuple(((c>>n)&14)*255//14 for n in (0,4,8))
def closest(c,p):
    return min(range(1,16),key=lambda i:sum((a-b)**2 for a,b in zip(rgb(c),rgb(p[i]))))
def pack(tile):
    return bytes((tile[y*8+x]<<4)|tile[y*8+x+1] for y in range(8) for x in range(0,8,2))
def tiledata(im):
    w,h=im.size;out=bytearray()
    for x in range(0,w,8):
        for y in range(0,h,8):out.extend(pack(list(im.crop((x,y,x+8,y+8)).getdata())))
    return out
def sourcepix(start,h,x,y):
    v=data[(start+(x//8)*h+y//8)*32+(y%8)*4+(x%8)//2]
    return (v>>(4 if x%2==0 else 0))&15
labels=[]
for v in raw[135:415]:
    labels.extend((v>>(2*k))&3 for k in range(4))
assert len(labels)==1120 and max(labels)<=2
pix=[]
for v in raw[415:]:pix.extend((v>>4,v&15))
assert len(pix)==160*112 and min(pix)>0
world=Image.frombytes("L",(160,112),bytes(pix)).resize((320,224),Image.Resampling.NEAREST)
maptiles=[];lookup={};attrs=[]
preview=Image.new("RGB",(320,224))
for ty in range(28):
    for tx in range(40):
        p=labels[ty*40+tx]
        tile=list(world.crop((tx*8,ty*8,tx*8+8,ty*8+8)).getdata())
        b=pack(tile)
        if b not in lookup:lookup[b]=len(maptiles);maptiles.append(b)
        attrs.append(lookup[b]|(p<<13))
        for i,c in enumerate(tile):preview.putpixel((tx*8+i%8,ty*8+i//8),rgb(palettes[p][c]))
assert len(maptiles)<=1120
# Bold lettering, rasterized once at native resolution. Solid pixels, dark
# silhouette, three shade bands and a thin highlight. All scenes share it.
fontpath="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def lettering(im,s,y,size,colors=(6,14,13),center=160,outline=2):
    mask=Image.new("L",im.size);d=ImageDraw.Draw(mask)
    f=ImageFont.truetype(fontpath,size);b=d.textbbox((0,0),s,font=f)
    x=center-(b[2]-b[0])//2-b[0]
    d.text((x,y-b[1]),s,font=f,fill=255)
    pts={(a,b) for b in range(max(0,y-2),min(im.height,y+size+5)) for a in range(im.width) if mask.getpixel((a,b))>=128}
    for a,b in pts:
        for dx in range(-outline,outline+1):
            for dy in range(-outline,outline+2):
                if abs(dx)+abs(dy)<=outline+1 and 0<=a+dx<im.width and 0<=b+dy<im.height:im.putpixel((a+dx,b+dy),1)
    lo=min((b for a,b in pts),default=y);hi=max((b for a,b in pts),default=y+1)
    for a,b in pts:
        f=(b-lo)*3//max(1,hi-lo+1)
        im.putpixel((a,b),colors[min(2,f)])
def logo(im):
    lettering(im,"MASTER",7,25,(6,5,9),outline=2)
    lettering(im,"BOMBERMAN",31,34,(6,14,13),outline=2)
# Fixed-width, aligned 8x16 menu cels share their pixels across all strings.
# These are rasterized assets, not the hardware's unstyled debug font.
def menuline(im,s,y,enabled=True):
    x=((40-len(s))//2)*8
    for ch in s:
        if ch!=" ":
            mask=Image.new("L",(8,16));d=ImageDraw.Draw(mask)
            f=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",12)
            b=d.textbbox((0,0),ch,font=f)
            d.text(((8-(b[2]-b[0]))//2-b[0],(16-(b[3]-b[1]))//2-b[1]),ch,font=f,fill=255)
            pts={(u,v) for v in range(16) for u in range(8) if mask.getpixel((u,v))>=128}
            for u,v in pts:
                for dx,dy in ((-1,0),(1,0),(0,-1),(0,1),(1,1)):
                    if 0<=u+dx<8 and 0<=v+dy<16:im.putpixel((x+u+dx,y+v+dy),1)
            for u,v in pts:im.putpixel((x+u,y+v),6 if enabled and v<8 else 14 if enabled else 5)
        x+=8
def overlay(which):
    im=Image.new("L",(320,224))
    if which<3:
        logo(im)
        if which==0:menuline(im,"AVENTURA EM CINCO MUNDOS",104)
        elif which==1:
            for y,s in zip((104,128,152,176),("NORMAL GAME","BATTLE GAME - EM BREVE","PASSWORD - EM BREVE","OPTIONS - EM BREVE")):
                menuline(im,s,y,y==104)
        else:
            menuline(im,"NORMAL GAME",96)
            menuline(im,"1 PLAYER GAME",120)
            menuline(im,"2 PLAYERS GAME",152)
    else:
        lettering(im,"MAPA MUNDIAL",7,18,(6,14,13))
        # Actual location of each island node in the original illustration.
        for n,(x,y) in enumerate(((53,83),(84,161),(175,82),(220,162),(278,86)),1):
            lettering(im,str(n),y-2,12,(6,14,13) if n==1 else (5,4,4),x,1)
        if which==3:
            lettering(im,"CASTELO ESQUECIDO",191,15,(6,14,13))
            lettering(im,"FASE 1/5  -  START",208,13,(6,5,9))
        else:
            lettering(im,"FASE 1/5 CONCLUIDA",191,15,(6,14,13))
            lettering(im,"FASE 2/5 - EM BREVE",208,13,(6,5,9))
    return im
def overlay_tiles(im):
    ts=[bytes(32)];look={ts[0]:0};mp=[]
    for y in range(0,224,8):
        for x in range(0,320,8):
            b=pack(list(im.crop((x,y,x+8,y+8)).getdata()))
            if b not in look:look[b]=len(ts);ts.append(b)
            mp.append(look[b])
    return b"".join(ts),mp,len(ts)
def hero(frame,p):
    im=Image.new("L",(16,24));start=740+(8+frame)*6
    remap=[0]+[closest(c,palettes[3]) for c in game_pals[p][1:]]
    for y in range(24):
        for x in range(16):im.putpixel((x,y),remap[sourcepix(start,3,x,y)])
    return im
small=[];big=[]
for f in range(4):
    for p in (1,2):
        im=hero(f,p);small.append(tiledata(im))
        z=im.resize((32,48),Image.Resampling.NEAREST)
        # Two hardware sprites: top 32x32, feet 32x16, independent cels.
        big.append(tiledata(z.crop((0,0,32,32)))+tiledata(z.crop((0,32,32,48))))
cursor=Image.new("L",(16,16));remap=[0]+[closest(c,palettes[3]) for c in game_pals[1][1:]]
for y in range(16):
    for x in range(16):cursor.putpixel((x,y),remap[sourcepix(1064,2,x,y)])
# Intro glyphs are small native sprites using the original game palette 3.
chars="".join(sorted(set("CASTELOESQUECIDOFASE1/5")))
intro=bytearray()
for ch in chars:
    mask=Image.new("L",(16,16));d=ImageDraw.Draw(mask)
    f=ImageFont.truetype(fontpath,15);b=d.textbbox((0,0),ch,font=f)
    d.text(((16-(b[2]-b[0]))//2-b[0],(16-(b[3]-b[1]))//2-b[1]),ch,font=f,fill=255)
    pts={(x,y) for y in range(16) for x in range(16) if mask.getpixel((x,y))>=128}
    im=Image.new("L",(16,16))
    for x,y in pts:
        for dx,dy in ((-1,0),(1,0),(0,-1),(0,1),(1,1)):
            if 0<=x+dx<16 and 0<=y+dy<16:im.putpixel((x+dx,y+dy),1)
    for x,y in pts:im.putpixel((x,y),5 if y<7 else 15)
    intro.extend(tiledata(im))
def words(b):
    return struct.unpack(">"+"I"*(len(b)//4),b)
def carray(name,values,typ="u16"):
    fmt=(lambda x:f"0x{x:08x}") if typ=="u32" else str
    return f"static const {typ} {name}[]={{\n"+",\n".join(",".join(fmt(x) for x in values[i:i+12]) for i in range(0,len(values),12))+"\n};\n"
def composite(bg,ov):
    out=bg.copy()
    for y in range(224):
        for x in range(320):
            c=ov.getpixel((x,y))
            if c:out.putpixel((x,y),rgb(palettes[3][c]))
    return out
def pastehero(im,sp,x,y):
    for v in range(sp.height):
        for u in range(sp.width):
            c=sp.getpixel((u,v))
            if c and 0<=x+u<320 and 0<=y+v<224:im.putpixel((x+u,y+v),rgb(palettes[3][c]))
header="#pragma once\n"
header+="static const u16 scene_pal[4][16]={\n"+",\n".join("{"+",".join(map(str,p))+"}" for p in palettes)+"\n};\n"
header+=f"#define SCENE_MAP_TILES {len(maptiles)}\n"
header+=carray("scene_map_data",words(b"".join(maptiles)),"u32")
header+=carray("scene_map_attr",attrs)
counts=[]
outdir=Path("previews");outdir.mkdir(exist_ok=True)
for which in range(5):
    im=overlay(which);ts,mp,n=overlay_tiles(im);counts.append(n)
    header+=carray(f"overlay_data_{which}",words(ts),"u32")+carray(f"overlay_map_{which}",mp)
    if which in (0,1,2,3,4):
        out=composite(preview,im)
        if which<3:
            pastehero(out,hero(0,1).resize((32,48),Image.Resampling.NEAREST),8,156)
            pastehero(out,hero(0,2).resize((32,48),Image.Resampling.NEAREST),280,156)
        else:pastehero(out,hero(0,1),44+(5 if which==4 else 0),57)
        out.resize((640,448),Image.Resampling.NEAREST).save(outdir/(["title","menu","players","world","progress"][which]+".png"))
header+=f"#define SCENE_OVERLAY_MAX {max(counts)}\n"
header+=carray("scene_overlay_counts",counts)
header+="static const u32 * const scene_overlays[]={"+",".join(f"overlay_data_{i}" for i in range(5))+"};\n"
header+="static const u16 * const scene_overlay_maps[]={"+",".join(f"overlay_map_{i}" for i in range(5))+"};\n"
# C rows follow exact frame/player order.
for name,cels,n in (("scene_small_data",small,48),("scene_big_data",big,192)):
    header+=f"static const u32 {name}[4][2][{n}]={{\n"
    for f in range(4):
        header+="{"+",".join("{"+",".join(f"0x{x:08x}" for x in words(cels[f*2+p]))+"}" for p in range(2))+"},\n"
    header+="};\n"
header+=carray("scene_cursor_data",words(tiledata(cursor)),"u32")
header+=carray("menu_y",[104,128,152,176])+carray("player_y",[120,152])
header+=f'#define INTRO_TILES {len(intro)//32}\nstatic const char intro_chars[]="{chars}";\n'
header+=carray("intro_data",words(intro),"u32")
assert len(maptiles)+max(counts)+52<=1390,(len(maptiles),counts)
assert len(data)//32+len(intro)//32<=1390
Path("src/scenes.h").write_text(header)
print("Verified native scene VRAM:",len(maptiles),"+",max(counts),"+ 52 =",len(maptiles)+max(counts)+52,"tiles; intro",len(intro)//32,"tiles")
