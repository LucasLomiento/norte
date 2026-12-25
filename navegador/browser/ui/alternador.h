// Alternador do Ctrl+Tab: com o Ctrl apertado, um cartão no meio da janela
// mostra as abas do espaço por ordem de uso, com a miniatura de cada uma;
// soltar o Ctrl vai pra escolhida. Um toque rápido só troca pra última usada,
// sem desenhar nada.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_ALTERNADOR_H_
#define NAVEGADOR_BROWSER_UI_ALTERNADOR_H_

class BrowserWindowInterface;

namespace navegador::alternador {

// Um Ctrl+Tab (ou Ctrl+Shift+Tab, com `pra_frente` false). Devolve false se
// não é o caso (desligado nas Configurações, menos de duas abas, janela que
// não é comum, comando que não veio do teclado): aí segue o do Chromium.
bool Avancar(BrowserWindowInterface* browser, bool pra_frente);

}  // namespace navegador::alternador

#endif  // NAVEGADOR_BROWSER_UI_ALTERNADOR_H_
