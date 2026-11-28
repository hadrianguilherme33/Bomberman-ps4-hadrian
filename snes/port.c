#include "port.h"
#include "native.h"
/* Native Mode 1. Retain 320px virtual coordinates; 6 native horizontal
 * pixels per original 8-pixel tile, with centered margins. */
#define TILEMAX 1024
#define SLOTMAX 60
#define QMAX 128
#define BG0MAP 0x6000
#define BG1MAP 0x6400
#define OBJBASE 0x4000
typedef struct {u16 a,b,next,refs;u8 off;} Cached;
static Cached cache[TILEMAX];
static u16 bucket[TILEMAX],virtualMap[2][28][40],nativeMap[2][28][32];
static u8 dirty[2][28],mapQueue[2][28],queuePixels[QMAX][32];
static u16 queueSlot[QMAX],queueCount,minimum,allocCursor;
static u16 objFrame[SLOTMAX],objLoaded[SLOTMAX];
static u8 objVisible[SLOTMAX],objHeight[SLOTMAX],blanking,sceneMode;
static const u8 emptyTile[32]={0};
static u16 hash(u16 a,u16 b,u8 off){return ((a*13U)^(b*37U)^(off*79U))&1023;}
static u8 pixel(u16 attr,u8 x,u8 y){
    u16 t=attr&2047;u8 v;
    if(!t||t>NATIVE_TILES)return 0;
    t--;if(attr&0x8000)x=5-x;
    if(t<ART_SPLIT)v=art6a[t*24+y*3+(x>>1)];
    else v=art6b[(t-ART_SPLIT)*24+y*3+(x>>1)];
    return x&1?v&15:v>>4;
}
static u8 palette(u16 a,u16 b){return (u8)(((a&2047)?a:b)>>11)&3;}
static void packTile(u8 *dst,u16 a,u16 b,u8 off){
    u8 y,x,k,p=palette(a,b),q,c,mask;u16 attr;
    for(y=0;y<32;y++)dst[y]=0;
    for(y=0;y<8;y++)for(x=0;x<8;x++){
        k=x+off;attr=k<6?a:b;if(k>=6)k-=6;
        c=pixel(attr,k,y);if(!c)continue;
        q=(attr>>11)&3;if(q!=p)c=paletteRemap[(q*4+p)*16+c];
        mask=128>>x;
        if(c&1)dst[y*2]|=mask;if(c&2)dst[y*2+1]|=mask;
        if(c&4)dst[16+y*2]|=mask;if(c&8)dst[17+y*2]|=mask;
    }
}
static void unref(u16 n){n&=1023;if(n&&cache[n].refs)cache[n].refs--;}
static u16 intern(u16 a,u16 b,u8 off){
    u16 h,i,prev,n;
    if(!(a&2047)&&!(b&2047))return 0;
    h=hash(a,b,off);
    for(i=bucket[h];i;i=cache[i].next)
        if(cache[i].a==a&&cache[i].b==b&&cache[i].off==off){cache[i].refs++;return i;}
    if(queueCount>=QMAX)return 0;
    n=allocCursor;
    for(i=minimum;i<TILEMAX;i++){
        if(n<minimum||n>=TILEMAX)n=minimum;
        if(!cache[n].refs)break;n++;
    }
    if(i==TILEMAX)return 0;
    allocCursor=n+1;
    if(cache[n].a||cache[n].b){
        u16 old=hash(cache[n].a,cache[n].b,cache[n].off);prev=0;
        for(i=bucket[old];i;i=cache[i].next){
            if(i==n){if(prev)cache[prev].next=cache[i].next;else bucket[old]=cache[i].next;break;}prev=i;
        }
    }
    cache[n].a=a;cache[n].b=b;cache[n].off=off;cache[n].refs=1;cache[n].next=bucket[h];bucket[h]=n;
    packTile(queuePixels[queueCount],a,b,off);queueSlot[queueCount++]=n;return n;
}
static void buildRow(u8 p,u8 row){
    u8 col,off;u16 a,b,idx,n,old,attr;s16 x;
    for(col=0;col<32;col++){
        x=(s16)col*8-8;a=b=0;off=0;
        if(x>=0&&x<240){idx=x/6;off=x%6;a=virtualMap[p][row][idx];if(idx+1<40)b=virtualMap[p][row][idx+1];}
        old=nativeMap[p][row][col]&1023;
        if(old&&cache[old].a==a&&cache[old].b==b&&cache[old].off==off)continue;
        if(!old&&!(a&2047)&&!(b&2047))continue;
        unref(old);n=intern(a,b,off);
        attr=n?(n|((u16)palette(a,b)<<10)|(p==0?0x2000:0)):0;
        nativeMap[p][row][col]=attr;mapQueue[p][row]=1;
    }
    dirty[p][row]=0;
}
static void uploadRows(void){
    u16 i;u8 p,r;
    for(i=0;i<queueCount;i++)dmaCopyVram(queuePixels[i],queueSlot[i]*16,32);
    queueCount=0;
    for(p=0;p<2;p++)for(r=0;r<28;r++)if(mapQueue[p][r]){
        dmaCopyVram((u8*)nativeMap[p][r],(p==0?BG0MAP:BG1MAP)+r*32,64);mapQueue[p][r]=0;
    }
}
static void resetMaps(u16 reserved){
    u8 p,r;
    memset(cache,0,sizeof(cache));memset(bucket,0,sizeof(bucket));
    memset(virtualMap,0,sizeof(virtualMap));memset(nativeMap,0,sizeof(nativeMap));
    memset(dirty,0,sizeof(dirty));memset(mapQueue,0,sizeof(mapQueue));
    queueCount=0;minimum=reserved;allocCursor=reserved;
    dmaCopyVram((u8*)emptyTile,0,32);
    for(p=0;p<2;p++)for(r=0;r<28;r++)dmaCopyVram((u8*)nativeMap[p][r],(p==0?BG0MAP:BG1MAP)+r*32,64);
}
void VDP_setTileMapXY(VDPPlane p,u16 attr,u16 x,u16 y){
    if(p>1||x>=40||y>=28)return;
    if(virtualMap[p][y][x]!=attr){virtualMap[p][y][x]=attr;dirty[p][y]=1;}
}
void VDP_clearPlane(VDPPlane p,u8 wait){
    u8 y,x;(void)wait;for(y=0;y<28;y++)for(x=0;x<40;x++)VDP_setTileMapXY(p,0,x,y);
}
void VDP_drawText(const char *s,u16 x,u16 y){
    while(*s&&x<40){u8 c=*s++;if(c<32||c>126)c='?';VDP_setTileMapXY(BG_A,c==32?0:(FONT_BASE+c-32+1)|(3<<11),x++,y);}
}
u16 portGlyph(char c){if(c<32||c>90)c='?';return GLYPH_BASE+(c-32)*4;}
static u16 objectTile(u16 i){return ((i&7)*2)+((i>>3)*64);}
void portHide(u16 i){
    if(i>=SLOTMAX)return;objVisible[i]=0;oamSetEx(i*8,OBJ_LARGE,OBJ_HIDE);oamSetEx(i*8+4,OBJ_LARGE,OBJ_HIDE);
}
void portSprite(u16 i,s16 x,s16 y,u16 tile,u16 pal,u8 h,u8 flip,u8 show){
    u16 t,f,id;s16 px;
    if(i>=SLOTMAX)return;
    if(!show||tile>=NATIVE_TILES||y<=-32||y>=224){portHide(i);return;}
    f=spriteIndex[tile];if(!f){portHide(i);return;}
    t=objectTile(i);id=i*8;px=8+(x*3)/4;if(flip)px-=4;
    objVisible[i]=1;objFrame[i]=f;objHeight[i]=h;
    oamSet(id,(u16)px,(u16)y,3,flip,0,t,pal&3);oamSetEx(id,OBJ_LARGE,OBJ_SHOW);
    if(h>2){oamSet(id+4,(u16)px,(u16)(y+16),3,flip,0,t+32,pal&3);oamSetEx(id+4,OBJ_LARGE,OBJ_SHOW);}
    else oamSetEx(id+4,OBJ_LARGE,OBJ_HIDE);
}
void VDP_setSpriteFull(u16 i,s16 x,s16 y,u16 h,u16 attr,u16 link){
    (void)link;portSprite(i,x,y,(attr&2047)-1,(attr>>11)&3,(u8)h,!!(attr&0x8000),x>-32&&y>-32);
}
static void uploadObjects(u16 budget){
    u16 i,t,f,bytes,r;const u8 *p;
    for(i=0;i<SLOTMAX;i++)if(objVisible[i]&&objLoaded[i]!=objFrame[i]){
        bytes=objHeight[i]>2?256:128;if(budget<bytes)break;
        t=objectTile(i);f=objFrame[i]-1;
        p=f<SPRITE_SPLIT?spriteDataA+f*256:spriteDataB+(f-SPRITE_SPLIT)*256;
        for(r=0;r<(objHeight[i]>2?4:2);r++)dmaCopyVram((u8*)(p+r*64),OBJBASE+(t+r*16)*16,64);
        objLoaded[i]=objFrame[i];budget-=bytes;
    }
}
void portGame(void){u16 i;setScreenOff();blanking=1;sceneMode=0;resetMaps(1);for(i=0;i<SLOTMAX;i++)portHide(i);}
void portScene(u8 which){
    u16 count,i;setScreenOff();blanking=1;sceneMode=1;
    count=which?MAP_TILE_COUNT:TITLE_TILE_COUNT;resetMaps(count);
    dmaCopyVram((u8*)(which?mapTiles:titleTiles),0,count*32);
    dmaCopyVram((u8*)(which?mapScreen:titleScreen),BG1MAP,2048);
    dmaCopyCGram((u8*)scenePalette,64,32);for(i=0;i<SLOTMAX;i++)portHide(i);
}
void portInit(void){
    u16 i;consoleInit();setScreenOff();setMode(BG_MODE1,0);
    bgSetGfxPtr(0,0);bgSetGfxPtr(1,0);bgSetMapPtr(0,BG0MAP,SC_32x32);bgSetMapPtr(1,BG1MAP,SC_32x32);
    bgSetScroll(0,0,0);bgSetScroll(1,0,0);bgSetEnable(0);bgSetEnable(1);bgSetDisable(2);
    oamInitGfxAttr(OBJBASE,OBJ_SIZE8_L16);oamClear(0,128);
    dmaCopyCGram((u8*)gamePalette,0,128);dmaCopyCGram((u8*)gamePalette,128,128);
    for(i=0;i<SLOTMAX;i++)objLoaded[i]=0;portGame();
}
void portFrame(void){
    u8 p,r,rows=0;u16 cost;
    if(blanking){
        for(p=0;p<2;p++)if(!(sceneMode&&p==1))for(r=0;r<28;r++)if(dirty[p][r]){
            if(queueCount>QMAX-32)uploadRows();buildRow(p,r);
        }
        uploadRows();uploadObjects(16000);WaitForVBlank();setScreenOn();blanking=0;return;
    }
    for(p=0;p<2;p++)if(!(sceneMode&&p==1))for(r=0;r<28;r++)if(dirty[p][r]&&rows<8&&queueCount<64){buildRow(p,r);rows++;}
    cost=queueCount*32+rows*64;WaitForVBlank();uploadRows();uploadObjects(cost<4096?4096-cost:0);
}
