#ifndef NAVEGADOR_BROWSER_UI_MOVIMENTO_H_
#define NAVEGADOR_BROWSER_UI_MOVIMENTO_H_

#include "base/time/time.h"
#include "ui/gfx/animation/animation.h"

namespace navegador::movimento {

// No modo foco, a página acompanha as duas barras ao mesmo tempo.
inline constexpr auto kExpandir = base::Milliseconds(220);
inline constexpr auto kRecolher = base::Milliseconds(190);

// A lateral na borda e a barra no topo usam o mesmo ritmo. A contagem
// da folga da lateral também precisa saber quando termina a abertura.
inline constexpr auto kAbrirFlutuante = base::Milliseconds(190);
inline constexpr auto kFecharFlutuante = base::Milliseconds(140);

// No Linux o Chromium consulta o toolkit para as animações da interface.
// PrefersReducedMotion também leva em conta --force-prefers-reduced-motion.
inline bool Permitido() {
  return gfx::Animation::ShouldRenderRichAnimation() &&
         !gfx::Animation::PrefersReducedMotion();
}

inline base::TimeDelta Duracao(base::TimeDelta tempo) {
  return Permitido() ? tempo : base::TimeDelta();
}

}  // namespace navegador::movimento

#endif  // NAVEGADOR_BROWSER_UI_MOVIMENTO_H_
