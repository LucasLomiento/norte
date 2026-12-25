#include "navegador/browser/ui/barra.h"

#include <algorithm>
#include <map>
#include <optional>
#include <memory>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/task/sequenced_task_runner.h"
#include "base/timer/timer.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "chrome/browser/ui/views/frame/top_container_view.h"
#include "chrome/browser/ui/views/toolbar/toolbar_view.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/web_contents.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/ui/movimento.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "ui/aura/window.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/compositor/layer.h"
#include "ui/events/event.h"
#include "ui/events/event_handler.h"
#include "ui/gfx/animation/animation_delegate.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/views/view_observer.h"
#include "ui/views/view_tracker.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/menu/menu_controller.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/window/dialog_delegate.h"
#include "ui/views/widget/widget_delegate.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_observer.h"
#include "ui/views/window/non_client_view.h"

namespace navegador::barra {

namespace {

// Refaz o layout da janela: o BrowserView::IsToolbarVisible() consulta
// Escondida(), e o layout esconde ou mostra a barra a partir dele.
void Refazer(BrowserView* view) {
  view->InvalidateLayout();
  if (views::Widget* widget = view->GetWidget()) {
    // A moldura também: os botões da janela somem e voltam com a barra.
    if (widget->non_client_view() && widget->non_client_view()->frame_view()) {
      widget->non_client_view()->frame_view()->InvalidateLayout();
      widget->non_client_view()->frame_view()->SchedulePaint();
    }
    widget->GetRootView()->SchedulePaint();
  }
}

// Um quadro da animação: o layout da janela e, da moldura, só a faixa de
// cima, onde a sombra do cartão muda com a barra descendo (a sombra vai uns
// 10 px além da borda). O Refazer inteiro (moldura com os botões da janela e
// a janela toda) fica pro começo e o fim: a cada quadro, eram ~25 repinturas
// da janela inteira por ciclo.
void RefazerQuadro(BrowserView* view) {
  view->InvalidateLayout();
  views::Widget* widget = view->GetWidget();
  if (!widget || !widget->non_client_view() ||
      !widget->non_client_view()->frame_view() || !view->top_container()) {
    return;
  }
  views::View* moldura = widget->non_client_view()->frame_view();
  // Os botões da janela descem junto com a barra (só o layout: quem muda de
  // lugar repinta o que precisa).
  moldura->InvalidateLayout();
  const gfx::Rect topo = views::View::ConvertRectToTarget(
      view, moldura, view->top_container()->bounds());
  moldura->SchedulePaintInRect(
      gfx::Rect(0, 0, moldura->width(), topo.bottom() + 12));
}

// Se o foco está na barra que vai sumir, passa pra página (senão o views
// passa pro próximo da fila, que pode ser a lateral).
void TirarFocoDaBarra(BrowserView* view) {
  views::FocusManager* foco = view->GetFocusManager();
  if (!foco || !view->toolbar() ||
      !view->toolbar()->Contains(foco->GetFocusedView())) {
    return;
  }
  if (content::WebContents* pagina = view->GetActiveWebContents()) {
    pagina->Focus();
  }
}

bool Ligada(const BrowserView* view) {
  const BrowserWindowInterface* browser = view ? view->browser() : nullptr;
  return browser && browser->GetType() == BrowserWindowInterface::TYPE_NORMAL &&
         browser->GetProfile()->GetPrefs()->GetBoolean(
             espacos::kBarraEscondidaPref);
}

// Um balão aberto preso numa view de `view` ou de dentro dela (o pop-up de uma
// extensão, informações do site, favorito). Pela âncora, que o
// BubbleDialogDelegate marca com kAnchoredDialogKey: no Wayland o balão é uma
// subsuperfície da janela (WaylandBubble), e procurar entre as janelas da
// janela não bastava.
bool BalaoPreso(const views::View* view) {
  if (const views::DialogDelegate* dialogo =
          view->GetProperty(views::kAnchoredDialogKey);
      dialogo && dialogo->GetWidget() && dialogo->GetWidget()->IsVisible()) {
    return true;
  }
  for (const views::View* filho : view->children()) {
    if (BalaoPreso(filho)) {
      return true;
    }
  }
  return false;
}

// Faixa do alto da página que mostra a barra escondida (px).
constexpr int kZonaDoTopo = 6;
// Folga abaixo da barra antes de contar que o ponteiro voltou pra página.
constexpr int kFolgaAbaixo = 12;

// Uma sombra curta embaixo da barra escondida enquanto ela está por cima da
// página (sem ela, o sublinhado do alto de um site parecia ser da barra).
// Segue o contêiner do topo: a cada quadro da descida ele muda de altura, e
// ela vai junto, com a opacidade de quanto a barra desceu.
class SombraDaBarra : public views::View, public views::ViewObserver {
  METADATA_HEADER(SombraDaBarra, views::View)

 public:
  explicit SombraDaBarra(BrowserView* view) : view_(view) {
    SetPaintToLayer();
    layer()->SetFillsBoundsOpaquely(false);
    SetCanProcessEventsWithinSubtree(false);
    SetProperty(views::kViewIgnoredByLayoutKey, true);
    SetVisible(false);
    if (view->top_container()) {
      topo_.Observe(view->top_container());
    }
  }

  void Atualizar() {
    const auto revelada = Revelada(view_);
    views::View* topo = view_->top_container();
    if (!revelada || revelada->visivel <= revelada->empurra || !topo ||
        !topo->GetVisible() || topo->parent() != view_) {
      SetVisible(false);
      return;
    }
    const gfx::Rect barra = topo->bounds();
    SetBoundsRect(gfx::Rect(barra.x(), barra.bottom(), barra.width(), kAltura));
    layer()->SetOpacity(
        static_cast<float>(revelada->visivel - revelada->empurra));
    SetVisible(true);
  }

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* observado) override { Atualizar(); }
  void OnViewIsDeleting(views::View* observado) override { topo_.Reset(); }

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override {
    cc::PaintFlags degrade;
    degrade.setShader(gfx::CreateGradientShader(
        gfx::Point(0, 0), gfx::Point(0, height()),
        SkColorSetA(SK_ColorBLACK, 0x38), SK_ColorTRANSPARENT));
    canvas->DrawRect(GetLocalBounds(), degrade);
    canvas->FillRect(gfx::Rect(0, 0, width(), 1),
                     SkColorSetA(SK_ColorBLACK, 0x29));
  }

 private:
  static constexpr int kAltura = 6;
  const raw_ptr<BrowserView> view_;
  base::ScopedObservation<views::View, views::ViewObserver> topo_{this};
};

BEGIN_METADATA(SombraDaBarra)
END_METADATA

// A barra escondida de uma janela, mostrada por um tempo: pelo Ctrl+L / nova
// aba (até o foco sair dela) ou pelo ponteiro no alto da página ou saindo da
// janela por cima (até ele voltar pra página e passar a folga, como a lateral
// escondida).
class Espia : public views::FocusChangeListener,
              public views::WidgetObserver,
              public ui::EventHandler,
              public gfx::AnimationDelegate {
 public:
  Espia(BrowserView* view, views::Widget* widget)
      : view_(view), widget_(widget) {
    observacao_.Observe(widget);
    widget->GetFocusManager()->AddFocusChangeListener(this);
    if (aura::Window* janela = widget->GetNativeWindow();
        janela && janela->GetRootWindow()) {
      raiz_ = janela->GetRootWindow();
      raiz_->AddPreTargetHandler(this);
    }
    // Por cima de tudo da janela (filha por último): a sombra cobre o alto
    // da página. Fora daqui: a Espia nasce na primeira consulta de
    // Escondida, que pode vir no meio do layout da janela.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(
                       [](base::WeakPtr<Espia> espia) {
                         if (espia) {
                           espia->sombra_.SetView(espia->view_->AddChildView(
                               std::make_unique<SombraDaBarra>(
                                   espia->view_.get())));
                         }
                       },
                       fraco_.GetWeakPtr()));
  }
  Espia(const Espia&) = delete;
  Espia& operator=(const Espia&) = delete;
  ~Espia() override {
    if (raiz_) {
      raiz_->RemovePreTargetHandler(this);
    }
    if (views::FocusManager* foco = widget_->GetFocusManager()) {
      foco->RemoveFocusChangeListener(this);
    }
  }

  bool a_vista() const { return espiando_ || pelo_ponteiro_; }
  bool ajustando() const { return fixacao_.is_animating(); }
  Revelacao revelacao() const {
    const double fixa = ajustando() ? fixacao_.GetCurrentValue() : 0;
    return {std::max(fixa, animacao_.GetCurrentValue()), fixa};
  }

  // Ctrl+L / nova aba: à vista até o foco sair da barra.
  void Espiar() {
    espiando_ = true;
    esconder_.Stop();
    Animar();
  }

  // Ao alternar o modo, a barra passa a ocupar espaço ou a devolvê-lo.
  // Mantém a posição numa inversão e ao fixar com a barra já flutuando.
  void MudarFixacao(bool esconder, bool mudou) {
    espiando_ = false;
    pelo_ponteiro_ = false;
    esconder_.Stop();
    const bool animar = mudou && movimento::Permitido() && widget_->IsVisible() &&
                        !view_->IsFullscreen();
    if (animar) {
      if (!ajustando()) {
        fixacao_.Reset(esconder ? 1 : 0);
      }
      const double flutuante = animacao_.GetCurrentValue();
      animacao_.Reset(flutuante);
      fixacao_.SetTweenType(gfx::Tween::ACCEL_20_DECEL_60);
      fixacao_.SetSlideDuration(esconder ? movimento::kRecolher
                                         : movimento::kExpandir);
      if (esconder) {
        fixacao_.Hide();
        if (flutuante > fixacao_.GetCurrentValue()) {
          Animar();
        } else {
          animacao_.Reset(0);
        }
      } else {
        fixacao_.Show();
      }
    } else {
      fixacao_.Reset(0);
      animacao_.Reset(0);
    }
    // Reset não avisa o observador do topo. Retira também a sombra quando
    // o atalho chega com o endereço já à vista pelo Ctrl+L.
    AtualizarSombra();
  }

  // gfx::AnimationDelegate:
  void AnimationProgressed(const gfx::Animation* animation) override {
    RefazerQuadro(view_);
    if (animation == &fixacao_) {
      AtualizarSombra();
    }
  }
  void AnimationEnded(const gfx::Animation* animation) override {
    Refazer(view_);
    AtualizarSombra();
  }

  // views::FocusChangeListener:
  void OnDidChangeFocus(views::View* antes, views::View* agora) override {
    // Sem foco = a janela perdeu a vez (outra janela, um menu): a barra fica,
    // o foco volta pra ela quando a janela voltar.
    if (!espiando_ || !agora || !view_->top_container() ||
        view_->top_container()->Contains(agora)) {
      return;
    }
    // Fora do aviso de mudança de foco: o layout esconde a barra e mexe na
    // visibilidade de views (que mexe no foco).
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&Espia::FimDoFoco, fraco_.GetWeakPtr()));
  }

  // ui::EventHandler: o ponteiro na janela (antes da página e das views).
  void OnMouseEvent(ui::MouseEvent* event) override {
    if (!Ligada(view_) || !view_->multi_contents_view() ||
        (ajustando() && event->IsSynthesized())) {
      return;
    }
    // Tela cheia de um site (vídeo): a barra nunca aparece ali, e cada
    // passagem pelo alto animava o layout da janela à toa.
    if (content::WebContents* ativa = view_->GetActiveWebContents();
        ativa && ativa->IsFullscreen()) {
      return;
    }
    const gfx::Point ponto = event->root_location();
    // A página (abaixo da barra, quando ela está à vista), na raiz.
    const gfx::Rect pagina =
        view_->multi_contents_view()->ConvertRectToWidget(
            view_->multi_contents_view()->GetLocalBounds());
    const bool na_coluna =
        ponto.x() >= pagina.x() && ponto.x() < pagina.right();
    switch (event->type()) {
      case ui::EventType::kMouseMoved:
      case ui::EventType::kMouseEntered: {
        const int fim = FimDaBarra(pagina.y());
        if (!a_vista()) {
          // Se o ponteiro voltar durante a subida, inverte no lugar. Só
          // precisa encostar na borda de novo depois que a barra sumiu.
          const int limite =
              animacao_.IsClosing() ? fim : pagina.y() + kZonaDoTopo;
          if (na_coluna && ponto.y() <= limite) {
            MostrarPeloPonteiro();
          }
        } else if (pelo_ponteiro_) {
          const bool fora = ponto.y() > fim + kFolgaAbaixo ||
                            ponto.x() < pagina.x() - kFolgaAbaixo;
          if (!fora) {
            esconder_.Stop();
          } else if (!esconder_.IsRunning()) {
            ContarFolga(base::Milliseconds(espacos::EsconderDepoisMs(
                view_->browser()->GetProfile())));
          }
        }
        break;
      }
      case ui::EventType::kMouseExited:
        // No Wayland a saída pra outra janela pode chegar num filho da
        // raiz. Saídas internas, entre a página e a barra, são sintetizadas
        // pelo Aura e não devem começar a folga.
        if (event->IsSynthesized()) {
          break;
        }
        // Jogado pro alto (além do vão entre as janelas): mostra, com a folga
        // de fora da janela, como a lateral pela borda esquerda.
        if (event->target() == raiz_.get() && !a_vista() && na_coluna &&
            ponto.y() <= kZonaDoTopo) {
          MostrarPeloPonteiro();
        }
        if (pelo_ponteiro_) {
          ContarFolga(base::Milliseconds(
              espacos::EsconderForaMs(view_->browser()->GetProfile())));
        }
        break;
      default:
        break;
    }
  }

  // views::WidgetObserver:
  void OnWidgetDestroying(views::Widget* widget) override;

 private:
  // O layout recorta o topo e desloca os filhos pra cima. A parte ainda
  // escondida é o recuo da barra. Considerar a altura final evita iniciar
  // a contagem de saída quando o mouse já foi até o endereço antes dela.
  int FimDaBarra(int inicio_da_pagina) const {
    const views::View* topo = view_->top_container();
    const views::View* barra = view_->toolbar();
    if (!animacao_.is_animating() || !topo || !barra ||
        barra->parent() != topo) {
      return inicio_da_pagina;
    }
    const gfx::Rect visivel = topo->ConvertRectToWidget(topo->GetLocalBounds());
    const int altura = std::max(visivel.height() - std::min(0, barra->y()),
                                barra->GetPreferredSize().height());
    return std::max(inicio_da_pagina, visivel.y() + altura);
  }

  void AtualizarSombra() {
    if (auto* sombra = static_cast<SombraDaBarra*>(sombra_.view())) {
      sombra->Atualizar();
    }
  }

  void Animar() {
    if (a_vista()) {
      animacao_.SetTweenType(gfx::Tween::ACCEL_20_DECEL_100);
      animacao_.SetSlideDuration(
          movimento::Duracao(movimento::kAbrirFlutuante));
      animacao_.Show();
    } else {
      animacao_.SetTweenType(gfx::Tween::FAST_OUT_SLOW_IN_2);
      animacao_.SetSlideDuration(
          movimento::Duracao(movimento::kFecharFlutuante));
      animacao_.Hide();
    }
    Refazer(view_);
  }

  void MostrarPeloPonteiro() {
    pelo_ponteiro_ = true;
    esconder_.Stop();
    Animar();
  }

  void ContarFolga(base::TimeDelta folga) {
    esconder_.Start(FROM_HERE, folga,
                    base::BindOnce(&Espia::FimDaFolga, base::Unretained(this)));
  }

  void FimDaFolga() {
    // Um menu ou um balão da barra aberto (o pop-up de uma extensão,
    // informações do site, favorito): o ponteiro foi pra ele, e subir a barra
    // levava o balão junto. Espera fechar, como a lateral.
    if (MenuOuBalaoAberto()) {
      ContarFolga(base::Milliseconds(200));
      return;
    }
    pelo_ponteiro_ = false;
    // Digitando na barra (clicou no endereço) ou nos favoritos: fica até o
    // foco sair dela.
    views::FocusManager* foco = view_->GetFocusManager();
    if (foco && view_->top_container() &&
        view_->top_container()->Contains(foco->GetFocusedView())) {
      espiando_ = true;
    }
    Animar();
  }

  bool MenuOuBalaoAberto() const {
    if (views::MenuController::GetActiveInstance()) {
      return true;
    }
    views::View* topo = view_->top_container();
    if (!topo) {
      return false;
    }
    if (BalaoPreso(topo)) {
      return true;
    }
    for (views::Widget* outro :
         views::Widget::GetAllOwnedWidgets(widget_->GetNativeView())) {
      if (!outro->IsVisible() || !outro->widget_delegate()) {
        continue;
      }
      views::BubbleDialogDelegate* balao =
          outro->widget_delegate()->AsBubbleDialogDelegate();
      views::View* ancora = balao ? balao->GetAnchorView() : nullptr;
      if (ancora && topo->Contains(ancora)) {
        return true;
      }
    }
    return false;
  }

  void FimDoFoco() {
    // O atalho pode ter mudado a fixação, ou o foco já ter voltado à barra,
    // entre a notificação e a execução da tarefa.
    views::FocusManager* foco = view_->GetFocusManager();
    if (!espiando_ || (foco && view_->top_container() &&
                       view_->top_container()->Contains(foco->GetFocusedView()))) {
      return;
    }
    espiando_ = false;
    // Com um balão da barra aberto, subir a barra levava o balão pro canto da
    // janela (a âncora some): ela fica até ele fechar, como pelo ponteiro.
    if (MenuOuBalaoAberto()) {
      pelo_ponteiro_ = true;
      ContarFolga(base::Milliseconds(200));
      return;
    }
    Animar();
  }

  const raw_ptr<BrowserView> view_;
  const raw_ptr<views::Widget> widget_;
  // Filha da janela (é dela, e some com ela).
  views::ViewTracker sombra_;
  raw_ptr<aura::Window> raiz_ = nullptr;
  bool espiando_ = false;
  bool pelo_ponteiro_ = false;
  base::OneShotTimer esconder_;
  gfx::SlideAnimation animacao_{this};
  gfx::SlideAnimation fixacao_{this};
  base::ScopedObservation<views::Widget, views::WidgetObserver> observacao_{
      this};
  base::WeakPtrFactory<Espia> fraco_{this};
};

std::map<const BrowserView*, std::unique_ptr<Espia>>& Espias() {
  static base::NoDestructor<std::map<const BrowserView*, std::unique_ptr<Espia>>>
      espias;
  return *espias;
}

void Espia::OnWidgetDestroying(views::Widget* widget) {
  // Apaga este objeto.
  Espias().erase(view_);
}

Espia* EspiaDe(BrowserView* view) {
  views::Widget* widget = view->GetWidget();
  // Janela fechando: o layout ainda consulta, mas não há mais o que seguir.
  if (!widget || widget->IsClosed() || !widget->GetFocusManager()) {
    return nullptr;
  }
  std::unique_ptr<Espia>& espia = Espias()[view];
  if (!espia) {
    espia = std::make_unique<Espia>(view, widget);
  }
  return espia.get();
}

}  // namespace

bool Escondida(const BrowserView* view) {
  if (!Ligada(view)) {
    return false;
  }
  // Consultado no layout: a primeira vez cria quem segue o ponteiro.
  Espia* espia = EspiaDe(const_cast<BrowserView*>(view));
  return !espia || (!espia->a_vista() && espia->revelacao().visivel == 0);
}

std::optional<Revelacao> Revelada(const BrowserView* view) {
  auto it = Espias().find(view);
  if (it == Espias().end()) {
    return std::nullopt;
  }
  const Espia& espia = *it->second;
  if (!espia.ajustando() && (!Ligada(view) || Escondida(view))) {
    return std::nullopt;
  }
  return espia.revelacao();
}

void Definir(Profile* perfil, bool escondida) {
  const bool mudou =
      perfil->GetPrefs()->GetBoolean(espacos::kBarraEscondidaPref) != escondida;
  perfil->GetPrefs()->SetBoolean(espacos::kBarraEscondidaPref, escondida);
  for (BrowserWindowInterface* browser : GetAllBrowserWindowInterfaces()) {
    if (browser->GetProfile() != perfil ||
        browser->GetType() != BrowserWindowInterface::TYPE_NORMAL) {
      continue;
    }
    BrowserView* view = BrowserView::GetBrowserViewForBrowser(browser);
    if (!view) {
      continue;
    }
    if (Espia* espia = EspiaDe(view)) {
      espia->MudarFixacao(escondida, mudou);
    }
    if (escondida) {
      TirarFocoDaBarra(view);
    }
    Refazer(view);
  }
}

void Alternar(BrowserWindowInterface* browser) {
  Profile* perfil = browser->GetProfile();
  Definir(perfil,
          !perfil->GetPrefs()->GetBoolean(espacos::kBarraEscondidaPref));
}

void Espiar(BrowserView* view) {
  views::Widget* widget = view->GetWidget();
  Espia* espia = Ligada(view) ? EspiaDe(view) : nullptr;
  if (!espia) {
    return;
  }
  espia->Espiar();
  // Já: o endereço só aceita foco com a barra à vista (o layout do
  // BrowserView chama o UpdateFocusBehavior).
  view->InvalidateLayout();
  widget->LayoutRootViewIfNecessary();
}

}  // namespace navegador::barra
