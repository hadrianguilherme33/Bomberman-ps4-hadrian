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
f=s[s.index("static void collectItem"):s.index("static void controls")]
prefix="""
#include <stdint.h>
#include <assert.h>
typedef uint8_t u8;typedef uint16_t u16;typedef int16_t s16;
typedef struct {u8 capacity,range; s16 x,y;} Actor;
static Actor player[2];
static u8 items[11][19],flames[11][19];
static int clears,draws;
static s16 cx(Actor *a){return a->x;} static s16 cy(Actor *a){return a->y;}
static void clearCell(s16 x,s16 y){clears++;}
static void drawCell(s16 x,s16 y){draws++;}
"""
tests="""
int main(void){
 player[0].capacity=player[0].range=player[1].capacity=player[1].range=1;
 player[0].x=3;player[0].y=1;
 for(int item=1;item<=15;item++){
  items[1][3]=item; collectItem(0);assert(items[1][3]==0);
  assert(player[0].capacity==2);assert(player[0].range==(item>=2?2:1));
  assert(player[1].capacity==1&&player[1].range==1);
 }
 assert(clears==15&&draws==15);
 items[1][3]=1;flames[1][3]=1;collectItem(0);assert(items[1][3]==1);
 return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d)/"test.c";p.write_text(prefix+f+tests)
 exe=pathlib.Path(d)/"test";subprocess.run(["cc","-std=c99",str(p),"-o",str(exe)],check=True);subprocess.run([str(exe)],check=True)
print("PASS: 15 distinct existing crates, only items 1 and 2 modify collecting player, flame protection and floor restoration")
