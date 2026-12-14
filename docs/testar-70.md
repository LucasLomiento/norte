# Como testar a versão 70: cometa do download e Chromium 158.0.8127.107

Os testes automáticos rodaram numa tela virtual (X11, sem aceleração):

- download com a lateral recolhida, começado com o ponteiro longe do canto: o cometa sai do ponteiro, faz a curva, pousa no canto de baixo à esquerda com a onda e o brilho; o anel enche com o progresso, mostra o ✓ e some;
- download sem tamanho conhecido: o anel gira até terminar;
- download começado com o ponteiro perto do canto: caminho curto, sem salto;
- abrir a lateral no meio do download: o anel sai na hora e o botão de downloads mostra o progresso;
- com a lateral aberta: nenhum cometa (o botão já está à vista);
- o anel fica acima da bolha do endereço do link (antes cobria);
- 35 passos com captura de tela comparando a -69 e a -70: iguais, tirando o relógio da nova aba e o anel azul da barra de endereço na volta pra aba nova (passos 28 e 29): faltou na primeira rodada da -70 e apareceu na segunda, igual à -69. É o tempo do foco, não a versão.

Este roteiro é o que só dá para ver numa sessão de verdade.

```
sudo pacman -U ~/Work/github/pessoal/navegador/pacote/navegador-158.0.8127.107-70-x86_64.pkg.tar.zst
```

Feche o Norte inteiro e abra de novo. Para voltar:

```
sudo pacman -U ~/Work/github/pessoal/navegador/pacote/navegador-158.0.8127.88-69-x86_64.pkg.tar.zst
```

## O cometa

1. Recolha a lateral (`Ctrl+S`).
2. Clique para baixar alguma coisa grande o bastante para levar uns segundos.
3. Um cometa pequeno sai do ponteiro e pousa no canto de baixo à esquerda. Ali fica um anel com o progresso.
4. No fim, um ✓ e o anel some.

Para ver no Wayland, que a tela virtual não mostra:

- o vidro (desfoque) da janela não pisca nem pesa enquanto o cometa voa;
- com duas janelas do Norte (uma em cada monitor), o cometa sai na janela onde o download começou, do ponteiro, e não na outra;
- com o ponteiro fora da página (em cima da barra de endereço, por exemplo), o cometa sai do meio da página;
- com "menos movimento" ligado no sistema, só o anel aparece, sem o cometa.

## Chromium .107

Só correções de segurança: espaços, containers, fixados e a Memória devem abrir iguais. Com a janela maximizada ou em tela cheia, o Norte não fecha mais sozinho no Wayland quando o compositor manda uma configuração sem tamanho.
