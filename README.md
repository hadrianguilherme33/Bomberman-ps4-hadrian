# Castelo Esquecido - V0.0.5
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
