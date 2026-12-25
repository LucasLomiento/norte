#include "navegador/browser/ui/alternador.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "base/check_op.h"
#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/location.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/ref_counted.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/cancelable_task_tracker.h"
#include "base/task/single_thread_task_runner.h"
#include "base/task/task_traits.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "build/build_config.h"
#include "cc/paint/paint_flags.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/resource_coordinator/tab_lifecycle_unit_external.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tab_ui_helper.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/browser/ui/tabs/tab_strip_user_gesture_details.h"
#include "chrome/browser/ui/thumbnails/thumbnail_image.h"
#include "chrome/browser/ui/thumbnails/thumbnail_tab_helper.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "components/favicon/content/content_favicon_driver.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/prefs/pref_service.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tabs/public/split_tab_data.h"
#include "components/tabs/public/tab_interface.h"
#include "components/viz/common/frame_sinks/copy_output_result.h"
#include "content/public/browser/render_widget_host_view.h"
#include "content/public/browser/visibility.h"
#include "content/public/browser/web_contents.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/containers/fixos.h"
#include "navegador/browser/divisao/arvore.h"
#include "navegador/browser/divisao/divisao.h"
#include "navegador/browser/ui/matiz.h"
#include "navegador/browser/ui/movimento.h"
#include "navegador/browser/ui/painel_central.h"
#include "navegador/browser/ui/visual.h"
#include "navegador/icones/menu/vector_icons.h"
#include "skia/ext/image_operations.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkRRect.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/aura/window.h"
#include "ui/aura/window_tracker.h"
#include "ui/aura/window_tree_host.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/events/event.h"
#include "ui/events/event_constants.h"
#include "ui/events/event_handler.h"
#include "ui/events/event_target.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/codec/jpeg_codec.h"
#include "ui/gfx/codec/png_codec.h"
#include "ui/gfx/color_analysis.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/font.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/gfx/geometry/vector2d.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/gfx/render_text.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/gfx/text_constants.h"
#include "ui/gfx/text_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/animation_builder.h"
#include "ui/views/animation/animation_delegate_views.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_observer.h"
#include "url/gurl.h"

#if BUILDFLAG(IS_OZONE)
#include "ui/ozone/public/ozone_platform.h"
#include "ui/ozone/public/platform_menu_utils.h"
#elif BUILDFLAG(IS_WIN)
#include "ui/events/win/system_event_state_lookup.h"
#endif

namespace navegador::alternador {

namespace {

// Quem só quer a última aba solta o Ctrl antes disto e não vê cartão nenhum.
constexpr auto kEspera = base::Milliseconds(140);
// Quando as miniaturas começam a ser lidas, pra já estarem lá.
constexpr auto kAdiantar = base::Milliseconds(60);
// Com o Tab preso, uma aba a cada tanto.
constexpr auto kRitmo = base::Milliseconds(90);

constexpr size_t kMaximo = 10;
constexpr int kColunas = 5;

constexpr int kRaio = 16;
constexpr int kRaioDoRealce = 12;
constexpr int kRaioDaMiniatura = 8;
// Do cartão até a borda da página, e dele até as abas.
constexpr int kMargem = 28;
constexpr int kFolga = 12;
// Da miniatura até a borda do realce, e entre um lugar e outro.
constexpr int kRespiro = 8;
constexpr int kVao = 4;
// O ícone e o título, embaixo da miniatura.
constexpr int kLegenda = 34;
constexpr int kIcone = 16;
constexpr int kMaiorMiniatura = 208;
constexpr int kMenorMiniatura = 72;
// Sem miniatura, o ícone do site no meio dela (maior só se o site tem maior).
constexpr int kIconeGrande = 32;
constexpr int kMaiorIconeGrande = 40;

// O lado do quadrado em que a divisão é desenhada antes de virar miniatura.
constexpr int kMalha = 10000;

// O Ctrl está apertado, pelo último evento que chegou?
bool CtrlApertado() {
#if BUILDFLAG(IS_OZONE)
  const ui::PlatformMenuUtils* const teclas =
      ui::OzonePlatform::GetInstance()->GetPlatformMenuUtils();
  return teclas && (teclas->GetCurrentKeyModifiers() & ui::EF_CONTROL_DOWN);
#elif BUILDFLAG(IS_WIN)
  return ui::win::IsCtrlPressed();
#else
  return false;
#endif
}

// --- As abas -----------------------------------------------------------------

// Um lugar na lista: uma aba, ou as da mesma divisão, que contam como uma.
struct Item {
  // Na ordem dos painéis.
  std::vector<tabs::TabHandle> abas;
  // A usada por último entre elas: é pra ela que se vai.
  tabs::TabHandle principal;
  std::pair<bool, base::Time> usada;
};

// Se a pessoa já viu a aba, e quando. A que nunca foi vista (aberta ao fundo)
// tem só a hora em que nasceu, e passava na frente das usadas de verdade.
std::pair<bool, base::Time> UsadaEm(tabs::TabInterface* aba) {
  const auto* const vida =
      resource_coordinator::TabLifecycleUnitExternal::FromWebContents(
          aba->GetContents());
  const TabUIHelper* const ajudante = TabUIHelper::From(aba);
  return {!ajudante || !ajudante->NuncaVista(),
          vida ? vida->GetLastFocusedTime() : base::Time()};
}

// As abas do espaço na tela, a ativa primeiro e as outras da usada há menos
// tempo pra usada há mais tempo. As de sites fixados também: estão abertas,
// só moram em outro lugar da lateral.
std::vector<Item> AbasPorUso(TabStripModel* modelo) {
  std::optional<tab_groups::TabGroupId> grupo = modelo->GetFocusedGroup();
  if (!grupo) {
    grupo = espacos::GrupoVisivel(modelo);
  }
  tabs::TabInterface* const ativa = modelo->GetActiveTab();
  std::set<split_tabs::SplitTabId> divisoes;
  std::vector<Item> itens;
  for (int i = 0; i < modelo->count(); ++i) {
    tabs::TabInterface* const aba = modelo->GetTabAtIndex(i);
    if (grupo && aba->GetGroup() != grupo) {
      continue;
    }
    std::vector<tabs::TabInterface*> juntas = {aba};
    if (const std::optional<split_tabs::SplitTabId> divisao = aba->GetSplit()) {
      if (!divisoes.insert(*divisao).second) {
        continue;
      }
      juntas = modelo->GetSplitData(*divisao)->ListTabs();
    }
    Item item;
    for (tabs::TabInterface* const junta : juntas) {
      const std::pair<bool, base::Time> usada =
          junta == ativa ? std::pair(true, base::Time::Max()) : UsadaEm(junta);
      if (item.abas.empty() || usada > item.usada) {
        item.principal = junta->GetHandle();
        item.usada = usada;
      }
      item.abas.push_back(junta->GetHandle());
    }
    itens.push_back(std::move(item));
  }
  std::ranges::stable_sort(itens, std::greater<>(), &Item::usada);
  if (itens.size() > kMaximo) {
    itens.erase(itens.begin() + kMaximo, itens.end());
  }
  return itens;
}

// O nome que a aba tem na lateral (o do site fixado, se ela é de um).
std::u16string TituloDe(BrowserWindowInterface* browser,
                        tabs::TabInterface* aba) {
  if (!aba) {
    return u"Sem título";
  }
  if (const std::optional<std::string> fixado =
          fixos::SiteDaAba(aba->GetContents())) {
    const std::optional<fixos::Site> site =
        fixos::SitePorId(browser->GetProfile()->GetOriginalProfile(), *fixado);
    if (site && !site->titulo.empty()) {
      return base::UTF8ToUTF16(site->titulo);
    }
  }
  const TabUIHelper* const ajudante = TabUIHelper::From(aba);
  std::u16string titulo =
      ajudante ? ajudante->GetTitle() : aba->GetContents()->GetTitle();
  return titulo.empty() ? std::u16string(u"Sem título") : titulo;
}

// Nulo sem ícone do site (o da aba seria o globo do Chromium).
gfx::ImageSkia IconeDe(tabs::TabInterface* aba,
                       const ui::ColorProvider* cores) {
  const auto* const site =
      favicon::ContentFaviconDriver::FromWebContents(aba->GetContents());
  TabUIHelper* const ajudante = TabUIHelper::From(aba);
  return site && site->FaviconIsValid() && ajudante
             ? ajudante->GetFavicon().Rasterize(cores)
             : gfx::ImageSkia();
}

// --- As miniaturas -----------------------------------------------------------

// O pedaço de `inteira` com a proporção de `alvo`, do alto da página, que é o
// que a pessoa reconhece.
gfx::Rect Recorte(const gfx::Size& inteira, const gfx::Size& alvo) {
  const double proporcao = static_cast<double>(alvo.width()) / alvo.height();
  const int largura =
      std::clamp(static_cast<int>(std::lround(inteira.height() * proporcao)), 1,
                 inteira.width());
  const int altura =
      std::clamp(static_cast<int>(std::lround(inteira.width() / proporcao)), 1,
                 inteira.height());
  return gfx::Rect((inteira.width() - largura) / 2, 0, largura, altura);
}

// Fora da thread da interface: são até dez.
SkBitmap Decodificar(ThumbnailImage::CompressedThumbnailData jpeg,
                     const gfx::Size& pixels) {
  const SkBitmap inteira = gfx::JPEGCodec::Decode(jpeg->data);
  SkBitmap recorte;
  if (inteira.drawsNothing() ||
      !inteira.extractSubset(
          &recorte,
          gfx::RectToSkIRect(
              Recorte(gfx::Size(inteira.width(), inteira.height()), pixels)))) {
    return SkBitmap();
  }
  return recorte.width() <= pixels.width()
             ? recorte
             : skia::ImageOperations::Resize(recorte,
                                             skia::ImageOperations::RESIZE_BEST,
                                             pixels.width(), pixels.height());
}

// --- O desenho ---------------------------------------------------------------

struct Grade {
  gfx::Rect cartao;
  gfx::Size miniatura;
  int colunas = 1;
  // Na ordem das abas, nas coordenadas da página.
  std::vector<gfx::Rect> lugares;
};

int AlturaDaMiniatura(int largura) {
  return largura * 9 / 16;
}

gfx::Size Lugar(int miniatura) {
  return gfx::Size(miniatura + 2 * kRespiro,
                   kRespiro + AlturaDaMiniatura(miniatura) + kLegenda);
}

// As maiores miniaturas que cabem na página: em até duas linhas ou, se elas
// ficariam pequenas demais (janela estreita), em quantas precisar.
Grade Medir(const gfx::Size& area, int quantas) {
  const int largura = area.width() - 2 * (kMargem + kFolga);
  const int altura = area.height() - 2 * (kMargem + kFolga);
  int miniatura = kMenorMiniatura;
  int por_linha = 1;
  const auto cabe = [&](int linhas_no_maximo, int menor) {
    for (int m = kMaiorMiniatura; m >= menor; m -= 8) {
      const gfx::Size lugar = Lugar(m);
      const int colunas =
          std::min(kColunas, (largura + kVao) / (lugar.width() + kVao));
      if (colunas < 1) {
        continue;
      }
      const int linhas = (quantas + colunas - 1) / colunas;
      if (linhas <= linhas_no_maximo &&
          linhas * (lugar.height() + kVao) - kVao <= altura) {
        miniatura = m;
        // Linhas parecidas: seis abas são três e três, não cinco e uma.
        por_linha = (quantas + linhas - 1) / linhas;
        return true;
      }
    }
    return false;
  };
  if (!cabe(2, 136)) {
    cabe(quantas, kMenorMiniatura);
  }

  const gfx::Size lugar = Lugar(miniatura);
  const auto extensao = [&](int colunas) {
    return colunas * (lugar.width() + kVao) - kVao;
  };
  const int linhas = (quantas + por_linha - 1) / por_linha;
  Grade grade;
  grade.miniatura = gfx::Size(miniatura, AlturaDaMiniatura(miniatura));
  grade.colunas = por_linha;
  grade.cartao = gfx::Rect(area);
  grade.cartao.ClampToCenteredSize(
      gfx::Size(extensao(por_linha) + 2 * kFolga,
                linhas * (lugar.height() + kVao) - kVao + 2 * kFolga));
  for (int i = 0; i < quantas; ++i) {
    const int linha = i / por_linha;
    const int nesta = std::min(por_linha, quantas - linha * por_linha);
    // A última linha, se não enche, fica no meio.
    const int x = grade.cartao.x() +
                  (grade.cartao.width() - extensao(nesta)) / 2 +
                  (i % por_linha) * (lugar.width() + kVao);
    const int y = grade.cartao.y() + kFolga + linha * (lugar.height() + kVao);
    grade.lugares.emplace_back(gfx::Point(x, y), lugar);
  }
  return grade;
}

// Um painel da divisão (`lugar` na kMalha) dentro da miniatura. Com uma aba
// só, ela inteira.
gfx::Rect AreaDoPainel(const divisao::Retangulo& lugar,
                       const gfx::Size& miniatura) {
  // A fresta entre dois painéis: um de cada lado.
  const auto borda = [](int na_malha, int tamanho, int fresta) {
    return na_malha <= 0        ? 0
           : na_malha >= kMalha ? tamanho
                                : na_malha * tamanho / kMalha + fresta;
  };
  const int x = borda(lugar.x, miniatura.width(), 1);
  const int y = borda(lugar.y, miniatura.height(), 1);
  return gfx::Rect(
      x, y, std::max(1, borda(lugar.direita(), miniatura.width(), -1) - x),
      std::max(1, borda(lugar.baixo(), miniatura.height(), -1) - y));
}

// Uma aba do cartão: a miniatura (com os painéis, se é uma divisão), o ícone e
// o título. Os dados são dela: continua desenhada enquanto o cartão some.
class Peca : public views::View {
  METADATA_HEADER(Peca, views::View)

 public:
  // `principal`: a aba de quem são o título e o ícone.
  Peca(tabs::TabHandle principal, std::u16string titulo)
      : principal_(principal), titulo_(std::move(titulo)) {
    // O mouse é do cartão.
    SetCanProcessEventsWithinSubtree(false);
    GetViewAccessibility().SetRole(ax::mojom::Role::kListBoxOption);
    GetViewAccessibility().SetName(titulo_);
  }

  void Adicionar(tabs::TabHandle aba,
                 const divisao::Retangulo& lugar,
                 const gfx::ImageSkia& icone) {
    Painel painel;
    painel.aba = aba;
    painel.lugar = lugar;
    painel.icone = icone;
    painel.cor = CorDoIcone(icone);
    painel.inicial = InicialDoSite(aba);
    paineis_.push_back(std::move(painel));
    GetViewAccessibility().SetName(titulo_ + EMais());
  }

  // A miniatura de `aba`, do tamanho com que vai aparecer.
  void PedirFoto(tabs::TabInterface* aba,
                 const gfx::Size& miniatura,
                 float escala) {
    Painel* const painel = PainelDe(aba->GetHandle());
    const gfx::Size pixels = gfx::ScaleToCeiledSize(
        AreaDoPainel(painel->lugar, miniatura).size(), escala);
    // A que o Chromium guardou quando se saiu da aba. Ler, e não assinar
    // (ThumbnailImage::Subscribe): assinar carrega as abas que estão dormindo.
    if (ThumbnailTabHelper* const guardada = ThumbnailTabHelper::From(aba)) {
      if (ThumbnailImage::CompressedThumbnailData jpeg =
              guardada->thumbnail()->data()) {
        ++painel->esperando;
        base::ThreadPool::PostTaskAndReplyWithResult(
            FROM_HERE, {base::TaskPriority::USER_BLOCKING},
            base::BindOnce(&Decodificar, std::move(jpeg), pixels),
            base::BindOnce(&Peca::ChegouFoto, weak_factory_.GetWeakPtr(),
                           aba->GetHandle(), escala, /*de_agora=*/false));
      }
    }
    // A que está na tela só tem a de quando se saiu dela da outra vez.
    content::WebContents* const pagina = aba->GetContents();
    content::RenderWidgetHostView* const vista =
        pagina->GetRenderWidgetHostView();
    if (pagina->GetVisibility() != content::Visibility::VISIBLE || !vista ||
        !vista->IsShowing() || vista->GetViewBounds().IsEmpty()) {
      return;
    }
    ++painel->esperando;
    vista->CopyFromSurface(
        Recorte(vista->GetViewBounds().size(), pixels), pixels,
        base::TimeDelta(),
        base::BindOnce(
            [](base::WeakPtr<Peca> peca, tabs::TabHandle aba, float escala,
               const content::CopyFromSurfaceResult& copia) {
              if (peca) {
                peca->ChegouFoto(
                    aba, escala, /*de_agora=*/true,
                    copia.has_value() ? copia->bitmap : SkBitmap());
              }
            },
            weak_factory_.GetWeakPtr(), aba->GetHandle(), escala));
  }

  // Vai aparecer o ícone no lugar da miniatura?
  bool SemFoto(tabs::TabHandle aba) {
    const Painel* const painel = PainelDe(aba);
    return painel && painel->foto.isNull() && painel->esperando == 0;
  }

  bool SemIcone(tabs::TabHandle aba) {
    const Painel* const painel = PainelDe(aba);
    return painel && painel->icone.isNull();
  }

  void ChegouIcone(tabs::TabHandle aba,
                   float escala,
                   const favicon_base::FaviconRawBitmapResult& resultado) {
    Painel* const painel = PainelDe(aba);
    if (!painel || !resultado.is_valid()) {
      return;
    }
    const SkBitmap bitmap = gfx::PNGCodec::Decode(*resultado.bitmap_data);
    if (bitmap.drawsNothing()) {
      return;
    }
    painel->icone_grande = gfx::ImageSkia::CreateFromBitmap(bitmap, escala);
    if (painel->icone.isNull()) {
      painel->icone = painel->icone_grande;
      painel->cor = CorDoIcone(painel->icone);
    }
    SchedulePaint();
  }

  // Uma das abas da divisão fechou: as outras, lado a lado.
  void Tirar(tabs::TabHandle aba) {
    std::erase_if(paineis_, [&](const Painel& p) { return p.aba == aba; });
    const int largura = kMalha / std::max<int>(1, paineis_.size());
    for (int x = 0; Painel& painel : paineis_) {
      painel.lugar = {x, 0, &painel == &paineis_.back() ? kMalha - x : largura,
                      kMalha};
      x += largura;
    }
    SchedulePaint();
  }

  void DefinirPrincipal(tabs::TabHandle aba, std::u16string titulo) {
    principal_ = aba;
    titulo_ = std::move(titulo);
    GetViewAccessibility().SetName(titulo_ + EMais());
    SchedulePaint();
  }

  void DefinirEscolhida(bool escolhida) {
    escolhida_ = escolhida;
    GetViewAccessibility().SetIsSelected(escolhida);
    SchedulePaint();
  }

  const std::u16string& titulo() const { return titulo_; }
  base::WeakPtr<Peca> GetWeakPtr() { return weak_factory_.GetWeakPtr(); }

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override {
    const gfx::Rect miniatura(kRespiro, kRespiro, width() - 2 * kRespiro,
                              height() - kRespiro - kLegenda);
    if (miniatura.IsEmpty()) {
      return;
    }
    const gfx::RectF caixa(miniatura);
    canvas->Save();
    canvas->ClipPath(
        SkPath::RRect(SkRRect::MakeRectXY(gfx::RectFToSkRect(caixa),
                                          kRaioDaMiniatura, kRaioDaMiniatura)),
        /*do_anti_alias=*/true);
    for (const Painel& painel : paineis_) {
      Pintar(canvas, painel,
             AreaDoPainel(painel.lugar, miniatura.size()) +
                 miniatura.OffsetFromOrigin());
    }
    canvas->Restore();
    // Uma página da cor do cartão ainda tem borda.
    cc::PaintFlags contorno;
    contorno.setAntiAlias(true);
    contorno.setStyle(cc::PaintFlags::kStroke_Style);
    contorno.setStrokeWidth(1);
    contorno.setColor(SkColorSetA(
        painel::Escuro(this) ? SK_ColorWHITE : SK_ColorBLACK, 0x14));
    gfx::RectF linha = caixa;
    linha.Inset(0.5f);
    canvas->DrawRoundRect(linha, kRaioDaMiniatura, contorno);

    const int centro = miniatura.bottom() + kLegenda / 2;
    const Painel* const principal = PainelDe(principal_);
    PintarIcone(
        canvas, principal ? principal->icone : gfx::ImageSkia(),
        gfx::Rect(miniatura.x() + 2, centro - kIcone / 2, kIcone, kIcone));
    const int x = miniatura.x() + 2 + kIcone + 8;
    const gfx::FontList fonte = painel::Fonte(13, gfx::Font::Weight::MEDIUM);
    // O "e mais 2" da divisão fica inteiro; quem corta é o título.
    const std::u16string e_mais = EMais();
    const int largura_e_mais =
        e_mais.empty() ? 0 : gfx::GetStringWidth(e_mais, fonte);
    const int largura = std::min(
        gfx::GetStringWidth(titulo_, fonte),
        std::max(0, miniatura.right() - x - largura_e_mais));
    painel::Escrever(
        canvas, titulo_, fonte,
        painel::Cor(this, escolhida_ ? ui::kColorSysOnSurface
                                     : ui::kColorSysOnSurfaceSubtle),
        gfx::Rect(x, miniatura.bottom(), largura, kLegenda));
    if (!e_mais.empty()) {
      painel::Escrever(
          canvas, e_mais, fonte,
          painel::Cor(this, ui::kColorSysOnSurfaceSubtle),
          gfx::Rect(x + largura, miniatura.bottom(), largura_e_mais, kLegenda));
    }
  }

  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    SchedulePaint();
  }

 private:
  struct Painel {
    tabs::TabHandle aba;
    divisao::Retangulo lugar;
    gfx::ImageSkia foto;
    // `foto` é a página como está agora, não a guardada.
    bool de_agora = false;
    int esperando = 0;
    gfx::ImageSkia icone;
    gfx::ImageSkia icone_grande;
    // A do ícone, se ele tem uma (preto, cinza e branco só sujariam o fundo).
    std::optional<SkColor> cor;
    // A letra do site, no lugar da miniatura quando não há nem ícone.
    std::u16string inicial;
  };

  static std::u16string InicialDoSite(tabs::TabHandle aba) {
    const tabs::TabInterface* const viva = aba.Get();
    if (!viva) {
      return std::u16string();
    }
    const GURL url = viva->GetContents()->GetVisibleURL();
    if (!url.SchemeIsHTTPOrHTTPS()) {
      return std::u16string();
    }
    std::string site(url.host());
    if (site.starts_with("www.")) {
      site.erase(0, 4);
    }
    // Um endereço em números não tem letra que diga algo.
    if (site.empty() || !base::IsAsciiAlpha(site.front())) {
      return std::u16string();
    }
    return std::u16string(1, base::ToUpperASCII(site.front()));
  }

  // O resto da divisão, depois do título da aba principal.
  std::u16string EMais() const {
    return paineis_.size() > 1
               ? u" e mais " + base::NumberToString16(paineis_.size() - 1)
               : std::u16string();
  }

  static std::optional<SkColor> CorDoIcone(const gfx::ImageSkia& icone) {
    if (icone.isNull()) {
      return std::nullopt;
    }
    const SkColor cor =
        color_utils::CalculateKMeanColorOfBitmap(*icone.bitmap());
    return matiz::Tem(cor) ? std::make_optional(cor) : std::nullopt;
  }

  Painel* PainelDe(tabs::TabHandle aba) {
    const auto it = std::ranges::find(paineis_, aba, &Painel::aba);
    return it == paineis_.end() ? nullptr : &*it;
  }

  void ChegouFoto(tabs::TabHandle aba,
                  float escala,
                  bool de_agora,
                  SkBitmap foto) {
    Painel* const painel = PainelDe(aba);
    if (!painel) {
      return;
    }
    --painel->esperando;
    if (!foto.drawsNothing() && (de_agora || !painel->de_agora)) {
      foto.setImmutable();
      painel->foto = gfx::ImageSkia::CreateFromBitmap(foto, escala);
      painel->de_agora = de_agora;
    }
    SchedulePaint();
  }

  void PintarIcone(gfx::Canvas* canvas,
                   const gfx::ImageSkia& icone,
                   const gfx::Rect& onde) {
    if (icone.isNull()) {
      canvas->DrawImageInt(gfx::CreateVectorIcon(
                               icones_menu::kGlobeIcon, onde.width(),
                               painel::Cor(this, ui::kColorSysOnSurfaceSubtle)),
                           onde.x(), onde.y());
      return;
    }
    canvas->DrawImageInt(icone, 0, 0, icone.width(), icone.height(), onde.x(),
                         onde.y(), onde.width(), onde.height(),
                         /*filter=*/true);
  }

  void Pintar(gfx::Canvas* canvas,
              const Painel& painel,
              const gfx::Rect& onde) {
    if (!painel.foto.isNull()) {
      // Com a proporção de quando foi tirada: se o painel mudou de tamanho
      // (outra aba entrou na divisão), corta em vez de esticar.
      const gfx::Rect parte = Recorte(painel.foto.size(), onde.size());
      canvas->DrawImageInt(painel.foto, parte.x(), parte.y(), parte.width(),
                           parte.height(), onde.x(), onde.y(), onde.width(),
                           onde.height(), /*filter=*/true);
      return;
    }
    cc::PaintFlags fundo;
    fundo.setColor(painel.cor ? color_utils::AlphaBlend(
                                    *painel.cor,
                                    painel::Cor(this, ui::kColorSysSurface),
                                    painel::Escuro(this) ? 0.22f : 0.16f)
                              : painel::Cor(this, ui::kColorSysSurface4));
    canvas->DrawRect(gfx::RectF(onde), fundo);
    // Com a miniatura a caminho, só o fundo: o ícone piscaria.
    if (painel.esperando > 0) {
      return;
    }
    const gfx::ImageSkia& icone =
        painel.icone_grande.isNull() ? painel.icone : painel.icone_grande;
    if (icone.isNull() && !painel.inicial.empty()) {
      const std::unique_ptr<gfx::RenderText> letra = painel::Texto(
          painel.inicial,
          painel::Fonte(std::clamp(onde.height() / 3, 16, 36),
                        gfx::Font::Weight::SEMIBOLD),
          painel::Cor(this, ui::kColorSysOnSurfaceSubtle), onde, 1, 0,
          gfx::NO_ELIDE);
      letra->SetHorizontalAlignment(gfx::ALIGN_CENTER);
      letra->Draw(canvas);
      return;
    }
    const int lado =
        std::min({std::clamp(icone.width(), kIconeGrande, kMaiorIconeGrande),
                  onde.width() * 2 / 3, onde.height() * 2 / 3});
    gfx::Rect no_meio = onde;
    no_meio.ClampToCenteredSize(gfx::Size(lado, lado));
    PintarIcone(canvas, icone, no_meio);
  }

  tabs::TabHandle principal_;
  std::u16string titulo_;
  std::vector<Painel> paineis_;
  bool escolhida_ = false;
  base::WeakPtrFactory<Peca> weak_factory_{this};
};

BEGIN_METADATA(Peca)
END_METADATA

// O cartão no meio da página, na camada que cobre ela inteira (o mouse fica
// aqui enquanto ele está aberto). Não pega o foco do teclado.
class Cartao : public views::View, public views::AnimationDelegateViews {
  METADATA_HEADER(Cartao, views::View)

 public:
  using ComIndice = base::RepeatingCallback<void(size_t)>;

  // `escolher`: o ponteiro passou por cima. `ir`: clique. `fechar`: clique do
  // meio. `cancelar`: clique fora do cartão.
  Cartao(ComIndice escolher,
         ComIndice ir,
         ComIndice fechar,
         base::RepeatingClosure cancelar)
      : views::AnimationDelegateViews(this),
        escolher_(std::move(escolher)),
        ir_(std::move(ir)),
        fechar_(std::move(fechar)),
        cancelar_(std::move(cancelar)) {
    SetID(visual::kIdAlternador);
    SetPaintToLayer();
    layer()->SetFillsBoundsOpaquely(false);
    realce_.SetTweenType(gfx::Tween::EASE_OUT);
    GetViewAccessibility().SetRole(ax::mojom::Role::kListBox);
    GetViewAccessibility().SetName(u"Abas por ordem de uso");
  }

  Peca* Adicionar(std::unique_ptr<Peca> peca) {
    pecas_.push_back(AddChildView(std::move(peca)));
    return pecas_.back();
  }

  Peca* PecaEm(size_t indice) const { return pecas_[indice]; }
  base::CancelableTaskTracker* tarefas() { return &tarefas_; }

  void Escolher(size_t indice) {
    const size_t antes = std::exchange(escolhida_, indice);
    if (antes < pecas_.size()) {
      pecas_[antes]->DefinirEscolhida(false);
    }
    pecas_[indice]->DefinirEscolhida(true);
    if (!GetWidget()) {
      return;
    }
    // Sem foco no cartão, o leitor de tela só sabe se alguém contar.
    GetViewAccessibility().AnnouncePolitely(pecas_[indice]->titulo());
    if (indice >= grade_.lugares.size()) {
      return;
    }
    const gfx::Rect agora = Realce();
    de_ = agora;
    ate_ = grade_.lugares[indice];
    // Desliza pra vizinha; de uma ponta pra outra e entre linhas, pula.
    const bool vizinha =
        de_.y() == ate_.y() && std::abs(ate_.x() - de_.x()) <= 2 * ate_.width();
    realce_.Reset(0);
    realce_.SetSlideDuration(movimento::Duracao(base::Milliseconds(120)));
    if (vizinha && movimento::Permitido()) {
      realce_.Show();
    } else {
      realce_.Reset(1);
    }
    SchedulePaintInRect(grade_.cartao);
  }

  // A aba `indice` saiu; `escolhida`: qual fica no lugar.
  void Tirar(size_t indice, size_t escolhida) {
    Peca* const peca = pecas_[indice];
    pecas_.erase(pecas_.begin() + indice);
    RemoveChildViewT(peca);
    escolhida_ = escolhida;
    pecas_[escolhida]->DefinirEscolhida(true);
    InvalidateLayout();
  }

  // A de cima ou a de baixo, a mais perto na horizontal.
  size_t NaLinhaAoLado(size_t indice, bool pra_baixo) const {
    if (indice >= grade_.lugares.size()) {
      return indice;
    }
    const int linha =
        static_cast<int>(indice) / grade_.colunas + (pra_baixo ? 1 : -1);
    const int centro = grade_.lugares[indice].CenterPoint().x();
    size_t melhor = indice;
    int distancia = 0;
    for (size_t i = 0; i < grade_.lugares.size(); ++i) {
      if (static_cast<int>(i) / grade_.colunas != linha) {
        continue;
      }
      const int daqui = std::abs(grade_.lugares[i].CenterPoint().x() - centro);
      if (melhor == indice || daqui < distancia) {
        melhor = i;
        distancia = daqui;
      }
    }
    return melhor;
  }

  void Aparecer() {
    GetViewAccessibility().AnnouncePolitely(pecas_[escolhida_]->titulo());
    if (!movimento::Permitido()) {
      return;
    }
    const gfx::Point centro = GetLocalBounds().CenterPoint();
    gfx::Transform inicio;
    inicio.Translate(centro.x(), centro.y());
    inicio.Scale(0.98, 0.98);
    inicio.Translate(-centro.x(), -centro.y());
    layer()->SetTransform(inicio);
    layer()->SetOpacity(0.0f);
    views::AnimationBuilder()
        .Once()
        .SetDuration(base::Milliseconds(120))
        .SetOpacity(layer(), 1.0f, gfx::Tween::EASE_OUT)
        .SetTransform(layer(), gfx::Transform(), gfx::Tween::EASE_OUT);
  }

  // Esmaece e sai da janela sozinho: quem abriu já não conta mais com ele.
  void Sumir() {
    SetCanProcessEventsWithinSubtree(false);
    const base::TimeDelta tempo = movimento::Duracao(base::Milliseconds(100));
    if (tempo.is_zero()) {
      Sair();
      return;
    }
    views::AnimationBuilder()
        .OnEnded(base::BindOnce(&Cartao::Sair, weak_factory_.GetWeakPtr()))
        .OnAborted(base::BindOnce(&Cartao::Sair, weak_factory_.GetWeakPtr()))
        .Once()
        .SetDuration(tempo)
        .SetOpacity(layer(), 0.0f, gfx::Tween::EASE_IN);
  }

  // views::View:
  void Layout(PassKey) override {
    grade_ = Medir(size(), static_cast<int>(pecas_.size()));
    for (size_t i = 0; i < pecas_.size(); ++i) {
      pecas_[i]->SetBoundsRect(grade_.lugares[i]);
      pecas_[i]->GetViewAccessibility().SetPosInSet(static_cast<int>(i) + 1);
      pecas_[i]->GetViewAccessibility().SetSetSize(
          static_cast<int>(pecas_.size()));
    }
    if (escolhida_ < grade_.lugares.size()) {
      de_ = ate_ = grade_.lugares[escolhida_];
    }
    SchedulePaint();
  }

  void OnPaint(gfx::Canvas* canvas) override {
    // A página atrás, só um pouco mais escura: isto abre e fecha num instante.
    canvas->DrawColor(SkColorSetARGB(0x2E, 0x00, 0x00, 0x00));

    const bool escuro = painel::Escuro(this);
    const gfx::RectF cartao(grade_.cartao);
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
    fundo.setColor(painel::Cor(this, ui::kColorSysSurface));
    canvas->DrawRoundRect(cartao, kRaio, fundo);
    cc::PaintFlags fio;
    fio.setAntiAlias(true);
    fio.setStyle(cc::PaintFlags::kStroke_Style);
    fio.setStrokeWidth(1);
    fio.setColor(escuro ? SkColorSetA(SK_ColorWHITE, 0x12)
                        : SkColorSetA(SK_ColorBLACK, 0x0F));
    gfx::RectF contorno = cartao;
    contorno.Inset(0.5f);
    canvas->DrawRoundRect(contorno, kRaio, fio);

    cc::PaintFlags realce;
    realce.setAntiAlias(true);
    realce.setColor(escuro ? SkColorSetA(SK_ColorWHITE, 0x1C)
                           : SkColorSetA(SK_ColorBLACK, 0x12));
    canvas->DrawRoundRect(gfx::RectF(Realce()), kRaioDoRealce, realce);
  }

  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    SchedulePaint();
  }

  void OnMouseMoved(const ui::MouseEvent& evento) override {
    Passou(evento.location());
  }

  bool OnMousePressed(const ui::MouseEvent& evento) override {
    apertada_ = Em(evento.location());
    if (!grade_.cartao.Contains(evento.location())) {
      cancelar_.Run();
    }
    return true;
  }

  bool OnMouseDragged(const ui::MouseEvent& evento) override {
    Passou(evento.location());
    return true;
  }

  void OnMouseReleased(const ui::MouseEvent& evento) override {
    const std::optional<size_t> onde = Em(evento.location());
    const std::optional<size_t> apertada = std::exchange(apertada_, {});
    if (!onde || onde != apertada) {
      return;
    }
    if (evento.IsOnlyMiddleMouseButton()) {
      fechar_.Run(*onde);
    } else if (evento.IsOnlyLeftMouseButton()) {
      ir_.Run(*onde);
    }
  }

  // A página atrás não rola.
  bool OnMouseWheel(const ui::MouseWheelEvent& evento) override { return true; }

  // gfx::AnimationDelegate:
  void AnimationProgressed(const gfx::Animation* animacao) override {
    SchedulePaintInRect(grade_.cartao);
  }

 private:
  gfx::Rect Realce() const {
    return gfx::Tween::RectValueBetween(realce_.GetCurrentValue(), de_, ate_);
  }

  std::optional<size_t> Em(const gfx::Point& ponto) const {
    const auto it = std::ranges::find_if(
        grade_.lugares,
        [&](const gfx::Rect& lugar) { return lugar.Contains(ponto); });
    if (it == grade_.lugares.end()) {
      return std::nullopt;
    }
    return static_cast<size_t>(std::distance(grade_.lugares.begin(), it));
  }

  // Só o ponteiro andando de verdade escolhe: o cartão aparecer embaixo dele
  // trocaria a escolha de quem está só no teclado.
  void Passou(const gfx::Point& ponto) {
    const std::optional<gfx::Point> antes = std::exchange(ultimo_ponto_, ponto);
    const std::optional<size_t> onde = Em(ponto);
    if (antes && *antes != ponto && onde && *onde != escolhida_) {
      escolher_.Run(*onde);
    }
  }

  // Fora da pilha de quem pediu (o fim de uma animação da própria camada).
  void Sair() {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(
                       [](base::WeakPtr<Cartao> cartao) {
                         if (!cartao || !cartao->parent()) {
                           return;
                         }
                         views::View* const area = cartao->parent();
                         area->RemoveChildViewT(cartao.get());
                         area->InvalidateLayout();
                       },
                       weak_factory_.GetWeakPtr()));
  }

  const ComIndice escolher_;
  const ComIndice ir_;
  const ComIndice fechar_;
  const base::RepeatingClosure cancelar_;

  std::vector<raw_ptr<Peca>> pecas_;
  Grade grade_;
  size_t escolhida_ = 0;
  // O realce deslizando de um lugar pro outro.
  gfx::Rect de_;
  gfx::Rect ate_;
  gfx::SlideAnimation realce_{this};
  std::optional<gfx::Point> ultimo_ponto_;
  std::optional<size_t> apertada_;
  // Os ícones pedidos ao banco.
  base::CancelableTaskTracker tarefas_;
  base::WeakPtrFactory<Cartao> weak_factory_{this};
};

BEGIN_METADATA(Cartao)
END_METADATA

// --- Do primeiro Ctrl+Tab até soltar o Ctrl ----------------------------------

class Sessao;

// Uma só: o Ctrl é um só. Vazia enquanto ninguém está trocando de aba.
std::unique_ptr<Sessao>& Atual() {
  static base::NoDestructor<std::unique_ptr<Sessao>> atual;
  return *atual;
}

bool ECtrl(ui::KeyboardCode tecla) {
  return tecla == ui::VKEY_CONTROL || tecla == ui::VKEY_LCONTROL ||
         tecla == ui::VKEY_RCONTROL;
}

// A lista fica como estava quando abriu, e a escolha anda por ela. As teclas
// vêm antes de todos (na raiz da janela, antes até dos atalhos do Views): a
// página e a barra de endereço continuam com o foco, sem saber de nada.
class Sessao : public ui::EventHandler,
               public TabStripModelObserver,
               public views::WidgetObserver {
 public:
  Sessao(BrowserWindowInterface* browser,
         BrowserView* janela,
         std::vector<Item> itens,
         size_t escolhida)
      : browser_(browser),
        area_(janela->contents_container()),
        itens_(std::move(itens)),
        escolhida_(escolhida) {
    views::Widget* const widget = janela->GetWidget();
    widget_.Observe(widget);
    browser_->GetTabStripModel()->AddObserver(this);
    aura::Window* const raiz = widget->GetNativeWindow()->GetRootWindow();
    raiz->AddPreTargetHandler(this, ui::EventTarget::Priority::kSystem);
    raiz_.Add(raiz);
    adiantar_.Start(FROM_HERE, kAdiantar,
                    base::BindOnce(&Sessao::Preparar, base::Unretained(this)));
    mostrar_.Start(FROM_HERE, kEspera,
                   base::BindOnce(&Sessao::Mostrar, base::Unretained(this)));
    // Se a soltura do Ctrl não chega aqui (um método de entrada ficou com
    // ela, o foco está numa bolha), o cartão não fica preso na tela.
    vigia_.Start(FROM_HERE, base::Milliseconds(100),
                 base::BindRepeating(&Sessao::Vigiar, base::Unretained(this)));
  }

  Sessao(const Sessao&) = delete;
  Sessao& operator=(const Sessao&) = delete;
  ~Sessao() override { Desligar(); }

  BrowserWindowInterface* browser() const { return browser_; }

  void Andar(bool pra_frente) {
    const size_t quantas = itens_.size();
    Escolher((escolhida_ + (pra_frente ? 1 : quantas - 1)) % quantas);
  }

  void Cancelar() { Terminar(); }

  // ui::EventHandler:
  void OnKeyEvent(ui::KeyEvent* event) override {
    const ui::KeyboardCode tecla = event->key_code();
    if (event->type() == ui::EventType::kKeyReleased) {
      if (ECtrl(tecla)) {
        // Segue adiante: a página viu o Ctrl descer.
        Confirmar();
      } else if (engolidas_.erase(tecla)) {
        event->StopPropagation();
      }
      return;
    }
    if (event->type() != ui::EventType::kKeyPressed || ECtrl(tecla) ||
        tecla == ui::VKEY_SHIFT || tecla == ui::VKEY_LSHIFT ||
        tecla == ui::VKEY_RSHIFT) {
      return;
    }
    // O caractere (Windows) de uma tecla que já veio.
    if (!event->is_char() && !Tratar(*event)) {
      // Outro atalho sem soltar o Ctrl (Ctrl+Tab, Ctrl+V): a troca vale, e a
      // tecla é da aba nova. O alvo deste evento já é a página de antes: para
      // aqui e entra de novo, com o foco no lugar.
      base::WeakPtr<aura::WindowTreeHost> host;
      if (!raiz_.windows().empty()) {
        host = raiz_.windows().front()->GetHost()->GetWeakPtr();
      }
      ui::KeyEvent copia(*event);
      event->StopPropagation();
      Confirmar();
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE,
          base::BindOnce(
              [](base::WeakPtr<aura::WindowTreeHost> host, ui::KeyEvent tecla) {
                if (host) {
                  std::ignore = host->DispatchKeyEventPostIME(&tecla);
                }
              },
              std::move(host), std::move(copia)));
      return;
    }
    engolidas_.insert(tecla);
    event->StopPropagation();
  }

  // TabStripModelObserver:
  void OnTabStripModelChanged(TabStripModel* modelo,
                              const TabStripModelChange& mudanca,
                              const TabStripSelectionChange& selecao) override {
    if (mudanca.type() == TabStripModelChange::kRemoved) {
      for (const auto& removida : mudanca.GetRemove()->contents) {
        Esquecer(removida.tab->GetHandle());
      }
      if (itens_.empty()) {
        Terminar();
      }
      return;
    }
    // Alguém trocou de aba por outro caminho (uma página que se ativou).
    if (selecao.active_tab_changed()) {
      Cancelar();
    }
  }

  // views::WidgetObserver:
  void OnWidgetActivationChanged(views::Widget* widget, bool ativa) override {
    // Sem o foco, a soltura do Ctrl não chega mais.
    if (!ativa) {
      Cancelar();
    }
  }

  void OnWidgetDestroying(views::Widget* widget) override {
    // O cartão sai com a janela.
    cartao_ = nullptr;
    Terminar();
  }

 private:
  // Uma tecla apertada com o Ctrl. Falso: não é daqui.
  bool Tratar(const ui::KeyEvent& event) {
    if (event.IsAltDown() || event.IsCommandDown()) {
      return false;
    }
    switch (event.key_code()) {
      case ui::VKEY_TAB: {
        const base::TimeTicks agora = base::TimeTicks::Now();
        if (!event.is_repeat() || agora - ultimo_passo_ >= kRitmo) {
          ultimo_passo_ = agora;
          Andar(/*pra_frente=*/!event.IsShiftDown());
        }
        return true;
      }
      case ui::VKEY_RIGHT:
      case ui::VKEY_LEFT:
        Mostrar();
        Andar(/*pra_frente=*/event.key_code() == ui::VKEY_RIGHT);
        return true;
      case ui::VKEY_DOWN:
      case ui::VKEY_UP:
        Mostrar();
        Escolher(cartao_->NaLinhaAoLado(
            escolhida_, /*pra_baixo=*/event.key_code() == ui::VKEY_DOWN));
        return true;
      case ui::VKEY_RETURN:
      case ui::VKEY_SPACE:
        Confirmar();
        return true;
      case ui::VKEY_ESCAPE:
        Cancelar();
        return true;
      case ui::VKEY_W:
        // Ctrl+Shift+W é da janela.
        if (event.IsShiftDown()) {
          return false;
        }
        if (!event.is_repeat()) {
          Mostrar();
          Fechar(escolhida_);
        }
        return true;
      default:
        return false;
    }
  }

  void Vigiar() {
    if (!CtrlApertado()) {
      Confirmar();
    }
  }

  void Escolher(size_t indice) {
    if (indice >= itens_.size() || indice == escolhida_) {
      return;
    }
    escolhida_ = indice;
    if (cartao_) {
      cartao_->Escolher(indice);
    }
  }

  void Confirmar() {
    TabStripModel* const modelo =
        browser_ ? browser_->GetTabStripModel() : nullptr;
    tabs::TabInterface* const aba =
        modelo ? itens_[escolhida_].principal.Get() : nullptr;
    // Antes de trocar: a troca avisa quem observa, e isto já acabou.
    Terminar();
    const int indice = aba ? modelo->GetIndexOfTab(aba) : TabStripModel::kNoTab;
    if (indice != TabStripModel::kNoTab && indice != modelo->active_index()) {
      modelo->ActivateTabAt(
          indice, TabStripUserGestureDetails(
                      TabStripUserGestureDetails::GestureType::kKeyboard));
    }
  }

  void Ir(size_t indice) {
    Escolher(indice);
    Confirmar();
  }

  void Fechar(size_t indice) {
    TabStripModel* const modelo = browser_->GetTabStripModel();
    tabs::TabInterface* const aba =
        indice < itens_.size() ? itens_[indice].principal.Get() : nullptr;
    const int lugar = aba ? modelo->GetIndexOfTab(aba) : TabStripModel::kNoTab;
    if (lugar != TabStripModel::kNoTab) {
      // Sai da lista no OnTabStripModelChanged.
      modelo->CloseWebContentsAt(
          lugar, TabCloseTypes::CLOSE_USER_GESTURE |
                     TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB);
    }
  }

  // A aba saiu da janela. Numa divisão, as outras continuam.
  void Esquecer(tabs::TabHandle aba) {
    const auto it = std::ranges::find_if(itens_, [&](const Item& item) {
      return std::ranges::contains(item.abas, aba);
    });
    if (it == itens_.end()) {
      return;
    }
    const size_t indice = std::distance(itens_.begin(), it);
    if (it->abas.size() > 1) {
      std::erase(it->abas, aba);
      if (it->principal == aba) {
        it->principal = it->abas.front();
      }
      if (cartao_) {
        Peca* const peca = cartao_->PecaEm(indice);
        peca->Tirar(aba);
        peca->DefinirPrincipal(it->principal,
                               TituloDe(browser_, it->principal.Get()));
      }
      return;
    }
    itens_.erase(it);
    if (itens_.empty()) {
      return;
    }
    // Fechar a escolhida deixa a seguinte no lugar dela.
    if (indice < escolhida_ || escolhida_ == itens_.size()) {
      --escolhida_;
    }
    if (cartao_) {
      cartao_->Tirar(indice, escolhida_);
    }
  }

  // Monta o cartão ainda fora da janela, com as miniaturas a caminho.
  void Preparar() {
    if (cartao_) {
      return;
    }
    adiantar_.Stop();
    Profile* const perfil = browser_->GetProfile();
    TabStripModel* const modelo = browser_->GetTabStripModel();
    const ui::ColorProvider* const cores = area_->GetColorProvider();
    const float escala = area_->GetWidget()->GetLayer()->device_scale_factor();
    const gfx::Size miniatura =
        Medir(area_->size(), static_cast<int>(itens_.size())).miniatura;
    favicon::FaviconService* const icones =
        // Na anônima, nada do perfil normal.
        perfil->IsOffTheRecord()
            ? nullptr
            : FaviconServiceFactory::GetForProfile(
                  perfil, ServiceAccessType::EXPLICIT_ACCESS);

    guardado_ = std::make_unique<Cartao>(
        base::BindRepeating(&Sessao::Escolher, weak_factory_.GetWeakPtr()),
        base::BindRepeating(&Sessao::Ir, weak_factory_.GetWeakPtr()),
        base::BindRepeating(&Sessao::Fechar, weak_factory_.GetWeakPtr()),
        base::BindRepeating(&Sessao::Cancelar, weak_factory_.GetWeakPtr()));
    cartao_ = guardado_.get();
    for (const Item& item : itens_) {
      tabs::TabInterface* const principal = item.principal.Get();
      Peca* const peca = cartao_->Adicionar(std::make_unique<Peca>(
          item.principal, TituloDe(browser_, principal)));
      const std::vector<divisao::Retangulo> lugares =
          divisao::Calcular(divisao::ArvoreDaAba(modelo, principal),
                            {0, 0, kMalha, kMalha}, /*espaco=*/0)
              .paineis;
      for (size_t i = 0; i < item.abas.size(); ++i) {
        tabs::TabInterface* const aba = item.abas[i].Get();
        if (!aba || i >= lugares.size()) {
          continue;
        }
        peca->Adicionar(item.abas[i], lugares[i], IconeDe(aba, cores));
        peca->PedirFoto(aba, miniatura, escala);
        const GURL url = aba->GetContents()->GetVisibleURL();
        if (icones && url.SchemeIsHTTPOrHTTPS() &&
            (peca->SemFoto(item.abas[i]) || peca->SemIcone(item.abas[i]))) {
          icones->GetRawFaviconForPageURL(
              url, {favicon_base::IconType::kFavicon},
              // O maior que houver, sem esticar pra um tamanho.
              /*desired_size_in_pixel=*/0, /*fallback_to_host=*/true,
              base::BindOnce(&Peca::ChegouIcone, peca->GetWeakPtr(),
                             item.abas[i], escala),
              cartao_->tarefas());
        }
      }
    }
    cartao_->Escolher(escolhida_);
  }

  void Mostrar() {
    Preparar();
    mostrar_.Stop();
    if (!guardado_) {
      return;
    }
    area_->AddChildView(std::move(guardado_));
    // Já no tamanho, sem esperar o layout: a entrada cresce do centro.
    cartao_->SetBoundsRect(area_->GetLocalBounds());
    area_->InvalidateLayout();
    cartao_->Aparecer();
  }

  // Para de ouvir tudo. Pode ser no meio de um evento que é nosso.
  void Desligar() {
    adiantar_.Stop();
    mostrar_.Stop();
    vigia_.Stop();
    weak_factory_.InvalidateWeakPtrs();
    while (!raiz_.windows().empty()) {
      raiz_.Pop()->RemovePreTargetHandler(this);
    }
    widget_.Reset();
    if (browser_) {
      browser_->GetTabStripModel()->RemoveObserver(this);
      browser_ = nullptr;
    }
    area_ = nullptr;
  }

  // Acabou: o cartão some sozinho e isto é apagado depois.
  void Terminar() {
    if (!browser_) {
      return;
    }
    Desligar();
    Cartao* const cartao = std::exchange(cartao_, nullptr);
    if (guardado_) {
      guardado_.reset();
    } else if (cartao) {
      cartao->Sumir();
    }
    CHECK_EQ(Atual().get(), this);
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(Atual()));
  }

  raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<views::View> area_;
  std::vector<Item> itens_;
  size_t escolhida_;

  // O cartão antes de aparecer; depois, é da janela. `cartao_` é ele nos dois
  // casos.
  std::unique_ptr<Cartao> guardado_;
  raw_ptr<Cartao> cartao_ = nullptr;

  // As apertadas aqui: a soltura delas também não é da página. O Tab que abriu
  // isto é uma delas.
  std::set<ui::KeyboardCode> engolidas_ = {ui::VKEY_TAB};
  base::TimeTicks ultimo_passo_;

  base::OneShotTimer adiantar_;
  base::OneShotTimer mostrar_;
  base::RepeatingTimer vigia_;
  aura::WindowTracker raiz_;
  base::ScopedObservation<views::Widget, views::WidgetObserver> widget_{this};
  base::WeakPtrFactory<Sessao> weak_factory_{this};
};

}  // namespace

bool Avancar(BrowserWindowInterface* browser, bool pra_frente) {
  if (browser->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
      !browser->GetProfile()->GetPrefs()->GetBoolean(
          espacos::kAlternadorPref) ||
      !CtrlApertado()) {
    return false;
  }
  if (Sessao* const atual = Atual().get()) {
    if (atual->browser() == browser) {
      atual->Andar(pra_frente);
      return true;
    }
    atual->Cancelar();
  }
  BrowserView* const janela = BrowserView::GetBrowserViewForBrowser(browser);
  views::Widget* const widget = janela ? janela->GetWidget() : nullptr;
  if (!widget || widget->IsClosed() || !widget->IsActive() ||
      !janela->contents_container()) {
    return false;
  }
  std::vector<Item> itens = AbasPorUso(browser->GetTabStripModel());
  if (itens.size() < 2) {
    return false;
  }
  const size_t escolhida = pra_frente ? 1 : itens.size() - 1;
  Atual() =
      std::make_unique<Sessao>(browser, janela, std::move(itens), escolhida);
  return true;
}

}  // namespace navegador::alternador
