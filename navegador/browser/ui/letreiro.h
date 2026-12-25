// Letreiro do espaço: ao trocar de espaço com a lateral escondida, uma
// pílula com a cor e o nome do espaço aparece no alto da página e some
// sozinha. Com a lateral à vista não aparece: o nome já está nela.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_LETREIRO_H_
#define NAVEGADOR_BROWSER_UI_LETREIRO_H_

class BrowserWindowInterface;

namespace views {
class View;
}  // namespace views

namespace navegador::espacos {
struct Espaco;
}  // namespace navegador::espacos

namespace navegador::letreiro {

// `lateral`: a da janela; enquanto ela estiver à vista (aberta ou flutuando
// por cima da página), nada aparece. `pra_frente`: o sentido da troca (de que
// lado a pílula entra).
void Mostrar(BrowserWindowInterface* browser,
             views::View* lateral,
             const espacos::Espaco& espaco,
             bool pra_frente);

}  // namespace navegador::letreiro

#endif  // NAVEGADOR_BROWSER_UI_LETREIRO_H_
