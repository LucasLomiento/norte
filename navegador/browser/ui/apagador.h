// Apagar do site (como o Zap do Arc): aponta um pedaço da página (um aviso,
// uma coluna, um botão que atrapalha), clica e ele some, agora e nas próximas
// visitas. O que foi apagado fica em kApagadosPref, separado do CSS que a
// pessoa escreve, e volta pelo editor de estilo do site. Na janela anônima só
// some da página aberta.
//
// Clique ou Enter apaga, as setas para cima e para baixo alargam e estreitam
// o pedaço, Ctrl+Z desfaz, Esc sai. A camada que aparece na página é o
// apagador_js.h.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_APAGADOR_H_
#define NAVEGADOR_BROWSER_UI_APAGADOR_H_

namespace content {
class WebContents;
}  // namespace content

namespace navegador::apagador {

// Liga o modo de apagar em `pagina` (nada, fora de http/https). Acaba sozinho
// quando a página troca ou a aba fecha.
void Comecar(content::WebContents* pagina);

// O modo está ligado em `pagina` (a camada dele está por cima dela).
bool Ligado(content::WebContents* pagina);

}  // namespace navegador::apagador

#endif  // NAVEGADOR_BROWSER_UI_APAGADOR_H_
