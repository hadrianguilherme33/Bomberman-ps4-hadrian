#include <genesis.h>
#include "art.h"
#include "scenes.h"

/* Master Bomberman V0.1.7 - native Mega Drive, original gameplay engine. */
#define W 19
#define H 11
#define X0 8
#define Y0 40
#define BASE TILE_USER_INDEX
#define PLAYERS 2
#define MONSTERS 5
#define MAX_BOMBS 16
#define NSPR (13+MAX_BOMBS)
#define PAUSE_COUNT 5
#define SAT_COUNT (NSPR+PAUSE_COUNT)
#define INTRO_COUNT 24
#define SCENE_OBJECT_BASE (SCENE_MAP_TILES+SCENE_OVERLAY_MAX)
#define FADE_ART 1106
#define PAUSE_ART 1234
#define P_ART 1084
#define REMOTE_ART 1088
#define SHADE_ART 1096
#define SHIELD_ART 1100
#define NEW_PLAYER 740
#define PLACE_VERT 908
#define BACK_ART 644
#define OPEN_DOOR 680
#define ITEM_ART 944
#define ITEM_COUNT 15
#define ITEM_TOP 1004
#define BOMB_ART 1064
static const u8 powerCrates[ITEM_COUNT][2]={{3,1},{15,1},{4,1},{14,1},{7,1},{11,1},{3,3},{15,3},{7,3},{11,3},{3,5},{15,5},{7,5},{11,5},{9,7}};
#define GAMEOVER_ART 704
#define FUSE_SECONDS 2
#define FLOOR 0
#define STONE 1
#define CRATE 2
#define FIREBASE 390
#define SLIME_DEATH 518
#define SKELETON_DEATH 534
#define PLAYER_DEATH 558
#define PLAYER_SPEED 60
#define SLIME_SPEED 20
#define SLIME_EXTRA 606
#define CLOCK_GLYPH 622
#define SKELETON_SPEED 180 /* tenths of a pixel per second */
static u8 map[H][W], flames[H][W], links[H][W];
static u16 frames, seconds, hz, secondTick, seed=0x5a17;
static u8 endState,doorOpen,exitPlayer;
static u16 screenTick;
static u8 gamePaused,partySize=2,campaignStage=1,menuChoice,sceneFrame=255;
static u8 hidden[H][W],items[H][W],forecast[H][W];
static const s8 dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
static u8 forecastDirty=1,forecastEnabled;
#define POWER(n) (1U<<(n))
typedef struct {s16 x,y,tx,ty,sx,sy;u8 jump,paused,dir,moving,alive,lives,wait,walk,capacity,range,runLeft,retreat,speed,shield;u16 credit,inv,death,abilities,track,think;u8 targetX,targetY;} Actor;
typedef struct {s16 x,y,fromx,fromy;u16 fuse,age,travel,credit;u8 active,passMask,exitMask,owner,range,remote,special,pierce,motion,dir,distance,embedded;} Bomb;
static u16 bombSerial;
#define HAS(a,n) ((a)->abilities&POWER(n))
static Actor player[2], enemy[5];
static Bomb bomb[MAX_BOMBS];
typedef struct {u16 age,ticks;u8 slot,dir;} KickIntent;
static KickIntent kickIntent[2];
static u8 visits[MONSTERS][H][W];
static u16 oldPad[2];
static const u8 crates[][2]={{3,1},{4,1},{7,1},{11,1},{14,1},{15,1},{3,2},{7,2},{11,2},{15,2},{2,3},{3,3},{7,3},{10,3},{11,3},{15,3},{16,3},{5,4},{9,4},{13,4},{3,5},{4,5},{7,5},{8,5},{11,5},{15,5},{16,5},{1,6},{7,6},{11,6},{17,6},{2,7},{3,7},{9,7},{10,7},{13,7},{15,7},{16,7},{3,8},{7,8},{11,8},{15,8},{4,9},{5,9},{12,9},{13,9},{16,9}};
static const u8 enemyStart[5][2]={{9,1},{5,7},{5,3},{13,5},{9,9}};
static u16 rng(void){seed=(u16)(seed*25173U+13849U);return seed;}
static s16 absv(s16 n){return n<0?-n:n;}
static s16 cx(const Actor *a){return (a->x+8)>>4;}
static s16 cy(const Actor *a){return (a->y+8)>>4;}
static bool inside(s16 x,s16 y){return x>0&&x<W-1&&y>0&&y<H-1;}
static void image(VDPPlane plane,u16 tile,u16 tw,u16 th,u16 p,u16 x,u16 y){
    u16 a,b;
    for(a=0;a<tw;a++)for(b=0;b<th;b++)
        VDP_setTileMapXY(plane,TILE_ATTR_FULL(p,0,0,0,BASE+tile+a*th+b),x+a,y+b);
}
static void clearCell(s16 x,s16 y){
    u16 a,b;forecast[y][x]=0;forecastDirty=1;for(a=0;a<2;a++)for(b=0;b<2;b++)VDP_setTileMapXY(BG_A,0,1+x*2+a,5+y*2+b);
}
static void drawCell(s16 x,s16 y){
    u16 t=(x+y)&1?4:0;
    if(map[y][x]==STONE)t=(x==0||x==W-1||y==0||y==H-1)?16:8;
    else if(map[y][x]==CRATE)t=12;
    image(BG_B,t,2,2,0,1+x*2,5+y*2);
}
static void drawFlame(s16 x,s16 y){
    u16 tile=FIREBASE+((frames/5)&1)*64;
    if(flames[y][x]<=(hz+9)/10)tile=FADE_ART+64;
    else if(flames[y][x]<=(hz+4)/5)tile=FADE_ART;
    image(BG_A,tile+links[y][x]*4,2,2,3,1+x*2,5+y*2);
}
static void drawHUD(void){
    char num[2]={'0',0}, clock[6]={'0','0',':','0','0',0};
    num[0]='0'+player[0].lives; VDP_drawText(num,8,1);
    num[0]=partySize==2?'0'+player[1].lives:'-'; VDP_drawText(num,19,1);
    VDP_drawText("1/5",35,1);
    clock[0]='0'+seconds/600;clock[1]='0'+(seconds/60)%10;clock[3]='0'+(seconds%60)/10;clock[4]='0'+seconds%10;
    {u16 k;for(k=0;k<5;k++)image(BG_A,CLOCK_GLYPH+2*(clock[k]==':'?10:clock[k]-'0'),1,2,3,24+k,1);}
}
static void actorAt(Actor *a,s16 x,s16 y){
    a->x=a->tx=x*16;a->y=a->ty=y*16;a->dir=2;a->moving=0;a->alive=1;a->wait=0;a->inv=0;a->death=0;a->credit=0;a->walk=0;a->runLeft=0;a->retreat=0;a->jump=0;a->paused=0;a->sx=a->x;a->sy=a->y;a->speed=0;a->shield=0;a->abilities=0;a->track=0;a->think=0;a->targetX=0;a->targetY=0;
}
static bool blocked(s16 x,s16 y){
    u16 i;if(!inside(x,y)||map[y][x]!=FLOOR)return TRUE;
    for(i=0;i<MAX_BOMBS;i++)if(bomb[i].active&&bomb[i].x==x&&bomb[i].y==y)return TRUE;
    return FALSE;
}
static bool step(Actor *a,u8 d,s16 other){
    s16 x=(a->x>>4)+dx[d],y=(a->y>>4)+dy[d];a->dir=d;
    if(blocked(x,y))return FALSE;
    if(other>=0&&player[other].alive&&((player[other].tx>>4)==x&&(player[other].ty>>4)==y))return FALSE;
    a->tx=x*16;a->ty=y*16;a->moving=1;return TRUE;
}
/* Fractional pixel accumulator: the requested speeds are pixels/second,
 * independent of PAL/NTSC and with no overshoot at a tile boundary. */
static void move(Actor *a,u16 speed){
    u16 credit=a->credit+speed, unit=hz*10;
    while(credit>=unit&&a->moving){
        credit-=unit;
        if(a->x<a->tx)a->x++;else if(a->x>a->tx)a->x--;
        if(a->y<a->ty)a->y++;else if(a->y>a->ty)a->y--;
        if(a->x==a->tx&&a->y==a->ty)a->moving=0;
    }
    a->credit=credit%unit;
}
/* Collision uses a 14x15 foot box inside the 16x16 ground cell.
 * Bombs occupy the whole cell, independently of sprite transparency.
 * Each initially overlapping player can leave. Once their center exits,
 * they cannot go back into that cell, even before the foot box clears. */
static bool overlaps(s16 x,s16 y,s16 bx,s16 by){
    return x+1<bx+16&&x+15>bx&&y+1<by+16&&y+16>by;
}
static bool centerInBomb(s16 x,s16 y,const Bomb *b){
    return ((x+8)>>4)==b->x&&((y+8)>>4)==b->y;
}
static bool terrainWalk(u16 i,s16 x,s16 y){
    s16 tx,ty;
    for(ty=(y+1)>>4;ty<=((y+15)>>4);ty++)
        for(tx=(x+1)>>4;tx<=((x+14)>>4);tx++)
            if(!inside(tx,ty)||(map[ty][tx]!=FLOOR&&!(map[ty][tx]==CRATE&&HAS(&player[i],7))))return FALSE;
    return TRUE;
}
static bool canWalk(u16 i,s16 x,s16 y){
    Actor *a=&player[i],*b=&player[1-i];
    u16 k;u8 bit=1<<i;
    if(!terrainWalk(i,x,y))return FALSE;
    for(k=0;k<MAX_BOMBS;k++)if(bomb[k].active){
        Bomb *q=&bomb[k];
        if(!overlaps(x,y,q->x*16,q->y*16))continue;
        if(q->embedded||q->remote||HAS(a,8))continue;
        if(!(q->passMask&bit))return FALSE;
        if((q->exitMask&bit)&&centerInBomb(x,y,q))return FALSE;
    }
    if(b->alive){
        s16 nx=12-absv(x-b->x),ny=12-absv(y-b->y);
        s16 ox=12-absv(a->x-b->x),oy=12-absv(a->y-b->y);
        /* Strict ground AABB: a shared edge is safe, overlap is not.
         * If a legacy spawn overlaps, only a move reducing the overlap escapes. */
        if(nx>0&&ny>0&&(ox<=0||oy<=0||nx*ny>=ox*oy))return FALSE;
    }
    return TRUE;
}
static void updateBombPass(u16 i){
    u16 k;u8 bit=1<<i;
    for(k=0;k<MAX_BOMBS;k++)if(bomb[k].active&&(bomb[k].passMask&bit)){
        Bomb *q=&bomb[k];
        if(!centerInBomb(player[i].x,player[i].y,q))q->exitMask|=bit;
        if(!overlaps(player[i].x,player[i].y,q->x*16,q->y*16)){
            q->passMask&=~bit;q->exitMask&=~bit;
        }
    }
}
/* Destination reservations for moving bombs; no actor may be crushed by a kick. */
static bool bombDestination(s16 x,s16 y){
    u16 j;
    if(blocked(x,y))return FALSE;
    for(j=0;j<2;j++)if(player[j].alive&&overlaps(player[j].x,player[j].y,x*16,y*16))return FALSE;
    for(j=0;j<MONSTERS;j++)if(enemy[j].alive&&overlaps(enemy[j].x,enemy[j].y,x*16,y*16))return FALSE;
    return TRUE;
}
static void moveBombTo(Bomb *q,s16 x,s16 y,u8 d,u8 motion,u8 distance){
    forecastDirty=1;q->fromx=q->x;q->fromy=q->y;q->x=x;q->y=y;q->dir=d;q->motion=motion;q->distance=distance;
    q->travel=0;q->credit=0;q->passMask=0;q->exitMask=0;
}
static bool kickBomb(Bomb *q,u8 d){
    s16 x=q->x+dx[d],y=q->y+dy[d];
    if(q->embedded||q->remote||q->motion||!bombDestination(x,y))return FALSE;
    moveBombTo(q,x,y,d,1,1);return TRUE;
}
/* An intent is measured once per simulation frame, not per moved pixel.
 * Release, a turn, a new bomb or a blocked destination cancels the windup. */
static void resetKick(u16 i){kickIntent[i].ticks=0;}
static bool kickInput(u16 i,u8 d,bool fresh){
    Actor *a=&player[i];KickIntent *intent=&kickIntent[i];
    u16 k,slot=MAX_BOMBS; s16 bx,by,along,side;
    if(d>=4||!HAS(a,4)){resetKick(i);return FALSE;}
    /* First prioritize a bomb under the feet, but only on a fresh direction
     * press (or its pending windup). Holding a direction while planting
     * still allows the player to walk off their new bomb normally. */
    for(k=0;k<MAX_BOMBS;k++){
        Bomb *q=&bomb[k];
        if(!q->active||q->embedded||q->remote||q->motion)continue;
        if(!centerInBomb(a->x,a->y,q))continue;
        if(!fresh&&!(intent->ticks&&intent->slot==k&&intent->age==q->age&&intent->dir==d))continue;
        if(bombDestination(q->x+dx[d],q->y+dy[d])){slot=k;break;}
    }
    if(slot==MAX_BOMBS)for(k=0;k<MAX_BOMBS;k++){
        Bomb *q=&bomb[k];
        if(!q->active||q->embedded||q->remote||q->motion||centerInBomb(a->x,a->y,q))continue;
        bx=q->x*16-a->x;by=q->y*16-a->y;
        along=bx*dx[d]+by*dy[d];side=absv(bx*dy[d]-by*dx[d]);
        /* Centered, actual contact in the direction of travel. Grazing a
         * corner or merely being in the neighboring tile is not enough. */
        if(along<=0||along>16||side>3)continue;
        if(!overlaps(a->x+dx[d],a->y+dy[d],q->x*16,q->y*16))continue;
        if(!bombDestination(q->x+dx[d],q->y+dy[d]))continue;
        slot=k;break;
    }
    if(slot==MAX_BOMBS){resetKick(i);return FALSE;}
    if(!intent->ticks||intent->slot!=slot||intent->age!=bomb[slot].age||intent->dir!=d){
        intent->slot=slot;intent->age=bomb[slot].age;intent->dir=d;intent->ticks=0;
    }
    if(++intent->ticks>=(hz+9)/10){
        kickBomb(&bomb[slot],d);resetKick(i);
    }
    /* Hold position during contact; no movement through the charging bomb. */
    return TRUE;
}
static void punchBomb(u16 i){
    Actor *a=&player[i];u16 j,pass;u8 d=a->dir;
    s16 x=cx(a),y=cy(a);
    if(!HAS(a,5)||d>=4)return;
    /* Underfoot first, then the adjacent cell in the facing direction. */
    for(pass=0;pass<2;pass++){
        for(j=0;j<MAX_BOMBS;j++){
            Bomb *q=&bomb[j];u16 k;
            if(!q->active||q->embedded||q->remote||q->motion||q->x!=x||q->y!=y)continue;
            for(k=3;k<W;k++){
                s16 nx=x+dx[d]*k,ny=y+dy[d]*k;
                if(!inside(nx,ny))break;
                if(bombDestination(nx,ny)){moveBombTo(q,nx,ny,d,2,k);resetKick(i);return;}
            }
            return;
        }
        x+=dx[d];y+=dy[d];
    }
}
static bool pixelStep(u16 i,u8 d){
    Actor *a=&player[i];
    s16 x=a->x+dx[d],y=a->y+dy[d],delta;
    if(!canWalk(i,x,y)){
        /* Align only against terrain; a bomb does not cause side-sliding. */
        if(terrainWalk(i,x,y))return FALSE;
        if(dx[d]){
            delta=((a->y+8)&~15)-a->y;
            if(!delta||absv(delta)>8)return FALSE;
            x=a->x;y=a->y+(delta>0?1:-1);
        }else{
            delta=((a->x+8)&~15)-a->x;
            if(!delta||absv(delta)>8)return FALSE;
            x=a->x+(delta>0?1:-1);y=a->y;
        }
        if(!canWalk(i,x,y))return FALSE;
    }
    a->x=a->tx=x;a->y=a->ty=y;a->walk=(a->walk+1)&15;
    updateBombPass(i);return TRUE;
}
static u16 playerDeathDuration(void){return hz*5/2;}
static u16 deathDuration(void){return (hz*4)/5;}
static u16 deathFrame(const Actor *a){
    u16 f=(deathDuration()-a->death)*4/deathDuration();
    return f>3?3:f;
}
static void tickDeaths(void){
    u16 i;
    for(i=0;i<2;i++)if(player[i].death)player[i].death--;
    for(i=0;i<5;i++)if(enemy[i].death)enemy[i].death--;
}
static bool dying(void){
    u16 i;
    for(i=0;i<2;i++)if(player[i].death)return TRUE;
    for(i=0;i<5;i++)if(enemy[i].death)return TRUE;
    return FALSE;
}
static void killPlayer(u16 i){
    Actor *a=&player[i];u16 j;if(!a->alive||a->inv)return;
    if(a->shield){a->shield=0;a->inv=hz*2;return;}
    a->abilities=0;a->speed=0;resetKick(i);
    /* Orphaned manual bombs get a normal fuse, so respawn cannot be blocked forever. */
    for(j=0;j<MAX_BOMBS;j++)if(bomb[j].active&&bomb[j].owner==i&&bomb[j].remote){bomb[j].remote=0;bomb[j].fuse=hz*FUSE_SECONDS;}
    a->alive=0;a->moving=0;a->death=playerDeathDuration();{u16 k;for(k=0;k<MAX_BOMBS;k++)bomb[k].passMask&=~(1<<i);}if(a->lives)a->lives--;drawHUD();
}
static void drawItem(s16 x,s16 y){
    if(items[y][x]&&items[y][x]<=ITEM_COUNT&&!flames[y][x]){
        u16 offset=(items[y][x]-1)*4;
        image(BG_B,ITEM_ART+offset,2,2,3,1+x*2,5+y*2);
        image(BG_A,ITEM_TOP+offset,2,2,1,1+x*2,5+y*2);
    }
}
/* Newly uncovered powers are protected until the fire goes out. A later
 * blast against an exposed item destroys it before the flame is drawn. */
static void blast(s16 x,s16 y,u8 mask){
    if(items[y][x]&&!flames[y][x]){items[y][x]=0;drawCell(x,y);}
    forecast[y][x]=0;
    forecastDirty=1;flames[y][x]=(u8)((hz*55+50)/100);links[y][x]|=mask;drawFlame(x,y);
}
static s16 bombGroundX(const Bomb *q){
    if(q->motion==1&&q->travel<8)return q->fromx;
    return q->x;
}
static s16 bombGroundY(const Bomb *q){
    if(q->motion==1&&q->travel<8)return q->fromy;
    return q->y;
}
/* One single extra cell after the FIRST crate, even at the normal range edge. */
static u8 blastReach(s16 x,s16 y,u8 d,u8 r,u8 pierce){
    u16 k;u8 reach=0,after=0;
    for(k=1;k<=r||after;k++){
        s16 nx=x+dx[d]*k,ny=y+dy[d]*k;
        if(!inside(nx,ny)||map[ny][nx]==STONE)break;
        reach=k;
        if(after)break;
        if(map[ny][nx]==CRATE){if(!pierce)break;after=1;}
    }
    return reach;
}
static void explode(u16 i){
    s16 x,y,nx,ny;u16 d,j,k;u8 mask=0,reach[4];Bomb *q=&bomb[i];
    if(!q->active)return;
    if(q->motion==2){q->fuse=0;return;}
    x=bombGroundX(q);y=bombGroundY(q);q->active=0;
    for(d=0;d<4;d++){
        reach[d]=blastReach(x,y,d,q->range,q->pierce);
        if(reach[d])mask|=1<<d;
    }
    blast(x,y,mask);
    for(d=0;d<4;d++)for(k=1;k<=reach[d];k++){
        nx=x+dx[d]*k;ny=y+dy[d]*k;
        if(map[ny][nx]==CRATE){
            u8 item=hidden[ny][nx];
            map[ny][nx]=FLOOR;hidden[ny][nx]=0;drawCell(nx,ny);
            blast(nx,ny,(1<<((d+2)&3))|(k<reach[d]?(1<<d):0));
            items[ny][nx]=item;
        }else blast(nx,ny,(1<<((d+2)&3))|(k<reach[d]?(1<<d):0));
    }
    for(j=0;j<MAX_BOMBS;j++)if(bomb[j].active&&bomb[j].motion!=2&&flames[bombGroundY(&bomb[j])][bombGroundX(&bomb[j])])explode(j);
}
static void detonateOldest(u16 i){
    u16 j,slot=MAX_BOMBS,age=0;
    for(j=0;j<MAX_BOMBS;j++)if(bomb[j].active&&bomb[j].remote&&bomb[j].owner==i){
        u16 elapsed=(u16)(bombSerial-bomb[j].age);
        if(slot==MAX_BOMBS||elapsed>age){slot=j;age=elapsed;}
    }
    if(slot<MAX_BOMBS)explode(slot);
}
static void moveBomb(Bomb *q){
    u16 total,unit=hz;
    if(!q->motion)return;
    total=q->distance*16;
    q->credit+=q->motion==1?80:128; /* kick 80px/s, punch unchanged */
    while(q->credit>=unit&&q->travel<total){q->credit-=unit;q->travel++;}
    if(q->travel>=total){
        u8 old=q->motion,d=q->dir;
        q->motion=0;
        if(old==1&&(q->remote||q->fuse)&&!flames[q->y][q->x])kickBomb(q,d);
    }
}
static void bombsUpdate(void){
    u16 i;s16 x,y;
    for(y=1;y<H-1;y++)for(x=1;x<W-1;x++)if(flames[y][x]){
        u8 previous=flames[y][x];
        if(!--flames[y][x]){links[y][x]=0;clearCell(x,y);drawItem(x,y);}
        else if((flames[y][x]>(hz+4)/5&&frames%5==0)||(previous>(hz+4)/5&&flames[y][x]<=(hz+4)/5)||(previous>(hz+9)/10&&flames[y][x]<=(hz+9)/10))drawFlame(x,y);
    }
    for(i=0;i<MAX_BOMBS;i++)if(bomb[i].active){
        Bomb *q=&bomb[i];
        if(q->motion){s16 ox=bombGroundX(q),oy=bombGroundY(q);u8 motion=q->motion;moveBomb(q);if(ox!=bombGroundX(q)||oy!=bombGroundY(q)||motion!=q->motion)forecastDirty=1;}
        if(!q->remote&&q->fuse)q->fuse--;
        if(q->motion!=2&&(flames[bombGroundY(q)][bombGroundX(q)]||(!q->remote&&!q->fuse)))explode(i);
    }
}
/* Shared screen: when either live player has precision, show the union of
 * immediate blast footprints. Draw only changed cells, behind sprites. */
static void updateForecast(void){
    u8 next[H][W],enabled=(player[0].alive&&HAS(&player[0],15))||(player[1].alive&&HAS(&player[1],15));u16 i,d,k,reach;s16 x,y;
    if(!forecastDirty&&enabled==forecastEnabled)return;
    if(!enabled&&!forecastEnabled){forecastDirty=0;return;}
    forecastEnabled=enabled;
    for(y=0;y<H;y++)for(x=0;x<W;x++)next[y][x]=0;
    if(enabled){
        for(i=0;i<MAX_BOMBS;i++)if(bomb[i].active){
            Bomb *q=&bomb[i];x=bombGroundX(q);y=bombGroundY(q);next[y][x]=1;
            for(d=0;d<4;d++){reach=blastReach(x,y,d,q->range,q->pierce);for(k=1;k<=reach;k++)next[y+dy[d]*k][x+dx[d]*k]=1;}
        }
    }
    for(y=1;y<H-1;y++)for(x=1;x<W-1;x++){
        if(items[y][x]||flames[y][x]){forecast[y][x]=0;continue;}
        if(next[y][x]!=forecast[y][x]){
            if(next[y][x])image(BG_A,SHADE_ART,2,2,2,1+x*2,5+y*2);
            else clearCell(x,y);
            forecast[y][x]=next[y][x];
        }
    }
    forecastDirty=0;
}
static bool putBomb(u16 i){
    s16 x=cx(&player[i]),y=cy(&player[i]);u16 k,j,used=0,slot=MAX_BOMBS;u8 hasP=0;
    if(blocked(x,y)||flames[y][x])return FALSE;
    for(k=0;k<MAX_BOMBS;k++){
        if(bomb[k].active){if(bomb[k].owner==i){used++;if(bomb[k].special)hasP=1;}}
        else if(slot==MAX_BOMBS)slot=k;
    }
    if(used>=player[i].capacity||slot==MAX_BOMBS)return FALSE;
    forecastDirty=1;bomb[slot].x=x;bomb[slot].y=y;bomb[slot].active=1;
    bomb[slot].owner=i;bomb[slot].special=HAS(&player[i],9)&&!hasP;
    bomb[slot].range=bomb[slot].special?W:player[i].range;
    bomb[slot].remote=!!HAS(&player[i],6);bomb[slot].embedded=bomb[slot].remote;bomb[slot].pierce=!!HAS(&player[i],10);
    bomb[slot].age=++bombSerial;bomb[slot].motion=0;bomb[slot].travel=0;bomb[slot].credit=0;
    bomb[slot].fuse=hz*FUSE_SECONDS;bomb[slot].passMask=0;bomb[slot].exitMask=0;
    for(j=0;j<2;j++)if(player[j].alive&&overlaps(player[j].x,player[j].y,x*16,y*16)){
        bomb[slot].passMask|=1<<j;
        if(!centerInBomb(player[j].x,player[j].y,&bomb[slot]))bomb[slot].exitMask|=1<<j;
    }
    return TRUE;
}
static void collectItem(u16 i){
    Actor *a=&player[i];s16 x=cx(a),y=cy(a);u8 item=items[y][x];
    if(!item||flames[y][x])return;
    switch(item){
        case 1:if(a->capacity<8)a->capacity++;break;
        case 2:if(a->range<8)a->range++;break;
        case 3:if(a->speed<5)a->speed++;break;
        case 4:case 5:case 7:case 8:case 10:case 15:a->abilities|=POWER(item);break;
        case 6:a->abilities=(a->abilities&~POWER(9))|POWER(6);break;
        case 9:a->abilities=(a->abilities&~POWER(6))|POWER(9);break;
        case 11:a->shield=1;break;
        case 12:if(a->lives<9)a->lives++;drawHUD();break;
        case 13:if(a->inv<hz*8)a->inv=hz*8;break;
        case 14:seconds=seconds>270?300:seconds+30;drawHUD();break;
    }
    items[y][x]=0;clearCell(x,y);drawCell(x,y);
}
static void controls(void){
    u16 i;
    for(i=0;i<2;i++){
        Actor *a=&player[i];u16 pad=JOY_readJoypad(i?JOY_2:JOY_1),pressed=pad&~oldPad[i];
        if(i>=partySize){resetKick(i);oldPad[i]=pad;continue;}
        if(!a->alive){
            resetKick(i);
            if(!a->death&&a->lives&&(pressed&BUTTON_START)){
                s16 x=i?17:1,y=1;
                if(!blocked(x,y)&&!flames[y][x]&&(!player[1-i].alive||absv(player[1-i].x-x*16)>=12||absv(player[1-i].y-y*16)>=12)){actorAt(a,x,y);a->inv=hz*10;}
            }
            oldPad[i]=pad;continue;
        }
        if(a->inv)a->inv--;
        /* A=Square, B=Circle, C=Cross (configure in emulator). */
        /* Resolve direction and movement before placing at the current center. */
        {
            u8 d=4;
            if(pad&BUTTON_UP)d=0;
            else if(pad&BUTTON_RIGHT)d=1;
            else if(pad&BUTTON_DOWN)d=2;
            else if(pad&BUTTON_LEFT)d=3;
            a->moving=0;
            if(d<4){
                if(doorOpen&&d==0&&absv(a->x-9*16)<=5&&a->y<=18){exitPlayer=i;endState=4;screenTick=0;oldPad[i]=pad;return;}
                /* Fresh tap and continuous hold; no tile commitment. */
                u16 speed=(PLAYER_SPEED+a->speed*10)*10;
                if(!(pad&oldPad[i]&(BUTTON_UP|BUTTON_RIGHT|BUTTON_DOWN|BUTTON_LEFT)))a->credit=speed<hz*10?hz*10-speed:0;
                a->dir=d;
                {static const u16 directionButton[4]={BUTTON_UP,BUTTON_RIGHT,BUTTON_DOWN,BUTTON_LEFT};
                if(kickInput(i,d,!(oldPad[i]&directionButton[d])))a->credit=0;
                else a->credit+=speed;}
                while(a->credit>=hz*10){
                    a->credit-=hz*10;
                    if(pixelStep(i,d))a->moving=1;
                    else {a->credit=0;break;}
                }
                if(a->credit||a->moving)a->moving=1;
            }else {a->credit=0;resetKick(i);}
        }
        if(pressed&BUTTON_B)putBomb(i);
        if(pressed&BUTTON_A)punchBomb(i);
        if(pressed&BUTTON_C)detonateOldest(i);
        collectItem(i);oldPad[i]=pad;
    }
}
/* Reserve complete paths (including the start tile) until landing.
 * This prevents head-on crossing, overlap and two actors claiming one tile. */
static bool enemyReserved(u16 i,s16 x,s16 y){
    u16 j;s16 px=x*16,py=y*16;
    for(j=0;j<MONSTERS;j++)if(j!=i&&enemy[j].alive){
        Actor *b=&enemy[j];
        s16 x0=b->moving?b->sx:b->x,y0=b->moving?b->sy:b->y;
        s16 x1=b->moving?b->tx:b->x,y1=b->moving?b->ty:b->y,tmp;
        if(x0>x1){tmp=x0;x0=x1;x1=tmp;}
        if(y0>y1){tmp=y0;y0=y1;y1=tmp;}
        /* Current position also covers a retreat whose target is its origin. */
        if(b->x<x0)x0=b->x;if(b->x>x1)x1=b->x;
        if(b->y<y0)y0=b->y;if(b->y>y1)y1=b->y;
        if(px>=x0&&px<=x1&&py>=y0&&py<=y1)return TRUE;
        /* A tile containing an actor's physical footprint is reserved too. */
        if(overlaps(b->x,b->y,px,py))return TRUE;
    }
    return FALSE;
}
static bool enemyBlocked(u16 i,s16 x,s16 y){
    return blocked(x,y)||enemyReserved(i,x,y);
}
static bool bombAt(s16 x,s16 y){
    u16 j;for(j=0;j<MAX_BOMBS;j++)if(bomb[j].active&&bomb[j].x==x&&bomb[j].y==y)return TRUE;
    return FALSE;
}
static bool enemyStep(u16 i,u8 d,u8 distance){
    Actor *a=&enemy[i];
    s16 x=a->x>>4,y=a->y>>4,nx=x+dx[d]*distance,ny=y+dy[d]*distance;
    if(enemyBlocked(i,nx,ny))return FALSE;
    if(distance==2&&(!inside(x+dx[d],y+dy[d])||map[y+dy[d]][x+dx[d]]!=FLOOR||
        !bombAt(x+dx[d],y+dy[d])||enemyReserved(i,x+dx[d],y+dy[d])))return FALSE;
    a->sx=a->x;a->sy=a->y;a->tx=nx*16;a->ty=ny*16;
    a->dir=d;a->moving=1;a->jump=distance==2;a->paused=0;a->retreat=0;
    return TRUE;
}
static bool slimeEscape(u16 i){
    Actor *a=&enemy[i];u8 d,k,first=(u8)((rng()>>5)&3);
    s16 x=a->x>>4,y=a->y>>4;
    if(i>=2)return FALSE;
    for(d=0;d<4;d++)if(!enemyBlocked(i,x+dx[d],y+dy[d]))return FALSE;
    for(k=0;k<4;k++){d=(first+k)&3;if(enemyStep(i,d,2))return TRUE;}
    return FALSE;
}
/* Level 1-1: per-species radar, engagement probability and memory seconds.
 * A bounded BFS uses reachable tiles, not Euclidean distance through walls.
 * All moves still use the original reservation and animation functions. */
static const u8 radarRadius[2]={2,4},radarChance[2]={45,80},radarMemory[2]={1,3},dangerChance[2]={20,55};
static u8 enemyDanger[H][W];
static void buildEnemyDanger(void){
    s16 x,y;u16 i,d,k;u8 reach;
    for(y=0;y<H;y++)for(x=0;x<W;x++)enemyDanger[y][x]=flames[y][x]?1:0;
    for(i=0;i<MAX_BOMBS;i++){
        Bomb *q=&bomb[i];
        if(!q->active||q->remote||q->fuse>hz)continue;
        x=bombGroundX(q);y=bombGroundY(q);enemyDanger[y][x]=1;
        for(d=0;d<4;d++){
            reach=blastReach(x,y,d,q->range,q->pierce);
            for(k=1;k<=reach;k++)enemyDanger[y+dy[d]*k][x+dx[d]*k]=1;
        }
    }
}
/* Breadth-first search with first-direction propagation, maximum six steps.
 * A single queue of tile IDs is safe: each tile is enqueued at most once. */
static s16 enemyPath(u16 i,s16 gx,s16 gy,u8 limit,bool avoid,u8 *out){
    Actor *a=&enemy[i];u8 distance[H][W],first[H][W],queue[W*H];
    u16 head=0,tail=0; s16 x=a->x>>4,y=a->y>>4,nx,ny;u8 d,k,order=a->dir;
    if(!inside(gx,gy)||!inside(x,y))return -1;
    if(x==gx&&y==gy)return 0;
    for(ny=0;ny<H;ny++)for(nx=0;nx<W;nx++)distance[ny][nx]=255;
    distance[y][x]=0;queue[tail++]=y*W+x;
    while(head<tail){
        u8 id=queue[head++];x=id%W;y=id/W;
        if(distance[y][x]>=limit)continue;
        for(k=0;k<4;k++){
            d=(order+k)&3;nx=x+dx[d];ny=y+dy[d];
            if(!inside(nx,ny)||distance[ny][nx]!=255||enemyBlocked(i,nx,ny))continue;
            if(avoid&&enemyDanger[ny][nx])continue;
            distance[ny][nx]=distance[y][x]+1;
            first[ny][nx]=distance[y][x]?first[y][x]:d;
            if(nx==gx&&ny==gy){*out=first[ny][nx];return distance[ny][nx];}
            queue[tail++]=ny*W+nx;
        }
    }
    return -1;
}
static bool trackEnemy(u16 i,bool avoid){
    Actor *a=&enemy[i];u8 type=i>=2,dir=0,bestDir=0,best=255,p; s16 n;
    s16 bx=0,by=0;
    for(p=0;p<2;p++)if(player[p].alive){
        s16 gx=cx(&player[p]),gy=cy(&player[p]);
        if(absv(gx-(a->x>>4))+absv(gy-(a->y>>4))>radarRadius[type])continue;
        n=enemyPath(i,gx,gy,radarRadius[type],avoid,&dir);
        if(n>0&&n<best){best=n;bestDir=dir;bx=gx;by=gy;}
    }
    if(best!=255){
        /* Roll once per encounter, not once per frame when trapped. */
        if(a->track||(!a->think&&((rng()>>7)%100)<radarChance[type])){
            a->track=hz*radarMemory[type];a->think=0;a->targetX=bx;a->targetY=by;
            return enemyStep(i,bestDir,1);
        }
        if(!a->think)a->think=hz;
    }
    if(a->track){
        n=enemyPath(i,a->targetX,a->targetY,radarRadius[type]+2,avoid,&dir);
        if(n>0)return enemyStep(i,dir,1);
        a->track=0;
    }
    return FALSE;
}
static bool escapeDanger(u16 i){
    Actor *a=&enemy[i];s16 x=a->x>>4,y=a->y>>4;u8 d,k;
    if(!enemyDanger[y][x])return FALSE;
    for(k=0;k<4;k++){d=(a->dir+k)&3;
        if(!enemyBlocked(i,x+dx[d],y+dy[d])&&!enemyDanger[y+dy[d]][x+dx[d]])return enemyStep(i,d,1);
    }
    return FALSE;
}
/* Retain old patrol behavior when the local radar has no target. */
static bool patrolEnemy(u16 i,bool avoid){
    Actor *a=&enemy[i];
    s16 x=a->x>>4,y=a->y>>4,nx,ny;
    u16 weights[4],total=0,roll,w,k;
    u8 d;
    if(i>=2){
        u8 forward=a->dir,reverse=(forward+2)&3,side=(forward+1)&3,other=(forward+3)&3;
        if(!enemyBlocked(i,x+dx[forward],y+dy[forward])&&(!avoid||!enemyDanger[y+dy[forward]][x+dx[forward]]))return enemyStep(i,forward,1);
        if(rng()&0x100){u8 tmp=side;side=other;other=tmp;}
        if(!enemyBlocked(i,x+dx[side],y+dy[side])&&(!avoid||!enemyDanger[y+dy[side]][x+dx[side]]))return enemyStep(i,side,1);
        if(!enemyBlocked(i,x+dx[other],y+dy[other])&&(!avoid||!enemyDanger[y+dy[other]][x+dx[other]]))return enemyStep(i,other,1);
        if(!enemyBlocked(i,x+dx[reverse],y+dy[reverse])&&(!avoid||!enemyDanger[y+dy[reverse]][x+dx[reverse]]))return enemyStep(i,reverse,1);
        return FALSE;
    }
    for(d=0;d<4;d++){
        nx=x+dx[d];ny=y+dy[d];weights[d]=0;
        if(enemyBlocked(i,nx,ny)||(avoid&&enemyDanger[ny][nx]))continue;
        w=32/(1+visits[i][ny][nx]);
        if(d==((a->dir+2)&3))w=(w+3)/4;
        if(a->runLeft&&d==a->dir)w*=3;
        if(!w)w=1;
        weights[d]=w;total+=w;
    }
    if(!total)return FALSE;
    roll=(rng()>>3)%total;
    for(d=0;d<4;d++){
        if(roll<weights[d]){
            if(!enemyStep(i,d,1))return FALSE;
            nx=a->tx>>4;ny=a->ty>>4;
            if(visits[i][ny][nx]>=7){
                for(k=0;k<W*H;k++)visits[i][k/W][k%W]>>=1;
            }
            visits[i][ny][nx]++;
            return TRUE;
        }
        roll-=weights[d];
    }
    return FALSE;
}
static bool chooseEnemy(u16 i){
    bool avoid=((rng()>>7)%100)<dangerChance[i>=2];
    if(avoid&&escapeDanger(i))return TRUE;
    if(trackEnemy(i,avoid))return TRUE;
    if(patrolEnemy(i,avoid))return TRUE;
    return avoid&&patrolEnemy(i,FALSE);
}
static u16 playerPose(const Actor *a){
    return NEW_PLAYER+(a->dir*4+(a->moving?(a->walk/4)%4:0))*6;
}
static u16 enemyPose(u16 i,const Actor *a,s16 *lift){
    *lift=0;
    if(i<2){
        if(a->moving&&!a->paused){
            s16 rem=absv(a->tx-a->x)+absv(a->ty-a->y),length=a->jump?32:16;
            s16 pos=(length-rem)*16/length;
            if(pos<0)pos=0;if(pos>16)pos=16;
            *lift=(pos*(16-pos)*(a->jump?18:5)+32)/64;
            return pos<=2||pos>=14?148:pos<=4||pos>=12?SLIME_EXTRA:pos<=5||pos>=11?156:pos<=6||pos>=10?SLIME_EXTRA+4:152;
        }
        return a->paused?144:a->wait>0&&a->wait<=hz/12?148:a->wait>0&&a->wait<=hz/6?SLIME_EXTRA+8:144;
    }
    return 160+(a->moving&&!a->paused?((16-absv(a->tx-a->x)-absv(a->ty-a->y))/5%3)*6:0);
}
/* Ground-space contact, independent of sprite height, flip, or jump art.
 * All boxes are centered on the actor's 16px ground anchor. A mere shared
 * edge is safe: only a positive-area intersection damages the player.
 * Extend this size table when a new enemy type is introduced. */
typedef struct {u8 width,height;} Hitbox;
static const Hitbox playerHitbox={12,12};
static const Hitbox monsterHitbox[]={{12,12},{14,14}};
static bool groundContact(const Actor *a,const Hitbox *ha,const Actor *b,const Hitbox *hb){
    return absv(a->x-b->x)*2<ha->width+hb->width &&
           absv(a->y-b->y)*2<ha->height+hb->height;
}
static bool enemyContact(u16 i,const Actor *p){
    return groundContact(&enemy[i],&monsterHitbox[i<2?0:1],p,&playerHitbox);
}
static void monsters(void){
    u16 i,j;bool dangerReady=FALSE;
    for(i=0;i<MONSTERS;i++){
        Actor *a=&enemy[i];if(!a->alive)continue;
        if(a->track)a->track--;
        if(a->think)a->think--;
        if(!a->moving){
            if(a->wait)a->wait--;
            else{
                if(!dangerReady){buildEnemyDanger();dangerReady=TRUE;}
                if(!a->runLeft)a->runLeft=i<2?3:2+((rng()>>5)%3);
                if(!chooseEnemy(i)&&!slimeEscape(i)){a->paused=1;a->wait=i<2?hz/2:1;a->credit=0;}
            }
        }
        if(a->moving){
            /* Destination may become occupied by a bomb after departure.
             * Retreat at most once; if both ends are blocked, freeze.
             * Never flip targets repeatedly or animate a stationary actor. */
            if(blocked(a->tx>>4,a->ty>>4)){
                if(!a->retreat&&!blocked(a->sx>>4,a->sy>>4)){
                    a->tx=a->sx;a->ty=a->sy;a->dir=(a->dir+2)&3;a->retreat=1;
                }else {a->paused=1;a->credit=0;goto contact;}
            }
            a->paused=0;
            move(a,i<2?SLIME_SPEED*10:SKELETON_SPEED);
            if(!a->moving){
                a->jump=0;a->sx=a->x;a->sy=a->y;
                if(a->retreat){a->retreat=0;a->runLeft=0;a->wait=i<2?hz/2:0;}
                else{
                    if(a->runLeft)a->runLeft--;
                    if(!a->runLeft)a->wait=i<2?hz+hz/2:0;
                    else a->wait=i<2?hz/10:0;
                }
            }
        }
contact:
        if(flames[cy(a)][cx(a)]){a->alive=0;a->moving=0;a->jump=0;a->death=deathDuration();continue;}
        for(j=0;j<2;j++)if(player[j].alive&&enemyContact(i,&player[j]))killPlayer(j);
    }
}
static void sprite(u16 i,s16 x,s16 y,u16 tile,u16 p,u8 h,bool flip,bool show){
    u16 offset=PAUSE_COUNT+(endState==5?INTRO_COUNT:0);
    VDP_setSpriteFull(i+offset,show?x:-32,show?y:-32,SPRITE_SIZE(2,h),TILE_ATTR_FULL(p,1,0,flip,BASE+tile),i==NSPR-1?0:i+offset+1);
}
static void pauseSprites(bool show){
    u16 i;
    for(i=0;i<PAUSE_COUNT;i++)VDP_setSpriteFull(i,show?120+i*16:-32,show?104:-32,SPRITE_SIZE(2,2),TILE_ATTR_FULL(3,1,0,0,BASE+PAUSE_ART+i*4),i+1);
}
/* Each letter has a native 16x16 cel and an independently delayed trajectory.
 * The existing actor renderer continues below it; the simulation stays frozen. */
static u16 introGlyph(char ch){
    u16 k;for(k=0;intro_chars[k];k++)if(intro_chars[k]==ch)return BASE+ART_TILES+k*4;
    return 0;
}
/* 60Hz-normalized, per-letter anticipation, landing bounce and spring exit. */
static void introLine(const char *s,u16 row,u16 first,u16 delay){
    u16 i,n=0,t=(u16)((u32)screenTick*60/hz);s16 p,y,x,side;
    while(s[n])n++;
    for(i=0;i<n;i++){
        p=(s16)t-(s16)(delay+i*3);
        y=(s16)row;x=160-(s16)n*8+i*16;side=i*2<n?-1:1;
        if(p>=0&&p<30){
            s16 q=30-p;
            y-=(s16)((s32)q*q*(row+22)/900);
            x+=side*q*q/60;
        }else if(p>=30&&p<48){
            static const s8 bounce[18]={0,3,5,2,-3,-8,-11,-12,-10,-7,-3,0,2,1,-2,-2,-1,0};
            y+=bounce[p-30];
        }else if(p>=108){
            s16 q=p-108;
            if(q<8)y+=q/2;
            else {q-=8;y+=4+q-q*q/4;x+=side*q*q/24;}
        }
        if(s[i]==' '||p<0||p>=166||y<-15||y>223||x<-15||x>319)
            VDP_setSpriteFull(first+i,-32,-32,SPRITE_SIZE(2,2),0,first+i+1);
        else VDP_setSpriteFull(first+i,x,y,SPRITE_SIZE(2,2),TILE_ATTR_FULL(3,1,0,0,introGlyph(s[i])),first+i+1);
    }
}
static void introSprites(void){
    u16 i;
    introLine("CASTELO",75,0,0);
    introLine("ESQUECIDO",96,7,12);
    introLine("FASE 1/5",124,16,24);
    for(i=0;i<PAUSE_COUNT;i++)VDP_setSpriteFull(INTRO_COUNT+i,-32,-32,SPRITE_SIZE(2,2),0,INTRO_COUNT+i+1);
}
static void render(void){
    u16 i,t;Actor *a;
    for(i=0;i<2;i++){
        a=&player[i];
        bool flip=FALSE,visible=a->alive&&(!a->inv||((a->inv/(hz/10))&1));
        u16 elapsed=0;
        if(a->death){
            u16 f;elapsed=playerDeathDuration()-a->death;
            f=(elapsed*6)/hz;if(f>4)f=4;
            t=NEW_PLAYER+(19+f)*6;visible=TRUE;
        }else{
            t=playerPose(a);
        }
        sprite(i,X0+a->x,Y0+a->y-8,t,i+1,3,flip,visible);
        {
            bool ghost=a->death&&elapsed>=hz*4/5&&elapsed<hz*21/10;
            u16 rise=ghost?elapsed-hz*4/5:0;
            u16 f=ghost?rise*4/(hz*13/10):0;if(f>3)f=3;
            sprite(11+MAX_BOMBS+i,X0+a->x,Y0+a->y-14-(s16)(rise*22/hz),NEW_PLAYER+(24+f)*6,1,3,FALSE,ghost);
        }
    }
    for(i=0;i<5;i++){
        s16 lift=0;a=&enemy[i];
        t=a->death?(i<2?SLIME_DEATH+deathFrame(a)*4:SKELETON_DEATH+deathFrame(a)*6):enemyPose(i,a,&lift);
        sprite(i+2,X0+a->x,Y0+a->y-(i<2?lift:8),t,3,i<2?2:3,a->dir==3,a->alive||a->death);
    }
    /* Two P overlays and two shield sprites; the earlier SAT entry has priority. */
    for(i=0;i<2;i++){
        sprite(7+i,-32,-32,P_ART,3,2,FALSE,FALSE);
        sprite(9+MAX_BOMBS+i,X0+player[i].x,Y0+player[i].y-8,SHIELD_ART,1,3,FALSE,player[i].alive&&player[i].shield);
    }
    for(i=0;i<MAX_BOMBS;i++){
        Bomb *q=&bomb[i];u16 progress=0,tile=BOMB_ART,pal=1;
        s16 x=q->x*16,y=q->y*16,lift=0;
        if(q->active){
            if(q->motion){
                x=q->fromx*16+dx[q->dir]*(s16)q->travel;y=q->fromy*16+dy[q->dir]*(s16)q->travel;
                if(q->motion==2){s16 length=q->distance*16,pos=(u16)(q->travel*16/length);lift=pos*(16-pos)*18/64;}
            }
            if(q->embedded||q->remote){tile=REMOTE_ART+((frames/(hz/4))&1)*4;pal=3;}
            else{
                u16 age=hz*FUSE_SECONDS-q->fuse,interval=q->fuse>hz?hz/5:hz/12;
                progress=(age/interval)%4;if(q->fuse<hz/3)progress=3+(age/(hz/15))%2;
                tile=BOMB_ART+progress*4;
            }
            if(q->special)sprite(7+q->owner,X0+x,Y0+y-lift,P_ART,3,2,FALSE,TRUE);
        }
        sprite(i+9,X0+x,Y0+y-lift,tile,pal,2,FALSE,q->active);
    }
    if(endState==5){introSprites();VDP_updateSprites(SAT_COUNT+INTRO_COUNT,DMA_QUEUE);}
    else VDP_updateSprites(SAT_COUNT,DMA_QUEUE);
}
static void hideSprites(void);
static void loadGameArt(void){
    u16 i;
    for(i=0;i<4;i++)PAL_setPalette(i,art_pal[i],CPU);
    VDP_loadTileData(art_data,BASE,ART_TILES,DMA);
    VDP_loadTileData(intro_data,BASE+ART_TILES,INTRO_TILES,DMA);
    VDP_setTextPalette(PAL1);
}
static void startLevel(void){
    u16 x,y,i;
    VDP_setEnable(FALSE);hideSprites();SYS_doVBlankProcess();
    VDP_clearPlane(BG_A,TRUE);VDP_clearPlane(BG_B,TRUE);loadGameArt();
    gamePaused=0;pauseSprites(FALSE);forecastDirty=1;forecastEnabled=0;
    frames=0;seconds=180;secondTick=0;endState=0;doorOpen=0;bombSerial=0;
    for(y=0;y<H;y++)for(x=0;x<W;x++){
        map[y][x]=(!inside(x,y)||(!(x&1)&&!(y&1)))?STONE:FLOOR;
        flames[y][x]=0;links[y][x]=0;hidden[y][x]=0;items[y][x]=0;forecast[y][x]=0;
    }
    for(i=0;i<sizeof(crates)/sizeof(crates[0]);i++)if(map[crates[i][1]][crates[i][0]]==FLOOR)map[crates[i][1]][crates[i][0]]=CRATE;
    for(i=0;i<ITEM_COUNT;i++)hidden[powerCrates[i][1]][powerCrates[i][0]]=i+1;
    for(y=0;y<H;y++)for(x=0;x<W;x++)drawCell(x,y);
    /* Architectural art above the arena, same source sheet. */
    for(x=1;x<39;x+=2)image(BG_B,16,2,2,0,x,3);
    image(BG_B,20,4,4,0,18,3);image(BG_B,36,2,4,0,4,3);image(BG_B,36,2,4,0,34,3);
    image(BG_B,44,2,3,0,10,3);image(BG_B,44,2,3,0,28,3);
    image(BG_B,50,2,3,0,14,3);image(BG_B,50,2,3,0,24,3);
    /* The four original HUD panels, adapted to the display resolution. */
    image(BG_B,226,10,3,1,0,0);image(BG_B,256,10,3,2,11,0);
    image(BG_B,286,10,3,0,22,0);image(BG_B,316,6,3,0,34,0);
    for(i=0;i<2;i++){resetKick(i);actorAt(&player[i],i?17:1,1);player[i].lives=i<partySize?2:0;player[i].alive=i<partySize;player[i].capacity=1;player[i].range=1;}
    for(i=0;i<MAX_BOMBS;i++){bomb[i].active=0;bomb[i].passMask=0;bomb[i].exitMask=0;bomb[i].x=0;bomb[i].y=0;}
    for(i=0;i<5;i++){for(y=0;y<H;y++)for(x=0;x<W;x++)visits[i][y][x]=0;actorAt(&enemy[i],enemyStart[i][0],enemyStart[i][1]);enemy[i].wait=i<2?(u8)(20+i*4):0;enemy[i].dir=(u8)(rng()>>14);}
    oldPad[0]=JOY_readJoypad(JOY_1);oldPad[1]=JOY_readJoypad(JOY_2);
    drawHUD();VDP_setEnable(TRUE);
}
/* All scenes are native tiles, separate from the gameplay VRAM bank.
 * The actual illustrated world is shared by title and campaign, not redrawn. */
static void hideSprites(void){
    u16 i;
    for(i=0;i<SAT_COUNT+INTRO_COUNT;i++)VDP_setSpriteFull(i,-32,-32,SPRITE_SIZE(2,2),0,i==SAT_COUNT+INTRO_COUNT-1?0:i+1);
    VDP_updateSprites(SAT_COUNT+INTRO_COUNT,DMA_QUEUE);
}
static void drawScene(u8 which){
    u16 i,x,y,attr;
    VDP_setEnable(FALSE);hideSprites();SYS_doVBlankProcess();
    VDP_clearPlane(BG_A,TRUE);VDP_clearPlane(BG_B,TRUE);
    for(i=0;i<4;i++)PAL_setPalette(i,scene_pal[i],CPU);
    VDP_loadTileData(scene_map_data,BASE,SCENE_MAP_TILES,DMA);
    VDP_loadTileData(scene_overlays[which],BASE+SCENE_MAP_TILES,scene_overlay_counts[which],DMA);
    VDP_loadTileData(scene_cursor_data,BASE+SCENE_OBJECT_BASE+48,4,DMA);
    for(y=0;y<28;y++)for(x=0;x<40;x++){
        attr=scene_map_attr[y*40+x];
        VDP_setTileMapXY(BG_B,TILE_ATTR_FULL(attr>>13,0,0,0,BASE+(attr&2047)),x,y);
        attr=scene_overlay_maps[which][y*40+x];
        if(attr)VDP_setTileMapXY(BG_A,TILE_ATTR_FULL(3,0,0,0,BASE+SCENE_MAP_TILES+attr),x,y);
    }
    sceneFrame=255;VDP_setEnable(TRUE);
}
static void card(u8 state){
    if(state==8)drawScene(0);
    else if(state==6)drawScene(1);
    else if(state==7)drawScene(2);
    else if(state==3)drawScene(3);
    else if(state==2)drawScene(4);
    else{
        u16 x,y;
        VDP_setEnable(FALSE);hideSprites();SYS_doVBlankProcess();
        VDP_clearPlane(BG_A,TRUE);VDP_clearPlane(BG_B,TRUE);loadGameArt();
        for(x=8;x<32;x+=2){image(BG_B,16,2,2,0,x,5);image(BG_B,16,2,2,0,x,20);}
        for(y=7;y<20;y+=2){image(BG_B,16,2,2,0,8,y);image(BG_B,16,2,2,0,30,y);}
        for(x=0;x<9;x++)image(BG_A,GAMEOVER_ART+x*4,2,2,3,11+x*2,10);
        image(BG_B,PLAYER_DEATH+18,2,3,1,16,14);
        if(partySize==2)image(BG_B,PLAYER_DEATH+42,2,3,2,22,14);
        VDP_drawText("START - TENTAR DE NOVO",9,18);VDP_setEnable(TRUE);
    }
}
static void showCard(u8 state){
    endState=state;screenTick=0;menuChoice=0;card(state);
    oldPad[0]=JOY_readJoypad(JOY_1)|JOY_readJoypad(JOY_2);
}
static void sceneObject(u16 i,s16 x,s16 y,u16 size,u16 tile,bool show){
    VDP_setSpriteFull(i,show?x:-32,show?y:-32,size,TILE_ATTR_FULL(3,1,0,0,BASE+SCENE_OBJECT_BASE+tile),i==4?0:i+1);
}
static void sceneActors(void){
    u16 f=(screenTick/(hz/8))%4;bool mapScreen=endState==3||endState==2;
    if(endState==1)return;
    if(sceneFrame!=f){
        if(mapScreen){
            VDP_loadTileData(scene_small_data[f][0],BASE+SCENE_OBJECT_BASE,6,DMA);
            VDP_loadTileData(scene_small_data[f][1],BASE+SCENE_OBJECT_BASE+24,6,DMA);
        }else{
            VDP_loadTileData(scene_big_data[f][0],BASE+SCENE_OBJECT_BASE,24,DMA);
            VDP_loadTileData(scene_big_data[f][1],BASE+SCENE_OBJECT_BASE+24,24,DMA);
        }
        sceneFrame=f;
    }
    if(mapScreen){
        s16 shift=campaignStage==2?5:0;
        sceneObject(0,44+shift,57,SPRITE_SIZE(2,3),0,TRUE);
        sceneObject(1,62+shift,60,SPRITE_SIZE(2,3),24,partySize==2);
        sceneObject(2,-32,-32,SPRITE_SIZE(2,2),0,FALSE);
        sceneObject(3,-32,-32,SPRITE_SIZE(2,2),0,FALSE);
    }else{
        sceneObject(0,8,156,SPRITE_SIZE(4,4),0,TRUE);
        sceneObject(1,8,188,SPRITE_SIZE(4,2),16,TRUE);
        sceneObject(2,280,156,SPRITE_SIZE(4,4),24,TRUE);
        sceneObject(3,280,188,SPRITE_SIZE(4,2),40,TRUE);
    }
    if(endState==6)sceneObject(4,37+((screenTick/(hz/8))&1)*3,menu_y[menuChoice]-1,SPRITE_SIZE(2,2),48,TRUE);
    else if(endState==7)sceneObject(4,53+((screenTick/(hz/8))&1)*3,player_y[menuChoice]-1,SPRITE_SIZE(2,2),48,TRUE);
    else sceneObject(4,-32,-32,SPRITE_SIZE(2,2),48,FALSE);
    VDP_updateSprites(5,DMA_QUEUE);
}
static void beginIntro(void){
    startLevel();endState=5;screenTick=0;render();
}
static void finishIntro(void){
    endState=0;oldPad[0]=JOY_readJoypad(JOY_1);oldPad[1]=JOY_readJoypad(JOY_2);render();
}
/* Start from a live player pauses. A dead player retains Start to respawn.
 * While paused either controller may resume; synchronize edges on toggles. */
static bool pauseGate(void){
    u16 i,pads[2];bool toggle=FALSE;
    for(i=0;i<2;i++){
        pads[i]=i<partySize?JOY_readJoypad(i?JOY_2:JOY_1):0;
        if((pads[i]&BUTTON_START)&&!(oldPad[i]&BUTTON_START)&&(gamePaused||player[i].alive))toggle=TRUE;
    }
    if(toggle){
        gamePaused=!gamePaused;pauseSprites(gamePaused);VDP_updateSprites(SAT_COUNT,DMA_QUEUE);
    }
    if(gamePaused||toggle){oldPad[0]=pads[0];oldPad[1]=pads[1];return TRUE;}
    return FALSE;
}
int main(bool hardReset){
    u16 i,remaining,pad,pressed;
    (void)hardReset;JOY_init();VDP_setScreenWidth320();
    VDP_setPlaneSize(64,32,TRUE);VDP_setBackgroundColor(0);
    VDP_setTextPlane(BG_A);VDP_setTextPalette(PAL1);VDP_setTextPriority(1);
    hz=SYS_isPAL()?50:60;showCard(8);
    while(TRUE){
        if(endState==5){
            screenTick++;
            if(screenTick>=hz*7/2)finishIntro();
            else render();
        }else if(endState==4){
            Actor *a=&player[exitPlayer];
            if(screenTick<hz/2){if((screenTick&1)==0)a->y--;a->dir=0;a->moving=1;a->walk=(a->walk+1)&15;screenTick++;render();}
            else {campaignStage=2;showCard(2);}
        }else if(endState){
            pad=JOY_readJoypad(JOY_1)|JOY_readJoypad(JOY_2);
            pressed=pad&~oldPad[0];screenTick++;rng();sceneActors();
            if(endState==8){
                if(screenTick>=hz*5/2||(pressed&(BUTTON_START|BUTTON_B)))showCard(6);
            }else if(endState==6||endState==7){
                u8 count=endState==6?4:2;
                if(pressed&BUTTON_UP)menuChoice=(menuChoice+count-1)%count;
                else if(pressed&BUTTON_DOWN)menuChoice=(menuChoice+1)%count;
                if(pressed&(BUTTON_START|BUTTON_B)){
                    if(endState==6&&menuChoice==0)showCard(7);
                    else if(endState==7){partySize=menuChoice+1;showCard(campaignStage==1?3:2);}
                }else if(endState==7&&(pressed&BUTTON_C))showCard(6);
            }else if(endState==3){
                if(pressed&BUTTON_START)beginIntro();
                else if(pressed&BUTTON_C)showCard(7);
            }else if(endState==1&&(pressed&(BUTTON_START|BUTTON_B)))showCard(3);
            else if(endState==2&&(pressed&(BUTTON_C|BUTTON_START)))showCard(6);
            oldPad[0]=pad;
        }else{
            if(pauseGate()){SYS_doVBlankProcess();continue;}
            frames++;
            tickDeaths();controls();
            if(endState==4){render();SYS_doVBlankProcess();continue;}
            bombsUpdate();monsters();updateForecast();
            for(i=0;i<2;i++)if(player[i].alive&&flames[cy(&player[i])][cx(&player[i])])killPlayer(i);
            if(++secondTick>=hz){
                secondTick=0;if(seconds)seconds--;
                if(!seconds){
                    for(i=0;i<2;i++)if(player[i].alive){player[i].inv=0;player[i].shield=0;killPlayer(i);}
                    seconds=180;
                }
                drawHUD();
            }
            remaining=0;for(i=0;i<5;i++)remaining+=enemy[i].alive;
            if(!player[0].lives&&!player[1].lives){if(!dying())showCard(1);}
            else if(!remaining&&!dying()&&!doorOpen){
                doorOpen=1;image(BG_B,OPEN_DOOR,4,4,0,18,3);
            }
            if(!endState)render();
        }
        SYS_doVBlankProcess();
    }
    return 0;
}
