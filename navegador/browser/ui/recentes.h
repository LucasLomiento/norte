// As janelas que a sessão trouxe de volta saem da lista das fechadas.
//
// Ao sair, cada janela vai pra lista das fechadas (é a rede de segurança se a
// sessão não voltar) e pra sessão. Com as duas valendo, o primeiro
// Ctrl+Shift+T depois de reabrir o navegador trazia uma cópia da janela
// inteira, e o "Continuar" da nova aba oferecia páginas que ninguém fechou.

#ifndef NAVEGADOR_BROWSER_UI_RECENTES_H_
#define NAVEGADOR_BROWSER_UI_RECENTES_H_

namespace navegador::recentes {

// Passa a conferir a lista a cada sessão que volta. Chamar mais de uma vez não
// custa nada.
void Vigiar();

}  // namespace navegador::recentes

#endif  // NAVEGADOR_BROWSER_UI_RECENTES_H_
