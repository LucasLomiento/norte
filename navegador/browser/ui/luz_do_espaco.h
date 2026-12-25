// A luz do espaço: a cor do espaço da janela, bem fraca, no canto de cima à
// esquerda da barra de navegação, como a luz da nova aba. Com a lateral
// recolhida, é o que diz em que espaço a janela está, com qualquer site
// aberto (a luz da nova aba só aparece na aba vazia).
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_LUZ_DO_ESPACO_H_
#define NAVEGADOR_BROWSER_UI_LUZ_DO_ESPACO_H_

#include <memory>

class BrowserView;
class CustomCornersBackground;

namespace views {
class View;
}  // namespace views

namespace navegador::luz_do_espaco {

// O fundo da barra de navegação (ToolbarView), com a luz por cima. É um
// CustomCornersBackground: o layout das abas verticais confere o tipo (AsA)
// e acerta os cantos e os recortes dele.
std::unique_ptr<CustomCornersBackground> FundoDaBarra(
    views::View& barra,
    BrowserView& browser_view);

}  // namespace navegador::luz_do_espaco

#endif  // NAVEGADOR_BROWSER_UI_LUZ_DO_ESPACO_H_
