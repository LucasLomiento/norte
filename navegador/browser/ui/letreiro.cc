#include "navegador/browser/ui/letreiro.h"

#include <algorithm>
#include <memory>
#include <string>

#include "base/functional/bind.h"
#include "base/location.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_multi_source_observation.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "content/public/browser/web_contents.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/ui/containers/containers_ui.h"
#include "navegador/browser/ui/pilula.h"
#include "navegador/browser/ui/visual.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/point_f.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/text_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

namespace navegador::letreiro {

namespace {

constexpr int kAltura = 40;
constexpr int kLarguraMaxima = 360;
constexpr int kAntes = 16;
constexpr int kDepois = 20;
constexpr int kVao = 10;
constexpr float kRaioDaBolinha = 5.0f;
constexpr int kDesvio = 6;
constexpr base::TimeDelta kEntrar = base::Milliseconds(140);
constexpr base::TimeDelta kParado = base::Milliseconds(800);
constexpr base::TimeDelta kSair = base::Milliseconds(220);

// Nome do espaço na Bricolage Grotesque, como no cabeçalho da lateral
// (TituloDoEspaco, em espacos.cc).
gfx::FontList FonteDoNome() {
  return gfx::FontList(
      {"Bricolage Grotesque", gfx::FontList().GetPrimaryFont().GetFontName()},
      gfx::Font::NORMAL, 16, gfx::Font::Weight::SEMIBOLD);
}

gfx::FontList FonteDoEmoji() {
  return gfx::FontList().DeriveWithSizeDelta(16 -
                                             gfx::FontList().GetFontSize());
}

// Recolhida, a lateral tem só os px da borda; flutuando por cima da página
// ela alarga, mesmo recolhida.
bool AVista(const views::View* lateral) {
  return lateral && lateral->IsDrawn() &&
         lateral->width() > visual::kLateralRecolhida;
}

class Letreiro : public views::View, public views::ViewObserver {
  METADATA_HEADER(Letreiro, views::View)

 public:
  Letreiro() : fonte_(FonteDoNome()), fonte_do_emoji_(FonteDoEmoji()) {
    pilula::Preparar(this, pilula::kIdLetreiro);
    // Só mostra: o clique passa pra página.
    SetCanProcessEventsWithinSubtree(false);
    GetViewAccessibility().SetRole(ax::mojom::Role::kStatus);
  }

  // Trocas seguidas usam a mesma pílula: o conteúdo muda e ela dá só o passo
  // pro lado, sem apagar e acender.
  void Mostrar(const espacos::Espaco& espaco,
               views::View* lateral,
               bool pra_frente) {
    weak_factory_.InvalidateWeakPtrs();
    nome_ = base::UTF8ToUTF16(espaco.nome);
    emoji_ = base::UTF8ToUTF16(espaco.icone);
    cor_ = espaco.cor;
    marca_ = emoji_.empty() ? static_cast<int>(2 * kRaioDaBolinha)
                            : gfx::GetStringWidth(emoji_, fonte_do_emoji_);
    Olhar(parent());
    Olhar(lateral);
    Posicionar();
    SchedulePaint();
    pilula::Aparecer(this, kEntrar, pra_frente ? kDesvio : -kDesvio);
    tempo_.Start(FROM_HERE, kEntrar + kParado,
                 base::BindOnce(&Letreiro::Esconder, base::Unretained(this)));
    // Com a lateral escondida, nada mais diz ao leitor de tela que o espaço
    // é outro.
    GetViewAccessibility().SetName(u"Espaço: " + nome_);
    GetViewAccessibility().AnnouncePolitely(u"Espaço: " + nome_);
  }

  // views::View:
  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    SchedulePaint();
  }

  void OnPaint(gfx::Canvas* canvas) override {
    const ui::ColorProvider* cores = GetColorProvider();
    pilula::PintarFundo(canvas, this);
    if (emoji_.empty()) {
      containers::PintarBolinha(
          canvas, gfx::PointF(kAntes + kRaioDaBolinha, height() / 2.0f),
          kRaioDaBolinha, containers::Cor(cor_),
          cores->GetColor(ui::kColorToastBackground));
    } else {
      canvas->DrawStringRectWithFlags(
          emoji_, fonte_do_emoji_, cores->GetColor(ui::kColorToastForeground),
          gfx::Rect(kAntes, 0, marca_, height()),
          gfx::Canvas::NO_SUBPIXEL_RENDERING | gfx::Canvas::NO_ELLIPSIS);
    }
    const int x = kAntes + marca_ + kVao;
    canvas->DrawStringRectWithFlags(
        nome_, fonte_, cores->GetColor(ui::kColorToastForeground),
        gfx::Rect(x, 0, std::max(0, width() - x - kDepois), height()),
        gfx::Canvas::NO_SUBPIXEL_RENDERING);
  }

  // views::ViewObserver (a área das páginas e a lateral):
  void OnViewBoundsChanged(views::View* vista) override {
    if (vista == parent()) {
      Posicionar();
    } else if (AVista(vista)) {
      Dispensar();
    }
  }
  void OnViewVisibilityChanged(views::View* vista,
                               views::View* de_onde,
                               bool visivel) override {
    if (vista != parent() && AVista(vista)) {
      Dispensar();
    }
  }
  void OnViewIsDeleting(views::View* vista) override {
    olhando_.RemoveObservation(vista);
  }

 private:
  void Olhar(views::View* vista) {
    if (!olhando_.IsObservingSource(vista)) {
      olhando_.AddObservation(vista);
    }
  }

  // No terço de cima da página, no meio.
  void Posicionar() {
    const views::View* area = parent();
    const int pedida = std::min(
        kLarguraMaxima,
        kAntes + marca_ + kVao + gfx::GetStringWidth(nome_, fonte_) + kDepois);
    const int largura =
        std::clamp(area->width() - 2 * pilula::kMargem, 0, pedida);
    SetBounds((area->width() - largura) / 2,
              std::max(2 * pilula::kMargem, area->height() / 6), largura,
              kAltura);
  }

  void Esconder() { pilula::Sumir(weak_factory_.GetWeakPtr(), kSair); }

  void Dispensar() {
    if (!GetVisible()) {
      return;  // Já de saída: a lateral muda de largura a cada quadro.
    }
    weak_factory_.InvalidateWeakPtrs();
    tempo_.Stop();
    pilula::Dispensar(weak_factory_.GetWeakPtr());
  }

  const gfx::FontList fonte_;
  const gfx::FontList fonte_do_emoji_;
  std::u16string nome_;
  std::u16string emoji_;
  std::string cor_;
  // Largura da bolinha ou do emoji.
  int marca_ = 0;
  base::OneShotTimer tempo_;
  base::ScopedMultiSourceObservation<views::View, views::ViewObserver> olhando_{
      this};
  base::WeakPtrFactory<Letreiro> weak_factory_{this};
};

BEGIN_METADATA(Letreiro)
END_METADATA

}  // namespace

void Mostrar(BrowserWindowInterface* browser,
             views::View* lateral,
             const espacos::Espaco& espaco,
             bool pra_frente) {
  BrowserView* janela = BrowserView::GetBrowserViewForBrowser(browser);
  views::View* area = janela ? janela->contents_container() : nullptr;
  if (!area || !area->IsDrawn() || !janela->GetWidget() ||
      !janela->GetWidget()->IsVisible() || janela->GetWidget()->IsMinimized() ||
      !lateral || AVista(lateral)) {
    return;
  }
  // Vídeo (ou outro site) em tela cheia: nada por cima.
  content::WebContents* ativa =
      browser->GetTabStripModel()->GetActiveWebContents();
  if (ativa && ativa->IsFullscreen()) {
    return;
  }
  auto* letreiro =
      views::AsViewClass<Letreiro>(pilula::Achar(area, pilula::kIdLetreiro));
  if (!letreiro) {
    letreiro = area->AddChildView(std::make_unique<Letreiro>());
  }
  letreiro->Mostrar(espaco, lateral, pra_frente);
}

}  // namespace navegador::letreiro
