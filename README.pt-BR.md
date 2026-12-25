# Norte

*[English](README.md)*

**Site:** [lucaslomiento.github.io/norte](https://lucaslomiento.github.io/norte/)

O Norte é um navegador em cima do Chromium, com as abas numa lateral, **espaços**, **containers** e um **bloqueador de anúncios** embutido. Escuro, minimalista e sem recursos de IA. (Até a versão 20 ele se chamava Navegador.)

![Norte](docs/imagens/navegador.png)

## Recursos

- **Lateral com as abas.** Some com `Ctrl+S` e volta por cima da página quando o ponteiro encosta na borda esquerda.
- **Espaços.** Cada espaço tem as próprias abas, sites fixados, pastas, favoritos e uma cor. Use `Alt + Mouse 4` para o anterior e `Alt + Mouse 5` para o próximo. Na lateral, basta usar os botões do mouse sem Alt. Também dá para clicar no nome do espaço ou usar `Ctrl+Alt+←/→`.
- **Paleta.** `Ctrl+Shift+A` busca abas de todos os espaços, sites fixados, histórico, comandos e contas num campo só.
- **`Ctrl+Tab` com miniaturas**, da aba usada há menos tempo para a mais antiga.
- **Containers.** Cookies e logins separados dentro do mesmo perfil, como os do Firefox. Cada espaço pode abrir as abas num container.
- **Vários perfis**, cada um na própria janela.
- **Bloqueador de anúncios e rastreadores.** Usa a EasyList, a EasyPrivacy, a EasyList Portuguese e os consertos do uBlock Origin. Barra as requisições, esconde os espaços dos anúncios e conserta os sites que dependem dos scripts barrados. Dá para liberar um site pelo ícone dele na barra de endereço.
- **Apagar elementos de um site.** Clique com o botão direito, escolha "Apagar elementos deste site" e clique no que incomoda. Continua apagado nas próximas visitas, e dá para trazer de volta.
- **Nova aba personalizável**, com hora, data, atalhos e as abas fechadas há pouco. A luz tem a cor do espaço e muda com a hora do dia.
- **Barra na cor do site**, que pega a cor do topo da página aberta.
- **Importar do Zen**: containers, espaços, sites fixados, cookies de cada container, senhas, favoritos e histórico.
- **Atualiza sozinho**: avisa no pé da lateral quando sai versão nova.
- **Sem IA, sem conta Google e sem estatísticas de uso.**

## Desempenho

Medido em 25 de dezembro de 2026 na mesma máquina, com perfis novos e sem extensões. Cada navegador roda como vem: o Norte com o bloqueador ligado, o Zen sem bloqueador de anúncios.

| | Norte 83 | Zen 1.28 | Chromium 159 (Omarchy) |
|---|---|---|---|
| Abrir a janela | 0,23 s | 0,61 s | não medido |
| Memória com 6 sites abertos | 1,18 GB | 1,76 GB | não medido |
| Speedometer 3.1 (maior é melhor) | 36,5 | 43,2 | 55,9 |

No Speedometer o Norte ainda perde: os outros dois são compilados com otimizações (PGO e LTO) que ele não usa.

Ao reabrir a sessão, só carregam as abas do espaço à vista. Com 20 abas em três espaços, a versão 83 usa 711 MB e 18 processos; antes eram 1.148 MB e 30 processos.

Os testes rodam numa tela virtual, com renderização por software. Numa máquina com placa de vídeo os números mudam.

## Instalar

As versões ficam em [LucasLomiento/norte-releases](https://github.com/LucasLomiento/norte-releases).

- **Arch Linux e derivados** (CachyOS, EndeavourOS, Manjaro): pelo repositório assinado do pacman, que atualiza junto com o sistema. O passo a passo está no [README de lá](https://github.com/LucasLomiento/norte-releases/blob/main/README.pt-BR.md).
- **Debian 12+, Ubuntu 24.04+ e derivados:** o `.deb` da [última versão](https://github.com/LucasLomiento/norte-releases/releases/latest). O próprio Norte avisa e instala as versões novas.
- **Windows:** ainda não tem versão pronta. O código já está preparado (ver "Compilar"), falta testar.

## Compilar

O repositório guarda só o que é do Norte: as mudanças nos arquivos do Chromium (`patches/`), o código novo (`navegador/`) e os scripts (`tools/`). O Chromium é baixado à parte, na versão de `CHROMIUM_VERSION`.

1. Instale o [depot_tools](https://commondatastorage.googleapis.com/chrome-infra-docs/flat/depot_tools/docs/html/depot_tools_tutorial.html) e baixe o Chromium da tag de `CHROMIUM_VERSION` com o `gclient`. Use uma solução `src` com `"managed": False`.
2. `tools/fonte.sh` liga o `navegador/` na árvore, aplica os patches, troca o nome do produto nos textos e põe os ícones.
3. **Linux:** `tools/compilar.sh out/release chrome chrome_sandbox chrome_crashpad_handler` usa os argumentos de `tools/args-release.gn`. Depois, `tools/listas.sh` gera as listas do bloqueador, e `makepkg` em `pacote/` monta o pacote.
4. **Windows** (experimental, ainda não testado; compilação cruzada a partir do Linux):
   - `tools/vm-ferramentas-windows.sh subir` cria uma máquina virtual que instala o Visual Studio e o Windows SDK e gera o pacote de ferramentas da Microsoft.
   - Acrescente `"win"` ao `target_os` do `.gclient` e rode `gclient sync`.
   - Depois, `tools/windows.sh ferramentas`, `tools/windows.sh gerar`, `tools/windows.sh compilar` e `tools/windows.sh pacote`.

Compilar o Chromium do zero leva algumas horas e pede uns 16 GB de RAM livres. `tools/compilar.sh` roda em prioridade baixa.

Como cada parte funciona: [docs/ARQUITETURA.md](docs/ARQUITETURA.md).

## Contribuir

Bugs, sugestões e pull requests são bem-vindos: veja o [CONTRIBUTING.md](CONTRIBUTING.md). Toda mudança entra por pull request, com revisão. Falha de segurança vai pelo caminho privado do [SECURITY.md](SECURITY.md).

## Licenças

- **Código do Norte:** BSD-3-Clause ([LICENSE](LICENSE)), a mesma do Chromium.
- **Chromium:** BSD e as licenças dos componentes dele (`chrome://credits`). O Norte não é um produto do Google.
- **Fontes Geist e Bricolage Grotesque:** SIL Open Font License 1.1 (`navegador/app/fontes`).
- **Ícones do [Lucide](https://lucide.dev):** ISC (`navegador/icones`).
- **Listas do bloqueador**, baixadas na hora de empacotar: EasyList sob GPL v3 ou CC BY-SA 3.0, e uBlock Origin sob GPL v3.
