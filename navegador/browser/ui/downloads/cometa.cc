#include "navegador/browser/ui/downloads/cometa.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/location.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "navegador/browser/ui/abas/abas.h"
#include "navegador/browser/ui/downloads/ponte.h"
#include "navegador/browser/ui/movimento.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/display/screen.h"
#include "ui/gfx/animation/animation.h"
#include "ui/gfx/animation/animation_delegate.h"
#include "ui/gfx/animation/linear_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/cubic_bezier.h"
#include "ui/gfx/geometry/point_f.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_conversions.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/view_observer.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

namespace navegador::downloads {

namespace {

// O centro do anel fica a 20 px da esquerda, no canto onde o botão de
// downloads aparece quando a lateral abre, e logo acima da bolha do endereço
// do link (StatusBubbleViews, uns 26 px de altura, presa no mesmo canto): no
// clique o ponteiro ainda está no link, e o anel cobria o começo do endereço.
constexpr float kDoCanto = 20.0f;
constexpr float kDeBaixo = 46.0f;
constexpr int kAnel = 26;
constexpr float kRaioDoAnel = 10.0f;
constexpr int kIcone = 12;

// Voo: de 600 ms a 1 s, conforme a distância (no protótipo que ele aprovou,
// uns 500 px levavam 0,8 s).
constexpr float kVooMinimo = 600.0f;
constexpr float kVooMaximo = 1000.0f;
constexpr float kVooPorPixel = 0.35f;
// Depois de chegar: a cabeça apaga, a onda abre e o brilho do canto passa.
constexpr float kApagarCabeca = 90.0f;
constexpr float kOnda = 670.0f;
constexpr float kBrilhoSobe = 170.0f;
constexpr float kPouso = 900.0f;
// O brilho do canto: um quarto de círculo, bem fraco.
constexpr float kRaioDoBrilho = 120.0f;
constexpr float kForcaDoBrilho = 0.22f;

// Some no fim da animação (ou na hora, sem animação).
void SumirDepois(base::WeakPtr<views::View> vista) {
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(
                     [](base::WeakPtr<views::View> vista) {
                       if (vista && vista->parent()) {
                         vista->parent()->RemoveChildViewT(vista.get());
                       }
                     },
                     vista));
}

float Entre(float a, float b, float t) {
  return a + (b - a) * t;
}

// De 0 a 1 entre `de` e `ate`, parado fora.
float Fase(float x, float de, float ate) {
  return std::clamp((x - de) / (ate - de), 0.0f, 1.0f);
}

SkColor4f ComAlfa(SkColor cor, float alfa) {
  return SkColor4f::FromColor(
      SkColorSetA(cor, static_cast<U8CPU>(std::clamp(alfa, 0.0f, 1.0f) * 255)));
}

gfx::PointF Canto(const views::View* area) {
  return gfx::PointF(kDoCanto, area->height() - kDeBaixo);
}

// De onde o cometa sai: do ponteiro, se ele está nesta janela, em cima das
// páginas; senão (download pelo teclado, ponteiro noutra janela), do meio.
// `PonteiroEmCima` porque no Wayland o `IsMouseHovered()` sozinho mente com
// duas janelas.
gfx::PointF Origem(const views::View* area) {
  display::Screen* tela = display::Screen::Get();
  if (tela && abas::PonteiroEmCima(area)) {
    gfx::Point ponto = tela->GetCursorScreenPoint();
    views::View::ConvertPointFromScreen(area, &ponto);
    if (area->GetLocalBounds().Contains(ponto)) {
      return gfx::PointF(ponto);
    }
  }
  return gfx::PointF(area->width() / 2.0f, area->height() / 2.0f);
}

// O cometa: um ponto na cor do espaço, com um rastro curto, que vai do
// ponteiro ao canto; ao chegar, uma onda e um brilho fraco no canto. A
// camada cobre as páginas inteiras, mas cada quadro só repinta em volta do
// cometa: com o vidro do Hyprland, repintar a janela toda a cada quadro
// custa caro (a prévia da divisão aprendeu isso na -57).
class Cometa : public views::View, public gfx::AnimationDelegate {
  METADATA_HEADER(Cometa, views::View)

 public:
  Cometa(gfx::PointF de, gfx::PointF ate, base::OnceClosure pousou)
      : de_(de),
        ate_(ate),
        // Sai quase reto pro lado e desce pro canto no fim: a curva do
        // protótipo.
        controle_(Entre(ate.x(), de.x(), 0.29f), Entre(de.y(), ate.y(), 0.08f)),
        voo_(std::clamp(kVooMinimo + kVooPorPixel * (ate - de).Length(),
                        kVooMinimo, kVooMaximo)),
        pousou_(std::move(pousou)),
        animacao_(base::Milliseconds(voo_ + kPouso),
                  gfx::LinearAnimation::kDefaultFrameRate,
                  this) {
    SetPaintToLayer();
    layer()->SetFillsBoundsOpaquely(false);
    SetCanProcessEventsWithinSubtree(false);
    SetProperty(views::kViewIgnoredByLayoutKey, true);
  }

  void Comecar() {
    SetBoundsRect(parent()->GetLocalBounds());
    animacao_.Start();
  }

  // gfx::AnimationDelegate:
  void AnimationProgressed(const gfx::Animation* animacao) override {
    agora_ = static_cast<float>(animacao_.GetCurrentValue()) * (voo_ + kPouso);
    if (pousou_ && agora_ >= voo_) {
      std::move(pousou_).Run();
    }
    const gfx::Rect ocupado = Ocupado();
    SchedulePaintInRect(gfx::UnionRects(ocupado, ultimo_));
    ultimo_ = ocupado;
  }
  void AnimationEnded(const gfx::Animation* animacao) override { Acabar(); }
  void AnimationCanceled(const gfx::Animation* animacao) override { Acabar(); }

  // views::View:
  // As cores vêm do tema e a pintura fica guardada: sem repintar, o desenho
  // ficava com as cores de antes ao trocar claro/escuro ou a cor do espaço.
  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    SchedulePaint();
  }

  void OnPaint(gfx::Canvas* canvas) override {
    const SkColor destaque = GetColorProvider()->GetColor(ui::kColorAccent);
    if (agora_ < voo_ + kApagarCabeca) {
      PintarCabeca(canvas, destaque);
    }
    if (agora_ >= voo_) {
      PintarPouso(canvas, destaque, agora_ - voo_);
    }
  }

 private:
  void Acabar() {
    if (pousou_) {
      std::move(pousou_).Run();
    }
    SumirDepois(weak_factory_.GetWeakPtr());
  }

  // Quanto do voo já foi (0 a 1), com a entrada e a chegada suaves.
  float Voo() const { return std::min(agora_ / voo_, 1.0f); }
  float Andado() const {
    return static_cast<float>(suave_.Solve(static_cast<double>(Voo())));
  }

  gfx::PointF NaCurva(float u) const {
    const float v = 1.0f - u;
    return gfx::PointF(
        v * v * de_.x() + 2 * v * u * controle_.x() + u * u * ate_.x(),
        v * v * de_.y() + 2 * v * u * controle_.y() + u * u * ate_.y());
  }

  // O rastro cresce na saída, estica um pouco menos no meio e encolhe ao
  // chegar, como no protótipo.
  float Rastro() const {
    const float t = Voo();
    if (t < 0.32f) {
      return Entre(6, 40, t / 0.32f);
    }
    if (t < 0.74f) {
      return Entre(40, 36, (t - 0.32f) / 0.42f);
    }
    return Entre(36, 8, Fase(t, 0.74f, 1.0f));
  }

  // Os pontos do rastro, da cabeça pra trás, andando na curva até somar o
  // comprimento dele.
  std::vector<gfx::PointF> PontosDoRastro() const {
    float u = Andado();
    std::vector<gfx::PointF> pontos = {NaCurva(u)};
    float falta = Rastro();
    while (falta > 0 && u > 0) {
      u = std::max(0.0f, u - 0.004f);
      const gfx::PointF ponto = NaCurva(u);
      falta -= (ponto - pontos.back()).Length();
      pontos.push_back(ponto);
    }
    return pontos;
  }

  // Onde desenha neste quadro (com folga pro brilho da cabeça).
  gfx::Rect Ocupado() const {
    gfx::RectF ocupado;
    if (agora_ < voo_ + kApagarCabeca) {
      const std::vector<gfx::PointF> pontos = PontosDoRastro();
      gfx::RectF rastro(pontos.front(), gfx::SizeF());
      for (const gfx::PointF& ponto : pontos) {
        rastro.Union(gfx::RectF(ponto, gfx::SizeF(0.01f, 0.01f)));
      }
      rastro.Outset(14);
      ocupado.Union(rastro);
    }
    if (agora_ >= voo_) {
      ocupado.Union(gfx::RectF(0, height() - kRaioDoBrilho, kRaioDoBrilho,
                               kRaioDoBrilho));
    }
    return gfx::ToEnclosingRect(ocupado);
  }

  void PintarCabeca(gfx::Canvas* canvas, SkColor destaque) {
    const float alfa = 1.0f - Fase(agora_, voo_, voo_ + kApagarCabeca);
    const std::vector<gfx::PointF> pontos = PontosDoRastro();
    const gfx::PointF cabeca = pontos.front();
    if (pontos.size() >= 2) {
      // O rastro: um traço que some pra trás.
      SkPathBuilder caminho;
      caminho.moveTo(gfx::PointFToSkPoint(pontos.back()));
      for (auto it = pontos.rbegin() + 1; it != pontos.rend(); ++it) {
        caminho.lineTo(gfx::PointFToSkPoint(*it));
      }
      const SkPoint pontas[2] = {gfx::PointFToSkPoint(pontos.back()),
                                 gfx::PointFToSkPoint(cabeca)};
      const SkColor4f cores[2] = {ComAlfa(destaque, 0), ComAlfa(destaque, alfa)};
      cc::PaintFlags traco;
      traco.setAntiAlias(true);
      traco.setStyle(cc::PaintFlags::kStroke_Style);
      traco.setStrokeWidth(3.5f);
      traco.setStrokeCap(cc::PaintFlags::kRound_Cap);
      traco.setStrokeJoin(cc::PaintFlags::kRound_Join);
      traco.setShader(cc::PaintShader::MakeLinearGradient(
          pontas, cores, nullptr, 2, SkTileMode::kClamp));
      canvas->DrawPath(caminho.detach(), traco);
    }
    // O brilho em volta da cabeça e a cabeça.
    const SkColor4f brilho[2] = {ComAlfa(destaque, 0.45f * alfa),
                                 ComAlfa(destaque, 0)};
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setShader(cc::PaintShader::MakeRadialGradient(
        gfx::PointFToSkPoint(cabeca), 11, brilho, nullptr, 2,
        SkTileMode::kClamp));
    canvas->DrawCircle(cabeca, 11, flags);
    flags.setShader(nullptr);
    flags.setColor(SkColorSetA(destaque, static_cast<U8CPU>(alfa * 255)));
    canvas->DrawCircle(cabeca, 4, flags);
  }

  void PintarPouso(gfx::Canvas* canvas, SkColor destaque, float desde) {
    // O brilho do canto, centrado no canto da janela.
    const float forca =
        desde < kBrilhoSobe
            ? kForcaDoBrilho * desde / kBrilhoSobe
            : kForcaDoBrilho * (1.0f - Fase(desde, kBrilhoSobe, kPouso));
    if (forca > 0) {
      const gfx::PointF canto(0, height());
      const SkColor4f cores[2] = {ComAlfa(destaque, forca),
                                  ComAlfa(destaque, 0)};
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setShader(cc::PaintShader::MakeRadialGradient(
          gfx::PointFToSkPoint(canto), kRaioDoBrilho, cores, nullptr, 2,
          SkTileMode::kClamp));
      canvas->DrawCircle(canto, kRaioDoBrilho, flags);
    }
    // A onda: um anel fino que abre e apaga no lugar do botão.
    const float onda = Fase(desde, 0, kOnda);
    if (onda < 1.0f) {
      const float t = static_cast<float>(
          gfx::Tween::CalculateValue(gfx::Tween::EASE_OUT, onda));
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setStyle(cc::PaintFlags::kStroke_Style);
      flags.setStrokeWidth(1.5f);
      flags.setColor(
          SkColorSetA(destaque, static_cast<U8CPU>(0.85f * (1 - t) * 255)));
      canvas->DrawCircle(ate_, 16.0f * Entre(0.45f, 1.7f, t), flags);
    }
  }

  const gfx::PointF de_;
  const gfx::PointF ate_;
  const gfx::PointF controle_;
  // Em milissegundos.
  const float voo_;
  float agora_ = 0;
  base::OnceClosure pousou_;
  const gfx::CubicBezier suave_{0.5, 0, 0.25, 1};
  gfx::Rect ultimo_;
  gfx::LinearAnimation animacao_;
  base::WeakPtrFactory<views::View> weak_factory_{this};
};

BEGIN_METADATA(Cometa)
END_METADATA

// O anel no canto: o progresso dos downloads da janela, como o anel em volta
// do botão da lateral. Não pega clique (a página embaixo continua clicável).
class Anel : public views::View, public views::ViewObserver {
  METADATA_HEADER(Anel, views::View)

 public:
  explicit Anel(const Progresso& progresso) : progresso_(progresso) {
    SetPaintToLayer();
    layer()->SetFillsBoundsOpaquely(false);
    SetCanProcessEventsWithinSubtree(false);
    SetProperty(views::kViewIgnoredByLayoutKey, true);
  }

  void Atualizar(const Progresso& progresso) {
    progresso_ = progresso;
    if (progresso_.quantos > 0) {
      if (terminando_) {
        Retomar();
      }
      if (!Girando()) {
        giro_.Stop();
      } else if (!giro_.IsRunning()) {
        giro_.Start(FROM_HERE, base::Milliseconds(30),
                    base::BindRepeating(&Anel::Girar, base::Unretained(this)));
      }
      SchedulePaint();
      return;
    }
    if (!terminando_) {
      Terminar();
    }
  }

  void Tirar() { SumirDepois(weak_factory_.GetWeakPtr()); }

  // views::View:
  void AddedToWidget() override {
    if (!parent()) {
      return;
    }
    area_.Reset();
    area_.Observe(parent());
    Posicionar();
    if (movimento::Permitido()) {
      layer()->SetOpacity(0.0f);
      layer()->SetTransform(Escala(0.5f));
      views::AnimationBuilder()
          .Once()
          .SetDuration(base::Milliseconds(170))
          .SetOpacity(layer(), 1.0f, gfx::Tween::EASE_OUT)
          .SetTransform(layer(), gfx::Transform(), gfx::Tween::EASE_OUT);
    }
    Atualizar(progresso_);
  }

  // As cores vêm do tema e a pintura fica guardada: sem repintar, o desenho
  // ficava com as cores de antes ao trocar claro/escuro ou a cor do espaço.
  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    SchedulePaint();
  }

  void OnPaint(gfx::Canvas* canvas) override {
    // As cores dos avisos do Chromium, como a pílula da aba nova: as da
    // lateral seguem a cor do site e sumiam numa página clara.
    const ui::ColorProvider* cores = GetColorProvider();
    const SkColor fundo = cores->GetColor(ui::kColorToastBackground);
    const SkColor texto = cores->GetColor(ui::kColorToastForeground);
    const SkColor destaque = cores->GetColor(ui::kColorAccent);
    const gfx::PointF centro(width() / 2.0f, height() / 2.0f);

    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setColor(fundo);
    canvas->DrawCircle(centro, kAnel / 2.0f, flags);
    flags.setStyle(cc::PaintFlags::kStroke_Style);
    flags.setStrokeWidth(1);
    flags.setColor(SkColorSetA(texto, 0x1F));
    canvas->DrawCircle(centro, kAnel / 2.0f - 0.5f, flags);

    flags.setStrokeWidth(2);
    flags.setStrokeCap(cc::PaintFlags::kRound_Cap);
    flags.setColor(SkColorSetA(texto, 0x2E));
    canvas->DrawCircle(centro, kRaioDoAnel, flags);

    const bool concluido = terminando_ && concluido_;
    flags.setColor(destaque);
    if (concluido) {
      canvas->DrawCircle(centro, kRaioDoAnel, flags);
      // O ✓.
      SkPathBuilder certo;
      certo.moveTo(centro.x() - 3.5f, centro.y() + 0.2f);
      certo.lineTo(centro.x() - 1.1f, centro.y() + 2.6f);
      certo.lineTo(centro.x() + 3.5f, centro.y() - 2.2f);
      flags.setStrokeWidth(1.8f);
      flags.setStrokeJoin(cc::PaintFlags::kRound_Join);
      canvas->DrawPath(certo.detach(), flags);
      return;
    }
    if (!terminando_) {
      const SkRect caixa = gfx::RectFToSkRect(
          gfx::RectF(centro.x() - kRaioDoAnel, centro.y() - kRaioDoAnel,
                     2 * kRaioDoAnel, 2 * kRaioDoAnel));
      SkPathBuilder arco;
      if (progresso_.tamanho_conhecido) {
        arco.addArc(caixa, -90,
                    360.0f * std::max(progresso_.porcentagem, 3) / 100);
      } else {
        arco.addArc(caixa, angulo_, 90);
      }
      canvas->DrawPath(arco.detach(), flags);
    }
    const gfx::ImageSkia icone =
        gfx::CreateVectorIcon(kDownloadIcon, kIcone, SkColorSetA(texto, 0xE6));
    canvas->DrawImageInt(icone, (width() - icone.width()) / 2,
                         (height() - icone.height()) / 2);
  }

  // views::ViewObserver (as páginas, que mudam de tamanho com a janela):
  void OnViewBoundsChanged(views::View* area) override { Posicionar(); }
  void OnViewIsDeleting(views::View* area) override { area_.Reset(); }

 private:
  static gfx::Transform Escala(float escala) {
    gfx::Transform transformacao;
    transformacao.Translate(kAnel / 2.0f, kAnel / 2.0f);
    transformacao.Scale(escala, escala);
    transformacao.Translate(-kAnel / 2.0f, -kAnel / 2.0f);
    return transformacao;
  }

  void Posicionar() {
    if (!parent()) {
      return;
    }
    SetBounds(static_cast<int>(kDoCanto) - kAnel / 2,
              parent()->height() - static_cast<int>(kDeBaixo) - kAnel / 2,
              kAnel, kAnel);
  }

  // Com movimento reduzido, o arco de tamanho desconhecido fica parado.
  bool Girando() const {
    return progresso_.quantos > 0 && !progresso_.tamanho_conhecido &&
           movimento::Permitido();
  }

  void Girar() {
    angulo_ = (angulo_ + 12) % 360;
    // Janela minimizada ou escondida: o relógio para (volta no próximo
    // progresso).
    if (GetWidget() && GetWidget()->IsVisible() &&
        !GetWidget()->IsMinimized()) {
      SchedulePaint();
    } else {
      giro_.Stop();
    }
  }

  // Acabaram os downloads: o ✓ fica um instante e o anel some. Cancelado ou
  // com erro, some logo, sem o ✓.
  void Terminar() {
    terminando_ = true;
    concluido_ = progresso_.concluido_novo;
    giro_.Stop();
    SchedulePaint();
    espera_.Start(FROM_HERE,
                  concluido_ ? base::Milliseconds(1500)
                             : base::Milliseconds(400),
                  base::BindOnce(&Anel::Sumir, base::Unretained(this)));
  }

  // Outro download começou antes de o anel sumir: ele fica.
  void Retomar() {
    terminando_ = false;
    espera_.Stop();
    if (movimento::Permitido()) {
      views::AnimationBuilder()
          .Once()
          .SetDuration(base::Milliseconds(120))
          .SetOpacity(layer(), 1.0f, gfx::Tween::EASE_OUT)
          .SetTransform(layer(), gfx::Transform(), gfx::Tween::EASE_OUT);
    }
  }

  void Sumir() {
    if (!movimento::Permitido()) {
      Tirar();
      return;
    }
    // Só o fim tira o anel: se outro download interromper a animação
    // (Retomar), ele fica.
    views::AnimationBuilder()
        .OnEnded(base::BindOnce(&SumirDepois, weak_factory_.GetWeakPtr()))
        .Once()
        .SetDuration(base::Milliseconds(300))
        .SetOpacity(layer(), 0.0f, gfx::Tween::EASE_IN)
        .SetTransform(layer(), Escala(0.85f), gfx::Tween::EASE_IN);
  }

  Progresso progresso_;
  bool terminando_ = false;
  bool concluido_ = false;
  int angulo_ = 0;
  base::RepeatingTimer giro_;
  base::OneShotTimer espera_;
  base::ScopedObservation<views::View, views::ViewObserver> area_{this};
  base::WeakPtrFactory<views::View> weak_factory_{this};
};

BEGIN_METADATA(Anel)
END_METADATA

}  // namespace

void LancarCometa(views::View* area, base::OnceClosure pousou) {
  // Sem animação (menos movimento no sistema) ou sem espaço pra ela: só o
  // anel.
  if (!area || area->width() < 120 || area->height() < 120 ||
      !movimento::Permitido()) {
    std::move(pousou).Run();
    return;
  }
  auto* cometa = area->AddChildView(
      std::make_unique<Cometa>(Origem(area), Canto(area), std::move(pousou)));
  cometa->Comecar();
}

views::View* PorAnel(views::View* area, const Progresso& progresso) {
  return area->AddChildView(std::make_unique<Anel>(progresso));
}

void AtualizarAnel(views::View* anel, const Progresso& progresso) {
  if (auto* o_anel = views::AsViewClass<Anel>(anel)) {
    o_anel->Atualizar(progresso);
  }
}

void TirarAnel(views::View* anel) {
  if (auto* o_anel = views::AsViewClass<Anel>(anel)) {
    o_anel->Tirar();
  }
}

}  // namespace navegador::downloads
