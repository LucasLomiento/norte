#include "navegador/browser/ui/espacos.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/auto_reset.h"
#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "cc/paint/paint_flags.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/navigation_controller.h"
#include "chrome/browser/lifetime/browser_shutdown.h"
#include "chrome/browser/sessions/session_restore.h"
#include "chrome/browser/sessions/session_service.h"
#include "chrome/browser/sessions/session_service_factory.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tab_ui_helper.h"
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/browser/ui/tabs/vertical_tab_strip_state_controller.h"
#include "chrome/browser/ui/views/tabs/common/tab_view.h"
#include "chrome/browser/performance_manager/policies/discard_eligibility_policy.h"
#include "chrome/browser/resource_coordinator/tab_lifecycle_unit_external.h"
#include "chrome/browser/resource_coordinator/lifecycle_unit_state.mojom.h"
#include "components/performance_manager/public/graph/page_node.h"
#include "components/performance_manager/public/performance_manager.h"
#include "chrome/browser/ui/views/tabs/common/tab_strip_view.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_controller.h"
#include "chrome/common/webui_url_constants.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/prefs/pref_service.h"
#include "components/sessions/content/session_tab_helper.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/tab_groups/tab_group_color.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/split_tab_data.h"
#include "components/tabs/public/tab_group.h"
#include "components/tabs/public/tab_interface.h"
#include "navegador/browser/containers/claude.h"
#include "navegador/browser/containers/containers.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/containers/fixos.h"
#include "navegador/browser/divisao/divisao.h"
#include "navegador/browser/ui/abas/abas.h"
#include "navegador/browser/ui/apagador.h"
#include "navegador/browser/ui/atalhos.h"
#include "navegador/browser/ui/barra.h"
#include "navegador/browser/ui/claude.h"
#include "navegador/browser/ui/configuracoes.h"
#include "navegador/browser/ui/containers/containers_ui.h"
#include "navegador/browser/ui/cores.h"
#include "navegador/browser/ui/desfazer.h"
#include "navegador/browser/ui/atualizador.h"
#include "navegador/browser/ui/downloads/botao.h"
#include "navegador/browser/ui/grupos_salvos.h"
#include "navegador/browser/ui/letreiro.h"
#include "navegador/browser/ui/links.h"
#include "navegador/browser/ui/movimento.h"
#include "navegador/browser/ui/painel_da_memoria.h"
#include "navegador/browser/ui/paleta.h"
#include "navegador/browser/ui/previa.h"
#include "navegador/browser/ui/recentes.h"
#include "navegador/browser/ui/tocando.h"
#include "navegador/browser/ui/visual.h"
#include "navegador/browser/ui/containers/espaco.h"
#include "ui/aura/window.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/page_transition_types.h"
#include "ui/base/window_open_disposition.h"
#include "ui/color/color_provider.h"
#include "ui/events/event.h"
#include "ui/events/event_handler.h"
#include "ui/events/event_target.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/vector2d_f.h"
#include "ui/menus/simple_menu_model.h"
#include "components/vector_icons/vector_icons.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/color/color_id.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/compositor/layer.h"
#include "ui/compositor/layer_animation_element.h"
#include "ui/compositor/layer_animator.h"
#include "ui/compositor/layer_solid_color.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/border.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/layout/fill_layout.h"
#include "ui/views/view_tracker.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/view.h"
#include "ui/gfx/range/range.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_observer.h"
#include "ui/views/window/non_client_view.h"
#include "url/gurl.h"

namespace navegador::espacos {

namespace {

// Medidas do seletor de espaços (como o do Dia).
constexpr int kAlturaFaixa = 38;
constexpr int kLarguraMaximaTitulo = 160;
constexpr int kEspacoEntreBolinhas = 0;
constexpr int kBolinha = 14;  // área clicável de cada bolinha
constexpr float kRaioBolinha = 2.5f;
constexpr float kRaioBolinhaPequena = 1.5f;
constexpr float kRaioBolinhaAtual = 4.0f;
constexpr base::TimeDelta kTrocaDeEspaco = base::Milliseconds(170);
constexpr base::TimeDelta kTrocaSeguida = base::Milliseconds(110);
// Como o Zen: entre duas trocas pela rodinha, pelo menos isto.
constexpr base::TimeDelta kIntervaloRodinha = base::Milliseconds(200);
// Quanto um grupo novo sem nome espera pelo nome antes de ir pro espaço
// atual (FaixaDeEspacos::LigarGruposNovos).
constexpr base::TimeDelta kEsperaPeloNome = base::Seconds(1);
// Quantas vezes (uma por segundo) a limpeza dos temporários espera a sessão
// voltar e os grupos salvos carregarem (LimparTemporarios).
constexpr int kTentativas = 30;

// Cor da paleta dos containers -> cor de grupo do Chromium.
tab_groups::TabGroupColorId CorDoGrupo(std::string_view cor_escolhida) {
  // Cor livre ("#RRGGBB"): a do grupo é a da paleta mais perto; a janela e
  // as bolinhas usam a cor exata.
  const std::string nome = containers::NomeMaisProximo(cor_escolhida);
  const std::string_view cor = nome;
  if (cor == "roxo") {
    return tab_groups::TabGroupColorId::kPurple;
  }
  if (cor == "verde") {
    return tab_groups::TabGroupColorId::kGreen;
  }
  if (cor == "laranja") {
    return tab_groups::TabGroupColorId::kOrange;
  }
  if (cor == "rosa") {
    return tab_groups::TabGroupColorId::kPink;
  }
  if (cor == "turquesa") {
    return tab_groups::TabGroupColorId::kCyan;
  }
  if (cor == "amarelo") {
    return tab_groups::TabGroupColorId::kYellow;
  }
  if (cor == "vermelho") {
    return tab_groups::TabGroupColorId::kRed;
  }
  if (cor == "cinza") {
    return tab_groups::TabGroupColorId::kGrey;
  }
  return tab_groups::TabGroupColorId::kBlue;
}

std::string CorDaPaleta(tab_groups::TabGroupColorId cor) {
  switch (cor) {
    case tab_groups::TabGroupColorId::kPurple:
      return "roxo";
    case tab_groups::TabGroupColorId::kGreen:
      return "verde";
    case tab_groups::TabGroupColorId::kOrange:
      return "laranja";
    case tab_groups::TabGroupColorId::kPink:
      return "rosa";
    case tab_groups::TabGroupColorId::kCyan:
      return "turquesa";
    case tab_groups::TabGroupColorId::kYellow:
      return "amarelo";
    case tab_groups::TabGroupColorId::kRed:
      return "vermelho";
    case tab_groups::TabGroupColorId::kGrey:
      return "cinza";
    default:
      return "azul";
  }
}

// Nome mostrado: o emoji (se tiver) e o nome.
std::u16string Titulo(const Espaco& espaco) {
  std::u16string nome = base::UTF8ToUTF16(espaco.nome);
  if (espaco.icone.empty()) {
    return nome;
  }
  return base::UTF8ToUTF16(espaco.icone) + u" " + nome;
}

class FaixaDeEspacos;

std::map<BrowserWindowInterface*, FaixaDeEspacos*>& Faixas() {
  static base::NoDestructor<std::map<BrowserWindowInterface*, FaixaDeEspacos*>>
      faixas;
  return *faixas;
}

// Uma bolinha: um espaço. Clicar leva pro espaço. É um botão com o nome do
// espaço (leitor de tela e teclado). Com o ponteiro em cima, cresce um pouco.
class Bolinha : public views::Button {
  METADATA_HEADER(Bolinha, views::Button)

 public:
  Bolinha(const Espaco& espaco, bool atual, base::RepeatingClosure ao_clicar)
      : views::Button(std::move(ao_clicar)),
        id_(espaco.id),
        cor_(espaco.cor),
        atual_(atual),
        raio_inicial_(atual ? kRaioBolinhaAtual : kRaioBolinha),
        raio_final_(raio_inicial_) {
    SetTooltipText(Titulo(espaco));
    AtualizarNome();
    SetPreferredSize(gfx::Size(kBolinha, kBolinha));
    tamanho_.SetSlideDuration(base::Milliseconds(120));
  }

  bool Representa(const Espaco& espaco) const {
    return id_ == espaco.id && cor_ == espaco.cor &&
           GetTooltipText() == Titulo(espaco);
  }

  void DefinirAtual(bool atual) {
    if (atual_ == atual) {
      return;
    }
    atual_ = atual;
    AtualizarNome();
    AtualizarRaio();
  }

  // views::Button:
  void StateChanged(ButtonState old_state) override {
    views::Button::StateChanged(old_state);
    AtualizarRaio();
  }

  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    SchedulePaint();
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    // Cor cheia em todas (com alfa, a cor do espaço ficava suja na lateral
    // escura); a do espaço atual é maior. A moldura é o fundo da lateral.
    containers::PintarBolinha(
        canvas, gfx::PointF(width() / 2.0f, height() / 2.0f), Raio(),
        containers::Cor(cor_),
        GetColorProvider()->GetColor(ui::kColorFrameActive));
  }

  bool atual() const { return atual_; }

  // Na ponta da fila quando há mais espaços além dela (os que não cabem no
  // pé da lateral): menor, como os pontinhos de página de um carrossel.
  void SetPequena(bool pequena) {
    if (pequena_ != pequena) {
      pequena_ = pequena;
      AtualizarRaio();
    }
  }

 private:
  float Raio() const {
    return gfx::Tween::FloatValueBetween(tamanho_.GetCurrentValue(),
                                         raio_inicial_, raio_final_);
  }

  // Seleção, ponteiro e mudança na ponta da fila podem se sobrepor.
  // Cada mudança parte do tamanho que já está na tela.
  void AtualizarRaio() {
    const bool hover =
        GetState() == STATE_HOVERED || GetState() == STATE_PRESSED;
    const float raio = atual_     ? kRaioBolinhaAtual
                       : pequena_ ? kRaioBolinhaPequena
                                  : kRaioBolinha;
    const float destino = raio + (hover ? 1.0f : 0.0f);
    if (raio_final_ == destino) {
      return;
    }
    raio_inicial_ = Raio();
    raio_final_ = destino;
    if (!IsDrawn() || GetVisibleBounds().IsEmpty() || !movimento::Permitido()) {
      tamanho_.Reset(1);
      SchedulePaint();
      return;
    }
    tamanho_.Reset();
    tamanho_.Show();
  }

  void AtualizarNome() {
    const std::u16string nome = GetTooltipText();
    GetViewAccessibility().SetName(atual_ ? nome + u" (espaço atual)" : nome);
  }

  const std::string id_;
  const std::string cor_;
  bool atual_;
  bool pequena_ = false;
  float raio_inicial_;
  float raio_final_;
  gfx::SlideAnimation tamanho_{this};
};

BEGIN_METADATA(Bolinha)
END_METADATA

// Nome do espaço no cabeçalho da lateral; clicar abre a lista de espaços,
// como o seletor de perfis do Dia ("Work ⌄": ✓ no atual, bolinha da cor nos
// outros, "Edit Profiles…").
class TituloDoEspaco : public views::Button,
                       public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(TituloDoEspaco, views::Button)

 public:
  explicit TituloDoEspaco(BrowserWindowInterface* browser)
      : views::Button(base::BindRepeating(&TituloDoEspaco::AbrirMenu,
                                          base::Unretained(this))),
        browser_(browser) {
    SetLayoutManager(std::make_unique<views::FillLayout>());
    rotulo_ = AddChildView(std::make_unique<views::Label>());
    // O realce do botão compõe o título sobre uma camada translúcida.
    rotulo_->SetSubpixelRenderingEnabled(false);
    rotulo_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    rotulo_->SetElideBehavior(gfx::ELIDE_TAIL);
    // Texto na coluna dos títulos das abas (posição no cabeçalho da lateral).
    rotulo_->SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(0, 8)));
    // Nome do espaço na Bricolage Grotesque (a fonte de títulos do desenho,
    // como o nome do servidor no Resenha); sem ela, a da interface.
    rotulo_->SetFontList(gfx::FontList(
        {"Bricolage Grotesque", gfx::FontList().GetPrimaryFont().GetFontName()},
        gfx::Font::NORMAL, 14, gfx::Font::Weight::SEMIBOLD));
    rotulo_->SetCanProcessEventsWithinSubtree(false);
    SetPreferredSize(gfx::Size(0, 32));
    views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::ON);
    views::InkDrop::Get(this)->SetBaseColor(
        kColorTabForegroundActiveFrameActive);
    views::InstallRoundRectHighlightPathGenerator(this, gfx::Insets(), 4);
    SetTooltipText(u"Trocar de espaço");
    // Janela anônima: sem espaços, o cabeçalho só diz o que ela é.
    if (browser->GetProfile()->IsOffTheRecord()) {
      views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
      SetTooltipText(u"Sem espaços nem containers; nada desta janela fica "
                     u"gravado.");
    }
  }

  void Mostrar(const std::u16string& texto) {
    rotulo_->SetText(texto);
    GetViewAccessibility().SetName(
        browser_->GetProfile()->IsOffTheRecord() ? texto : u"Espaço: " + texto);
  }

  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    rotulo_->SetEnabledColor(
        GetColorProvider()->GetColor(kColorTabForegroundActiveFrameActive));
  }

  // ui::SimpleMenuModel::Delegate:
  void ExecuteCommand(int command_id, int event_flags) override {
    if (command_id == kNovo) {
      espacos::NovoEspaco(browser_);
    } else if (command_id == kEditar) {
      configuracoes::Mostrar(browser_, configuracoes::Aba::kEspacos);
    } else if (command_id == kAtalhos) {
      configuracoes::Mostrar(browser_, configuracoes::Aba::kAtalhos);
    } else if (command_id == kConfiguracoes) {
      configuracoes::Mostrar(browser_);
    } else if (command_id == kFecharAbas) {
      espacos::FecharAbasDoEspaco(browser_);
    } else if (const size_t i = command_id - kPrimeiro; i < ids_.size()) {
      espacos::IrPara(browser_, ids_[i]);
    }
  }

 private:
  void AbrirMenu() {
    Profile* perfil = browser_->GetProfile();
    if (perfil->IsOffTheRecord()) {
      return;
    }
    const std::string atual = Ativo(perfil);
    std::string do_grupo;
    std::optional<tab_groups::TabGroupId> grupo =
        browser_->GetTabStripModel()->GetFocusedGroup();
    // Sem grupo focado, o que a janela mostra (o `Ativo` é o da última
    // janela usada: o ✓ ia pro espaço de outra janela).
    if (!grupo) {
      grupo = GrupoVisivel(browser_->GetTabStripModel());
    }
    if (grupo) {
      do_grupo = EspacoDoGrupo(perfil, grupo->ToString()).value_or("");
    }
    menu_ = std::make_unique<ui::SimpleMenuModel>(this);
    menu_->AddTitle(u"Espaços");
    ids_.clear();
    for (const Espaco& espaco :
         DaJanela(perfil, GruposDaJanela(browser_))) {
      const bool e_o_atual =
          espaco.id == (do_grupo.empty() ? atual : do_grupo);
      menu_->AddItemWithIcon(
          kPrimeiro + ids_.size(), Titulo(espaco),
          e_o_atual ? ui::ImageModel::FromVectorIcon(
                          kCheckIcon, ui::kColorMenuIcon, 16)
                    : containers::Bolinha(espaco.cor));
      ids_.push_back(espaco.id);
    }
    menu_->AddSeparator(ui::NORMAL_SEPARATOR);
    menu_->AddItem(kNovo, u"Novo espaço…");
    menu_->AddItem(kEditar, u"Editar espaços…");
    menu_->AddItem(kFecharAbas, u"Fechar as abas deste espaço");
    menu_->AddSeparator(ui::NORMAL_SEPARATOR);
    menu_->AddItem(kAtalhos, u"Atalhos do teclado…");
    menu_->AddItem(kConfiguracoes, u"Configurações do Norte…");
    runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::HAS_MNEMONICS,
        base::BindRepeating(&TituloDoEspaco::MenuFechou,
                            base::Unretained(this)));
    runner_->RunMenuAt(GetWidget(), nullptr, GetAnchorBoundsInScreen(),
                       views::MenuAnchorPosition::kTopLeft,
                       ui::mojom::MenuSourceType::kMouse);
  }

  // O menu pega o mouse: o botão não recebe a saída do ponteiro nem a
  // soltura do clique, e o destaque ficava preso no nome do espaço.
  void MenuFechou() {
    const bool em_cima = abas::PonteiroEmCima(this);
    SetState(em_cima ? STATE_HOVERED : STATE_NORMAL);
    views::InkDrop::Get(this)->GetInkDrop()->SnapToHidden();
    views::InkDrop::Get(this)->GetInkDrop()->SetHovered(em_cima);
    SchedulePaint();
  }

  static constexpr int kNovo = 1;
  static constexpr int kEditar = 2;
  static constexpr int kAtalhos = 3;
  static constexpr int kConfiguracoes = 4;
  static constexpr int kFecharAbas = 5;
  static constexpr int kPrimeiro = 100;

  raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<views::Label> rotulo_ = nullptr;
  std::vector<std::string> ids_;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> runner_;
};

BEGIN_METADATA(TituloDoEspaco)
END_METADATA

constexpr int kBotoesLaterais =
    ui::EF_BACK_MOUSE_BUTTON | ui::EF_FORWARD_MOUSE_BUTTON;

// Eventos em cima da lateral inteira (pre-target handler nela): trocam de
// espaço sem passar pelas abas.
class TrocaNaLateral : public ui::EventHandler {
 public:
  explicit TrocaNaLateral(base::RepeatingCallback<void(bool)> girar,
                          base::RepeatingCallback<void(bool)> girar_rodinha)
      : girar_(std::move(girar)), girar_rodinha_(std::move(girar_rodinha)) {}

  void OnMouseEvent(ui::MouseEvent* event) override {
    // Na lateral, os botões trocam de espaço mesmo sem Alt.
    if (event->type() == ui::EventType::kMousePressed ||
        event->type() == ui::EventType::kMouseReleased) {
      const int botao = event->changed_button_flags();
      if (botao & kBotoesLaterais) {
        if (event->type() == ui::EventType::kMousePressed) {
          girar_.Run(/*pra_frente=*/botao & ui::EF_FORWARD_MOUSE_BUTTON);
        }
        event->SetHandled();
        return;
      }
    }
    // Rolagem horizontal (sem tecla) ou Ctrl+rodinha: troca de espaço. A
    // vertical sozinha continua rolando a lista de abas.
    if (event->type() == ui::EventType::kMousewheel) {
      const ui::MouseWheelEvent* rodinha = event->AsMouseWheelEvent();
      int delta = 0;
      if (rodinha->x_offset() != 0 &&
          std::abs(rodinha->x_offset()) >= std::abs(rodinha->y_offset())) {
        delta = -rodinha->x_offset();
      } else if (rodinha->IsControlDown() && rodinha->y_offset() != 0) {
        delta = -rodinha->y_offset();
      }
      if (delta != 0) {
        girar_rodinha_.Run(delta > 0);
        event->SetHandled();
      }
    }
  }

  void OnScrollEvent(ui::ScrollEvent* event) override {
    // Touchpad: deslizar de lado troca de espaço uma vez por gesto, como o
    // Zen. O eixo trava nos primeiros 15 px; o gesto acaba com os dedos
    // levantando (fling) ou 300 ms parado. A rolagem de lado é toda nossa:
    // solta, ela virava rodinha (Widget::OnScrollEvent) e girava de novo.
    if (event->type() == ui::EventType::kScrollFlingStart ||
        event->type() == ui::EventType::kScrollFlingCancel) {
      ZerarGesto();
      return;
    }
    if (event->type() != ui::EventType::kScroll) {
      return;
    }
    if (event->time_stamp() - ultimo_ > base::Milliseconds(300)) {
      ZerarGesto();
    }
    ultimo_ = event->time_stamp();
    acumulado_ += gfx::Vector2dF(event->x_offset(), event->y_offset());
    if (eixo_ == Eixo::kNenhum &&
        std::max(std::abs(acumulado_.x()), std::abs(acumulado_.y())) >= 15) {
      eixo_ = std::abs(acumulado_.x()) > std::abs(acumulado_.y())
                  ? Eixo::kHorizontal
                  : Eixo::kVertical;
    }
    if (eixo_ == Eixo::kVertical ||
        (eixo_ == Eixo::kNenhum &&
         std::abs(event->x_offset()) < std::abs(event->y_offset()))) {
      return;  // Rola a lista de abas.
    }
    event->SetHandled();
    if (eixo_ == Eixo::kHorizontal && !girou_ &&
        std::abs(acumulado_.x()) >= 60) {
      girou_ = true;
      girar_rodinha_.Run(acumulado_.x() < 0);
    }
  }

 private:
  enum class Eixo { kNenhum, kHorizontal, kVertical };

  void ZerarGesto() {
    acumulado_ = gfx::Vector2dF();
    eixo_ = Eixo::kNenhum;
    girou_ = false;
  }

  base::RepeatingCallback<void(bool)> girar_;
  base::RepeatingCallback<void(bool)> girar_rodinha_;
  gfx::Vector2dF acumulado_;
  Eixo eixo_ = Eixo::kNenhum;
  bool girou_ = false;
  base::TimeTicks ultimo_;
};

// A faixa no pé da lateral e o controle dos espaços da janela.
class FaixaDeEspacos : public views::View,
                       public TabStripModelObserver,
                       public views::WidgetObserver,
                       public views::ContextMenuController,
                       public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(FaixaDeEspacos, views::View)

 public:
  FaixaDeEspacos(views::View* lateral, BrowserWindowInterface* browser)
      : lateral_(lateral),
        browser_(browser),
        model_(browser->GetTabStripModel()),
        anonima_(browser->GetProfile()->IsOffTheRecord()) {
    // 10 dos lados: o ícone de downloads fica na coluna dos favicons das
    // abas (com 6, ficava 4 px pra esquerda).
    layout_ = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(0, 10),
        8));
    layout_->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);

    // Downloads à esquerda, sempre à vista; as bolinhas e o "+" no meio da
    // lateral (um contrapeso do tamanho do botão à direita deixa o meio no
    // meio de verdade).
    baixar_ = AddChildView(downloads::CriarBotao(browser));
    auto* antes = AddChildView(std::make_unique<views::View>());
    layout_->SetFlexForView(antes, 1);

    titulo_ = AddChildView(std::make_unique<views::Label>());
    titulo_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    titulo_->SetElideBehavior(gfx::ELIDE_TAIL);
    titulo_->SetMaximumWidthSingleLine(kLarguraMaximaTitulo);
    titulo_->SetFontList(
        gfx::FontList()
            .DeriveWithSizeDelta(13 - gfx::FontList().GetFontSize())
            .DeriveWithWeight(gfx::Font::Weight::MEDIUM));

    bolinhas_ = AddChildView(std::make_unique<views::View>());
    bolinhas_->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(),
        kEspacoEntreBolinhas));

    // No tamanho e no cinza do botão de downloads, do outro lado do pé.
    novo_ = AddChildView(views::CreateVectorImageButtonWithNativeTheme(
        base::BindRepeating(&FaixaDeEspacos::NovoEspaco,
                            base::Unretained(this)),
        kAddIcon, 16, kColorTabForegroundInactiveFrameActive,
        ui::kColorIconDisabled, kColorTabForegroundActiveFrameActive));
    novo_->SetTooltipText(u"Novo espaço");
    auto* depois = AddChildView(std::make_unique<views::View>());
    layout_->SetFlexForView(depois, 1);
    contrapeso_ = AddChildView(std::make_unique<views::View>());
    contrapeso_->SetPreferredSize(baixar_->GetPreferredSize());

    Faixas()[browser_] = this;
    prefs_.Init(Perfil()->GetPrefs());
    prefs_.Add(kAtalhosPref,
               base::BindRepeating(&FaixaDeEspacos::RegistrarAtalhos,
                                   base::Unretained(this)));
    // Janela anônima (e a de visitante): sem espaços, como uma janela comum
    // do Chromium. Fica só o botão de downloads e os atalhos que não são de
    // espaço; as abas não entram em grupos e nada vai pras prefs.
    if (anonima_) {
      titulo_->SetVisible(false);
      bolinhas_->SetVisible(false);
      novo_->SetVisible(false);
      Atualizar();
      return;
    }

    recentes::Vigiar();
    model_->AddObserver(this);
    set_context_menu_controller(this);
    prefs_.Add(kListaPref,
               base::BindRepeating(&FaixaDeEspacos::QuandoListaMudar,
                                   base::Unretained(this)));
    // A barrinha do container nas abas depende do espaço e do container dela
    // (containers::PintarIndicador).
    for (const char* pref : {kGruposPref, containers::kContainersPref}) {
      prefs_.Add(pref, base::BindRepeating(&FaixaDeEspacos::RepintarAbasDepois,
                                           base::Unretained(this)));
    }

    Atualizar();
  }

  // Lido a cada cor pedida (BrowserWidget::GetColorProviderKey): guardado,
  // mas refeito na hora quando o grupo focado muda. Assim o ThemeChanged que
  // o próprio Chromium faz na troca de grupo (síncrono, antes do nosso
  // Atualizar) já sai com a cor do espaço novo, e o do AtualizarTom cai no
  // "mesma chave" do Widget: na troca de espaço, o tema da janela era
  // refeito duas vezes, a primeira com a cor velha.
  std::optional<SkColor> Tom() const {
    if (!anonima_ && model_->GetFocusedGroup() != grupo_do_tom_) {
      grupo_do_tom_ = model_->GetFocusedGroup();
      tom_ = CalcularTom();
    }
    return tom_;
  }

  ~FaixaDeEspacos() override {
    if (!anonima_) {
      model_->RemoveObserver(this);
    }
    auto it = Faixas().find(browser_);
    if (it != Faixas().end() && it->second == this) {
      Faixas().erase(it);
    }
    // A janela fechou com a exclusão esperando uma página dela: nada mais
    // segura o espaço.
    for (const auto& [espaco, exclusao] : excluindo_) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, base::BindOnce(
                         [](base::WeakPtr<Profile> perfil, std::string espaco) {
                           if (perfil) {
                             ConcluirExclusao(perfil.get(), espaco);
                           }
                         },
                         Perfil()->GetWeakPtr(), espaco));
    }
  }

  // --- Troca de espaço ----------------------------------------------------

  void Focar(const std::string& espaco) {
    // Toda troca de espaço decidida (bolinha, atalho, "Mover para o espaço"
    // com a janela seguindo a aba) vence a volta anotada no kClosed do
    // temporário (voltar_pra_), que é só pra quando ele fecha sozinho.
    voltar_pra_.clear();
    if (anonima_ || !Get(Perfil(), espaco)) {
      return;
    }
    // O temporário é só da janela da extensão: noutra janela não ganha aba
    // nem vira o Ativo (a janela nova nasceria nele).
    const bool temporario = Temporario(espaco);
    if (temporario && !GrupoDoEspaco(espaco)) {
      return;
    }
    // A notificação de foco vem dentro desta chamada. Se nada mudar (clique
    // na bolinha atual, por exemplo), não guardar a cor pra próxima troca.
    base::AutoReset cor(&cor_antes_da_troca_, std::nullopt);
    if (cores::Vidro() && GetColorProvider()) {
      cor_antes_da_troca_ = GetColorProvider()->GetColor(ui::kColorFrameActive);
    }
    if (std::optional<tab_groups::TabGroupId> grupo = GrupoDoEspaco(espaco)) {
      // Volta pra última aba usada no espaço: ativar uma aba de outro grupo
      // já foca o grupo dela (patch no TabStripModel::ActivateTab). Sem
      // ela, o Chromium foca na primeira aba do grupo.
      int index = TabStripModel::kNoTab;
      auto ultima = ultima_aba_.find(espaco);
      if (ultima != ultima_aba_.end()) {
        if (tabs::TabInterface* aba = ultima->second.Get()) {
          index = model_->GetIndexOfTab(aba);
        }
      } else {
        // Primeira visita depois de abrir o Norte: a usada por último, pela
        // hora que a sessão guarda. A primeira do grupo carregaria uma página
        // que ninguém pediu.
        base::Time mais_nova;
        const gfx::Range faixa =
            model_->group_model()->GetTabGroup(*grupo)->ListTabs();
        for (int i = faixa.start(); i < static_cast<int>(faixa.end()); ++i) {
          const base::Time usada =
              model_->GetWebContentsAt(i)->GetLastActiveTime();
          if (usada > mais_nova) {
            index = i;
            mais_nova = usada;
          }
        }
      }
      if (index != TabStripModel::kNoTab &&
          model_->GetTabGroupForTab(index) == *grupo) {
        if (index != model_->active_index()) {
          model_->ActivateTabAt(index);
        }
        if (model_->GetFocusedGroup() != *grupo) {
          model_->EnterFocusMode(*grupo);
        }
      } else {
        model_->EnterFocusMode(*grupo);
      }
    } else {
      CriarAbaNoEspaco(espaco, GURL(chrome::kChromeUINewTabURL));
    }
    if (!temporario) {
      DefinirAtivo(Perfil(), espaco);
    }
  }

  // Os espaços desta janela (bolinhas, troca, menus): o temporário (o grupo
  // de uma extensão, o do Claude) só na janela que tem o grupo dele.
  std::vector<Espaco> Navegaveis() const {
    return DaJanela(Perfil(), GruposDaJanela(browser_));
  }

  void Girar(bool pra_frente) {
    if (anonima_) {
      return;
    }
    const std::vector<Espaco> todos = Navegaveis();
    if (todos.size() < 2) {
      return;
    }
    const std::string atual = EspacoAtual();
    size_t i = 0;
    while (i < todos.size() && todos[i].id != atual) {
      ++i;
    }
    if (i == todos.size()) {
      i = 0;
    }
    const size_t n = todos.size();
    // Na volta do último pro primeiro (e vice-versa), a ordem dos índices
    // diz o contrário do gesto. A direção só vale para este giro.
    base::AutoReset sentido(&sentido_do_giro_, pra_frente);
    Focar(todos[(i + (pra_frente ? 1 : n - 1)) % n].id);
  }

  // Atalhos diretos, menu e bolinhas seguem a ordem da faixa.
  bool PraFrente(const std::string& de, const std::string& para) const {
    if (sentido_do_giro_) {
      return *sentido_do_giro_;
    }
    const std::vector<Espaco> todos = Navegaveis();
    return std::ranges::find(todos, para, &Espaco::id) >
           std::ranges::find(todos, de, &Espaco::id);
  }

  void AnimarTroca(const std::string& de, const std::string& para) {
    if (!movimento::Permitido() || !GetWidget() || !GetWidget()->IsVisible() ||
        GetWidget()->IsMinimized() ||
        lateral_->width() <= visual::kLateralRecolhida) {
      return;
    }
    views::View* lista = ListaDeAbas();
    if (!lista || !lista->IsDrawn() || !lista->layer()) {
      return;
    }
    // O TabStripView já tem camada. A lista entra legível desde o primeiro
    // quadro. Numa sequência de trocas, só um deslocamento curto, sem
    // apagar e reacender o conteúdo a cada tecla.
    ui::Layer* camada = lista->layer();
    const bool seguida = camada->GetAnimator()->IsAnimatingProperty(
        ui::LayerAnimationElement::TRANSFORM);
    const auto duracao = seguida ? kTrocaSeguida : kTrocaDeEspaco;
    const int distancia = seguida ? 6 : 16;
    gfx::Transform inicio;
    inicio.Translate(PraFrente(de, para) ? distancia : -distancia, 0);
    camada->SetTransform(inicio);
    camada->SetOpacity(seguida ? 1.0f : 0.68f);
    views::AnimationBuilder()
        .Once()
        .SetDuration(duracao)
        .SetTransform(camada, gfx::Transform(), gfx::Tween::ACCEL_20_DECEL_100)
        .SetOpacity(camada, 1.0f, gfx::Tween::EASE_OUT);
    EsmaecerCorAnterior(duracao);
  }

  // A cor da lateral (a moldura de vidro, por baixo dela) também muda na
  // troca, e mudava num corte seco: uma camada com a cor do espaço anterior,
  // entre a moldura e a lateral, esmaece no mesmo tempo da lista. Sem o
  // vidro a lateral pinta o próprio fundo por cima da camada, e a cor
  // continua trocando seca.
  // (A cor vem do Focar, guardada antes de o modelo mudar: trocas por outro
  // caminho, como ativar uma aba de outro espaço pela busca, seguem secas.)
  void EsmaecerCorAnterior(base::TimeDelta duracao) {
    const int geracao = ++geracao_da_troca_;
    TirarCorAnterior();
    if (!cor_antes_da_troca_ || !lateral_->layer()) {
      return;
    }
    cor_anterior_ = std::make_unique<ui::LayerSolidColor>();
    cor_anterior_->SetColor(SkColor4f::FromColor(*cor_antes_da_troca_));
    cor_anterior_->SetBounds(lateral_->layer()->bounds());
    lateral_->AddLayerToRegion(cor_anterior_.get(), views::LayerRegion::kBelow);
    views::AnimationBuilder()
        .OnEnded(base::BindOnce(&FaixaDeEspacos::FimDaCorAnterior,
                                weak_factory_.GetWeakPtr(), geracao))
        .OnAborted(base::BindOnce(&FaixaDeEspacos::FimDaCorAnterior,
                                  weak_factory_.GetWeakPtr(), geracao))
        .Once()
        .SetDuration(duracao)
        .SetOpacity(cor_anterior_.get(), 0.0f, gfx::Tween::EASE_OUT);
  }

  void FimDaCorAnterior(int geracao) {
    if (geracao == geracao_da_troca_) {
      TirarCorAnterior();
    }
  }

  void TirarCorAnterior() {
    if (cor_anterior_) {
      lateral_->RemoveLayerFromRegions(cor_anterior_.get());
      cor_anterior_.reset();
    }
  }

  views::View* ListaDeAbas() const {
    // Filha da coluna de conteúdo da lateral, não da lateral (desde o Chromium 157).
    for (views::View* filho : lateral_->children()) {
      if (views::IsViewClass<TabStripView>(filho)) {
        return filho;
      }
      for (views::View* neto : filho->children()) {
        if (views::IsViewClass<TabStripView>(neto)) {
          return neto;
        }
      }
    }
    return nullptr;
  }

  // Fecha as abas repetidas do espaço (o mesmo endereço, sem contar o
  // #fragmento): fica a primeira, ou a ativa se ela é uma das repetidas. As
  // dos sites fixados ficam.
  void FecharRepetidas() {
    std::optional<tab_groups::TabGroupId> grupo =
        anonima_ ? std::nullopt : GrupoDoEspaco(EspacoAtual());
    if (!grupo) {
      return;
    }
    auto endereco = [this](int i) {
      GURL::Replacements sem_fragmento;
      sem_fragmento.ClearRef();
      return model_->GetWebContentsAt(i)->GetVisibleURL().ReplaceComponents(
          sem_fragmento);
    };
    auto candidata = [this, grupo](int i) {
      return model_->GetTabGroupForTab(i) == *grupo &&
             !model_->IsTabPinned(i) &&
             !fixos::SiteDaAba(model_->GetWebContentsAt(i));
    };
    // Quem fica: a ativa (se repetida) e, das outras, a primeira.
    std::set<GURL> ficam;
    const int ativa = model_->active_index();
    if (ativa != TabStripModel::kNoTab && candidata(ativa)) {
      ficam.insert(endereco(ativa));
    }
    std::vector<int> fechar;
    for (int i = 0; i < model_->count(); ++i) {
      if (i == ativa || !candidata(i)) {
        continue;
      }
      if (!ficam.insert(endereco(i)).second) {
        fechar.push_back(i);
      }
    }
    if (fechar.empty()) {
      if (!desfazer::TemAcao(browser_)) {
        desfazer::Avisar(browser_, u"Nenhuma aba repetida");
      }
      return;
    }
    FecharComDesfazer(*grupo, fechar);
  }

  // `indices` em ordem crescente, todas do `grupo`.
  void FecharComDesfazer(const tab_groups::TabGroupId& grupo,
                         const std::vector<int>& indices) {
    // O botão de um aviso ainda à vista é do fechamento que sai agora.
    desfazer::Dispensar(browser_);
    fechamento_ = std::make_unique<desfazer::Fechamento>(browser_, grupo);
    fechamento_->Fechar(indices);
  }

  // Os endereços das abas do espaço (as selecionadas, se há mais de uma),
  // um por linha, sem os parâmetros de rastreio.
  void CopiarEnderecos() {
    std::optional<tab_groups::TabGroupId> grupo =
        anonima_ ? std::nullopt : GrupoDoEspaco(EspacoAtual());
    const auto& selecao = model_->selection_model();
    const bool so_selecionadas = selecao.size() > 1;
    std::u16string texto;
    for (int i = 0; i < model_->count(); ++i) {
      const bool entra = so_selecionadas
                             ? selecao.IsSelected(model_->GetTabAtIndex(i))
                             : (!grupo || model_->GetTabGroupForTab(i) == *grupo);
      if (!entra) {
        continue;
      }
      if (!texto.empty()) {
        texto += u"\n";
      }
      texto += base::UTF8ToUTF16(
          links::Limpar(model_->GetWebContentsAt(i)->GetVisibleURL()).spec());
    }
    if (!texto.empty()) {
      links::Copiar(browser_, texto);
    }
  }

  // Descarrega da memória as abas dos outros espaços (voltam a carregar ao
  // abrir). Ficam as que tocam som, as divididas e as que o Chromium
  // protege do descarte automático: numa chamada ou compartilhando a tela
  // (mesmo em silêncio), com formulário ou texto digitado, com vídeo em
  // janelinha, ferramentas de desenvolvedor abertas, um aparelho ligado
  // (USB, Bluetooth) ou com permissão de notificação. O `DiscardTab` não
  // confere nada disso sozinho: até a -67, a chamada caía e o que estava
  // digitado sumia.
  void DescarregarOutros() {
    std::optional<tab_groups::TabGroupId> grupo =
        anonima_ ? std::nullopt : GrupoDoEspaco(EspacoAtual());
    const auto* regras =
        performance_manager::policies::DiscardEligibilityPolicy::GetFromGraph();
    for (int i = 0; i < model_->count(); ++i) {
      content::WebContents* aba = model_->GetWebContentsAt(i);
      tabs::TabInterface* tab = model_->GetTabAtIndex(i);
      if (i == model_->active_index() ||
          (grupo && model_->GetTabGroupForTab(i) == *grupo) ||
          aba->IsCurrentlyAudible() || (tab && tab->IsSplit())) {
        continue;
      }
      const base::WeakPtr<performance_manager::PageNode> pagina =
          performance_manager::PerformanceManager::
              GetPrimaryPageNodeForWebContents(aba);
      // Sem as regras (ou sem a página no grafo) não dá pra saber: fica.
      if (!regras || !pagina ||
          regras->CanDiscard(
              pagina.get(), ::mojom::LifecycleUnitDiscardReason::PROACTIVE,
              /*ignore_recent_visibility=*/true) !=
              performance_manager::policies::CanDiscardResult::kEligible) {
        continue;
      }
      if (auto* vida = resource_coordinator::TabLifecycleUnitExternal::
              FromWebContents(aba)) {
        vida->DiscardTab(::mojom::LifecycleUnitDiscardReason::EXTERNAL);
      }
    }
  }

  // A lateral e a barra juntas (o modo compacto do Zen): com alguma à
  // vista, esconde as duas; com as duas escondidas, mostra.
  void ModoFoco() {
    auto* lateral = tabs::VerticalTabStripStateController::From(browser_);
    // Durante o recolhimento IsCollapsed() ainda é falso. Use o mesmo
    // destino do Ctrl+S, mesmo com outro Ctrl+Alt+C a caminho.
    const bool lateral_a_vista =
        lateral && lateral->GetCollapseState() ==
                       tabs::VerticalTabStripCollapseState::kExpanded;
    const bool barra_a_vista =
        !Perfil()->GetPrefs()->GetBoolean(kBarraEscondidaPref);
    const bool esconder = lateral_a_vista || barra_a_vista;
    if (lateral && lateral_a_vista == esconder) {
      chrome::ExecuteCommand(browser_, IDC_TOGGLE_VERTICAL_TABS_COLLAPSE);
    }
    barra::Definir(Perfil(), esconder);
  }

  // O "renomear no lugar" da aba ativa, como o clique duplo no nome dela
  // (com a lateral recolhida, abre a lateral antes).
  void RenomearAtiva() {
    tabs::TabInterface* ativa = model_->GetActiveTab();
    if (anonima_ || !ativa || ativa->IsPinned() ||
        fixos::SiteDaAba(ativa->GetContents())) {
      return;
    }
    auto* lateral = tabs::VerticalTabStripStateController::From(browser_);
    if (lateral && lateral->IsCollapsed()) {
      chrome::ExecuteCommand(browser_, IDC_TOGGLE_VERTICAL_TABS_COLLAPSE);
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
          FROM_HERE,
          base::BindOnce(&FaixaDeEspacos::RenomearAtiva,
                         weak_factory_.GetWeakPtr()),
          base::Milliseconds(300));
      return;
    }
    TabView* aba = AchaAba(lateral_, ativa);
    views::Label* nome = aba ? PrimeiroRotulo(aba) : nullptr;
    if (!nome || !nome->GetVisible()) {
      return;
    }
    abas::EditarNoLugar(
        aba, *nome, nome->GetText(),
        base::BindOnce(
            [](base::WeakPtr<tabs::TabInterface> aba, std::u16string texto) {
              if (aba) {
                abas::RenomearAba(aba.get(), texto);
              }
            },
            ativa->GetWeakPtr()));
  }

  static TabView* AchaAba(views::View* raiz, const tabs::TabInterface* aba) {
    if (auto* tab_view = views::AsViewClass<TabView>(raiz);
        tab_view && tab_view->GetTabInterface() == aba) {
      return tab_view;
    }
    for (views::View* filho : raiz->children()) {
      if (TabView* achou = AchaAba(filho, aba)) {
        return achou;
      }
    }
    return nullptr;
  }

  static views::Label* PrimeiroRotulo(views::View* raiz) {
    for (views::View* filho : raiz->children()) {
      if (auto* rotulo = views::AsViewClass<views::Label>(filho)) {
        return rotulo;
      }
      if (views::Label* achou = PrimeiroRotulo(filho)) {
        return achou;
      }
    }
    return nullptr;
  }

  void FecharAbas() {
    if (anonima_) {
      return;
    }
    std::optional<tab_groups::TabGroupId> grupo = GrupoDoEspaco(EspacoAtual());
    if (!grupo) {
      return;
    }
    std::vector<int> fechar;
    const gfx::Range faixa =
        model_->group_model()->GetTabGroup(*grupo)->ListTabs();
    for (int i = faixa.start(); i < static_cast<int>(faixa.end()); ++i) {
      if (!model_->IsTabPinned(i) &&
          !fixos::SiteDaAba(model_->GetWebContentsAt(i))) {
        fechar.push_back(i);
      }
    }
    // Só com uma "Nova guia" sem uso, fechar abriria outra igual.
    if (fechar.empty() ||
        (faixa.length() == 1 &&
         NovaGuiaSemUso(model_->GetWebContentsAt(fechar.front())))) {
      if (!desfazer::TemAcao(browser_)) {
        desfazer::Avisar(browser_, u"Nenhuma aba pra fechar");
      }
      return;
    }
    FecharComDesfazer(*grupo, fechar);
  }

  void IrParaPosicao(size_t posicao) {
    const std::vector<Espaco> todos = Navegaveis();
    if (posicao < todos.size()) {
      Focar(todos[posicao].id);
    }
  }

  void NovoEspaco() {
    if (anonima_) {
      return;
    }
    configuracoes::EditarEspaco(
        browser_, std::string(),
        base::BindOnce(&FaixaDeEspacos::Focar, weak_factory_.GetWeakPtr()));
  }

  void MoverAbaPara(int index, const std::string& espaco) {
    if (anonima_ || index < 0 || index >= model_->count() ||
        model_->IsTabPinned(index)) {
      return;
    }
    const std::optional<tab_groups::TabGroupId> origem =
        model_->GetTabGroupForTab(index);
    // Com várias selecionadas (Ctrl+clique), vão todas, como no "Mover abas
    // para uma nova janela". Se a seleção é só a divisão da clicada, continua
    // indo só a metade. As de sites fixados ficam: são do espaço.
    tabs::TabInterface* const clicada = model_->GetTabAtIndex(index);
    const bool so_a_divisao =
        clicada->IsSplit() &&
        model_->selection_model().size() ==
            model_->GetSplitData(*clicada->GetSplit())->ListTabs().size();
    std::vector<int> indices;
    if (model_->IsTabSelected(index) && !so_a_divisao) {
      for (int i = 0; i < model_->count(); ++i) {
        if (i == index ||
            (model_->IsTabSelected(i) && !model_->IsTabPinned(i) &&
             model_->GetTabGroupForTab(i) == origem &&
             !fixos::SiteDaAba(model_->GetWebContentsAt(i)))) {
          indices.push_back(i);
        }
      }
    } else {
      indices.push_back(index);
    }
    const bool era_ativa =
        std::ranges::contains(indices, model_->active_index());
    const tabs::TabHandle movida =
        era_ativa ? model_->GetActiveTab()->GetHandle() : clicada->GetHandle();
    if (std::optional<tab_groups::TabGroupId> destino =
            GrupoDoEspaco(espaco)) {
      if (destino == origem) {
        return;
      }
      model_->AddToExistingGroup(indices, *destino, /*add_to_end=*/true);
    } else {
      const tab_groups::TabGroupId grupo = model_->AddToNewGroup(indices);
      Ligar(grupo, espaco);
    }
    // Como no Zen: quem move a aba fica no espaço; a aba ativa passa pra
    // outra do espaço (ou, se era a última, a janela segue a aba).
    if (era_ativa && origem) {
      // A aba era a única do espaço: o grupo já sumiu (o GetTabGroup de
      // um grupo que não existe dá CHECK).
      const TabGroup* grupo =
          model_->group_model()->ContainsTabGroup(*origem)
              ? model_->group_model()->GetTabGroup(*origem)
              : nullptr;
      if (grupo && grupo->GetFirstTab()) {
        model_->ActivateTabAt(model_->GetIndexOfTab(grupo->GetFirstTab()));
      } else {
        // A janela segue a aba, não a última usada de lá.
        ultima_aba_[espaco] = movida;
        Focar(espaco);
      }
    }
  }

  // A exclusão do espaço, nesta janela: fecha as abas dele (antes, se a janela
  // está nele, passa pro espaço seguinte). Uma página que confere algo antes
  // de sair (beforeunload) fecha depois, ou fica, se a pessoa desistir: até
  // lá o espaço segue em `excluindo_` (ConferirExclusoes).
  void FecharEspaco(const std::string& espaco) {
    if (anonima_ || excluindo_.contains(espaco)) {
      return;
    }
    std::optional<tab_groups::TabGroupId> grupo = GrupoDoEspaco(espaco);
    if (!grupo) {
      return;
    }
    if (model_->GetFocusedGroup() == *grupo) {
      Girar(/*pra_frente=*/true);
      if (model_->GetFocusedGroup() == *grupo) {
        // Era o único espaço com abas nesta janela: abre o seguinte.
        for (const Espaco& outro : Navegaveis()) {
          if (outro.id != espaco && !outro.temporario) {
            Focar(outro.id);
            break;
          }
        }
      }
    }
    if (!model_->group_model()->ContainsTabGroup(*grupo)) {
      return;
    }
    std::vector<int> indices;
    const gfx::Range faixa =
        model_->group_model()->GetTabGroup(*grupo)->ListTabs();
    for (size_t i = faixa.start(); i < faixa.end(); ++i) {
      indices.push_back(static_cast<int>(i));
    }
    excluindo_.insert_or_assign(espaco, Exclusao{*grupo, Abas(indices)});
    model_->CloseAllTabsInGroup(*grupo);
    if (!model_->group_model()->ContainsTabGroup(*grupo)) {
      excluindo_.erase(espaco);
    }
  }

  // Tira o espaço da lista, com os fixados dele, se nenhuma janela do perfil
  // ainda espera uma página dele fechar. Tirar antes deixava o grupo vivo sem
  // espaço, e o Garantir criava outro com o mesmo nome, sem container nem
  // fixados.
  static void ConcluirExclusao(Profile* perfil, const std::string& espaco) {
    if (!Get(perfil, espaco) || !PodeRemover(perfil, espaco) ||
        std::ranges::any_of(Faixas(), [&](const auto& janela) {
          return janela.first->GetProfile() == perfil &&
                 janela.second->excluindo_.contains(espaco);
        })) {
      return;
    }
    Remover(perfil, espaco);
    fixos::RemoverEspaco(perfil, espaco);
  }

  Profile* PerfilDaJanela() const { return Perfil(); }

  void DefinirTitulo(TituloDoEspaco* titulo) {
    titulo_do_cabecalho_.SetView(titulo);
    Atualizar();
  }

  // --- views::View ---------------------------------------------------------

  void AddedToWidget() override {
    RegistrarAtalhos();
    if (anonima_) {
      return;  // Voltar/avançar e a rolagem na lateral ficam os de sempre.
    }
    janela_da_faixa_.Observe(GetWidget());
    lateral_->AddPreTargetHandler(&na_lateral_);
    if (auto* janela = GetWidget()->GetNativeWindow()) {
      com_alt_.emplace(this, janela);
    }
    // A sessão restaurada chega depois: arruma no próximo giro.
    GarantirDepois();
  }

  void RemovedFromWidget() override {
    if (views::FocusManager* foco = GetFocusManager()) {
      foco->UnregisterAccelerators(this);
    }
    if (!anonima_) {
      janela_da_faixa_.Reset();
      com_alt_.reset();
      lateral_->RemovePreTargetHandler(&na_lateral_);
    }
  }

  // --- views::WidgetObserver -----------------------------------------------

  void OnWidgetActivationChanged(views::Widget* widget, bool active) override {
    if (active) {
      LembrarEspacoAtivo();
    }
  }
  void OnWidgetDestroying(views::Widget* widget) override {
    janela_da_faixa_.Reset();
  }

  // O espaço da janela em que a pessoa está é o das janelas novas (Ctrl+N).
  // Só a troca de espaço marcava: com duas janelas em espaços diferentes, a
  // nova nascia no da outra.
  void LembrarEspacoAtivo() {
    if (anonima_ || SessionRestore::IsRestoring(Perfil())) {
      return;
    }
    const std::string espaco = EspacoDaPessoa();
    if (!espaco.empty() && Ativo(Perfil()) != espaco) {
      DefinirAtivo(Perfil(), espaco);
    }
  }

  // Desfaz a divisão; a metade que ainda é o seletor da divisão ("escolha
  // uma aba", sem histórico) fecha junto, em vez de ficar na lista como uma
  // "Nova aba" a mais.
  void DesfazerDivisao(split_tabs::SplitTabId divisao) {
    TabStripModel* model = browser_->GetTabStripModel();
    std::vector<content::WebContents*> seletores;
    for (tabs::TabInterface* metade : model->GetSplitData(divisao)->ListTabs()) {
      content::WebContents* pagina = metade->GetContents();
      if (pagina->GetLastCommittedURL() ==
              GURL(chrome::kChromeUISplitViewNewTabPageURL) &&
          pagina->GetController().GetEntryCount() <= 1) {
        seletores.push_back(pagina);
      }
    }
    model->RemoveSplit(divisao);
    for (content::WebContents* pagina : seletores) {
      if (const int i = model->GetIndexOfWebContents(pagina);
          i != TabStripModel::kNoTab) {
        model->CloseWebContentsAt(i, TabCloseTypes::CLOSE_NONE);
      }
    }
  }

  // Divisão de tela pelo teclado (como no Zen): Ctrl+Alt+V lado a lado,
  // Ctrl+Alt+H empilhadas, Ctrl+Alt+G em grade. Divide a aba ativa com as
  // outras selecionadas (Ctrl+clique, até 4 ao todo) ou com uma aba nova, que
  // escolhe o que abrir. Já dividida: as selecionadas entram; sem elas, o
  // mesmo arranjo desfaz e outro rearruma.
  void Dividir(divisao::Arranjo arranjo) {
    TabStripModel* model = browser_->GetTabStripModel();
    tabs::TabInterface* ativa = model->GetActiveTab();
    if (!ativa) {
      return;
    }
    std::vector<tabs::TabInterface*> abas;
    if (ativa->GetSplit()) {
      abas = model->GetSplitData(*ativa->GetSplit())->ListTabs();
    } else {
      abas.push_back(ativa);
    }
    const size_t antes = abas.size();
    // Numa divisão, a seleção já tem todas as abas dela: as que sobram
    // foram escolhidas com Ctrl+clique. Na ordem da lateral.
    std::vector<tabs::TabInterface*> selecionadas;
    for (tabs::TabInterface* aba : model->selection_model().selected_tabs()) {
      if (!std::ranges::contains(abas, aba)) {
        selecionadas.push_back(aba);
      }
    }
    std::ranges::sort(selecionadas, {}, [model](tabs::TabInterface* aba) {
      return model->GetIndexOfTab(aba);
    });
    for (tabs::TabInterface* aba : selecionadas) {
      if (abas.size() >= static_cast<size_t>(divisao::kMaximoDePaineis)) {
        break;
      }
      abas.push_back(aba);
    }
    // Sem divisão ainda, todas na ordem da lateral.
    if (!ativa->GetSplit()) {
      std::ranges::sort(abas, {}, [model](tabs::TabInterface* aba) {
        return model->GetIndexOfTab(aba);
      });
    }
    if (abas.size() > antes) {
      divisao::DividirAbas(model, abas, arranjo);
      return;
    }
    if (std::optional<split_tabs::SplitTabId> atual = ativa->GetSplit()) {
      if (divisao::TemArranjo(model, *atual, arranjo)) {
        DesfazerDivisao(*atual);
      } else {
        divisao::Arrumar(model, *atual, arranjo);
      }
      return;
    }
    chrome::NewSplitTab(browser_,
                        arranjo == divisao::Arranjo::kEmpilhadas
                            ? split_tabs::SplitTabLayout::kStacked
                            : split_tabs::SplitTabLayout::kSideBySide,
                        split_tabs::SplitTabCreatedSource::kKeyboardShortcut);
  }

  bool AcceleratorPressed(const ui::Accelerator& atalho) override {
    auto it = acoes_.find(atalho);
    return it != acoes_.end() && ExecutarAcao(it->second);
  }

  // As ações dos atalhos (Atalhos() em espacos_dados.h) e as dos comandos da
  // barra (comandos.h): "espaco:<id>", "container:<id>", "temporario",
  // "fechar_repetidas", "copiar_enderecos", "descarregar_outros" e
  // "memoria:<texto>" (o painel da Memória já com a busca).
  bool ExecutarAcao(std::string_view acao) {
    if (acao.starts_with("espaco:")) {
      Focar(std::string(acao.substr(7)));
      return true;
    }
    // "Buscar … na Memória" na barra: o painel com o texto.
    if (acao.starts_with("memoria:")) {
      memoria::AbrirPainel(browser_, base::UTF8ToUTF16(acao.substr(8)));
      return true;
    }
    if (acao.starts_with("container:") || acao == "temporario") {
      if (anonima_) {
        return false;
      }
      const std::string id =
          acao == "temporario"
              ? containers::AddTemporario(Perfil()).id
              : std::string(acao.substr(10));
      int index = model_->count() - 1;
      if (std::optional<tab_groups::TabGroupId> grupo =
              model_->GetFocusedGroup();
          grupo && model_->group_model()->ContainsTabGroup(*grupo)) {
        index = model_->group_model()->GetTabGroup(*grupo)->ListTabs().end() -
                1;
      }
      containers::AbrirEmContainer(model_, GURL("chrome://newtab/"), id, index,
                                   /*ativar=*/true);
      return true;
    }
    if (acao == "paleta") {
      paleta::Abrir(browser_);
    } else if (acao == "apagar_do_site") {
      if (content::WebContents* ativa = model_->GetActiveWebContents()) {
        apagador::Comecar(ativa);
      }
    } else if (acao == "fechar_repetidas") {
      FecharRepetidas();
    } else if (acao == "copiar_enderecos") {
      CopiarEnderecos();
    } else if (acao == "descarregar_outros") {
      DescarregarOutros();
    } else if (acao == "alternar_lateral") {
      chrome::ExecuteCommand(browser_, IDC_TOGGLE_VERTICAL_TABS_COLLAPSE);
    } else if (acao == "alternar_barra") {
      barra::Alternar(browser_);
    } else if (acao == "dividir_lado") {
      Dividir(divisao::Arranjo::kLadoALado);
    } else if (acao == "dividir_cima") {
      Dividir(divisao::Arranjo::kEmpilhadas);
    } else if (acao == "dividir_grade") {
      Dividir(divisao::Arranjo::kGrade);
    } else if (acao == "desfazer_divisao") {
      if (tabs::TabInterface* ativa = browser_->GetTabStripModel()->GetActiveTab();
          ativa && ativa->GetSplit()) {
        DesfazerDivisao(*ativa->GetSplit());
      }
    } else if (acao == "trocar_lados") {
      if (tabs::TabInterface* ativa = browser_->GetTabStripModel()->GetActiveTab();
          ativa && ativa->GetSplit()) {
        browser_->GetTabStripModel()->ReverseTabsInSplit(*ativa->GetSplit());
      }
    } else if (acao == "proximo_espaco") {
      Girar(/*pra_frente=*/true);
    } else if (acao == "espaco_anterior") {
      Girar(/*pra_frente=*/false);
    } else if (acao == "novo_espaco") {
      NovoEspaco();
    } else if (acao.starts_with("espaco_")) {
      IrParaPosicao(acao.back() - '1');
    } else if (acao == "copiar_endereco") {
      // Sem os parâmetros de rastreio (utm_*, fbclid...): links.h.
      links::CopiarEnderecoDaAba(browser_);
    } else if (acao == "fechar_espaco") {
      FecharAbas();
    } else if (acao == "modo_foco") {
      ModoFoco();
    } else if (acao == "renomear_aba") {
      RenomearAtiva();
    } else if (acao == "fixar_no_espaco") {
      if (tabs::TabInterface* ativa = model_->GetActiveTab(); ativa && !anonima_) {
        containers::FixarAbaNoEspaco(model_, model_->GetIndexOfTab(ativa),
                             fixos::SiteDaAba(ativa->GetContents())
                                 ? containers::kFixarDesafixar
                                 : std::string());
      }
    } else if (acao == "favoritar") {
      if (content::WebContents* ativa = model_->GetActiveWebContents();
          ativa && !anonima_) {
        fixos::AlternarFavorito(ativa);
      }
    } else if (acao == "memoria") {
      memoria::AbrirPainel(browser_);
    } else if (acao == "configuracoes") {
      configuracoes::Mostrar(browser_);
    } else if (acao == "containers") {
      configuracoes::Mostrar(browser_, configuracoes::Aba::kContainers);
    } else {
      return false;
    }
    return true;
  }

  // Valem mesmo com a faixa escondida (lateral recolhida).
  bool CanHandleAccelerators() const override {
    return GetWidget() && GetWidget()->IsActive();
  }

  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(views::View::CalculatePreferredSize(available_size).width(),
                     kAlturaFaixa);
  }

  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    titulo_->SetEnabledColor(
        GetColorProvider()->GetColor(kColorTabForegroundActiveFrameActive));
  }

  // A rodinha em cima da faixa passa de um espaço pro outro (o "deslizar"
  // do Dia). Em cima do resto da lateral, ver OnMouseEvent.
  bool OnMouseWheel(const ui::MouseWheelEvent& event) override {
    if (anonima_) {
      return false;
    }
    const int delta =
        event.y_offset() != 0 ? event.y_offset() : event.x_offset();
    if (delta == 0) {
      return false;
    }
    GirarPelaRodinha(delta < 0);
    return true;
  }

  // --- views::ContextMenuController: clique direito na faixa ---------------

  void ShowContextMenuForViewImpl(
      views::View* source,
      const gfx::Point& point,
      ui::mojom::MenuSourceType source_type) override {
    menu_ = std::make_unique<ui::SimpleMenuModel>(this);
    // O temporário (o do Claude) não se edita: o nome e a cor são do Claude,
    // e salvar depois de ele fechar recriava um espaço da pessoa "Claude".
    if (!Temporario(EspacoAtual())) {
      menu_->AddItem(kEditar, u"Editar espaço…");
    }
    containers_ = containers::GetAll(Perfil());
    submenu_containers_ = std::make_unique<ui::SimpleMenuModel>(this);
    submenu_containers_->AddCheckItem(kSemContainer, u"Sem container");
    for (size_t i = 0; i < containers_.size(); ++i) {
      submenu_containers_->AddCheckItem(
          kPrimeiroContainer + i, base::UTF8ToUTF16(containers_[i].name));
      submenu_containers_->SetIcon(submenu_containers_->GetItemCount() - 1,
                                   containers::Bolinha(containers_[i].color));
    }
    menu_->AddSubMenu(kContainerDoEspaco, u"Container do espaço",
                      submenu_containers_.get());
    menu_->AddItem(kFecharAbasCmd, u"Fechar as abas deste espaço");
    menu_->AddItem(kFecharRepetidasCmd, u"Fechar as abas repetidas");
    menu_->AddItem(kCopiarEnderecosCmd,
                   model_->selection_model().size() > 1
                       ? u"Copiar os endereços das abas selecionadas"
                       : u"Copiar os endereços das abas");
    menu_->AddItem(kDescarregarCmd, u"Descarregar os outros espaços");
    menu_->AddSeparator(ui::NORMAL_SEPARATOR);
    // Os mesmos nomes do menu do nome do espaço (TituloDoEspaco).
    menu_->AddItem(kNovo, u"Novo espaço…");
    menu_->AddItem(kConfigurar, u"Editar espaços…");
    menu_->AddItem(kAtalhosCmd, u"Atalhos do teclado…");
    menu_runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::CONTEXT_MENU);
    menu_runner_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(point, gfx::Size()),
                            views::MenuAnchorPosition::kTopLeft, source_type);
  }

  // --- ui::SimpleMenuModel::Delegate ---------------------------------------

  bool IsCommandIdChecked(int command_id) const override {
    const std::optional<std::string> container =
        containers::ContainerDoEspaco(Perfil(), EspacoAtual());
    if (command_id == kSemContainer) {
      return !container;
    }
    const size_t i = command_id - kPrimeiroContainer;
    return container && i < containers_.size() &&
           containers_[i].id == *container;
  }

  void ExecuteCommand(int command_id, int event_flags) override {
    const std::string atual = EspacoAtual();
    switch (command_id) {
      case kNovo:
        NovoEspaco();
        return;
      case kEditar:
        configuracoes::EditarEspaco(browser_, atual, base::DoNothing());
        return;
      case kConfigurar:
        configuracoes::Mostrar(browser_, configuracoes::Aba::kEspacos);
        return;
      case kAtalhosCmd:
        configuracoes::Mostrar(browser_, configuracoes::Aba::kAtalhos);
        return;
      case kFecharAbasCmd:
        FecharAbas();
        return;
      case kFecharRepetidasCmd:
        FecharRepetidas();
        return;
      case kCopiarEnderecosCmd:
        CopiarEnderecos();
        return;
      case kDescarregarCmd:
        DescarregarOutros();
        return;
      case kSemContainer:
        containers::DefinirContainerDoEspaco(Perfil(), atual, "");
        return;
    }
    const size_t i = command_id - kPrimeiroContainer;
    if (i < containers_.size()) {
      containers::DefinirContainerDoEspaco(Perfil(), atual,
                                           containers_[i].id);
    }
  }

  // O grupo do espaço que a janela mostra, pra lateral sem grupo focado
  // (espacos_dados.h, GrupoVisivel).
  std::optional<tab_groups::TabGroupId> GrupoVisivel() const {
    if (espaco_visivel_.empty() || !model_->group_model()) {
      return std::nullopt;
    }
    if (std::optional<tab_groups::TabGroupId> grupo =
            GrupoDoEspaco(espaco_visivel_)) {
      return grupo;
    }
    // O espaço da janela ficou sem abas (a última saiu num arrasto): a
    // lateral fica vazia em vez de mostrar os outros espaços.
    static const tab_groups::TabGroupId nenhum =
        tab_groups::TabGroupId::GenerateNew();
    return nenhum;
  }

  // --- TabStripModelObserver -----------------------------------------------

  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override {
    if (change.type() == TabStripModelChange::kRemoved && !excluindo_.empty()) {
      GarantirDepois();
    }
    if (change.type() == TabStripModelChange::kInserted) {
      if (TabDragController::IsActive()) {
        for (const auto& inserida : change.GetInsert()->contents) {
          if (inserida.tab) {
            chegaram_.push_back(inserida.tab->GetHandle());
          }
        }
      } else if (!SessionRestore::IsRestoring(Perfil())) {
        entrou_aba_ = true;
      }
      GarantirDepois();
    }
    if (selection.active_tab_changed() && selection.new_tab) {
      if (std::optional<tab_groups::TabGroupId> grupo =
              selection.new_tab->GetGroup()) {
        if (std::optional<std::string> espaco =
                EspacoDoGrupo(Perfil(), grupo->ToString())) {
          ultima_aba_[*espaco] = selection.new_tab->GetHandle();
        }
      }
    }
  }

  void OnTabGroupFocusChanged(
      std::optional<tab_groups::TabGroupId> new_focused_group_id,
      std::optional<tab_groups::TabGroupId> old_focused_group_id) override {
    if (new_focused_group_id) {
      if (std::optional<std::string> espaco =
              EspacoDoGrupo(Perfil(), new_focused_group_id->ToString())) {
        // Na sessão voltando, os grupos já chegam ligados aos espaços
        // (containers::LigarGrupoRestaurado) e as abas passam pelo foco uma
        // a uma: não é troca de ninguém.
        const bool restaurando = SessionRestore::IsRestoring(Perfil());
        // O temporário não vira o ativo: janela nova não nasce nele.
        if (!Temporario(*espaco)) {
          if (!restaurando) {
            DefinirAtivo(Perfil(), *espaco);
          }
          espaco_da_pessoa_ = *espaco;
        }
        if (!TabDragController::IsActive()) {
          if (!restaurando && !espaco_visivel_.empty() &&
              espaco_visivel_ != *espaco) {
            AnimarTroca(espaco_visivel_, *espaco);
            // Depois do layout e de a aba do espaço entrar em uso.
            base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
                FROM_HERE, base::BindOnce(&FaixaDeEspacos::AvisarTroca,
                                          weak_factory_.GetWeakPtr(), *espaco,
                                          PraFrente(espaco_visivel_, *espaco)));
          }
          espaco_visivel_ = *espaco;
        }
      }
    } else {
      // Sem espaço não existe: volta a focar um.
      GarantirDepois();
    }
    AtualizarDepois();
  }

  void TabGroupedStateChanged(TabStripModel* tab_strip_model,
                              std::optional<tab_groups::TabGroupId> old_group,
                              std::optional<tab_groups::TabGroupId> new_group,
                              tabs::TabInterface* tab,
                              int index) override {
    if (new_group && EspacoDoGrupo(Perfil(), new_group->ToString())) {
      GravarEspacoNaSessao(tab, *new_group);
    }
  }

  void OnTabGroupAdded(const tab_groups::TabGroupId& group_id) override {
    // Fora de arrasto e da sessão, pode ser o grupo de uma extensão
    // (LigarGruposNovos). Os nossos já nascem ligados a um espaço.
    if (!TabDragController::IsActive() &&
        !SessionRestore::IsRestoring(Perfil())) {
      novos_[group_id] = base::TimeTicks::Now();
    }
    GarantirDepois();
  }

  void OnTabGroupWillBeRemoved(
      const tab_groups::TabGroupId& group_id) override {
    novos_.erase(group_id);
    // A janela inteira fechando: os grupos saem junto, mas continuam dos
    // espaços (a sessão traz eles de volta). Desligar e reabrir o espaço com
    // aba nova aqui estragava o "continuar de onde parou": o espaço em uso
    // voltava só com uma "Nova guia".
    if (model_->closing_all()) {
      return;
    }
    // O espaço está sendo excluído: continua ligado até a última página
    // fechar (ConferirExclusoes), e a janela não o mantém.
    if (Excluindo(group_id)) {
      GarantirDepois();
      return;
    }
    // A última aba do espaço fechou: como no Zen, a janela fica no espaço,
    // com uma aba nova. O temporário vai embora com o grupo
    // (OnTabGroupChanged).
    const bool temporario = GrupoTemporario(Perfil(), group_id.ToString());
    if (model_->GetFocusedGroup() == group_id && model_->count() > 1 &&
        !temporario) {
      if (std::optional<std::string> espaco =
              EspacoDoGrupo(Perfil(), group_id.ToString())) {
        espaco_a_manter_ = *espaco;
      }
    }
    // O temporário (o do Claude) fica ligado até o grupo fechar de verdade
    // (kClosed, no OnTabGroupChanged, que tira o espaço): com uma aba que
    // pede confirmação pra sair (beforeunload), o grupo continua aberto e
    // o espaço também. Antes desligava aqui, o kClosed não achava mais o
    // temporário e o espaço ficava.
    if (!temporario) {
      DesligarGrupo(Perfil(), group_id.ToString());
    }
    GarantirDepois();
  }

  void OnTabGroupChanged(const TabGroupChange& change) override {
    // Grupo de espaço temporário que esvaziou (a extensão fechou as abas ou
    // tirou do grupo, a pessoa fechou; não saiu pra outra janela): o espaço
    // vai junto, mesmo com a janela fechando por ser a última aba dela.
    // Menos com o navegador saindo ou a última janela fechando: a sessão
    // traz o grupo de volta (com id novo: religa pelo título, ver
    // Espaco::titulo_do_grupo), ou a limpeza da partida tira o espaço.
    if (change.type == TabGroupChange::kVisualsChanged) {
      if (const TabGroup* grupo =
              model_->group_model()->GetTabGroup(change.group)) {
        LembrarTitulo(Perfil(), change.group.ToString(),
                      grupo->visual_data()->title());
      }
      return;
    }
    if (change.type != TabGroupChange::kClosed) {
      return;
    }
    if (Excluindo(change.group)) {
      GarantirDepois();
      return;
    }
    const TabGroupChange::CloseChange* fechou = change.GetCloseChange();
    if ((fechou && fechou->reason() == TabGroupChange::TabGroupClosureReason::
                                          kDetachedToAnotherTabstrip) ||
        !GrupoTemporario(Perfil(), change.group.ToString()) ||
        browser_shutdown::IsTryingToQuit()) {
      return;
    }
    if (model_->closing_all() &&
        std::ranges::none_of(Faixas(), [this](const auto& janela) {
          return janela.second != this &&
                 janela.first->GetProfile() == Perfil();
        })) {
      return;
    }
    // A janela mostrava ele: volta pro espaço da pessoa de antes. O kClosed
    // vem antes do aviso da aba que o Chromium ativa no lugar (a vizinha,
    // que pode ser de outro espaço), então anota agora.
    if (EspacoDoGrupo(Perfil(), change.group.ToString()) == espaco_visivel_) {
      voltar_pra_ = EspacoDaPessoa();
    }
    DesligarGrupo(Perfil(), change.group.ToString());
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&FaixaDeEspacos::LimparTemporarios,
                                  Perfil()->GetWeakPtr(), kTentativas));
    GarantirDepois();
  }

  // Espaços temporários sem grupo em nenhuma janela do perfil somem. Não
  // durante a restauração da sessão: os grupos deles ainda vão chegar.
  // Uma vez por perfil, depois da restauração da partida: os grupos que
  // sobraram na pref de janelas que já fecharam.
  static void PodarGruposUmaVez(Profile* perfil) {
    static base::NoDestructor<std::set<base::FilePath>> podados;
    // A anônima tem o mesmo caminho e os grupos dela não ficam gravados.
    if (perfil->IsOffTheRecord() ||
        !podados->insert(perfil->GetPath()).second) {
      return;
    }
    std::set<std::string> vivos;
    for (const auto& [janela, faixa] : Faixas()) {
      if (janela->GetProfile() != perfil || !janela->GetTabStripModel() ||
          !janela->GetTabStripModel()->group_model()) {
        continue;
      }
      for (const tab_groups::TabGroupId& id :
           janela->GetTabStripModel()->group_model()->ListTabGroups()) {
        vivos.insert(id.ToString());
      }
    }
    PodarGrupos(perfil, vivos);
  }

  // `tentativas`: com a sessão ainda voltando ou os grupos salvos ainda
  // carregando, tenta de novo a cada segundo, até esse tanto de vezes (antes
  // desistia e o temporário ficava, bolinha morta, até outro fechar).
  static void LimparTemporarios(base::WeakPtr<Profile> perfil,
                                int tentativas) {
    if (!perfil) {
      return;
    }
    if (SessionRestore::IsRestoring(perfil.get()) ||
        !grupos_salvos::Pronto(perfil.get())) {
      if (tentativas > 0) {
        base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
            FROM_HERE,
            base::BindOnce(&FaixaDeEspacos::LimparTemporarios, perfil,
                           tentativas - 1),
            base::Seconds(1));
      }
      return;
    }
    for (const Espaco& espaco : Todos(perfil.get())) {
      if (!espaco.temporario) {
        continue;
      }
      const bool tem_grupo =
          std::ranges::any_of(Faixas(), [&](const auto& janela) {
            return janela.first->GetProfile() == perfil.get() &&
                   janela.second->GrupoDoEspaco(espaco.id);
          });
      if (!tem_grupo && !ReligarRestaurado(perfil.get(), espaco)) {
        if (DoClaude(espaco)) {
          LembrarTemporarioFechado(perfil.get(), espaco.titulo_do_grupo);
        }
        Remover(perfil.get(), espaco.id);
        fixos::RemoverEspaco(perfil.get(), espaco.id);
      }
    }
  }

  // O título do grupo de um temporário, sem o andamento do Claude, fica no
  // espaço (Espaco::titulo_do_grupo): é por ele que o grupo da sessão
  // restaurada, que volta com id novo, reencontra o espaço.
  static void LembrarTitulo(Profile* perfil,
                            const std::string& grupo,
                            const std::u16string& titulo) {
    const std::optional<std::string> id = EspacoDoGrupo(perfil, grupo);
    if (!id) {
      return;
    }
    std::optional<Espaco> espaco = Get(perfil, *id);
    const std::string sem_status(
        claude::SemStatus(base::UTF16ToUTF8(titulo)));
    if (!espaco || !espaco->temporario || sem_status.empty() ||
        espaco->titulo_do_grupo == sem_status) {
      return;
    }
    espaco->titulo_do_grupo = sem_status;
    espacos::Atualizar(perfil, *espaco);
  }

  // O temporário `espaco`, sem grupo, tem um grupo sem espaço com o título
  // dele em alguma janela (a sessão restaurada: ids novos, a ligação velha
  // não serve): liga os dois. Antes a limpeza da partida apagava o espaço e
  // o grupo virava um espaço da pessoa, com a cor do grupo, em toda janela.
  static bool ReligarRestaurado(Profile* perfil, const Espaco& espaco) {
    if (!espaco.temporario || espaco.titulo_do_grupo.empty()) {
      return false;
    }
    for (const auto& [janela, faixa] : Faixas()) {
      TabStripModel* model = janela->GetTabStripModel();
      if (janela->GetProfile() != perfil || !model ||
          !model->group_model()) {
        continue;
      }
      for (const tab_groups::TabGroupId& id :
           model->group_model()->ListTabGroups()) {
        const tab_groups::TabGroupVisualData* visual =
            model->group_model()->GetTabGroup(id)->visual_data();
        const std::u16string& titulo = visual->title();
        if (!EspacoDoGrupo(perfil, id.ToString()) &&
            !GrupoComCaraDaPessoa(perfil, base::UTF16ToUTF8(titulo),
                                  visual->color()) &&
            claude::SemStatus(base::UTF16ToUTF8(titulo)) ==
                espaco.titulo_do_grupo) {
          LigarGrupo(perfil, id.ToString(), espaco.id);
          if (DoClaude(espaco)) {
            claude::MarcarGrupo(id.ToString());
          }
          return true;
        }
      }
    }
    return false;
  }

  // O título é o nome de um espaço da pessoa (o Norte põe o nome do espaço
  // no grupo dela; o do temporário fica como a extensão deixou).
  static bool NomeDeEspacoDaPessoa(Profile* perfil, const std::string& nome) {
    return !nome.empty() &&
           std::ranges::any_of(Todos(perfil), [&nome](const Espaco& espaco) {
             return !espaco.temporario &&
                    (espaco.nome == nome ||
                     base::UTF16ToUTF8(Titulo(espaco)) == nome);
           });
  }

  // O grupo restaurado é de um espaço da pessoa: o nome dela e a cor dela
  // (o AplicarVisual pinta o grupo da pessoa com a cor do espaço). Um grupo
  // do Claude cuja sessão tem o nome de um espaço da pessoa tem a cor da
  // sessão, e volta pro temporário dele.
  static bool GrupoComCaraDaPessoa(Profile* perfil,
                                   const std::string& nome,
                                   tab_groups::TabGroupColorId cor) {
    return !nome.empty() &&
           std::ranges::any_of(Todos(perfil), [&](const Espaco& espaco) {
             return !espaco.temporario &&
                    (espaco.nome == nome ||
                     base::UTF16ToUTF8(Titulo(espaco)) == nome) &&
                    CorDoGrupo(espaco.cor) == cor;
           });
  }

  // O temporário sem grupo em janela nenhuma que tinha esse título de grupo.
  std::optional<Espaco> TemporarioPeloTitulo(
      const std::string& titulo,
      tab_groups::TabGroupColorId cor) const {
    const std::string sem_status(claude::SemStatus(titulo));
    if (sem_status.empty() || GrupoComCaraDaPessoa(Perfil(), titulo, cor)) {
      return std::nullopt;
    }
    for (const Espaco& espaco : Todos(Perfil())) {
      if (espaco.temporario && espaco.titulo_do_grupo == sem_status &&
          std::ranges::none_of(Faixas(), [&](const auto& janela) {
            return janela.first->GetProfile() == Perfil() &&
                   janela.second->GrupoDoEspaco(espaco.id);
          })) {
        return espaco;
      }
    }
    return std::nullopt;
  }

 private:
  Profile* Perfil() const { return browser_->GetProfile(); }

  std::optional<tab_groups::TabGroupId> GrupoDoEspaco(
      const std::string& espaco) const {
    if (!model_->group_model()) {
      return std::nullopt;
    }
    for (const tab_groups::TabGroupId& id :
         model_->group_model()->ListTabGroups()) {
      if (EspacoDoGrupo(Perfil(), id.ToString()) == espaco) {
        return id;
      }
    }
    return std::nullopt;
  }

  bool Temporario(const std::string& espaco) const {
    std::optional<Espaco> dados = Get(Perfil(), espaco);
    return dados && dados->temporario;
  }

  // O temporário do Claude (LigarTemporario: laranja dele), sem depender do
  // nome.
  static bool DoClaude(const Espaco& espaco) {
    return espaco.temporario && espaco.cor == claude::kCor;
  }

  std::string EspacoAtual() const {
    if (std::optional<tab_groups::TabGroupId> grupo =
            model_->GetFocusedGroup()) {
      if (std::optional<std::string> espaco =
              EspacoDoGrupo(Perfil(), grupo->ToString())) {
        return *espaco;
      }
    }
    return EspacoDaJanela();
  }

  // O espaço que esta janela mostra (o Chromium tira o foco do grupo a cada
  // aba inserida sem grupo). O Ativo é do perfil inteiro, o último usado em
  // qualquer janela: só vale pra janela que ainda não entrou em nenhum.
  std::string EspacoDaJanela() const {
    if (!espaco_visivel_.empty() && Get(Perfil(), espaco_visivel_)) {
      return espaco_visivel_;
    }
    return Ativo(Perfil());
  }

  // O espaço da pessoa nesta janela: o que ela mostra ou, com o temporário
  // (o do Claude) na tela ou recém-fechado, o último da pessoa que esta
  // janela mostrou. O Ativo é de qualquer janela: fica por último.
  std::string EspacoDaPessoa() const {
    if (!espaco_visivel_.empty() && !Temporario(espaco_visivel_) &&
        Get(Perfil(), espaco_visivel_)) {
      return espaco_visivel_;
    }
    if (!espaco_da_pessoa_.empty() && !Temporario(espaco_da_pessoa_) &&
        Get(Perfil(), espaco_da_pessoa_)) {
      return espaco_da_pessoa_;
    }
    return Ativo(Perfil());
  }

  void Ligar(const tab_groups::TabGroupId& grupo, const std::string& espaco) {
    LigarGrupo(Perfil(), grupo.ToString(), espaco);
    AplicarVisual(grupo, espaco);
    if (!model_->group_model()->ContainsTabGroup(grupo)) {
      return;
    }
    const gfx::Range faixa =
        model_->group_model()->GetTabGroup(grupo)->ListTabs();
    for (size_t i = faixa.start(); i < faixa.end(); ++i) {
      GravarEspacoNaSessao(model_->GetTabAtIndex(static_cast<int>(i)), grupo);
    }
  }

  // O espaço vai com a aba na sessão gravada: os grupos voltam com id novo, e
  // é por ele que cada um reencontra o espaço (containers.h). Vazio apaga o
  // de antes: a aba foi pro grupo de um temporário.
  void GravarEspacoNaSessao(tabs::TabInterface* aba,
                            const tab_groups::TabGroupId& grupo) {
    if (SessionService* sessao =
            SessionServiceFactory::GetForProfileIfExisting(Perfil())) {
      sessao->AddTabExtraData(
          browser_->GetSessionID(),
          sessions::SessionTabHelper::IdForTab(aba->GetContents()),
          containers::kSessaoEspacoKey,
          containers::EspacoParaSessao(Perfil(), grupo.ToString())
              .value_or(std::string()));
    }
  }

  // --- Exclusão do espaço ---------------------------------------------------

  // As abas do espaço nesta janela quando a exclusão começou.
  struct Exclusao {
    tab_groups::TabGroupId grupo;
    std::vector<tabs::TabHandle> abas;
  };

  bool Excluindo(const tab_groups::TabGroupId& grupo) const {
    return std::ranges::any_of(excluindo_, [&grupo](const auto& exclusao) {
      return exclusao.second.grupo == grupo;
    });
  }

  // As exclusões que esperavam uma página fechar.
  void ConferirExclusoes() {
    // Fechar e concluir mexem no mapa.
    std::vector<std::string> ids;
    for (const auto& [espaco, exclusao] : excluindo_) {
      ids.push_back(espaco);
    }
    for (const std::string& espaco : ids) {
      const auto it = excluindo_.find(espaco);
      if (it == excluindo_.end()) {
        continue;
      }
      std::vector<int> abertas;
      for (const tabs::TabHandle& handle : it->second.abas) {
        tabs::TabInterface* aba = handle.Get();
        const int index =
            aba ? model_->GetIndexOfTab(aba) : TabStripModel::kNoTab;
        if (index != TabStripModel::kNoTab && !model_->IsTabPinned(index)) {
          abertas.push_back(index);
        }
      }
      const bool tem_grupo =
          model_->group_model()->ContainsTabGroup(it->second.grupo);
      if (tem_grupo && !abertas.empty()) {
        continue;  // Falta a resposta de alguma página.
      }
      const bool fechou_alguma = abertas.size() < it->second.abas.size();
      excluindo_.erase(it);
      if (!abertas.empty()) {
        // O Chromium desfaz o grupo quando a pessoa fica na página.
        DesistirDaExclusao(espaco, std::move(abertas), fechou_alguma);
        continue;
      }
      // Com a janela no espaço (o "Sair do site?" traz a página pra frente), a
      // última aba que fecha deixa uma nova no lugar: fecha essa também.
      if (tem_grupo) {
        FecharEspaco(espaco);
      }
      ConcluirExclusao(Perfil(), espaco);
    }
  }

  // A pessoa ficou numa página do espaço: ele continua, com as abas que
  // sobraram, em todas as janelas.
  void DesistirDaExclusao(const std::string& espaco,
                          std::vector<int> abas,
                          bool fechou_alguma) {
    for (const auto& [janela, faixa] : Faixas()) {
      if (janela->GetProfile() == Perfil()) {
        faixa->excluindo_.erase(espaco);
      }
    }
    if (!Get(Perfil(), espaco)) {
      return;
    }
    std::ranges::sort(abas);
    const bool em_uso = std::ranges::contains(abas, model_->active_index());
    std::optional<tab_groups::TabGroupId> grupo = GrupoDoEspaco(espaco);
    if (grupo) {
      MoverParaGrupo(Abas(abas), *grupo, /*no_fim=*/true);
    } else {
      grupo = model_->AddToNewGroup(abas);
      Ligar(*grupo, espaco);
    }
    if (em_uso) {
      model_->EnterFocusMode(*grupo);
    }
    desfazer::Avisar(browser_,
                     fechou_alguma
                         ? u"O espaço continua. Ctrl+Shift+T traz as abas que "
                           u"fecharam"
                         : u"O espaço continua: uma página ficou aberta");
  }

  void AplicarVisual(const tab_groups::TabGroupId& grupo,
                     const std::string& espaco) {
    std::optional<Espaco> dados = Get(Perfil(), espaco);
    const TabGroup* tab_group = model_->group_model()->GetTabGroup(grupo);
    // O grupo do temporário é da extensão: a do Claude troca o título pelo
    // nome da sessão e o andamento (⌛ 🔔 ✅) e, se acha outro título, larga
    // o grupo e abre outro (o segundo espaço, de outra cor). O espaço tem o
    // nome e a cor dele; o grupo fica como a extensão deixou.
    if (!dados || dados->temporario || !tab_group) {
      return;
    }
    const tab_groups::TabGroupVisualData visual(Titulo(*dados),
                                                CorDoGrupo(dados->cor));
    if (tab_group->visual_data()->title() != visual.title() ||
        tab_group->visual_data()->color() != visual.color()) {
      model_->ChangeTabGroupVisuals(grupo, visual, /*is_customized=*/true);
    }
  }

  // Primeira aba de um espaço que ainda não tem grupo nesta janela: abre a
  // aba (no container do espaço), põe num grupo novo ligado ao espaço e foca.
  void CriarAbaNoEspaco(const std::string& espaco, const GURL& url) {
    content::WebContents* aba = nullptr;
    {
      containers::EspacoPendente pendente(browser_, espaco);
      NavigateParams params(browser_, url, ui::PAGE_TRANSITION_AUTO_TOPLEVEL);
      params.disposition = WindowOpenDisposition::kNewBackgroundTab;
      Navigate(&params);
      aba = params.navigated_or_inserted_contents;
    }
    const int index = aba ? model_->GetIndexOfWebContents(aba)
                          : TabStripModel::kNoTab;
    if (index == TabStripModel::kNoTab) {
      return;
    }
    const tab_groups::TabGroupId grupo = model_->AddToNewGroup({index});
    Ligar(grupo, espaco);
    model_->EnterFocusMode(grupo);
    model_->ActivateTabAt(model_->GetIndexOfWebContents(aba));
  }

  void GarantirDepois() {
    if (garantia_pendente_) {
      return;
    }
    garantia_pendente_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&FaixaDeEspacos::Garantir,
                                  weak_factory_.GetWeakPtr()));
  }

  void GarantirEm(base::TimeDelta espera) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
        FROM_HERE,
        base::BindOnce(&FaixaDeEspacos::GarantirDepois,
                       weak_factory_.GetWeakPtr()),
        espera);
  }

  // Grupo que nasceu agora sem espaço, fora de arrasto e da sessão: é de uma
  // extensão, e vira um espaço temporário só dele, nesta janela, que some
  // quando o grupo fechar. O da extensão do Claude se sabe na hora
  // (claude::GrupoDoClaude, marcado no chrome.tabs.group): ela dá o nome
  // "Claude" noutra chamada e logo troca pelo da sessão, com outra cor; e se
  // perde o grupo, abre outro. Os das outras extensões: sem nome, espera um
  // pouco sem mexer em nada da janela (senão ela voltava pro espaço de onde a
  // aba saiu, com uma aba nova); nunca ganhou nome, segue a regra de sempre
  // (vai pro espaço atual). Devolve false enquanto espera.
  bool LigarGruposNovos() {
    Profile* perfil = Perfil();
    const base::TimeTicks agora = base::TimeTicks::Now();
    for (auto it = novos_.begin(); it != novos_.end();) {
      const tab_groups::TabGroupId id = it->first;
      if (!model_->group_model()->ContainsTabGroup(id) ||
          EspacoDoGrupo(perfil, id.ToString())) {
        it = novos_.erase(it);
        continue;
      }
      const TabGroup* grupo = model_->group_model()->GetTabGroup(id);
      const std::u16string nome = grupo->visual_data()->title();
      // Marcado no chrome.tabs.group, ou com nome do Claude que não é o de
      // um espaço da pessoa (a pessoa pode ter um espaço "Claude…").
      const bool do_claude =
          claude::GrupoDoClaude(id.ToString()) ||
          (claude::NomeDoClaude(base::UTF16ToUTF8(nome)) &&
           !NomeDeEspacoDaPessoa(perfil, base::UTF16ToUTF8(nome)));
      if (nome.empty() && !do_claude) {
        const base::TimeDelta idade = agora - it->second;
        if (idade < kEsperaPeloNome) {
          GarantirEm(kEsperaPeloNome - idade);
          return false;
        }
        it = novos_.erase(it);
        continue;
      }
      it = novos_.erase(it);
      // Nome de um espaço da pessoa (grupo reaberto, aba movida de outra
      // janela): fica com a regra de sempre, que junta no espaço. Nunca num
      // temporário: cada grupo de extensão é o espaço dele, na janela dele.
      if (!do_claude && EspacoDaPessoaPeloNome(base::UTF16ToUTF8(nome))) {
        continue;
      }
      LigarTemporario(id, do_claude);
    }
    return true;
  }

  // O espaço da pessoa (não temporário) com esse nome.
  std::optional<std::string> EspacoDaPessoaPeloNome(
      const std::string& nome) const {
    if (nome.empty()) {
      return std::nullopt;
    }
    for (const Espaco& existente : Todos(Perfil())) {
      if (!existente.temporario &&
          (existente.nome == nome ||
           base::UTF16ToUTF8(Titulo(existente)) == nome)) {
        return existente.id;
      }
    }
    return std::nullopt;
  }

  // Um espaço temporário só do grupo `id`, nesta janela. O do Claude se chama
  // "Claude", no laranja dele (sempre: o grupo muda de nome e de cor com a
  // sessão), e no container das abas que ele abriu (o escolhido pra ele, ou o
  // do espaço de onde a aba veio), pra uma aba nova nele cair no mesmo lugar.
  void LigarTemporario(const tab_groups::TabGroupId& id, bool do_claude) {
    const TabGroup* grupo = model_->group_model()->GetTabGroup(id);
    if (!grupo) {
      return;
    }
    std::string container;
    if (do_claude) {
      // Reaberto depois (Ctrl+Shift+T, janela fechada), volta com o mesmo
      // id: é o do Claude de novo, não um espaço da pessoa.
      claude::MarcarGrupo(id.ToString());
      for (int i = 0; i < model_->count(); ++i) {
        if (model_->GetTabGroupForTab(i) == id) {
          container =
              containers::IdForWebContents(model_->GetWebContentsAt(i))
                  .value_or(std::string());
          break;
        }
      }
    }
    const Espaco espaco = Criar(
        Perfil(),
        do_claude ? "Claude" : base::UTF16ToUTF8(grupo->visual_data()->title()),
        "",
        do_claude ? std::string(claude::kCor)
                  : CorDaPaleta(grupo->visual_data()->color()),
        container, /*temporario=*/true);
    Ligar(id, espaco.id);
    LembrarTitulo(Perfil(), id.ToString(), grupo->visual_data()->title());
    // A aba em uso está nele (a janela que a extensão abriu): a janela
    // mostra o espaço novo.
    if (model_->active_index() != TabStripModel::kNoTab &&
        model_->GetTabGroupForTab(model_->active_index()) == id) {
      model_->EnterFocusMode(id);
      espaco_visivel_ = espaco.id;
      espaco_a_manter_.clear();
    }
  }

  // Regras da janela: todo grupo é de um espaço, toda aba solta (não fixada)
  // entra no espaço atual e sempre tem um espaço focado.
  // Move as abas pro grupo `destino`, uma de cada vez. O AddToExistingGroup
  // do Chromium dá CHECK se o destino ou o grupo em que a aba está não existe
  // no modelo, e mover uma aba pode fechar o grupo de onde ela saiu e mudar a
  // posição das outras: a posição é recalculada a cada aba, e a que está num
  // grupo que o modelo não tem fica onde está. Em 23/10/2026 (KDE, com uma
  // janela nova nascendo de um arrasto) o navegador caiu nesse CHECK no meio
  // do Garantir, levando as abas que chegaram de outra janela.
  void MoverParaGrupo(const std::vector<tabs::TabHandle>& abas,
                      const tab_groups::TabGroupId& destino,
                      bool no_fim) {
    for (const tabs::TabHandle& handle : abas) {
      TabGroupModel* grupos = model_->group_model();
      if (!grupos || !grupos->ContainsTabGroup(destino)) {
        return;
      }
      tabs::TabInterface* aba = handle.Get();
      const int index =
          aba ? model_->GetIndexOfTab(aba) : TabStripModel::kNoTab;
      if (index == TabStripModel::kNoTab || model_->IsTabPinned(index)) {
        continue;
      }
      const std::optional<tab_groups::TabGroupId> atual = aba->GetGroup();
      if (atual == destino ||
          (atual && !grupos->ContainsTabGroup(*atual)) ||
          model_->GetTabGroupForTab(index) != atual) {
        continue;
      }
      model_->AddToExistingGroup({index}, destino, no_fim);
    }
  }

  std::vector<tabs::TabHandle> Abas(const std::vector<int>& indices) const {
    std::vector<tabs::TabHandle> abas;
    for (int index : indices) {
      if (tabs::TabInterface* aba = model_->GetTabAtIndex(index)) {
        abas.push_back(aba->GetHandle());
      }
    }
    return abas;
  }

  void Garantir() {
    garantia_pendente_ = false;
    // Com uma aba sendo arrastada (pra fora, pra outra janela), mexer nos
    // grupos confunde o arrasto do Chromium: a aba da janela nova entrava no
    // grupo do espaço no meio do arrasto, e a janela travava ou o navegador
    // caía (CHECK ao mover um grupo pra dentro de outro). Espera acabar.
    if (TabDragController::IsActive()) {
      garantia_pendente_ = true;
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
          FROM_HERE,
          base::BindOnce(&FaixaDeEspacos::Garantir,
                         weak_factory_.GetWeakPtr()),
          base::Milliseconds(150));
      return;
    }
    if (!model_->group_model() || model_->empty() || model_->closing_all()) {
      return;
    }
    Profile* perfil = Perfil();

    ConferirExclusoes();
    if (!LigarGruposNovos()) {
      return;
    }
    // Temporários que sobraram de antes (o navegador fechou com o grupo
    // aberto e a sessão não voltou).
    if (!limpou_temporarios_ && !SessionRestore::IsRestoring(perfil) &&
        grupos_salvos::Pronto(perfil)) {
      limpou_temporarios_ = true;
      LimparTemporarios(perfil->GetWeakPtr(), /*tentativas=*/0);
      PodarGruposUmaVez(perfil);
      // Na sessão voltando, a troca de espaço não marca o ativo.
      if (GetWidget() && GetWidget()->IsActive()) {
        LembrarEspacoAtivo();
      }
    }

    // A última aba de um espaço fechou: reabre o espaço com aba nova.
    if (!espaco_a_manter_.empty()) {
      const std::string espaco = std::move(espaco_a_manter_);
      espaco_a_manter_.clear();
      if (Get(perfil, espaco) && !GrupoDoEspaco(espaco)) {
        Focar(espaco);
      }
    }
    // A última aba do espaço que a janela mostra saiu num arrasto (pra outra
    // janela ou uma nova): a janela fica nele, com uma aba nova, em vez de
    // pular pro espaço da aba que o Chromium ativou. O temporário sem grupo
    // acabou: a janela vai pro espaço da aba ativa.
    // Com a aba ativa solta (a janela que a extensão abriu: o Norte pôs a aba
    // no espaço da pessoa e a extensão tirou, pra agrupar na dela) não recria:
    // as soltas, mais abaixo, refazem o grupo com ela, sem uma "Nova guia"
    // que segurava a janela e às vezes fechava a aba da extensão.
    const bool ativa_solta =
        model_->active_index() != TabStripModel::kNoTab &&
        !model_->IsTabPinned(model_->active_index()) &&
        !model_->GetTabGroupForTab(model_->active_index());
    if (!espaco_visivel_.empty() && !GrupoDoEspaco(espaco_visivel_)) {
      if (Temporario(espaco_visivel_)) {
        espaco_visivel_.clear();
      } else if (Get(perfil, espaco_visivel_) && !ativa_solta) {
        Focar(espaco_visivel_);
      }
    }

    // Grupo sem espaço (sessão antiga, grupo vindo de outra janela): vira o
    // espaço do mesmo nome, ou um espaço novo com o nome e a cor dele.
    for (const tab_groups::TabGroupId& id :
         model_->group_model()->ListTabGroups()) {
      if (!model_->group_model()->ContainsTabGroup(id) ||
          EspacoDoGrupo(perfil, id.ToString())) {
        continue;
      }
      const TabGroup* grupo = model_->group_model()->GetTabGroup(id);
      const std::string nome =
          base::UTF16ToUTF8(grupo->visual_data()->title());
      // O grupo do Claude que voltou sem a ligação (Ctrl+Shift+T, reabrir a
      // janela fechada): de novo o espaço temporário dele, nesta janela.
      // Antes virava um espaço da pessoa "Claude", que não fechava mais e
      // engolia pelo nome todo grupo do Claude depois.
      if (claude::GrupoDoClaude(id.ToString())) {
        LigarTemporario(id, /*do_claude=*/true);
        continue;
      }
      // O grupo de um temporário que a sessão restaurada trouxe (id novo):
      // volta pro espaço dele, só nesta janela. (O TemporarioPeloTitulo não
      // pega título que é nome de espaço da pessoa: esse é o grupo dela.)
      if (std::optional<Espaco> temporario =
              TemporarioPeloTitulo(nome, grupo->visual_data()->color())) {
        Ligar(id, temporario->id);
        if (DoClaude(*temporario)) {
          claude::MarcarGrupo(id.ToString());
        }
        continue;
      }
      std::optional<std::string> espaco = EspacoDaPessoaPeloNome(nome);
      // Do Claude sem espaço que o espere: o nome ("Claude…"), o andamento
      // na frente (⌛ 🔔 ✅, só ele põe) ou o título de um espaço dele que
      // fechou com o grupo ainda na sessão gravada.
      if (!espaco &&
          (claude::NomeDoClaude(nome) || claude::ComStatus(nome) ||
           EsquecerTemporarioFechado(perfil,
                                     std::string(claude::SemStatus(nome))))) {
        LigarTemporario(id, /*do_claude=*/true);
        continue;
      }
      // Grupo sem nome (aba solta de outra janela, sessão antiga): é do
      // espaço atual.
      if (!espaco && nome.empty()) {
        const std::string atual = EspacoAtual();
        espaco = Temporario(atual) ? EspacoDaPessoa() : atual;
      }
      // O espaço já tem grupo nesta janela: junta as abas nele.
      if (espaco) {
        if (std::optional<tab_groups::TabGroupId> existente =
                GrupoDoEspaco(*espaco);
            existente && *existente != id) {
          std::vector<int> abas;
          for (int i = 0; i < model_->count(); ++i) {
            if (model_->GetTabGroupForTab(i) == id) {
              abas.push_back(i);
            }
          }
          MoverParaGrupo(Abas(abas), *existente, /*no_fim=*/true);
          GarantirDepois();
          continue;
        }
      }
      if (!espaco) {
        // Versão antiga: o container era do grupo.
        const std::string* container =
            perfil->GetPrefs()
                ->GetDict(containers::kEspacosPref)
                .FindString(id.ToString());
        espaco = Criar(perfil, nome.empty() ? "Espaço" : nome, "",
                       CorDaPaleta(grupo->visual_data()->color()),
                       container ? *container : "")
                     .id;
      }
      Ligar(id, *espaco);
    }

    // Abas arrastadas de outra janela pra esta: entram no espaço que esta
    // janela mostra (onde foram soltas), sem trazer o espaço delas junto. O
    // container é da aba e vai com ela.
    if (!chegaram_.empty()) {
      const std::vector<tabs::TabHandle> chegaram = std::move(chegaram_);
      chegaram_.clear();
      std::vector<int> mover;
      tabs::TabHandle ativa;
      for (const tabs::TabHandle& handle : chegaram) {
        tabs::TabInterface* aba = handle.Get();
        const int index =
            aba ? model_->GetIndexOfTab(aba) : TabStripModel::kNoTab;
        if (espaco_visivel_.empty() || index == TabStripModel::kNoTab ||
            model_->IsTabPinned(index)) {
          continue;
        }
        const std::optional<tab_groups::TabGroupId> grupo = aba->GetGroup();
        if (grupo &&
            EspacoDoGrupo(perfil, grupo->ToString()) == espaco_visivel_) {
          continue;
        }
        // O arrasto é de qualquer janela (TabDragController::IsActive): a aba
        // que a extensão abriu e agrupou no meio dele não chegou arrastada.
        // Tirar do grupo dela fazia a extensão largar o grupo e abrir outro.
        if (grupo && GrupoTemporario(perfil, grupo->ToString())) {
          continue;
        }
        mover.push_back(index);
        if (aba == model_->GetActiveTab()) {
          ativa = aba->GetHandle();
        }
      }
      if (!mover.empty()) {
        std::ranges::sort(mover);
        if (std::optional<tab_groups::TabGroupId> destino =
                GrupoDoEspaco(espaco_visivel_)) {
          // Foco antes: o grupo de onde elas saem some, e sumir o grupo
          // focado reabria o espaço dele (espaco_a_manter_).
          const std::vector<tabs::TabHandle> abas = Abas(mover);
          model_->EnterFocusMode(*destino);
          MoverParaGrupo(abas, *destino, /*no_fim=*/false);
        } else {
          const tab_groups::TabGroupId novo = model_->AddToNewGroup(mover);
          Ligar(novo, espaco_visivel_);
          model_->EnterFocusMode(novo);
        }
        espaco_a_manter_.clear();
        if (tabs::TabInterface* aba = ativa.Get()) {
          if (const int index = model_->GetIndexOfTab(aba);
              index != TabStripModel::kNoTab) {
            model_->ActivateTabAt(index);
          }
        }
      }
    }

    // Dois grupos do mesmo espaço na janela: a aba que saiu pra outra janela
    // voltou com o grupo de lá. O foco ficava no grupo que chegou (só com
    // ela) e as outras abas do espaço sumiam da lateral. Junta no grupo com
    // mais abas; as que chegaram entram onde foram soltas (antes ou depois).
    std::map<std::string, std::vector<tab_groups::TabGroupId>> por_espaco;
    for (const tab_groups::TabGroupId& id :
         model_->group_model()->ListTabGroups()) {
      if (std::optional<std::string> espaco =
              EspacoDoGrupo(perfil, id.ToString())) {
        por_espaco[*espaco].push_back(id);
      }
    }
    for (const auto& [espaco, grupos] : por_espaco) {
      if (grupos.size() < 2) {
        continue;
      }
      if (!grupos_salvos::Pronto(perfil)) {
        // Sessão restaurando: espera o serviço de grupos salvos carregar.
        base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
            FROM_HERE,
            base::BindOnce(&FaixaDeEspacos::GarantirDepois,
                           weak_factory_.GetWeakPtr()),
            base::Milliseconds(300));
        break;
      }
      const std::optional<tab_groups::TabGroupId> focado =
          model_->GetFocusedGroup();
      const tab_groups::TabGroupId fica = *std::ranges::max_element(
          grupos, {}, [this](const tab_groups::TabGroupId& grupo) {
            return model_->group_model()->GetTabGroup(grupo)->tab_count();
          });
      for (const tab_groups::TabGroupId& grupo : grupos) {
        if (grupo == fica || !model_->group_model()->ContainsTabGroup(grupo)) {
          continue;
        }
        const gfx::Range faixa =
            model_->group_model()->GetTabGroup(grupo)->ListTabs();
        std::vector<int> abas;
        for (size_t i = faixa.start(); i < faixa.end(); ++i) {
          abas.push_back(static_cast<int>(i));
        }
        MoverParaGrupo(Abas(abas), fica, /*no_fim=*/false);
      }
      if (focado && std::ranges::find(grupos, *focado) != grupos.end()) {
        model_->EnterFocusMode(fica);
      }
    }

    // Abas soltas -> espaço atual.
    std::vector<int> soltas;
    for (int i = 0; i < model_->count(); ++i) {
      if (!model_->IsTabPinned(i) && !model_->GetTabGroupForTab(i)) {
        soltas.push_back(i);
      }
    }
    if (!soltas.empty()) {
      // Nunca pro grupo de um temporário: aba solta com o do Claude na tela
      // é a que a extensão tirou do grupo dela (ou uma aba nova da pessoa), e
      // devolver segurava o espaço do Claude aberto depois que ele fechava
      // as abas dele. Vai pro espaço da pessoa nesta janela.
      std::optional<tab_groups::TabGroupId> alvo = model_->GetFocusedGroup();
      if (alvo && GrupoTemporario(perfil, alvo->ToString())) {
        alvo.reset();
      }
      if (!alvo) {
        alvo = GrupoDoEspaco(EspacoDaPessoa());
      }
      if (alvo && !model_->group_model()->ContainsTabGroup(*alvo)) {
        alvo.reset();
      }
      if (alvo) {
        MoverParaGrupo(Abas(soltas), *alvo, /*no_fim=*/true);
      } else {
        const tab_groups::TabGroupId novo = model_->AddToNewGroup(soltas);
        Ligar(novo, EspacoDaPessoa());
      }
    }

    // Sempre um espaço focado: o da aba ativa, senão o último usado, senão o
    // primeiro grupo.
    if (!model_->GetFocusedGroup()) {
      std::optional<tab_groups::TabGroupId> foco;
      if (model_->active_index() != TabStripModel::kNoTab) {
        foco = model_->GetTabGroupForTab(model_->active_index());
      }
      if (!foco) {
        foco = GrupoDoEspaco(EspacoDaJanela());
      }
      if (!foco && !model_->group_model()->ListTabGroups().empty()) {
        foco = model_->group_model()->ListTabGroups().front();
      }
      if (foco) {
        model_->EnterFocusMode(*foco);
      }
    }

    // O espaço do Claude que a janela mostrava fechou: o Chromium ativou a
    // aba vizinha, que pode ser de outro espaço da pessoa; a janela volta pro
    // que ela mostrava antes do Claude.
    if (!voltar_pra_.empty()) {
      const std::string alvo = std::move(voltar_pra_);
      voltar_pra_.clear();
      if (Get(perfil, alvo) && !Temporario(alvo) && EspacoAtual() != alvo) {
        Focar(alvo);
      }
    }

    for (const tab_groups::TabGroupId& id :
         model_->group_model()->ListTabGroups()) {
      if (std::optional<std::string> espaco =
              EspacoDoGrupo(perfil, id.ToString())) {
        AplicarVisual(id, *espaco);
      }
    }
    if (espaco_visivel_.empty() && model_->GetFocusedGroup()) {
      espaco_visivel_ = EspacoAtual();
    }
    if (!espaco_visivel_.empty() && !Temporario(espaco_visivel_)) {
      espaco_da_pessoa_ = espaco_visivel_;
    }
    if (std::exchange(entrou_aba_, false)) {
      FecharNovasGuiasVazias();
    }
    Atualizar();
  }

  // Uma aba entrou no espaço (Ctrl+Shift+T, link, aba nova): as "Nova guia"
  // vazias que sobraram nele (a que entra quando a última aba fecha, outra
  // reaberta) saem, menos a ativa. Sem guardar no Ctrl+Shift+T.
  void FecharNovasGuiasVazias() {
    const std::optional<tab_groups::TabGroupId> grupo =
        model_->GetFocusedGroup();
    // As abas do temporário são da extensão (a do Claude abre as dela numa
    // nova guia e navega depois).
    if (!grupo || !model_->group_model()->ContainsTabGroup(*grupo) ||
        GrupoTemporario(Perfil(), grupo->ToString())) {
      return;
    }
    const gfx::Range faixa =
        model_->group_model()->GetTabGroup(*grupo)->ListTabs();
    if (faixa.length() < 2) {
      return;
    }
    std::vector<content::WebContents*> vazias;
    for (size_t i = faixa.start(); i < faixa.end(); ++i) {
      content::WebContents* aba = model_->GetWebContentsAt(static_cast<int>(i));
      // A metade de uma divisão (Ctrl+Alt+V/H na Nova guia) fica.
      tabs::TabInterface* tab = model_->GetTabAtIndex(static_cast<int>(i));
      if (aba && aba != model_->GetActiveWebContents() && !aba->IsLoading() &&
          !(tab && tab->IsSplit()) && NovaGuiaSemUso(aba)) {
        vazias.push_back(aba);
      }
    }
    for (content::WebContents* aba : vazias) {
      const int index = model_->GetIndexOfWebContents(aba);
      if (index != TabStripModel::kNoTab) {
        model_->CloseWebContentsAt(index, TabCloseTypes::CLOSE_NONE);
      }
    }
  }

  void QuandoListaMudar() {
    // Espaço apagado: os grupos dele ficam soltos e o Garantir religa.
    GarantirDepois();
    AtualizarDepois();
    // O container do espaço pode ter mudado.
    RepintarAbasDepois();
  }

  void RepintarAbasDepois() {
    if (repintura_pendente_) {
      return;
    }
    repintura_pendente_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&FaixaDeEspacos::RepintarAbas,
                                  weak_factory_.GetWeakPtr()));
  }

  void RepintarAbas() {
    repintura_pendente_ = false;
    if (views::View* lista = ListaDeAbas()) {
      Repintar(lista);
    }
  }

  static void Repintar(views::View* raiz) {
    if (views::IsViewClass<TabView>(raiz)) {
      raiz->SchedulePaint();
      return;
    }
    for (views::View* filho : raiz->children()) {
      Repintar(filho);
    }
  }

  // Trocou de espaço: o aviso de abas fechadas era do espaço que saiu, e com
  // a lateral escondida o letreiro diz qual entrou.
  void AvisarTroca(const std::string& espaco, bool pra_frente) {
    if (espaco_visivel_ != espaco || model_->closing_all()) {
      return;  // Já é outro: vale o aviso dele.
    }
    desfazer::Dispensar(browser_);
    if (const std::optional<Espaco> dados = Get(Perfil(), espaco)) {
      letreiro::Mostrar(browser_, lateral_, *dados, pra_frente);
    }
  }

  void RegistrarAtalhos() {
    views::FocusManager* foco = GetFocusManager();
    if (!foco) {
      return;
    }
    foco->UnregisterAccelerators(this);
    acoes_.clear();
    for (const Atalho& atalho : Atalhos()) {
      if (anonima_ && AcaoDeEspaco(atalho.acao)) {
        continue;
      }
      if (std::optional<ui::Accelerator> tecla =
              atalhos::Ler(AtalhoDe(Perfil(), atalho.acao))) {
        acoes_[*tecla] = atalho.acao;
        foco->RegisterAccelerator(*tecla,
                                  ui::AcceleratorManager::kHighPriority, this);
      }
    }
  }

  void GirarPelaRodinha(bool pra_frente) {
    const base::TimeTicks agora = base::TimeTicks::Now();
    if (agora - ultima_rodinha_ < kIntervaloRodinha) {
      return;
    }
    ultima_rodinha_ = agora;
    Girar(pra_frente);
  }

  // Os avisos do modelo chegam no meio das mudanças: redesenha depois.
  void AtualizarDepois() {
    if (atualizacao_pendente_) {
      return;
    }
    atualizacao_pendente_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&FaixaDeEspacos::Atualizar,
                                  weak_factory_.GetWeakPtr()));
  }

  // Cor do espaço da janela pra moldura e a lateral (CorDaJanela, lida no
  // BrowserWidget::GetColorProviderKey a cada cor pedida). A do Chromium (cor
  // do grupo focado) só vem na troca de foco com a lateral já montada: na
  // abertura da janela não vinha, e a janela ficava na cor neutra.
  std::optional<SkColor> CalcularTom() const {
    if (model_->GetFocusedGroup()) {
      if (std::optional<Espaco> espaco = Get(Perfil(), EspacoAtual())) {
        return containers::Cor(espaco->cor);
      }
    }
    return std::nullopt;
  }

  void AtualizarTom() {
    const std::optional<SkColor> cor = CalcularTom();
    grupo_do_tom_ = model_->GetFocusedGroup();
    if (tom_ == cor) {
      return;
    }
    tom_ = cor;
    views::Widget* janela =
        GetWidget() ? GetWidget()->GetTopLevelWidget() : nullptr;
    if (!janela) {
      return;
    }
    // Como o Chromium faz na troca de foco do grupo: troca o tema e repinta
    // a moldura (que pinta o vidro atrás da lateral).
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(
                       [](base::WeakPtr<views::Widget> janela) {
                         if (!janela) {
                           return;
                         }
                         janela->ScheduleThemeChanged();
                         if (janela->non_client_view() &&
                             janela->non_client_view()->frame_view()) {
                           janela->non_client_view()
                               ->frame_view()
                               ->SchedulePaint();
                         }
                         janela->GetRootView()->SchedulePaint();
                       },
                       janela->GetWeakPtr()));
  }

  void Atualizar() {
    atualizacao_pendente_ = false;
    if (anonima_) {
      if (auto* cabecalho = static_cast<TituloDoEspaco*>(
              titulo_do_cabecalho_.view())) {
        cabecalho->Mostrar(Perfil()->IsGuestSession() ? u"Visitante"
                                                      : u"Anônima");
      }
      return;
    }
    AtualizarTom();
    const std::vector<Espaco> todos = Navegaveis();
    const std::string atual = EspacoAtual();
    // A troca de foco não precisa recriar os botões. Preserva o foco do
    // teclado, o hover e a animação da seleção nas duas bolinhas.
    const bool mesma_lista = std::ranges::equal(
        bolinhas_->children(), todos,
        [](const views::View* view, const Espaco& espaco) {
          return static_cast<const Bolinha*>(view)->Representa(espaco);
        });
    if (!mesma_lista) {
      bolinhas_->RemoveAllChildViews();
    }
    std::u16string titulo;
    for (size_t i = 0; i < todos.size(); ++i) {
      const Espaco& espaco = todos[i];
      if (espaco.id == atual) {
        titulo = Titulo(espaco);
      }
      if (mesma_lista) {
        static_cast<Bolinha*>(bolinhas_->children()[i])
            ->DefinirAtual(espaco.id == atual);
      } else {
        bolinhas_->AddChildView(std::make_unique<Bolinha>(
            espaco, espaco.id == atual,
            base::BindRepeating(&FaixaDeEspacos::Focar, base::Unretained(this),
                                espaco.id)));
      }
    }
    titulo_->SetText(titulo);
    if (auto* cabecalho = static_cast<TituloDoEspaco*>(
            titulo_do_cabecalho_.view())) {
      cabecalho->Mostrar(titulo);
    }
    // O nome fica no cabeçalho (como o perfil no Dia); aqui, com um espaço
    // só o rodapé fica limpo, só com o "+" discreto à direita; as bolinhas
    // aparecem a partir do segundo.
    const bool varios = todos.size() > 1;
    titulo_->SetVisible(false);
    bolinhas_->SetVisible(varios);
    AjustarBolinhas();
    InvalidateLayout();
    SchedulePaint();
  }

  // As bolinhas que cabem no pé. Com espaço de sobra, todas, no meio da
  // lateral (o contrapeso do botão de downloads à direita). Apertando, sai
  // o contrapeso; não cabendo nem assim, fica uma janela delas em volta do
  // espaço atual, com as das pontas menores onde a fila continua. Antes,
  // com 4 ou mais espaços o meio saía do meio e, com uns 7, o "+" e as
  // próprias bolinhas eram cortados no fim da linha.
  void AjustarBolinhas() {
    if (anonima_ || !bolinhas_ || !contrapeso_) {
      return;
    }
    const int quantas = static_cast<int>(bolinhas_->children().size());
    // Os vãos do layout entre os filhos à vista (downloads, folga, bolinhas,
    // "+", folga e, com ele, o contrapeso).
    constexpr int kVao = 8;
    const int fixo = 2 * 10 + baixar_->GetPreferredSize().width() +
                     novo_->GetPreferredSize().width();
    const int com_contrapeso =
        width() - fixo - contrapeso_->GetPreferredSize().width() - 5 * kVao;
    const int sem_contrapeso = width() - fixo - 4 * kVao;
    // Sem tamanho ainda (antes do primeiro layout), cabe tudo.
    const bool cabe_no_meio = width() <= 0 || quantas * kBolinha <= com_contrapeso;
    contrapeso_->SetVisible(cabe_no_meio);
    int cabem = quantas;
    if (!cabe_no_meio) {
      cabem = std::clamp(sem_contrapeso / kBolinha, 3, std::max(3, quantas));
    }
    int atual = 0;
    for (int i = 0; i < quantas; ++i) {
      if (static_cast<Bolinha*>(bolinhas_->children()[i])->atual()) {
        atual = i;
      }
    }
    // A janela em volta da atual, sem passar das pontas da fila.
    const int primeira =
        std::clamp(atual - cabem / 2, 0, std::max(0, quantas - cabem));
    const int ultima = std::min(quantas, primeira + cabem) - 1;
    for (int i = 0; i < quantas; ++i) {
      auto* bolinha = static_cast<Bolinha*>(bolinhas_->children()[i]);
      bolinha->SetVisible(i >= primeira && i <= ultima);
      bolinha->SetPequena((i == primeira && primeira > 0) ||
                          (i == ultima && ultima < quantas - 1));
    }
  }

  // views::View:
  void OnBoundsChanged(const gfx::Rect& anteriores) override {
    views::View::OnBoundsChanged(anteriores);
    if (anteriores.width() != width()) {
      AjustarBolinhas();
    }
  }

  static constexpr int kEditar = 1;
  static constexpr int kNovo = 2;
  static constexpr int kContainerDoEspaco = 3;
  static constexpr int kConfigurar = 4;
  static constexpr int kAtalhosCmd = 5;
  static constexpr int kFecharAbasCmd = 6;
  static constexpr int kFecharRepetidasCmd = 7;
  static constexpr int kCopiarEnderecosCmd = 8;
  static constexpr int kDescarregarCmd = 9;
  static constexpr int kSemContainer = 100;
  static constexpr int kPrimeiroContainer = 101;

  // A página recebe o mouse pela janela nativa, antes das Views da lateral.
  // Interceptar aqui também evita que um clique com Alt na lateral gire duas
  // vezes. Cada janela cuida só dos próprios espaços.
  class TrocaComAlt : public ui::EventHandler {
   public:
    TrocaComAlt(FaixaDeEspacos* faixa, aura::Window* janela) : faixa_(faixa) {
      janela_.Observe(janela);
    }

    void OnMouseEvent(ui::MouseEvent* event) override {
      const int botao = event->changed_button_flags() & kBotoesLaterais;
      if (!botao) {
        return;
      }
      if (event->type() == ui::EventType::kMousePressed) {
        capturados_ &= ~botao;
        if (!event->IsAltDown() || event->IsAltGrDown() ||
            event->IsControlDown() || event->IsShiftDown() ||
            event->IsCommandDown()) {
          return;
        }
        capturados_ |= botao;
        event->StopPropagation();
        faixa_->Girar(/*pra_frente=*/botao & ui::EF_FORWARD_MOUSE_BUTTON);
      } else if (event->type() == ui::EventType::kMouseReleased &&
                 (capturados_ & botao)) {
        // O Chromium navega no mouse-up. Quem soltou Alt primeiro ainda
        // está terminando o mesmo clique, agora sobre o espaço de destino.
        capturados_ &= ~botao;
        event->StopPropagation();
      }
    }

   private:
    raw_ptr<FaixaDeEspacos> faixa_;
    int capturados_ = 0;
    base::ScopedObservation<ui::EventTarget, ui::EventHandler> janela_{this};
  };

  std::optional<TrocaComAlt> com_alt_;
  raw_ptr<views::View> lateral_;
  raw_ptr<BrowserWindowInterface> browser_;
  TrocaNaLateral na_lateral_{
      base::BindRepeating(&FaixaDeEspacos::Girar, base::Unretained(this)),
      base::BindRepeating(&FaixaDeEspacos::GirarPelaRodinha,
                          base::Unretained(this))};
  raw_ptr<TabStripModel> model_;
  // Janela anônima ou de visitante: sem espaços (ver o construtor).
  const bool anonima_;
  PrefChangeRegistrar prefs_;
  std::map<ui::Accelerator, std::string> acoes_;
  std::map<std::string, tabs::TabHandle> ultima_aba_;
  base::ScopedObservation<views::Widget, views::WidgetObserver>
      janela_da_faixa_{this};
  std::string espaco_a_manter_;
  // As abas fechadas de uma vez, até o aviso com "Desfazer" sair.
  std::unique_ptr<desfazer::Fechamento> fechamento_;
  // Espaços sendo excluídos com uma página ainda por fechar nesta janela.
  std::map<std::string, Exclusao> excluindo_;
  // Grupos que nasceram fora de arrasto e da sessão, ainda sem espaço, e
  // quando (LigarGruposNovos).
  std::map<tab_groups::TabGroupId, base::TimeTicks> novos_;
  bool limpou_temporarios_ = false;
  // O espaço que esta janela mostra (vazio numa janela recém-criada, até o
  // primeiro Garantir). Não muda no meio de um arrasto.
  std::string espaco_visivel_;
  // O último espaço da pessoa (não temporário) que esta janela mostrou: pra
  // onde vão as abas soltas com o do Claude na tela (EspacoDaPessoa).
  std::string espaco_da_pessoa_;
  // O temporário que a janela mostrava fechou: o espaço da pessoa pra onde
  // ela volta (anotado no kClosed, usado no Garantir).
  std::string voltar_pra_;
  // Animação da troca de espaço (AnimarTroca).
  int geracao_da_troca_ = 0;
  std::optional<bool> sentido_do_giro_;
  // A cor da lateral do espaço anterior, esmaecendo (EsmaecerCorAnterior),
  // e a da moldura no começo de uma troca (Focar).
  std::unique_ptr<ui::LayerSolidColor> cor_anterior_;
  std::optional<SkColor> cor_antes_da_troca_;
  // Abas que entraram nesta janela durante um arrasto (vindas de outra).
  std::vector<tabs::TabHandle> chegaram_;
  // Entrou aba fora de arrasto e de restauração: hora de tirar as "Nova guia"
  // vazias que sobraram no espaço.
  bool entrou_aba_ = false;
  base::TimeTicks ultima_rodinha_;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<ui::SimpleMenuModel> submenu_containers_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
  std::vector<containers::Container> containers_;
  raw_ptr<views::BoxLayout> layout_ = nullptr;
  raw_ptr<views::Label> titulo_ = nullptr;
  raw_ptr<views::View> baixar_ = nullptr;
  raw_ptr<views::View> bolinhas_ = nullptr;
  raw_ptr<views::ImageButton> novo_ = nullptr;
  raw_ptr<views::View> contrapeso_ = nullptr;
  views::ViewTracker titulo_do_cabecalho_;
  bool atualizacao_pendente_ = false;
  bool garantia_pendente_ = false;
  bool repintura_pendente_ = false;
  // Cor do espaço da janela (nada = sem espaço focado) e o grupo focado de
  // quando foi calculada, ver Tom e AtualizarTom.
  mutable std::optional<SkColor> tom_;
  mutable std::optional<tab_groups::TabGroupId> grupo_do_tom_;
  base::WeakPtrFactory<FaixaDeEspacos> weak_factory_{this};
};

BEGIN_METADATA(FaixaDeEspacos)
END_METADATA

FaixaDeEspacos* FaixaDe(BrowserWindowInterface* browser) {
  auto it = Faixas().find(browser);
  return it == Faixas().end() ? nullptr : it->second;
}

}  // namespace

std::optional<SkColor> CorDaJanela(BrowserWindowInterface* browser) {
  auto it = Faixas().find(browser);
  return it != Faixas().end() && it->second ? it->second->Tom()
                                             : std::nullopt;
}

void AdicionarFaixa(views::View* lateral,
                    views::View* conteudo,
                    BrowserWindowInterface* browser) {
  // Os espaços usam grupos de abas; o Chromium não guarda mais esses grupos
  // na lista de salvos (ver grupos_salvos.h).
  grupos_salvos::Desligar(browser->GetProfile());
  // "Mover para o espaço" no menu da aba (containers_ui não enxerga daqui).
  static bool ponte_ligada = false;
  if (!ponte_ligada) {
    ponte_ligada = true;
    containers::DefinirMoverAba(base::BindRepeating(
        [](TabStripModel* tab_strip, int index, const std::string& espaco) {
          for (const auto& [janela, faixa] : Faixas()) {
            if (janela->GetTabStripModel() == tab_strip) {
              faixa->MoverAbaPara(index, espaco);
              return;
            }
          }
        }));
    DefinirGrupoVisivel(base::BindRepeating(
        [](const TabStripModel* model)
            -> std::optional<tab_groups::TabGroupId> {
          for (const auto& [janela, faixa] : Faixas()) {
            if (janela->GetTabStripModel() == model) {
              return faixa->GrupoVisivel();
            }
          }
          return std::nullopt;
        }));
    // "Memória" no menu do logo (o AppMenuModel não enxerga a interface),
    // com o atalho ao lado.
    containers::DefinirExecutarAcao(base::BindRepeating(
        [](BrowserWindowInterface* janela, const std::string& acao) {
          ExecutarAcao(janela, acao);
        }));
    containers::DefinirAtalhoDaAcao(base::BindRepeating(
        [](Profile* perfil, const std::string& acao) {
          return atalhos::Ler(
              AtalhoDe(perfil->GetOriginalProfile(), acao));
        }));
    containers::DefinirAbrirConfiguracoes(base::BindRepeating(
        [](BrowserWindowInterface* janela, bool containers) {
          configuracoes::Mostrar(janela, containers
                                             ? configuracoes::Aba::kContainers
                                             : configuracoes::Aba::kGeral);
        }));
    // Shift+clique num link (o browser_navigator não enxerga a interface).
    containers::DefinirAbridorDePrevia(base::BindRepeating(&previa::Abrir));
    // Clique duplo no nome da aba (as abas não enxergam o TabUIHelper).
    abas::DefinirRenomeador(base::BindRepeating(
        [](tabs::TabInterface* aba, const std::u16string& nome) {
          if (TabUIHelper* ajudante = TabUIHelper::From(aba)) {
            ajudante->Renomear(nome);
          }
        }));
  }
  // Espaçador: ocupa o que sobra embaixo das abas e empurra a faixa pro pé.
  // No KDE e no GNOME ele é barra de título: a barra de cima é quase toda
  // endereço, e a janela precisa de onde ser arrastada. Sem receber eventos,
  // o VerticalTabStripRegionView::IsPositionInWindowCaption não conta com ele.
  auto* espacador = conteudo->AddChildView(std::make_unique<views::View>());
  espacador->SetCanProcessEventsWithinSubtree(!JanelasPeloMouse());
  espacador->SetProperty(
      views::kFlexBehaviorKey,
      views::FlexSpecification(views::MinimumFlexSizeRule::kScaleToZero,
                               views::MaximumFlexSizeRule::kUnbounded));
  // A extensão do Claude mexendo no navegador (no lugar da tarja preta do
  // Chromium; escondido quando não está).
  conteudo->AddChildView(claude::CriarCartao(browser));
  // O que toca em outra aba (escondido quando não há).
  conteudo->AddChildView(tocando::CriarCartao(browser));
  // Aviso de versão nova, logo acima da faixa (escondido quando não há).
  conteudo->AddChildView(atualizador::CriarAviso(browser));
  conteudo->AddChildView(std::make_unique<FaixaDeEspacos>(lateral, browser));
}

std::unique_ptr<views::View> CriarTitulo(BrowserWindowInterface* browser) {
  auto titulo = std::make_unique<TituloDoEspaco>(browser);
  if (FaixaDeEspacos* faixa = FaixaDe(browser)) {
    faixa->DefinirTitulo(titulo.get());
  }
  return titulo;
}

std::vector<std::string> GruposDaJanela(BrowserWindowInterface* browser) {
  std::vector<std::string> grupos;
  TabStripModel* model = browser ? browser->GetTabStripModel() : nullptr;
  if (!model || !model->group_model()) {
    return grupos;
  }
  for (const tab_groups::TabGroupId& id :
       model->group_model()->ListTabGroups()) {
    grupos.push_back(id.ToString());
  }
  return grupos;
}

void IrPara(BrowserWindowInterface* browser, const std::string& espaco) {
  if (FaixaDeEspacos* faixa = FaixaDe(browser)) {
    faixa->Focar(espaco);
  }
}

void Girar(BrowserWindowInterface* browser, bool pra_frente) {
  if (FaixaDeEspacos* faixa = FaixaDe(browser)) {
    faixa->Girar(pra_frente);
  }
}

void NovoEspaco(BrowserWindowInterface* browser) {
  if (FaixaDeEspacos* faixa = FaixaDe(browser)) {
    faixa->NovoEspaco();
  }
}

void FecharAbasDoEspaco(BrowserWindowInterface* browser) {
  if (FaixaDeEspacos* faixa = FaixaDe(browser)) {
    faixa->FecharAbas();
  }
}

bool ExecutarAcao(BrowserWindowInterface* browser, std::string_view acao) {
  FaixaDeEspacos* faixa = FaixaDe(browser);
  return faixa && faixa->ExecutarAcao(acao);
}

void MoverAbaPara(BrowserWindowInterface* browser,
                  int index,
                  const std::string& espaco) {
  if (FaixaDeEspacos* faixa = FaixaDe(browser)) {
    faixa->MoverAbaPara(index, espaco);
  }
}

void Excluir(Profile* profile, const std::string& espaco) {
  if (Todos(profile).size() <= 1 || !PodeRemover(profile, espaco)) {
    return;
  }
  std::vector<FaixaDeEspacos*> faixas;
  for (const auto& [browser, faixa] : Faixas()) {
    if (faixa->PerfilDaJanela() == profile) {
      faixas.push_back(faixa);
    }
  }
  for (FaixaDeEspacos* faixa : faixas) {
    faixa->FecharEspaco(espaco);
  }
  FaixaDeEspacos::ConcluirExclusao(profile, espaco);
}

bool NovaGuiaSemUso(content::WebContents* aba) {
  return aba->GetVisibleURL() == GURL(chrome::kChromeUINewTabURL) &&
         aba->GetController().GetEntryCount() <= 1;
}

}  // namespace navegador::espacos
