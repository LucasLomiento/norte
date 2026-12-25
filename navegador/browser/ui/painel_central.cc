#include "navegador/browser/ui/painel_central.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "base/location.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "cc/paint/paint_flags.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/common/webui_url_constants.h"
#include "content/public/browser/web_contents.h"
#include "navegador/browser/ui/movimento.h"
#include "navegador/icones/menu/vector_icons.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/gfx/geometry/vector2d.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/gfx/render_text.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/gfx/text_utils.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/border.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/view_utils.h"
#include "url/gurl.h"

namespace navegador::painel {

gfx::FontList Fonte(int tamanho, gfx::Font::Weight peso) {
  return gfx::FontList()
      .DeriveWithSizeDelta(tamanho - gfx::FontList().GetFontSize())
      .DeriveWithWeight(peso);
}

bool Escuro(const views::View* view) {
  const ui::ColorProvider* cores = view->GetColorProvider();
  return !cores ||
         color_utils::IsDark(cores->GetColor(ui::kColorSysSurface));
}

SkColor Cor(const views::View* view, ui::ColorId id) {
  return view->GetColorProvider()->GetColor(id);
}

std::unique_ptr<gfx::RenderText> Texto(std::u16string_view texto,
                                       const gfx::FontList& fonte,
                                       SkColor cor,
                                       const gfx::Rect& area,
                                       size_t linhas,
                                       int entrelinha,
                                       gfx::ElideBehavior corte) {
  std::unique_ptr<gfx::RenderText> render = gfx::RenderText::CreateRenderText();
  render->SetText(texto);
  render->SetFontList(fonte);
  render->SetColor(cor);
  render->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  render->SetCursorEnabled(false);
  if (linhas > 1) {
    render->SetMultiline(true);
    render->SetMaxLines(linhas);
    render->SetWordWrapBehavior(gfx::WRAP_LONG_WORDS);
    render->SetMinLineHeight(entrelinha);
    // Do alto da área (no meio, um título de uma linha só descia em cima
    // do que vem embaixo dele).
    render->SetVerticalAlignment(gfx::ALIGN_TOP);
  }
  render->SetElideBehavior(corte);
  render->SetDisplayRect(area);
  return render;
}

void Escrever(gfx::Canvas* canvas,
              std::u16string_view texto,
              const gfx::FontList& fonte,
              SkColor cor,
              const gfx::Rect& area,
              gfx::ElideBehavior corte) {
  Texto(texto, fonte, cor, area, 1, 0, corte)->Draw(canvas);
}

int LarguraDaTecla(std::u16string_view texto) {
  return std::max(
      18, gfx::GetStringWidth(texto, Fonte(11, gfx::Font::Weight::MEDIUM)) +
              10);
}

int DesenharTecla(gfx::Canvas* canvas,
                  const views::View* view,
                  std::u16string_view texto,
                  int x,
                  int centro_y) {
  const int largura = LarguraDaTecla(texto);
  const gfx::Rect caixa(x, centro_y - 9, largura, 18);
  cc::PaintFlags contorno;
  contorno.setAntiAlias(true);
  contorno.setStyle(cc::PaintFlags::kStroke_Style);
  contorno.setStrokeWidth(1);
  contorno.setColor(Cor(view, ui::kColorSysDivider));
  gfx::RectF borda(caixa);
  borda.Inset(0.5f);
  canvas->DrawRoundRect(borda, 5, contorno);
  canvas->DrawStringRectWithFlags(
      texto, Fonte(11, gfx::Font::Weight::MEDIUM),
      Cor(view, ui::kColorSysOnSurfaceSubtle), caixa,
      gfx::Canvas::TEXT_ALIGN_CENTER);
  return largura;
}

// --- CampoDeBusca -------------------------------------------------------------

CampoDeBusca::CampoDeBusca() = default;
CampoDeBusca::~CampoDeBusca() = default;

bool CampoDeBusca::SkipDefaultKeyEventProcessing(const ui::KeyEvent& tecla) {
  return (tecla.key_code() == ui::VKEY_TAB && !tecla.IsControlDown()) ||
         (tecla.key_code() == ui::VKEY_ESCAPE && !tecla.IsControlDown() &&
          !tecla.IsShiftDown() && !tecla.IsAltDown()) ||
         views::Textfield::SkipDefaultKeyEventProcessing(tecla);
}

BEGIN_METADATA(CampoDeBusca)
END_METADATA

// --- Rodape ---------------------------------------------------------------------

Rodape::Rodape(std::u16string nota) : nota_(std::move(nota)) {
  SetCanProcessEventsWithinSubtree(false);
}

Rodape::~Rodape() = default;

void Rodape::SetDicas(std::vector<Dica> dicas) {
  dicas_ = std::move(dicas);
  SchedulePaint();
}

void Rodape::OnPaint(gfx::Canvas* canvas) {
  cc::PaintFlags fio;
  fio.setColor(Cor(this, ui::kColorSysDivider));
  canvas->DrawRect(gfx::RectF(0, 0, width(), 1), fio);
  const int centro = height() / 2;
  const gfx::FontList fonte = Fonte(12);
  // Até onde as teclas podem ir.
  int limite = width() - 18;
  if (!nota_.empty()) {
    const int largura_nota = gfx::GetStringWidth(nota_, fonte);
    const int x_nota = width() - 18 - largura_nota;
    const gfx::ImageSkia cadeado = gfx::CreateVectorIcon(
        icones_menu::kLockIcon, 13, Cor(this, ui::kColorSysOnSurfaceSubtle));
    canvas->DrawImageInt(cadeado, x_nota - 19, centro - 7);
    canvas->DrawStringRectWithFlags(
        nota_, fonte, Cor(this, ui::kColorSysOnSurfaceSubtle),
        gfx::Rect(x_nota, 0, largura_nota, height()), 0);
    limite = x_nota - 40;
  }
  int x = 18;
  for (const Dica& dica : dicas_) {
    const int largura_faz = gfx::GetStringWidth(dica.faz, fonte);
    if (x + 40 + largura_faz > limite) {
      break;
    }
    x += DesenharTecla(canvas, this, dica.tecla, x, centro) + 6;
    canvas->DrawStringRectWithFlags(
        dica.faz, fonte, Cor(this, ui::kColorSysOnSurfaceSubtle),
        gfx::Rect(x, 0, largura_faz, height()), 0);
    x += largura_faz + 16;
  }
}

void Rodape::OnThemeChanged() {
  views::View::OnThemeChanged();
  SchedulePaint();
}

BEGIN_METADATA(Rodape)
END_METADATA

// --- PainelCentral --------------------------------------------------------------

PainelCentral::PainelCentral(BrowserWindowInterface* browser,
                             int id,
                             const gfx::VectorIcon& icone)
    : browser_(browser), icone_(icone) {
  SetID(id);
  SetPaintToLayer();
  layer()->SetFillsBoundsOpaquely(false);
  layer()->SetBackgroundBlur(8);

  campo_ = AddChildView(std::make_unique<CampoDeBusca>());
  campo_->SetController(this);
  campo_->SetBorder(views::CreateEmptyBorder(gfx::Insets()));
  campo_->SetBackgroundEnabled(false);
  campo_->SetFontList(Fonte(18));
  campo_->SetTextColorId(ui::kColorSysOnSurface);
  campo_->SetPlaceholderTextColorId(ui::kColorSysOnSurfaceSubtle);

  browser_->GetTabStripModel()->AddObserver(this);
  janela_widget_.Observe(
      BrowserView::GetBrowserViewForBrowser(browser_)->GetWidget());
}

PainelCentral::~PainelCentral() {
  if (!janela_fechando_) {
    browser_->GetTabStripModel()->RemoveObserver(this);
  }
}

// static
views::View* PainelCentral::Area(BrowserWindowInterface* browser) {
  BrowserView* janela =
      browser ? BrowserView::GetBrowserViewForBrowser(browser) : nullptr;
  return janela && janela->GetWidget() && !janela->GetWidget()->IsClosed()
             ? janela->contents_container()
             : nullptr;
}

// static
PainelCentral* PainelCentral::Aberto(BrowserWindowInterface* browser, int id) {
  views::View* area = Area(browser);
  if (!area) {
    return nullptr;
  }
  for (views::View* filha : area->children()) {
    auto* painel = views::AsViewClass<PainelCentral>(filha);
    if (painel && painel->GetID() == id && !painel->fechando_) {
      return painel;
    }
  }
  return nullptr;
}

// static
void PainelCentral::Mostrar(BrowserWindowInterface* browser,
                            std::unique_ptr<PainelCentral> painel,
                            const std::u16string& texto) {
  views::View* area = Area(browser);
  std::vector<PainelCentral*> outros;
  for (views::View* filha : area->children()) {
    auto* outro = views::AsViewClass<PainelCentral>(filha);
    if (outro && !outro->fechando_) {
      outros.push_back(outro);
    }
  }
  PainelCentral* novo = area->AddChildView(std::move(painel));
  // Já no tamanho, sem esperar o layout: a entrada cresce a partir do centro
  // do cartão.
  novo->SetBoundsRect(area->GetLocalBounds());
  area->InvalidateLayout();
  novo->Focar(texto);
  // Depois: o foco vai direto de um campo pro outro, sem passar pela página.
  for (PainelCentral* outro : outros) {
    outro->Fechar();
  }
}

void PainelCentral::Focar(const std::u16string& texto) {
  const bool primeira_vez = std::exchange(primeira_vez_, false);
  const bool mudou = primeira_vez || !texto.empty();
  if (mudou) {
    campo_->SetText(texto);
  }
  campo_->SelectAll(/*reversed=*/false);
  if (views::FocusManager* foco = GetFocusManager(); primeira_vez && foco) {
    views::View* antes = foco->GetFocusedView();
    // Aberto por cima de outro painel, que vai sair: o de antes dele.
    for (views::View* pai = antes; pai; pai = pai->parent()) {
      if (auto* outro = views::AsViewClass<PainelCentral>(pai)) {
        antes = outro->foco_antes_.view();
        break;
      }
    }
    foco_antes_.SetView(antes);
  }
  campo_->RequestFocus();
  if (mudou) {
    AoFocar(primeira_vez);
  }
  if (primeira_vez) {
    Aparecer();
  }
}

void PainelCentral::Fechar() {
  if (fechando_) {
    return;
  }
  fechando_ = true;
  SetCanProcessEventsWithinSubtree(false);
  DevolverOFoco();
  const base::TimeDelta tempo = movimento::Duracao(base::Milliseconds(110));
  if (tempo.is_zero() || janela_fechando_) {
    Tirar();
    return;
  }
  views::AnimationBuilder()
      .OnEnded(
          base::BindOnce(&PainelCentral::Tirar, weak_factory_.GetWeakPtr()))
      .OnAborted(
          base::BindOnce(&PainelCentral::Tirar, weak_factory_.GetWeakPtr()))
      .Once()
      .SetDuration(tempo)
      .SetOpacity(layer(), 0.0f, gfx::Tween::EASE_IN);
}

void PainelCentral::OnPaint(gfx::Canvas* canvas) {
  // A página atrás, escurecida (e desfocada pela camada).
  canvas->DrawColor(SkColorSetARGB(0x66, 0x00, 0x00, 0x00));

  const gfx::Rect lugar = Cartao();
  const gfx::RectF cartao(lugar);
  cc::PaintFlags sombra;
  sombra.setAntiAlias(true);
  sombra.setColor(SK_ColorTRANSPARENT);
  sombra.setLooper(gfx::CreateShadowDrawLooper(
      {gfx::ShadowValue(gfx::Vector2d(0, 16), 56,
                        SkColorSetA(SK_ColorBLACK, 0x70)),
       gfx::ShadowValue(gfx::Vector2d(0, 2), 10,
                        SkColorSetA(SK_ColorBLACK, 0x40))}));
  canvas->DrawRoundRect(cartao, kRaio, sombra);
  cc::PaintFlags fundo;
  fundo.setAntiAlias(true);
  fundo.setColor(Cor(this, ui::kColorSysSurface));
  canvas->DrawRoundRect(cartao, kRaio, fundo);
  cc::PaintFlags borda;
  borda.setAntiAlias(true);
  borda.setStyle(cc::PaintFlags::kStroke_Style);
  borda.setStrokeWidth(1);
  borda.setColor(Cor(this, ui::kColorSysDivider));
  gfx::RectF contorno = cartao;
  contorno.Inset(0.5f);
  canvas->DrawRoundRect(contorno, kRaio, borda);

  // O ícone antes do campo e, à direita dele, o "esc".
  canvas->DrawImageInt(
      gfx::CreateVectorIcon(*icone_, 20,
                            Cor(this, ui::kColorSysOnSurfaceSecondary)),
      lugar.x() + 22, lugar.y() + (kCabecalho - 20) / 2);
  const int x_esc = lugar.right() - 18 - 30;
  DesenharTecla(canvas, this, u"esc", x_esc, lugar.y() + kCabecalho / 2);
  if (lugar.height() > kCabecalho) {
    PintarFio(canvas, lugar, lugar.y() + kCabecalho);
  }
  PintarCartao(canvas, lugar, x_esc);
}

void PainelCentral::PintarFio(gfx::Canvas* canvas,
                              const gfx::Rect& cartao,
                              int y) const {
  cc::PaintFlags fio;
  fio.setColor(Cor(this, ui::kColorSysDivider));
  canvas->DrawRect(gfx::RectF(cartao.x(), y, cartao.width(), 1), fio);
}

bool PainelCentral::OnMousePressed(const ui::MouseEvent& evento) {
  // Clicar fora do cartão fecha (como a prévia de link).
  if (!Cartao().Contains(evento.location())) {
    Fechar();
    return true;
  }
  return false;
}

void PainelCentral::OnThemeChanged() {
  views::View::OnThemeChanged();
  SchedulePaint();
}

void PainelCentral::AddedToWidget() {
  views::View::AddedToWidget();
  observado_ = GetFocusManager();
  if (observado_) {
    observado_->AddFocusChangeListener(this);
  }
  cliques_ = views::EventMonitor::CreateWindowMonitor(
      this, GetWidget()->GetNativeWindow(),
      {ui::EventType::kMousePressed, ui::EventType::kMouseReleased});
}

void PainelCentral::RemovedFromWidget() {
  cliques_.reset();
  if (observado_) {
    observado_->RemoveFocusChangeListener(this);
    observado_ = nullptr;
  }
  views::View::RemovedFromWidget();
}

void PainelCentral::OnDidChangeFocus(views::View* antes, views::View* agora) {
  // Dentro da área da página (a de uma aba que fechou, por exemplo) o painel
  // continua valendo; fora dela, a pessoa foi fazer outra coisa, e ele ficaria
  // na frente do resultado.
  if (!agora || fechando_ || !parent() || parent()->Contains(agora)) {
    return;
  }
  // Fora do aviso: fechar mexe no foco.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(&PainelCentral::FecharSeSemFoco,
                                weak_factory_.GetWeakPtr()));
}

void PainelCentral::OnEvent(const ui::Event& evento) {
  if (!evento.IsMouseEvent() || !evento.AsMouseEvent()->IsLeftMouseButton() ||
      !parent()) {
    return;
  }
  const bool fora = !parent()->GetBoundsInScreen().Contains(
      cliques_->GetLastMouseLocation());
  if (evento.type() == ui::EventType::kMousePressed) {
    apertou_fora_ = fora;
    return;
  }
  // Ao soltar, e depois do que o clique faz: a lupa, que abre o painel, com
  // ele já aberto fecha.
  if (std::exchange(apertou_fora_, false) && fora && !fechando_) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&PainelCentral::Fechar, weak_factory_.GetWeakPtr()));
  }
}

void PainelCentral::OnFocusManagerDestroying(views::FocusManager* foco) {
  observado_ = nullptr;
}

void PainelCentral::FecharSeSemFoco() {
  views::FocusManager* foco = GetFocusManager();
  const views::View* onde = foco ? foco->GetFocusedView() : nullptr;
  if (onde && !segurar_ && !foco_volta_ && !parent()->Contains(onde)) {
    Fechar();
  }
}

void PainelCentral::OnTabStripModelChanged(
    TabStripModel* modelo,
    const TabStripModelChange& mudanca,
    const TabStripSelectionChange& selecao) {
  // Trocou de aba (ou de espaço).
  if (selecao.active_tab_changed() && !segurar_) {
    Fechar();
  }
}

void PainelCentral::OnWidgetDestroying(views::Widget* widget) {
  janela_fechando_ = true;
  cliques_.reset();
  janela_widget_.Reset();
  browser_->GetTabStripModel()->RemoveObserver(this);
}

bool PainelCentral::TemOFoco() {
  views::FocusManager* foco = GetFocusManager();
  if (!foco) {
    return false;
  }
  const views::View* onde = foco->GetFocusedView();
  // Com a janela sem foco, o dela fica guardado.
  return Contains(onde ? onde : foco->GetStoredFocusView());
}

// O foco volta pra quem o tinha, ou pra página (senão fica em lugar nenhum),
// mas só se ainda está no painel: quem fechou trocando de aba já pôs o foco no
// lugar (o Ctrl+T, no endereço).
void PainelCentral::DevolverOFoco() {
  if (janela_fechando_ || !TemOFoco()) {
    return;
  }
  content::WebContents* ativa =
      browser_->GetTabStripModel()->GetActiveWebContents();
  views::View* antes = foco_antes_.view();
  // O clique que fecha o painel pode ter aberto um balão: pedir o foco agora
  // ativaria a janela e fecharia ele (Wayland). Fica guardado pra volta.
  if (GetWidget() && !GetWidget()->IsActive()) {
    if (!antes || !antes->IsFocusable()) {
      BrowserView* janela = BrowserView::GetBrowserViewForBrowser(browser_);
      antes = janela ? janela->GetActiveContentsWebView() : nullptr;
    }
    GetFocusManager()->SetStoredFocusView(antes);
    return;
  }
  // A última aba do espaço, fechada pela lista, deixa uma "Nova aba": nela o
  // foco é do endereço, como no Ctrl+T.
  if (ativa && ativa->GetVisibleURL() == GURL(chrome::kChromeUINewTabURL) &&
      (!antes || (parent() && parent()->Contains(antes)))) {
    if (BrowserView* janela = BrowserView::GetBrowserViewForBrowser(browser_)) {
      janela->SetFocusToLocationBar(/*is_user_initiated=*/false);
      return;
    }
  }
  if (antes && antes->IsFocusable()) {
    antes->RequestFocus();
  } else if (ativa) {
    ativa->Focus();
  }
}

void PainelCentral::Aparecer() {
  if (!movimento::Permitido()) {
    return;
  }
  // Cresce um pouco a partir do centro do cartão, aparecendo.
  const gfx::Point centro = Cartao().CenterPoint();
  gfx::Transform inicio;
  inicio.Translate(centro.x(), centro.y());
  inicio.Scale(0.97, 0.97);
  inicio.Translate(-centro.x(), -centro.y());
  layer()->SetTransform(inicio);
  layer()->SetOpacity(0.0f);
  views::AnimationBuilder()
      .Once()
      .SetDuration(base::Milliseconds(170))
      .SetOpacity(layer(), 1.0f, gfx::Tween::EASE_OUT)
      .SetTransform(layer(), gfx::Transform(), gfx::Tween::FAST_OUT_SLOW_IN);
}

void PainelCentral::Tirar() {
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(
          [](base::WeakPtr<PainelCentral> painel) {
            if (!painel || !painel->parent()) {
              return;
            }
            // Voltar pra aba de antes enquanto o painel some devolve o foco
            // pro campo dele.
            painel->DevolverOFoco();
            views::View* pai = painel->parent();
            pai->RemoveChildViewT(painel.get());
            pai->InvalidateLayout();
          },
          weak_factory_.GetWeakPtr()));
}

BEGIN_METADATA(PainelCentral)
END_METADATA

}  // namespace navegador::painel
