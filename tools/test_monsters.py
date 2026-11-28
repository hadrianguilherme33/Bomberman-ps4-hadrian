"""Host tests exercise the actual enemy movement functions."""
import pathlib,subprocess,tempfile
s=pathlib.Path("src/main.c").read_text()
def part(a,b):return s[s.index(a):s.index(b,s.index(a))]
prefix=r'''
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef int16_t s16;typedef uint16_t u16;typedef uint8_t u8;typedef int8_t s8;
#define TRUE true
#define FALSE false
#define W 19
#define H 11
#define MONSTERS 5
#define MAX_BOMBS 16
#define FLOOR 0
#define STONE 1
#define CRATE 2
#define SLIME_SPEED 20
#define NEW_PLAYER 740
#define SLIME_EXTRA 606

#define SKELETON_SPEED 180
static u8 map[H][W],flames[H][W];
static u16 hz=60,seed=0x5a17;
'''
defs=part("static const s8 dx","static u16 oldPad")
helpers=part("static u16 rng","static void image")
basic=part("static void actorAt","/* Collision uses")
overlap=part("static bool overlaps","static bool centerInBomb")
logic=part("static s16 bombGroundX","static void explode")+part("static bool enemyReserved","static void sprite")
stub="static u16 deathDuration(void){return 48;} static void killPlayer(u16 i){player[i].alive=0;}\n"
tests=r'''
static void reset(void){
 memset(map,0,sizeof map);memset(bomb,0,sizeof bomb);memset(enemy,0,sizeof enemy);memset(player,0,sizeof player);
 memset(visits,0,sizeof visits);memset(flames,0,sizeof flames);
}
static void trap(void){
 actorAt(&enemy[0],5,5);
 map[4][5]=STONE;map[6][5]=STONE;map[5][4]=CRATE;
 bomb[0].active=1;bomb[0].x=6;bomb[0].y=5;
}
int main(void){
 reset();actorAt(&enemy[2],5,5);actorAt(&enemy[3],7,5);
 assert(enemyStep(2,1,1));assert(!enemyStep(3,3,1));
 for(int t=0;t<60;t++){monsters();assert(!overlaps(enemy[2].x,enemy[2].y,enemy[3].x,enemy[3].y)|| (absv(enemy[2].x-enemy[3].x)>=16||absv(enemy[2].y-enemy[3].y)>=16));}
 reset();trap();enemy[0].wait=5;
 for(int t=0;t<5;t++){monsters();assert(!enemy[0].moving);}
 monsters();assert(enemy[0].jump&&enemy[0].tx==112);
 for(int t=0;t<120&&enemy[0].moving;t++)monsters();
 assert(!enemy[0].moving&&enemy[0].x==112);
 reset();trap();map[5][7]=CRATE;monsters();assert(!enemy[0].moving&&enemy[0].paused);
 reset();trap();bomb[1].active=1;bomb[1].x=7;bomb[1].y=5;assert(!slimeEscape(0));
 reset();trap();actorAt(&enemy[2],7,5);assert(!slimeEscape(0));
 reset();actorAt(&enemy[2],5,5);assert(enemyStep(2,1,1));move(&enemy[2],600);
 bomb[0].active=1;bomb[0].x=6;bomb[0].y=5;bomb[1].active=1;bomb[1].x=5;bomb[1].y=5;
 s16 x=enemy[2].x;for(int t=0;t<10;t++){monsters();assert(enemy[2].x==x&&enemy[2].paused&&enemy[2].dir==1);}
 bomb[1].active=0;for(int t=0;t<60&&enemy[2].moving;t++)monsters();assert(enemy[2].x==80&&!enemy[2].moving);
 reset();actorAt(&enemy[0],5,5);actorAt(&player[0],7,5);u8 d=0;
 assert(enemyPath(0,7,5,2,false,&d)==2&&d==1);
 assert(enemyPath(0,8,5,2,false,&d)==-1);
 map[5][6]=STONE;assert(enemyPath(0,7,5,2,false,&d)==-1);
 assert(enemyPath(0,7,5,4,false,&d)==4&&d!=1);
 reset();actorAt(&enemy[0],5,5);actorAt(&player[0],8,5);
 enemy[0].track=0;assert(!trackEnemy(0,false));
 reset();actorAt(&enemy[2],5,5);actorAt(&player[0],9,5);actorAt(&player[1],5,7);
 enemy[2].track=1;assert(trackEnemy(2,false)&&enemy[2].dir==2&&enemy[2].targetY==7);
 reset();actorAt(&enemy[0],5,5);actorAt(&player[0],7,5);enemy[0].track=1;
 assert(trackEnemy(0,false)&&enemy[0].dir==1&&enemy[0].track==60);
 reset();actorAt(&enemy[2],5,5);enemy[2].track=60;enemy[2].targetX=7;enemy[2].targetY=5;
 assert(trackEnemy(2,false)&&enemy[2].dir==1);
 reset();actorAt(&enemy[2],5,5);bomb[0].active=1;bomb[0].x=7;bomb[0].y=5;bomb[0].range=2;bomb[0].fuse=30;
 buildEnemyDanger();assert(enemyDanger[5][5]);assert(escapeDanger(2)&&enemy[2].dir!=1&&enemy[2].dir!=3);
 reset();actorAt(&enemy[2],5,5);actorAt(&player[0],5,5);
 assert(pixelContact(2,&player[0]));player[0].x=96;assert(!pixelContact(2,&player[0]));
 player[0].x=80;player[0].y=112;assert(!pixelContact(2,&player[0]));
 for(int row=0;row<24;row++)for(int x=0;x<16;x++)assert(!!(maskRow(160,row,true)&(1<<x))==!!(maskRow(160,row,false)&(1<<(15-x))));
 puts("PASS: pixel contact, mirror, reservations, original movement, bounded radar, obstacle routing, nearest player, memory and danger");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d)/"test.c";p.write_text(prefix+pathlib.Path("src/collision_masks.h").read_text()+defs+helpers+basic+overlap+stub+logic+tests)
 exe=pathlib.Path(d)/"test";subprocess.run(["cc","-std=c99","-O2",str(p),"-o",str(exe)],check=True);subprocess.run([str(exe)],check=True)
