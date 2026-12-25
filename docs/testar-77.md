# Conferir o Norte 158.0.8127.107-77 no Linux

## Arraste na lateral

[Ver os mesmos gestos nas versões 76 e 77 em 11 segundos](imagens/arrasto-77.mp4)

![O site Pesquisa acompanha o ponteiro enquanto Cidades sobe para abrir espaço](imagens/arrasto-77.png)

1. Abra duas pastas, coloque um site e uma subpasta em uma delas e adicione alguns favoritos à grade. Arraste uma pasta aberta. Os filhos visíveis devem acompanhá-la. Inverta o sentido antes de soltar e confira se as outras linhas deslizam até o novo lugar.
2. Arraste um site de uma pasta para outra. Passe rapidamente pelo título para reordenar. Para entrar na pasta, use a seta ou pare no centro por um instante. Confira o contorno e solte. O site deve ficar logo abaixo do título.
3. Leve um site para a grade de favoritos e volte com ele para a lista de fixados. Confira também o primeiro favorito no quadro vazio e a última célula de uma fileira incompleta. Arrastar uma pasta para a grade deve manter a pasta no lugar.
4. Arraste um site para baixo do divisor, até a área livre depois da última aba. O botão **Nova aba** deve descer junto. Ao soltar, confira se o site vira aba sem trocar a página ativa. Puxe essa aba de volta para uma pasta. Repita o gesto e pressione `Esc` antes de soltar. A ordem anterior deve ser preservada.
5. Com muitos fixados, segure o item perto da borda de cima ou de baixo até a lista rolar. Afaste o ponteiro da borda para parar. Confira a ordem depois de reabrir o navegador.

## Última aba de um espaço

No Wayland, abra uma página diferente em cada um de dois espaços. Deixe apenas uma aba em cada espaço. Recolha a lateral com `Ctrl+S` e abra-a pela borda.

Arraste a aba dentro da lateral, passando pelo topo e pelo rodapé. A página e a janela devem continuar visíveis. Solte, troque de espaço e repita. Confira as duas páginas ao voltar. Repita com uma única aba em toda a janela. Arrastar para fora dos alvos do Norte continua permitindo mover a janela.

## Extensões

![Botão de extensões antes e depois nos temas escuro e claro](imagens/extensoes-77.png)

Com uma extensão disponível, confira o botão dos blocos nos temas claro e escuro. Foque a barra com `Ctrl+L`, saia com `Esc` e abra o menu do botão. O ícone deve continuar no mesmo lugar. Selecione **Gerenciar extensões** e confira o desenho em **Minhas extensões**.

## Testes automáticos

```sh
python3 tools/testar_arrasto.py /usr/lib/norte/norte --saida out/arrasto
python3 tools/testar_movimento.py /usr/lib/norte/norte --wayland
python3 tools/testar_movimento.py /usr/lib/norte/norte
```

Os testes usam perfis temporários, páginas locais, Xvfb, xauth, libXtst, dbus-run-session e Pillow com XCB. No Wayland também usam Sway, grim e wtype. Omita o caminho do binário para testar a compilação de `out/release`.

O primeiro teste mede o deslocamento de uma linha em movimento normal e reduzido e lê a ordem salva no perfil depois de fechar o Norte. O segundo confere a última aba em duas páginas de cores diferentes, a escala e a volta do ponteiro à lateral. O terceiro cobre os demais gestos e animações.
