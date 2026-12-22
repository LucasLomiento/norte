# Conferir o Norte 158.0.8127.107-76 no Linux

## Volta do ponteiro para a lateral

[Comparar as duas versões no Hyprland em 6 segundos](imagens/lateral-76.mp4)

![Mesmo ponteiro sobre a página na 75 e sobre o botão Nova aba na 76](imagens/lateral-76.png)

As duas gravações usam uma página local, duas janelas e o mesmo trajeto do mouse. A janela da direita perde o foco. Quando o ponteiro volta, o botão **Nova aba** deve continuar sob ele e receber o clique.

1. Com a lateral recolhida e a abertura pela borda ligada, coloque outra janela à esquerda do Norte. Use um ambiente em que o foco acompanhe o ponteiro.
2. Pressione `Ctrl+L`. Passe pela borda esquerda do Norte e vá um pouco além dela até a outra janela receber o foco.
3. Volte antes do fim da espera configurada para a saída da janela. Pare sobre **Nova aba** sem mover o ponteiro por mais um segundo. A lateral deve permanecer aberta. Clique e confira se a aba abre.
4. Feche a nova aba e leve o ponteiro à página. A lateral deve recolher depois da espera configurada. Repita a saída da janela, dessa vez deixando o ponteiro do lado de fora. Confira se a lateral também recolhe.

## Teste automático

```sh
python3 tools/testar_movimento.py /usr/lib/norte/norte --wayland
python3 tools/testar_movimento.py /usr/lib/norte/norte
```

O teste Wayland usa o Sway dentro do Xvfb. Desliga o deslocamento automático do ponteiro ao mudar o foco, deixa um vão de 8 px e devolve o foco antes da entrada do mouse. Assim ele reproduz a ordem de eventos que fechava a lateral na 75. A verificação inclui o clique em **Nova aba** e a volta à página. Os perfis e as telas dos testes são temporários.
