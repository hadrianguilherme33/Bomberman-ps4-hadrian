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
# Rear view: same helmet, pompom, boots and palette as the front.
for player in range(2):
    for frame in range(3):
        start=new_sprite(3)
        # outline and helmet with no face visible
        for y in range(4,16):
            for x in range(2,14):
                if (y in (4,15) and x in (2,3,12,13)):continue
                c=2 if x in (2,13) or y in (4,15) else 4 if x in (3,12) or y>=13 else 5
                put(start,3,x,y,c)
        for x,y,c in [(7,0,11),(8,0,11),(6,1,10),(7,1,12),(8,1,12),(9,1,10),(7,2,11),(8,2,11),(7,3,3),(8,3,3)]:
            put(start,3,x,y,c)
        for y in range(16,21):
            for x in range(4,12):put(start,3,x,y,10 if x in (4,11) else 11)
        for x in (2,3,12,13):
            for y in (17,18,19):put(start,3,x,y,4 if y==17 else 5)
        for side in (0,1):
            top=21-(1 if frame==side+1 else 0)
            for y in range(top,24-(1 if frame==side+1 else 0)):
                for x in range(3+side*6,7+side*6):put(start,3,x,y,10 if y==top else 11)
assert len(data)//32==680
# Open the existing arch without altering the surrounding stonework.
start=len(data)//32
data.extend(data[20*32:36*32])
for y in range(7,32):
    for x in range(9,23):
        if y<10 and (x<11 or x>20):continue
        setpixel(start,4,x,y,1 if x in (9,22) else 0)
assert len(data)//32==696
# Two original-style power icons with a dark outlined square.
for item in (1,2):
    start=new_sprite(2)
    for y in range(1,15):
        for x in range(1,15):
            setpixel(start,2,x,y,4 if x in (1,14) or y in (1,14) else 1)
    if item==1:
        for y in range(4,13):
            for x in range(3,12):
                if (x-7)**2+(y-8)**2<=18:setpixel(start,2,x,y,3 if x<7 and y<8 else 2)
        for x,y,c in ((8,4,4),(9,3,14),(10,3,15),(11,2,13),(11,3,14),(12,3,14)):setpixel(start,2,x,y,c)
    else:
        for y in range(3,13):
            for x in range(3,13):
                w=min(4,(y-2)//2+1)
                if abs(x-8)<=w:setpixel(start,2,x,y,12 if abs(x-8)==w else 14 if abs(x-8)>1 else 15)
assert len(data)//32==704
# Original large Game Over lettering, drawn in native pixels.
font={"G":["01110","11001","11000","11011","11001","11001","01110"],"A":["01110","11011","11011","11111","11011","11011","11011"],"M":["11011","11111","11111","11011","11011","11011","11011"],"E":["11111","11000","11000","11110","11000","11000","11111"],"O":["01110","11011","11011","11011","11011","11011","01110"],"V":["11011","11011","11011","11011","11011","01010","00100"],"R":["11110","11011","11011","11110","11100","11010","11011"]," ":["00000"]*7}
for char in "GAME OVER":
    start=new_sprite(2)
    for y,row in enumerate(font[char]):
        for x,ch in enumerate(row):
            if ch=="1":box(start,2,3+x*2,1+y*2,5+x*2,3+y*2,14 if y<4 else 13)
assert len(data)//32==740
# Keep all fourteen original item icons in the ROM; effects are reserved for later.
words=struct.unpack(">"+"I"*(len(data)//4),data)
s="#pragma once\nstatic const u16 art_pal[4][16]={\n"+",\n".join("{"+",".join(map(str,p))+"}" for p in palettes)+"\n};\n"
s+="#define ART_TILES "+str(len(data)//32)+"\nstatic const u32 art_data[]={\n"
for i in range(0,len(words),8):s+=",".join("0x%08x"%w for w in words[i:i+8])+",\n"
s+="};\n"
Path("src/art.h").write_text(s)
print("Verified",len(data)//32,"tiles and four hardware palettes")
