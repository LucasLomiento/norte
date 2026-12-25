#include "navegador/browser/ui/previa.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/location.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "cc/paint/paint_flags.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/favicon/favicon_utils.h"
#include "chrome/browser/file_select_helper.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/accelerator_table.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/status_bubble.h"
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "components/favicon/content/content_favicon_driver.h"
#include "components/favicon/core/favicon_driver_observer.h"
#include "components/input/native_web_keyboard_event.h"
#include "components/javascript_dialogs/app_modal_dialog_manager.h"
#include "components/prefs/pref_service.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/tabs/public/split_tab_data.h"
#include "components/tabs/public/tab_interface.h"
#include "components/vector_icons/vector_icons.h"
#include "components/zoom/page_zoom.h"
#include "components/zoom/zoom_controller.h"
#include "content/public/browser/file_select_listener.h"
#include "content/public/browser/global_routing_id.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/reload_type.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/site_instance.h"
#include "content/public/browser/browser_context.h"
#include "content/public/browser/download_item_utils.h"
#include "content/public/browser/download_manager.h"
#include "content/public/browser/web_contents.h"
#include "components/download/public/common/download_item.h"
#include "content/public/browser/web_contents_delegate.h"
#include "content/public/common/page_zoom.h"
#include "navegador/browser/containers/containers.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/ui/containers/espaco.h"
#include "navegador/browser/divisao/divisao.h"
#include "navegador/browser/ui/atalhos.h"
#include "navegador/browser/ui/movimento.h"
#include "navegador/browser/ui/visual.h"
#include "navegador/icones/menu/vector_icons.h"
#include "net/http/http_response_headers.h"
#include "net/http/http_status_code.h"
#include "third_party/blink/public/common/input/web_input_event.h"
#include "third_party/blink/public/mojom/choosers/file_chooser.mojom.h"
#include "third_party/blink/public/mojom/frame/fullscreen.mojom.h"
#include "third_party/blink/public/mojom/window_features/window_features.mojom.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/page_transition_types.h"
#include "ui/base/window_open_disposition.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rounded_corners_f.h"
#include "ui/gfx/image/image.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "content/public/browser/render_widget_host_view.h"
#include "content/public/browser/web_contents_observer.h"
#include "ui/display/screen.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/webview/unhandled_keyboard_event_handler.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_observer.h"

namespace navegador::previa {

namespace {

constexpr int kRaio = 12;
constexpr int kCabecalho = 42;
constexpr int kBotao = 28;
constexpr int kIcone = 15;

class Previa;

std::map<BrowserWindowInterface*, std::unique_ptr<Previa>>& Previas() {
  static base::NoDestructor<
      std::map<BrowserWindowInterface*, std::unique_ptr<Previa>>>
      previas;
  return *previas;
}

// Fecha a prévia da janela fora da pilha atual (ela pode estar dentro de um
// evento da própria página).
void FecharDepois(BrowserWindowInterface* browser);

// Os atalhos que o Chromium faz na aba ativa. Com o foco na prévia a página é a
// dela: sem isto o Ctrl+R recarregava a de trás e levava o que a pessoa tinha
// escrito lá.
bool EDaPagina(int comando) {
  switch (comando) {
    case IDC_BACK:
    case IDC_BASIC_PRINT:
    case IDC_BOOKMARK_THIS_TAB:
    case IDC_CLOSE_FIND_OR_STOP:
    case IDC_CLOSE_TAB:
    case IDC_FIND:
    case IDC_FIND_NEXT:
    case IDC_FIND_PREVIOUS:
    case IDC_FORWARD:
    case IDC_PRINT:
    case IDC_RELOAD:
    case IDC_RELOAD_BYPASSING_CACHE:
    case IDC_SAVE_PAGE:
    case IDC_SHOW_READING_MODE_KEYBOARD:
    case IDC_VIEW_SOURCE:
    case IDC_ZOOM_MINUS:
    case IDC_ZOOM_NORMAL:
    case IDC_ZOOM_PLUS:
      return true;
    default:
      return false;
  }
}

// Conteúdo da janelinha da prévia: o fundo escurecido por cima da página e o
// cartão no meio, com o cabeçalho e a página.
class Tela : public views::View {
  METADATA_HEADER(Tela, views::View)

 public:
  Tela(base::RepeatingClosure fechar,
       base::RepeatingClosure abrir_como_aba,
       base::RepeatingClosure dividir,
       base::RepeatingCallback<void(int)> comando,
       Profile* perfil)
      : fechar_(std::move(fechar)), comando_(std::move(comando)) {
    SetPaintToLayer();
    layer()->SetFillsBoundsOpaquely(false);
    layer()->SetBackgroundBlur(10);

    cabecalho_ = AddChildView(std::make_unique<views::View>());
    auto* layout =
        cabecalho_->SetLayoutManager(std::make_unique<views::BoxLayout>(
            views::BoxLayout::Orientation::kHorizontal,
            gfx::Insets::TLBR(0, 14, 0, 8), 2));
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);

    icone_ = cabecalho_->AddChildView(std::make_unique<views::ImageView>());
    icone_->SetImageSize(gfx::Size(16, 16));
    icone_->SetProperty(views::kMarginsKey, gfx::Insets::TLBR(0, 0, 0, 10));
    icone_->SetCanProcessEventsWithinSubtree(false);

    auto* textos = cabecalho_->AddChildView(std::make_unique<views::View>());
    textos->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical));
    textos->SetCanProcessEventsWithinSubtree(false);
    layout->SetFlexForView(textos, 1);
    const gfx::FontList base;
    titulo_ = textos->AddChildView(std::make_unique<views::Label>());
    titulo_->SetSubpixelRenderingEnabled(false);
    titulo_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    titulo_->SetElideBehavior(gfx::ELIDE_TAIL);
    titulo_->SetFontList(base.DeriveWithSizeDelta(13 - base.GetFontSize())
                             .DeriveWithWeight(gfx::Font::Weight::SEMIBOLD));
    // A altura de linha da fonte afastava as duas e as encostava nas bordas.
    titulo_->SetLineHeight(18);
    endereco_ = textos->AddChildView(std::make_unique<views::Label>());
    endereco_->SetSubpixelRenderingEnabled(false);
    endereco_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    endereco_->SetElideBehavior(gfx::ELIDE_MIDDLE);
    endereco_->SetFontList(base.DeriveWithSizeDelta(11 - base.GetFontSize()));
    endereco_->SetLineHeight(15);

    botoes_.push_back(cabecalho_->AddChildView(CriarBotao(
        icones_menu::kColumns2Icon, u"Dividir com a aba", std::move(dividir))));
    botoes_.push_back(cabecalho_->AddChildView(
        CriarBotao(icones_menu::kSquareArrowOutUpRightIcon, u"Abrir como aba",
                   std::move(abrir_como_aba))));
    botoes_.push_back(cabecalho_->AddChildView(CriarBotao(
        vector_icons::kCloseIcon, u"Fechar a prévia (Esc)", fechar_)));

    pagina_ = AddChildView(std::make_unique<views::WebView>());

    // Aqui, e não no teclado da página: valem também com o foco num botão do
    // cabeçalho. Registrados depois dos da janela, vêm antes deles. Um atalho
    // da pessoa (o Ctrl+S mostra a lateral) continua sendo dela.
    for (const AcceleratorMapping& atalho : GetAcceleratorList()) {
      const ui::Accelerator teclas(atalho.keycode, atalho.modifiers);
      if (EDaPagina(atalho.command_id) &&
          !atalhos::EDoNavegador(perfil, teclas) &&
          comandos_.emplace(teclas, atalho.command_id).second) {
        AddAccelerator(teclas);
      }
    }
  }

  views::WebView* pagina() { return pagina_; }

  void DefinirTextos(const std::u16string& titulo,
                     const std::u16string& endereco) {
    titulo_->SetText(titulo);
    endereco_->SetText(endereco);
  }

  void DefinirIcone(const gfx::ImageSkia& icone) {
    icone_->SetImage(ui::ImageModel::FromImageSkia(icone));
  }

  // Onde fica o cartão: quase a área toda da página, com uma margem que
  // deixa a de trás à vista.
  gfx::Rect Cartao() const {
    gfx::Rect area = GetLocalBounds();
    const int lados = std::max(28, area.width() * 6 / 100);
    const int cima = std::max(18, area.height() * 3 / 100);
    area.Inset(gfx::Insets::VH(cima, lados));
    return area;
  }

  // views::View:
  void Layout(PassKey) override {
    const gfx::Rect cartao = Cartao();
    cabecalho_->SetBounds(cartao.x(), cartao.y(), cartao.width(), kCabecalho);
    pagina_->SetBoundsRect(gfx::Rect(cartao.x(), cartao.y() + kCabecalho,
                                     cartao.width(),
                                     cartao.height() - kCabecalho));
    pagina_->holder()->SetNativeViewCornerRadii(
        gfx::RoundedCornersF(0, 0, kRaio, kRaio));
  }

  void OnPaint(gfx::Canvas* canvas) override {
    const ui::ColorProvider* cores = GetColorProvider();
    canvas->DrawColor(SkColorSetARGB(0x73, 0x00, 0x00, 0x00));

    const gfx::RectF cartao(Cartao());
    cc::PaintFlags sombra;
    sombra.setAntiAlias(true);
    sombra.setColor(SK_ColorTRANSPARENT);
    sombra.setLooper(gfx::CreateShadowDrawLooper(
        {gfx::ShadowValue(gfx::Vector2d(0, 12), 48,
                          SkColorSetA(SK_ColorBLACK, 0x66)),
         gfx::ShadowValue(gfx::Vector2d(0, 2), 8,
                          SkColorSetA(SK_ColorBLACK, 0x40))}));
    canvas->DrawRoundRect(cartao, kRaio, sombra);

    cc::PaintFlags fundo;
    fundo.setAntiAlias(true);
    fundo.setColor(cores->GetColor(ui::kColorSysSurface));
    canvas->DrawRoundRect(cartao, kRaio, fundo);

    cc::PaintFlags borda;
    borda.setAntiAlias(true);
    borda.setStyle(cc::PaintFlags::kStroke_Style);
    borda.setStrokeWidth(1);
    borda.setColor(cores->GetColor(ui::kColorSysDivider));
    gfx::RectF contorno = cartao;
    contorno.Inset(0.5f);
    canvas->DrawRoundRect(contorno, kRaio, borda);
  }

  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    const ui::ColorProvider* cores = GetColorProvider();
    titulo_->SetEnabledColor(cores->GetColor(ui::kColorSysOnSurface));
    endereco_->SetEnabledColor(cores->GetColor(ui::kColorSysOnSurfaceSubtle));
    for (views::ImageButton* botao : botoes_) {
      views::InkDrop::Get(botao)->SetBaseColor(
          cores->GetColor(ui::kColorSysOnSurface));
    }
  }

  // Com o foco fora da prévia (na barra de endereço), as teclas são da janela.
  bool CanHandleAccelerators() const override {
    const views::FocusManager* foco = GetFocusManager();
    return foco && Contains(foco->GetFocusedView()) &&
           views::View::CanHandleAccelerators();
  }

  bool AcceleratorPressed(const ui::Accelerator& teclas) override {
    const auto comando = comandos_.find(teclas);
    if (comando == comandos_.end()) {
      return false;
    }
    // Segurar o Ctrl+R não recarrega sem parar (o zoom repete).
    if (!teclas.IsRepeat() || IsCommandRepeatable(comando->second)) {
      comando_.Run(comando->second);
    }
    return true;
  }

  bool OnMousePressed(const ui::MouseEvent& event) override {
    // Clicar fora do cartão fecha (como no Zen).
    if (!Cartao().Contains(event.location())) {
      fechar_.Run();
      return true;
    }
    return false;
  }

 private:
  static std::unique_ptr<views::ImageButton> CriarBotao(
      const gfx::VectorIcon& icone,
      std::u16string nome,
      base::RepeatingClosure apertou) {
    auto botao = std::make_unique<views::ImageButton>(base::BindRepeating(
        [](base::RepeatingClosure c) { c.Run(); }, std::move(apertou)));
    botao->SetPreferredSize(gfx::Size(kBotao, kBotao));
    botao->SetImageHorizontalAlignment(views::ImageButton::ALIGN_CENTER);
    botao->SetImageVerticalAlignment(views::ImageButton::ALIGN_MIDDLE);
    botao->SetImageModel(
        views::Button::STATE_NORMAL,
        ui::ImageModel::FromVectorIcon(icone, ui::kColorSysOnSurface, kIcone));
    botao->SetTooltipText(nome);
    botao->GetViewAccessibility().SetName(nome);
    views::InkDrop::Get(botao.get())
        ->SetMode(views::InkDropHost::InkDropMode::ON);
    views::InstallRoundRectHighlightPathGenerator(botao.get(), gfx::Insets(),
                                                  7);
    return botao;
  }

  base::RepeatingClosure fechar_;
  base::RepeatingCallback<void(int)> comando_;
  std::map<ui::Accelerator, int> comandos_;
  raw_ptr<views::View> cabecalho_ = nullptr;
  raw_ptr<views::ImageView> icone_ = nullptr;
  raw_ptr<views::Label> titulo_ = nullptr;
  raw_ptr<views::Label> endereco_ = nullptr;
  std::vector<raw_ptr<views::ImageButton>> botoes_;
  raw_ptr<views::WebView> pagina_ = nullptr;
};

BEGIN_METADATA(Tela)
END_METADATA

// O fundo da página da prévia antes de ela pintar, na cor do cartão, como a
// aba faz com o dela (ContentsWebView): sem isso, um clarão branco até a
// página chegar. A página nova (outro processo) ganha o fundo também.
class FundoDaPrevia : public content::WebContentsObserver {
 public:
  // `sem_pagina`: o site respondeu sem página (204, 205), e a prévia não tem o
  // que mostrar. `download`: o link era de baixar. `pede_login`: o site pede
  // usuário e senha numa janelinha, que só a aba tem.
  FundoDaPrevia(content::WebContents* contents,
                SkColor cor,
                base::RepeatingClosure sem_pagina,
                base::RepeatingClosure download,
                base::RepeatingClosure pede_login)
      : content::WebContentsObserver(contents),
        cor_(SkColorSetA(cor, SK_AlphaOPAQUE)),
        sem_pagina_(std::move(sem_pagina)),
        download_(std::move(download)),
        pede_login_(std::move(pede_login)) {
    Aplicar();
  }

  void RenderViewReady() override { Aplicar(); }
  void RenderViewHostChanged(content::RenderViewHost* antiga,
                             content::RenderViewHost* nova) override {
    Aplicar();
  }
  void DidFinishNavigation(content::NavigationHandle* navegacao) override {
    if (!navegacao->IsInPrimaryMainFrame()) {
      return;
    }
    if (navegacao->HasCommitted()) {
      if (navegacao->GetAuthChallengeInfo()) {
        pede_login_.Run();
      }
      return;
    }
    const net::HttpResponseHeaders* resposta = navegacao->GetResponseHeaders();
    const int codigo = resposta ? resposta->response_code() : 0;
    // Só na chegada: um download pedido de dentro da página aberta não fecha
    // ela.
    if (!web_contents()->GetController().IsInitialNavigation()) {
      return;
    }
    if (navegacao->IsDownload()) {
      download_.Run();
    } else if (codigo == net::HTTP_NO_CONTENT ||
               codigo == net::HTTP_RESET_CONTENT) {
      sem_pagina_.Run();
    }
  }

 private:
  void Aplicar() {
    if (content::RenderWidgetHostView* view =
            web_contents()->GetRenderWidgetHostView()) {
      view->SetBackgroundColor(cor_);
    }
  }

  const SkColor cor_;
  const base::RepeatingClosure sem_pagina_;
  const base::RepeatingClosure download_;
  const base::RepeatingClosure pede_login_;
};

// O link da prévia era um download: avisa quando o destino do arquivo está
// decidido (ou o download acabou). Até lá a página tem que existir: com
// "Perguntar onde salvar", sem ela o Chromium cancela em silêncio
// (DownloadFilePicker).
class EsperaDoDownload : public content::DownloadManager::Observer,
                         public download::DownloadItem::Observer {
 public:
  EsperaDoDownload(content::WebContents* pagina, base::OnceClosure pronto)
      : pagina_(pagina), pronto_(std::move(pronto)) {
    lista_.Observe(pagina->GetBrowserContext()->GetDownloadManager());
  }

  // content::DownloadManager::Observer:
  void OnDownloadCreated(content::DownloadManager* manager,
                         download::DownloadItem* item) override {
    if (content::DownloadItemUtils::GetWebContents(item) == pagina_ &&
        !item_.IsObserving()) {
      item_.Observe(item);
      OnDownloadUpdated(item);
    }
  }
  void OnDownloadDropped(content::DownloadManager* manager) override {
    Terminar();
  }
  void ManagerGoingDown(content::DownloadManager* manager) override {
    lista_.Reset();
  }

  // download::DownloadItem::Observer:
  void OnDownloadUpdated(download::DownloadItem* item) override {
    if (!item->GetTargetFilePath().empty() ||
        item->GetState() != download::DownloadItem::IN_PROGRESS) {
      Terminar();
    }
  }
  void OnDownloadDestroyed(download::DownloadItem* item) override {
    item_.Reset();
    Terminar();
  }

 private:
  void Terminar() {
    if (pronto_) {
      std::move(pronto_).Run();
    }
  }

  const raw_ptr<content::WebContents> pagina_;
  base::OnceClosure pronto_;
  base::ScopedObservation<content::DownloadManager,
                          content::DownloadManager::Observer>
      lista_{this};
  base::ScopedObservation<download::DownloadItem,
                          download::DownloadItem::Observer>
      item_{this};
};

// Pra onde vai a página que sai da prévia.
enum class Destino {
  kAba,
  kDivisao,
  kFundo,  // Aba ao lado da de origem, sem ir pra ela.
};

class Previa : public content::WebContentsDelegate,
               public TabStripModelObserver,
               public views::WidgetObserver,
               public favicon::FaviconDriverObserver {
 public:
  Previa(BrowserWindowInterface* browser,
         BrowserView* janela,
         content::WebContents* origem)
      : browser_(browser), janela_(janela), origem_(origem) {}

  Previa(const Previa&) = delete;
  Previa& operator=(const Previa&) = delete;

  ~Previa() override {
    TirarTela();
    LargarPagina();
    contents_.reset();
  }

  void Comecar(const GURL& url,
               const content::Referrer& referrer,
               const std::optional<url::Origin>& iniciador) {
    Profile* perfil = browser_->GetProfile();
    // No container da aba de origem (ou na partição padrão, sem container).
    scoped_refptr<content::SiteInstance> instancia =
        containers::SiteInstanceForNewTab(
            perfil, origem_, containers::EspacoFocado(browser_), url);
    if (!instancia) {
      instancia = content::SiteInstance::CreateForURL(perfil, url);
    }
    content::WebContents::CreateParams parametros(perfil, instancia);
    parametros.context = janela_->GetWidget()->GetNativeWindow();
    contents_ = content::WebContents::Create(parametros);
    contents_->SetDelegate(this);
    // O ícone do site no cabeçalho (o mesmo driver que a aba usa depois).
    favicon::CreateContentFaviconDriverForWebContents(contents_.get());
    if (favicon::FaviconDriver* icones =
            favicon::ContentFaviconDriver::FromWebContents(contents_.get())) {
      icones_.Observe(icones);
    }
    // O zoom, como o da aba (que fica com este mesmo quando a prévia vira uma).
    zoom::ZoomController::CreateForWebContents(contents_.get());

    // Camada por cima das páginas, filha do MultiContentsView (o layout
    // dele estica ela pela área toda). Na mesma janela, a página da prévia
    // recebe o teclado como uma aba.
    views::View* area = janela_->contents_container();
    tela_ = area->AddChildView(std::make_unique<Tela>(
        base::BindRepeating(&Previa::PedirPraFechar, base::Unretained(this)),
        base::BindRepeating(&Previa::AbrirComoAba, base::Unretained(this),
                            Destino::kAba),
        base::BindRepeating(&Previa::AbrirComoAba, base::Unretained(this),
                            Destino::kDivisao),
        base::BindRepeating(&Previa::Comando, base::Unretained(this)), perfil));
    tela_->SetID(visual::kIdPrevia);
    tela_->DefinirIcone(favicon::GetDefaultFavicon().AsImageSkia());
    tela_->pagina()->SetWebContents(contents_.get());
    fundo_ = std::make_unique<FundoDaPrevia>(
        contents_.get(),
        tela_->GetColorProvider()->GetColor(ui::kColorSysSurface),
        base::BindRepeating(&FecharDepois, browser_.get()),
        base::BindRepeating(&Previa::VirouDownload, base::Unretained(this)),
        base::BindRepeating(&Previa::LoginComoAba, base::Unretained(this)));
    AtualizarTextos(url);
    area->InvalidateLayout();
    // Já, antes da escala da entrada: o tamanho da página sai das coordenadas
    // da janela, que contam o transform da camada, e ela nascia com 92%.
    janela_->GetWidget()->LayoutRootViewIfNecessary();

    content::NavigationController::LoadURLParams carregar(url);
    carregar.referrer = referrer;
    carregar.initiator_origin = iniciador;
    carregar.transition_type = ui::PAGE_TRANSITION_LINK;
    contents_->GetController().LoadURLWithParams(carregar);

    // Nasce do ponto do clique (o ponteiro, no Shift+clique), crescendo e
    // aparecendo. Com "menos movimento" no sistema, aparece de uma vez.
    if (movimento::Permitido()) {
      gfx::Point ponto = display::Screen::Get()->GetCursorScreenPoint();
      views::View::ConvertPointFromScreen(tela_, &ponto);
      gfx::Transform inicio;
      inicio.Translate(ponto.x(), ponto.y());
      inicio.Scale(0.92, 0.92);
      inicio.Translate(-ponto.x(), -ponto.y());
      tela_->layer()->SetTransform(inicio);
      tela_->layer()->SetOpacity(0.0f);
      // Um layout no meio da entrada (a janela mudou de tamanho) mede a página
      // encolhida: no fim, de novo.
      views::AnimationBuilder()
          .OnEnded(base::BindOnce(&Previa::AcertarPagina,
                                  weak_factory_.GetWeakPtr()))
          .OnAborted(base::BindOnce(&Previa::AcertarPagina,
                                    weak_factory_.GetWeakPtr()))
          .Once()
          .SetDuration(base::Milliseconds(260))
          .SetOpacity(tela_->layer(), 1.0f, gfx::Tween::EASE_OUT)
          .SetTransform(tela_->layer(), gfx::Transform(),
                        gfx::Tween::FAST_OUT_SLOW_IN);
    }
    tela_->pagina()->RequestFocus();

    // O endereço do link, no canto da janela, ficava por cima da prévia.
    for (StatusBubble* endereco : janela_->GetStatusBubbles()) {
      endereco->Hide();
    }

    browser_->GetTabStripModel()->AddObserver(this);
    janela_widget_.Observe(janela_->GetWidget());
  }

  void Esconder() {
    if (tela_) {
      tela_->SetVisible(false);
    }
  }

  // Fecha esmaecendo (120 ms; com "menos movimento", na hora). Devolve
  // quanto falta pra sumir de vez.
  base::TimeDelta EsconderAnimado() {
    const base::TimeDelta tempo = movimento::Duracao(base::Milliseconds(120));
    if (!tela_ || !tela_->GetVisible() || tempo.is_zero()) {
      Esconder();
      return base::TimeDelta();
    }
    // Sumindo, não pega mais clique nem tecla.
    tela_->SetCanProcessEventsWithinSubtree(false);
    views::AnimationBuilder()
        .Once()
        .SetDuration(tempo)
        .SetOpacity(tela_->layer(), 0.0f, gfx::Tween::EASE_IN);
    return tempo;
  }

  base::WeakPtr<Previa> Fraco() { return weak_factory_.GetWeakPtr(); }

  // Volta o foco pra aba de origem (a prévia está fechando).
  void DevolverFoco() {
    if (!janela_fechando_ && !virou_aba_ && origem_ &&
        browser_->GetTabStripModel()->GetIndexOfWebContents(origem_) !=
            TabStripModel::kNoTab) {
      origem_->Focus();
    }
  }

  // content::WebContentsDelegate:
  content::WebContents* OpenURLFromTab(
      content::WebContents* source,
      const content::OpenURLParams& params,
      base::OnceCallback<void(content::NavigationHandle&)>
          navigation_handle_callback) override {
    if (params.disposition == WindowOpenDisposition::kCurrentTab) {
      content::NavigationController::LoadURLParams carregar(params);
      source->GetController().LoadURLWithParams(carregar);
      return source;
    }
    // Aba nova (Ctrl+clique etc.): como se viesse da aba de origem (mesmo
    // container e espaço). Shift+clique aqui dentro vira aba também.
    // Sem gesto da pessoa é a página abrindo janelas sozinha: na prévia não
    // há o aviso de pop-up bloqueado, então nada acontece.
    if (!origem_ || janela_fechando_ || !params.user_gesture) {
      return nullptr;
    }
    NavigateParams nav(browser_, params.url, params.transition);
    nav.FillNavigateParamsFromOpenURLParams(params);
    nav.source_contents = origem_;
    if (nav.disposition == WindowOpenDisposition::kNewWindow ||
        nav.disposition == WindowOpenDisposition::kNewPopup) {
      nav.disposition = WindowOpenDisposition::kNewForegroundTab;
    }
    if (nav.disposition == WindowOpenDisposition::kNewForegroundTab) {
      FecharDepois(browser_);
    }
    Navigate(&nav);
    return nav.navigated_or_inserted_contents;
  }

  content::WebContents* AddNewContents(
      content::WebContents* source,
      std::unique_ptr<content::WebContents> new_contents,
      const GURL& target_url,
      WindowOpenDisposition disposition,
      const blink::mojom::WindowFeatures& window_features,
      bool user_gesture,
      bool* was_blocked) override {
    // target=_blank e window.open: a janela que a página pede (popup de
    // login continua popup, com o window.opener). Só com um gesto da pessoa,
    // como nas abas.
    if (!origem_ || janela_fechando_) {
      return nullptr;
    }
    if (!user_gesture) {
      if (was_blocked) {
        *was_blocked = true;
      }
      return nullptr;
    }
    NavigateParams nav(browser_, std::move(new_contents));
    nav.source_contents = origem_;
    nav.disposition = disposition == WindowOpenDisposition::kNewPopup
                          ? disposition
                          : WindowOpenDisposition::kNewForegroundTab;
    nav.window_features = window_features;
    nav.user_gesture = user_gesture;
    if (nav.disposition == WindowOpenDisposition::kNewForegroundTab) {
      FecharDepois(browser_);
    }
    Navigate(&nav);
    return nav.navigated_or_inserted_contents;
  }

  content::KeyboardEventProcessingResult PreHandleKeyboardEvent(
      content::WebContents* source,
      const input::NativeWebKeyboardEvent& event) override {
    if (event.GetType() != blink::WebInputEvent::Type::kRawKeyDown) {
      return content::KeyboardEventProcessingResult::NOT_HANDLED;
    }
    const int modificadores =
        event.GetModifiers() & blink::WebInputEvent::kKeyModifiers;
    // Esc fecha a prévia, e o Ctrl+W também (em vez de fechar a aba de trás).
    if ((event.windows_key_code == ui::VKEY_ESCAPE && modificadores == 0) ||
        (event.windows_key_code == ui::VKEY_W &&
         modificadores == blink::WebInputEvent::kControlKey)) {
      PedirPraFechar();
      return content::KeyboardEventProcessingResult::HANDLED;
    }
    return content::KeyboardEventProcessingResult::NOT_HANDLED;
  }

  bool HandleKeyboardEvent(
      content::WebContents* source,
      const input::NativeWebKeyboardEvent& event) override {
    // Os atalhos do navegador valem com o foco na prévia.
    return tela_ &&
           teclas_.HandleKeyboardEvent(event, janela_->GetFocusManager());
  }

  void CloseContents(content::WebContents* source) override {
    FecharDepois(browser_);
  }

  // A resposta do "Sair do site?" (PedirPraFechar). Quem destrói a página é a
  // prévia, então ela não segue pro ClosePage.
  void BeforeUnloadFired(content::WebContents* source,
                         bool proceed,
                         bool* proceed_to_fire_unload) override {
    *proceed_to_fire_unload = false;
    if (proceed) {
      FecharDepois(browser_);
    } else if (trocou_de_aba_) {
      // Fora do aviso: virar aba troca o dono da página.
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE,
          base::BindOnce(&Previa::AbrirComoAba, weak_factory_.GetWeakPtr(),
                         Destino::kFundo));
    }
  }

  // Ctrl+rodinha.
  void ContentsZoomChange(bool zoom_in) override {
    Comando(zoom_in ? IDC_ZOOM_PLUS : IDC_ZOOM_MINUS);
  }

  // alert, confirm e prompt. O diálogo da aba (TabModalDialogManager) só serve
  // pra quem está na lista de abas; este é o da janela.
  content::JavaScriptDialogManager* GetJavaScriptDialogManager(
      content::WebContents* source) override {
    return javascript_dialogs::AppModalDialogManager::GetInstance();
  }

  void RunFileChooser(content::RenderFrameHost* quadro,
                      scoped_refptr<content::FileSelectListener> resposta,
                      const blink::mojom::FileChooserParams& params) override {
    FileSelectHelper::RunFileChooser(quadro, std::move(resposta), params);
  }

  void EnumerateDirectory(content::WebContents* source,
                          scoped_refptr<content::FileSelectListener> resposta,
                          const base::FilePath& pasta) override {
    FileSelectHelper::EnumerateDirectory(source, std::move(resposta), pasta);
  }

  // Tela cheia é da aba (a janela inteira muda): a prévia vira uma, fora do
  // pedido da página, e o pedido segue por ela.
  void EnterFullscreenModeForTab(
      content::RenderFrameHost* quadro,
      const blink::mojom::FullscreenOptions& opcoes) override {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&Previa::TelaCheiaComoAba, weak_factory_.GetWeakPtr(),
                       quadro->GetGlobalId(), opcoes.Clone()));
  }

  void NavigationStateChanged(content::WebContents* source,
                              content::InvalidateTypes changed_flags) override {
    if (changed_flags &
        (content::INVALIDATE_TYPE_TITLE | content::INVALIDATE_TYPE_URL)) {
      AtualizarTextos(source->GetVisibleURL());
    }
  }

  // TabStripModelObserver: trocar de aba (ou fechar a de origem) fecha a
  // prévia, que é da aba.
  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override {
    if (tab_strip_model->GetIndexOfWebContents(origem_) ==
        TabStripModel::kNoTab) {
      origem_ = nullptr;
      FecharDepois(browser_);
    } else if (selection.active_tab_changed()) {
      // Com algo escrito nela, vira aba ao lado da de origem em vez de sumir.
      // A própria página diz se tem o que perder, sem perguntar à pessoa.
      if (trocou_de_aba_) {
        return;
      }
      if (contents_ && tela_ && !espera_ &&
          contents_->NeedToFireBeforeUnload()) {
        trocou_de_aba_ = true;
        Esconder();
        contents_->DispatchBeforeUnload(/*auto_cancel=*/true);
        return;
      }
      FecharDepois(browser_);
    }
  }

  // favicon::FaviconDriverObserver:
  void OnFaviconUpdated(favicon::FaviconDriver* favicon_driver,
                        NotificationIconType notification_icon_type,
                        const GURL& icon_url,
                        bool icon_url_changed,
                        const gfx::Image& image) override {
    if (tela_ && notification_icon_type == NON_TOUCH_16_DIP &&
        !image.IsEmpty()) {
      tela_->DefinirIcone(image.AsImageSkia());
    }
  }

  // views::WidgetObserver: a janela do navegador está fechando.
  void OnWidgetDestroying(views::Widget* widget) override {
    janela_fechando_ = true;
    origem_ = nullptr;
    browser_->GetTabStripModel()->RemoveObserver(this);
    janela_widget_.Reset();
    TirarTela();
    // A página sai já: na saída do navegador a tarefa do FecharDepois pode
    // não rodar, e uma WebContents viva segura o perfil. O fechar da janela
    // é assíncrono, então não estamos dentro de um evento dela.
    LargarPagina();
    contents_.reset();
    FecharDepois(browser_);
  }

 private:
  // A pessoa quer fechar (Esc, Ctrl+W, "x", clique fora): a página que
  // confere algo antes de sair pergunta, como numa aba.
  void PedirPraFechar() {
    if (contents_ && contents_->NeedToFireBeforeUnload()) {
      contents_->DispatchBeforeUnload(/*auto_cancel=*/false);
      return;
    }
    FecharDepois(browser_);
  }

  // Some da tela já; a página, quando o destino do arquivo estiver decidido.
  void VirouDownload() {
    if (!contents_ || espera_) {
      return;
    }
    espera_ = std::make_unique<EsperaDoDownload>(
        contents_.get(), base::BindOnce(&FecharDepois, browser_.get()));
    // De uma vez: ela mal apareceu, e ainda não tinha página.
    Esconder();
    DevolverFoco();
  }

  // Tira a camada da janela (a página dela sai antes).
  void TirarTela() {
    icones_.Reset();
    if (!tela_) {
      return;
    }
    tela_->pagina()->SetWebContents(nullptr);
    views::View* area = tela_->parent();
    area->RemoveChildViewT(tela_.ExtractAsDangling());
    area->InvalidateLayout();
  }

  // A página deixa de ser da prévia (vai sair ou virar aba). Os diálogos dela
  // são do delegate: um alert aberto fecha enquanto ainda há um.
  void LargarPagina() {
    espera_.reset();
    fundo_.reset();
    if (contents_) {
      javascript_dialogs::AppModalDialogManager::GetInstance()->CancelDialogs(
          contents_.get(), /*reset_state=*/true);
      contents_->SetDelegate(nullptr);
    }
  }

  void AcertarPagina() {
    if (tela_) {
      tela_->pagina()->holder()->InvalidateLayout();
    }
  }

  // Um atalho da página (EDaPagina). Os que a prévia não tem (procurar,
  // imprimir, salvar, favoritar) não fazem nada, em vez de agir na aba de trás.
  void Comando(int comando) {
    if (!contents_) {
      return;
    }
    content::NavigationController& historico = contents_->GetController();
    switch (comando) {
      case IDC_RELOAD:
        historico.Reload(content::ReloadType::NORMAL,
                         /*check_for_repost=*/true);
        break;
      case IDC_RELOAD_BYPASSING_CACHE:
        historico.Reload(content::ReloadType::BYPASSING_CACHE,
                         /*check_for_repost=*/true);
        break;
      case IDC_BACK:
        if (historico.CanGoBack()) {
          historico.GoBack();
        }
        break;
      case IDC_FORWARD:
        if (historico.CanGoForward()) {
          historico.GoForward();
        }
        break;
      case IDC_ZOOM_PLUS:
        zoom::PageZoom::Zoom(contents_.get(), content::PAGE_ZOOM_IN);
        break;
      case IDC_ZOOM_MINUS:
        zoom::PageZoom::Zoom(contents_.get(), content::PAGE_ZOOM_OUT);
        break;
      case IDC_ZOOM_NORMAL:
        zoom::PageZoom::Zoom(contents_.get(), content::PAGE_ZOOM_RESET);
        break;
      case IDC_CLOSE_FIND_OR_STOP:
      case IDC_CLOSE_TAB:
        PedirPraFechar();
        break;
      default:
        break;
    }
  }

  void TelaCheiaComoAba(content::GlobalRenderFrameHostId id_do_quadro,
                        blink::mojom::FullscreenOptionsPtr opcoes) {
    content::WebContents* const pagina = contents_.get();
    if (!pagina || !tela_) {
      return;
    }
    AbrirComoAba(Destino::kAba);
    content::RenderFrameHost* const quadro =
        content::RenderFrameHost::FromID(id_do_quadro);
    content::WebContentsDelegate* const aba =
        virou_aba_ ? pagina->GetDelegate() : nullptr;
    if (quadro && aba && aba->CanEnterFullscreenModeForTab(quadro)) {
      aba->EnterFullscreenModeForTab(quadro, *opcoes);
    }
  }

  // Fora do aviso da navegação: virar aba troca o dono da página. A aba
  // recarrega e mostra a janelinha de usuário e senha.
  void LoginComoAba() {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(
            [](base::WeakPtr<Previa> previa) {
              content::WebContents* const pagina =
                  previa ? previa->contents_.get() : nullptr;
              if (!pagina || !previa->tela_) {
                return;
              }
              previa->AbrirComoAba(Destino::kAba);
              if (previa->virou_aba_) {
                pagina->GetController().Reload(content::ReloadType::NORMAL,
                                               /*check_for_repost=*/true);
              }
            },
            weak_factory_.GetWeakPtr()));
  }

  void AtualizarTextos(const GURL& url) {
    if (!tela_ || !contents_) {
      return;
    }
    std::u16string titulo = contents_->GetTitle();
    const std::u16string host = base::UTF8ToUTF16(url.host());
    if (titulo.empty()) {
      titulo = host;
    }
    tela_->DefinirTextos(titulo, base::UTF8ToUTF16(url.spec()));
  }

  void AbrirComoAba(Destino destino) {
    TabStripModel* modelo = browser_->GetTabStripModel();
    const int indice = modelo->GetIndexOfWebContents(origem_);
    if (!contents_ || !tela_ || indice == TabStripModel::kNoTab) {
      FecharDepois(browser_);
      return;
    }
    browser_->GetTabStripModel()->RemoveObserver(this);
    icones_.Reset();
    // Ao esconder a prévia com o foco dentro dela, o Views avançava até
    // o logo da lateral. A troca de aba guardava esse foco para a origem,
    // e fechar a nova aba pelo teclado voltava ao logo em vez da página.
    if (auto* foco = janela_->GetFocusManager();
        foco && tela_->Contains(foco->GetFocusedView())) {
      foco->ClearFocus();
    }
    tela_->pagina()->SetWebContents(nullptr);
    LargarPagina();
    std::unique_ptr<content::WebContents> pagina = std::move(contents_);
    content::WebContents* nova = pagina.get();
    Esconder();
    // O foco fica na página que veio da prévia, não volta pra origem.
    virou_aba_ = true;
    // Ao lado da aba de origem (depois da divisão dela, sem quebrar a
    // divisão), no grupo (espaço) dela.
    tabs::TabInterface* const aba_de_origem = modelo->GetTabAtIndex(indice);
    int onde = indice + 1;
    if (aba_de_origem->IsSplit()) {
      onde = static_cast<int>(
          modelo->GetSplitData(*aba_de_origem->GetSplit())
              ->GetIndexRange()
              .end());
    }
    // Preserve o vínculo do link. Com outras abas à direita, o modelo
    // precisa saber a qual aba voltar quando esta for fechada.
    // Pra dividir, ela só fica ativa já dentro da divisão (o Juntar ativa):
    // ativa e sozinha por um instante, a barra pegava a cor da página nova e
    // ficava com ela no endereço e no recarregar.
    modelo->InsertWebContentsAt(
        onde, std::move(pagina),
        (destino == Destino::kAba ? AddTabTypes::ADD_ACTIVE
                                  : AddTabTypes::ADD_NONE) |
            AddTabTypes::ADD_INHERIT_OPENER,
        modelo->GetTabGroupForTab(indice));
    if (destino == Destino::kDivisao) {
      // À direita da origem; numa divisão, entra nela (até 4 abas).
      tabs::TabInterface* const aba_nova =
          tabs::TabInterface::MaybeGetFromContents(nova);
      if (!aba_nova || !divisao::Juntar(modelo, aba_nova, aba_de_origem,
                                        divisao::Lado::kDireita)) {
        modelo->ActivateTabAt(modelo->GetIndexOfWebContents(nova));
      }
    }
    if (destino != Destino::kFundo) {
      nova->Focus();
    }
    FecharDepois(browser_);
  }

  const raw_ptr<BrowserWindowInterface> browser_;
  const raw_ptr<BrowserView> janela_;
  raw_ptr<content::WebContents> origem_;
  bool janela_fechando_ = false;
  bool virou_aba_ = false;
  // A pessoa foi pra outra aba e a página ainda vai dizer se quer ficar.
  bool trocou_de_aba_ = false;
  std::unique_ptr<content::WebContents> contents_;
  // Declarado depois do contents_: sai antes dele.
  std::unique_ptr<FundoDaPrevia> fundo_;
  std::unique_ptr<EsperaDoDownload> espera_;
  raw_ptr<Tela> tela_ = nullptr;
  views::UnhandledKeyboardEventHandler teclas_;
  base::ScopedObservation<favicon::FaviconDriver,
                          favicon::FaviconDriverObserver>
      icones_{this};
  base::ScopedObservation<views::Widget, views::WidgetObserver> janela_widget_{
      this};
  base::WeakPtrFactory<Previa> weak_factory_{this};
};

void Fechar(BrowserWindowInterface* browser) {
  auto it = Previas().find(browser);
  if (it == Previas().end()) {
    return;
  }
  std::unique_ptr<Previa> previa = std::move(it->second);
  Previas().erase(it);
  previa->Esconder();
  previa->DevolverFoco();
}

void FecharDepois(BrowserWindowInterface* browser) {
  auto it = Previas().find(browser);
  if (it == Previas().end()) {
    return;
  }
  // Some esmaecendo; o resto (a página) é destruído fora do evento, depois
  // que a animação termina (e um quadro de folga).
  const base::TimeDelta tempo = it->second->EsconderAnimado();
  // Só esta prévia: se a pessoa abrir outra (Shift+clique de novo) antes de
  // a animação acabar, o fechar atrasado fechava a nova. E a janela pode ter
  // sumido até lá.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE,
      base::BindOnce(
          [](base::WeakPtr<Previa> previa) {
            if (!previa) {
              return;
            }
            const auto it = std::ranges::find_if(
                Previas(), [&previa](const auto& janela) {
                  return janela.second.get() == previa.get();
                });
            if (it != Previas().end()) {
              Fechar(it->first);
            }
          },
          it->second->Fraco()),
      tempo.is_zero() ? base::TimeDelta() : tempo + base::Milliseconds(16));
}

}  // namespace

bool Abrir(BrowserWindowInterface* browser,
           content::WebContents* origem,
           const GURL& url,
           const content::Referrer& referrer,
           const std::optional<url::Origin>& iniciador) {
  if (!browser->GetProfile()->GetPrefs()->GetBoolean(espacos::kPreviaPref) ||
      browser->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
      !url.SchemeIsHTTPOrHTTPS() ||
      browser->GetTabStripModel()->GetIndexOfWebContents(origem) ==
          TabStripModel::kNoTab) {
    return false;
  }
  BrowserView* janela = BrowserView::GetBrowserViewForBrowser(browser);
  if (!janela || !janela->GetWidget() || !janela->contents_container()) {
    return false;
  }
  // Uma prévia por janela: a nova toma o lugar da anterior.
  if (auto it = Previas().find(browser); it != Previas().end()) {
    std::unique_ptr<Previa> anterior = std::move(it->second);
    Previas().erase(it);
    anterior->Esconder();
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(anterior));
  }
  auto previa = std::make_unique<Previa>(browser, janela, origem);
  Previa* nova = previa.get();
  Previas()[browser] = std::move(previa);
  nova->Comecar(url, referrer, iniciador);
  return true;
}

}  // namespace navegador::previa
