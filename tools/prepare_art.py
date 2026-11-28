"""Build SGDK tile data from the original approved sprite-sheet crops."""
import base64,zlib,struct
from pathlib import Path
data=bytearray(zlib.decompress(base64.b64decode(Path("assets/packed.b64").read_text())))
assert len(data)==12480
palettes=[[0,514,1060,2118,2120,2666,2698,3244,3822,38,72,618,654,1230,524,3138],[0,514,1604,2150,3242,3822,2766,1164,584,1568,2624,3680,3746,3782,3276,718],[0,514,1604,2150,3242,3822,2766,1164,584,518,522,1038,1614,2702,3276,718],[0,546,1092,1638,2730,3822,64,128,194,742,2284,14,78,142,718,2286]]
# Mega Drive BGR 0x0BGR, even nibble intensity. Neutral stone and earthy wood.
palettes[0]=[0,0x222,0x444,0x666,0x666,0x888,0xaaa,0xccc,0xeee,
             0x024,0x046,0x068,0x28a,0x48c,0x20c,0xc42]
# Preserve player colors and skeleton palette. Match dark panel background.
palettes[1][1]=palettes[2][1]=0x222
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
# Native 16px pixel art. Palette indices are fixed to avoid extra hardware palettes.
def paint(start,h,rows,legend):
    for y,row in enumerate(rows):
        for x,ch in enumerate(row): setpixel(start,h,x,y,legend[ch])
def box(start,h,x0,y0,x1,y1,c):
    for y in range(y0,y1):
        for x in range(x0,x1):setpixel(start,h,x,y,c)
# Stone floor: individual broad irregular flagstones, tiny chips and subtle shading.
for start in (0,4):
    for y in range(16):
        for x in range(16):
            seam=(y==0 or y==8 or (x+(5 if y>=8 else 0)+(3 if start==4 else 0))%16==0)
            c=2 if seam else 3
            if not seam and (y in (1,9) or (x*7+y*13+start)%41==0):c=5 if y in (1,9) and x%5==1 else 4
            if not seam and (y in (7,15) or (x*11+y*5+start)%29==0):c=2
            setpixel(start,2,x,y,c)
# Massive carved gray block: silhouette, top bevel, dark foot and chipped edges.
for y in range(16):
    for x in range(16):
        c=5
        if y>=14 or x>=15 or (y==0 and x in (0,15)):c=2
        elif x==0 or y==0:c=6
        elif x==1 or y==1:c=7
        elif y==13 or x==14:c=3
        elif y==6 and 2<=x<=10:c=4
        elif (x,y) in ((10,7),(11,8),(11,9),(12,10),(3,11),(4,11),(5,12)):c=3
        elif (x*11+y*7)%23==0:c=6
        setpixel(8,2,x,y,c)
# Brown timber planks with grain, heavy frame, diagonal cross and dark shadow.
for y in range(16):
    for x in range(16):
        if x in (0,15) or y in (0,15):c=9
        elif y==1 or x==1:c=12
        elif x in (13,14) or y in (13,14):c=10
        elif y==2 or x==2:c=11
        elif abs(x-y)<=1 or abs(x+y-15)<=1:c=12 if (x+y)%4 else 11
        elif y in (5,10):c=9
        elif (x*3+y*5)%13==0:c=10
        else:c=11
        if (x,y) in ((2,2),(12,2),(2,12),(12,12)):c=9
        setpixel(12,2,x,y,c)
# Hand drawn rounded bomb body 14-16 px wide; fuse is anchored on top.
# All five stages share silhouette and center, no neighbouring crop pixels.
for frame in range(5):
    start=178+frame*4
    box(start,2,0,0,16,16,0)
    for y in range(3,16):
        for x in range(16):
            xx=2*x-15;yy=2*y-19
            radius=14 if frame in (1,3,4) else 13
            if xx*xx+yy*yy>radius*radius:continue
            c=1 if xx*xx+yy*yy>(radius-2)**2 else 2
            if 3<=x<=6 and 5<=y<=7:c=4 if y==5 else 3
            if y>=13 and x>=9:c=1
            if frame==4 and y<6 and 7<=x<=10:c=3
            setpixel(start,2,x,y,c)
    for x,y,c in [(8,3,4),(8,2,4),(9,1,4),(10,1,4),(11,1,12),(11,0,14),(12,1,15),(11,2,14),(10,0,13)]:
        setpixel(start,2,x,y,c)
# Rounded gelatin dome with curved silhouette, two-tone body, specular highlight.
# Every pose has the same bottom anchor, so deformation does not teleport it.
def slime_pose(start,width,height):
    box(start,2,0,0,16,16,0)
    top=16-height
    def inside(x,y):
        if not (0<=x<16 and top<=y<16):return False
        xx=2*x-15
        yy=y-top
        # Dome grows from a curved crown to a broad middle, rounds at foot.
        if yy<height//2:
            ry=max(1,height//2)
            return xx*xx*ry*ry+(yy-ry)**2*(width-1)**2 <= (width-1)**2*ry*ry
        return abs(xx)<=width-1-(2 if y==15 else 0)
    for y in range(top,16):
        for x in range(16):
            if not inside(x,y):continue
            edge=not all(inside(x+dx,y+dy) for dx,dy in ((0,1),(0,-1),(1,0),(-1,0)))
            c=6 if edge else 7 if y>=14 or x>=12 else 8
            if not edge and y<=top+3:c=9
            if not edge and 4<=x<=6 and y==top+2:c=10
            if not edge and x in (5,10) and y in (top+height//2,top+height//2+1):c=1
            setpixel(start,2,x,y,c)
for f,(width,height) in enumerate([(14,11),(16,7),(12,14),(13,12)]):
    slime_pose(144+4*f,width,height)
# Broad connected flame: 12-14px arms with a bright inner core,
# rounded tips at blocked sides, no seam at connected tile edges.
for frame in range(2):
    for mask in range(16):
        start=len(data)//32;data.extend(bytes(128))
        for y in range(16):
            for x in range(16):
                ax=abs(2*x-15);ay=abs(2*y-15)
                central=ax<=13 and ay<=13 and ax+ay<=22
                arm=((mask&1 and y<=8 and ax<=13) or (mask&4 and y>=7 and ax<=13)
                     or (mask&2 and x>=7 and ay<=13) or (mask&8 and x<=8 and ay<=13))
                if not (central or arm):continue
                dist=min(ax,ay) if mask else max(ax,ay)
                c=12 if dist>=11 else 13 if dist>=7 else 14 if dist>=3 else 15
                if central and max(ax,ay)<=5:c=15
                if frame and c==14 and (x+y)%3==0:c=15
                setpixel(start,2,x,y,c)
# HUD stage panel uses same golden outline as its neighbours.
for y in range(24):
    for x in range(48):
        if x in (0,47) or y in (0,23):setpixel(316,3,x,y,9)
        elif x in (1,46) or y in (1,22):setpixel(316,3,x,y,13)
# Color the helmet accents in the HUD by the corresponding player palette.
for start in (226,256):
    for y in range(5,8):
        for x in range(32,37):
            if getpixel(start,3,x,y)!=1:setpixel(start,3,x,y,11)
# Sharpen original player/skeleton sprites by removing isolated stray pixels.
for start,h in [(i,3) for i in range(60,144,6)]+[(i,3) for i in range(160,178,6)]:
    px=[[getpixel(start,h,x,y) for x in range(16)] for y in range(24)]
    for y in range(24):
        for x in range(16):
            if px[y][x] and not any(px[yy][xx] for yy in range(max(0,y-1),min(24,y+2)) for xx in range(max(0,x-1),min(16,x+2)) if (xx,yy)!=(x,y)):
                setpixel(start,h,x,y,0)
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
    if frame==0:
        slime_pose(start,15,10)
    elif frame==1:
        slime_pose(start,16,6)
    elif frame==2:
        slime_pose(start,16,3)
        for x,y in ((1,10),(14,9),(4,7),(11,8)):
            put(start,2,x,y,9);put(start,2,x,y+1,7)
    else:
        for x,y in ((1,14),(4,15),(7,14),(8,15),(12,15),(14,13)):
            put(start,2,x,y,7);put(start,2,x,y-1,8)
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
# Four extra intermediate poses, then 11 clock glyphs (8x16 each).
for width,height in ((15,9),(12,13),(14,10),(13,11)):
    start=new_sprite(2);slime_pose(start,width,height)
assert len(data)//32==622
digits=["01110/11011/11011/11011/11011/11011/01110","00100/01100/00100/00100/00100/00100/01110","01110/11011/00011/00110/01100/11000/11111","11110/00011/00011/01110/00011/00011/11110","00011/00111/01111/11011/11111/00011/00011","11111/11000/11000/11110/00011/00011/11110","01110/11000/11000/11110/11011/11011/01110","11111/00011/00110/00110/01100/01100/01100","01110/11011/11011/01110/11011/11011/01110","01110/11011/11011/01111/00011/00011/01110","00000/00100/00100/00000/00100/00100/00000"]
for glyph in digits:
    start=len(data)//32;data.extend(bytes(64))
    for y,row in enumerate(glyph.split("/")):
        for x,ch in enumerate(row):
            if ch=="1":setpixel(start,2,x+1,y+4,15)
assert len(data)//32==644
# Additional art only; all 644 previous tiles remain unchanged.
# Rear cels derived from original front silhouettes and walking frames.
for origin in (60,102):
    for frame in range(3):
        start=new_sprite(3)
        src=pixels(origin+(6 if frame else 0),3)
        if frame==2:src=[row[::-1] for row in src]
        for y,row in enumerate(src):
            for x,c in enumerate(row):
                if not c:continue
                # Replace only facial colors with rounded helmet shading.
                if c in (7,8,9,15) and 4<=y<=17:
                    c=3 if x<=3 or x>=12 else 4 if y>=13 or x>=10 else 5
                put(start,3,x,y,c)
        # Preserve silhouette; fill enclosed face holes with helmet color.
        for y in range(6,15):
            xs=[x for x in range(16) if src[y][x]]
            if len(xs)>1:
                for x in range(min(xs)+1,max(xs)):
                    if not getpixel(start,3,x,y):put(start,3,x,y,4 if x>=10 or y>=13 else 5)
assert len(data)//32==680
# Open the existing arch without altering the surrounding stonework.
start=len(data)//32
data.extend(data[20*32:36*32])
# Remove the entire wood door, including the old brown side strips.
# Keep grayscale arch stones intact. Black is palette index zero.
for y in range(32):
    warm=[x for x in range(32) if getpixel(20,4,x,y) in (9,10,11,12,13,14)]
    if warm:
        for x in range(min(warm),max(warm)+1):setpixel(start,4,x,y,0)
    if y>=7:
        for x in range(9,23):
            if y<10 and (x<11 or x>20):continue
            setpixel(start,4,x,y,0)
for y in range(32):
    assert not any(getpixel(start,4,x,y) in (9,10,11,12,13,14) for x in range(32))
assert len(data)//32==696
# High contrast collectible badges using native palette.
for rows in (
["................",".ssssssssssssss.","swwwwwwwwwwwwwws","swwwwwwwwwoYwwws","swwwwwwwwosYwwws","swwwwwooooowwwws","swwwooggggooowws","swwoggwwggggows","swwogwwgggggows","swwoggggggggows","swwoggggggggows","swwwoggggggows","swwwwoooooowwws","swwwwwwwwwwwwwws",".ssssssssssssss.","................"],
["................",".ssssssssssssss.","swwwwwwwRwwwwwws","swwwwwwRYRwwwwws","swwwwwwRYYRwwwws","swwwwRwwYYRwwwws","swwwRYRwYYYRwwws","swwwRYYRYYYYRwws","swwRYYYYYhYYRwws","swwRYYYhhhYYRwws","swwRYYhhhhhYRwws","swwwRYhhhhhRwwws","swwwwRRRRRRwwwws","swwwwwwwwwwwwwws",".ssssssssssssss.","................"]):
    start=new_sprite(2)
    paint(start,2,[row[:16].ljust(16,'.') for row in rows],{".":0,"s":3,"w":5,"o":1,"g":2,"Y":14,"R":12,"h":15})
assert len(data)//32==704
# Original large Game Over lettering, drawn in native pixels.
font={"G":["01110","11001","11000","11011","11001","11001","01110"],"A":["01110","11011","11011","11111","11011","11011","11011"],"M":["11011","11111","11111","11011","11011","11011","11011"],"E":["11111","11000","11000","11110","11000","11000","11111"],"O":["01110","11011","11011","11011","11011","11011","01110"],"V":["11011","11011","11011","11011","11011","01010","00100"],"R":["11110","11011","11011","11110","11100","11010","11011"]," ":["00000"]*7}
for char in "GAME OVER":
    start=new_sprite(2)
    for y,row in enumerate(font[char]):
        for x,ch in enumerate(row):
            if ch=="1":box(start,2,3+x*2,1+y*2,5+x*2,3+y*2,14 if y<4 else 13)
assert len(data)//32==740
# Approved V0.0.8 sheet: 28 cels, native 16x24, column-major SGDK.
# Shared geometry and color indices; player palettes provide blue and red.
approved=base64.b64decode(Path("assets/players-v008.b64").read_text())
approved=zlib.decompress(approved)
assert len(approved)==28*192
assert len(data)//32==740
data.extend(approved)
assert len(data)//32==908
# Reuse existing left-facing cels. Match each right-facing counterpart's
# actual opaque bounds using nearest-neighbour sampling, not a new drawing.
def bounds(px):
    points=[(x,y) for y,row in enumerate(px) for x,c in enumerate(row) if c]
    assert points
    return min(x for x,y in points),min(y for x,y in points),max(x for x,y in points),max(y for x,y in points)
for frame in range(4):
    left=740+(12+frame)*6;right=740+(4+frame)*6
    src=pixels(left,3);ref=pixels(right,3)
    x0,y0,x1,y1=bounds(src);rx0,ry0,rx1,ry1=bounds(ref)
    width=rx1-rx0+1;height=ry1-ry0+1
    box(left,3,0,0,16,24,0)
    for y in range(height):
        for x in range(width):
            setpixel(left,3,rx0+x,ry0+y,src[y0+min(y1-y0,(2*y+1)*(y1-y0+1)//(2*height))][x0+min(x1-x0,(2*x+1)*(x1-x0+1)//(2*width))])
    assert bounds(pixels(left,3))==bounds(ref)
# Derived directional bomb placement: compress only the approved front/back poses.
for direction in (0,2):
    src=pixels(740+direction*24,3)
    for height in (22,19,22):
        start=new_sprite(3)
        for y in range(height):
            for x in range(16):
                put(start,3,x,24-height+y,src[y*24//height][x])
assert len(data)//32==944
# V0.1.1: source-approved golden badges and blue bomb frames.
# 15 opaque underlays (PAL3), 15 transparent overlays (PAL1), five bombs (PAL1).
powers=zlib.decompress(base64.b64decode(Path("assets/powers-v011.b64").read_text()))
assert len(powers)==35*128
assert len(data)//32==944
data.extend(powers)
assert len(data)//32==1084
assert len({powers[i*128:(i+1)*128] for i in range(15)})==15
# Distinguish the two compressed poses by a second spark highlight.
setpixel(1072,2,13,2,5)
assert len({bytes(data[i*32:(i+4)*32]) for i in range(1064,1084,4)})==5
# V0.1.2 native effect tiles; keep all approved 0.1.1 cels intact.
# P overlay uses bright red PAL3, placed over approved blue bomb.
start=new_sprite(2)
paint(start,2,["................","................","................","................","................","................",".....RRRRR......",".....R...R......",".....R...R......",".....RRRRR......",".....R..........",".....R..........",".....R..........","................","................","................"],{".":0,"R":12})
assert len(data)//32==1088
# Low profile fixed remote bomb, dark metal in the floor and red status LED.
for frame in range(2):
    start=new_sprite(2)
    paint(start,2,["................","................","..........r.....","..........m.....","..........m.....",".....mmmmmm.....","...mgggggggm....","..mggghhggggm...","..mggrrrrgggm...","..mggrrrrgggm...","..mgggggggggm...","...mgggggggm....","....mmmmmmm.....","...dddddddddd...",".....dddddd.....","................"],{".":0,"m":1,"g":3,"h":5,"r":12 if frame else 11,"d":1})
assert len(data)//32==1096
# Minimal 1-in-8 pixel hazard overlay, dark red-brown, not a solid tile.
start=new_sprite(2)
for y in range(16):
    for x in range(16):
        if (x+3*y)%13==0:setpixel(start,2,x,y,9)
        elif (x+3*y)%11==0:setpixel(start,2,x,y,2)
        elif (x+y)%2==0:setpixel(start,2,x,y,1)
assert len(data)//32==1100
# Thin shield ring behind the actor, native palette 1.
start=new_sprite(3)
for y in range(24):
    for x in range(16):
        n=(2*x-15)**2*22**2+(2*y-23)**2*14**2
        if 14**2*22**2-2300<=n<=14**2*22**2+2300:setpixel(start,3,x,y,12 if y<12 else 10)
assert len(data)//32==1106
# Fade: preserve original geometry, lighten and dither. 16 connection masks each.
for stage in range(2):
    for mask in range(16):
        start=new_sprite(2)
        for y in range(16):
            for x in range(16):
                c=getpixel(390+mask*4,2,x,y)
                if c and ((x+2*y)%4!=0 if stage==0 else (x+y)%2==0):
                    setpixel(start,2,x,y,min(15,c+1))
assert len(data)//32==1234
# Original native 5x7 font, doubled to 16x16, with dark outline.
font.update({"P":["11110","11011","11011","11110","11000","11000","11000"],"U":["11011","11011","11011","11011","11011","11011","01110"],"S":["01111","11000","11000","01110","00011","00011","11110"]})
for char in "PAUSE":
    start=new_sprite(2)
    pts={(3+x*2+dx,1+y*2+dy) for y,row in enumerate(font[char]) for x,ch in enumerate(row) if ch=="1" for dx in (0,1) for dy in (0,1)}
    for x,y in pts:
        for dx,dy in ((-1,0),(1,0),(0,-1),(0,1)):
            if 0<=x+dx<16 and 0<=y+dy<16:setpixel(start,2,x+dx,y+dy,1)
    for x,y in pts:setpixel(start,2,x,y,5 if y<8 else 4)
assert len(data)//32==1254
# Live pose masks from the exact final art (transparent index 0 excluded).
poses=[(740+i*6,3) for i in range(16)]+[(144+i*4,2) for i in range(4)]+[(606+i*4,2) for i in range(3)]+[(160+i*6,3) for i in range(3)]
masks=[]
for tile,h in poses:
    # Exclude only a detached, flat, dark ground shadow, never a connected outline.
    opaque={(x,y) for y in range(h*8) for x in range(16) if getpixel(tile,h,x,y)}
    remaining=set(opaque)
    while remaining:
        component={remaining.pop()};todo=list(component)
        while todo:
            x,y=todo.pop()
            for dy in (-1,0,1):
                for dx in (-1,0,1):
                    p=(x+dx,y+dy)
                    if p in remaining:remaining.remove(p);component.add(p);todo.append(p)
        xs=[x for x,y in component];ys=[y for x,y in component]
        if min(ys)>=h*8-3 and max(xs)-min(xs)>=5 and max(ys)-min(ys)<=1 and all(getpixel(tile,h,x,y) in (1,2) for x,y in component):
            opaque-=component
    rows=[sum(1<<x for x in range(16) if (x,y) in opaque) for y in range(h*8)]
    assert any(rows)
    masks.append(rows+[0]*(24-len(rows)))
Path("src/collision_masks.h").write_text("#pragma once\nstatic const u16 collision_masks[26][24]={\n"+",\n".join("{"+",".join(hex(v) for v in row)+"}" for row in masks)+"\n};\n")
words=struct.unpack(">"+"I"*(len(data)//4),data)
s="#pragma once\nstatic const u16 art_pal[4][16]={\n"+",\n".join("{"+",".join(map(str,p))+"}" for p in palettes)+"\n};\n"
s+="#define ART_TILES "+str(len(data)//32)+"\nstatic const u32 art_data[]={\n"
for i in range(0,len(words),8):s+=",".join("0x%08x"%w for w in words[i:i+8])+",\n"
s+="};\n"
Path("src/art.h").write_text(s)
print("Verified",len(data)//32,"tiles and four hardware palettes")
