#include "navegador/browser/ui/luz_do_espaco.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>

#include "base/memory/raw_ref.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/custom_corners_background.h"
#include "chrome/browser/ui/views/location_bar/location_bar_view.h"
#include "navegador/browser/ui/espacos.h"
#include "navegador/browser/ui/matiz.h"
#include "third_party/skia/include/core/SkColor.h"
#include "third_party/skia/include/core/SkMatrix.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/views/view.h"

namespace navegador::luz_do_espaco {

namespace {

// A luz é uma elipse com o centro no canto de cima, atrás de voltar, avançar
// e recarregar, e acaba onde começa a caixa do endereço. A caixa tem a cor da
// barra e não aparece; com a luz passando por trás dela, ela virava uma
// cápsula escura no meio da luz. Na altura, apaga antes da borda de baixo da
// barra: com um raio fixo de 52 ela ainda chegava na borda (uns 40) e
// terminava num corte reto em cima da página. Fração da altura da barra.
constexpr float kAlturaDaLuz = 0.8f;
// A queda é (1 - t)², sem inclinação no fim: nenhuma borda onde a luz acaba.
constexpr size_t kParadas = 6;
// Sem a caixa do endereço (barra escondida no meio da animação, por exemplo).
constexpr float kRaioPadrao = 118.0f;
constexpr float kRaioMinimo = 64.0f;
constexpr float kRaioMaximo = 220.0f;

// Força no canto (a barra tem a cor do site aberto).
constexpr float kForcaNaBarraEscura = 0.34f;
constexpr float kForcaNaBarraClara = 0.26f;

// A cor do espaço como luz: clareada na barra escura (o azul-marinho do
// espaço mal aparecia sobre o grafite) e escurecida na clara.
std::optional<SkColor> CorDaLuz(SkColor espaco, bool barra_escura) {
  // Cor sem matiz não acende: clareada ela vira uma mancha cinza, que nos
  // sites claros parece sujeira. Espaço sem cor fica sem luz, e o outro se
  // distingue pela luz dele.
  if (!matiz::Tem(espaco)) {
    return std::nullopt;
  }
  color_utils::HSL hsl;
  color_utils::SkColorToHSL(espaco, &hsl);
  hsl.l = barra_escura ? std::max(hsl.l, 0.62) : std::min(hsl.l, 0.45);
  return color_utils::HSLToSkColor(hsl, SK_AlphaOPAQUE);
}

SkColor4f ComForca(SkColor cor, float forca) {
  SkColor4f resultado = SkColor4f::FromColor(cor);
  resultado.fA = forca;
  return resultado;
}

class FundoComLuz : public CustomCornersBackground {
 public:
  FundoComLuz(views::View& barra, BrowserView& browser_view)
      : CustomCornersBackground(barra,
                                browser_view,
                                CustomCornersBackground::ToolbarTheme(),
                                CustomCornersBackground::FrameTheme()),
        browser_view_(browser_view) {}

  // Do começo da barra até a caixa do endereço.
  float AteOEndereco(views::View* barra) const {
    const LocationBarView* endereco = browser_view_->GetLocationBarView();
    if (!endereco || !endereco->GetVisible() ||
        !barra->Contains(endereco)) {
      return kRaioPadrao;
    }
    const gfx::RectF caixa = views::View::ConvertRectToTarget(
        endereco, barra, gfx::RectF(endereco->GetLocalBounds()));
    return std::clamp(caixa.x(), kRaioMinimo, kRaioMaximo);
  }

  // views::Background:
  void Paint(gfx::Canvas* canvas, views::View* view) const override {
    CustomCornersBackground::Paint(canvas, view);
    const ui::ColorProvider* cores = view->GetColorProvider();
    if (!is_visible() || !cores || view->width() <= 0 ||
        view->height() <= 0) {
      return;
    }
    // Janela anônima, de app ou sem espaço focado: sem luz. Trocar de espaço
    // troca o tema da janela (FaixaDeEspacos::AtualizarTom), e o
    // CustomCornersBackground repinta a barra no OnViewThemeChanged.
    const std::optional<SkColor> espaco =
        espacos::CorDaJanela(browser_view_->browser());
    if (!espaco) {
      return;
    }
    const bool escura = color_utils::IsDark(cores->GetColor(kColorToolbar));
    const std::optional<SkColor> cor = CorDaLuz(*espaco, escura);
    if (!cor) {
      return;
    }
    const float forca = escura ? kForcaNaBarraEscura : kForcaNaBarraClara;
    // Cai mais rápido no começo, como uma luz (o linear parecia uma faixa), e
    // chega a zero devagar.
    std::array<SkColor4f, kParadas> tons;
    std::array<SkScalar, kParadas> paradas;
    for (size_t i = 0; i < kParadas; ++i) {
      const float t = static_cast<float>(i) / (kParadas - 1);
      paradas[i] = t;
      tons[i] = ComForca(*cor, forca * (1.0f - t) * (1.0f - t));
    }
    const float largura = AteOEndereco(view);
    const float altura = view->height() * kAlturaDaLuz;
    // O canto de cima no começo da linha (à direita da tela em RTL).
    const SkPoint centro =
        SkPoint::Make(static_cast<float>(view->GetMirroredXInView(0)), 0.0f);
    // Gradiente circular achatado na altura (em volta de y = 0, onde está o
    // centro): elipse.
    const SkMatrix achatar = SkMatrix::Scale(1.0f, altura / largura);

    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setShader(cc::PaintShader::MakeRadialGradient(
        centro, largura, tons.data(), paradas.data(), kParadas,
        SkTileMode::kClamp,
        SkGradient::Interpolation(), /*flags=*/0, &achatar));

    gfx::ScopedCanvas guardado(canvas);
    // Só dentro do desenho do fundo (cantos e recortes do cartão).
    canvas->ClipPath(GetBackgroundPath(), /*do_anti_alias=*/true);
    canvas->DrawRect(gfx::RectF(view->GetLocalBounds()), flags);
  }

 private:
  const raw_ref<BrowserView> browser_view_;
};

}  // namespace

std::unique_ptr<CustomCornersBackground> FundoDaBarra(
    views::View& barra,
    BrowserView& browser_view) {
  return std::make_unique<FundoComLuz>(barra, browser_view);
}

}  // namespace navegador::luz_do_espaco
