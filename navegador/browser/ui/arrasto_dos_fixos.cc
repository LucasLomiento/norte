#include "navegador/browser/ui/arrasto_dos_fixos.h"

#include <vector>

#include "base/time/time.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "navegador/browser/ui/movimento.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/compositor/layer_tree_owner.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/animation/animation_delegate_views.h"
#include "ui/views/background.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"
#include "ui/wm/core/window_util.h"

namespace navegador::fixos {
namespace {

// O botão continua com a captura. Só sua imagem passa por cima das duas
// rolagens da lateral, inclusive ícone, seta, som e texto já elidido.
class Cartao : public views::View {
  METADATA_HEADER(Cartao, views::View)

 public:
  Cartao() {
    SetCanProcessEventsWithinSubtree(false);
    GetViewAccessibility().SetIsIgnored(true);
    SetProperty(views::kViewIgnoredByLayoutKey, true);
    SetPaintToLayer();
    layer()->SetFillsBoundsOpaquely(false);
  }

  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    const auto* cores = GetColorProvider();
    // O realce da aba é translúcido. Componha-o sobre a lateral para que
    // os títulos que a linha atravessa não se misturem ao dela.
    const SkColor fundo = color_utils::GetResultingPaintColor(
        cores->GetColor(kColorTabBackgroundActiveFrameActive),
        SkColorSetA(cores->GetColor(ui::kColorFrameActive), SK_AlphaOPAQUE));
    SetBackground(views::CreateRoundedRectBackground(fundo, 8));
  }

  void Acompanhar(gfx::Point posicao, bool dentro) {
    const gfx::Vector2d delta = origin() - posicao;
    SetPosition(posicao);
    if (dentro == dentro_) {
      return;
    }
    dentro_ = dentro;
    if (!movimento::Permitido()) {
      return;
    }
    // Acompanhar o ponteiro é imediato. Só interpolar a entrada e a saída
    // do encaixe embaixo do cabeçalho.
    gfx::Transform de = GetTransform();
    de.Translate(delta);
    layer()->SetTransform(de);
    views::AnimationBuilder()
        .Once()
        .SetDuration(base::Milliseconds(150))
        .SetTransform(this, gfx::Transform(), gfx::Tween::EASE_OUT);
  }

  void Levar(views::View* linha, int y) {
    auto& item = linhas_.emplace_back(std::make_unique<Linha>(linha));
    ui::Layer* imagem = item->espelho->root();
    imagem->SetTransform(gfx::Transform());
    imagem->SetBounds(gfx::Rect(0, y, linha->width(), linha->height()));
    imagem->SetOpacity(1);
    imagem->SetVisible(true);
    layer()->Add(imagem);
    tamanho_ = gfx::Size(linha->width(), y + linha->height());
    SetSize(tamanho_);
  }

  void TrocarFormato(std::unique_ptr<views::View> outro) {
    RemoveAllChildViews();
    for (const auto& linha : linhas_) {
      linha->espelho->root()->SetVisible(!outro);
    }
    if (outro) {
      SetSize(outro->size());
      AddChildView(std::move(outro));
    } else {
      SetSize(tamanho_);
    }
  }

 private:
  struct Linha {
    explicit Linha(views::View* linha)
        : original(linha), criada(!linha->layer()) {
      if (criada) {
        linha->SetPaintToLayer();
        linha->layer()->SetFillsBoundsOpaquely(false);
      }
      // O layout das abas restaura a opacidade a cada quadro. Esconder
      // apenas a camada de origem preserva tanto o desenho quanto a captura.
      visivel = linha->layer()->visible();
      linha->layer()->SetVisible(false);
      espelho = wm::MirrorLayers(linha, /*sync_bounds=*/false);
    }

    ~Linha() {
      espelho.reset();
      if (original && original.view()->layer()) {
        original.view()->layer()->SetVisible(visivel);
        if (criada) {
          original.view()->DestroyLayer();
        }
      }
    }

    views::ViewTracker original;
    const bool criada;
    bool visivel;
    std::unique_ptr<ui::LayerTreeOwner> espelho;
  };

  std::vector<std::unique_ptr<Linha>> linhas_;
  gfx::Size tamanho_;
  bool dentro_ = false;
};

BEGIN_METADATA(Cartao)
END_METADATA

}  // namespace

// Mesmo tempo e curva de TabCollectionAnimatingLayoutManager. Cada vizinha
// termina seu próprio movimento mesmo se o ponteiro já cruzou outra linha.
class PreviaDeArrasto::Deslize : public views::AnimationDelegateViews {
 public:
  explicit Deslize(views::View* linha)
      : views::AnimationDelegateViews(linha), linha_(linha) {
    animacao_.SetSlideDuration(base::Milliseconds(200));
    animacao_.SetTweenType(gfx::Tween::EASE_IN_OUT);
  }

  void IrPara(gfx::Vector2d para) {
    if (para == para_ && (animacao_.is_animating() || atual_ == para)) {
      return;
    }
    animacao_.Reset();
    de_ = atual_;
    para_ = para;
    if (de_ == para_ || !movimento::Permitido()) {
      Mover(para_);
    } else {
      animacao_.Show();
    }
  }

  void Mover(gfx::Vector2d delta) {
    if (!linha_ || delta == atual_) {
      return;
    }
    atual_ = delta;
    gfx::Transform transformacao;
    transformacao.Translate(delta);
    linha_.view()->SetTransform(transformacao);
    if (ui::Layer* camada = linha_.view()->layer()) {
      camada->SetFillsBoundsOpaquely(false);
    }
  }

  void AnimationProgressed(const gfx::Animation* animation) override {
    const double t = animacao_.GetCurrentValue();
    Mover(gfx::Vector2d(
        gfx::Tween::LinearIntValueBetween(t, de_.x(), para_.x()),
        gfx::Tween::LinearIntValueBetween(t, de_.y(), para_.y())));
  }

 private:
  views::ViewTracker linha_;
  gfx::Vector2d de_;
  gfx::Vector2d para_;
  gfx::Vector2d atual_;
  gfx::SlideAnimation animacao_{this};
};

PreviaDeArrasto::PreviaDeArrasto() = default;
PreviaDeArrasto::~PreviaDeArrasto() = default;

void PreviaDeArrasto::Levar(views::View* lateral, views::View* linha, int y) {
  if (!cartao_) {
    cartao_.SetView(lateral->AddChildView(std::make_unique<Cartao>()));
  }
  static_cast<Cartao*>(cartao_.view())->Levar(linha, y);
}

void PreviaDeArrasto::TrocarFormato(std::unique_ptr<views::View> outro) {
  static_cast<Cartao*>(cartao_.view())->TrocarFormato(std::move(outro));
}

void PreviaDeArrasto::Acompanhar(gfx::Point origem, bool sobre_pasta) {
  if (cartao_) {
    static_cast<Cartao*>(cartao_.view())->Acompanhar(origem, sobre_pasta);
  }
}

gfx::Point PreviaDeArrasto::origem() const {
  return cartao_ ? cartao_.view()->origin() : gfx::Point();
}

void PreviaDeArrasto::Devolver() {
  if (auto* cartao = cartao_.view()) {
    cartao->parent()->RemoveChildViewT(cartao);
  }
}

void PreviaDeArrasto::Deslizar(views::View* linha, gfx::Vector2d para) {
  auto it = deslizes_.find(linha);
  if (it == deslizes_.end()) {
    if (para.IsZero()) {
      return;
    }
    it = deslizes_.emplace(linha, std::make_unique<Deslize>(linha)).first;
  }
  it->second->IrPara(para);
}

void PreviaDeArrasto::Encaixar(views::View* linha, gfx::Vector2d de) {
  if (!de.IsZero() && movimento::Permitido()) {
    auto& deslize = deslizes_[linha];
    deslize = std::make_unique<Deslize>(linha);
    deslize->Mover(de);
    deslize->IrPara(gfx::Vector2d());
  }
}

void PreviaDeArrasto::Repor() {
  for (auto& [linha, deslize] : deslizes_) {
    deslize->IrPara(gfx::Vector2d());
  }
}

void PreviaDeArrasto::Limpar() {
  Devolver();
  for (auto& [linha, deslize] : deslizes_) {
    deslize->Mover(gfx::Vector2d());
  }
  deslizes_.clear();
}

}  // namespace navegador::fixos
