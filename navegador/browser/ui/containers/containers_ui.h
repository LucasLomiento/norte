// Interface dos containers: a cor na aba, o submenu "Abrir em container" e
// abrir uma aba num container.

#ifndef NAVEGADOR_BROWSER_UI_CONTAINERS_CONTAINERS_UI_H_
#define NAVEGADOR_BROWSER_UI_CONTAINERS_CONTAINERS_UI_H_

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "base/functional/callback.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/models/image_model.h"
#include "ui/base/page_transition_types.h"

class BrowserWindowInterface;
class GURL;
class Profile;
class TabStripModel;

namespace content {
class WebContents;
}  // namespace content

namespace gfx {
class Canvas;
class PointF;
}  // namespace gfx

namespace tabs {
class TabInterface;
}  // namespace tabs

namespace ui {
class SimpleMenuModel;
}  // namespace ui

namespace views {
class View;
}  // namespace views

namespace navegador::containers {

// Cor de verdade de um nome da paleta (azul, laranja, ...). As mesmas no
// tema claro e no escuro: são vivas o bastante pros dois.
// Também aceita "#RRGGBB" (cor escolhida no seletor de cor dos espaços).
SkColor Cor(std::string_view nome);
// "#RRGGBB".
std::string Hex(SkColor cor);
// Nome da paleta mais perto da cor (pelo matiz), pra quem só tem a paleta
// (a cor do grupo de abas do Chromium).
std::string NomeMaisProximo(std::string_view cor);

// Desenha a bolinha de um espaço ou container sobre `fundo`. Cor que some no
// fundo (preto na lateral escura) ganha um anel fino por dentro.
void PintarBolinha(gfx::Canvas* canvas,
                   const gfx::PointF& centro,
                   float raio,
                   SkColor cor,
                   SkColor fundo);

// Bolinha da cor do container, pros menus.
ui::ImageModel Bolinha(std::string_view nome);

// TabView::OnPaint: a barrinha colorida na esquerda da aba que está num
// container diferente do container do espaço dela.
void PintarIndicador(gfx::Canvas* canvas,
                     const views::View& aba,
                     const tabs::TabInterface* tab);

// Abre `url` numa aba nova no container `id` (vazio = sem container) logo
// depois de `index`. Uma transição de link preserva a relação com a aba
// de origem. Devolve onde ela entrou.
int AbrirEmContainer(
    TabStripModel* tab_strip,
    const GURL& url,
    std::string_view id,
    int index,
    bool ativar,
    ui::PageTransition transicao = ui::PAGE_TRANSITION_AUTO_TOPLEVEL);

// Troca a aba `index` por uma no container `id` (vazio = sem container), no
// mesmo endereço e no mesmo lugar (ativa e fixada continuam), e fecha a
// original. A janela não fecha: a nova entra antes. `forcar`: a original sai
// sem o "Sair do site?".
void ReabrirEmContainer(TabStripModel* tab_strip,
                        int index,
                        std::string_view id,
                        bool forcar = false);

// Tira do container `id` as abas abertas nele, em todas as janelas do perfil
// (reabrem no mesmo endereço, sem container). Antes de excluir o container:
// as abas que ficassem na partição dele continuariam gravando cookies e
// logins num lugar que nada mais limpa (o "Limpar dados" só passa pelos
// containers da lista), e ao reiniciar voltariam fora dele, sem o login. Não
// pergunta "Sair do site?": quem ficasse na página continuaria no container
// excluído, e a pessoa já confirmou a exclusão.
void TirarAbasDoContainer(Profile* profile, std::string_view id);

// Menu de contexto da aba: "Abrir em container" com os containers do
// perfil (e "Sem container", se a aba está em um). Reabre a aba no
// escolhido e fecha a original.
std::unique_ptr<ui::SimpleMenuModel> CriarSubmenuDaAba(TabStripModel* tab_strip,
                                                       int index);

// Menu de contexto da aba: "Mover para o espaço" com os outros espaços do
// perfil. Quem move é a janela (navegador/browser/ui/espacos.cc, que mora
// no //chrome/browser/ui:ui e não pode ser chamado daqui): ela se registra
// com DefinirMoverAba.
using MoverAba = base::RepeatingCallback<
    void(TabStripModel* tab_strip, int index, const std::string& espaco)>;
void DefinirMoverAba(MoverAba mover);
std::unique_ptr<ui::SimpleMenuModel> CriarSubmenuDeEspacos(
    TabStripModel* tab_strip,
    int index);

// Menu de contexto da aba: "Fixar no espaço" (solto, numa pasta do espaço
// ou numa pasta nova; ou "Desafixar", se a aba já é de um site fixado). Quem
// fixa é a área dos fixados (navegador/browser/ui/fixos.cc), registrada com
// DefinirFixarAba; `destino` é o id da pasta, vazio (solto) ou um dos dois
// abaixo.
inline constexpr char kFixarNovaPasta[] = "*nova*";
inline constexpr char kFixarDesafixar[] = "*desafixar*";
using FixarAba = base::RepeatingCallback<
    void(TabStripModel* tab_strip, int index, const std::string& destino)>;
void DefinirFixarAba(FixarAba fixar);
// O mesmo "Fixar no espaço", de fora do menu (o atalho).
void FixarAbaNoEspaco(TabStripModel* tab_strip,
                      int index,
                      const std::string& destino);
std::unique_ptr<ui::SimpleMenuModel> CriarSubmenuFixar(TabStripModel* tab_strip,
                                                       int index);

// "Configurações do Navegador…" no menu do logo (o AppMenuModel também não
// enxerga o //chrome/browser/ui:ui): espacos.cc registra quem abre.
// `containers`: direto na página Containers ("Gerenciar containers…").
using AbrirConfiguracoes =
    base::RepeatingCallback<void(BrowserWindowInterface* browser,
                                 bool containers)>;
void DefinirAbrirConfiguracoes(AbrirConfiguracoes abrir);

// Uma ação da janela (as dos atalhos, ex. "memoria") pedida de quem não
// enxerga o //chrome/browser/ui:ui (o menu do logo). espacos.cc registra.
using ExecutarAcaoDaJanela =
    base::RepeatingCallback<void(BrowserWindowInterface* browser,
                                 const std::string& acao)>;
void DefinirExecutarAcao(ExecutarAcaoDaJanela executar);
void ExecutarAcao(BrowserWindowInterface* browser, const std::string& acao);
// O atalho em uso pra ação (Configurações → Atalhos), pra mostrar no menu.
using LerAtalhoDaAcao = base::RepeatingCallback<std::optional<ui::Accelerator>(
    Profile* profile,
    const std::string& acao)>;
void DefinirAtalhoDaAcao(LerAtalhoDaAcao ler);
std::optional<ui::Accelerator> AtalhoDaAcao(Profile* profile,
                                            const std::string& acao);
void MostrarConfiguracoes(BrowserWindowInterface* browser,
                          bool containers = false);

// Menu de contexto de um link: "Abrir link em container". Abre o link numa
// aba nova (em segundo plano, como "abrir link em nova aba") ao lado da aba
// de origem.
std::unique_ptr<ui::SimpleMenuModel> CriarSubmenuDoLink(
    TabStripModel* tab_strip,
    content::WebContents* origem,
    const GURL& link);

// Menu do botão "Nova aba": "Nova aba em container".
std::unique_ptr<ui::SimpleMenuModel> CriarSubmenuNovaAba(
    TabStripModel* tab_strip);

}  // namespace navegador::containers

#endif  // NAVEGADOR_BROWSER_UI_CONTAINERS_CONTAINERS_UI_H_
