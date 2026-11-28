#include <genesis.h>
#include "art.h"

/* V0.1.1 - Castelo Esquecido. Original extracted art, two local players. */
#define W 19
#define H 11
#define X0 8
#define Y0 40
#define BASE TILE_USER_INDEX
#define PLAYERS 2
#define MONSTERS 5
#define MAX_BOMBS 4
#define NSPR (9+MAX_BOMBS)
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
static u8 hidden[H][W],items[H][W];
static const s8 dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
typedef struct {s16 x,y,tx,ty,sx,sy;u8 jump,paused,dir,moving,alive,lives,wait,walk,capacity,range,runLeft,retreat;u16 credit,inv,death;} Actor;
typedef struct {s16 x,y;u16 fuse;u8 active,passMask,exitMask,owner,range;} Bomb;
static Actor player[2], enemy[5];
static Bomb bomb[MAX_BOMBS];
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
    u16 a,b;for(a=0;a<2;a++)for(b=0;b<2;b++)VDP_setTileMapXY(BG_A,0,1+x*2+a,5+y*2+b);
}
static void drawCell(s16 x,s16 y){
    u16 t=(x+y)&1?4:0;
    if(map[y][x]==STONE)t=(x==0||x==W-1||y==0||y==H-1)?16:8;
    else if(map[y][x]==CRATE)t=12;
    image(BG_B,t,2,2,0,1+x*2,5+y*2);
}
static void drawFlame(s16 x,s16 y){
    image(BG_A,FIREBASE+((frames/5)&1)*64+links[y][x]*4,2,2,3,1+x*2,5+y*2);
}
static void drawHUD(void){
    char num[2]={'0',0}, clock[6]={'0','0',':','0','0',0};
    num[0]='0'+player[0].lives; VDP_drawText(num,8,1);
    num[0]='0'+player[1].lives; VDP_drawText(num,19,1);
    clock[0]='0'+seconds/600;clock[1]='0'+(seconds/60)%10;clock[3]='0'+(seconds%60)/10;clock[4]='0'+seconds%10;
    {u16 k;for(k=0;k<5;k++)image(BG_A,CLOCK_GLYPH+2*(clock[k]==':'?10:clock[k]-'0'),1,2,3,24+k,1);}
}
static void actorAt(Actor *a,s16 x,s16 y){
    a->x=a->tx=x*16;a->y=a->ty=y*16;a->dir=2;a->moving=0;a->alive=1;a->wait=0;a->inv=0;a->death=0;a->credit=0;a->walk=0;a->runLeft=0;a->retreat=0;a->jump=0;a->paused=0;a->sx=a->x;a->sy=a->y;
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
static bool terrainWalk(s16 x,s16 y){
    s16 tx,ty;
    for(ty=(y+1)>>4;ty<=((y+15)>>4);ty++)
        for(tx=(x+1)>>4;tx<=((x+14)>>4);tx++)
            if(!inside(tx,ty)||map[ty][tx]!=FLOOR)return FALSE;
    return TRUE;
}
static bool canWalk(u16 i,s16 x,s16 y){
    Actor *a=&player[i],*b=&player[1-i];
    u16 k;u8 bit=1<<i;
    if(!terrainWalk(x,y))return FALSE;
    for(k=0;k<MAX_BOMBS;k++)if(bomb[k].active){
        Bomb *q=&bomb[k];
        if(!overlaps(x,y,q->x*16,q->y*16))continue;
        if(!(q->passMask&bit))return FALSE;
        if((q->exitMask&bit)&&centerInBomb(x,y,q))return FALSE;
    }
    if(b->alive&&absv(x-b->x)<12&&absv(y-b->y)<12&&
        absv(x-b->x)+absv(y-b->y)<absv(a->x-b->x)+absv(a->y-b->y))return FALSE;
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
static bool pixelStep(u16 i,u8 d){
    Actor *a=&player[i];
    s16 x=a->x+dx[d],y=a->y+dy[d],delta;
    if(!canWalk(i,x,y)){
        /* Align only against terrain; a bomb does not cause side-sliding. */
        if(terrainWalk(x,y))return FALSE;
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
    Actor *a=&player[i];if(!a->alive||a->inv)return;
    a->alive=0;a->moving=0;a->death=playerDeathDuration();{u16 k;for(k=0;k<MAX_BOMBS;k++)bomb[k].passMask&=~(1<<i);}if(a->lives)a->lives--;drawHUD();
}
static void drawItem(s16 x,s16 y){
    if(items[y][x]&&items[y][x]<=ITEM_COUNT&&!flames[y][x]){
        u16 offset=(items[y][x]-1)*4;
        image(BG_B,ITEM_ART+offset,2,2,3,1+x*2,5+y*2);
        image(BG_A,ITEM_TOP+offset,2,2,1,1+x*2,5+y*2);
    }
}
static void blast(s16 x,s16 y,u8 mask){
    if(items[y][x])drawCell(x,y);
    flames[y][x]=(u8)(hz/2);links[y][x]|=mask;drawFlame(x,y);
}
static void explode(u16 i){
    s16 x,y,nx,ny;u16 d,j,k;u8 mask=0,reach[4],r;
    if(!bomb[i].active)return;
    x=bomb[i].x;y=bomb[i].y;r=bomb[i].range;bomb[i].active=0;
    /* Compute reach before clearing crates or triggering other bombs. */
    for(d=0;d<4;d++){
        reach[d]=0;
        for(k=1;k<=r;k++){
            nx=x+dx[d]*k;ny=y+dy[d]*k;
            if(!inside(nx,ny)||map[ny][nx]==STONE)break;
            reach[d]=k;
            if(map[ny][nx]==CRATE)break;
        }
        if(reach[d])mask|=1<<d;
    }
    blast(x,y,mask);
    for(d=0;d<4;d++)for(k=1;k<=reach[d];k++){
        nx=x+dx[d]*k;ny=y+dy[d]*k;
        if(map[ny][nx]==CRATE){
            map[ny][nx]=FLOOR;items[ny][nx]=hidden[ny][nx];hidden[ny][nx]=0;drawCell(nx,ny);
        }
        blast(nx,ny,(1<<((d+2)&3))|(k<reach[d]?(1<<d):0));
        /* Chain reaction is handled by the update pass after all blasts. */
    }
    for(j=0;j<MAX_BOMBS;j++)if(bomb[j].active&&flames[bomb[j].y][bomb[j].x])explode(j);
}
static void bombsUpdate(void){
    u16 i;s16 x,y;
    for(y=1;y<H-1;y++)for(x=1;x<W-1;x++)if(flames[y][x]){
        if(!--flames[y][x]){links[y][x]=0;clearCell(x,y);drawItem(x,y);}
        else if(frames%5==0)drawFlame(x,y);
    }
    for(i=0;i<MAX_BOMBS;i++)if(bomb[i].active){
        if(flames[bomb[i].y][bomb[i].x]||!--bomb[i].fuse)explode(i);
    }
}
static bool putBomb(u16 i){
    s16 x=cx(&player[i]),y=cy(&player[i]);u16 k,j,used=0,slot=MAX_BOMBS;
    if(blocked(x,y)||flames[y][x])return FALSE;
    for(k=0;k<MAX_BOMBS;k++){
        if(bomb[k].active){if(bomb[k].owner==i)used++;}
        else if(slot==MAX_BOMBS)slot=k;
    }
    if(used>=player[i].capacity||slot==MAX_BOMBS)return FALSE;
    bomb[slot].x=x;bomb[slot].y=y;bomb[slot].active=1;
    bomb[slot].owner=i;bomb[slot].range=player[i].range;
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
    if(item==1)a->capacity++;
    else if(item==2)a->range++;
    items[y][x]=0;clearCell(x,y);drawCell(x,y);
}
static void controls(void){
    u16 i;
    for(i=0;i<2;i++){
        Actor *a=&player[i];u16 pad=JOY_readJoypad(i?JOY_2:JOY_1),pressed=pad&~oldPad[i];
        if(!a->alive){
            if(!a->death&&a->lives&&(pressed&BUTTON_START)){
                s16 x=i?17:1,y=1;
                if(!blocked(x,y)&&!flames[y][x]){actorAt(a,x,y);a->inv=hz*10;}
            }
            oldPad[i]=pad;continue;
        }
        if(a->inv)a->inv--;
        if(pressed&(BUTTON_A|BUTTON_B|BUTTON_C))putBomb(i);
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
                if(!(pad&oldPad[i]&(BUTTON_UP|BUTTON_RIGHT|BUTTON_DOWN|BUTTON_LEFT)))a->credit=hz*10-PLAYER_SPEED*10;
                a->dir=d;a->credit+=PLAYER_SPEED*10;
                while(a->credit>=hz*10){
                    a->credit-=hz*10;
                    if(pixelStep(i,d))a->moving=1;
                    else {a->credit=0;break;}
                }
                if(a->credit||a->moving)a->moving=1;
            }else a->credit=0;
        }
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
/* Choose from ALL reachable neighbours. Prefer less-visited tiles, with
 * a random weight and a soft penalty for immediate reversal. No hunting. */
static bool chooseEnemy(u16 i){
    Actor *a=&enemy[i];
    s16 x=a->x>>4,y=a->y>>4,nx,ny;
    u16 weights[4],total=0,roll,w,k;
    u8 d;
    if(i>=2){
        u8 forward=a->dir,reverse=(forward+2)&3,side=(forward+1)&3,other=(forward+3)&3;
        if(!enemyBlocked(i,x+dx[forward],y+dy[forward]))return enemyStep(i,forward,1);
        if(rng()&0x100){u8 tmp=side;side=other;other=tmp;}
        if(!enemyBlocked(i,x+dx[side],y+dy[side]))return enemyStep(i,side,1);
        if(!enemyBlocked(i,x+dx[other],y+dy[other]))return enemyStep(i,other,1);
        if(!enemyBlocked(i,x+dx[reverse],y+dy[reverse]))return enemyStep(i,reverse,1);
        return FALSE;
    }
    for(d=0;d<4;d++){
        nx=x+dx[d];ny=y+dy[d];weights[d]=0;
        if(enemyBlocked(i,nx,ny))continue;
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
static void monsters(void){
    u16 i,j;
    for(i=0;i<MONSTERS;i++){
        Actor *a=&enemy[i];if(!a->alive)continue;
        if(!a->moving){
            if(a->wait)a->wait--;
            else{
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
        for(j=0;j<2;j++)if(player[j].alive&&absv(player[j].x-a->x)<8&&absv(player[j].y-a->y)<8)killPlayer(j);
    }
}
static void sprite(u16 i,s16 x,s16 y,u16 tile,u16 p,u8 h,bool flip,bool show){
    VDP_setSpriteFull(i,show?x:-32,show?y:-32,SPRITE_SIZE(2,h),TILE_ATTR_FULL(p,1,0,flip,BASE+tile),i==NSPR-1?0:i+1);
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
            u16 f=a->moving?(a->walk/4)%4:0;
            t=NEW_PLAYER+(a->dir*4+f)*6;
        }
        sprite(i,X0+a->x,Y0+a->y-8,t,i+1,3,flip,visible);
        {
            bool ghost=a->death&&elapsed>=hz*4/5&&elapsed<hz*21/10;
            u16 rise=ghost?elapsed-hz*4/5:0;
            u16 f=ghost?rise*4/(hz*13/10):0;if(f>3)f=3;
            sprite(7+MAX_BOMBS+i,X0+a->x,Y0+a->y-14-(s16)(rise*22/hz),NEW_PLAYER+(24+f)*6,1,3,FALSE,ghost);
        }
    }
    for(i=0;i<5;i++){
        s16 lift=0;a=&enemy[i];
        if(i<2){
            if(a->death)t=SLIME_DEATH+deathFrame(a)*4;
            else if(a->moving&&!a->paused){
                /* Height follows a parabola over the actual 16px travelled.
                 * Compress at takeoff/landing; retain the airborne sprite at the apex. */
                s16 rem=absv(a->tx-a->x)+absv(a->ty-a->y),length=a->jump?32:16;
                s16 pos=(length-rem)*16/length;
                if(pos<0)pos=0;if(pos>16)pos=16;
                lift=(pos*(16-pos)*(a->jump?18:5)+32)/64;
                t=pos<=2||pos>=14?148:pos<=4||pos>=12?SLIME_EXTRA:pos<=5||pos>=11?156:pos<=6||pos>=10?SLIME_EXTRA+4:152;
            }else{
                t=a->paused?144:a->wait>0&&a->wait<=hz/12?148:a->wait>0&&a->wait<=hz/6?SLIME_EXTRA+8:144;
            }
            sprite(i+2,X0+a->x,Y0+a->y-lift,t,3,2,a->dir==3,a->alive||a->death);
        }else{
            t=a->death?SKELETON_DEATH+deathFrame(a)*6:160+(a->moving&&!a->paused?((16-absv(a->tx-a->x)-absv(a->ty-a->y))/5%3)*6:0);
            sprite(i+2,X0+a->x,Y0+a->y-8,t,3,3,a->dir==3,a->alive||a->death);
        }
    }
    for(i=0;i<MAX_BOMBS;i++){
        u16 progress=0;if(bomb[i].active){u16 age=hz*FUSE_SECONDS-bomb[i].fuse;u16 interval=bomb[i].fuse>hz?hz/5:hz/12;progress=(age/interval)%4;if(bomb[i].fuse<hz/3)progress=3+(age/(hz/15))%2;}
        sprite(i+7,X0+bomb[i].x*16,Y0+bomb[i].y*16,BOMB_ART+progress*4,1,2,FALSE,bomb[i].active);
    }
    VDP_updateSprites(NSPR,DMA_QUEUE);
}
static void startLevel(void){
    u16 x,y,i;
    VDP_clearPlane(BG_A,TRUE);VDP_clearPlane(BG_B,TRUE);
    frames=0;seconds=180;secondTick=0;endState=0;doorOpen=0;
    for(y=0;y<H;y++)for(x=0;x<W;x++){
        map[y][x]=(!inside(x,y)||(!(x&1)&&!(y&1)))?STONE:FLOOR;
        flames[y][x]=0;links[y][x]=0;hidden[y][x]=0;items[y][x]=0;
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
    for(i=0;i<2;i++){actorAt(&player[i],i?17:1,1);player[i].lives=2;player[i].capacity=1;player[i].range=1;}
    for(i=0;i<MAX_BOMBS;i++){bomb[i].active=0;bomb[i].passMask=0;bomb[i].exitMask=0;bomb[i].x=0;bomb[i].y=0;}
    for(i=0;i<5;i++){for(y=0;y<H;y++)for(x=0;x<W;x++)visits[i][y][x]=0;actorAt(&enemy[i],enemyStart[i][0],enemyStart[i][1]);enemy[i].wait=i<2?(u8)(20+i*4):0;enemy[i].dir=(u8)(rng()>>14);}
    oldPad[0]=JOY_readJoypad(JOY_1);oldPad[1]=JOY_readJoypad(JOY_2);
    drawHUD();
}
/* Intermission cards use the game's own graphics, not ripped assets. */
static void hideSprites(void){
    u16 i;for(i=0;i<NSPR;i++)sprite(i,-32,-32,0,0,2,FALSE,FALSE);
    VDP_updateSprites(NSPR,DMA_QUEUE);
}
static void card(u8 state){
    u16 x,y;
    VDP_clearPlane(BG_A,TRUE);VDP_clearPlane(BG_B,TRUE);hideSprites();
    for(x=8;x<32;x+=2){image(BG_B,16,2,2,0,x,5);image(BG_B,16,2,2,0,x,20);}
    for(y=7;y<20;y+=2){image(BG_B,16,2,2,0,8,y);image(BG_B,16,2,2,0,30,y);}
    if(state==3){
        VDP_drawText("CASTELO ESQUECIDO",12,7);
        for(y=9;y<17;y+=2)for(x=10;x<30;x+=2)image(BG_B,16,2,2,0,x,y);
        image(BG_B,36,2,4,0,11,10);image(BG_B,36,2,4,0,27,10);
        image(BG_B,50,2,3,0,14,10);image(BG_B,50,2,3,0,24,10);
        image(BG_B,44,2,3,0,16,12);image(BG_B,44,2,3,0,22,12);
        image(BG_B,20,4,4,0,18,13);
        VDP_drawText("CASTELO 1/5",14,18);
        VDP_drawText("FASE 1-1",16,19);
        VDP_drawText("START",17,23);
    }else if(state==1){
        for(x=0;x<9;x++)image(BG_A,GAMEOVER_ART+x*4,2,2,3,11+x*2,10);
        image(BG_B,PLAYER_DEATH+18,2,3,1,16,14);
        image(BG_B,PLAYER_DEATH+42,2,3,2,22,14);
        VDP_drawText("START - TENTAR DE NOVO",9,18);
    }else{
        VDP_drawText("PORTA ATRAVESSADA",11,9);
        VDP_drawText("FASE 1-1 CONCLUIDA",11,12);
        VDP_drawText("CASTELO 2/5 - FASE 1-2",9,15);
        VDP_drawText("EM DESENVOLVIMENTO",11,17);
        VDP_drawText("START - REINICIAR",11,19);
    }
}
static void showCard(u8 state){
    endState=state;screenTick=0;card(state);
    oldPad[0]=JOY_readJoypad(JOY_1)|JOY_readJoypad(JOY_2);
}
int main(bool hardReset){
    u16 i,remaining,pad;
    (void)hardReset;JOY_init();VDP_setScreenWidth320();
    VDP_setPlaneSize(64,32,TRUE);VDP_setBackgroundColor(0);
    for(i=0;i<4;i++)PAL_setPalette(i,art_pal[i],CPU);
    VDP_loadTileData(art_data,BASE,ART_TILES,DMA);
    VDP_setTextPlane(BG_A);VDP_setTextPalette(PAL1);VDP_setTextPriority(1);
    hz=SYS_isPAL()?50:60;showCard(3);
    while(TRUE){
        if(endState==4){
            Actor *a=&player[exitPlayer];
            if(screenTick<hz/2){if((screenTick&1)==0)a->y--;a->dir=0;a->moving=1;a->walk=(a->walk+1)&15;screenTick++;render();}
            else showCard(2);
        }else if(endState){
            pad=JOY_readJoypad(JOY_1)|JOY_readJoypad(JOY_2);
            screenTick++;rng();
            if(endState==3){
                if(screenTick>=hz*2||((pad&BUTTON_START)&&!(oldPad[0]&BUTTON_START)))startLevel();
                else oldPad[0]=pad;
            }else if((pad&BUTTON_START)&&!(oldPad[0]&BUTTON_START))showCard(3);
            else oldPad[0]=pad;
        }else{
            frames++;
            tickDeaths();controls();
            if(endState==4){render();SYS_doVBlankProcess();continue;}
            bombsUpdate();monsters();
            for(i=0;i<2;i++)if(player[i].alive&&flames[cy(&player[i])][cx(&player[i])])killPlayer(i);
            if(++secondTick>=hz){
                secondTick=0;if(seconds)seconds--;
                if(!seconds){
                    for(i=0;i<2;i++)if(player[i].alive){player[i].inv=0;killPlayer(i);}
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
