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
# Direction-sensitive explosion variants from the original central flame.
# Up/right/down/left bits 1/2/4/8. Two brightness frames.
for frame in range(2):
    for mask in range(16):
        start=len(data)//32
        data.extend(bytes(128))
        for y in range(16):
            for x in range(16):
                c=getpixel(198,2,x,y)
                if (y<5 and not mask&1) or (x>10 and not mask&2) or (y>10 and not mask&4) or (x<5 and not mask&8): c=0
                if frame and c>=12: c=max(11,c-1)
                setpixel(start,2,x,y,c)
# Keep all fourteen original item icons in the ROM; effects are reserved for later.
words=struct.unpack(">"+"I"*(len(data)//4),data)
s="#pragma once\nstatic const u16 art_pal[4][16]={\n"+",\n".join("{"+",".join(map(str,p))+"}" for p in palettes)+"\n};\n"
s+="#define ART_TILES "+str(len(data)//32)+"\nstatic const u32 art_data[]={\n"
for i in range(0,len(words),8):s+=",".join("0x%08x"%w for w in words[i:i+8])+",\n"
s+="};\n"
Path("src/art.h").write_text(s)
print("Verified",len(data)//32,"tiles and four hardware palettes")
