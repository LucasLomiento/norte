# Conferir o Norte 159.0.8154.112-79 no Linux

[Comparar o mesmo arraste nas revisões 78 e 79](imagens/arrasto-79.mp4)

As duas colunas foram gravadas no Hyprland com páginas locais e perfis de teste. Os primeiros 11 segundos mostram a velocidade normal. O trecho final repete a passagem do site pelas abas a meia velocidade.

## Pasta no divisor

1. Abra três abas comuns. Crie algumas pastas nos fixados e coloque sites e uma subpasta na primeira delas.
2. Recolha a lateral com `Ctrl+S` e abra pela borda. Arraste a primeira pasta fechada até a última aba e solte. A pasta deve parar acima da linha divisória e ficar por último nos fixados.
3. Abra a pasta e repita. O título e os filhos visíveis devem parar juntos acima da linha. As abas e o botão **Nova aba** continuam visíveis e no lugar.
4. Com mais filhos do que cabem na lateral, mantenha o ponteiro junto à borda inferior. A lista deve rolar, preservando o título da pasta e a área das abas. Pressione `Esc` e confira a ordem original.

## Site entre as abas

1. Arraste um site de dentro da pasta, passe pelas outras linhas e cruze o divisor. Confira se as abas deslizam no mesmo ritmo dos fixados.
2. Volte pelo meio da lista e inverta o gesto antes de o movimento terminar. A primeira e a última aba devem permanecer inteiras quando o cartão não estiver sobre elas.
3. Pressione `Esc` com o ponteiro abaixo da última aba. O site deve voltar à pasta e a vaga deve fechar. Repita e solte entre duas abas. O site deve abrir ali, mantendo a página ativa.
4. Repita com a lateral fixa. Com movimento reduzido, a vaga abre e fecha de imediato.

## Testes automáticos

```sh
python3 tools/testar_arrasto.py /usr/lib/norte/norte --saida out/arrasto
python3 tools/testar_movimento.py /usr/lib/norte/norte
python3 tools/testar_movimento.py --wayland /usr/lib/norte/norte
```

O teste de arraste captura a faixa do divisor até **Nova aba**, mede a posição do ícone da última aba durante o gesto e confere a ordem gravada ao fechar o perfil temporário. Veja as [dependências e os demais gestos da lateral](testar-77.md#testes-automáticos).
