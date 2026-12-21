#include "navegador/browser/ui/downloads/botao.h"

#include <algorithm>
#include <map>
#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "cc/paint/paint_flags.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/download/bubble/download_toolbar_ui_controller.h"
#include "navegador/browser/ui/downloads/cometa.h"
#include "navegador/browser/ui/downloads/ponte.h"
#include "navegador/browser/ui/movimento.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/highlight_path_generator.h"
#include "ui/views/view.h"
#include "ui/views/view_tracker.h"
#include "ui/views/widget/widget.h"

namespace navegador::downloads {

namespace {

constexpr int kTamanho = 28;
constexpr int kIcone = 16;
constexpr float kRaioDoAnel = 11.5f;

class BotaoDeDownloads;

std::map<BrowserWindowInterface*, BotaoDeDownloads*>& Botoes() {
  static base::NoDestructor<std::map<BrowserWindowInterface*,
                                     BotaoDeDownloads*>>
      botoes;
  return *botoes;
}

class BotaoDeDownloads : public views::Button {
  METADATA_HEADER(BotaoDeDownloads, views::Button)

 public:
  explicit BotaoDeDownloads(BrowserWindowInterface* browser)
      : views::Button(base::BindRepeating(&BotaoDeDownloads::Abrir,
                                          base::Unretained(this))),
        browser_(browser) {
    SetPreferredSize(gfx::Size(kTamanho, kTamanho));
    SetTooltipText(u"Downloads");
    GetViewAccessibility().SetName(u"Downloads");
    views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::ON);
    views::InkDrop::Get(this)->SetBaseColor(
        kColorTabForegroundInactiveFrameActive);
    views::InstallRoundRectHighlightPathGenerator(this, gfx::Insets(), 6);
    Botoes()[browser_] = this;
  }

  ~BotaoDeDownloads() override {
    auto it = Botoes().find(browser_);
    if (it != Botoes().end() && it->second == this) {
      Botoes().erase(it);
    }
  }

  // À vista de verdade (com a lateral escondida, ele existe mas fica fora da
  // parte visível dela).
  bool AVista() const {
    return GetWidget() && IsDrawn() && !GetVisibleBounds().IsEmpty() &&
           GetVisibleBounds().width() >= width() / 2;
  }

  void Atualizar(const Progresso& progresso) {
    progresso_ = progresso;
    if (!Girando()) {
      giro_.Stop();
    }
    if (views::View* anel = anel_.view()) {
      if (AVista()) {
        TirarAnel(anel);
      } else {
        AtualizarAnel(anel, progresso_);
      }
    }
    // O relógio do giro liga na pintura (só gira o que está à vista).
    SchedulePaint();
  }

  // Um download começou. Com o botão à vista, o anel em volta dele já avisa;
  // com a lateral escondida, o cometa leva o aviso do ponteiro até o canto
  // onde o botão fica, e o anel do canto mostra o progresso (cometa.h).
  void Iniciou() {
    views::Widget* janela = GetWidget();
    if (AVista() || !janela || !janela->IsVisible() || janela->IsMinimized()) {
      return;
    }
    if (views::View* area = Paginas()) {
      LancarCometa(area, base::BindOnce(&BotaoDeDownloads::Pousou,
                                        weak_factory_.GetWeakPtr()));
    }
  }

  // As cores vêm do tema e a pintura fica guardada: sem repintar, o desenho
  // ficava com as cores de antes ao trocar claro/escuro ou a cor do espaço.
  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    SchedulePaint();
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    // A lateral abriu com o anel no canto: o botão mostra o progresso.
    if (anel_.view() && AVista()) {
      TirarAnel(anel_.view());
    }
    // Girando e à vista (está pintando): o relógio do giro roda. Fora de
    // vista ele para (`Girar`), e volta aqui quando o botão reaparece.
    if (Girando() && !giro_.IsRunning()) {
      giro_.Start(FROM_HERE, base::Milliseconds(30),
                  base::BindRepeating(&BotaoDeDownloads::Girar,
                                      base::Unretained(this)));
    }
    const ui::ColorProvider* cores = GetColorProvider();
    const SkColor cor = cores->GetColor(kColorTabForegroundInactiveFrameActive);
    const gfx::PointF centro(width() / 2.0f, height() / 2.0f);
    const gfx::ImageSkia icone = gfx::CreateVectorIcon(
        kDownloadIcon, progresso_.quantos > 0 ? kIcone - 4 : kIcone, cor);
    canvas->DrawImageInt(icone, (width() - icone.width()) / 2,
                         (height() - icone.height()) / 2);

    if (progresso_.quantos > 0) {
      const SkColor destaque = cores->GetColor(ui::kColorAccent);
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setStyle(cc::PaintFlags::kStroke_Style);
      flags.setStrokeWidth(2);
      flags.setStrokeCap(cc::PaintFlags::kRound_Cap);
      flags.setColor(SkColorSetA(cor, 0x40));
      canvas->DrawCircle(centro, kRaioDoAnel, flags);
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
      flags.setColor(destaque);
      canvas->DrawPath(arco.detach(), flags);
    } else if (progresso_.concluido_novo) {
      // Terminou e ninguém abriu ainda: um ponto no canto, como no Dia.
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setColor(cores->GetColor(ui::kColorAccent));
      canvas->DrawCircle(gfx::PointF(width() - 7.0f, 7.0f), 3, flags);
    }
  }

 private:
  void Abrir() {
    if (auto* controle = DownloadToolbarUIController::From(browser_)) {
      controle->InvokeUI();
    } else {
      chrome::ShowDownloads(browser_);
    }
  }

  // As páginas da janela, onde o cometa e o anel do canto ficam.
  views::View* Paginas() {
    BrowserView* browser_view = BrowserView::GetBrowserViewForBrowser(browser_);
    return browser_view ? browser_view->contents_container() : nullptr;
  }

  // O cometa chegou ao canto: o anel aparece ali (ou continua, se outro
  // download já tinha posto).
  void Pousou() {
    if (AVista()) {
      return;
    }
    if (views::View* anel = anel_.view()) {
      AtualizarAnel(anel, progresso_);
      return;
    }
    if (views::View* area = Paginas()) {
      anel_.SetView(PorAnel(area, progresso_));
    }
  }

  // Com movimento reduzido, o arco de tamanho desconhecido fica parado.
  bool Girando() const {
    return progresso_.quantos > 0 && !progresso_.tamanho_conhecido &&
           movimento::Permitido();
  }

  void Girar() {
    angulo_ = (angulo_ + 12) % 360;
    // Fora de vista (lateral escondida, janela minimizada) o relógio para:
    // são 33 acordadas por segundo por janela, e um download parado ou
    // pausado deixava ele rodando sem fim. A pintura liga de novo.
    if (AVista() && GetWidget()->IsVisible() && !GetWidget()->IsMinimized()) {
      SchedulePaint();
    } else {
      giro_.Stop();
    }
  }

  raw_ptr<BrowserWindowInterface> browser_;
  Progresso progresso_;
  int angulo_ = 0;
  base::RepeatingTimer giro_;
  // O anel do canto, enquanto existe (ele some sozinho).
  views::ViewTracker anel_;
  base::WeakPtrFactory<BotaoDeDownloads> weak_factory_{this};
};

BEGIN_METADATA(BotaoDeDownloads)
END_METADATA

void Ligar() {
  static bool ligado = false;
  if (ligado) {
    return;
  }
  ligado = true;
  DefinirAncora(base::BindRepeating([](BrowserWindowInterface* browser) {
    auto it = Botoes().find(browser);
    return it != Botoes().end() && it->second->AVista()
               ? static_cast<views::View*>(it->second)
               : nullptr;
  }));
  DefinirAvisoDeInicio(base::BindRepeating([](BrowserWindowInterface* browser) {
    if (auto it = Botoes().find(browser); it != Botoes().end()) {
      it->second->Iniciou();
    }
  }));
  DefinirAvisoDeProgresso(base::BindRepeating(
      [](BrowserWindowInterface* browser, const Progresso& progresso) {
        if (auto it = Botoes().find(browser); it != Botoes().end()) {
          it->second->Atualizar(progresso);
        }
      }));
}

}  // namespace

std::unique_ptr<views::View> CriarBotao(BrowserWindowInterface* browser) {
  Ligar();
  return std::make_unique<BotaoDeDownloads>(browser);
}

}  // namespace navegador::downloads
