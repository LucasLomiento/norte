// Se uma cor tem matiz (azul, verde, laranja) ou é preto, cinza ou branco.
// Uma regra só pra tudo o que se tinge com a cor do espaço: tingir com uma
// cor sem matiz deixa só sujeira cinza. Só cabeçalho: entra em alvos que não
// podem depender uns dos outros (cores.cc, inicio.cc, luz_do_espaco.cc).

#ifndef NAVEGADOR_BROWSER_UI_MATIZ_H_
#define NAVEGADOR_BROWSER_UI_MATIZ_H_

#include "third_party/skia/include/core/SkColor.h"
#include "ui/gfx/color_utils.h"

namespace navegador::matiz {

inline constexpr double kSaturacaoMinima = 0.15;

inline bool Tem(SkColor cor) {
  color_utils::HSL hsl;
  color_utils::SkColorToHSL(cor, &hsl);
  return hsl.s >= kSaturacaoMinima;
}

}  // namespace navegador::matiz

#endif  // NAVEGADOR_BROWSER_UI_MATIZ_H_
