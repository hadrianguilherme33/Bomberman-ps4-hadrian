# Castelo Esquecido - V0.1.2
Mega Drive / Genesis, SGDK, cooperativo local para dois controles.
Fase 1-1: direcional para andar, A/B/C para bomba (mapear círculo do PS4 para B), Start para voltar com vidas restantes.
Arte: pixels recortados da folha aprovada, convertidos para tiles de 8x8, quatro paletas de 16 cores. O arquivo assets/packed.b64 guarda os dados gráficos comprimidos sem perda após a conversão. tools/prepare_art.py reconstrói o cabeçalho SGDK e valida o tamanho.
Dois slimes, três esqueletos, caixas destrutíveis, bombas de três segundos, fogo direcional, colisões, duas vidas iniciais, três minutos. Os 14 ícones dos poderes estão preparados nos dados, sem efeitos nesta versão. Eliminar os cinco monstros conclui o protótipo da fase. Nenhuma outra fase foi criada.
Compilar: python3 tools/prepare_art.py, depois docker run --rm -v "$PWD:/src" ghcr.io/stephane-d/sgdk:latest
A ROM é publicada como artefato do GitHub Actions. Testes no emulador são necessários.

## V0.0.3
Velocidades reais PAL/NTSC: jogadores 50 px/s, slime 40 px/s durante salto, esqueleto 32 px/s. Salto parabólico sincronizado, compressão antes e depois, quatro quadros de morte derivados dos sprites originais, dez segundos de invulnerabilidade piscando após respawn e chamas contínuas até a borda do tile. Nenhuma outra fase ou poder foi acrescentado.

## V0.0.4
Controle por pixel, parada ao soltar, alinhamento assistido apenas sob comando, 50 px/s. Patrulha reta ate obstaculo, prefere alternativas a retornar, slime 40 px/s, esqueleto 22.4 px/s. Tiles nativos redesenhados (piso, pedra, caixa, bomba, slime, fogo), HUD e limpeza de pixels isolados. Mantem mapa, vidas, tempo e invulnerabilidade. Sem novas fases ou poderes.

## V0.0.5
Bomba libera os jogadores inicialmente sobrepostos ate sairem completamente da hitbox de 12px; reentrada bloqueada. IA pondera todas as direcoes disponiveis por visitas e sorteio, reduz retorno imediato; esqueleto 22.4 px/s, slime 20 px/s. Paleta pedra cinza/madeira marrom, slime arredondado com poses intermediarias, cronometro 4px abaixo. Nenhuma nova fase ou poder.

## V0.0.6
Player 60 px/s, bomba 2s, quatro poderes em caixas aleatorias distintas (2 capacidade, 2 alcance), ate quatro bombas simultaneas no total, alcance individual e persistencia ao morrer. Inimigos com ciclos e pausas, rechecagem de obstaculos durante movimento. Porta abre apos eliminar todos; entre pelo centro superior. Tela inicial Castelo 1/5, transicao para 2/5 (fase 1-2 ainda nao implementada), Game Over separado. Tempo esgotado perde uma vida por jogador vivo e reinicia contador sem resetar mapa. Graficos existentes preservados, novos tiles para costas, porta e interfaces.

## V0.0.8
New approved player sheet quantized to native 16x24 sprites. Same geometry for blue/red. Four directional cycles, short bomb placement when stationary, independent ghost rising/fading before body disappears (2.5s total). Intro uses existing castle architecture. Stage mechanics unchanged from 0.0.7.

## V0.0.9
Remove bomb placement animation; reuse original left-facing cels with native nearest-neighbour sizing matched to right-facing cels. Foot collision 14x15, bomb covers entire tile, initial overlap permission locks reentry when center leaves and is revoked once fully clear. Tests compile actual collision functions on host. Death, monsters, level and balance unchanged.

## V0.1.0
15 transparent approved power icons, native palette per icon; only bomb capacity and range active (fixed four crates). Black open door, existing arch preserved. Monster paths reserved to prevent overlap; stationary animation when trapped; slime may jump one bomb only at its normal movement decision if all adjacent tiles blocked and landing tile free. Existing speeds, map and player art unchanged.

## V0.1.1
15 distinct fixed crates, one power each. Golden two-layer icons from approved art; red P denotes maximum range (visual only). Only capacity and range affect collecting player. Normal bomb uses approved blue art, five animated frames, unchanged fuse and collision. All other effects deferred. Native 16x16 adaptation uses existing palettes; no changes to map, monsters or players.

## V0.1.2
All fifteen powers active. Mega Drive B = place (PS4 Circle), A = punch (Square), C = detonate oldest (Cross), Start = respawn; configure emulator mapping. Kick on contact takes precedence over bomb pass, blocked kick permits pass. Remote bombs fixed, chronological individual detonation, chain reactions, normal fuse after owner's death. Punch flies three tiles beyond bomb, searches forward for a valid landing, fuse continues and expired fuse detonates on landing. Piercing reaches one tile beyond first crate, even at normal range edge, stone stops. Max eight bombs/player, eight normal range, five speed levels, eight seconds invincibility, two seconds post-shield immunity, time +30 capped 300. Revealed powers burn only once previous flame clears. Shared-screen sparse prediction overlay uses the same blast reach logic. Existing map and character art unchanged. Emulator validation required.

## V0.1.3
Embedded remote bombs are walkable for both players and remain fixed. P and remote pickups replace each other for future bombs; already placed bombs retain their types and remote FIFO still works. Punch speed 128 px/s, same three-cell flight. Level 1-1 AI: slime reachable radar 2 cells/45% engagement/1s memory, skeleton 4 cells/80%/3s; bounded BFS and occasional danger avoidance at tile decisions, retaining movement speed, reservation, patrol and slime escape. Existing assets, map and controls unchanged. Host regression tests; emulator validation pending.

## V0.1.4
Start from a live player toggles complete pause; either player resumes, dead player Start remains respawn. Centered original pixel lettering. Fire lasts 33 NTSC frames / 28 PAL frames with two fade stages, lethal until expiry. Precision uses dark dithering, cached invalidation and single reach calculation per direction. Live actor contact uses precomputed opaque pixel rows from current art, actual animation poses and horizontal flip; movement and bomb reservations unchanged. Emulator performance and balance require real playtest.

## V0.1.5
Universal ground-space AABB contact: player and slime 12x12, skeleton 14x14, centered on the 16px floor anchor. Shared edge is safe; positive overlap damages, independently of visual head height, animation and jumping. All previous movement and reservations remain unchanged. Both late flame stages retain every original opaque pixel and brighten progressively, no transparency holes; duration remains 33 NTSC / 28 PAL frames. Tests cover all directions, both players, every enemy, overlap thresholds and a trapped skeleton.

## V0.1.6 — Master Bomberman (Mega Drive)
Independent of the abandoned SNES branch; native SGDK 320x224. New illustrated five-region world, native title/menu overlays, approved character cels, solo/co-op selection, frame-animated stage introduction with automatic start, strict teammate collision, bomb placement after movement. One existing stage; completion shows the locked next stage (not yet playable), no stage skipping. In-session progress only, no SRAM or password yet. No audio. The build includes native art previews. Emulator verification remains necessary.

## V0.1.7 (Mega Drive)
- World map waits for a fresh Start press; C returns to player selection. Stage intro then automatically starts the simulation.
- Letter-by-letter eased descent, double bounce, and staggered spring exit.
- Deliberate centered kick contact: 100 ms continuous input, 80 px/s slide; fresh direction input kicks a bomb underfoot, continued movement after planting can still leave normally. Punch can target underfoot first, then the facing adjacent tile; punch flight remains 128 px/s.
- No changes to stage art, enemies, other powers or audio.
