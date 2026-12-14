// Aviso de download com a lateral escondida, quando o botão de downloads está
// fora de vista e nada na tela dizia que algo começou a baixar. Um cometa na
// cor do espaço sai do ponteiro e pousa no canto de baixo à esquerda, onde o
// botão aparece quando a lateral abre. Ali fica um anel pequeno com o
// progresso até terminar: no fim, um ✓ e ele some. Com "menos movimento" no
// sistema, sem o cometa: só o anel.
//
// Quem chama é o botão de downloads (botao.cc), que sabe se está à vista e
// recebe o progresso.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_DOWNLOADS_COMETA_H_
#define NAVEGADOR_BROWSER_UI_DOWNLOADS_COMETA_H_

#include "base/functional/callback_forward.h"

namespace views {
class View;
}  // namespace views

namespace navegador::downloads {

struct Progresso;

// Solta o cometa por cima de `area` (as páginas da janela), do ponteiro até o
// canto; com o ponteiro fora das páginas, do meio delas. `pousou` roda quando
// ele chega (na hora, sem animação).
void LancarCometa(views::View* area, base::OnceClosure pousou);

// Põe o anel no canto de `area` e devolve ele pra receber o progresso. É
// filho de `area` e some sozinho quando os downloads acabam.
views::View* PorAnel(views::View* area, const Progresso& progresso);
void AtualizarAnel(views::View* anel, const Progresso& progresso);
// Tira o anel na hora: a lateral abriu e o botão mostra o progresso.
void TirarAnel(views::View* anel);

}  // namespace navegador::downloads

#endif  // NAVEGADOR_BROWSER_UI_DOWNLOADS_COMETA_H_
