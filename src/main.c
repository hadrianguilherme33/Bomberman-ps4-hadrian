#include <genesis.h>

/* Arena MD V0.0.1: teste de movimento local para 2 jogadores. */
#define MAP_W 20
#define MAP_H 14

static s16 px[2] = {1, 17};
static s16 py[2] = {1, 11};

static bool isWall(s16 x, s16 y)
{
    if (x <= 0 || x >= MAP_W - 1 || y <= 0 || y >= MAP_H - 1)
        return TRUE;
    return ((x % 2) == 0) && ((y % 2) == 0);
}

static void drawCell(s16 x, s16 y, const char *text)
{
    VDP_drawText(text, (u16)(x * 2), (u16)(y * 2));
}

int main(bool hardReset)
{
    u16 x, y, i, tick = 0;
    (void)hardReset;
    JOY_init();
    VDP_setScreenWidth320();

    for (y = 0; y < MAP_H; y++)
        for (x = 0; x < MAP_W; x++)
            if (isWall((s16)x, (s16)y))
                drawCell((s16)x, (s16)y, "##");

    drawCell(px[0], py[0], "P1");
    drawCell(px[1], py[1], "P2");

    while (TRUE)
    {
        SYS_doVBlankProcess();
        if (++tick < 6) continue;
        tick = 0;

        for (i = 0; i < 2; i++)
        {
            const u16 pad = JOY_readJoypad(i == 0 ? JOY_1 : JOY_2);
            s16 nextX = px[i];
            s16 nextY = py[i];

            if (pad & BUTTON_UP) nextY--;
            else if (pad & BUTTON_DOWN) nextY++;
            else if (pad & BUTTON_LEFT) nextX--;
            else if (pad & BUTTON_RIGHT) nextX++;
            else continue;

            if (isWall(nextX, nextY)) continue;
            if (nextX == px[1 - i] && nextY == py[1 - i]) continue;

            drawCell(px[i], py[i], "  ");
            px[i] = nextX;
            py[i] = nextY;
            drawCell(px[i], py[i], i == 0 ? "P1" : "P2");
        }
    }
    return 0;
}
