# Conferir o Norte 159.0.8154.112-78 no Linux

## Antes de trocar a base

O [anúncio da versão estável de 17 de dezembro](https://chromereleases.googleblog.com/2026/12/stable-channel-update-for-desktop_01147941507.html?hl=en) informa 16 correções de segurança para essa atualização do Chrome. Confira a versão para Linux e o identificador do código no [Chromium Dash](https://chromiumdash.appspot.com/releases?platform=Linux).

Com o repositório do Norte ainda na versão anterior, baixe só a nova tag do Chromium. O exemplo abaixo compara a 158.0.8127.107 com a 159.0.8154.112.

```sh
src="${NAVEGADOR_SRC:-$HOME/Work/navegador-chromium/src}"
v=159.0.8154.112
git -C "$src" fetch --no-tags --no-recurse-submodules --depth=1 origin "refs/tags/$v:refs/tags/$v"
git -C "$src" rev-parse "$v^{commit}"
python3 -I tools/conferir_chromium.py "$v" --diff
```

Para a 159.0.8154.112, a tag corresponde a [`320e043c2711`](https://chromium.googlesource.com/chromium/src/+/320e043c27115e490236803d38a3bac84239eff5). O ensaio termina com código 1 quando há conflitos ou arquivos que não receberam o patch. A comparação por proximidade é um ponto de partida. Verifique também chamadas do Norte a funções que o Chromium moveu ou removeu.

| Área | Mudança do Chromium 159 | O que conferir no Norte |
| --- | --- | --- |
| Menus das abas | Os comandos passam a receber `TabHandle` | Reordenar abas, editar favoritos e juntar ou retirar painéis de uma divisão |
| Grupos e foco | Novos cabeçalhos, animação entre grupos e tratamento de janelas inativas | A primeira aba ocupa a posição esperada. Um clique na lateral ao voltar de outra janela funciona |
| Restauração no Linux | `BrowserView::Activate()` passou a exibir janelas ocultas. Em `AddRestoredTab` a página ainda pode estar sem renderizador | Abra a sessão com uma ou mais abas. Sem clicar, confirme que a página ativa recebe a primeira tecla |
| Texto em camadas transparentes | O Chromium passou a verificar a opacidade da camada ao desenhar letras com suavização por subpixel | Realce o nome do espaço, abra o seletor, pressione `Esc` e alterne entre espaços. Confira também os fixados, as configurações, a prévia e o aviso de página HTTP |
| Barra de endereço | O recuo das sugestões e a lógica de texto sem edição mudaram | O endereço abreviado fica estável, o link copiado fica completo e avisos de segurança continuam visíveis |
| Perfil | A seleção do banco mudou em IndexedDB e no armazenamento local | Os dados escritos na 158 continuam disponíveis na 159. Continuam ativos os estágios `UseSqliteForNewStores` e `UseSqliteForNewDatabases` |
| Downloads | O experimento `RemoveOldDownloadsFromHistory` descartaria registros antigos | O Norte mantém o experimento desligado. Confira a presença de um download concluído há 120 dias |
| Integração no Linux | A escolha do arquivo de inicialização passou para `base/version_info/nix` | O padrão continua sendo `norte.desktop` e a variável `CHROME_DESKTOP` continua tendo precedência |
| Arraste no Wayland | A verificação de oferta pendente passou de `DCHECK` para `CHECK` | Feche a janela de destino antes de soltar o texto e inicie outro arraste. O Chromium deve aceitar a nova oferta sem registrar erro |

Depois do ensaio, siga o [procedimento de atualização](ARQUITETURA.md#base). Repita a conferência com a nova base e os patches regenerados.

## Menu de uma divisão

Selecione duas abas, pressione `Ctrl+Alt+V` e abra o menu de uma delas com o botão direito. Confira as opções de som para a esquerda e para a direita. Desfaça a divisão com `Ctrl+Alt+U`. Repita com três e quatro abas, inclusive em grade com `Ctrl+Alt+G`. Nesses casos, a ação de som vale para os sites da divisão inteira. Abrir o menu e sair com `Esc` deve preservar os painéis. Na 158, o navegador podia encerrar ao montar esse menu.

## Botão de extensões

![Comparação do ícone de extensões antes e depois nos temas escuro e claro](imagens/extensoes-78.png)

Com a tela em 100%, o ícone deve medir 16 × 16 px. Foque a barra com `Ctrl+L`, saia com `Esc` e abra o menu clicando perto da borda do botão. Confira o centro do ícone nos três estados. Com uma extensão que tenha permissão no site de teste, alterne o acesso e confira a dica do botão.

## Migração e interface

Os testes de movimento e arraste falham se o Chromium registrar uma falha de `CHECK`, mesmo que a janela continue respondendo. Isso permite corrigir o comportamento antes que a verificação passe a encerrar o processo em uma versão futura.

Use cópias completas dos diretórios das duas versões, incluindo as listas do bloqueador. Os testes criam perfis temporários e servidores locais. Não precisam de uma cópia do seu perfil.

```sh
antigo=/caminho/da/versao-anterior/usr/lib/norte/norte
novo=/caminho/da/versao-nova/usr/lib/norte/norte
python3 tools/testar_migracao.py "$antigo" "$novo"
python3 tools/testar_extensoes.py "$novo" --saida out/extensoes
python3 tools/testar_endereco.py "$novo" --saida out/barra
python3 tools/testar_endereco.py "$novo" --completo
python3 tools/testar_arrasto.py "$novo" --saida out/arrasto
python3 tools/testar_movimento.py "$novo"
python3 tools/testar_movimento.py "$novo" --wayland
python3 tools/testar_bloqueador.py "$novo"
```

Para reproduzir a sequência de saída do Wayland, compile `ozone_unittests` e rode os dois testes com o servidor Wayland de teste do Chromium.

```sh
"$src/out/release/ozone_unittests" \
  --gtest_filter='*WaylandDataDragControllerTest.NavegadorDestinoFechadoAntesDeSair*:*WaylandDataDragControllerTest.DestroyEnteredSurface*' \
  --gtest_repeat=20
```

O teste de migração abre a versão anterior duas vezes, depois a nova duas vezes no mesmo perfil temporário. Em cada abertura, envia a tecla `k` antes de qualquer clique e verifica se a página em foco a recebeu. Confere a restauração da página, cookies, `sessionStorage`, `localStorage`, IndexedDB, o identificador do favorito, espaços, pastas e sites fixados. Renomeia a aba com um duplo clique, cancela outra edição e lê o nome salvo a cada abertura. Com o navegador fechado, altera a data de um único registro de download nesse perfil para verificar a retenção do histórico.

Os testes usam Xvfb, xauth, libXtst, dbus-run-session e Pillow com XCB. A leitura da área de transferência usa PyGObject e GTK 3. Para Wayland, instale Sway, grim e wtype. Confira as dependências adicionais e os gestos nos roteiros da [barra de endereço](testar-75.md), da [volta à lateral](testar-76.md) e do [arraste de abas, pastas e sites](testar-77.md).
