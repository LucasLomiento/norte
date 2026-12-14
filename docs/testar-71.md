# Como testar a versão 71

## Pastas em janelas diferentes

1. No mesmo espaço, crie uma pasta com uma subpasta e fixe um site dentro dela. Deixe as duas abertas.
2. Abra outra janela com `Ctrl+N`. A pasta deve aparecer fechada. Abra apenas a pasta externa e confira que a subpasta continua fechada.
3. Volte à primeira janela. As duas pastas devem continuar abertas. Troque de espaço e volte para conferir que a janela lembra essa escolha.
4. Na segunda janela, feche a pasta externa. Na primeira, crie uma subpasta ou arraste um site para dentro dela. A segunda janela deve receber o conteúdo sem abrir a pasta.
5. Depois de encerrar o Norte e abri-lo de novo, todas as pastas devem começar fechadas. Se a aba ativa for um site fixado dentro de uma pasta, o site continua visível com a pasta fechada.

## Menu do logo

1. Recolha a lateral com `Ctrl+S`, encoste o ponteiro na borda esquerda e clique uma vez no logo. O menu deve abrir imediatamente.
2. Abra Configurações, feche a janela de configurações e afaste o mouse. A lateral deve voltar a se esconder.
3. Fixe a lateral com `Ctrl+S`. Abra e feche o menu de novo. A lateral deve continuar fixa. O clique direito no logo deve oferecer as opções da lateral.

## Navegador padrão no Omarchy

Com o Norte já escolhido no Omarchy, confira se `omarchy default browser` informa `norte.desktop`. Mesmo quando `xdg-settings get default-web-browser` informa `omarchy-browser.desktop`, ao iniciar o Norte não deve aparecer o pedido para defini-lo como padrão. Em uma sessão de teste com outro navegador como padrão, o aviso continua disponível.
