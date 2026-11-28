"""Exercise the actual pause edge gate without the console."""
import pathlib,subprocess,tempfile
s=pathlib.Path("src/main.c").read_text()
part=s[s.index("static bool pauseGate"):s.index("int main(bool hardReset)")]
prefix=r'''
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
typedef uint16_t u16;
#define TRUE true
#define FALSE false
#define JOY_1 0
#define JOY_2 1
#define BUTTON_START 128
#define SAT_COUNT 34
#define DMA_QUEUE 0
static u16 pads[2],oldPad[2];
static bool gamePaused,shown;
static unsigned char partySize=2;
static struct {bool alive;} player[2];
static u16 JOY_readJoypad(int i){return pads[i];}
static void pauseSprites(bool b){shown=b;}
static void VDP_updateSprites(int n,int m){}
'''
tests=r'''
int main(void){
 player[0].alive=true;player[1].alive=true;
 assert(!pauseGate());pads[0]=BUTTON_START;assert(pauseGate()&&gamePaused&&shown);
 assert(pauseGate()&&gamePaused);pads[0]=0;assert(pauseGate());
 pads[1]=BUTTON_START;assert(pauseGate()&&!gamePaused&&!shown);assert(!pauseGate());
 pads[1]=0;oldPad[1]=0;player[1].alive=false;pads[1]=BUTTON_START;assert(!pauseGate());
 partySize=1;pads[0]=BUTTON_START;oldPad[0]=0;assert(pauseGate()&&gamePaused);
 pads[0]=0;pads[1]=BUTTON_START;oldPad[1]=0;assert(pauseGate()&&gamePaused);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d)/"pause.c";p.write_text(prefix+part+tests)
 exe=pathlib.Path(d)/"test";subprocess.run(["cc","-std=c99",str(p),"-o",str(exe)],check=True);subprocess.run([str(exe)],check=True)
assert "if(pauseGate()){SYS_doVBlankProcess();continue;}" in s
print("PASS: pause toggle, hold, both controllers, respawn priority, simulation gate")
