# Arena MD V0.0.1

Protótipo original para **Mega Drive / Genesis** em C com [SGDK](https://github.com/Stephane-D/SGDK).

## Escopo atual
- Dois jogadores locais (controle 1 e controle 2)
- D-pad para movimentação em quatro direções
- Paredes, limites e colisão entre jogadores
- Personagens temporários `P1` e `P2`, ainda sem sprites
- Sem bombas, poderes ou arte final nesta versão

## Compilação automática
O workflow **Build Mega Drive ROM** executa o SGDK no GitHub Actions e publica o artefato `arena-rom` contendo `rom.bin` se a compilação concluir com sucesso.

Para compilar localmente com Docker:

```sh
docker run --rm -v "$PWD:/src" ghcr.io/stephane-d/sgdk:latest make -f /sgdk/makefile.gen
```

O arquivo gerado deverá ficar em `out/rom.bin`. A compilação e a execução no EmuSuni do PS4 ainda precisam ser confirmadas em testes reais.
