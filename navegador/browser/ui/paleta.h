// Paleta: uma caixa só, no meio da janela, pra achar qualquer coisa. Abas
// abertas (de todos os espaços), sites fixados, favoritos, histórico,
// espaços, comandos do Norte e conta de calculadora. Ctrl+Shift+A
// (configurável), a lupa da lateral e o menu abrem; toma o lugar da busca de
// abas do Chromium, que não cabia nos 190 px da lateral.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_PALETA_H_
#define NAVEGADOR_BROWSER_UI_PALETA_H_

#include <string>

class BrowserWindowInterface;

namespace navegador::paleta {

// Abre a Paleta na janela (ou devolve o foco pro campo, se já está aberta),
// com `texto` no campo. Devolve false se a janela não é comum (app, pop-up):
// aí segue o do Chromium.
bool Abrir(BrowserWindowInterface* browser,
           const std::u16string& texto = std::u16string());

}  // namespace navegador::paleta

#endif  // NAVEGADOR_BROWSER_UI_PALETA_H_
