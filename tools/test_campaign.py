"""Check the source transition invariants and generated art budget."""
from pathlib import Path
import re
s=Path("src/main.c").read_text()
h=Path("src/scenes.h").read_text()
assert "campaignStage=2;showCard(2);" in s
assert s.count("campaignStage=2")==1
assert "showCard(campaignStage==1?3:2)" in s
assert "partySize=menuChoice+1" in s and "player[i].alive=i<partySize" in s
assert "if(i>=partySize)" in s
assert "if(pressed&BUTTON_START)beginIntro();" in s
assert "screenTick>=hz*5/2)beginIntro()" not in s
assert "if(endState==5)" in s and "screenTick>=hz*7/2)finishIntro()" in s
assert s.index("if(endState==5)",s.index("int main("))<s.index("tickDeaths();controls()",s.index("int main("))
assert s.index("if(pressed&BUTTON_B)putBomb(i)")>s.index("if(pixelStep(i,d))")
assert "#define W 19" in s and "#define H 11" in s and "VDP_setScreenWidth320()" in s
def n(k):return int(re.search(r"#define "+k+r" (\d+)",h)[1])
assert n("SCENE_MAP_TILES")+n("SCENE_OVERLAY_MAX")+52<=1390
assert 1254+n("INTRO_TILES")<=1390
assert "introLine(\"CASTELO\"" in s and "introLine(\"FASE 1/5\"" in s
print("PASS: sequential campaign, solo mode, isolated intro gate, native 320-wide art budget")
