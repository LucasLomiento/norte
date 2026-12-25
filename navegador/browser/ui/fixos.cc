#include "navegador/browser/ui/fixos.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/cancelable_task_tracker.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/path_effect.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/favicon/favicon_utils.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_service.h"
#include "chrome/browser/sessions/session_service_factory.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tab_ui_helper.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/tabs/common/tab_strip_view.h"
#include "chrome/browser/ui/views/tabs/common/tab_view.h"
#include "chrome/browser/ui/views/tabs/dragging/drag_session_data.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_context.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_controller.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_target.h"
#include "components/constrained_window/constrained_window_views.h"
#include "components/favicon/core/favicon_service.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/prefs/pref_service.h"
#include "components/sessions/content/session_tab_helper.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tabs/public/tab_group.h"
#include "components/tabs/public/tab_interface.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/referrer.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/containers/fixos.h"
#include "navegador/browser/containers/titulos.h"
#include "navegador/browser/ui/abas/abas.h"
#include "navegador/browser/ui/arrasto_dos_fixos.h"
#include "navegador/browser/ui/containers/containers_ui.h"
#include "navegador/browser/ui/espacos.h"
#include "navegador/browser/ui/movimento.h"
#include "navegador/browser/ui/visual.h"
#include "navegador/icones/menu/vector_icons.h"
#include "ui/aura/window.h"
#include "ui/aura/window_tracker.h"
#include "ui/base/class_property.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/mojom/ui_base_types.mojom-shared.h"
#include "ui/base/page_transition_types.h"
#include "ui/base/window_open_disposition.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/compositor/paint_recorder.h"
#include "ui/events/event.h"
#include "ui/events/event_constants.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/rect_conversions.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/gfx/geometry/transform_util.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/animation/animation_delegate_views.h"
#include "ui/views/border.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/scroll_view.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/fill_layout.h"
#include "ui/views/paint_info.h"
#include "ui/views/style/typography.h"
#include "ui/views/vector_icons.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/view_tracker.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_delegate.h"
#include "url/gurl.h"

DEFINE_UI_CLASS_PROPERTY_TYPE(navegador::fixos::Reserva)

namespace navegador::fixos {

namespace {

DEFINE_UI_CLASS_PROPERTY_KEY(Reserva, kReservaNaLista, Reserva::kNenhuma)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kAlturaMinimaNoArrasto, 0)

// Medidas das abas da lateral: destaque de 30, uma
// linha a cada 35, cantos 8; ícone 16 a 8 da borda e texto a 32.
constexpr int kAlturaLinha = 30;
constexpr int kPassoDaLinha = kAlturaLinha + visual::kEspacoEntreAbas;
constexpr int kRaio = 8;
constexpr int kRecuoDaPasta = 12;
// Linha embaixo dos fixados: 1 de altura, 5 em cima e embaixo, 12 dos lados.
constexpr int kAlturaDivisor = 15;
constexpr int kMargemDivisor = 12;

constexpr const char* kNovaPasta = containers::kFixarNovaPasta;
constexpr const char* kDesafixar = containers::kFixarDesafixar;

std::u16string NomeDoSite(const Site& site) {
  if (!site.titulo.empty()) {
    return base::UTF8ToUTF16(site.titulo);
  }
  return base::UTF8ToUTF16(site.url.host().empty() ? site.url.spec()
                                                   : site.url.host());
}

// O nome pra um site fixado a partir da aba: o que a pessoa deu, ou o da
// página.
std::string TituloParaFixar(content::WebContents* contents) {
  if (const std::u16string* nome = titulos::Titulo(contents)) {
    return base::UTF16ToUTF8(*nome);
  }
  return base::UTF16ToUTF8(contents->GetTitle());
}

GURL EnderecoDaAba(content::WebContents* contents) {
  return contents->GetLastCommittedURL().is_empty()
             ? contents->GetVisibleURL()
             : contents->GetLastCommittedURL();
}

// Liga a aba ao site e grava na sessão (pra voltar ligada ao reabrir).
void Ligar(content::WebContents* contents, const std::string& id) {
  LigarAba(contents, id);
  Profile* perfil = Profile::FromBrowserContext(contents->GetBrowserContext());
  if (SessionService* sessao =
          SessionServiceFactory::GetForProfileIfExisting(perfil)) {
    sessao->AddTabExtraData(
        sessions::SessionTabHelper::IdForWindowContainingTab(contents),
        sessions::SessionTabHelper::IdForTab(contents), kSessionKey, id);
  }
}

// Janelinha que pede um nome (pasta nova, renomear).
void PedirNome(BrowserWindowInterface* browser,
               std::u16string titulo,
               std::u16string inicial,
               base::OnceCallback<void(const std::string&)> pronto) {
  auto dialogo = std::make_unique<views::DialogDelegate>();
  dialogo->SetTitle(titulo);
  dialogo->SetModalType(ui::mojom::ModalType::kWindow);
  dialogo->SetShowCloseButton(true);
  dialogo->SetButtonLabel(ui::mojom::DialogButton::kOk, u"Salvar");
  dialogo->SetButtonLabel(ui::mojom::DialogButton::kCancel, u"Cancelar");
  dialogo->set_fixed_width(360);
  auto conteudo = std::make_unique<views::View>();
  conteudo->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical,
      gfx::Insets::TLBR(4, 20, 8, 20)));
  auto* campo = conteudo->AddChildView(std::make_unique<views::Textfield>());
  campo->SetText(inicial);
  campo->SelectAll(false);
  campo->GetViewAccessibility().SetName(titulo);
  dialogo->SetInitiallyFocusedView(campo);
  dialogo->SetAcceptCallback(base::BindOnce(
      [](views::Textfield* campo,
         base::OnceCallback<void(const std::string&)> pronto) {
        std::string nome = base::UTF16ToUTF8(campo->GetText());
        if (!nome.empty()) {
          std::move(pronto).Run(nome);
        }
      },
      base::Unretained(campo), std::move(pronto)));
  dialogo->SetContentsView(std::move(conteudo));
  BrowserView* view = BrowserView::GetBrowserViewForBrowser(browser);
  if (!view || !view->GetWidget()) {
    return;
  }
  constrained_window::CreateBrowserModalDialogViews(
      std::move(dialogo), view->GetWidget()->GetNativeWindow())
      ->Show();
  // Subsuperfície no Wayland: só aparece com um quadro novo da janela.
  view->GetWidget()->GetRootView()->SchedulePaint();
}

class AreaDeFixos;

std::map<BrowserWindowInterface*, AreaDeFixos*>& Areas() {
  static base::NoDestructor<std::map<BrowserWindowInterface*, AreaDeFixos*>>
      areas;
  return *areas;
}

// Fundo arredondado das linhas (como a aba): ativa ou com o mouse em cima.
void PintarFundo(gfx::Canvas* canvas,
                 const views::View& linha,
                 bool ativa,
                 bool hover) {
  const ui::ColorProvider* cores = linha.GetColorProvider();
  if (!cores || (!ativa && !hover)) {
    return;
  }
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setColor(cores->GetColor(
      ativa ? kColorTabBackgroundActiveFrameActive
            : kColorTabBackgroundInactiveHoverFrameActive));
  canvas->DrawRoundRect(gfx::RectF(linha.GetLocalBounds()), kRaio, flags);
}

// O Views avisa o botão diretamente quando a janela perde a captura, sem
// necessariamente passar pelo tratador de eventos da área.
class BotaoArrastavel : public views::Button {
  METADATA_HEADER(BotaoArrastavel, views::Button)

 public:
  using views::Button::Button;

  void AoPerderCaptura(base::OnceClosure cancelar) {
    cancelar_ = std::move(cancelar);
  }

  void EmArrasto(bool ativo) {
    em_arrasto_ = ativo;
    SchedulePaint();
  }

  bool SobPonteiro() const {
    return !em_arrasto_ && abas::PonteiroEmCima(this);
  }

  void OnMouseCaptureLost() override {
    views::Button::OnMouseCaptureLost();
    if (cancelar_) {
      std::move(cancelar_).Run();
    }
  }

 private:
  base::OnceClosure cancelar_;
  bool em_arrasto_ = false;
};

BEGIN_METADATA(BotaoArrastavel)
END_METADATA

// Um site fixado: ícone, nome e o "x" (com a aba aberta e o mouse em cima).
class LinhaDoSite : public BotaoArrastavel {
  METADATA_HEADER(LinhaDoSite, BotaoArrastavel)

 public:
  LinhaDoSite(const Site& site,
              int recuo,
              base::RepeatingClosure abrir,
              base::RepeatingClosure fechar,
              base::RepeatingCallback<bool()> clique_duplo)
      : BotaoArrastavel(std::move(abrir)),
        site_(site),
        clique_duplo_(std::move(clique_duplo)) {
    auto* layout = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        gfx::Insets::TLBR(0, 8 + recuo, 0, 4), 8));
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    icone_ = AddChildView(std::make_unique<views::ImageView>());
    icone_->SetImageSize(gfx::Size(16, 16));
    icone_->SetCanProcessEventsWithinSubtree(false);
    titulo_ = AddChildView(std::make_unique<views::Label>(NomeDoSite(site)));
    // A camada da lateral e a prévia do arraste têm fundo transparente.
    titulo_->SetSubpixelRenderingEnabled(false);
    titulo_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    titulo_->SetElideBehavior(gfx::ELIDE_TAIL);
    titulo_->SetFontList(gfx::FontList().DeriveWithSizeDelta(
        13 - gfx::FontList().GetFontSize()));
    titulo_->SetCanProcessEventsWithinSubtree(false);
    layout->SetFlexForView(titulo_, 1);
    // A aba do site tocando som (como o ícone de som das abas).
    som_ = AddChildView(std::make_unique<views::ImageView>(
        ui::ImageModel::FromVectorIcon(icones_menu::kVolume2Icon,
                                       kColorTabForegroundInactiveFrameActive,
                                       14)));
    som_->SetCanProcessEventsWithinSubtree(false);
    som_->SetTooltipText(u"Tocando");
    som_->SetVisible(false);
    fechar_ = AddChildView(views::CreateVectorImageButtonWithNativeTheme(
        std::move(fechar), vector_icons::kCloseSmallIcon, 16));
    fechar_->SetTooltipText(u"Fechar a aba (o site continua aqui)");
    fechar_->SetVisible(false);
    SetPreferredSize(gfx::Size(0, kAlturaLinha));
    SetTooltipText(base::UTF8ToUTF16(site.url.spec()));
    GetViewAccessibility().SetName(NomeDoSite(site));
    SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  }

  const Site& site() const { return site_; }
  ui::ImageModel icone() const { return icone_->GetImageModel(); }
  views::Label& rotulo() { return *titulo_; }

  void Recuar(int recuo) {
    static_cast<views::BoxLayout*>(GetLayoutManager())
        ->set_inside_border_insets(gfx::Insets::TLBR(0, 8 + recuo, 0, 4));
  }

  // Clique duplo renomeia. Quem conta é a área (clique_duplo_): o primeiro
  // clique pode refazer a linha (a pasta abre ou fecha), e aí o Views não
  // marca o segundo como duplo.
  bool OnMousePressed(const ui::MouseEvent& event) override {
    if (event.IsOnlyLeftMouseButton() && clique_duplo_.Run()) {
      ignorar_soltar_ = true;
      return true;
    }
    return views::Button::OnMousePressed(event);
  }

  // As teclas do campo de renomear não clicam a linha (abas::Editando).
  bool OnKeyPressed(const ui::KeyEvent& event) override {
    return !abas::Editando(this) && views::Button::OnKeyPressed(event);
  }

  bool OnKeyReleased(const ui::KeyEvent& event) override {
    return !abas::Editando(this) && views::Button::OnKeyReleased(event);
  }

  void OnMouseReleased(const ui::MouseEvent& event) override {
    if (std::exchange(ignorar_soltar_, false)) {
      SetState(abas::PonteiroEmCima(this) ? STATE_HOVERED : STATE_NORMAL);
      return;
    }
    views::Button::OnMouseReleased(event);
  }

  void Mostrar(bool aberta,
               bool ativa,
               const ui::ImageModel& icone,
               bool tocando = false) {
    aberta_ = aberta;
    ativa_ = ativa;
    icone_->SetImage(icone);
    som_->SetVisible(tocando);
    fechar_->SetVisible(aberta_ && (ativa_ || abas::PonteiroEmCima(this)));
    AtualizarCor();
    SchedulePaint();
  }

  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    AtualizarCor();
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    PintarFundo(canvas, *this, ativa_, SobPonteiro());
  }

  void OnMouseEntered(const ui::MouseEvent& event) override {
    views::Button::OnMouseEntered(event);
    fechar_->SetVisible(aberta_);
    SchedulePaint();
  }

  void OnMouseExited(const ui::MouseEvent& event) override {
    views::Button::OnMouseExited(event);
    fechar_->SetVisible(aberta_ && ativa_);
    SchedulePaint();
  }

 private:
  // Como as abas: o site aberto e ativo no branco da aba ativa, aberto no
  // cinza das inativas e fechado mais apagado ainda (antes, aberto ficava no
  // branco e fechado quase no cinza das abas, o contrário delas).
  void AtualizarCor() {
    if (const ui::ColorProvider* cores = GetColorProvider()) {
      const SkColor inativa =
          cores->GetColor(kColorTabForegroundInactiveFrameActive);
      titulo_->SetEnabledColor(
          ativa_    ? cores->GetColor(kColorTabForegroundActiveFrameActive)
          : aberta_ ? inativa
                    : SkColorSetA(inativa, 0x99));
    }
  }

  Site site_;
  base::RepeatingCallback<bool()> clique_duplo_;
  bool ignorar_soltar_ = false;
  bool aberta_ = false;
  bool ativa_ = false;
  raw_ptr<views::ImageView> icone_ = nullptr;
  raw_ptr<views::Label> titulo_ = nullptr;
  raw_ptr<views::ImageView> som_ = nullptr;
  raw_ptr<views::ImageButton> fechar_ = nullptr;
};

BEGIN_METADATA(LinhaDoSite)
END_METADATA

// Cabeçalho de uma pasta: ícone, nome em cinza e a seta, como o grupo no Dia.
// Cada clique abre ou fecha; renomear é pelo menu do botão direito (o clique
// duplo, que renomeava, abria e fechava a pasta no caminho).
class CabecalhoDaPasta : public BotaoArrastavel {
  METADATA_HEADER(CabecalhoDaPasta, BotaoArrastavel)

 public:
  CabecalhoDaPasta(const std::string& nome,
                   bool aberta,
                   int recuo,
                   base::RepeatingClosure alternar)
      : BotaoArrastavel(std::move(alternar)),
        aberta_(aberta),
        abertura_(aberta) {
    auto* layout = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        gfx::Insets::TLBR(0, 8 + recuo, 0, 8 + kSeta + 8), 8));
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    icone_ = AddChildView(std::make_unique<views::ImageView>());
    icone_->SetCanProcessEventsWithinSubtree(false);
    nome_ = AddChildView(
        std::make_unique<views::Label>(base::UTF8ToUTF16(nome)));
    nome_->SetSubpixelRenderingEnabled(false);
    nome_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    nome_->SetElideBehavior(gfx::ELIDE_TAIL);
    nome_->SetFontList(gfx::FontList().DeriveWithSizeDelta(
        13 - gfx::FontList().GetFontSize()));
    nome_->SetCanProcessEventsWithinSubtree(false);
    layout->SetFlexForView(nome_, 1);
    SetPreferredSize(gfx::Size(0, kAlturaLinha));
    GetViewAccessibility().SetName(u"Pasta " + base::UTF8ToUTF16(nome));
    if (aberta) {
      GetViewAccessibility().SetIsExpanded();
    } else {
      GetViewAccessibility().SetIsCollapsed();
    }
    SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  }

  void MostrarAbertura(double abertura) {
    abertura_ = abertura;
    SchedulePaint();
  }

  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    const ui::ColorId cor = kColorTabForegroundInactiveFrameActive;
    nome_->SetEnabledColor(GetColorProvider()->GetColor(cor));
    icone_->SetImage(ui::ImageModel::FromVectorIcon(
        aberta_ ? vector_icons::kFolderOpenIcon
                : vector_icons::kFolderFlippableIcon,
        cor, 16));
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    PintarFundo(canvas, *this, /*ativa=*/false,
                (GetState() == STATE_HOVERED || GetState() == STATE_PRESSED) &&
                    SobPonteiro());
    // Gira junto com o recorte. Pintar aqui dispensa uma camada separada
    // pra seta, que ficava com um quadrado opaco durante o giro.
    gfx::ScopedCanvas escopo(canvas);
    canvas->Translate(
        gfx::Vector2d(GetMirroredXWithWidthInView(width() - 8 - kSeta, kSeta),
                      (height() - kSeta) / 2));
    gfx::Transform giro;
    giro.Rotate(90 * abertura_);
    canvas->Transform(
        gfx::TransformAboutPivot(gfx::PointF(kSeta / 2, kSeta / 2), giro));
    gfx::PaintVectorIcon(
        canvas, kKeyboardArrowRightIcon, kSeta,
        GetColorProvider()->GetColor(kColorTabForegroundInactiveFrameActive));
  }

  void OnMouseEntered(const ui::MouseEvent& event) override {
    views::Button::OnMouseEntered(event);
    SchedulePaint();
  }

  void OnMouseExited(const ui::MouseEvent& event) override {
    views::Button::OnMouseExited(event);
    SchedulePaint();
  }

 private:
  static constexpr int kSeta = 14;
  const bool aberta_;
  double abertura_;
  raw_ptr<views::ImageView> icone_ = nullptr;
  raw_ptr<views::Label> nome_ = nullptr;
};

BEGIN_METADATA(CabecalhoDaPasta)
END_METADATA

// A primeira linha (o cabeçalho ou o site ativo) fica inteira. O restante
// aparece por recorte, sem espremer texto, ícones ou alvos de clique.
class TrechoDaPasta : public views::View {
  METADATA_HEADER(TrechoDaPasta, views::View)

 public:
  void MostrarAbertura(double abertura, int altura_da_lateral) {
    // Numa pasta grande, animar a altura toda revelaria a parte visível
    // no primeiro quadro. No fim, libera o restante para rolar.
    int altura = (static_cast<int>(children().size()) - 1) * kPassoDaLinha;
    if (abertura < 1.0) {
      altura = gfx::Tween::LinearIntValueBetween(
          abertura, 0, std::min(altura, altura_da_lateral));
    }
    SetPreferredSize(gfx::Size(0, kAlturaLinha + altura));
  }

  void Layout(PassKey) override {
    int y = 0;
    for (views::View* linha : children()) {
      linha->SetBounds(0, y, width(), kAlturaLinha);
      y += kPassoDaLinha;
    }
  }
};

BEGIN_METADATA(TrechoDaPasta)
END_METADATA

// Um favorito: ladrilho com o ícone do site (54x41, cantos 8, um pouco mais
// claro que a lateral e borda fina; medido no Dia).
class Ladrilho : public BotaoArrastavel {
  METADATA_HEADER(Ladrilho, BotaoArrastavel)

 public:
  Ladrilho(const Site& site, base::RepeatingClosure abrir)
      : BotaoArrastavel(std::move(abrir)), site_(site) {
    SetLayoutManager(std::make_unique<views::FillLayout>());
    icone_ = AddChildView(std::make_unique<views::ImageView>());
    icone_->SetImageSize(gfx::Size(18, 18));
    icone_->SetCanProcessEventsWithinSubtree(false);
    SetTooltipText(NomeDoSite(site));
    GetViewAccessibility().SetName(NomeDoSite(site));
    SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  }

  const Site& site() const { return site_; }
  ui::ImageModel icone() const { return icone_->GetImageModel(); }

  void Mostrar(bool aberta, bool ativa, const ui::ImageModel& icone) {
    aberta_ = aberta;
    ativa_ = ativa;
    icone_->SetImage(icone);
    SchedulePaint();
  }

  // Apertado, encolhe um pouco, como uma tecla; com "menos movimento" no
  // sistema, não.
  void StateChanged(ButtonState old_state) override {
    views::Button::StateChanged(old_state);
    const bool apertado = GetState() == STATE_PRESSED;
    if (apertado == (old_state == STATE_PRESSED) || !movimento::Permitido()) {
      return;
    }
    if (!layer()) {
      SetPaintToLayer();
      layer()->SetFillsBoundsOpaquely(false);
    }
    views::AnimationBuilder()
        .Once()
        .SetDuration(base::Milliseconds(100))
        .SetTransform(this,
                      apertado ? gfx::GetScaleTransform(
                                     GetLocalBounds().CenterPoint(), 0.96f)
                               : gfx::Transform(),
                      gfx::Tween::EASE_OUT);
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    const ui::ColorProvider* cores = GetColorProvider();
    if (!cores) {
      return;
    }
    const bool escuro =
        color_utils::IsDark(cores->GetColor(ui::kColorFrameActive));
    // Parado < hover < ativo, em cinza (o hover acendia mais que o ativo; e
    // no Resenha fundo de linha não leva cor). O ativo também tem o contorno
    // mais forte.
    SkColor fundo = escuro ? SkColorSetARGB(0x0D, 0xFF, 0xFF, 0xFF)
                           : SkColorSetARGB(0x99, 0xFF, 0xFF, 0xFF);
    if (ativa_) {
      fundo = escuro ? SkColorSetARGB(0x24, 0xFF, 0xFF, 0xFF) : SK_ColorWHITE;
    } else if (SobPonteiro()) {
      fundo = escuro ? SkColorSetARGB(0x17, 0xFF, 0xFF, 0xFF)
                     : SkColorSetARGB(0xC2, 0xFF, 0xFF, 0xFF);
    }
    const gfx::RectF caixa(GetLocalBounds());
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setColor(fundo);
    canvas->DrawRoundRect(caixa, kRaio, flags);
    flags.setStyle(cc::PaintFlags::kStroke_Style);
    flags.setStrokeWidth(1);
    flags.setColor(escuro ? SkColorSetARGB(ativa_ ? 0x2E : 0x14, 0xFF, 0xFF,
                                           0xFF)
                          : SkColorSetARGB(ativa_ ? 0x26 : 0x14, 0x00, 0x00,
                                           0x00));
    gfx::RectF borda = caixa;
    borda.Inset(0.5f);
    canvas->DrawRoundRect(borda, kRaio, flags);
    // Aberto numa aba (e não é a ativa): um ponto embaixo, como num dock.
    if (aberta_ && !ativa_) {
      cc::PaintFlags ponto;
      ponto.setAntiAlias(true);
      ponto.setColor(cores->GetColor(kColorTabForegroundInactiveFrameActive));
      canvas->DrawCircle(gfx::PointF(width() / 2.0f, height() - 4.0f), 1.5f,
                         ponto);
    }
  }

  void OnMouseEntered(const ui::MouseEvent& event) override {
    views::Button::OnMouseEntered(event);
    SchedulePaint();
  }

  void OnMouseExited(const ui::MouseEvent& event) override {
    views::Button::OnMouseExited(event);
    SchedulePaint();
  }

 private:
  Site site_;
  bool aberta_ = false;
  bool ativa_ = false;
  raw_ptr<views::ImageView> icone_ = nullptr;
};

BEGIN_METADATA(Ladrilho)
END_METADATA

// Sem favoritos no espaço: o quadro tracejado com o alfinete do Dia. Clicar
// põe a aba atual nos favoritos.
class SemFavoritos : public views::Button {
  METADATA_HEADER(SemFavoritos, views::Button)

 public:
  static constexpr int kAltura = 40;

  explicit SemFavoritos(base::RepeatingClosure favoritar)
      : views::Button(std::move(favoritar)) {
    SetLayoutManager(std::make_unique<views::FillLayout>());
    icone_ = AddChildView(std::make_unique<views::ImageView>());
    icone_->SetCanProcessEventsWithinSubtree(false);
    SetPreferredSize(gfx::Size(0, kAltura));
    SetTooltipText(u"Adicionar a aba atual aos favoritos");
    GetViewAccessibility().SetName(u"Adicionar a aba atual aos favoritos");
  }

  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    icone_->SetImage(ui::ImageModel::FromVectorIcon(
        views::kKeepIcon, kColorTabForegroundInactiveFrameActive, 16));
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    const SkColor cor = GetColorProvider()->GetColor(
        kColorTabForegroundInactiveFrameActive);
    gfx::RectF caixa(GetLocalBounds());
    caixa.Inset(0.5f);
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    if (abas::PonteiroEmCima(this)) {
      flags.setColor(SkColorSetA(cor, 0x10));
      canvas->DrawRoundRect(caixa, kRaio, flags);
    }
    flags.setStyle(cc::PaintFlags::kStroke_Style);
    flags.setStrokeWidth(1);
    flags.setColor(SkColorSetA(cor, 0x66));
    const SkScalar tracos[] = {3, 3};
    flags.setPathEffect(cc::PathEffect::MakeDash(tracos, 2, 0));
    canvas->DrawRoundRect(caixa, kRaio, flags);
  }

  void OnMouseEntered(const ui::MouseEvent& event) override {
    views::Button::OnMouseEntered(event);
    SchedulePaint();
  }

  void OnMouseExited(const ui::MouseEvent& event) override {
    views::Button::OnMouseExited(event);
    SchedulePaint();
  }

 private:
  raw_ptr<views::ImageView> icone_ = nullptr;
};

BEGIN_METADATA(SemFavoritos)
END_METADATA

// Os favoritos em grade de 3 colunas (como no Dia), 6 entre eles.
class GradeDeFavoritos : public views::View {
  METADATA_HEADER(GradeDeFavoritos, views::View)

 public:
  static constexpr int kColunas = 3;
  static constexpr int kAltura = 41;
  static constexpr int kFolga = 6;
  static constexpr int kMargemInferior = 3;
  static constexpr int kAlturaDaPrimeiraFila = kAltura + kMargemInferior;

  static int LarguraDaCelula(int grade) {
    return (grade - (kColunas - 1) * kFolga) / kColunas;
  }

  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    const int linhas = (static_cast<int>(children().size()) + kColunas - 1) /
                       kColunas;
    return gfx::Size(
        kColunas * 54 + (kColunas - 1) * kFolga,
        linhas == 0 ? 0 : linhas * kAltura + (linhas - 1) * kFolga);
  }

  void Layout(PassKey) override {
    const int largura = LarguraDaCelula(width());
    int i = 0;
    for (views::View* filho : children()) {
      const int linha = i / kColunas;
      const int coluna = i % kColunas;
      filho->SetBounds(coluna * (largura + kFolga), linha * (kAltura + kFolga),
                       largura, kAltura);
      ++i;
    }
  }
};

BEGIN_METADATA(GradeDeFavoritos)
END_METADATA

// A linha entre os fixados e as abas. Com o ponteiro em cima, um "Limpar"
// no fim dela fecha as abas do espaço (os fixados ficam), como no Dia e no
// Zen.
class Divisor : public views::View {
  METADATA_HEADER(Divisor, views::View)

 public:
  explicit Divisor(BrowserWindowInterface* browser) {
    SetPreferredSize(gfx::Size(0, kAlturaDivisor));
    SetNotifyEnterExitOnChild(true);
    limpar_ = AddChildView(std::make_unique<views::LabelButton>(
        base::BindRepeating(&espacos::FecharAbasDoEspaco,
                            base::Unretained(browser)),
        u"Limpar"));
    limpar_->SetTextSubpixelRenderingEnabled(false);
    limpar_->SetTooltipText(u"Fechar as abas deste espaço (os fixados ficam)");
    limpar_->SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(0, 4)));
    limpar_->SetLabelStyle(views::style::STYLE_BODY_5);
    limpar_->SetVisible(false);
  }

  void Layout(PassKey) override {
    const gfx::Size tamanho = limpar_->GetPreferredSize();
    limpar_->SetBounds(width() - kMargemDivisor - tamanho.width(),
                       (height() - tamanho.height()) / 2, tamanho.width(),
                       tamanho.height());
  }

  void OnMouseEntered(const ui::MouseEvent& event) override {
    limpar_->SetVisible(true);
    SchedulePaint();
  }
  void OnMouseExited(const ui::MouseEvent& event) override {
    limpar_->SetVisible(false);
    SchedulePaint();
  }

  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    limpar_->SetEnabledTextColors(SkColorSetA(
        GetColorProvider()->GetColor(kColorTabForegroundInactiveFrameActive),
        0xB3));
  }

  void OnPaint(gfx::Canvas* canvas) override {
    const SkColor cor = GetColorProvider()->GetColor(
        kColorTabForegroundInactiveFrameActive);
    const int fim = limpar_->GetVisible() ? limpar_->x() - 4
                                          : width() - kMargemDivisor;
    canvas->FillRect(
        gfx::Rect(kMargemDivisor, kAlturaDivisor / 2, fim - kMargemDivisor, 1),
        SkColorSetA(cor, 0x33));
  }

 private:
  raw_ptr<views::LabelButton> limpar_ = nullptr;
};

BEGIN_METADATA(Divisor)
END_METADATA

class AreaDeFixos : public views::View,
                    public views::AnimationDelegateViews,
                    public TabStripModelObserver,
                    public views::ContextMenuController,
                    public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(AreaDeFixos, views::View)

 public:
  AreaDeFixos(BrowserWindowInterface* browser, TabStripView* lateral)
      : views::AnimationDelegateViews(this),
        browser_(browser),
        model_(browser->GetTabStripModel()),
        lateral_(lateral) {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical, gfx::Insets(),
        visual::kEspacoEntreAbas));
    set_context_menu_controller(this);
    AddPreTargetHandler(&arrasto_);
    model_->AddObserver(this);
    Areas()[browser_] = this;
    prefs_.Init(Perfil()->GetPrefs());
    prefs_.Add(kFixosPref,
               base::BindRepeating(&AreaDeFixos::ReconstruirDepois,
                                   base::Unretained(this)));
    prefs_.Add(espacos::kListaPref,
               base::BindRepeating(&AreaDeFixos::ReconstruirDepois,
                                   base::Unretained(this)));
    prefs_.Add(espacos::kQuadroDeFavoritosPref,
               base::BindRepeating(&AreaDeFixos::ReconstruirDepois,
                                   base::Unretained(this)));
    Reconstruir();
  }

  ~AreaDeFixos() override {
    RemovePreTargetHandler(&arrasto_);
    model_->RemoveObserver(this);
    auto it = Areas().find(browser_);
    if (it != Areas().end() && it->second == this) {
      Areas().erase(it);
    }
  }

  // Do menu da aba ("Fixar no espaço"): `destino` vazio = solto; id de
  // pasta; kNovaPasta; kDesafixar.
  void FixarAba(int index, const std::string& destino) {
    if (index < 0 || index >= model_->count()) {
      return;
    }
    content::WebContents* aba = model_->GetWebContentsAt(index);
    if (destino == kDesafixar) {
      if (std::optional<std::string> id = SiteDaAba(aba)) {
        Desligar(aba);
        Remover(Perfil(), *id);
      }
      return;
    }
    if (destino == kNovaPasta) {
      PedirNome(browser_, u"Nova pasta", u"Pasta",
                base::BindOnce(&AreaDeFixos::FixarNaPastaNova,
                               weak_factory_.GetWeakPtr(),
                               model_->GetTabAtIndex(index)->GetHandle()));
      return;
    }
    if (model_->IsTabPinned(index)) {
      index = model_->SetTabPinned(index, false);
    }
    const std::string id =
        Fixar(Perfil(), EspacoAtual(), EnderecoDaAba(aba),
              TituloParaFixar(aba), destino);
    if (!destino.empty()) {
      DefinirPastaAberta(destino, true);
    }
    Ligar(aba, id);
    InvalidarLista();
    Reconstruir();
  }

  // "Adicionar aos favoritos" / "Tirar dos favoritos" do menu da aba. Aba
  // fixada do Chromium (ladrilho antigo) segue o caminho do Chromium.
  bool AlternarFavoritoDaAba(content::WebContents* aba) {
    const int index = model_->GetIndexOfWebContents(aba);
    if (index == TabStripModel::kNoTab || model_->IsTabPinned(index)) {
      return false;
    }
    if (std::optional<std::string> id = SiteDaAba(aba);
        id && EFavorito(Perfil(), *id)) {
      Desligar(aba);
      Remover(Perfil(), *id);
      return true;
    }
    const std::string id =
        Favoritar(Perfil(), EspacoAtual(), EnderecoDaAba(aba),
                  TituloParaFixar(aba));
    Ligar(aba, id);
    InvalidarLista();
    Reconstruir();
    return true;
  }

  bool TemAba(content::WebContents* aba) const {
    return model_->GetIndexOfWebContents(aba) != TabStripModel::kNoTab;
  }

  // --- views::View ---------------------------------------------------------

  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    AtualizarEstados();
  }

  // --- Arrastar pra reorganizar (sites, pastas e favoritos) -----------------

  void Arrastar(ui::MouseEvent* event) {
    views::View* alvo = static_cast<views::View*>(event->target());
    gfx::Point ponto = event->location();
    views::View::ConvertPointToTarget(alvo, this, &ponto);
    switch (event->type()) {
      case ui::EventType::kMousePressed:
        CancelarArrasto();
        ignorar_ate_soltar_ = false;
        // Nem selecionar texto ao renomear, nem clicar no X arrasta a linha.
        if (event->IsOnlyLeftMouseButton() && ids_.contains(alvo)) {
          arrastado_ = static_cast<BotaoArrastavel*>(alvo);
          inicio_ = ponto;
        }
        return;
      case ui::EventType::kMouseDragged:
        if (ignorar_ate_soltar_) {
          event->SetHandled();
          return;
        }
        if (!arrastado_) {
          return;
        }
        if (!arrastando_) {
          if ((ponto - inicio_).Length() < 6) {
            return;
          }
          arrastando_ = true;
          ultimo_clique_.clear();
          arrastado_->SetState(views::Button::STATE_NORMAL);
          arrastado_->AoPerderCaptura(base::BindOnce(
              &AreaDeFixos::CancelarArrasto, weak_factory_.GetWeakPtr()));
          esc_.Ligar(GetWidget()->GetNativeWindow()->GetRootWindow());
          IniciarPrevia(arrastado_, inicio_ - AreaDe(arrastado_).origin());
        }
        AtualizarArrasto(ponto);
        event->SetHandled();
        return;
      case ui::EventType::kMouseReleased:
        if (std::exchange(ignorar_ate_soltar_, false)) {
          event->SetHandled();
          return;
        }
        if (arrastando_) {
          event->SetHandled();
          AtualizarArrasto(ponto);
          if (na_lista_) {
            SoltarNaLista();
          } else {
            Soltar();
          }
          if (reconstrucao_pendente_) {
            GuardarPosicoes();
          }
        }
        CancelarArrasto();
        return;
      case ui::EventType::kMouseCaptureChanged:
        CancelarArrasto();
        return;
      default:
        return;
    }
  }

  void PaintChildren(const views::PaintInfo& info) override {
    views::View::PaintChildren(info);
    // O espaço aberto já indica a ordem. Só soltar dentro precisa de sinal.
    if (!vizinho_ || onde_ != Onde::kDentro) {
      return;
    }
    ui::PaintRecorder recorder(info.context(), size());
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setStyle(cc::PaintFlags::kStroke_Style);
    flags.setStrokeWidth(2);
    flags.setColor(GetColorProvider()->GetColor(ui::kColorAccent));
    gfx::RectF caixa(AreaDe(vizinho_));
    caixa.Inset(1);
    recorder.canvas()->DrawRoundRect(caixa, kRaio, flags);
  }

  // --- Aba da lista arrastada pra cá (AlvoDosFixos) -------------------------

  TabDragTarget* AlvoEm(const gfx::Point& ponto_na_tela) {
    const TabDragController* arrasto = TabDragController::NavegadorAtual();
    if (!arrasto) {
      return nullptr;
    }
    TabDragContext* const anexado =
        const_cast<TabDragContext*>(arrasto->GetAttachedContext());
    const DragSessionData& dados = arrasto->GetSessionData();
    // Uma aba comum desta janela: não um espaço, uma divisão, uma fixada do
    // Chromium nem uma que já é de um site.
    if (!anexado || anexado->GetTabStripModel() != model_ ||
        dados.num_dragging_tabs() != 1 || !dados.dragging_groups.empty() ||
        dados.group_header_drag_data_.has_value() ||
        dados.source_view_index_ >= dados.tab_drag_data_.size()) {
      return nullptr;
    }
    content::WebContents* aba = dados.source_dragged_contents();
    const int index =
        aba ? model_->GetIndexOfWebContents(aba) : TabStripModel::kNoTab;
    if (index == TabStripModel::kNoTab || model_->IsTabPinned(index) ||
        model_->GetTabAtIndex(index)->IsSplit() || SiteDaAba(aba)) {
      return nullptr;
    }
    // Sem nada fixado não tem onde soltar: fixar é pelo botão direito.
    if (ids_.empty() && !quadro_) {
      return nullptr;
    }
    views::View* rolagem = Rolagem();
    if (!rolagem || !rolagem->IsDrawn() ||
        !rolagem->GetBoundsInScreen().Contains(ponto_na_tela)) {
      return nullptr;
    }
    return &alvo_de_aba_;
  }

  // --- views::ContextMenuController ----------------------------------------

  void ShowContextMenuForViewImpl(
      views::View* source,
      const gfx::Point& point,
      ui::mojom::MenuSourceType source_type) override {
    menu_ = std::make_unique<ui::SimpleMenuModel>(this);
    submenu_ = nullptr;
    alvo_.clear();
    pastas_.clear();
    const std::string id = IdDaLinha(source);
    std::string pasta_do_alvo;
    std::optional<Site> site =
        id.empty() ? std::nullopt
                   : SitePorId(Perfil(), id, nullptr, &pasta_do_alvo);
    alvo_ = id;
    if (site && EFavorito(Perfil(), id)) {
      content::WebContents* aba = AbaDoSite(id);
      if (aba && EnderecoDaAba(aba) != site->url) {
        menu_->AddItem(kVoltarAoEndereco, u"Voltar ao endereço fixado");
        menu_->AddItem(kUsarEndereco, u"Usar o endereço atual");
      }
      if (aba) {
        menu_->AddItem(kFecharAba, u"Fechar a aba");
      }
      menu_->AddItem(kSubir, u"Mover para a esquerda");
      menu_->AddItem(kDescer, u"Mover para a direita");
      menu_->AddSeparator(ui::NORMAL_SEPARATOR);
      menu_->AddItem(kDesafixarCmd, u"Tirar dos favoritos");
    } else if (site) {
      content::WebContents* aba = AbaDoSite(id);
      menu_->AddItem(kRenomear, u"Renomear…");
      if (aba && EnderecoDaAba(aba) != site->url) {
        menu_->AddItem(kVoltarAoEndereco, u"Voltar ao endereço fixado");
        menu_->AddItem(kUsarEndereco, u"Usar o endereço atual");
      }
      if (aba) {
        menu_->AddItem(kFecharAba, u"Fechar a aba");
      }
      menu_->AddSeparator(ui::NORMAL_SEPARATOR);
      menu_->AddItem(kSubir, u"Mover para cima");
      menu_->AddItem(kDescer, u"Mover para baixo");
      AdicionarMoverParaPasta(id, pasta_do_alvo);
      menu_->AddSeparator(ui::NORMAL_SEPARATOR);
      menu_->AddItem(kNovaPastaCmd, u"Nova pasta…");
      menu_->AddItem(kDesafixarCmd, u"Desafixar");
    } else if (!id.empty()) {
      // Pasta.
      menu_->AddItem(kRenomear, u"Renomear pasta…");
      menu_->AddItem(kAbrirTodas, u"Abrir todos os sites");
      menu_->AddItem(kFecharTodas, u"Fechar as abas da pasta");
      menu_->AddSeparator(ui::NORMAL_SEPARATOR);
      menu_->AddItem(kSubir, u"Mover para cima");
      menu_->AddItem(kDescer, u"Mover para baixo");
      AdicionarMoverParaPasta(id, pasta_do_alvo);
      menu_->AddSeparator(ui::NORMAL_SEPARATOR);
      int nivel = 0;
      for (const PastaNoMenu& pasta : PastasDoEspaco(Perfil(), EspacoAtual())) {
        if (pasta.id == id) {
          nivel = pasta.nivel;
        }
      }
      if (nivel + 2 <= kNiveisDePasta) {
        menu_->AddItem(kNovaSubpasta, u"Nova pasta aqui dentro…");
      }
      menu_->AddItem(kNovaPastaCmd, u"Nova pasta…");
      menu_->AddItem(kExcluirPasta, u"Excluir a pasta");
    } else {
      if (views::IsViewClass<SemFavoritos>(source)) {
        menu_->AddItem(kOcultarQuadro, u"Ocultar este quadro");
        menu_->AddSeparator(ui::NORMAL_SEPARATOR);
      }
      menu_->AddItem(kNovaPastaCmd, u"Nova pasta…");
    }
    runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::CONTEXT_MENU);
    runner_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(point, gfx::Size()),
                       views::MenuAnchorPosition::kTopLeft, source_type);
  }

  // "Mover para a pasta ›" de um site ou de uma pasta: as pastas do espaço
  // (as de dentro com o caminho), menos a em que ele já está e, pra uma
  // pasta, ela mesma, as de dentro dela e as fundas demais.
  void AdicionarMoverParaPasta(const std::string& id,
                               const std::string& pasta_do_alvo) {
    submenu_ = std::make_unique<ui::SimpleMenuModel>(this);
    if (!pasta_do_alvo.empty()) {
      submenu_->AddItem(kForaDaPasta, u"Fora das pastas");
    }
    for (const PastaNoMenu& pasta : PastasDoEspaco(Perfil(), EspacoAtual())) {
      if (pasta.id == pasta_do_alvo || !CabeEm(Perfil(), id, pasta.id)) {
        continue;
      }
      submenu_->AddItemWithIcon(
          kPrimeiraPasta + pastas_.size(), pasta.caminho,
          ui::ImageModel::FromVectorIcon(vector_icons::kFolderFlippableIcon,
                                         ui::kColorMenuIcon, 16));
      pastas_.push_back(pasta.id);
    }
    if (submenu_->GetItemCount() > 0) {
      menu_->AddSubMenu(kMoverParaPasta, u"Mover para a pasta",
                        submenu_.get());
    }
  }

  // --- ui::SimpleMenuModel::Delegate ---------------------------------------

  void ExecuteCommand(int command_id, int event_flags) override {
    Profile* perfil = Perfil();
    const std::string id = alvo_;
    switch (command_id) {
      case kRenomear: {
        std::optional<Site> site = SitePorId(perfil, id);
        std::u16string atual;
        const std::vector<Entrada> entradas = Do(perfil, EspacoAtual());
        if (site) {
          atual = NomeDoSite(*site);
        } else if (const Entrada* pasta = PastaPorId(entradas, id)) {
          atual = base::UTF8ToUTF16(pasta->nome);
        }
        PedirNome(browser_, site ? u"Renomear" : u"Renomear pasta", atual,
                  base::BindOnce(
                      [](Profile* perfil, std::string id, bool e_site,
                         const std::string& nome) {
                        if (e_site) {
                          RenomearSite(perfil, id, nome);
                        } else {
                          RenomearPasta(perfil, id, nome);
                        }
                      },
                      perfil, id, site.has_value()));
        return;
      }
      case kUsarEndereco:
        if (content::WebContents* aba = AbaDoSite(id)) {
          TrocarEndereco(perfil, id, EnderecoDaAba(aba));
        }
        return;
      case kVoltarAoEndereco:
        // A aba ligada volta pro endereço do site (como o "Back to Pinned"
        // do Dia), no histórico dela.
        if (content::WebContents* aba = AbaDoSite(id)) {
          if (std::optional<Site> fixado = SitePorId(perfil, id)) {
            aba->GetController().LoadURL(fixado->url, content::Referrer(),
                                         ui::PAGE_TRANSITION_AUTO_BOOKMARK,
                                         std::string());
          }
        }
        return;
      case kFecharAba:
        FecharAbaDoSite(id);
        return;
      case kOcultarQuadro:
        // Volta pelas Configurações do Navegador (Geral).
        perfil->GetPrefs()->SetBoolean(espacos::kQuadroDeFavoritosPref, false);
        return;
      case kSubir:
        Mover(perfil, id, -1);
        return;
      case kDescer:
        Mover(perfil, id, 1);
        return;
      case kForaDaPasta:
        MoverParaPasta(perfil, id, "");
        return;
      case kNovaPastaCmd:
      case kNovaSubpasta:
        PedirNome(browser_, u"Nova pasta", u"Pasta",
                  base::BindOnce(
                      &AreaDeFixos::CriarPastaNaLateral,
                      weak_factory_.GetWeakPtr(), EspacoAtual(),
                      command_id == kNovaSubpasta ? id : std::string()));
        return;
      case kDesafixarCmd:
        if (content::WebContents* aba = AbaDoSite(id)) {
          Desligar(aba);
        }
        Remover(perfil, id);
        return;
      case kAbrirTodas:
      case kFecharTodas: {
        // Os das pastas de dentro também.
        const std::vector<Entrada> entradas = Do(perfil, EspacoAtual());
        if (const Entrada* pasta = PastaPorId(entradas, id)) {
          for (const Site& site : SitesDaPasta(*pasta)) {
            if (command_id == kFecharTodas) {
              FecharAbaDoSite(site.id);
            } else if (!AbaDoSite(site.id)) {
              AbrirSite(site, /*ativar=*/false);
            }
          }
        }
        return;
      }
      case kExcluirPasta: {
        // As abas abertas dos sites da pasta (e das de dentro dela)
        // continuam, como abas comuns.
        const std::vector<Entrada> entradas = Do(perfil, EspacoAtual());
        if (const Entrada* pasta = PastaPorId(entradas, id)) {
          for (const Site& site : SitesDaPasta(*pasta)) {
            if (content::WebContents* aba = AbaDoSite(site.id)) {
              Desligar(aba);
            }
          }
        }
        Remover(perfil, id);
        return;
      }
    }
    const size_t i = command_id - kPrimeiraPasta;
    if (i < pastas_.size() && MoverParaPasta(perfil, id, pastas_[i])) {
      DefinirPastaAberta(pastas_[i], true);
    }
  }

  // --- TabStripModelObserver -----------------------------------------------

  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override {
    if (change.type() != TabStripModelChange::kSelectionOnly ||
        selection.active_tab_changed()) {
      AtualizarDepois();
    }
    // Pasta fechada mostra o site da aba ativa: muda com ela. Só refaz a
    // área (todas as linhas, o layout da lateral, e cancela um renomear ou
    // um arrasto em curso) quando o que a pasta fechada mostra muda mesmo:
    // antes era a cada troca de aba, com qualquer pasta fechada.
    if (selection.active_tab_changed() && tem_pasta_fechada_) {
      std::optional<std::string> devia =
          selection.new_contents ? SiteDaAba(selection.new_contents)
                                 : std::nullopt;
      if (devia && !em_pasta_fechada_.contains(*devia)) {
        devia.reset();
      }
      if (devia != mostrado_de_pasta_fechada_) {
        ReconstruirDepois();
      }
    }
  }

  void OnTabChangedAt(tabs::TabInterface* tab,
                      TabChangeType change_type) override {
    if (tab && SiteDaAba(tab->GetContents())) {
      AtualizarDepois();
    }
  }

  void OnTabGroupFocusChanged(
      std::optional<tab_groups::TabGroupId> new_focused_group_id,
      std::optional<tab_groups::TabGroupId> old_focused_group_id) override {
    ReconstruirDepois();
  }

  void OnTabPinnedStateChanged(tabs::TabInterface* tab, int index) override {
    AtualizarDepois();
  }

  void TabGroupedStateChanged(TabStripModel* tab_strip_model,
                              std::optional<tab_groups::TabGroupId> old_group,
                              std::optional<tab_groups::TabGroupId> new_group,
                              tabs::TabInterface* tab,
                              int index) override {
    AtualizarDepois();
  }

 private:
  Profile* Perfil() const { return browser_->GetProfile(); }

  std::string EspacoAtual() const {
    std::optional<tab_groups::TabGroupId> grupo = model_->GetFocusedGroup();
    // Sem grupo focado (no meio de um arrasto, o Chromium tira o foco a cada
    // aba que entra de outro grupo): o espaço que esta janela mostra. O
    // `Ativo` é do perfil, o último usado em qualquer janela: com duas
    // janelas em espaços diferentes, a que recebia uma aba arrastada
    // mostrava (e gravava) os fixados do espaço da outra.
    if (!grupo) {
      grupo = espacos::GrupoVisivel(model_);
    }
    if (grupo) {
      if (std::optional<std::string> espaco =
              espacos::EspacoDoGrupo(Perfil(), grupo->ToString())) {
        return *espaco;
      }
    }
    return espacos::Ativo(Perfil());
  }

  std::string IdDaLinha(views::View* linha) const {
    auto it = ids_.find(linha);
    return it == ids_.end() ? std::string() : it->second;
  }

  // Aba desta janela ligada ao site.
  content::WebContents* AbaDoSite(const std::string& id) const {
    for (int i = 0; i < model_->count(); ++i) {
      content::WebContents* aba = model_->GetWebContentsAt(i);
      if (SiteDaAba(aba) == id) {
        return aba;
      }
    }
    return nullptr;
  }

  void Desligar(content::WebContents* aba) {
    Ligar(aba, std::string());
    InvalidarLista();
  }

  void FecharAbaDoSite(const std::string& id) {
    if (content::WebContents* aba = AbaDoSite(id)) {
      const int index = model_->GetIndexOfWebContents(aba);
      if (index != TabStripModel::kNoTab) {
        // Vai pro histórico: Ctrl+Shift+T traz de volta (ligada ao site).
        model_->CloseWebContentsAt(
            index, TabCloseTypes::CLOSE_USER_GESTURE |
                       TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB);
      }
    }
  }

  void DefinirPastaAberta(const std::string& id, bool aberta) {
    if (aberta) {
      pastas_abertas_.insert(id);
    } else {
      pastas_abertas_.erase(id);
    }
    ReconstruirDepois();
  }

  // Só anima um pedido explícito. Trocar de espaço, restaurar a sessão e
  // soltar um item numa pasta já devem mostrar a lista definitiva.
  void AlternarPasta(const std::string& id) {
    // Dois cliques antes da tarefa de reconstruir se anulam.
    animar_pasta_ = animar_pasta_ == id ? std::string() : id;
    DefinirPastaAberta(id, !pastas_abertas_.contains(id));
  }

  void AnimationProgressed(const gfx::Animation* animation) override {
    MostrarAbertura();
  }

  void MostrarAbertura() {
    const double abertura = abertura_.GetCurrentValue();
    cabecalho_animado_->MostrarAbertura(abertura);
    trecho_da_pasta_->MostrarAbertura(abertura, lateral_->height());
    if (trecho_da_ativa_) {
      trecho_da_ativa_->MostrarAbertura(abertura, lateral_->height());
      // Se a ativa está numa subpasta, fechada ela fica um nível abaixo
      // do cabeçalho. Acompanha o recuo sem saltar no último quadro.
      auto* ativa =
          static_cast<LinhaDoSite*>(trecho_da_ativa_->children().front());
      ativa->Recuar(gfx::Tween::LinearIntValueBetween(
          abertura, (niveis_.at(cabecalho_animado_) + 1) * kRecuoDaPasta,
          niveis_.at(ativa) * kRecuoDaPasta));
    }
  }

  void AnimationEnded(const gfx::Animation* animation) override {
    if (abertura_.GetCurrentValue() == 0) {
      // Agora pode desmontar as linhas que saíram de vista.
      ReconstruirDepois();
    }
  }

  void CriarPastaNaLateral(const std::string& espaco,
                          const std::string& dentro,
                          const std::string& nome) {
    const std::string id = CriarPasta(Perfil(), espaco, nome, dentro);
    if (id.empty()) {
      return;
    }
    if (!dentro.empty()) {
      DefinirPastaAberta(dentro, true);
    }
    DefinirPastaAberta(id, true);
  }

  void FixarNaPastaNova(tabs::TabHandle aba, const std::string& nome) {
    tabs::TabInterface* tab = aba.Get();
    const int index = tab ? model_->GetIndexOfTab(tab) : TabStripModel::kNoTab;
    if (index == TabStripModel::kNoTab) {
      return;
    }
    FixarAba(index, CriarPasta(Perfil(), EspacoAtual(), nome));
  }

  // Clique no site: a aba dele (se aberta) ou uma aba nova ligada a ele, no
  // espaço atual (e no container do espaço).
  void Abrir(const std::string& id) {
    if (content::WebContents* aba = AbaDoSite(id)) {
      const int index = model_->GetIndexOfWebContents(aba);
      if (index != TabStripModel::kNoTab) {
        model_->ActivateTabAt(
            index, TabStripUserGestureDetails(
                       TabStripUserGestureDetails::GestureType::kOther));
      }
      return;
    }
    if (std::optional<Site> site = SitePorId(Perfil(), id)) {
      AbrirSite(*site, /*ativar=*/true);
    }
  }

  void AbrirSite(const Site& site, bool ativar) {
    NavigateParams params(browser_, site.url,
                          ui::PAGE_TRANSITION_AUTO_BOOKMARK);
    params.disposition = ativar ? WindowOpenDisposition::kNewForegroundTab
                                : WindowOpenDisposition::kNewBackgroundTab;
    Navigate(&params);
    content::WebContents* aba = params.navigated_or_inserted_contents;
    if (!aba) {
      return;
    }
    // Liga antes do próximo layout: a aba já nasce fora da lista.
    Ligar(aba, site.id);
    // No grupo do espaço atual (o Navigate pode pôr a aba solta).
    const int index = model_->GetIndexOfWebContents(aba);
    if (index != TabStripModel::kNoTab) {
      if (std::optional<tab_groups::TabGroupId> grupo =
              model_->GetFocusedGroup();
          grupo && model_->GetTabGroupForTab(index) != grupo) {
        model_->AddToExistingGroup({index}, *grupo, /*add_to_end=*/true);
      }
    }
    InvalidarLista();
    AtualizarDepois();
  }

  // A lista de abas (TabGroupView do espaço) esconde as abas ligadas: depois
  // de ligar ou desligar, refaz o layout dela.
  void InvalidarLista() {
    views::View* raiz = lateral_;
    std::vector<views::View*> pilha = {raiz};
    while (!pilha.empty()) {
      views::View* view = pilha.back();
      pilha.pop_back();
      view->InvalidateLayout();
      for (views::View* filho : view->children()) {
        pilha.push_back(filho);
      }
    }
  }

  void ReconstruirDepois() {
    if (reconstrucao_pendente_) {
      return;
    }
    reconstrucao_pendente_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&AreaDeFixos::Reconstruir,
                                  weak_factory_.GetWeakPtr()));
  }

  void AtualizarDepois() {
    if (atualizacao_pendente_) {
      return;
    }
    atualizacao_pendente_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&AreaDeFixos::AtualizarEstados,
                                  weak_factory_.GetWeakPtr()));
  }

  void Reconstruir() {
    reconstrucao_pendente_ = false;
    CancelarArrasto();
    previa_.Limpar();
    // Um segundo clique no meio do movimento parte da altura já revelada.
    const bool atualizar_hover =
        !animar_pasta_.empty() ||
        (cabecalho_animado_ && abertura_.GetCurrentValue() == 0);
    const bool abrindo = pastas_abertas_.contains(animar_pasta_);
    double inicio = abrindo ? 0.0 : 1.0;
    if (cabecalho_animado_ && IdDaLinha(cabecalho_animado_) == animar_pasta_) {
      inicio = abertura_.GetCurrentValue();
    }
    if (!animar_pasta_.empty() &&
        (!movimento::Permitido() || inicio == (abrindo ? 1.0 : 0.0))) {
      animar_pasta_.clear();
    }
    abertura_.Reset(inicio);
    cabecalho_animado_ = nullptr;
    trecho_da_pasta_ = nullptr;
    trecho_da_ativa_ = nullptr;
    ordem_.clear();
    RemoveAllChildViews();
    linhas_.clear();
    ladrilhos_.clear();
    ids_.clear();
    niveis_.clear();
    pais_.clear();
    quadro_ = nullptr;
    divisor_ = nullptr;
    const std::vector<Site> favoritos = Favoritos(Perfil(), EspacoAtual());
    if (favoritos.empty()) {
      if (espacos::MostrarQuadroDeFavoritos(Perfil())) {
        quadro_ = AddChildView(std::make_unique<SemFavoritos>(base::BindRepeating(
            [](AreaDeFixos* area) {
              if (content::WebContents* aba =
                      area->model_->GetActiveWebContents()) {
                area->AlternarFavoritoDaAba(aba);
              }
            },
            base::Unretained(this))));
        quadro_->set_context_menu_controller(this);
      }
    } else {
      auto* grade = AddChildView(std::make_unique<GradeDeFavoritos>());
      grade->SetProperty(
          views::kMarginsKey,
          gfx::Insets::TLBR(0, 0, GradeDeFavoritos::kMargemInferior, 0));
      for (const Site& site : favoritos) {
        auto* ladrilho = grade->AddChildView(std::make_unique<Ladrilho>(
            site, base::BindRepeating(&AreaDeFixos::Abrir,
                                      base::Unretained(this), site.id)));
        ladrilho->set_context_menu_controller(this);
        ladrilhos_.push_back(ladrilho);
        ids_[ladrilho] = site.id;
      }
    }
    const std::vector<Entrada> entradas = Do(Perfil(), EspacoAtual());
    tem_pasta_fechada_ = false;
    em_pasta_fechada_.clear();
    mostrado_de_pasta_fechada_.reset();
    AdicionarEntradas(entradas, /*nivel=*/0, /*pasta=*/std::string(),
                      SiteDaAba(model_->GetActiveWebContents()));
    animar_pasta_.clear();
    if (cabecalho_animado_) {
      MostrarAbertura();
      abertura_.SetSlideDuration(abrindo ? base::Milliseconds(170)
                                         : base::Milliseconds(140));
      if (abrindo) {
        abertura_.Show();
      } else {
        abertura_.Hide();
      }
    }
    if (!entradas.empty()) {
      divisor_ = AddChildView(std::make_unique<Divisor>(browser_));
    }
    // Sem a linha no fim, a folga de uma aba até a lista.
    SetBorder(entradas.empty() ? views::CreateEmptyBorder(gfx::Insets::TLBR(
                                     0, 0, visual::kEspacoEntreAbas, 0))
                               : nullptr);
    AtualizarEstados();
    PreferredSizeChanged();
    EncaixarDepoisDeSoltar();
    if (atualizar_hover && abas::PonteiroEmCima(this)) {
      // O cabeçalho sob o ponteiro foi trocado. Dar a entrada ao novo
      // botão para ele também receber a saída, mesmo com o mouse parado.
      GetWidget()->LayoutRootViewIfNecessary();
      GetWidget()->SynthesizeMouseMoveEvent();
    }
  }

  // --- Renomear no lugar (clique duplo) -------------------------------------

  // Cada clique (esquerdo) num site passa aqui: o segundo no mesmo site,
  // dentro do tempo do clique duplo, abre o campo de renomear. A pasta só
  // renomeia pelo menu.
  bool CliqueDuplo(const std::string& id) {
    const base::TimeTicks agora = base::TimeTicks::Now();
    const bool duplo =
        id == ultimo_clique_ &&
        agora - quando_ultimo_clique_ <=
            base::Milliseconds(ui::kDoubleClickTimeMs);
    ultimo_clique_ = duplo ? std::string() : id;
    quando_ultimo_clique_ = agora;
    if (duplo) {
      EditarSite(id);
    }
    return duplo;
  }

  void EditarSite(const std::string& id) {
    for (LinhaDoSite* linha : linhas_) {
      if (ids_[linha] == id) {
        abas::EditarNoLugar(
            linha, linha->rotulo(), linha->rotulo().GetText(),
            base::BindOnce(
                [](Profile* perfil, std::string id, std::u16string nome) {
                  // Vazio volta o endereço (NomeDoSite).
                  RenomearSite(perfil, id, base::UTF16ToUTF8(nome));
                },
                Perfil(), id));
        return;
      }
    }
  }

  // Os itens de uma lista (a do espaço ou a de dentro de uma pasta), com as
  // pastas de dentro recuadas mais um passo cada.
  void AdicionarEntradas(const std::vector<Entrada>& entradas,
                         int nivel,
                         const std::string& pasta,
                         const std::optional<std::string>& site_ativo,
                         bool recortar = false) {
    for (const Entrada& entrada : entradas) {
      if (!entrada.pasta) {
        AdicionarSite(entrada.site, nivel, pasta, recortar,
                      site_ativo == entrada.id);
        continue;
      }
      const bool aberta = pastas_abertas_.contains(entrada.id);
      tem_pasta_fechada_ |= !aberta;
      const bool animar = entrada.id == animar_pasta_;
      if (animar) {
        trecho_da_pasta_ = AddChildView(std::make_unique<TrechoDaPasta>());
      }
      auto* cabecalho =
          PaiDaLinha(recortar || animar)
              ->AddChildView(std::make_unique<CabecalhoDaPasta>(
                  entrada.nome, aberta, nivel * kRecuoDaPasta,
                  base::BindRepeating(&AreaDeFixos::AlternarPasta,
                                      base::Unretained(this), entrada.id)));
      if (animar) {
        cabecalho_animado_ = cabecalho;
      }
      cabecalho->set_context_menu_controller(this);
      ordem_.push_back(cabecalho);
      ids_[cabecalho] = entrada.id;
      niveis_[cabecalho] = nivel;
      pais_[cabecalho] = pasta;
      if (aberta || animar) {
        AdicionarEntradas(entrada.itens, nivel + 1, entrada.id, site_ativo,
                          recortar || animar);
      } else {
        JuntarSites(entrada, em_pasta_fechada_);
        if (site_ativo) {
          // Pasta fechada: só o site da aba ativa fica à vista (como no
          // Zen), mesmo vindo de uma pasta de dentro dela.
          std::string de_quem;
          if (const Entrada* site =
                  SiteNaPasta(entrada, *site_ativo, &de_quem)) {
            AdicionarSite(site->site, nivel + 1, de_quem, recortar,
                          /*ativa=*/true);
            mostrado_de_pasta_fechada_ = site->id;
          }
        }
      }
    }
  }

  // Os sites de dentro da pasta, em qualquer nível.
  static void JuntarSites(const Entrada& pasta, std::set<std::string>& ids) {
    for (const Entrada& item : pasta.itens) {
      if (item.pasta) {
        JuntarSites(item, ids);
      } else {
        ids.insert(item.id);
      }
    }
  }

  // O site `id` dentro da pasta (em qualquer nível); `pasta` recebe a pasta
  // em que ele está.
  static const Entrada* SiteNaPasta(const Entrada& de_fora,
                                    const std::string& id,
                                    std::string* pasta) {
    for (const Entrada& item : de_fora.itens) {
      if (!item.pasta && item.id == id) {
        *pasta = de_fora.id;
        return &item;
      }
      if (item.pasta) {
        if (const Entrada* achado = SiteNaPasta(item, id, pasta)) {
          return achado;
        }
      }
    }
    return nullptr;
  }

  views::View* PaiDaLinha(bool recortar) {
    if (!recortar) {
      return this;
    }
    return trecho_da_ativa_ ? trecho_da_ativa_.get() : trecho_da_pasta_.get();
  }

  void AdicionarSite(const Site& site,
                     int nivel,
                     const std::string& pasta,
                     bool recortar,
                     bool ativa) {
    // O site ativo continua visível mesmo fechada. As linhas de cima e
    // de baixo dele se recolhem em dois trechos, no mesmo ritmo.
    if (recortar && ativa) {
      trecho_da_ativa_ = AddChildView(std::make_unique<TrechoDaPasta>());
    }
    auto* linha =
        PaiDaLinha(recortar)->AddChildView(std::make_unique<LinhaDoSite>(
            site, nivel * kRecuoDaPasta,
            base::BindRepeating(&AreaDeFixos::Abrir, base::Unretained(this),
                                site.id),
            base::BindRepeating(&AreaDeFixos::FecharAbaDoSite,
                                base::Unretained(this), site.id),
            base::BindRepeating(&AreaDeFixos::CliqueDuplo,
                                base::Unretained(this), site.id)));
    linha->set_context_menu_controller(this);
    ordem_.push_back(linha);
    linhas_.push_back(linha);
    ids_[linha] = site.id;
    niveis_[linha] = nivel;
    pais_[linha] = pasta;
  }

  // Aba aberta/ativa e ícone de cada site; e arruma as ligações: aba ligada
  // a site que não existe mais (ou que é de outro espaço) vira aba comum, e
  // duas abas no mesmo site ficam só com a primeira.
  void AtualizarEstados() {
    atualizacao_pendente_ = false;
    Profile* perfil = Perfil();
    // Converter mexe no TabStripModel, e isto roda também no OnThemeChanged,
    // que vem no meio de notificações dele (AddTab, ActivateTab): mexer ali
    // dá CHECK de reentrância. Fica pra uma tarefa.
    if (model_->IndexOfFirstNonPinnedTab() > 0) {
      ConverterDepois();
    }
    std::map<std::string, content::WebContents*> abertas;
    bool mudou = false;
    for (int i = 0; i < model_->count(); ++i) {
      content::WebContents* aba = model_->GetWebContentsAt(i);
      std::optional<std::string> id = SiteDaAba(aba);
      if (!id) {
        continue;
      }
      std::string espaco;
      const bool existe = SitePorId(perfil, *id, &espaco).has_value();
      std::optional<std::string> espaco_da_aba;
      if (std::optional<tab_groups::TabGroupId> grupo =
              model_->GetTabGroupForTab(i)) {
        espaco_da_aba = espacos::EspacoDoGrupo(perfil, grupo->ToString());
      }
      // Na divisão de tela a aba aparece no par, na lista: vira aba comum
      // (senão aparecia duas vezes, ali e no lugar do site).
      tabs::TabInterface* tab = model_->GetTabAtIndex(i);
      if (!existe || abertas.contains(*id) || (tab && tab->IsSplit()) ||
          (espaco_da_aba && *espaco_da_aba != espaco)) {
        Ligar(aba, std::string());
        mudou = true;
        continue;
      }
      abertas[*id] = aba;
    }
    if (mudou) {
      InvalidarLista();
    }

    content::WebContents* ativa = model_->GetActiveWebContents();
    if (tem_pasta_fechada_) {
      // A Paleta liga a aba ao site só depois de ativá-la: a troca de aba
      // (OnTabStripModelChanged) ainda não sabia que ela é de uma pasta
      // fechada, e a linha dela não aparecia.
      std::optional<std::string> devia = SiteDaAba(ativa);
      if (devia && !em_pasta_fechada_.contains(*devia)) {
        devia.reset();
      }
      if (devia != mostrado_de_pasta_fechada_) {
        ReconstruirDepois();
      }
    }
    for (LinhaDoSite* linha : linhas_) {
      auto it = abertas.find(linha->site().id);
      content::WebContents* aba = it == abertas.end() ? nullptr : it->second;
      linha->Mostrar(aba != nullptr, aba && aba == ativa,
                     IconeDe(linha->site(), aba),
                     aba && aba->IsCurrentlyAudible());
    }
    for (Ladrilho* ladrilho : ladrilhos_) {
      auto it = abertas.find(ladrilho->site().id);
      content::WebContents* aba = it == abertas.end() ? nullptr : it->second;
      ladrilho->Mostrar(aba != nullptr, aba && aba == ativa,
                        IconeDe(ladrilho->site(), aba));
    }
  }

  void ConverterDepois() {
    if (conversao_pendente_) {
      return;
    }
    conversao_pendente_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&AreaDeFixos::Converter,
                                  weak_factory_.GetWeakPtr()));
  }

  void Converter() {
    // No meio de um arrasto a aba ainda vai mudar de lugar (ou de janela).
    if (TabDragController::IsActive()) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
          FROM_HERE,
          base::BindOnce(&AreaDeFixos::Converter, weak_factory_.GetWeakPtr()),
          base::Milliseconds(300));
      return;
    }
    conversao_pendente_ = false;
    if (ConverterFixadasDoChromium()) {
      Reconstruir();
    }
  }

  // Aba fixada do jeito do Chromium (sessão do pacote anterior, ou aba
  // arrastada pra área dos ladrilhos) vira favorito do espaço atual: assim os
  // ladrilhos são sempre do espaço e iguais em todas as janelas.
  bool ConverterFixadasDoChromium() {
    std::vector<content::WebContents*> fixadas;
    for (int i = 0; i < model_->IndexOfFirstNonPinnedTab(); ++i) {
      fixadas.push_back(model_->GetWebContentsAt(i));
    }
    for (content::WebContents* aba : fixadas) {
      int index = model_->GetIndexOfWebContents(aba);
      if (index == TabStripModel::kNoTab) {
        continue;
      }
      std::string id;
      if (std::optional<std::string> atual = SiteDaAba(aba);
          atual && EFavorito(Perfil(), *atual)) {
        id = *atual;
      } else {
        id = Favoritar(Perfil(), EspacoAtual(), EnderecoDaAba(aba),
                       TituloParaFixar(aba));
      }
      Ligar(aba, id);
      index = model_->SetTabPinned(index, false);
      if (std::optional<tab_groups::TabGroupId> grupo =
              model_->GetFocusedGroup();
          grupo && model_->GetTabGroupForTab(index) != grupo) {
        model_->AddToExistingGroup({index}, *grupo, /*add_to_end=*/true);
      }
    }
    if (!fixadas.empty()) {
      InvalidarLista();
    }
    return !fixadas.empty();
  }

  // Ícone da aba aberta, ou o guardado no histórico de favicons.
  ui::ImageModel IconeDe(const Site& site, content::WebContents* aba) {
    ui::ImageModel icone;
    if (aba) {
      if (tabs::TabInterface* tab =
              tabs::TabInterface::MaybeGetFromContents(aba)) {
        if (TabUIHelper* ajudante = TabUIHelper::From(tab)) {
          icone = ajudante->GetFavicon();
        }
      }
      // Guarda pra quando a aba fechar (site que não estava no histórico
      // de favicons ficava com o globo).
      // Só enquanto a aba está no site do fixado: navegando nela pra outro
      // lugar, o ícone do outro site ficava guardado como o deste (e
      // aparecia depois de fechar a aba, até reiniciar).
      if (!icone.IsEmpty() && EnderecoDaAba(aba).host() == site.url.host()) {
        icones_[site.url] = icone;
      }
    } else {
      auto guardado = icones_.find(site.url);
      if (guardado != icones_.end()) {
        icone = guardado->second;
      } else {
        BuscarIcone(site.url);
      }
    }
    if (icone.IsEmpty()) {
      icone = favicon::GetDefaultFaviconModel();
    }
    return icone;
  }

  // Ícone de site sem aba aberta: do histórico de favicons.
  void BuscarIcone(const GURL& url) {
    if (buscando_.contains(url)) {
      return;
    }
    favicon::FaviconService* servico = FaviconServiceFactory::GetForProfile(
        Perfil(), ServiceAccessType::EXPLICIT_ACCESS);
    if (!servico) {
      return;
    }
    buscando_.insert(url);
    servico->GetFaviconImageForPageURL(
        url,
        base::BindOnce(
            [](base::WeakPtr<AreaDeFixos> area, GURL url,
               const favicon_base::FaviconImageResult& resultado) {
              if (!area || resultado.image.IsEmpty()) {
                return;
              }
              area->icones_[url] =
                  ui::ImageModel::FromImage(resultado.image);
              area->AtualizarDepois();
            },
            weak_factory_.GetWeakPtr(), url),
        &rastreador_);
  }

  static constexpr int kRenomear = 1;
  static constexpr int kUsarEndereco = 2;
  static constexpr int kFecharAba = 3;
  static constexpr int kSubir = 4;
  static constexpr int kDescer = 5;
  static constexpr int kMoverParaPasta = 6;
  static constexpr int kForaDaPasta = 7;
  static constexpr int kNovaPastaCmd = 8;
  static constexpr int kDesafixarCmd = 9;
  static constexpr int kAbrirTodas = 10;
  static constexpr int kFecharTodas = 11;
  static constexpr int kExcluirPasta = 12;
  static constexpr int kOcultarQuadro = 13;
  static constexpr int kVoltarAoEndereco = 14;
  static constexpr int kNovaSubpasta = 15;
  static constexpr int kPrimeiraPasta = 100;

  raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<TabStripModel> model_;
  // A lateral (TabStripView): a lista de abas que esconde as ligadas é
  // filha dela, não da rolagem em que a área mora.
  raw_ptr<TabStripView> lateral_;
  PrefChangeRegistrar prefs_;
  std::vector<raw_ptr<views::View>> ordem_;
  std::vector<raw_ptr<LinhaDoSite>> linhas_;
  std::vector<raw_ptr<Ladrilho>> ladrilhos_;
  std::map<views::View*, std::string> ids_;
  // De cada linha de site ou pasta: quantas pastas em volta e a pasta em que
  // está (vazia = solta).
  std::map<views::View*, int> niveis_;
  std::map<views::View*, std::string> pais_;
  // Lugares de soltar uma aba arrastada da lista: o quadro dos favoritos e a
  // linha embaixo dos fixados.
  raw_ptr<views::View> quadro_ = nullptr;
  raw_ptr<views::View> divisor_ = nullptr;
  std::map<GURL, ui::ImageModel> icones_;
  std::set<GURL> buscando_;
  base::CancelableTaskTracker rastreador_;
  std::string alvo_;
  std::vector<std::string> pastas_;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<ui::SimpleMenuModel> submenu_;
  std::unique_ptr<views::MenuRunner> runner_;
  bool reconstrucao_pendente_ = false;
  // O último clique num site (CliqueDuplo).
  std::string ultimo_clique_;
  base::TimeTicks quando_ultimo_clique_;
  bool atualizacao_pendente_ = false;
  bool conversao_pendente_ = false;
  // Cada janela começa com todas as pastas fechadas. Os ids são únicos
  // entre espaços, então trocar de espaço preserva as escolhas da janela.
  std::set<std::string> pastas_abertas_;
  std::string animar_pasta_;
  gfx::SlideAnimation abertura_{this};
  raw_ptr<CabecalhoDaPasta> cabecalho_animado_ = nullptr;
  raw_ptr<TrechoDaPasta> trecho_da_pasta_ = nullptr;
  raw_ptr<TrechoDaPasta> trecho_da_ativa_ = nullptr;
  bool tem_pasta_fechada_ = false;
  // Os sites dentro de pastas fechadas, e o que está à vista por ser o da
  // aba ativa (um só: a aba ativa é uma).
  std::set<std::string> em_pasta_fechada_;
  std::optional<std::string> mostrado_de_pasta_fechada_;

  // Arrastar: o que, de onde, e pra perto de quem.
  enum class Onde { kAntes, kDepois, kDentro };
  class Arrasto : public ui::EventHandler {
   public:
    explicit Arrasto(AreaDeFixos* area) : area_(area) {}
    void OnMouseEvent(ui::MouseEvent* event) override {
      area_->Arrastar(event);
    }

   private:
    raw_ptr<AreaDeFixos> area_;
  };
  Arrasto arrasto_{this};
  // Esc larga o arrasto. Um atalho do Views não serve: a barra de endereço
  // fica com o Esc antes dele, e numa aba nova o foco está lá (soltar gravava
  // a ordem nova). Por isso na raiz da janela, antes de todos, e só durante o
  // arrasto.
  class EscDoArrasto : public ui::EventHandler {
   public:
    explicit EscDoArrasto(AreaDeFixos* area) : area_(area) {}
    ~EscDoArrasto() override { Desligar(); }

    void Ligar(aura::Window* raiz) {
      Desligar();
      raiz->AddPreTargetHandler(this, ui::EventTarget::Priority::kSystem);
      raiz_.Add(raiz);
    }

    // A janela pode ter fechado antes (o WindowTracker a esquece).
    void Desligar() {
      while (!raiz_.windows().empty()) {
        raiz_.Pop()->RemovePreTargetHandler(this);
      }
    }

    void OnKeyEvent(ui::KeyEvent* event) override {
      if (event->type() == ui::EventType::kKeyPressed &&
          event->key_code() == ui::VKEY_ESCAPE) {
        event->StopPropagation();
        area_->ignorar_ate_soltar_ = true;
        area_->CancelarArrasto();
      }
    }

   private:
    raw_ptr<AreaDeFixos> area_;
    aura::WindowTracker raiz_;
  };
  EscDoArrasto esc_{this};
  static constexpr int kFolgaDosLados = 24;
  PreviaDeArrasto previa_;
  gfx::Vector2d pega_;
  gfx::Point ponteiro_;
  bool cartao_em_grade_ = false;
  ui::ImageModel icone_da_aba_;
  int altura_reservada_ = 0;
  views::ViewTracker linha_reservada_;
  bool ignorar_ate_soltar_ = false;
  std::set<raw_ptr<views::View>> bloco_;
  std::map<std::string, bool> destinos_;
  std::map<std::string, gfx::Point> posicoes_;
  base::OneShotTimer espera_pasta_;
  base::RepeatingTimer rolar_;
  gfx::Point inicio_da_espera_;
  raw_ptr<views::View> pasta_sob_mouse_ = nullptr;
  raw_ptr<views::View> entrar_na_pasta_ = nullptr;
  raw_ptr<BotaoArrastavel> arrastado_ = nullptr;
  raw_ptr<views::View> vizinho_ = nullptr;
  Onde onde_ = Onde::kAntes;
  gfx::Point inicio_;
  bool arrastando_ = false;
  // Uma aba da lista está sendo arrastada por cima (sem `arrastado_`).
  bool externo_ = false;
  // Um site arrastado pra baixo da área: vai pra lista de abas, antes ou depois
  // de `aba_de_destino_` (sem ela, a lista está vazia).
  bool na_lista_ = false;
  tabs::TabHandle aba_de_destino_;
  bool depois_da_aba_ = false;

  // O alvo do TabDragController pra aba da lista (BrowserView::
  // GetTabDragTarget, via AlvoDosFixos).
  class AlvoDeAba : public TabDragTarget {
   public:
    explicit AlvoDeAba(AreaDeFixos* area) : area_(area) {}
    ~AlvoDeAba() override { ao_destruir_.Notify(); }

    void OnTabDragEntered() override {}
    TabDragContext* OnTabDragUpdated(
        TabDragTarget::DragController& controller,
        const gfx::Point& point_in_screen) override {
      area_->ArrastoDeAba(point_in_screen, controller.GetSessionData());
      return const_cast<TabDragContext*>(controller.GetAttachedContext());
    }
    void OnTabDragExited(const gfx::Point& point_in_screen) override {
      area_->FimDoArrastoDeAba();
    }
    void OnTabDragEnded() override { area_->FimDoArrastoDeAba(); }
    bool CanDropTab() override { return area_->PodeSoltarAba(); }
    void HandleTabDrop(TabDragTarget::DragController& controller) override {
      const DragSessionData& dados = controller.GetSessionData();
      area_->SoltarAba(dados.source_view_index_ < dados.tab_drag_data_.size()
                           ? dados.source_dragged_contents()
                           : nullptr);
    }
    base::CallbackListSubscription RegisterWillDestroyCallback(
        base::OnceClosure callback) override {
      return ao_destruir_.Add(std::move(callback));
    }

   private:
    raw_ptr<AreaDeFixos> area_;
    base::OnceClosureList ao_destruir_;
  };
  // Por último: some antes do resto da área (avisa o TabDragController).
  AlvoDeAba alvo_de_aba_{this};

  // A conversão parte do pai para desconsiderar o deslocamento da linha.
  // Usar a posição animada aqui faria duas linhas disputarem o mesmo ponto.
  gfx::Rect AreaDe(views::View* view) const {
    return gfx::ToEnclosingRect(views::View::ConvertRectToTarget(
        view->parent(), this, gfx::RectF(view->bounds())));
  }

  gfx::Point NaLateral(gfx::Point ponto) const {
    views::View::ConvertPointToTarget(this, lateral_.get(), &ponto);
    return ponto;
  }

  // Uma pasta aberta ocupa também as linhas de todos os níveis abaixo.
  size_t AposSubarvore(size_t i) const {
    const int nivel = niveis_.at(ordem_[i++]);
    while (i < ordem_.size() && niveis_.at(ordem_[i]) > nivel) {
      ++i;
    }
    return i;
  }

  void IniciarPrevia(views::View* origem, gfx::Vector2d pega) {
    previa_.Limpar();
    for (const auto& [linha, id] : ids_) {
      static_cast<BotaoArrastavel*>(linha)->EmArrasto(true);
    }
    pega_ = pega;
    cartao_em_grade_ = views::IsViewClass<Ladrilho>(origem);
    previa_.Levar(lateral_, origem, 0);
    if (externo_) {
      return;
    }
    bloco_.insert(origem);
    if (views::IsViewClass<CabecalhoDaPasta>(origem)) {
      const size_t i = std::ranges::find(ordem_, origem) - ordem_.begin();
      const size_t fim = AposSubarvore(i);
      for (size_t j = i + 1; j < fim; ++j) {
        views::View* filho = ordem_[j];
        bloco_.insert(filho);
        previa_.Levar(lateral_, filho, (j - i) * kPassoDaLinha);
      }
    }
  }

  bool CabeNoDestino(const std::string& pasta) {
    if (!views::IsViewClass<CabecalhoDaPasta>(arrastado_)) {
      return true;
    }
    // CabeEm percorre a árvore do perfil. Basta conferir cada pasta uma vez
    // no gesto, e Posicionar/MoverParaPasta validam de novo ao gravar.
    auto [it, novo] = destinos_.try_emplace(pasta);
    if (novo) {
      it->second = CabeEm(Perfil(), ids_.at(arrastado_), pasta);
    }
    return it->second;
  }

  // O mesmo site ocupa uma linha na lista e só uma célula nos favoritos.
  // Recriar a apresentação apenas ao cruzar de um formato para o outro.
  void AjustarFormato(bool grade, int largura) {
    if (cartao_em_grade_ == grade) {
      return;
    }
    cartao_em_grade_ = grade;
    auto* favorito = views::AsViewClass<Ladrilho>(arrastado_);
    if (grade == (favorito != nullptr)) {
      previa_.TrocarFormato(nullptr);
    } else if (grade) {
      auto icone = std::make_unique<views::ImageView>();
      auto* linha = views::AsViewClass<LinhaDoSite>(arrastado_);
      icone->SetImage(linha ? linha->icone() : icone_da_aba_);
      icone->SetImageSize(gfx::Size(18, 18));
      icone->SetSize(gfx::Size(largura, GradeDeFavoritos::kAltura));
      previa_.TrocarFormato(std::move(icone));
    } else {
      auto linha = std::make_unique<LinhaDoSite>(
          favorito->site(), 0, base::RepeatingClosure(),
          base::RepeatingClosure(), base::RepeatingCallback<bool()>());
      linha->SetSize(gfx::Size(width(), kAlturaLinha));
      linha->EmArrasto(true);
      linha->Mostrar(false, false, favorito->icone());
      previa_.TrocarFormato(std::move(linha));
    }
  }

  void CalcularDestino(const gfx::Point& ponto) {
    vizinho_ = nullptr;
    onde_ = Onde::kAntes;
    const bool pasta = views::IsViewClass<CabecalhoDaPasta>(arrastado_);
    if (ponto.x() < -kFolgaDosLados || ponto.x() >= width() + kFolgaDosLados ||
        ponto.y() < 0 || ponto.y() >= height()) {
      return;
    }
    if (!pasta && quadro_ && AreaDe(quadro_).Contains(ponto)) {
      vizinho_ = quadro_;
      onde_ = Onde::kDentro;
      return;
    }
    if (!pasta && !ladrilhos_.empty()) {
      const auto origem = std::ranges::find(ladrilhos_, arrastado_.get());
      for (auto it = ladrilhos_.begin(); it != ladrilhos_.end(); ++it) {
        Ladrilho* item = *it;
        gfx::Rect area = AreaDe(item);
        area.Outset(GradeDeFavoritos::kFolga / 2);
        if (!area.Contains(ponto)) {
          continue;
        }
        if (item != arrastado_) {
          vizinho_ = item;
          const bool fim =
              item == ladrilhos_.back() &&
              ponto.x() > area.CenterPoint().x() + area.width() / 4;
          onde_ = origem < it || fim ? Onde::kDepois : Onde::kAntes;
        }
        return;
      }
      // As células vazias na última fileira também dão acesso ao fim.
      const auto ultima = AreaDe(ladrilhos_.back());
      if (ponto.y() >= ultima.y() && ponto.y() < ultima.bottom() &&
          ponto.x() >= ultima.right() && ponto.x() < width()) {
        if (arrastado_ != ladrilhos_.back()) {
          vizinho_ = ladrilhos_.back();
          onde_ = Onde::kDepois;
        }
        return;
      }
    }
    if (divisor_ &&
        ponto.y() >= AreaDe(divisor_).y() - visual::kEspacoEntreAbas / 2) {
      vizinho_ = divisor_;
      return;
    }
    const bool vem_da_grade = views::IsViewClass<Ladrilho>(arrastado_);
    const int centro =
        vem_da_grade ? ponto.y()
                     : std::clamp(ponto.y() + kAlturaLinha / 2 - pega_.y(), 0,
                                  height() - 1);
    for (views::View* linha : ordem_) {
      const gfx::Rect area = AreaDe(linha);
      // As folgas de cinco pixels também recebem o arrasto.
      if (centro < area.y() - visual::kEspacoEntreAbas / 2 ||
          centro >= area.bottom() + (visual::kEspacoEntreAbas + 1) / 2) {
        continue;
      }
      if (bloco_.contains(linha)) {
        return;
      }
      const bool sobre_pasta = views::IsViewClass<CabecalhoDaPasta>(linha);
      if (sobre_pasta && area.Contains(ponto) &&
          (ponto.x() >= area.right() - 34 || entrar_na_pasta_ == linha) &&
          CabeNoDestino(ids_.at(linha))) {
        vizinho_ = linha;
        onde_ = Onde::kDentro;
        return;
      }
      if (!CabeNoDestino(pais_.at(linha))) {
        return;
      }
      vizinho_ = linha;
      // Quem vem de fora ocupa o lugar do item sob o cartão, empurrando-o
      // para baixo. Na mesma lista a vaga já existe, no ponto de partida.
      const bool mesmo_nivel =
          pais_.contains(arrastado_) && pais_.at(arrastado_) == pais_.at(linha);
      const bool depois = mesmo_nivel ? AreaDe(arrastado_).y() < area.y()
                                      : !externo_ && !vem_da_grade &&
                                            ponto.y() >= area.CenterPoint().y();
      onde_ = depois ? Onde::kDepois : Onde::kAntes;
      return;
    }
  }

  // O último fixado e o divisor também precisam de espaço quando uma aba
  // entra de fora. A margem só muda ao cruzar seções, nunca por quadro.
  void ReservarAltura(int altura) {
    if (altura == altura_reservada_) {
      return;
    }
    altura_reservada_ = altura;
    const int margem =
        std::max(0, altura) + (divisor_ ? 0 : visual::kEspacoEntreAbas);
    SetBorder(margem
                  ? views::CreateEmptyBorder(gfx::Insets::TLBR(0, 0, margem, 0))
                  : nullptr);
    if (auto* rolagem = views::AsViewClass<views::ScrollView>(Rolagem())) {
      const int limite = altura < 0 ? std::max(0, height() + altura)
                                    : std::numeric_limits<int>::max();
      rolagem->ClipHeightTo(0, limite);
    }
    PreferredSizeChanged();
  }

  int ReordenarGrade(bool grade) {
    if (ladrilhos_.empty()) {
      return grade ? GradeDeFavoritos::kAlturaDaPrimeiraFila -
                         SemFavoritos::kAltura
                   : 0;
    }
    const auto* origem = views::AsViewClass<Ladrilho>(arrastado_);
    if (!grade && (!origem || (!vizinho_ && !na_lista_))) {
      for (Ladrilho* item : ladrilhos_) {
        previa_.Deslizar(item, gfx::Vector2d());
      }
      return 0;
    }
    const gfx::Rect primeira = AreaDe(ladrilhos_.front());
    constexpr int colunas = GradeDeFavoritos::kColunas;
    constexpr int passo = GradeDeFavoritos::kAltura + GradeDeFavoritos::kFolga;
    const int largura = primeira.width() + GradeDeFavoritos::kFolga;
    int posicao = 0;
    for (Ladrilho* item : ladrilhos_) {
      if (item == arrastado_) {
        continue;
      }
      if (item == vizinho_ && onde_ == Onde::kAntes) {
        ++posicao;
      }
      gfx::Point destino = primeira.origin();
      destino.Offset(posicao % colunas * largura, posicao / colunas * passo);
      previa_.Deslizar(item, destino - AreaDe(item).origin());
      ++posicao;
      if (item == vizinho_ && onde_ == Onde::kDepois) {
        ++posicao;
      }
    }
    // Ao retirar o último favorito, o quadro vazio continua ocupando
    // quase a mesma altura. Só recolher a fileira inteira se ele foi ocultado.
    if (posicao == 0) {
      const int restante = espacos::MostrarQuadroDeFavoritos(Perfil())
                               ? SemFavoritos::kAltura
                               : -visual::kEspacoEntreAbas;
      return restante - GradeDeFavoritos::kAlturaDaPrimeiraFila;
    }
    const int antigas =
        (static_cast<int>(ladrilhos_.size()) + colunas - 1) / colunas;
    return ((posicao + colunas - 1) / colunas - antigas) * passo;
  }

  void AbrirEspaco() {
    if (!vizinho_ && !na_lista_) {
      previa_.Repor();
      ReservarAltura(0);
      return;
    }
    const bool grade = views::IsViewClass<Ladrilho>(vizinho_) ||
                       (quadro_ && vizinho_ == quadro_);
    const bool dentro = !grade && onde_ == Onde::kDentro;
    int dy = ReordenarGrade(grade);
    size_t antes = ordem_.size();
    if (!grade && !na_lista_ && vizinho_ != divisor_) {
      antes = std::ranges::find(ordem_, vizinho_.get()) - ordem_.begin();
      if (dentro) {
        // A pasta fica sob o ponteiro. O cartão se encaixa logo abaixo
        // dela até soltar, inclusive se a pasta ainda estiver fechada.
        ++antes;
      } else if (onde_ == Onde::kDepois) {
        antes = AposSubarvore(antes);
      }
    }
    const int altura =
        std::max(1, static_cast<int>(bloco_.size())) * kPassoDaLinha;
    for (size_t i = 0; i <= ordem_.size(); ++i) {
      if (i == antes && !na_lista_ && !grade) {
        dy += altura;
      }
      if (i == ordem_.size()) {
        break;
      }
      views::View* linha = ordem_[i];
      if (bloco_.contains(linha)) {
        if (!dentro || i >= antes) {
          dy -= kPassoDaLinha;
        }
      } else {
        previa_.Deslizar(linha, gfx::Vector2d(0, dy));
      }
    }
    if (divisor_) {
      previa_.Deslizar(divisor_, gfx::Vector2d(0, dy));
    }
    ReservarAltura(dy);
  }

  int PassoDeRolagem() {
    auto* rolagem = views::AsViewClass<views::ScrollView>(Rolagem());
    if (!rolagem || na_lista_ || !rolagem->bounds().Contains(ponteiro_)) {
      return 0;
    }
    constexpr int borda = 22;
    const int acima = ponteiro_.y() - rolagem->y();
    const int abaixo = rolagem->bounds().bottom() - ponteiro_.y();
    const gfx::Rect visivel = rolagem->GetVisibleRect();
    if (acima < borda && visivel.y() > 0) {
      return -std::min(visivel.y(), (borda - acima) / 3 + 1);
    }
    if (abaixo < borda &&
        visivel.bottom() < height() - std::max(0, altura_reservada_)) {
      return std::min(height() - visivel.bottom(), (borda - abaixo) / 3 + 1);
    }
    return 0;
  }

  void RolarNoArrasto() {
    const int passo = PassoDeRolagem();
    if (!passo) {
      rolar_.Stop();
      return;
    }
    auto* rolagem = static_cast<views::ScrollView*>(Rolagem());
    rolagem->ScrollByOffset(gfx::PointF(0, passo));
    AtualizarNoPonteiro();
  }

  void AtualizarArrasto(gfx::Point ponto) {
    gfx::Point local = NaLateral(ponto);
    auto* rolagem = Rolagem();
    // A pasta só cabe nos fixados. Ao passar pelas abas, mantenha tanto o
    // destino quanto o cartão no fim da área. A borda ainda permite rolar.
    if (views::IsViewClass<CabecalhoDaPasta>(arrastado_) && rolagem &&
        rolagem->height() > 0 && lateral_->parent() &&
        local.y() >= rolagem->bounds().bottom() &&
        local.y() + lateral_->y() < lateral_->parent()->height()) {
      const int fim = rolagem->bounds().bottom() - 1;
      ponto.Offset(0, fim - local.y());
      local.set_y(fim);
    }
    views::View* anterior = vizinho_;
    const Onde onde_antes = onde_;
    const bool estava_na_lista = na_lista_;
    const int altura_antes = altura_reservada_;
    const bool mudou_vaga = !externo_ && CalcularDestinoNaLista(local, rolagem);
    vizinho_ = nullptr;
    onde_ = Onde::kAntes;
    if (!na_lista_ && rolagem && local.y() >= rolagem->y() &&
        local.y() < rolagem->bounds().bottom()) {
      CalcularDestino(ponto);
    }
    if (anterior != vizinho_ || onde_antes != onde_ ||
        estava_na_lista != na_lista_) {
      AbrirEspaco();
      SchedulePaint();
    }
    if (!externo_ && (mudou_vaga || altura_antes != altura_reservada_)) {
      AcomodarAbas();
    }
    if (estava_na_lista && !na_lista_) {
      abas_da_lista_.clear();
    }
    ponteiro_ = local;
    const bool rolar = PassoDeRolagem() != 0;
    if (rolar && !rolar_.IsRunning()) {
      rolar_.Start(FROM_HERE, base::Milliseconds(16), this,
                   &AreaDeFixos::RolarNoArrasto);
    }
    AtualizarEsperaDaPasta(ponto, rolar);
    AtualizarCartao(local, rolagem);
  }

  // Parar no meio da pasta permite entrar sem acertar a seta. Atravessar
  // rapidamente uma fileira de pastas apenas troca a ordem.
  void AtualizarEsperaDaPasta(gfx::Point ponto, bool rolando) {
    const bool centro =
        !rolando && views::IsViewClass<CabecalhoDaPasta>(vizinho_) &&
        std::abs(ponto.y() - AreaDe(vizinho_).CenterPoint().y()) <= 9;
    if (!centro || pasta_sob_mouse_ != vizinho_ ||
        (espera_pasta_.IsRunning() &&
         (ponteiro_ - inicio_da_espera_).Length() > 5)) {
      espera_pasta_.Stop();
      pasta_sob_mouse_ = nullptr;
      entrar_na_pasta_ = nullptr;
    }
    if (centro && !pasta_sob_mouse_ && onde_ != Onde::kDentro) {
      pasta_sob_mouse_ = vizinho_;
      inicio_da_espera_ = ponteiro_;
      espera_pasta_.Start(FROM_HERE, base::Milliseconds(450), this,
                          &AreaDeFixos::EntrarNaPasta);
    }
  }

  void AtualizarCartao(gfx::Point local, const views::View* rolagem) {
    const bool favorito = views::IsViewClass<Ladrilho>(arrastado_);
    const bool grade = views::IsViewClass<Ladrilho>(vizinho_) ||
                       (quadro_ && vizinho_ == quadro_) ||
                       (favorito && !vizinho_ && !na_lista_);
    const int largura = GradeDeFavoritos::LarguraDaCelula(width());
    AjustarFormato(grade, largura);
    gfx::Point origem = local - pega_;
    if (grade) {
      if (!favorito) {
        origem =
            local - gfx::Vector2d(largura / 2, GradeDeFavoritos::kAltura / 2);
      }
      const int esquerda = NaLateral(gfx::Point()).x();
      origem.set_x(std::clamp(origem.x(), esquerda,
                              esquerda + std::max(0, width() - largura)));
    } else {
      origem.set_x(NaLateral(gfx::Point()).x());
      if (favorito) {
        origem.set_y(local.y() - kAlturaLinha / 2);
      }
    }
    const bool dentro =
        vizinho_ && vizinho_ != quadro_ && onde_ == Onde::kDentro;
    if (dentro) {
      origem = NaLateral(AreaDe(vizinho_).origin());
      origem.Offset(6, kPassoDaLinha);
    }
    const int altura = grade ? GradeDeFavoritos::kAltura : kAlturaLinha;
    const bool no_fim = na_lista_ && (!aba_de_destino_.Get() || depois_da_aba_);
    EstenderLista(no_fim ? origem.y() + altura : 0);
    origem.set_y(
        std::clamp(origem.y(), 0, std::max(0, lateral_->height() - altura)));
    int altura_maxima = 0;
    if (views::IsViewClass<CabecalhoDaPasta>(arrastado_) && divisor_ &&
        rolagem) {
      // O último filho visível termina no lugar da última linha da lista.
      // Uma pasta maior que a janela mantém o título sob o ponteiro.
      const int topo = rolagem->y();
      const int fim =
          std::min(rolagem->bounds().bottom(),
                   NaLateral(AreaDe(divisor_).origin()).y() +
                       altura_reservada_ - visual::kEspacoEntreAbas);
      const int bloco = static_cast<int>(bloco_.size()) * kPassoDaLinha -
                        visual::kEspacoEntreAbas;
      const int espaco = bloco <= fim - topo ? bloco : kAlturaLinha;
      origem.set_y(std::clamp(origem.y(), topo, std::max(topo, fim - espaco)));
      altura_maxima = std::max(1, fim - origem.y());
    }
    previa_.Acompanhar(origem, dentro, altura_maxima);
  }

  void EntrarNaPasta() {
    entrar_na_pasta_ = pasta_sob_mouse_;
    AtualizarNoPonteiro();
  }

  void AtualizarNoPonteiro() {
    gfx::Point ponto = ponteiro_;
    views::View::ConvertPointToTarget(lateral_.get(), this, &ponto);
    AtualizarArrasto(ponto);
  }

  void GuardarPosicoes() {
    if (!movimento::Permitido()) {
      return;
    }
    for (const auto& [linha, id] : ids_) {
      gfx::Point origem;
      if (bloco_.contains(linha)) {
        origem = previa_.origem() +
                 (AreaDe(linha).origin() - AreaDe(arrastado_).origin());
      } else {
        views::View::ConvertPointToTarget(linha, lateral_.get(), &origem);
      }
      posicoes_[id] = origem;
    }
  }

  void EncaixarDepoisDeSoltar() {
    if (posicoes_.empty() || !GetWidget()) {
      posicoes_.clear();
      return;
    }
    GetWidget()->LayoutRootViewIfNecessary();
    for (const auto& [linha, id] : ids_) {
      if (auto it = posicoes_.find(id); it != posicoes_.end()) {
        previa_.Encaixar(linha, it->second - NaLateral(AreaDe(linha).origin()));
      }
    }
    posicoes_.clear();
  }

  void Soltar() {
    if (!vizinho_ || !ids_.count(arrastado_)) {
      return;
    }
    const std::string id = ids_[arrastado_];
    if (vizinho_ == quadro_) {
      MoverParaQuadroVazio(Perfil(), id);
      return;
    }
    if (vizinho_ == divisor_) {
      MoverParaPasta(Perfil(), id, std::string());
      return;
    }
    if (!ids_.count(vizinho_)) {
      return;
    }
    const std::string outro = ids_[vizinho_];
    if (onde_ == Onde::kDentro) {
      if (MoverParaPasta(Perfil(), id, outro, PosicaoNaPasta::kInicio)) {
        DefinirPastaAberta(outro, true);
      }
    } else {
      Posicionar(Perfil(), id, outro, onde_ == Onde::kDepois);
    }
  }

  // A aba continua anexada ao TabDragController. Ao cruzar a divisória,
  // levantamos a imagem da mesma aba, mantendo a pega original do mouse.
  void ArrastoDeAba(const gfx::Point& ponto_na_tela,
                    const DragSessionData& dados) {
    if (!externo_) {
      views::View* origem = dados.source_view_drag_data()->attached_view;
      if (!origem) {
        return;
      }
      externo_ = true;
      content::WebContents* aba = dados.source_dragged_contents();
      icone_da_aba_ = IconeDe(Site{.url = EnderecoDaAba(aba)}, aba);
      ReservarNaLista(origem, Reserva::kRetirar);
      const auto& fracao = dados.mouse_offset_to_size_ratios;
      IniciarPrevia(origem,
                    gfx::Vector2d(std::lround(fracao.x() * origem->width()),
                                  std::lround(fracao.y() * origem->height())));
    }
    gfx::Point ponto = ponto_na_tela;
    views::View::ConvertPointFromScreen(this, &ponto);
    AtualizarArrasto(ponto);
  }

  void FimDoArrastoDeAba() {
    if (externo_) {
      CancelarArrasto();
    }
  }

  bool PodeSoltarAba() const { return externo_ && vizinho_; }

  // A aba (da lista desta janela) solta aqui vira um site fixado, ligado a
  // ela: sai da lista e aparece no lugar onde caiu.
  void SoltarAba(content::WebContents* aba) {
    views::View* lugar = vizinho_;
    const Onde onde = onde_;
    if (!lugar || !aba || SiteDaAba(aba)) {
      FimDoArrastoDeAba();
      return;
    }
    Profile* perfil = Perfil();
    const std::string espaco = EspacoAtual();
    const GURL url = EnderecoDaAba(aba);
    const std::string titulo = TituloParaFixar(aba);
    std::string id;
    if (lugar == quadro_) {
      id = Favoritar(perfil, espaco, url, titulo);
    } else if (lugar == divisor_) {
      id = Fixar(perfil, espaco, url, titulo, std::string());
    } else if (auto it = ids_.find(lugar); it != ids_.end()) {
      const std::string outro = it->second;
      if (views::IsViewClass<Ladrilho>(lugar)) {
        id = Favoritar(perfil, espaco, url, titulo);
        Posicionar(perfil, id, outro, onde == Onde::kDepois);
      } else if (onde == Onde::kDentro) {
        id = Fixar(perfil, espaco, url, titulo, outro, PosicaoNaPasta::kInicio);
        DefinirPastaAberta(outro, true);
      } else {
        id = FixarPerto(perfil, espaco, url, titulo, outro,
                        onde == Onde::kDepois);
      }
    }
    if (!id.empty() && movimento::Permitido()) {
      GuardarPosicoes();
      posicoes_[id] = previa_.origem();
    }
    FimDoArrastoDeAba();
    if (id.empty()) {
      return;
    }
    Ligar(aba, id);
    InvalidarLista();
    ReconstruirDepois();
  }

  views::View* Rolagem() {
    views::View* rolagem = parent();
    while (rolagem && rolagem->GetID() != visual::kIdAreaDeFixos) {
      rolagem = rolagem->parent();
    }
    return rolagem;
  }

  bool ReservarNaLista(views::View* linha, Reserva reserva) {
    auto* antiga = linha_reservada_.view();
    if (antiga == linha && (!linha || ReservaNaLista(linha) == reserva)) {
      return false;
    }
    if (antiga) {
      antiga->ClearProperty(kReservaNaLista);
      antiga->InvalidateLayout();
    }
    linha_reservada_.SetView(linha);
    if (linha) {
      linha->SetProperty(kReservaNaLista, reserva);
      linha->InvalidateLayout();
    }
    return true;
  }

  // Guardar a geometria uma vez ao entrar na lista. As abas podem animar
  // ou até fechar sem mudar o destino sob um ponteiro parado.
  struct AbaNaLista {
    tabs::TabHandle aba;
    std::unique_ptr<views::ViewTracker> linha;
    gfx::Rect area;
    int topo;
  };
  std::vector<AbaNaLista> abas_da_lista_;

  // Ao cruzar o divisor, a própria rolagem das abas muda de lugar. Deslizar
  // a rolagem inteira evita cortar a primeira aba na volta. Dentro dela só
  // as linhas que trocaram de lugar com a vaga precisam de compensação.
  void AcomodarAbas() {
    if (!GetWidget()) {
      return;
    }
    auto* lista = lateral_->unpinned_tabs_scroll_view();
    const int topo = lista->y();
    GetWidget()->LayoutRootViewIfNecessary();
    const int dy = topo - lista->y();
    if (dy) {
      // Ao subir, o divisor ainda está no fim dos fixados. Ao descer, a
      // última aba ainda está no fim da lista. Preserve a borda até lá.
      views::View* conteudo = dy > 0 ? this : lista->contents();
      previa_.Encaixar(lista, gfx::Vector2d(0, dy),
                       conteudo ? conteudo->parent() : nullptr);
    }
    views::View* anterior = nullptr;
    for (auto& aba : abas_da_lista_) {
      auto* linha = aba.linha->view();
      // Os painéis de uma divisão se movem juntos.
      if (!linha || linha == anterior || !linha->parent()) {
        continue;
      }
      anterior = linha;
      const int topo_anterior = std::exchange(aba.topo, linha->y());
      previa_.Encaixar(linha, gfx::Vector2d(0, topo_anterior - aba.topo));
    }
  }

  void AbasDaLista(views::View* raiz) {
    if (auto* tab = views::AsViewClass<TabView>(raiz)) {
      const tabs::TabInterface* aba = tab->GetTabInterface();
      if (aba && aba->GetGroup() == model_->GetFocusedGroup() &&
          tab->IsDrawn() && tab->height() > 0 &&
          !SiteDaAba(aba->GetContents())) {
        views::View* linha = aba->IsSplit() ? tab->parent() : tab;
        // Ignore o deslize da linha e o da lista ao reentrar no meio da
        // animação. Ambos continuam se movendo sob um ponteiro parado.
        auto* lista = lateral_->unpinned_tabs_scroll_view();
        gfx::Point origem = linha->origin();
        views::View::ConvertPointToTarget(linha->parent(), lista, &origem);
        origem += lista->origin().OffsetFromOrigin();
        gfx::Rect area = linha == tab ? tab->GetLocalBounds() : tab->bounds();
        area.Offset(origem.OffsetFromOrigin());
        abas_da_lista_.push_back(
            {const_cast<tabs::TabInterface*>(aba)->GetHandle(),
             std::make_unique<views::ViewTracker>(linha), area, linha->y()});
      }
      return;
    }
    for (views::View* filho : raiz->children()) {
      AbasDaLista(filho);
    }
  }

  // A lista termina antes de "Nova aba". O espaço livre da lateral também
  // aceita o site no fim, como no arraste de uma aba comum. Só estender a
  // lista enquanto o cartão precisar de espaço para não ser recortado.
  void EstenderLista(int altura) {
    if (AlturaMinimaNoArrasto(lateral_) == altura) {
      return;
    }
    lateral_->SetProperty(kAlturaMinimaNoArrasto, altura);
    lateral_->InvalidateLayout();
    if (altura > lateral_->height() && GetWidget()) {
      GetWidget()->LayoutRootViewIfNecessary();
    }
  }

  bool CalcularDestinoNaLista(const gfx::Point& ponto,
                              const views::View* rolagem) {
    if (!rolagem || views::IsViewClass<CabecalhoDaPasta>(arrastado_) ||
        ponto.y() < rolagem->bounds().bottom() || !lateral_->parent() ||
        ponto.y() + lateral_->y() >= lateral_->parent()->height() ||
        ponto.x() < -kFolgaDosLados ||
        ponto.x() > lateral_->width() + kFolgaDosLados) {
      if (na_lista_) {
        aba_de_destino_ = tabs::TabHandle();
        na_lista_ = false;
        return ReservarNaLista(nullptr, Reserva::kNenhuma);
      }
      return false;
    }
    if (!na_lista_) {
      na_lista_ = true;
      AbasDaLista(lateral_->unpinned_tabs_scroll_view());
      std::ranges::stable_sort(
          abas_da_lista_, [](const auto& a, const auto& b) {
            return a.area.y() != b.area.y() ? a.area.y() < b.area.y()
                                            : a.area.x() < b.area.x();
          });
    }
    // A linha que sai dos fixados libera uma vaga acima da lista.
    const int ajuste =
        views::IsViewClass<Ladrilho>(arrastado_) ? 0 : kPassoDaLinha;
    const AbaNaLista* alvo = nullptr;
    for (const auto& aba : abas_da_lista_) {
      if (!aba.aba.Get() || !aba.linha->view()) {
        continue;
      }
      alvo = &aba;
      depois_da_aba_ = ponto.y() >= aba.area.bottom() - ajuste +
                                        visual::kEspacoEntreAbas / 2;
      if (!depois_da_aba_) {
        break;
      }
    }
    if (alvo) {
      aba_de_destino_ = alvo->aba;
      const auto reserva = depois_da_aba_ ? Reserva::kDepois : Reserva::kAntes;
      return ReservarNaLista(alvo->linha->view(), reserva);
    }
    aba_de_destino_ = tabs::TabHandle();
    return ReservarNaLista(nullptr, Reserva::kNenhuma);
  }

  // Tira dos fixados e deixa como aba comum no lugar da linha. Sem aba aberta,
  // abre uma de fundo: arrastar não troca a página que está à vista.
  void SoltarNaLista() {
    auto it = ids_.find(arrastado_);
    if (it == ids_.end()) {
      return;
    }
    const std::string id = it->second;
    Profile* perfil = Perfil();
    if (!AbaDoSite(id)) {
      std::optional<Site> site = SitePorId(perfil, id);
      if (!site) {
        return;
      }
      AbrirSite(*site, /*ativar=*/false);
    }
    content::WebContents* aba = AbaDoSite(id);
    if (!aba) {
      return;
    }
    Desligar(aba);
    Remover(perfil, id);
    const std::optional<tab_groups::TabGroupId> grupo =
        model_->GetFocusedGroup();
    const int de = model_->GetIndexOfWebContents(aba);
    if (!grupo || de == TabStripModel::kNoTab ||
        model_->GetTabGroupForTab(de) != grupo) {
      return;
    }
    int para;
    if (tabs::TabInterface* destino = aba_de_destino_.Get();
        destino && destino->GetContents() != aba &&
        destino->GetGroup() == grupo) {
      const int referencia = model_->GetIndexOfTab(destino);
      para = referencia + (depois_da_aba_ ? 1 : 0) - (de < referencia ? 1 : 0);
    } else {
      // Lista vazia: o fim do grupo (as outras do grupo estão ligadas a sites).
      para = static_cast<int>(
                 model_->group_model()->GetTabGroup(*grupo)->ListTabs().end()) -
             1;
    }
    if (para != de) {
      model_->MoveWebContentsAt(de, para, /*select_after_move=*/false, grupo);
    }
  }

  void CancelarArrasto() {
    if (arrastando_ || externo_) {
      if (arrastando_) {
        esc_.Desligar();
        arrastado_->AoPerderCaptura(base::OnceClosure());
      }
      const gfx::Point origem = previa_.origem();
      for (const auto& [linha, id] : ids_) {
        static_cast<BotaoArrastavel*>(linha)->EmArrasto(false);
      }
      ReservarAltura(0);
      EstenderLista(0);
      previa_.Devolver();
      previa_.Repor();
      if (arrastando_ && posicoes_.empty()) {
        const gfx::Vector2d delta =
            origem - NaLateral(AreaDe(arrastado_).origin());
        for (views::View* linha : bloco_) {
          previa_.Encaixar(linha, delta);
        }
      }
      SchedulePaint();
    }
    espera_pasta_.Stop();
    rolar_.Stop();
    pasta_sob_mouse_ = nullptr;
    entrar_na_pasta_ = nullptr;
    destinos_.clear();
    bloco_.clear();
    ReservarNaLista(nullptr, Reserva::kNenhuma);
    if (na_lista_ && ignorar_ate_soltar_) {
      // Esc devolve a vaga junto com o cartão, sem alterar o modelo.
      AcomodarAbas();
    }
    abas_da_lista_.clear();
    na_lista_ = false;
    aba_de_destino_ = tabs::TabHandle();
    arrastado_ = nullptr;
    vizinho_ = nullptr;
    arrastando_ = false;
    externo_ = false;
    icone_da_aba_ = ui::ImageModel();
  }

  base::WeakPtrFactory<AreaDeFixos> weak_factory_{this};
};

BEGIN_METADATA(AreaDeFixos)
END_METADATA

}  // namespace

Reserva ReservaNaLista(const views::View* linha) {
  return linha->GetProperty(kReservaNaLista);
}

int AlturaMinimaNoArrasto(const views::View* lateral) {
  return lateral->GetProperty(kAlturaMinimaNoArrasto);
}

TabDragTarget* AlvoDosFixos(BrowserWindowInterface* browser,
                            const gfx::Point& ponto_na_tela) {
  auto it = Areas().find(browser);
  return it == Areas().end() ? nullptr : it->second->AlvoEm(ponto_na_tela);
}

void AdicionarArea(TabStripView* tab_strip_view,
                   BrowserWindowInterface* browser) {
  // "Fixar no espaço" no menu da aba (containers_ui não enxerga daqui).
  static bool ponte_ligada = false;
  if (!ponte_ligada) {
    ponte_ligada = true;
    containers::DefinirFixarAba(base::BindRepeating(
        [](TabStripModel* tab_strip, int index, const std::string& destino) {
          for (const auto& [janela, area] : Areas()) {
            if (janela->GetTabStripModel() == tab_strip) {
              area->FixarAba(index, destino);
              return;
            }
          }
        }));
  }
  static bool ponte_dos_favoritos = false;
  if (!ponte_dos_favoritos) {
    ponte_dos_favoritos = true;
    DefinirAlternarFavorito(base::BindRepeating([](content::WebContents* aba) {
      for (const auto& [janela, area] : Areas()) {
        if (area->TemAba(aba)) {
          return area->AlternarFavoritoDaAba(aba);
        }
      }
      return false;
    }));
  }
  // A janela anônima não tem fixados nem favoritos do espaço: as abas
  // fixadas são as do Chromium.
  if (browser->GetProfile()->IsOffTheRecord()) {
    return;
  }
  for (views::View* filho : tab_strip_view->children()) {
    if (filho->GetID() == visual::kIdAreaDeFixos) {
      return;
    }
  }
  // Numa rolagem só dela: com muitos fixados ou favoritos, a área ocupava a
  // lateral inteira e a lista de abas sumia (o layout dá a ela no máximo
  // uma parte da altura: tab_strip_view_layout.cc).
  auto rolagem = std::make_unique<views::ScrollView>();
  rolagem->SetID(visual::kIdAreaDeFixos);
  rolagem->SetBackgroundColor(std::nullopt);
  rolagem->SetDrawOverflowIndicator(false);
  rolagem->SetHorizontalScrollBarMode(
      views::ScrollView::ScrollBarMode::kDisabled);
  rolagem->SetVerticalScrollBarMode(
      views::ScrollView::ScrollBarMode::kHiddenButEnabled);
  rolagem->ClipHeightTo(0, std::numeric_limits<int>::max());
  rolagem->SetContents(std::make_unique<AreaDeFixos>(browser, tab_strip_view));
  tab_strip_view->AddChildView(std::move(rolagem));
}

}  // namespace navegador::fixos
