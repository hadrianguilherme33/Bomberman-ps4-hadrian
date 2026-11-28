"""Compile and exercise the actual game collision functions on the CI host."""
import pathlib, subprocess, tempfile
s=pathlib.Path("src/main.c").read_text()
def part(a,b):return s[s.index(a):s.index(b,s.index(a))]
prefix=r'''
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef int16_t s16; typedef uint16_t u16; typedef uint8_t u8; typedef int8_t s8;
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
static u8 map[H][W],flames[H][W];
static u16 hz=60;
'''
defs=part("static const s8 dx","static u8 visits")
helpers=part("static s16 absv","static void image")
blocked=part("static bool blocked","static bool step")
collision=part("static bool overlaps","static u16 playerDeathDuration")
place=part("static bool putBomb","static void collectItem")
tests=r'''
static void reset(void){
 memset(map,0,sizeof map);memset(bomb,0,sizeof bomb);memset(player,0,sizeof player);
 player[0].alive=1;player[0].capacity=3;player[0].range=1;
 player[0].x=80;player[0].y=80;
}
int main(void){
 for(int d=0;d<4;d++){
  reset();assert(putBomb(0));
  for(int n=0;n<16;n++)assert(pixelStep(0,d));
  assert(!bomb[0].passMask);
  int reverse=(d+2)&3,steps=0;
  while(pixelStep(0,reverse)){assert(++steps<=2);}
  assert(!overlaps(player[0].x,player[0].y,80,80));
 }
 reset();assert(putBomb(0));for(int n=0;n<8;n++)assert(pixelStep(0,1));
 assert(bomb[0].exitMask&1);assert(!pixelStep(0,3));
 for(int n=0;n<8;n++)assert(pixelStep(0,1));
 assert(!bomb[0].passMask);
 reset();map[5][4]=STONE;map[4][5]=CRATE;
 player[0].x=79;assert(putBomb(0));
 for(int n=0;n<17;n++)assert(pixelStep(0,1));
 assert(!bomb[0].passMask);assert(!canWalk(0,80,80));
 reset();player[1].alive=1;player[1].x=96;player[1].y=80;
 assert(putBomb(0));assert(!(bomb[0].passMask&2));assert(!canWalk(1,94,80));
 reset();map[6][5]=CRATE;assert(!pixelStep(0,2));assert(player[0].y==80);
 reset();map[5][6]=STONE;assert(pixelStep(0,1));assert(!pixelStep(0,1));
 reset();player[0].x=83;map[6][6]=STONE;
 for(int n=0;n<20;n++)pixelStep(0,2);
 assert(player[0].y>=96);assert(terrainWalk(0,player[0].x,player[0].y));
 reset();assert(putBomb(0));for(int n=0;n<16;n++)assert(pixelStep(0,1));assert(putBomb(0));
 for(int n=0;n<16;n++)assert(pixelStep(0,1));assert(putBomb(0));
 assert(!canWalk(0,95,80));
 /* Every face of a live teammate blocks positive overlap, edge contact is OK. */
 for(int d=0;d<4;d++){
  reset();player[1].alive=1;player[1].x=80+dx[d]*16;player[1].y=80+dy[d]*16;
  for(int k=0;k<4;k++)assert(pixelStep(0,d));
  assert(!pixelStep(0,d));assert(pixelStep(0,(d+2)&3));
 }
 reset();player[1].alive=1;player[1].x=80;player[1].y=80;
 assert(pixelStep(0,1));assert(!pixelStep(0,3)); /* overlapping legacy spawn can escape */
 reset();player[0].x=87;assert(putBomb(0)&&bomb[0].x==5);
 reset();player[0].x=88;assert(putBomb(0)&&bomb[0].x==6);
 reset();player[0].y=88;assert(putBomb(0)&&bomb[0].y==6);
 reset();player[0].x=88;map[5][6]=STONE;assert(!putBomb(0));
 puts("PASS: original bomb exits plus teammate collision and exact center placement");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d)/"collision.c";p.write_text(prefix+defs+helpers+blocked+collision+place+tests)
 exe=pathlib.Path(d)/"collision"
 subprocess.run(["cc","-std=c99","-O2",str(p),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
