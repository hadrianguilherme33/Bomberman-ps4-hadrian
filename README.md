# Castelo Esquecido - V0.0.2
Mega Drive / Genesis, SGDK, cooperativo local para dois controles.
Fase 1-1: direcional para andar, A/B/C para bomba (mapear círculo do PS4 para B), Start para voltar com vidas restantes.
Arte: pixels recortados da folha aprovada, convertidos para tiles de 8x8, quatro paletas de 16 cores. O arquivo assets/packed.b64 guarda os dados gráficos comprimidos sem perda após a conversão. tools/prepare_art.py reconstrói o cabeçalho SGDK e valida o tamanho.
Dois slimes, três esqueletos, caixas destrutíveis, bombas de três segundos, fogo direcional, colisões, duas vidas iniciais, três minutos. Os 14 ícones dos poderes estão preparados nos dados, sem efeitos nesta versão. Eliminar os cinco monstros conclui o protótipo da fase. Nenhuma outra fase foi criada.
Compilar: python3 tools/prepare_art.py, depois docker run --rm -v "$PWD:/src" ghcr.io/stephane-d/sgdk:latest
A ROM é publicada como artefato do GitHub Actions. Testes no emulador são necessários.
