"""Headless Genesis Plus GX libretro smoke test of the actual compiled ROM."""
from ctypes import *
from pathlib import Path
from PIL import Image,ImageChops,ImageStat
import sys,struct
core=CDLL(sys.argv[1])
ROM=Path("out/rom.bin").resolve()
rom=ROM.read_bytes();buffer=create_string_buffer(rom)
class GameInfo(Structure):
    _fields_=[("path",c_char_p),("data",c_void_p),("size",c_size_t),("meta",c_char_p)]
ENV=CFUNCTYPE(c_bool,c_uint,c_void_p)
VIDEO=CFUNCTYPE(None,c_void_p,c_uint,c_uint,c_size_t)
AUDIO=CFUNCTYPE(None,c_int16,c_int16)
BATCH=CFUNCTYPE(c_size_t,POINTER(c_int16),c_size_t)
POLL=CFUNCTYPE(None)
INPUT=CFUNCTYPE(c_int16,c_uint,c_uint,c_uint,c_uint)
fmt=0;last=None;pads=[0,0]
dirname=create_string_buffer(str(Path.cwd()).encode())
@ENV
def env(cmd,ptr):
    global fmt
    cmd &= 65535
    if cmd==10:
        fmt=cast(ptr,POINTER(c_int))[0];return fmt in (0,1,2)
    if cmd in (9,31):
        cast(ptr,POINTER(c_char_p))[0]=cast(dirname,c_char_p);return True
    if cmd in (3,17,51):
        if ptr:cast(ptr,POINTER(c_bool))[0]=(cmd!=17)
        return True
    if cmd==39:
        cast(ptr,POINTER(c_uint))[0]=0;return True
    if cmd==47:
        cast(ptr,POINTER(c_int))[0]=3;return True
    if cmd==50:
        cast(ptr,POINTER(c_float))[0]=60.;return True
    return cmd in (11,16,18,32,35,37)
@VIDEO
def video(ptr,w,h,pitch):
    global last
    if ptr and ptr != c_void_p(-1).value and w and h:
        last=(string_at(ptr,pitch*h),w,h,pitch,fmt)
@AUDIO
def audio(l,r):pass
@BATCH
def batch(p,n):return n
@POLL
def poll():pass
@INPUT
def inp(port,device,index,id):
    if port>=2 or device&255!=1:return 0
    if id==256:return c_int16(pads[port]).value
    return int(bool(pads[port]&(1<<id))) if id<16 else 0
for name,cb in (("environment",env),("video_refresh",video),("audio_sample",audio),("audio_sample_batch",batch),("input_poll",poll),("input_state",inp)):
    fn=getattr(core,"retro_set_"+name);fn.argtypes=[type(cb)];fn(cb)
core.retro_load_game.argtypes=[POINTER(GameInfo)];core.retro_load_game.restype=c_bool
core.retro_set_controller_port_device.argtypes=[c_uint,c_uint]
core.retro_init()
assert core.retro_load_game(byref(GameInfo(str(ROM).encode(),cast(buffer,c_void_p),len(rom),None))),"Emulator refused ROM"
core.retro_set_controller_port_device(0,1);core.retro_set_controller_port_device(1,1)
def run(n,p0=0,p1=0):
    pads[0]=p0;pads[1]=p1
    for _ in range(n):core.retro_run()
def press(p0=0,p1=0):
    run(4,p0,p1);run(12)
def snap(name):
    assert last is not None,"No video frames"
    b,w,h,pitch,f=last
    rgb=bytearray()
    for y in range(h):
        if f==1:
            for x in range(w):
                v=struct.unpack_from("=I",b,y*pitch+x*4)[0]
                rgb.extend(((v>>16)&255,(v>>8)&255,v&255))
        else:
            for x in range(w):
                v=struct.unpack_from("=H",b,y*pitch+x*2)[0]
                if f==2:rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
                else:rgb.extend((((v>>10)&31)*255//31,((v>>5)&31)*255//31,(v&31)*255//31))
    im=Image.frombytes("RGB",(w,h),bytes(rgb))
    # NTSC core normally returns 320x224; tolerate borders without interpolation.
    if w>=320 and h>=224:im=im.crop(((w-320)//2,(h-224)//2,(w-320)//2+320,(h-224)//2+224))
    else:im=im.resize((320,224),Image.Resampling.NEAREST)
    im.resize((640,448),Image.Resampling.NEAREST).save("previews/emulator-"+name+".png")
    print(name,"video",w,h,"colors",len(im.getcolors(320*224)),flush=True)
    return im
def delta(a,b):
    return sum(ImageStat.Stat(ImageChops.difference(a,b)).mean)/3
def expected(im,name):
    ref=Image.open("previews/"+name+".png").convert("RGB").resize((320,224),Image.Resampling.NEAREST)
    d=delta(im,ref);print("actual art difference",name,round(d,2),flush=True)
    assert d<40,(name,"world/title art differs",d)
START=1<<3;DOWN=1<<5;LEFT=1<<6;RIGHT=1<<7
try:
    run(90);title=snap("01-title");expected(title,"title")
    run(110);menu=snap("02-menu");expected(menu,"menu")
    press(START);players=snap("03-player-select");expected(players,"players")
    press(DOWN);press(START);run(30);world=snap("04-world");expected(world,"world")
    run(210);still_world=snap("04b-world-waits")
    expected(still_world,"world")
    assert delta(world,still_world)<10,"World started without Start"
    press(START);run(60);intro=snap("05-intro")
    assert delta(world,intro)>20,"World screen did not transition"
    run(160);game=snap("06-game")
    assert len(game.getcolors(320*224))>15,"Arena missing colors"
    run(36,RIGHT,LEFT);run(2);moved=snap("07-two-players-moved")
    # Only compare spawn neighborhoods, not the independently moving enemies.
    for box in ((20,42,75,80),(245,42,305,80)):
        d=delta(game.crop(box),moved.crop(box));print("player region movement",round(d,2),flush=True)
        assert d>0.5,"Controller/player did not visibly move"
    press(START);p1=snap("08-pause");run(60);p2=snap("09-pause-held")
    assert delta(p1,p2)<0.05,"Simulation changed during pause"
    press(START);run(2,(1<<0)|(1<<1)|(1<<8)|(1<<9));run(25)
    bomb=snap("10-bomb")
    run(125);snap("11-after-bomb")
    print("PASS: actual ROM boot, title, menu, both controllers, world, intro, arena, pause and continued emulation",flush=True)
finally:
    core.retro_unload_game();core.retro_deinit()
