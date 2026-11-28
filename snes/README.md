# Master Bomberman — SNES migration V0.1.6
Separate branch; the original Mega Drive V0.1.5 on main is untouched.
The 19x11 game engine is ported in snes/main.c. Native Mode 1 at 256x224,
12px horizontal cells and 16px vertical cells preserve the entire arena.
On TV use 4:3 or integer/nearest scaling. No audio.
SNES A = place, Y = punch, B = manual detonation, Start = pause/respawn.
Normal Game -> 1/2 players -> map -> automatic animated stage intro.
Battle, Password, Options are disabled. Only stage 1 is implemented.
Finishing stage 1 advances the in-session marker to stage 2, not playable
yet. No arbitrary stage selection. SRAM persistence not implemented.
Build via the dedicated GitHub Actions workflow or run
python3 tools/prepare_snes.py then make -C snes with PVSNESLIB_HOME set.
The generated artwork previews are included with the ROM.
