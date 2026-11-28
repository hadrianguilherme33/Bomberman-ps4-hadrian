"""Validate the actual crate data and collectItem implementation."""
import re,pathlib,subprocess,tempfile
s=pathlib.Path("src/main.c").read_text()
def pairs(name):
    m=re.search(r"static const u8 "+name+r"\[[^;]+?=\{(.*?)\};",s,re.S)
    assert m,name
    return [tuple(map(int,p)) for p in re.findall(r"\{(\d+),(\d+)\}",m.group(1))]
crates=pairs("crates")
powers=pairs("powerCrates")
assert len(powers)==len(set(powers))==15
assert all(p in crates for p in powers)
assert all(not (x%2==0 and y%2==0) for x,y in powers)
assert "hidden[powerCrates[i][1]][powerCrates[i][0]]=i+1" in s
def part(a,b):return s[s.index(a):s.index(b,s.index(a))]
prefix=r'''
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t u8;typedef uint16_t u16;typedef int16_t s16;typedef int8_t s8;
#define TRUE true
#define FALSE false
#define W 19
#define H 11
#define MAX_BOMBS 16
#define MONSTERS 5
#define FLOOR 0
#define STONE 1
#define CRATE 2
#define FUSE_SECONDS 2
#define SHADE_ART 1096
#define BG_A 0
static u8 map[H][W],flames[H][W],links[H][W],items[H][W],hidden[H][W],forecast[H][W];
static u16 hz=60,frames,seconds=180;
static int clears,draws;
static void clearCell(s16 x,s16 y){clears++;forecast[y][x]=0;}
static void drawCell(s16 x,s16 y){draws++;}
static void drawHUD(void){}
static void drawFlame(s16 x,s16 y){}
static void drawItem(s16 x,s16 y){}
static void image(int a,int b,int c,int d,int e,int f,int g){}
'''
f=part("static const s8 dx","static u8 visits")+part("static s16 absv","static void image")+part("static bool blocked","static bool step")+part("static bool overlaps","static u16 playerDeathDuration")+part("static u16 playerDeathDuration","static void drawItem")+part("static void blast","static void controls")
tests=r'''
static void reset(void){
 memset(map,0,sizeof map);memset(bomb,0,sizeof bomb);memset(player,0,sizeof player);memset(enemy,0,sizeof enemy);memset(kickIntent,0,sizeof kickIntent);
 memset(items,0,sizeof items);memset(hidden,0,sizeof hidden);memset(flames,0,sizeof flames);memset(links,0,sizeof links);memset(forecast,0,sizeof forecast);
 player[0].capacity=player[0].range=player[1].capacity=player[1].range=1;
 player[0].alive=1;player[0].x=80;player[0].y=80;player[0].lives=2;seconds=180;bombSerial=0;forecastDirty=1;forecastEnabled=0;
}
int main(void){
 reset();
 for(int item=1;item<=15;item++){items[5][5]=item;collectItem(0);assert(!items[5][5]);}
 assert(player[0].capacity==2&&player[0].range==2&&player[0].speed==1&&player[0].shield&&player[0].lives==3&&player[0].inv==480&&seconds==210);
 assert(player[1].capacity==1&&player[1].range==1&&!player[1].abilities);
 for(int n=4;n<=10;n++)if(n!=6)assert(HAS(&player[0],n));assert(!HAS(&player[0],6)&&HAS(&player[0],15));
 reset();player[0].capacity=8;player[0].abilities=POWER(6);
 assert(putBomb(0));player[0].x=128;assert(putBomb(0));
 detonateOldest(0);assert(!bomb[0].active&&bomb[1].active);
 player[0].x=176;assert(putBomb(0));assert(bomb[0].remote);
 detonateOldest(0);assert(!bomb[1].active&&bomb[0].active);
 for(int i=0;i<180;i++)bombsUpdate();assert(bomb[0].active);
 detonateOldest(0);assert(!bomb[0].active);
 reset();player[0].abilities=POWER(4)|POWER(8);
 bomb[0].active=1;bomb[0].x=6;bomb[0].y=5;bomb[0].fuse=120;
 assert(pixelStep(0,1));assert(!pixelStep(0,1));
 for(int k=0;k<5;k++){assert(kickInput(0,1,k==0));assert(!bomb[0].motion);}
 assert(kickInput(0,1,0));assert(bomb[0].motion==1&&bomb[0].x==7);
 for(int k=0;k<11;k++)moveBomb(&bomb[0]);assert(bomb[0].travel==14);
 moveBomb(&bomb[0]);assert(bomb[0].x==8&&bomb[0].motion==1);
 /* All four directions from the top: require a fresh direction and hold. */
 for(int d=0;d<4;d++){
  reset();player[0].abilities=POWER(4);assert(putBomb(0));
  assert(!kickInput(0,d,0));assert(!bomb[0].motion);
  for(int k=0;k<5;k++){assert(kickInput(0,d,k==0));assert(!bomb[0].motion);}
  assert(kickInput(0,d,0));assert(bomb[0].motion==1&&bomb[0].x==5+dx[d]&&bomb[0].y==5+dy[d]);
  reset();player[0].abilities=POWER(5);player[0].dir=d;assert(putBomb(0));punchBomb(0);
  assert(bomb[0].motion==2&&bomb[0].x==5+3*dx[d]&&bomb[0].y==5+3*dy[d]);
 }
 reset();player[0].abilities=POWER(4);bomb[0].active=1;bomb[0].x=6;bomb[0].y=5;
 player[0].x=81;player[0].y=85;assert(!kickInput(0,1,1));assert(!bomb[0].motion);
 player[0].y=80;assert(kickInput(0,1,1));assert(kickInput(0,1,0));resetKick(0);
 for(int k=0;k<5;k++){assert(kickInput(0,1,0));assert(!bomb[0].motion);}
 assert(kickInput(0,1,0));assert(bomb[0].motion);
 reset();hz=50;player[0].abilities=POWER(4);assert(putBomb(0));
 for(int k=0;k<4;k++){assert(kickInput(0,1,k==0));assert(!bomb[0].motion);}
 assert(kickInput(0,1,0));assert(bomb[0].motion);hz=60;
 reset();player[0].abilities=POWER(4)|POWER(8);bomb[0].active=1;bomb[0].x=6;bomb[0].y=5;map[5][7]=STONE;
 for(int k=0;k<16;k++)assert(pixelStep(0,1));assert(bomb[0].x==6&&!bomb[0].motion);
 reset();player[0].abilities=POWER(5);player[0].dir=1;bomb[0].active=1;bomb[0].x=6;bomb[0].y=5;bomb[0].fuse=120;map[5][7]=STONE;
 punchBomb(0);assert(bomb[0].motion==2&&bomb[0].x==9&&bomb[0].distance==3);
 for(int k=0;k<22;k++)bombsUpdate();assert(bomb[0].motion==2);bombsUpdate();assert(!bomb[0].motion&&bomb[0].x==9&&bomb[0].fuse==97);
 reset();map[5][6]=CRATE;hidden[5][6]=3;map[5][8]=CRATE;
 assert(blastReach(5,5,1,8,0)==1);assert(blastReach(5,5,1,1,1)==2);
 assert(putBomb(0));bomb[0].pierce=1;explode(0);assert(items[5][6]==3&&flames[5][7]&&map[5][8]==CRATE);
 assert(flames[5][6]==33);for(int i=0;i<32;i++)bombsUpdate();assert(flames[5][6]==1);bombsUpdate();assert(items[5][6]==3&&!flames[5][6]);blast(6,5,0);assert(!items[5][6]);
 reset();player[0].abilities=POWER(9)|POWER(15);player[0].capacity=2;assert(putBomb(0));assert(bomb[0].special&&bomb[0].range==W);
 player[0].x=128;assert(putBomb(0));assert(!bomb[1].special);updateForecast();assert(forecast[5][10]&&!forecastDirty);updateForecast();assert(!forecastDirty);player[0].abilities=0;updateForecast();assert(!forecast[5][10]);
 reset();player[0].shield=1;killPlayer(0);assert(player[0].alive&&!player[0].shield&&player[0].inv==120);
 player[0].inv=0;player[0].abilities=POWER(7);player[0].speed=3;killPlayer(0);assert(!player[0].alive&&!player[0].abilities&&!player[0].speed);
 reset();player[0].abilities=POWER(7);map[5][6]=CRATE;for(int k=0;k<16;k++)assert(pixelStep(0,1));assert(!putBomb(0));
 reset();player[0].capacity=3;items[5][5]=6;collectItem(0);assert(putBomb(0));
 for(int k=0;k<16;k++)assert(pixelStep(0,1));
 for(int k=0;k<16;k++)assert(pixelStep(0,3));
 assert(bomb[0].remote&&bomb[0].embedded);
 player[0].x=128;items[5][8]=9;collectItem(0);
 assert(!HAS(&player[0],6)&&HAS(&player[0],9)&&bomb[0].remote);
 assert(putBomb(0)&&bomb[1].special&&!bomb[1].remote);
 player[0].x=176;items[5][11]=6;collectItem(0);
 assert(!HAS(&player[0],9)&&HAS(&player[0],6)&&bomb[1].special);
 assert(putBomb(0)&&bomb[2].remote&&!bomb[2].special);
 detonateOldest(0);assert(!bomb[0].active&&bomb[2].active);
 reset();bomb[0].active=1;bomb[0].remote=1;bomb[0].embedded=1;bomb[0].x=6;bomb[0].y=5;
 for(int k=0;k<16;k++)assert(pixelStep(0,1));assert(!putBomb(0));
 reset();hz=50;blast(5,5,0);assert(flames[5][5]==28);hz=60;
 puts("PASS: powers, kick windup at PAL/NTSC, centered contact, cancellation, underfoot kick/punch in four directions, 80px/s kick, 128px/s punch, prior regressions");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d)/"test.c";p.write_text(prefix+f+tests)
 exe=pathlib.Path(d)/"test";subprocess.run(["cc","-std=c99",str(p),"-o",str(exe)],check=True);subprocess.run([str(exe)],check=True)
print("PASS: 15 distinct existing crates and real power logic")
