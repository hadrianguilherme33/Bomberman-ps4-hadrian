#ifndef MASTER_PORT_H
#define MASTER_PORT_H
#include <snes.h>
#include <string.h>
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
typedef u8 VDPPlane;
#define BG_A 0
#define BG_B 1
#define TILE_USER_INDEX 1
#define TILE_ATTR_FULL(p,prio,v,h,t) ((u16)((t)|((p)<<11)|((h)?0x8000:0)))
#define SPRITE_SIZE(w,h) (h)
#define JOY_1 0
#define JOY_2 1
#define JOY_readJoypad(n) padsCurrent(n)
#define BUTTON_START KEY_START
#define BUTTON_B KEY_A
#define BUTTON_A KEY_Y
#define BUTTON_C KEY_B
#define BUTTON_UP KEY_UP
#define BUTTON_DOWN KEY_DOWN
#define BUTTON_LEFT KEY_LEFT
#define BUTTON_RIGHT KEY_RIGHT
#define DMA_QUEUE 0
void VDP_setTileMapXY(VDPPlane p,u16 attr,u16 x,u16 y);
void VDP_clearPlane(VDPPlane p,u8 wait);
void VDP_drawText(const char *s,u16 x,u16 y);
void VDP_setSpriteFull(u16 i,s16 x,s16 y,u16 h,u16 attr,u16 link);
#define VDP_updateSprites(n,mode) ((void)0)
void portInit(void);
void portGame(void);
void portScene(u8 which);
void portFrame(void);
void portHide(u16 i);
void portSprite(u16 i,s16 x,s16 y,u16 tile,u16 pal,u8 h,u8 flip,u8 show);
u16 portGlyph(char c);
#endif
