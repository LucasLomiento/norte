// O comum das pílulas por cima da página: o aviso de aba nova (aba_nova.cc),
// o aviso com "Desfazer" (desfazer.cc) e o letreiro do espaço (letreiro.cc).
// Todas são filhas da área das páginas (BrowserView::contents_container),
// fora do layout dela, com camada própria pra ficar por cima da página.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_PILULA_H_
#define NAVEGADOR_BROWSER_UI_PILULA_H_

#include <algorithm>

#include "base/functional/bind.h"
#include "base/location.h"
#include "base/memory/weak_ptr.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "cc/paint/paint_flags.h"
#include "navegador/browser/ui/movimento.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/compositor/layer_animator.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"

namespace navegador::pilula {

inline constexpr int kMargem = 12;

// Ids (views::View::SetID) dentro da área das páginas: cada pílula se acha
// por eles, sem tabela de janelas.
inline constexpr int kIdAbaNova = 0x6E4E;
inline constexpr int kIdDesfazer = 0x6E44;
inline constexpr int kIdLetreiro = 0x6E4C;

inline void Preparar(views::View* pilula, int id) {
  pilula->SetID(id);
  pilula->SetPaintToLayer();
  pilula->layer()->SetFillsBoundsOpaquely(false);
  pilula->layer()->SetOpacity(0.0f);
  pilula->SetProperty(views::kViewIgnoredByLayoutKey, true);
}

inline views::View* Achar(const views::View* area, int id) {
  const auto achada =
      std::ranges::find(area->children(), id, &views::View::GetID);
  return achada == area->children().end() ? nullptr : achada->get();
}

// As cores dos avisos do Chromium ("Link copiado"): as das abas seguem a cor
// do site e sumiam numa página clara.
inline void PintarFundo(gfx::Canvas* canvas, const views::View* pilula) {
  cc::PaintFlags fundo;
  fundo.setAntiAlias(true);
  fundo.setColor(
      pilula->GetColorProvider()->GetColor(ui::kColorToastBackground));
  canvas->DrawRoundRect(pilula->GetLocalBounds(), pilula->height() / 2, fundo);
}

// No meio, embaixo: no canto esquerdo fica o endereço do link sob o ponteiro
// (o Ctrl+clique deixa o ponteiro em cima do link).
inline gfx::Rect NoPe(const views::View* area,
                      int largura,
                      int altura,
                      int subida) {
  const int cabe = std::clamp(area->width() - 2 * kMargem, 0, largura);
  return gfx::Rect((area->width() - cabe) / 2,
                   area->height() - altura - 2 * kMargem - subida, cabe,
                   altura);
}

// Quanto subir pra não cobrir a outra pílula do pé da página.
inline int SubidaAcimaDe(const views::View* area, int id_da_outra) {
  const views::View* outra = Achar(area, id_da_outra);
  return outra && outra->GetVisible() ? outra->height() + 8 : 0;
}

// Tira na próxima volta: o pedido pode vir da própria pílula (o clique nela,
// o fim da animação dela).
inline void Tirar(base::WeakPtr<views::View> vista) {
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(
                     [](base::WeakPtr<views::View> vista) {
                       if (vista && vista->parent()) {
                         vista->parent()->RemoveChildViewT(vista.get());
                       }
                     },
                     vista));
}

// Some já, sem animação. Sem o id, a próxima pílula do mesmo tipo não
// reaproveita esta, que está de saída.
inline void Dispensar(base::WeakPtr<views::View> pilula) {
  if (!pilula) {
    return;
  }
  pilula->SetID(0);
  pilula->SetVisible(false);
  Tirar(pilula);
}

// `desvio`: de quantos px (na horizontal) ela vem. Quem estava sumindo tem
// de anular antes os WeakPtr dados ao Sumir: a animação nova interrompe a
// velha, e a remoção pendente levaria a pílula junto.
inline void Aparecer(views::View* pilula,
                     base::TimeDelta tempo,
                     int desvio = 0) {
  ui::Layer* camada = pilula->layer();
  if (!movimento::Permitido()) {
    camada->GetAnimator()->StopAnimating();
    camada->SetTransform(gfx::Transform());
    camada->SetOpacity(1.0f);
    return;
  }
  if (desvio != 0) {
    gfx::Transform inicio;
    inicio.Translate(desvio, 0);
    camada->SetTransform(inicio);
  }
  views::AnimationBuilder()
      .SetPreemptionStrategy(
          ui::LayerAnimator::IMMEDIATELY_ANIMATE_TO_NEW_TARGET)
      .Once()
      .SetDuration(tempo)
      .SetTransform(camada, gfx::Transform(), gfx::Tween::EASE_OUT)
      .SetOpacity(camada, 1.0f, gfx::Tween::EASE_OUT);
}

inline void Sumir(base::WeakPtr<views::View> pilula, base::TimeDelta tempo) {
  if (!pilula) {
    return;
  }
  if (!movimento::Permitido()) {
    Dispensar(pilula);
    return;
  }
  views::AnimationBuilder()
      .SetPreemptionStrategy(
          ui::LayerAnimator::IMMEDIATELY_ANIMATE_TO_NEW_TARGET)
      .OnEnded(base::BindOnce(&Tirar, pilula))
      .OnAborted(base::BindOnce(&Tirar, pilula))
      .Once()
      .SetDuration(tempo)
      .SetOpacity(pilula->layer(), 0.0f, gfx::Tween::EASE_IN);
}

}  // namespace navegador::pilula

#endif  // NAVEGADOR_BROWSER_UI_PILULA_H_
