"""Build SGDK tile data from the original approved sprite-sheet crops."""
import base64,zlib,struct
from pathlib import Path
data=bytearray(zlib.decompress(base64.b64decode(Path("assets/packed.b64").read_text())))
assert len(data)==12480
palettes=[[0,514,1060,2118,2120,2666,2698,3244,3822,38,72,618,654,1230,524,3138],[0,514,1604,2150,3242,3822,2766,1164,584,1568,2624,3680,3746,3782,3276,718],[0,514,1604,2150,3242,3822,2766,1164,584,518,522,1038,1614,2702,3276,718],[0,546,1092,1638,2730,3822,64,128,194,742,2284,14,78,142,718,2286]]
def getpixel(start,h,x,y):
    offset=(start+(x//8)*h+y//8)*32+(y%8)*4+(x%8)//2
    return (data[offset]>>(4 if x%2==0 else 0))&15
def setpixel(start,h,x,y,c):
    offset=(start+(x//8)*h+y//8)*32+(y%8)*4+(x%8)//2
    if x%2==0: data[offset]=(data[offset]&15)|(c<<4)
    else: data[offset]=(data[offset]&240)|c
# Clear only the changing numbers on the source HUD, retaining the frames and icons.
for start in (226,256):
    for y in range(6,20):
        for x in range(63,77): setpixel(start,3,x,y,1)
for y in range(10,21):
    for x in range(8,73): setpixel(286,3,x,y,1)
# Resample the original cross to cover its tile completely, removing the
# empty border from the sheet. Extend active arms to the exact tile edges
# with consistent width so adjacent cells have no transparent seams.
source=[[getpixel(198,2,x,y) for x in range(16)] for y in range(16)]
hot=[(x,y) for y in range(16) for x in range(16) if source[y][x] in (11,12,13,14,15)]
assert hot
xmin,xmax=min(x for x,y in hot),max(x for x,y in hot)
ymin,ymax=min(y for x,y in hot),max(y for x,y in hot)
for frame in range(2):
    for mask in range(16):
        start=len(data)//32
        data.extend(bytes(128))
        for y in range(16):
            for x in range(16):
                sx=xmin+(x*(xmax-xmin)+7)//15
                sy=ymin+(y*(ymax-ymin)+7)//15
                c=source[sy][sx]
                if (y<5 and not mask&1) or (x>10 and not mask&2) or (y>10 and not mask&4) or (x<5 and not mask&8):
                    c=0
                else:
                    # Full length arms, with a stable 6px core across boundaries.
                    active=(y<6 and mask&1 and 5<=x<=10) or (x>9 and mask&2 and 5<=y<=10) or (y>9 and mask&4 and 5<=x<=10) or (x<6 and mask&8 and 5<=y<=10)
                    if active and c not in (11,12,13,14,15):
                        cross=x if y<6 or y>9 else y
                        c=12 if cross in (5,10) else 15 if cross in (7,8) else 14
                    if frame and c in (12,13,14,15): c=max(11,c-1)
                setpixel(start,2,x,y,c)
# Death cels derived from the approved sprites, not replacements for them.
# Slime flattens and separates into small green droplets.
assert len(data)//32==518
def new_sprite(h):
    start=len(data)//32
    data.extend(bytes(2*h*32))
    return start
def pixels(start,h):
    return [[getpixel(start,h,x,y) for x in range(16)] for y in range(8*h)]
def put(start,h,x,y,c):
    if c and 0<=x<16 and 0<=y<h*8: setpixel(start,h,x,y,c)
slime=pixels(144,2)
for frame in range(4):
    start=new_sprite(2)
    height=[10,7,4,2][frame]
    for y in range(height):
        for x in range(16):
            sx= min(15,max(0,8+(x-8)*[16,15,14,13][frame]//16))
            c=slime[y*16//height][sx]
            if frame>=2 and (x+y)% (4 if frame==2 else 2)==0: continue
            put(start,2,x,15-height+1+y,c)
    if frame>=1:
        for x,y in [(2,11+frame),(13,11+frame),(5,14),(10,15)]:
            put(start,2,x,y,8)
assert len(data)//32==534
# Skeleton: preserve the skull and limbs, dropping each section into a
# small pile with different offsets as the animation advances.
skel=pixels(160,3)
for frame in range(4):
    start=new_sprite(3)
    for y in range(23,-1,-1):
        for x in range(16):
            c=skel[y][x]
            if not c: continue
            if y<11:
                xx=x-frame; yy=min(23,y+frame*4)
            elif y<18:
                xx=x+(frame if x>7 else -frame); yy=min(23,y+frame*2)
            else:
                xx=x+(frame if x>7 else -frame); yy=min(23,y+frame)
            if frame==3 and (x+y)%3==0: continue
            put(start,3,xx,yy,c)
assert len(data)//32==558
# Player: fall and compress, then fade in the last frame.
for origin in (60,102):
    actor=pixels(origin,3)
    for frame in range(4):
        start=new_sprite(3)
        height=[24,18,12,6][frame]
        for y in range(height):
            for x in range(16):
                c=actor[y*24//height][x]
                if frame==3 and (x+y)%2==0: continue
                put(start,3,x,24-height+y,c)
assert len(data)//32==606
# Keep all fourteen original item icons in the ROM; effects are reserved for later.
words=struct.unpack(">"+"I"*(len(data)//4),data)
s="#pragma once\nstatic const u16 art_pal[4][16]={\n"+",\n".join("{"+",".join(map(str,p))+"}" for p in palettes)+"\n};\n"
s+="#define ART_TILES "+str(len(data)//32)+"\nstatic const u32 art_data[]={\n"
for i in range(0,len(words),8):s+=",".join("0x%08x"%w for w in words[i:i+8])+",\n"
s+="};\n"
Path("src/art.h").write_text(s)
print("Verified",len(data)//32,"tiles and four hardware palettes")
