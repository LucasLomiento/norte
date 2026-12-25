#include "navegador/browser/ui/paleta.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/i18n/number_formatting.h"
#include "base/location.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/escape.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/cancelable_task_tracker.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "cc/paint/paint_flags.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/autocomplete/chrome_autocomplete_scheme_classifier.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/history/history_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/search_engines/template_url_service_factory.h"
#include "chrome/browser/sessions/session_service.h"
#include "chrome/browser/sessions/session_service_factory.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tab_ui_helper.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_user_gesture_details.h"
#include "chrome/common/webui_url_constants.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/url_and_title.h"
#include "components/favicon/content/content_favicon_driver.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/history/core/browser/history_database.h"
#include "components/history/core/browser/history_db_task.h"
#include "components/history/core/browser/history_service.h"
#include "components/history/core/browser/url_database.h"
#include "components/history/core/browser/url_row.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/omnibox/browser/autocomplete_input.h"
#include "components/search_engines/template_url.h"
#include "components/search_engines/template_url_service.h"
#include "components/sessions/content/session_tab_helper.h"
#include "components/tabs/public/tab_interface.h"
#include "components/url_formatter/url_formatter.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/url_constants.h"
#include "navegador/browser/containers/containers.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/containers/fixos.h"
#include "navegador/browser/memoria/texto.h"
#include "navegador/browser/omnibox/navegador_provider.h"
#include "navegador/browser/ui/comandos.h"
#include "navegador/browser/ui/containers/containers_ui.h"
#include "navegador/browser/ui/containers/espaco.h"
#include "navegador/browser/ui/espacos.h"
#include "navegador/browser/ui/links.h"
#include "navegador/browser/ui/movimento.h"
#include "navegador/browser/ui/painel_central.h"
#include "navegador/browser/ui/rotas.h"
#include "navegador/browser/ui/visual.h"
#include "navegador/icones/menu/vector_icons.h"
#include "third_party/metrics_proto/omnibox_input_type.pb.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/base_window.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/page_transition_types.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/events/event.h"
#include "ui/events/event_constants.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/animation/linear_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/image/image.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/gfx/range/range.h"
#include "ui/gfx/render_text.h"
#include "ui/gfx/text_constants.h"
#include "ui/gfx/text_utils.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/animation_delegate_views.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/scroll_view.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"
#include "url/url_constants.h"

namespace navegador::paleta {

namespace {

using memoria::texto::Dobrar;
using painel::Cor;
using painel::Escrever;
using painel::Escuro;
using painel::Fonte;
using painel::kCabecalho;
using painel::kRodape;

// --- Medidas -----------------------------------------------------------------

constexpr int kLargura = 640;
constexpr int kAlturaDaLinha = 42;
constexpr int kAlturaDaSecao = 28;
// Entre uma seção e a de cima.
constexpr int kEntreSecoes = 4;
constexpr int kFolgaDaLista = 6;
// Umas nove linhas com dois títulos de seção; o resto rola.
constexpr int kAlturaDaLista = 452;
constexpr int kAlturaDoAviso = 88;
// O fundo da linha escolhida, a partir da borda do cartão.
constexpr int kRecuoDaLinha = 8;
// O centro do ícone fica embaixo da lupa, e o título, embaixo do que se
// digita.
constexpr int kCentroDoIcone = 32;
constexpr int kInicioDoTitulo = painel::kInicioDoCampo;
constexpr int kIcone = 16;
constexpr int kBotaoFechar = 22;
// Um pouco mais que a sombra do cartão, pra repintar enquanto ele cresce.
constexpr int kSombra = 80;
constexpr base::TimeDelta kTempoDaAltura = base::Milliseconds(160);

// Quantos de cada seção aparecem com algo digitado.
constexpr size_t kMaximoDeAbas = 6;
constexpr size_t kMaximoDeFixados = 4;
constexpr size_t kMaximoDeEspacos = 3;
constexpr size_t kMaximoDeComandos = 4;
constexpr size_t kMaximoDeFavoritos = 3;
constexpr size_t kMaximoDoHistorico = 6;
// Sem nada digitado.
constexpr size_t kAbasRecentes = 6;
constexpr size_t kComandosUteis = 4;
// O histórico que fica à mão enquanto a Paleta está aberta: as páginas mais
// visitadas e as mais recentes.
constexpr size_t kPaginasDoHistorico = 8000;

// --- Os dados -----------------------------------------------------------------

enum class Tipo {
  kConta,
  kAba,
  kFixado,
  kEspaco,
  kComando,
  kFavorito,
  kHistorico,
  kEndereco,
  kBusca,
};

// Uma linha da lista.
struct Item {
  Tipo tipo = Tipo::kBusca;
  // O mesmo item de uma lista pra outra.
  std::string chave;
  std::u16string titulo;
  // Discreto, depois do título: o domínio.
  std::u16string detalhe;
  // As letras achadas, no título e no domínio.
  std::vector<gfx::Range> no_titulo;
  std::vector<gfx::Range> no_detalhe;
  GURL url;
  tabs::TabHandle aba;
  // Do site fixado, do espaço ou do comando.
  std::string id;
  // O espaço da aba ou do site fixado; na linha do espaço, o emoji dele.
  std::string espaco;
  std::string emoji;
  // À direita: um nome discreto (com a bolinha, se é de um espaço) ou o
  // atalho.
  std::u16string nota;
  std::optional<SkColor> bolinha;
  std::vector<std::u16string> teclas;
};

// O que se procura de um item, sem acento nem maiúscula (Dobrar não muda o
// tamanho: a posição de cada letra é a mesma do texto mostrado).
struct Alvo {
  std::u16string titulo;
  // O domínio (as primeiras `dominio` letras) e o caminho.
  std::u16string endereco;
  size_t dominio = 0;
  // Outras palavras que acham o item.
  std::u16string palavras;
};

struct Candidato {
  Item item;
  Alvo alvo;
  int peso = 0;
};

// Uma página do histórico ou da barra de favoritos.
struct Pagina {
  GURL url;
  std::u16string titulo;
  std::string chave;
  Alvo alvo;
  int peso = 0;
};

// O endereço pra comparar: sem o esquema, o "www.", o rastreio, o fragmento e
// a barra do fim.
std::string Chave(const GURL& url) {
  const GURL limpo = links::Limpar(url);
  std::string_view host = limpo.host();
  if (host.starts_with("www.")) {
    host.remove_prefix(4);
  }
  std::string_view caminho = limpo.path();
  if (caminho.ends_with('/')) {
    caminho.remove_suffix(1);
  }
  std::string chave = limpo.SchemeIsHTTPOrHTTPS()
                          ? std::string()
                          : std::string(limpo.scheme()) + ":";
  chave.append(host).append(caminho);
  if (limpo.has_query()) {
    chave.append("?").append(limpo.query());
  }
  return chave;
}

std::u16string Dominio(const GURL& url) {
  std::u16string host = url_formatter::IDNToUnicode(url.host());
  if (host.starts_with(u"www.")) {
    host.erase(0, 4);
  }
  // Vários projetos na mesma máquina: só a porta diz qual é qual.
  if (url.has_port()) {
    host += u":" + base::UTF8ToUTF16(url.port());
  }
  return host;
}

std::u16string Caminho(const GURL& url) {
  // Um endereço enorme não ajuda a achar nada.
  constexpr size_t kMaximo = 200;
  if (url.path().size() <= 1) {
    return std::u16string();
  }
  std::u16string caminho =
      base::UTF8ToUTF16(base::UnescapeURLComponent(
          url.path().substr(0, kMaximo), base::UnescapeRule::NORMAL));
  if (caminho.ends_with(u'/')) {
    caminho.pop_back();
  }
  return caminho;
}

// O título numa linha só; sem ele, o endereço.
std::u16string TituloDe(std::u16string_view titulo, const GURL& url) {
  std::u16string limpo = base::CollapseWhitespace(
      titulo, /*trim_sequences_with_line_breaks=*/false);
  if (limpo.empty()) {
    limpo = Dominio(url) + Caminho(url);
  }
  return limpo.empty() ? base::UTF8ToUTF16(url.spec()) : limpo;
}

// O domínio, se diz algo que o título não diz.
std::u16string DetalheDe(std::u16string_view titulo, const GURL& url) {
  if (!url.SchemeIsHTTPOrHTTPS()) {
    return std::u16string();
  }
  std::u16string dominio = Dominio(url);
  return titulo.starts_with(dominio) ? std::u16string() : dominio;
}

Alvo AlvoDe(std::u16string_view titulo,
            const GURL& url,
            std::u16string_view palavras = {}) {
  const std::u16string dominio = Dominio(url);
  return Alvo{Dobrar(titulo), Dobrar(dominio + Caminho(url)), dominio.size(),
              Dobrar(palavras)};
}

// --- A busca -------------------------------------------------------------------

// A letra faz parte de uma palavra (o que não faz separa).
bool DePalavra(char16_t c) {
  if (c < 0x80) {
    return base::IsAsciiAlphaNumeric(c);
  }
  // Os sinais do latim, a pontuação geral e a japonesa.
  return c >= 0xC0 && !(c >= 0x2000 && c <= 0x206F) &&
         !(c >= 0x3000 && c <= 0x3003) && !(c >= 0x3008 && c <= 0x301F) &&
         !(c >= 0xFF01 && c <= 0xFF0F);
}

struct Consulta {
  // O texto todo, dobrado, sem o esquema e o "www." de um endereço.
  std::u16string inteira;
  std::vector<std::u16string> palavras;
};

Consulta Preparar(std::u16string_view texto) {
  // Um texto enorme colado no campo não acha nada mesmo.
  constexpr size_t kMaximo = 200;
  const std::u16string dobrado = Dobrar(base::CollapseWhitespace(
      texto.substr(0, kMaximo), /*trim_sequences_with_line_breaks=*/false));
  std::u16string_view resto = dobrado;
  for (std::u16string_view comeco : {u"https://", u"http://", u"www."}) {
    if (resto.starts_with(comeco)) {
      resto.remove_prefix(comeco.size());
    }
  }
  if (resto.size() > 1 && resto.ends_with(u'/')) {
    resto.remove_suffix(1);
  }
  Consulta consulta;
  consulta.inteira = std::u16string(resto);
  consulta.palavras = base::SplitString(resto, u" ", base::TRIM_WHITESPACE,
                                        base::SPLIT_WANT_NONEMPTY);
  // Um sinal solto ("a - b") não é palavra.
  std::erase_if(consulta.palavras, [](const std::u16string& palavra) {
    return std::ranges::none_of(palavra, DePalavra);
  });
  return consulta;
}

enum class Onde { kNada, kMeio, kPalavra, kComeco };

struct Achado {
  Onde onde = Onde::kNada;
  size_t posicao = 0;
};

// Onde `palavra` está em `texto`: no começo dele, no começo de uma palavra
// ou, com ela comprida o bastante pra não casar com tudo, no meio.
Achado Achar(std::u16string_view texto, std::u16string_view palavra) {
  const bool vale_no_meio = palavra.size() >= 3 || palavra.front() >= 0x80;
  Achado achado;
  for (size_t i = texto.find(palavra); i != std::u16string_view::npos;
       i = texto.find(palavra, i + 1)) {
    if (i == 0) {
      return {Onde::kComeco, 0};
    }
    if (!DePalavra(texto[i - 1]) || memoria::texto::SemEspacos(texto[i])) {
      return {Onde::kPalavra, i};
    }
    if (vale_no_meio && achado.onde == Onde::kNada) {
      achado = {Onde::kMeio, i};
    }
  }
  return achado;
}

int PontosDaPalavra(const Alvo& alvo, std::u16string_view palavra) {
  int pontos = 0;
  switch (Achar(alvo.titulo, palavra).onde) {
    case Onde::kComeco:
      return 100;
    case Onde::kPalavra:
      pontos = 80;
      break;
    case Onde::kMeio:
      pontos = 30;
      break;
    case Onde::kNada:
      break;
  }
  const Achado endereco = Achar(alvo.endereco, palavra);
  const bool no_dominio = endereco.posicao < alvo.dominio;
  switch (endereco.onde) {
    case Onde::kComeco:
      pontos = std::max(pontos, 90);
      break;
    case Onde::kPalavra:
      pontos = std::max(pontos, no_dominio ? 60 : 30);
      break;
    case Onde::kMeio:
      pontos = std::max(pontos, no_dominio ? 25 : 12);
      break;
    case Onde::kNada:
      break;
  }
  if (pontos < 45 && Achar(alvo.palavras, palavra).onde >= Onde::kPalavra) {
    pontos = 45;
  }
  return pontos;
}

// Zero: falta uma das palavras. Em qualquer ordem, em qualquer um dos textos.
int Pontuar(const Alvo& alvo, const Consulta& consulta) {
  if (consulta.palavras.empty()) {
    return 0;
  }
  int soma = 0;
  for (const std::u16string& palavra : consulta.palavras) {
    const int pontos = PontosDaPalavra(alvo, palavra);
    if (!pontos) {
      return 0;
    }
    soma += pontos;
  }
  int total = soma / static_cast<int>(consulta.palavras.size());
  // Na ordem digitada vale mais que as mesmas palavras espalhadas.
  if (consulta.palavras.size() > 1) {
    if (alvo.titulo.starts_with(consulta.inteira)) {
      total += 25;
    } else if (alvo.titulo.contains(consulta.inteira)) {
      total += 12;
    }
  }
  // O nome inteiro: "github" é o github.com antes de "GitHub Actions…".
  const std::u16string_view dominio =
      std::u16string_view(alvo.endereco).substr(0, alvo.dominio);
  if (alvo.titulo == consulta.inteira || alvo.endereco == consulta.inteira) {
    total += 20;
  } else if (dominio.starts_with(consulta.inteira) &&
             dominio.substr(consulta.inteira.size()).starts_with(u'.')) {
    total += 10;
  }
  return total;
}

// Marca no item as letras achadas: no título ou, se a palavra só está nele,
// no domínio.
void Destacar(const Alvo& alvo, const Consulta& consulta, Item& item) {
  for (const std::u16string& palavra : consulta.palavras) {
    if (const Achado achado = Achar(alvo.titulo, palavra);
        achado.onde != Onde::kNada) {
      item.no_titulo.emplace_back(achado.posicao,
                                  achado.posicao + palavra.size());
      continue;
    }
    if (item.detalhe.size() != alvo.dominio) {
      continue;
    }
    if (const Achado achado = Achar(alvo.endereco, palavra);
        achado.onde != Onde::kNada &&
        achado.posicao + palavra.size() <= alvo.dominio) {
      item.no_detalhe.emplace_back(achado.posicao,
                                   achado.posicao + palavra.size());
    }
  }
}

// Quanto o uso pesa: até 10 pra aba usada agora há pouco.
int PesoDoUso(base::TimeDelta passou) {
  return passou < base::Minutes(5)   ? 10
         : passou < base::Hours(1)   ? 7
         : passou < base::Days(1)    ? 4
                                     : 0;
}

// --- O histórico -----------------------------------------------------------------

// Lê de uma vez, na thread do histórico, as páginas que valem a pena, já
// dobradas: daí em diante a busca é na hora, a cada letra, sem resposta
// atrasada nem lista piscando.
class LerHistorico : public history::HistoryDBTask {
 public:
  using Pronto = base::OnceCallback<void(std::vector<Pagina>)>;

  explicit LerHistorico(Pronto pronto) : pronto_(std::move(pronto)) {}

  bool RunOnDBThread(history::HistoryBackend* motor,
                     history::HistoryDatabase* banco) override {
    history::URLDatabase::URLEnumerator todas;
    if (!banco || !banco->InitURLEnumeratorForEverything(&todas)) {
      return true;
    }
    struct Lida {
      int peso;
      history::URLRow linha;
    };
    const auto melhor = [](const Lida& a, const Lida& b) {
      return a.peso != b.peso ? a.peso > b.peso
                              : a.linha.last_visit() > b.linha.last_visit();
    };
    const base::Time agora = base::Time::Now();
    std::vector<Lida> lidas;
    history::URLRow linha;
    while (todas.GetNextURL(&linha)) {
      if (linha.hidden() || !linha.url().SchemeIsHTTPOrHTTPS()) {
        continue;
      }
      const base::TimeDelta passou = agora - linha.last_visit();
      const int visitas =
          std::min(12, static_cast<int>(3 * std::log2(1 + linha.visit_count())));
      const int recente = passou < base::Days(1)    ? 8
                          : passou < base::Days(7)  ? 5
                          : passou < base::Days(30) ? 3
                                                    : 0;
      lidas.push_back(
          {visitas + recente + (linha.typed_count() > 0 ? 4 : 0), linha});
      // Um histórico enorme não fica inteiro na memória.
      if (lidas.size() >= 2 * kPaginasDoHistorico) {
        std::ranges::nth_element(lidas, lidas.begin() + kPaginasDoHistorico,
                                 melhor);
        lidas.resize(kPaginasDoHistorico);
      }
    }
    std::ranges::sort(lidas, melhor);
    if (lidas.size() > kPaginasDoHistorico) {
      lidas.resize(kPaginasDoHistorico);
    }
    paginas_.reserve(lidas.size());
    for (const Lida& lida : lidas) {
      const GURL& url = lida.linha.url();
      std::u16string titulo = TituloDe(lida.linha.title(), url);
      Alvo alvo = AlvoDe(titulo, url);
      paginas_.push_back(
          {url, std::move(titulo), Chave(url), std::move(alvo), lida.peso});
    }
    return true;
  }

  void DoneRunOnMainThread() override {
    std::move(pronto_).Run(std::move(paginas_));
  }

 private:
  Pronto pronto_;
  std::vector<Pagina> paginas_;
};

// --- Peças --------------------------------------------------------------------

// O que as linhas perguntam pro painel.
class Contexto {
 public:
  virtual const Item& ItemEm(size_t indice) const = 0;
  virtual bool Escolhido(size_t indice) const = 0;
  // Aberto daqui numa aba de fundo.
  virtual bool Aberto(size_t indice) const = 0;
  // Nada: ainda não se sabe (repinta quando chegar). Imagem nula: o site não
  // tem ícone.
  virtual std::optional<gfx::ImageSkia> IconeDe(const Item& item) = 0;
  virtual void Passou(size_t indice, const gfx::Point& ponto) = 0;
  virtual void Apertou(size_t indice, int flags) = 0;
  virtual void ApertouFechar(size_t indice) = 0;

 protected:
  virtual ~Contexto() = default;
};

// O "x" da aba.
class BotaoFechar : public views::Button {
  METADATA_HEADER(BotaoFechar, views::Button)

 public:
  explicit BotaoFechar(PressedCallback apertou)
      : views::Button(std::move(apertou)) {
    SetFocusBehavior(FocusBehavior::NEVER);
    SetTooltipText(u"Fechar a aba (Shift+Delete)");
    GetViewAccessibility().SetName(u"Fechar a aba");
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    const bool aceso =
        GetState() == STATE_HOVERED || GetState() == STATE_PRESSED;
    if (aceso) {
      cc::PaintFlags fundo;
      fundo.setAntiAlias(true);
      fundo.setColor(Cor(this, GetState() == STATE_PRESSED
                                   ? ui::kColorSysStatePressed
                                   : ui::kColorSysStateHover));
      canvas->DrawRoundRect(gfx::RectF(GetLocalBounds()), 6, fundo);
    }
    const gfx::ImageSkia x = gfx::CreateVectorIcon(
        vector_icons::kCloseIcon, 14,
        Cor(this, aceso ? ui::kColorSysOnSurface
                        : ui::kColorSysOnSurfaceSecondary));
    canvas->DrawImageInt(x, (width() - 14) / 2, (height() - 14) / 2);
  }

  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    SchedulePaint();
  }
};

BEGIN_METADATA(BotaoFechar)
END_METADATA

// Uma linha. As mesmas views servem pra todas as listas (a lista muda a cada
// letra): trocam de item, sem perder o ponteiro nem o clique no meio.
class Linha : public views::Button {
  METADATA_HEADER(Linha, views::Button)

 public:
  Linha(Contexto* contexto, size_t indice)
      : contexto_(contexto), indice_(indice) {
    SetCallback(base::BindRepeating(
        [](Linha* linha, const ui::Event& evento) {
          linha->contexto_->Apertou(linha->indice_, evento.flags());
        },
        base::Unretained(this)));
    SetTriggerableEventFlags(ui::EF_LEFT_MOUSE_BUTTON |
                             ui::EF_MIDDLE_MOUSE_BUTTON);
    // O foco fica no campo (as setas andam na lista por ele).
    SetFocusBehavior(FocusBehavior::NEVER);
    SetNotifyEnterExitOnChild(true);
    GetViewAccessibility().SetRole(ax::mojom::Role::kListBoxOption);
    fechar_ = AddChildView(std::make_unique<BotaoFechar>(base::BindRepeating(
        [](Linha* linha) { linha->contexto_->ApertouFechar(linha->indice_); },
        base::Unretained(this))));
    fechar_->SetVisible(false);
  }

  size_t indice() const { return indice_; }

  // O item desta linha (ou a escolha) mudou.
  void Atualizar(const std::u16string& nome, size_t total) {
    const Item& item = contexto_->ItemEm(indice_);
    GetViewAccessibility().SetName(nome);
    GetViewAccessibility().SetPosInSet(static_cast<int>(indice_) + 1);
    GetViewAccessibility().SetSetSize(static_cast<int>(total));
    SetTooltipText(item.url.is_valid() && item.tipo != Tipo::kBusca
                       ? base::UTF8ToUTF16(item.url.spec())
                       : std::u16string());
    AtualizarEscolha();
  }

  void AtualizarEscolha() {
    const bool escolhida = contexto_->Escolhido(indice_);
    GetViewAccessibility().SetIsSelected(escolhida);
    fechar_->SetVisible(escolhida &&
                        contexto_->ItemEm(indice_).tipo == Tipo::kAba);
    SchedulePaint();
  }

  void Layout(PassKey) override {
    fechar_->SetBounds(width() - kRecuoDaLinha - 9 - kBotaoFechar,
                       (height() - kBotaoFechar) / 2, kBotaoFechar,
                       kBotaoFechar);
  }

  void OnMouseMoved(const ui::MouseEvent& evento) override {
    views::Button::OnMouseMoved(evento);
    contexto_->Passou(indice_, evento.root_location());
  }

  void OnThemeChanged() override {
    views::Button::OnThemeChanged();
    SchedulePaint();
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    const Item& item = contexto_->ItemEm(indice_);
    if (contexto_->Escolhido(indice_)) {
      gfx::RectF caixa(GetLocalBounds());
      caixa.Inset(gfx::InsetsF::VH(1, kRecuoDaLinha));
      cc::PaintFlags fundo;
      fundo.setAntiAlias(true);
      fundo.setColor(Escuro(this) ? SkColorSetA(SK_ColorWHITE, 0x12)
                                  : SkColorSetA(SK_ColorBLACK, 0x0B));
      canvas->DrawRoundRect(caixa, 8, fundo);
    }
    PintarIcone(canvas, item);
    PintarTexto(canvas, item, PintarDireita(canvas, item) - 16);
  }

 private:
  void PintarIcone(gfx::Canvas* canvas, const Item& item) {
    const gfx::Point centro(kCentroDoIcone, height() / 2);
    const gfx::Rect lugar(centro.x() - kIcone / 2, centro.y() - kIcone / 2,
                          kIcone, kIcone);
    const gfx::VectorIcon* simbolo = nullptr;
    switch (item.tipo) {
      case Tipo::kConta:
        simbolo = &icones_menu::kEqualIcon;
        break;
      case Tipo::kBusca:
        simbolo = &icones_menu::kSearchIcon;
        break;
      case Tipo::kComando:
        // "Ir para o espaço X" leva a cara dele.
        if (item.emoji.empty() && !item.bolinha) {
          simbolo = &comandos::Icone(item.id);
          break;
        }
        [[fallthrough]];
      case Tipo::kEspaco:
        if (!item.emoji.empty()) {
          canvas->DrawStringRectWithFlags(
              base::UTF8ToUTF16(item.emoji), Fonte(14),
              Cor(this, ui::kColorSysOnSurface),
              gfx::Rect(centro.x() - 14, centro.y() - 12, 28, 24),
              gfx::Canvas::TEXT_ALIGN_CENTER);
        } else if (item.bolinha) {
          containers::PintarBolinha(canvas, gfx::PointF(centro), 5,
                                    *item.bolinha,
                                    Cor(this, ui::kColorSysSurface));
        }
        return;
      case Tipo::kAba:
      case Tipo::kFixado:
      case Tipo::kFavorito:
      case Tipo::kHistorico:
      case Tipo::kEndereco:
        break;
    }
    if (simbolo) {
      canvas->DrawImageInt(
          gfx::CreateVectorIcon(*simbolo, kIcone,
                                Cor(this, ui::kColorSysOnSurfaceSecondary)),
          lugar.x(), lugar.y());
      return;
    }
    const std::optional<gfx::ImageSkia> icone = contexto_->IconeDe(item);
    if (!icone) {
      return;
    }
    if (!icone->isNull()) {
      canvas->DrawImageInt(*icone, 0, 0, icone->width(), icone->height(),
                           lugar.x(), lugar.y(), kIcone, kIcone,
                           /*filter=*/true);
      return;
    }
    PintarLetra(canvas, item, centro);
  }

  // O site não tem ícone: a primeira letra dele num quadradinho.
  void PintarLetra(gfx::Canvas* canvas,
                   const Item& item,
                   const gfx::Point& centro) {
    constexpr int kLado = 18;
    const gfx::Rect quadro(centro.x() - kLado / 2, centro.y() - kLado / 2,
                           kLado, kLado);
    cc::PaintFlags fundo;
    fundo.setAntiAlias(true);
    fundo.setColor(Escuro(this) ? SkColorSetA(SK_ColorWHITE, 0x1A)
                                : SkColorSetA(SK_ColorBLACK, 0x12));
    canvas->DrawRoundRect(gfx::RectF(quadro), 5, fundo);
    const std::u16string dominio =
        item.url.SchemeIsHTTPOrHTTPS() ? Dominio(item.url) : std::u16string();
    const std::u16string& nome = dominio.empty() ? item.titulo : dominio;
    const auto letra = std::ranges::find_if(nome, DePalavra);
    if (letra == nome.end() || item.url.HostIsIPAddress()) {
      canvas->DrawImageInt(
          gfx::CreateVectorIcon(icones_menu::kGlobeIcon, 12,
                                Cor(this, ui::kColorSysOnSurfaceSecondary)),
          centro.x() - 6, centro.y() - 6);
      return;
    }
    // Emoji e ideogramas raros ocupam duas posições.
    const size_t inicio = static_cast<size_t>(letra - nome.begin());
    const size_t tamanho = (*letra & 0xFC00) == 0xD800 ? 2 : 1;
    canvas->DrawStringRectWithFlags(
        base::ToUpperASCII(nome.substr(inicio, tamanho)),
        Fonte(11, gfx::Font::Weight::SEMIBOLD),
        Cor(this, ui::kColorSysOnSurfaceSecondary), quadro,
        gfx::Canvas::TEXT_ALIGN_CENTER);
  }

  // O espaço, o atalho ou o nome do buscador. Devolve onde começa.
  int PintarDireita(gfx::Canvas* canvas, const Item& item) {
    const int centro = height() / 2;
    int direita = width() - kRecuoDaLinha - 14;
    // O lugar do "x", nas linhas que têm (e nas parecidas, pra os nomes dos
    // espaços ficarem alinhados): o que está à direita não anda na escolha.
    if (item.tipo == Tipo::kAba || item.tipo == Tipo::kFixado) {
      direita -= kBotaoFechar;
    }
    if (!item.teclas.empty()) {
      int largura = 4 * (static_cast<int>(item.teclas.size()) - 1);
      for (const std::u16string& tecla : item.teclas) {
        largura += painel::LarguraDaTecla(tecla);
      }
      direita -= largura;
      int x = direita;
      for (const std::u16string& tecla : item.teclas) {
        x += painel::DesenharTecla(canvas, this, tecla, x, centro) + 4;
      }
      return direita;
    }
    const std::u16string nota =
        contexto_->Aberto(indice_) ? u"Aberta" : item.nota;
    if (nota.empty()) {
      return direita;
    }
    const gfx::FontList fonte = Fonte(12);
    const int largura = std::min(140, gfx::GetStringWidth(nota, fonte));
    direita -= largura;
    Escrever(canvas, nota, fonte, Cor(this, ui::kColorSysOnSurfaceSubtle),
             gfx::Rect(direita, 0, largura, height()));
    if (item.bolinha && item.tipo != Tipo::kEspaco) {
      direita -= 14;
      containers::PintarBolinha(canvas, gfx::PointF(direita + 4, centro), 4,
                                *item.bolinha,
                                Cor(this, ui::kColorSysSurface));
    }
    return direita;
  }

  // O título e, na mesma linha de base, o domínio.
  void PintarTexto(gfx::Canvas* canvas, const Item& item, int limite) {
    const int disponivel = limite - kInicioDoTitulo;
    if (disponivel <= 0) {
      return;
    }
    const SkColor texto = Cor(this, ui::kColorSysOnSurface);
    const SkColor apagado = Cor(this, ui::kColorSysOnSurfaceSecondary);
    const gfx::FontList fonte = Fonte(14);
    const auto montar = [&](const std::u16string& escrito,
                            const gfx::FontList& com, SkColor cor,
                            SkColor destaque,
                            const std::vector<gfx::Range>& achadas) {
      std::unique_ptr<gfx::RenderText> render = painel::Texto(
          escrito, com, cor, gfx::Rect(0, 0, 4096, com.GetHeight()), 1, 0,
          gfx::NO_ELIDE);
      for (const gfx::Range& achada : achadas) {
        render->ApplyColor(destaque, achada);
        render->ApplyWeight(gfx::Font::Weight::SEMIBOLD, achada);
      }
      return render;
    };
    std::unique_ptr<gfx::RenderText> titulo =
        montar(item.titulo, fonte, item.no_titulo.empty() ? texto : apagado,
               texto, item.no_titulo);
    int largura = static_cast<int>(std::ceil(titulo->GetStringSizeF().width()));

    std::unique_ptr<gfx::RenderText> detalhe;
    int largura_do_detalhe = 0;
    constexpr int kEntre = 10;
    const gfx::FontList fonte_do_detalhe = Fonte(12);
    if (!item.detalhe.empty()) {
      detalhe = montar(item.detalhe, fonte_do_detalhe,
                       Cor(this, ui::kColorSysOnSurfaceSubtle), apagado,
                       item.no_detalhe);
      largura_do_detalhe =
          static_cast<int>(std::ceil(detalhe->GetStringSizeF().width()));
      // Um título comprido cede até um terço da linha pro domínio.
      if (largura + kEntre + largura_do_detalhe > disponivel) {
        largura = std::min(
            largura, std::max(disponivel - kEntre - largura_do_detalhe,
                              disponivel * 2 / 3));
        largura_do_detalhe =
            std::min(largura_do_detalhe, disponivel - kEntre - largura);
      }
    }
    largura = std::min(largura, disponivel);
    const int topo = (height() - fonte.GetHeight()) / 2;
    titulo->SetElideBehavior(gfx::ELIDE_TAIL);
    titulo->SetDisplayRect(
        gfx::Rect(kInicioDoTitulo, topo, largura, fonte.GetHeight()));
    titulo->Draw(canvas);
    if (detalhe && largura_do_detalhe >= 40) {
      detalhe->SetElideBehavior(gfx::ELIDE_TAIL);
      detalhe->SetDisplayRect(
          gfx::Rect(kInicioDoTitulo + largura + kEntre,
                    topo + fonte.GetBaseline() - fonte_do_detalhe.GetBaseline(),
                    largura_do_detalhe, fonte_do_detalhe.GetHeight()));
      detalhe->Draw(canvas);
    }
  }

  const raw_ptr<Contexto> contexto_;
  const size_t indice_;
  raw_ptr<BotaoFechar> fechar_ = nullptr;
};

BEGIN_METADATA(Linha)
END_METADATA

// O conteúdo da rolagem: o painel diz a altura e onde fica cada peça.
class Lista : public views::View {
  METADATA_HEADER(Lista, views::View)

 public:
  struct Lugar {
    raw_ptr<views::View> view;
    // Dos lados.
    int recuo = 0;
    int y = 0;
    int altura = 0;
  };

  void Arrumar(std::vector<Lugar> lugares, int altura) {
    lugares_ = std::move(lugares);
    altura_ = altura;
    PreferredSizeChanged();
  }

  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& disponivel) const override {
    return gfx::Size(0, altura_);
  }

  void Layout(PassKey) override {
    for (const Lugar& lugar : lugares_) {
      lugar.view->SetBounds(lugar.recuo, lugar.y, width() - 2 * lugar.recuo,
                            lugar.altura);
    }
  }

 private:
  std::vector<Lugar> lugares_;
  int altura_ = 0;
};

BEGIN_METADATA(Lista)
END_METADATA

// --- O painel -------------------------------------------------------------------

// Comandos do menu do botão direito numa linha.
enum Comando {
  kMenuAbrir = 1,
  kMenuAbrirAoFundo,
  kMenuCopiarEndereco,
  kMenuFecharAba,
};

class Painel : public painel::PainelCentral,
               public Contexto,
               public views::ContextMenuController,
               public ui::SimpleMenuModel::Delegate,
               public views::AnimationDelegateViews {
  METADATA_HEADER(Painel, painel::PainelCentral)

 public:
  explicit Painel(BrowserWindowInterface* browser)
      : painel::PainelCentral(browser,
                              visual::kIdPaleta,
                              icones_menu::kSearchIcon),
        views::AnimationDelegateViews(this),
        perfil_(browser->GetProfile()),
        anonima_(browser->GetProfile()->IsOffTheRecord()) {
    campo()->GetViewAccessibility().SetName(
        anonima_ ? u"Buscar abas e comandos"
                 : u"Buscar abas, sites e comandos");
    campo()->SetPlaceholderText(anonima_ ? u"Buscar abas e comandos"
                                         : u"Buscar abas, sites e comandos");

    rolagem_ = AddChildView(std::make_unique<views::ScrollView>());
    rolagem_->SetBackgroundColor(std::nullopt);
    rolagem_->SetDrawOverflowIndicator(false);
    rolagem_->SetHorizontalScrollBarMode(
        views::ScrollView::ScrollBarMode::kDisabled);
    // A barra piscaria a cada mudança de altura; a linha cortada no fim já
    // diz que tem mais.
    rolagem_->SetVerticalScrollBarMode(
        views::ScrollView::ScrollBarMode::kHiddenButEnabled);
    lista_ = rolagem_->SetContents(std::make_unique<Lista>());
    lista_->GetViewAccessibility().SetRole(ax::mojom::Role::kListBox);
    lista_->GetViewAccessibility().SetName(u"Resultados");
    aviso_ = lista_->AddChildView(std::make_unique<views::Label>());
    aviso_->SetFontList(Fonte(13));
    aviso_->SetEnabledColor(ui::kColorSysOnSurfaceSubtle);
    aviso_->SetSubpixelRenderingEnabled(false);
    aviso_->SetVisible(false);

    rodape_ = AddChildView(std::make_unique<painel::Rodape>());
  }

  // --- Contexto ---------------------------------------------------------------

  const Item& ItemEm(size_t indice) const override { return itens_[indice]; }

  bool Escolhido(size_t indice) const override { return escolhido_ == indice; }

  bool Aberto(size_t indice) const override {
    return AbaDe(itens_[indice]) != nullptr;
  }

  std::optional<gfx::ImageSkia> IconeDe(const Item& item) override {
    if (tabs::TabInterface* aba = item.aba.Get()) {
      // Sem ícone, o da aba é o globo do Chromium.
      const auto* site =
          favicon::ContentFaviconDriver::FromWebContents(aba->GetContents());
      TabUIHelper* ajudante = TabUIHelper::From(aba);
      if (site && site->FaviconIsValid() && ajudante) {
        return ajudante->GetFavicon().Rasterize(GetColorProvider());
      }
    }
    // Na anônima, nada do perfil normal.
    if (anonima_ || !item.url.SchemeIsHTTPOrHTTPS()) {
      return gfx::ImageSkia();
    }
    const std::string chave = item.url.spec();
    if (auto it = icones_.find(chave); it != icones_.end()) {
      return it->second;
    }
    if (icones_pedidos_.insert(chave).second) {
      favicon::FaviconService* servico = FaviconServiceFactory::GetForProfile(
          perfil_, ServiceAccessType::EXPLICIT_ACCESS);
      if (!servico) {
        return icones_[chave] = gfx::ImageSkia();
      }
      // O da página ou, sem ela no banco (um site fixado que redireciona), o
      // do domínio.
      servico->GetRawFaviconForPageURL(
          item.url, {favicon_base::IconType::kFavicon},
          static_cast<int>(std::ceil(kIcone * layer()->device_scale_factor())),
          /*fallback_to_host=*/true,
          base::BindOnce(&Painel::ChegouIcone, weak_factory_.GetWeakPtr(),
                         chave),
          &tarefas_);
    }
    return std::nullopt;
  }

  // Só o ponteiro andando de verdade escolhe: a lista mudando ou rolando por
  // baixo dele, não.
  void Passou(size_t indice, const gfx::Point& ponto) override {
    const std::optional<gfx::Point> antes =
        std::exchange(ultimo_ponto_, ponto);
    if (antes && *antes != ponto && indice < itens_.size() &&
        escolhido_ != indice) {
      Escolher(indice, /*rolar=*/false);
    }
  }

  void Apertou(size_t indice, int flags) override {
    if (indice >= itens_.size()) {
      return;
    }
    Escolher(indice, /*rolar=*/false);
    const bool do_meio = flags & ui::EF_MIDDLE_MOUSE_BUTTON;
    if (do_meio && itens_[indice].tipo == Tipo::kAba) {
      FecharAba(indice);
      return;
    }
    Abrir(itens_[indice], do_meio || (flags & ui::EF_CONTROL_DOWN));
  }

  void ApertouFechar(size_t indice) override { FecharAba(indice); }

  // --- views::View --------------------------------------------------------------

  void Layout(PassKey) override { Arrumar(); }

  // --- painel::PainelCentral ----------------------------------------------------

  // No terço de cima da página. O alto não depende da lista: o campo não anda
  // enquanto ela cresce e encolhe.
  gfx::Rect Cartao() const override {
    const int largura =
        std::min(kLargura, std::max(320, width() - 2 * painel::kMargem));
    return gfx::Rect((width() - largura) / 2, Alto(), largura, Altura());
  }

  void AoFocar(bool primeira_vez) override {
    if (primeira_vez) {
      Recolher();
      LerPaginas();
    }
    Buscar(Escolha::kPrimeiro);
  }

  // --- views::TextfieldController ---------------------------------------------

  void ContentsChanged(views::Textfield* campo,
                       const std::u16string& texto) override {
    Buscar(Escolha::kPrimeiro);
  }

  bool HandleKeyEvent(views::Textfield* campo,
                      const ui::KeyEvent& tecla) override {
    // Com o teclado japonês no meio de uma palavra, as teclas são dele.
    if (tecla.type() != ui::EventType::kKeyPressed ||
        campo->HasCompositionText()) {
      return false;
    }
    const bool shift = tecla.IsShiftDown();
    const bool ctrl = tecla.IsControlDown();
    switch (tecla.key_code()) {
      case ui::VKEY_ESCAPE:
        if (campo->GetText().empty()) {
          Fechar();
        } else {
          campo->SetText(std::u16string());
          Buscar(Escolha::kPrimeiro);
        }
        return true;
      case ui::VKEY_DOWN:
        Andar(1, /*da_a_volta=*/true);
        return true;
      case ui::VKEY_UP:
        Andar(-1, /*da_a_volta=*/true);
        return true;
      case ui::VKEY_NEXT:
        Andar(8, /*da_a_volta=*/false);
        return true;
      case ui::VKEY_PRIOR:
        Andar(-8, /*da_a_volta=*/false);
        return true;
      case ui::VKEY_TAB:
        if (ctrl) {
          return false;
        }
        Andar(shift ? -1 : 1, /*da_a_volta=*/true);
        return true;
      case ui::VKEY_RETURN:
        if (escolhido_) {
          Abrir(itens_[*escolhido_], /*ao_fundo=*/ctrl);
        }
        return true;
      case ui::VKEY_DELETE:
        // Fora de uma aba, é o recortar do campo.
        if (shift && escolhido_ && itens_[*escolhido_].tipo == Tipo::kAba) {
          FecharAba(*escolhido_);
          return true;
        }
        return false;
      default:
        return false;
    }
  }

  // --- TabStripModelObserver ----------------------------------------------------

  void OnTabStripModelChanged(TabStripModel* modelo,
                              const TabStripModelChange& mudanca,
                              const TabStripSelectionChange& selecao) override {
    recolher_ = true;
    if (segurar_ || fechando()) {
      return;
    }
    // Uma aba que pergunta antes de sair fecha depois do pedido: ainda é o
    // fechar da lista, e a Paleta fica.
    if (mudanca.type() == TabStripModelChange::kRemoved &&
        std::ranges::all_of(
            mudanca.GetRemove()->contents,
            [this](const TabStripModelChange::RemovedTab& removida) {
              return fechadas_.contains(
                  removida.tab->GetHandle().raw_value());
            })) {
      RefazerDepois(/*foco=*/true);
      return;
    }
    // Ela vem pra frente com o "Sair do site?", e o foco vai pra página dela.
    if (mudanca.type() == TabStripModelChange::kSelectionOnly &&
        selecao.active_tab_changed() && selecao.new_tab &&
        fechadas_.contains(selecao.new_tab->GetHandle().raw_value())) {
      RefazerDepois(/*foco=*/true);
      return;
    }
    PainelCentral::OnTabStripModelChanged(modelo, mudanca, selecao);
    if (!fechando()) {
      RefazerDepois(/*foco=*/false);
    }
  }

  void OnTabChangedAt(tabs::TabInterface* aba, TabChangeType tipo) override {
    // O título ou o ícone de uma aba: na próxima busca.
    recolher_ = true;
  }

  // --- views::AnimationDelegateViews: a altura do cartão ------------------------

  void AnimationProgressed(const gfx::Animation* animacao) override {
    Arrumar();
  }
  void AnimationEnded(const gfx::Animation* animacao) override { Arrumar(); }

  // --- views::ContextMenuController ---------------------------------------------

  void ShowContextMenuForViewImpl(
      views::View* fonte,
      const gfx::Point& ponto,
      ui::mojom::MenuSourceType tipo) override {
    auto* linha = views::AsViewClass<Linha>(fonte);
    if (!linha || linha->indice() >= itens_.size()) {
      return;
    }
    Escolher(linha->indice(), /*rolar=*/false);
    // O item, não a posição: a lista pode mudar com o menu aberto.
    item_do_menu_ = itens_[linha->indice()];
    const bool aba = item_do_menu_.tipo == Tipo::kAba;
    if (!aba && !item_do_menu_.url.is_valid()) {
      return;
    }
    const auto icone = [](const gfx::VectorIcon& qual) {
      return ui::ImageModel::FromVectorIcon(qual, ui::kColorMenuIcon, 16);
    };
    menu_ = std::make_unique<ui::SimpleMenuModel>(this);
    menu_->AddItemWithIcon(kMenuAbrir, aba ? u"Ir para a aba" : u"Abrir",
                           icone(aba ? icones_menu::kArrowRightIcon
                                     : icones_menu::kArrowUpRightIcon));
    if (!aba) {
      menu_->AddItemWithIcon(kMenuAbrirAoFundo, u"Abrir em segundo plano",
                             icone(icones_menu::kSquareArrowOutUpRightIcon));
    }
    menu_->AddItemWithIcon(kMenuCopiarEndereco, u"Copiar o endereço",
                           icone(icones_menu::kLinkIcon));
    if (aba) {
      menu_->AddSeparator(ui::NORMAL_SEPARATOR);
      menu_->AddItemWithIcon(kMenuFecharAba, u"Fechar a aba",
                             icone(vector_icons::kCloseIcon));
    }
    menu_runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::CONTEXT_MENU);
    menu_runner_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(ponto, gfx::Size()),
                            views::MenuAnchorPosition::kTopLeft, tipo);
  }

  // --- ui::SimpleMenuModel::Delegate --------------------------------------------

  void ExecuteCommand(int comando, int flags) override {
    switch (comando) {
      case kMenuAbrir:
        Abrir(item_do_menu_, /*ao_fundo=*/false);
        break;
      case kMenuAbrirAoFundo:
        Abrir(item_do_menu_, /*ao_fundo=*/true);
        break;
      case kMenuCopiarEndereco:
        links::Copiar(browser(), base::UTF8ToUTF16(item_do_menu_.url.spec()));
        break;
      case kMenuFecharAba:
        for (size_t i = 0; i < itens_.size(); ++i) {
          if (itens_[i].chave == item_do_menu_.chave) {
            FecharAba(i);
            break;
          }
        }
        break;
    }
  }

 private:
  // Qual fica escolhido na lista nova: o primeiro (o texto mudou) ou o mesmo
  // de antes, onde ele estiver (ou o que ficou no lugar dele).
  enum class Escolha { kPrimeiro, kMesmo };

  struct Grupo {
    std::u16string titulo;
    std::vector<Item> itens;
    int pontos = 0;
  };

  // --- Medidas ------------------------------------------------------------------

  int Alto() const { return std::clamp(height() * 16 / 100, 16, 200); }

  // O que a lista pode ocupar nesta janela.
  int ListaMaxima() const {
    return std::clamp(height() - Alto() - 24 - kCabecalho - kRodape,
                      3 * kAlturaDaLinha, kAlturaDaLista);
  }

  int AlturaFinal() const {
    // Um a mais pelo fio embaixo do campo.
    return kCabecalho + 1 + std::min(altura_da_lista_, ListaMaxima()) +
           kRodape;
  }

  // A de agora, no meio da animação.
  int Altura() const {
    return animacao_.is_animating()
               ? gfx::Tween::IntValueBetween(
                     gfx::Tween::CalculateValue(gfx::Tween::FAST_OUT_SLOW_IN,
                                                animacao_.GetCurrentValue()),
                     altura_antes_, AlturaFinal())
               : AlturaFinal();
  }

  void Arrumar() {
    const gfx::Rect cartao = Cartao();
    campo()->SetBounds(cartao.x() + painel::kInicioDoCampo, cartao.y() + 10,
                       cartao.width() - painel::kInicioDoCampo - 64,
                       kCabecalho - 20);
    const int y = cartao.y() + kCabecalho + 1;
    // Sem o limite de altura a ScrollView não dimensiona a lista.
    rolagem_->ClipHeightTo(0, ListaMaxima());
    rolagem_->SetBounds(cartao.x(), y, cartao.width(),
                        std::max(0, cartao.bottom() - kRodape - y));
    rodape_->SetBounds(cartao.x(), cartao.bottom() - kRodape, cartao.width(),
                       kRodape);
    if (cartao != cartao_pintado_) {
      gfx::Rect area = gfx::UnionRects(cartao, cartao_pintado_);
      area.Outset(kSombra);
      SchedulePaintInRect(area);
      cartao_pintado_ = cartao;
    }
  }

  // --- De onde vêm os itens -----------------------------------------------------

  // As abas, os fixados, os espaços e os comandos de agora. O histórico e a
  // barra de favoritos são lidos uma vez, em LerPaginas.
  void Recolher() {
    recolher_ = false;
    candidatos_.clear();
    recentes_.clear();
    std::map<std::string, espacos::Espaco> espacos;
    if (!anonima_) {
      for (espacos::Espaco& espaco :
           espacos::Todos(perfil_->GetOriginalProfile())) {
        const std::string id = espaco.id;
        espacos.emplace(id, std::move(espaco));
      }
    }
    std::set<std::string> ligados;
    RecolherAbas(espacos, ligados);
    if (!anonima_) {
      RecolherFixados(espacos, ligados);
      RecolherEspacos();
    }
    RecolherComandos(espacos);
  }

  // A bolinha e o nome do espaço, à direita (com um espaço só, não diz nada).
  static void PorEspaco(const std::map<std::string, espacos::Espaco>& espacos,
                        const std::string& id,
                        Item& item) {
    item.espaco = id;
    if (const auto it = espacos.find(id);
        espacos.size() > 1 && it != espacos.end()) {
      item.nota = base::UTF8ToUTF16(it->second.nome);
      item.bolinha = containers::Cor(it->second.cor);
    }
  }

  // `ligados`: os sites fixados que já têm aba nesta janela.
  void RecolherAbas(const std::map<std::string, espacos::Espaco>& espacos,
                    std::set<std::string>& ligados) {
    Profile* original = perfil_->GetOriginalProfile();
    const base::Time agora = base::Time::Now();
    std::map<std::string, std::string> espaco_do_grupo;
    ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
        [&](BrowserWindowInterface* janela) {
          const BrowserWindowInterface::Type tipo = janela->GetType();
          if (janela->GetProfile() != perfil_ ||
              (anonima_ && janela != browser()) ||
              tipo == BrowserWindowInterface::Type::TYPE_DEVTOOLS ||
              tipo == BrowserWindowInterface::Type::TYPE_FLOATING) {
            return true;
          }
          TabStripModel* modelo = janela->GetTabStripModel();
          for (int i = 0; i < modelo->count(); ++i) {
            tabs::TabInterface* aba = modelo->GetTabAtIndex(i);
            content::WebContents* pagina = aba->GetContents();
            const GURL url = pagina->GetVisibleURL();
            const TabUIHelper* ajudante = TabUIHelper::From(aba);
            const std::u16string da_pagina = TituloDe(
                ajudante ? ajudante->GetTitle() : pagina->GetTitle(), url);

            Candidato novo;
            novo.item.tipo = Tipo::kAba;
            novo.item.chave =
                "aba:" + base::NumberToString(aba->GetHandle().raw_value());
            novo.item.aba = aba->GetHandle();
            novo.item.url = url;
            novo.item.titulo = da_pagina;
            // A aba de um site fixado aparece com o nome que ele tem na
            // lateral.
            if (const std::optional<std::string> fixado =
                    fixos::SiteDaAba(pagina)) {
              if (janela == browser()) {
                ligados.insert(*fixado);
              }
              if (const std::optional<fixos::Site> site =
                      fixos::SitePorId(original, *fixado);
                  site && !site->titulo.empty()) {
                novo.item.titulo =
                    TituloDe(base::UTF8ToUTF16(site->titulo), url);
              }
            }
            novo.item.detalhe = DetalheDe(novo.item.titulo, url);
            novo.alvo = AlvoDe(novo.item.titulo, url, da_pagina);
            if (const std::optional<tab_groups::TabGroupId> grupo =
                    aba->GetGroup();
                grupo && !anonima_) {
              const std::string id = grupo->ToString();
              const auto [it, faltava] = espaco_do_grupo.try_emplace(id);
              if (faltava) {
                it->second =
                    espacos::EspacoDoGrupo(original, id).value_or("");
              }
              PorEspaco(espacos, it->second, novo.item);
            }
            if (janela != browser()) {
              // Escolher esta troca de janela: melhor saber antes.
              novo.item.nota = u"Outra janela";
            }

            const bool a_da_frente =
                janela == browser() && i == modelo->active_index();
            const base::Time usada = pagina->GetLastActiveTime();
            // A que já está à vista fica por último entre as abas.
            novo.peso = a_da_frente ? 15 : 40 + PesoDoUso(agora - usada);
            if (!a_da_frente && url != GURL(chrome::kChromeUINewTabURL)) {
              recentes_.emplace_back(usada, candidatos_.size());
            }
            candidatos_.push_back(std::move(novo));
          }
          return true;
        });
    std::ranges::stable_sort(recentes_, std::ranges::greater(),
                             &std::pair<base::Time, size_t>::first);
  }

  void RecolherFixados(const std::map<std::string, espacos::Espaco>& espacos,
                       const std::set<std::string>& ligados) {
    Profile* original = perfil_->GetOriginalProfile();
    for (const auto& [id, espaco] : espacos) {
      if (espaco.temporario) {
        continue;
      }
      const auto incluir = [&](const fixos::Site& site,
                               const std::u16string& pasta) {
        if (ligados.contains(site.id) || !site.url.is_valid()) {
          return;
        }
        Candidato novo;
        novo.item.tipo = Tipo::kFixado;
        novo.item.chave = "fixado:" + site.id;
        novo.item.id = site.id;
        novo.item.url = site.url;
        novo.item.titulo =
            TituloDe(base::UTF8ToUTF16(site.titulo), site.url);
        novo.item.detalhe = DetalheDe(novo.item.titulo, site.url);
        novo.alvo = AlvoDe(novo.item.titulo, site.url, pasta);
        novo.peso = 30;
        PorEspaco(espacos, id, novo.item);
        candidatos_.push_back(std::move(novo));
      };
      for (const fixos::Site& site : fixos::Favoritos(original, id)) {
        incluir(site, std::u16string());
      }
      for (const fixos::Entrada& entrada : fixos::Do(original, id)) {
        if (!entrada.pasta) {
          incluir(entrada.site, std::u16string());
          continue;
        }
        const std::u16string pasta = base::UTF8ToUTF16(entrada.nome);
        for (const fixos::Site& site : fixos::SitesDaPasta(entrada)) {
          incluir(site, pasta);
        }
      }
    }
  }

  void RecolherEspacos() {
    const std::string atual =
        containers::EspacoFocado(browser()).value_or(std::string());
    int posicao = 0;
    for (const espacos::Espaco& espaco :
         espacos::DaJanela(perfil_->GetOriginalProfile(),
                           espacos::GruposDaJanela(browser()))) {
      ++posicao;
      if (espaco.id == atual) {
        continue;
      }
      Candidato novo;
      novo.item.tipo = Tipo::kEspaco;
      novo.item.chave = "espaco:" + espaco.id;
      novo.item.id = espaco.id;
      novo.item.titulo = base::UTF8ToUTF16(espaco.nome);
      novo.item.detalhe = u"Espaço";
      novo.item.emoji = espaco.icone;
      novo.item.bolinha = containers::Cor(espaco.cor);
      if (posicao <= 9) {
        novo.item.teclas = TeclasDe("espaco_" + base::NumberToString(posicao));
      }
      novo.alvo = AlvoDe(novo.item.titulo, GURL(), u"espaço workspace");
      novo.peso = 34;
      candidatos_.push_back(std::move(novo));
    }
  }

  void RecolherComandos(
      const std::map<std::string, espacos::Espaco>& espacos) {
    for (const NavegadorComando& comando : comandos::Lista(browser())) {
      // A própria Paleta.
      if (comando.id == "paleta") {
        continue;
      }
      Candidato novo;
      novo.item.tipo = Tipo::kComando;
      novo.item.chave = "comando:" + comando.id;
      novo.item.id = comando.id;
      novo.item.titulo = comando.titulo;
      novo.item.teclas = TeclasDe(comando.id);
      if (const auto id = base::RemovePrefix(comando.id, "espaco:")) {
        if (const auto it = espacos.find(std::string(*id));
            it != espacos.end()) {
          novo.item.emoji = it->second.icone;
          novo.item.bolinha = containers::Cor(it->second.cor);
        }
      }
      novo.alvo = AlvoDe(comando.titulo, GURL(), comando.palavras);
      novo.peso = 18;
      candidatos_.push_back(std::move(novo));
    }
  }

  std::vector<std::u16string> TeclasDe(const std::string& comando) {
    return base::SplitString(comandos::Teclas(browser(), comando), u"+",
                             base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
  }

  void LerPaginas() {
    if (anonima_) {
      return;
    }
    if (const bookmarks::BookmarkModel* modelo =
            BookmarkModelFactory::GetForBrowserContext(perfil_);
        modelo && modelo->loaded()) {
      for (const bookmarks::UrlAndTitle& favorito : modelo->GetUniqueUrls()) {
        // Os "javascript:" da barra são botões da página, não endereços.
        if (favorito.url.SchemeIs(url::kJavaScriptScheme)) {
          continue;
        }
        std::u16string titulo = TituloDe(favorito.title, favorito.url);
        Alvo alvo = AlvoDe(titulo, favorito.url);
        favoritos_.push_back({favorito.url, std::move(titulo),
                              Chave(favorito.url), std::move(alvo), 16});
      }
    }
    if (history::HistoryService* servico = HistoryServiceFactory::GetForProfile(
            perfil_, ServiceAccessType::EXPLICIT_ACCESS)) {
      servico->ScheduleDBTask(
          FROM_HERE,
          std::make_unique<LerHistorico>(base::BindOnce(
              &Painel::ChegouHistorico, weak_factory_.GetWeakPtr())),
          &tarefas_);
    }
  }

  void ChegouHistorico(std::vector<Pagina> paginas) {
    historico_ = std::move(paginas);
    // Se a pessoa já digitou, ele entra embaixo do que está na tela, sem
    // mexer no que ela pode estar pra escolher.
    if (!fechando() && !campo()->GetText().empty()) {
      Buscar(Escolha::kMesmo, /*historico_no_fim=*/true);
    }
  }

  void ChegouIcone(const std::string& chave,
                   const favicon_base::FaviconRawBitmapResult& resultado) {
    icones_[chave] =
        resultado.is_valid()
            ? gfx::Image::CreateFrom1xPNGBytes(resultado.bitmap_data)
                  .AsImageSkia()
            : gfx::ImageSkia();
    for (size_t i = 0; i < itens_.size(); ++i) {
      if (itens_[i].url.spec() == chave) {
        linhas_[i]->SchedulePaint();
      }
    }
  }

  // --- A lista -------------------------------------------------------------------

  void Buscar(Escolha escolha, bool historico_no_fim = false) {
    if (fechando()) {
      return;
    }
    if (recolher_) {
      Recolher();
    }
    const std::string antes =
        escolhido_ ? itens_[*escolhido_].chave : std::string();
    const size_t posicao = escolhido_.value_or(0);
    itens_.clear();
    secoes_.clear();
    escolhido_.reset();

    const std::u16string texto(
        base::TrimWhitespace(campo()->GetText(), base::TRIM_ALL));
    std::u16string aviso;
    if (texto.starts_with(u'>')) {
      const std::u16string comando(
          base::TrimWhitespace(texto.substr(1), base::TRIM_ALL));
      ListarComandos(comando);
      aviso = u"Nenhum comando com “" + comando + u"”";
    } else if (texto.empty()) {
      ListarSemTexto();
      aviso = u"Digite pra buscar";
    } else {
      ListarComTexto(texto, historico_no_fim);
      aviso = u"Nada com “" + texto + u"”";
    }

    size_t novo = 0;
    if (escolha == Escolha::kMesmo && !itens_.empty()) {
      const auto mesmo =
          std::ranges::find(itens_, antes, [](const Item& item) {
            return std::string_view(item.chave);
          });
      novo = mesmo != itens_.end()
                 ? static_cast<size_t>(mesmo - itens_.begin())
                 : std::min(posicao, itens_.size() - 1);
    }
    Montar(aviso);
    if (!itens_.empty()) {
      Escolher(novo, /*rolar=*/false);
    } else {
      campo()->GetViewAccessibility().ClearActiveDescendant();
      dito_.clear();
      AtualizarDicas();
    }
    if (escolha == Escolha::kPrimeiro) {
      rolagem_->ScrollToOffset(gfx::PointF());
    }
  }

  void ListarSemTexto() {
    Grupo abas{u"Abas recentes"};
    for (const auto& [usada, i] : recentes_) {
      if (abas.itens.size() == kAbasRecentes) {
        break;
      }
      abas.itens.push_back(candidatos_[i].item);
    }
    Grupo uteis{u"Comandos"};
    const std::array<std::string, 6> kUteis = {
        comandos::Nativo(IDC_RESTORE_TAB), "memoria",
        "dividir_lado",                    "modo_foco",
        "configuracoes",                   comandos::Nativo(IDC_SHOW_DOWNLOADS),
    };
    for (const std::string& id : kUteis) {
      // Na anônima a Memória é só um aviso.
      if (uteis.itens.size() == kComandosUteis ||
          (anonima_ && id == "memoria")) {
        continue;
      }
      const auto comando = std::ranges::find_if(
          candidatos_, [&id](const Candidato& candidato) {
            return candidato.item.tipo == Tipo::kComando &&
                   candidato.item.id == id;
          });
      if (comando != candidatos_.end()) {
        uteis.itens.push_back(comando->item);
      }
    }
    std::vector<Grupo> grupos;
    grupos.push_back(std::move(abas));
    grupos.push_back(std::move(uteis));
    Juntar(std::move(grupos));
  }

  // ">": só os comandos, todos eles.
  void ListarComandos(const std::u16string& texto) {
    const Consulta consulta = Preparar(texto);
    std::vector<std::pair<int, const Candidato*>> achados;
    for (const Candidato& candidato : candidatos_) {
      if (candidato.item.tipo != Tipo::kComando) {
        continue;
      }
      const int pontos = texto.empty() ? 1 : Pontuar(candidato.alvo, consulta);
      if (pontos) {
        achados.emplace_back(pontos, &candidato);
      }
    }
    Grupo comandos;
    // Antes: na chamada, a lista pode sair daqui antes de dizer o tamanho.
    const size_t todos = achados.size();
    Encher(comandos, std::move(achados), todos, consulta);
    std::vector<Grupo> grupos;
    grupos.push_back(std::move(comandos));
    Juntar(std::move(grupos));
  }

  void ListarComTexto(const std::u16string& texto, bool historico_no_fim) {
    const Consulta consulta = Preparar(texto);
    using Achados = std::vector<std::pair<int, const Candidato*>>;
    std::map<Tipo, Achados> achados;
    // O endereço digitado já está aberto numa aba.
    bool aberto = false;
    // Uma página aparece uma vez só: a aba, o fixado, o favorito e, por
    // último, o histórico. Só conta o que casou: a página fixada com outro
    // nome ainda se acha pelo título dela.
    std::set<std::string> ja_estao;
    for (const Candidato& candidato : candidatos_) {
      const int pontos = Pontuar(candidato.alvo, consulta);
      // "Ir para o espaço X" é do ">": aqui os espaços têm a seção deles.
      if (!pontos || candidato.item.id.starts_with("espaco:")) {
        continue;
      }
      aberto |= candidato.item.tipo == Tipo::kAba &&
                candidato.alvo.endereco == consulta.inteira;
      if (candidato.item.url.is_valid()) {
        ja_estao.insert(Chave(candidato.item.url));
      }
      achados[candidato.item.tipo].emplace_back(pontos + candidato.peso,
                                                &candidato);
    }

    std::vector<Grupo> grupos;
    const auto secao = [&](Tipo tipo, std::u16string titulo, size_t maximo) {
      Grupo grupo{std::move(titulo)};
      Encher(grupo, std::move(achados[tipo]), maximo, consulta);
      grupos.push_back(std::move(grupo));
    };
    secao(Tipo::kAba, u"Abas", kMaximoDeAbas);
    secao(Tipo::kFixado, u"Fixados", kMaximoDeFixados);
    secao(Tipo::kEspaco, u"Espaços", kMaximoDeEspacos);
    secao(Tipo::kComando, u"Comandos", kMaximoDeComandos);
    grupos.push_back(DasPaginas(favoritos_, Tipo::kFavorito, u"Favoritos",
                                kMaximoDeFavoritos, consulta, ja_estao));
    Grupo historico = DasPaginas(historico_, Tipo::kHistorico, u"Histórico",
                                 kMaximoDoHistorico, consulta, ja_estao);
    if (historico_no_fim) {
      historico.pontos = 0;
    }
    grupos.push_back(std::move(historico));
    std::ranges::stable_sort(grupos, std::ranges::greater(), &Grupo::pontos);

    // O resultado da conta e o endereço digitado vêm antes de tudo; a busca,
    // depois. "24/12" e "100%" podem não ser conta nenhuma: a busca primeiro.
    std::optional<Item> conta = Conta(texto);
    const bool duvidosa = conta && NavegadorProvider::ContaDuvidosa(texto);
    // Na anônima, só as abas da janela, os comandos e a conta.
    std::optional<Item> endereco;
    if (!conta && !anonima_) {
      endereco = Endereco(texto);
    }
    if (conta && !duvidosa) {
      Juntar(Sozinho(std::move(*conta)));
    }
    if (endereco && !aberto) {
      Juntar(Sozinho(*endereco));
    }
    Juntar(std::move(grupos));
    if (endereco && aberto) {
      Juntar(Sozinho(std::move(*endereco)));
    }
    if (std::optional<Item> busca = anonima_ ? std::nullopt : Busca(texto)) {
      Juntar(Sozinho(std::move(*busca)));
    }
    if (duvidosa) {
      Juntar(Sozinho(std::move(*conta)));
    }
  }

  static std::vector<Grupo> Sozinho(Item item) {
    std::vector<Grupo> grupos(1);
    grupos.front().itens.push_back(std::move(item));
    return grupos;
  }

  // Os `maximo` melhores, já com as letras achadas marcadas.
  static void Encher(Grupo& grupo,
                     std::vector<std::pair<int, const Candidato*>> achados,
                     size_t maximo,
                     const Consulta& consulta) {
    std::ranges::stable_sort(achados, std::ranges::greater(),
                             &std::pair<int, const Candidato*>::first);
    for (const auto& [pontos, candidato] : achados) {
      if (grupo.itens.size() == maximo) {
        break;
      }
      grupo.pontos = std::max(grupo.pontos, pontos);
      Item item = candidato->item;
      Destacar(candidato->alvo, consulta, item);
      grupo.itens.push_back(std::move(item));
    }
  }

  // `ja_estao`: os endereços que já aparecem; recebe os daqui.
  static Grupo DasPaginas(const std::vector<Pagina>& paginas,
                          Tipo tipo,
                          std::u16string titulo,
                          size_t maximo,
                          const Consulta& consulta,
                          std::set<std::string>& ja_estao) {
    std::vector<std::pair<int, const Pagina*>> achadas;
    for (const Pagina& pagina : paginas) {
      if (const int pontos = Pontuar(pagina.alvo, consulta)) {
        achadas.emplace_back(pontos + pagina.peso, &pagina);
      }
    }
    std::ranges::stable_sort(achadas, std::ranges::greater(),
                             &std::pair<int, const Pagina*>::first);
    Grupo grupo{std::move(titulo)};
    // O mesmo título no mesmo site (a página 2, outro filtro) seria a mesma
    // linha de novo.
    std::set<std::pair<std::u16string, std::u16string>> iguais;
    for (const auto& [pontos, pagina] : achadas) {
      if (grupo.itens.size() == maximo) {
        break;
      }
      if (ja_estao.contains(pagina->chave)) {
        continue;
      }
      Item item;
      item.tipo = tipo;
      item.chave = "url:" + pagina->chave;
      item.url = pagina->url;
      item.titulo = pagina->titulo;
      item.detalhe = DetalheDe(item.titulo, item.url);
      if (!iguais.emplace(item.titulo, item.detalhe).second) {
        continue;
      }
      Destacar(pagina->alvo, consulta, item);
      ja_estao.insert(pagina->chave);
      grupo.pontos = std::max(grupo.pontos, pontos);
      grupo.itens.push_back(std::move(item));
    }
    return grupo;
  }

  static std::optional<Item> Conta(const std::u16string& texto) {
    // O decimal como a língua da interface escreve.
    const bool virgula =
        base::FormatDouble(0.5, 1).find(u',') != std::u16string::npos;
    std::optional<std::u16string> resultado =
        NavegadorProvider::Calcular(texto, virgula);
    if (!resultado) {
      return std::nullopt;
    }
    Item item;
    item.tipo = Tipo::kConta;
    item.chave = "conta";
    item.id = "copiar:" + base::UTF16ToUTF8(*resultado);
    item.titulo = (texto.starts_with(u'=') ? texto.substr(1) : texto) + u" = ";
    item.no_titulo.emplace_back(item.titulo.size(),
                                item.titulo.size() + resultado->size());
    item.titulo += *resultado;
    return item;
  }

  std::optional<Item> Endereco(const std::u16string& texto) const {
    const ChromeAutocompleteSchemeClassifier esquemas(perfil_);
    GURL url;
    if (AutocompleteInput::Parse(texto, std::string(), esquemas,
                                 /*parts=*/nullptr, /*scheme=*/nullptr,
                                 &url) != metrics::OmniboxInputType::URL ||
        !url.is_valid() ||
        // Nada que rode na página ou abra outro app.
        !(url.SchemeIsHTTPOrHTTPS() || url.SchemeIsFile() ||
          url.SchemeIs(content::kChromeUIScheme) ||
          url.SchemeIs(url::kAboutScheme))) {
      return std::nullopt;
    }
    Item item;
    item.tipo = Tipo::kEndereco;
    // Com o endereço: um já aberto em segundo plano daqui marca a linha dele,
    // e não a do próximo que a pessoa digitar.
    item.chave = "endereco:" + url.spec();
    item.url = std::move(url);
    item.titulo = u"Abrir ";
    item.no_titulo.emplace_back(item.titulo.size(),
                                item.titulo.size() + texto.size());
    item.titulo += texto;
    return item;
  }

  std::optional<Item> Busca(const std::u16string& texto) const {
    TemplateURLService* servico =
        TemplateURLServiceFactory::GetForProfile(perfil_);
    const TemplateURL* buscador =
        servico ? servico->GetDefaultSearchProvider() : nullptr;
    if (!buscador) {
      return std::nullopt;
    }
    Item item;
    item.tipo = Tipo::kBusca;
    item.url = GURL(buscador->url_ref().ReplaceSearchTerms(
        TemplateURLRef::SearchTermsArgs(texto), servico->search_terms_data()));
    if (!item.url.is_valid()) {
      return std::nullopt;
    }
    item.chave = "busca:" + item.url.spec();
    item.titulo = u"Pesquisar por “";
    item.no_titulo.emplace_back(item.titulo.size(),
                                item.titulo.size() + texto.size());
    item.titulo += texto + u"”";
    item.nota = buscador->short_name();
    return item;
  }

  // Põe os grupos no fim da lista.
  void Juntar(std::vector<Grupo> grupos) {
    for (Grupo& grupo : grupos) {
      if (grupo.itens.empty()) {
        continue;
      }
      secoes_.emplace_back(itens_.size(), std::move(grupo.titulo));
      std::ranges::move(grupo.itens, std::back_inserter(itens_));
    }
  }

  // Põe a lista na tela, nas mesmas linhas de antes.
  void Montar(const std::u16string& aviso) {
    const int antes = Altura();
    while (linhas_.size() < itens_.size()) {
      Linha* linha =
          lista_->AddChildView(std::make_unique<Linha>(this, linhas_.size()));
      linha->set_context_menu_controller(this);
      linhas_.push_back(linha);
    }
    // O título de uma seção só ajuda quando há outra.
    const bool com_titulos =
        std::ranges::count_if(secoes_, [](const auto& secao) {
          return !secao.second.empty();
        }) > 1;
    std::vector<Lista::Lugar> lugares;
    int y = kFolgaDaLista;
    size_t titulos = 0;
    auto secao = secoes_.begin();
    for (size_t i = 0; i < linhas_.size(); ++i) {
      linhas_[i]->SetVisible(i < itens_.size());
      if (i >= itens_.size()) {
        continue;
      }
      if (secao != secoes_.end() && secao->first == i) {
        if (i > 0) {
          y += kEntreSecoes;
        }
        if (com_titulos && !secao->second.empty()) {
          views::Label* titulo = TituloDaSecao(titulos++);
          titulo->SetText(secao->second);
          lugares.push_back({titulo, kCentroDoIcone - kIcone / 2, y + 6,
                             kAlturaDaSecao - 8});
          y += kAlturaDaSecao;
        }
        ++secao;
      }
      lugares.push_back({linhas_[i], 0, y, kAlturaDaLinha});
      y += kAlturaDaLinha;
    }
    for (size_t i = 0; i < titulos_.size(); ++i) {
      titulos_[i]->SetVisible(i < titulos);
    }
    aviso_->SetVisible(itens_.empty());
    if (itens_.empty()) {
      aviso_->SetText(aviso);
      aviso_->GetViewAccessibility().AnnouncePolitely(aviso);
      lugares.push_back({aviso_, 24, 0, kAlturaDoAviso});
      y = kAlturaDoAviso;
    } else {
      y += kFolgaDaLista;
    }
    altura_da_lista_ = y;
    lista_->Arrumar(std::move(lugares), y);
    for (size_t i = 0; i < itens_.size(); ++i) {
      linhas_[i]->Atualizar(NomeFalado(itens_[i]), itens_.size());
    }

    // Cresce e encolhe a partir de onde está (na abertura, já no tamanho).
    animacao_.Stop();
    const base::TimeDelta tempo = movimento::Duracao(kTempoDaAltura);
    if (std::exchange(montada_, true) && antes != AlturaFinal() &&
        !tempo.is_zero()) {
      altura_antes_ = antes;
      animacao_.SetDuration(tempo);
      animacao_.Start();
    }
    Arrumar();
  }

  views::Label* TituloDaSecao(size_t indice) {
    if (indice == titulos_.size()) {
      views::Label* titulo =
          lista_->AddChildView(std::make_unique<views::Label>());
      titulo->SetFontList(Fonte(11, gfx::Font::Weight::SEMIBOLD));
      titulo->SetEnabledColor(ui::kColorSysOnSurfaceSubtle);
      titulo->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      titulo->SetSubpixelRenderingEnabled(false);
      titulo->SetCanProcessEventsWithinSubtree(false);
      // Os leitores de tela já dizem o tipo em cada linha.
      titulo->GetViewAccessibility().SetIsIgnored(true);
      titulos_.push_back(titulo);
    }
    return titulos_[indice];
  }

  static std::u16string NomeFalado(const Item& item) {
    std::u16string nome = item.titulo;
    const auto juntar = [&nome](std::u16string_view parte) {
      if (!parte.empty()) {
        nome.append(u", ").append(parte);
      }
    };
    switch (item.tipo) {
      case Tipo::kAba:
        juntar(u"aba aberta");
        break;
      case Tipo::kFixado:
        juntar(u"site fixado");
        break;
      case Tipo::kEspaco:
        return u"Ir para o espaço " + nome;
      case Tipo::kComando:
        juntar(u"comando");
        juntar(base::JoinString(item.teclas, u" "));
        return nome;
      case Tipo::kFavorito:
        juntar(u"favorito");
        break;
      case Tipo::kHistorico:
        juntar(u"do histórico");
        break;
      case Tipo::kConta:
        juntar(u"copiar o resultado");
        return nome;
      case Tipo::kEndereco:
      case Tipo::kBusca:
        break;
    }
    juntar(item.detalhe);
    juntar(item.nota);
    return nome;
  }

  // --- A escolha ------------------------------------------------------------------

  void Escolher(size_t indice, bool rolar) {
    const std::optional<size_t> antes = std::exchange(escolhido_, indice);
    if (antes && *antes != indice && *antes < itens_.size()) {
      linhas_[*antes]->AtualizarEscolha();
    }
    linhas_[indice]->AtualizarEscolha();
    // O foco do teclado não sai do campo; o leitor de tela segue a linha. Na
    // mesma linha com outro item não há troca pra ele perceber: diz o nome.
    const std::u16string nome = NomeFalado(itens_[indice]);
    views::ViewAccessibility& do_campo = campo()->GetViewAccessibility();
    const bool mesma_linha = linha_dita_ == indice;
    do_campo.SetActiveDescendant(*linhas_[indice]);
    if (mesma_linha && nome != dito_) {
      do_campo.AnnouncePolitely(nome);
    }
    linha_dita_ = indice;
    dito_ = nome;
    AtualizarDicas();
    if (rolar) {
      RolarAte(indice);
    }
  }

  void Andar(int passos, bool da_a_volta) {
    if (itens_.empty()) {
      return;
    }
    const int total = static_cast<int>(itens_.size());
    const int atual = static_cast<int>(escolhido_.value_or(0));
    const int novo = da_a_volta ? (atual + passos + total) % total
                                : std::clamp(atual + passos, 0, total - 1);
    Escolher(static_cast<size_t>(novo), /*rolar=*/true);
  }

  // Pela altura final da lista: no meio da animação o ScrollViewToVisible
  // rolaria pra caber num pedaço que ainda está abrindo.
  void RolarAte(size_t indice) {
    // A seta logo depois da letra: a lista nova ainda não foi arrumada.
    GetWidget()->LayoutRootViewIfNecessary();
    const gfx::Rect linha = linhas_[indice]->bounds();
    const int altura = std::min(altura_da_lista_, ListaMaxima());
    const int topo = rolagem_->GetVisibleRect().y();
    // Com o título da seção à vista, se é a primeira dela.
    const bool primeira = std::ranges::contains(
        secoes_, indice, &std::pair<size_t, std::u16string>::first);
    const int cima =
        indice == 0 ? 0
                    : linha.y() - (primeira ? kAlturaDaSecao : 0) - kFolgaDaLista;
    if (cima < topo) {
      rolagem_->ScrollToOffset(gfx::PointF(0, std::max(0, cima)));
    } else if (linha.bottom() + kFolgaDaLista > topo + altura) {
      rolagem_->ScrollToOffset(
          gfx::PointF(0, linha.bottom() + kFolgaDaLista - altura));
    }
  }

  // As teclas que valem pra linha escolhida.
  void AtualizarDicas() {
    const std::optional<Tipo> tipo =
        escolhido_ ? std::optional(itens_[*escolhido_].tipo) : std::nullopt;
    const bool comandos = campo()->GetText().starts_with(u'>');
    const bool aberta = tipo && *tipo != Tipo::kAba && AbaDe(itens_[*escolhido_]);
    if (dicas_de_ == std::tuple(tipo, comandos, aberta)) {
      return;
    }
    dicas_de_ = std::tuple(tipo, comandos, aberta);
    std::vector<painel::Dica> dicas;
    if (aberta) {
      dicas.push_back({u"↑↓", u"escolher"});
      dicas.push_back({u"↵", u"ir para a aba"});
    } else if (tipo) {
      dicas.push_back({u"↑↓", u"escolher"});
      switch (*tipo) {
        case Tipo::kConta:
          dicas.push_back({u"↵", u"copiar o resultado"});
          break;
        case Tipo::kAba:
          dicas.push_back({u"↵", u"ir para a aba"});
          dicas.push_back({u"⇧Del", u"fechar a aba"});
          break;
        case Tipo::kEspaco:
          dicas.push_back({u"↵", u"ir para o espaço"});
          break;
        case Tipo::kComando:
          dicas.push_back({u"↵", u"executar"});
          break;
        case Tipo::kFixado:
        case Tipo::kFavorito:
        case Tipo::kHistorico:
        case Tipo::kEndereco:
          dicas.push_back({u"↵", u"abrir"});
          dicas.push_back({u"Ctrl ↵", u"em segundo plano"});
          break;
        case Tipo::kBusca:
          dicas.push_back({u"↵", u"pesquisar"});
          dicas.push_back({u"Ctrl ↵", u"em segundo plano"});
          break;
      }
    }
    if (!comandos) {
      dicas.push_back({u">", u"só comandos"});
    } else if (!tipo) {
      dicas.push_back({u"esc", u"limpar"});
    }
    rodape_->SetDicas(std::move(dicas));
  }

  // --- Abrir e fechar -------------------------------------------------------------

  // A aba de fundo que já saiu desta linha, se ainda existe.
  tabs::TabInterface* AbaDe(const Item& item) const {
    const auto it = abertos_.find(item.chave);
    return it == abertos_.end() ? nullptr : it->second.Get();
  }

  // Por valor: abrir mexe nas abas, e a lista muda.
  void Abrir(Item item, bool ao_fundo) {
    BrowserWindowInterface* janela = browser();
    // Já aberto daqui: vai pra aba, em vez de abrir outra igual.
    if (tabs::TabInterface* aba = AbaDe(item)) {
      if (!ao_fundo) {
        IrPraAba(aba->GetHandle());
      }
      return;
    }
    switch (item.tipo) {
      case Tipo::kAba:
        // Já está aberta: em segundo plano não há o que fazer.
        if (!ao_fundo) {
          IrPraAba(item.aba);
        }
        return;
      case Tipo::kFixado:
        AbrirFixado(item, ao_fundo);
        return;
      case Tipo::kEspaco:
        Fechar();
        espacos::IrPara(janela, item.id);
        return;
      case Tipo::kComando:
      case Tipo::kConta:
        Fechar();
        comandos::Executar(janela, item.id);
        return;
      case Tipo::kFavorito:
      case Tipo::kHistorico:
        AbrirEndereco(item, ui::PAGE_TRANSITION_LINK, ao_fundo);
        return;
      case Tipo::kEndereco:
        AbrirEndereco(item, ui::PAGE_TRANSITION_TYPED, ao_fundo);
        return;
      case Tipo::kBusca:
        AbrirEndereco(item, ui::PAGE_TRANSITION_GENERATED, ao_fundo);
        return;
    }
  }

  // Em qualquer janela do perfil; se a aba é de outro espaço, a janela vai
  // junto (patch no TabStripModel::ActivateTab).
  void IrPraAba(const tabs::TabHandle& qual) {
    tabs::TabInterface* aba = qual.Get();
    BrowserWindowInterface* janela =
        aba ? aba->GetBrowserWindowInterface() : nullptr;
    TabStripModel* modelo = janela ? janela->GetTabStripModel() : nullptr;
    const int indice =
        modelo ? modelo->GetIndexOfTab(aba) : TabStripModel::kNoTab;
    if (indice == TabStripModel::kNoTab) {
      // Fechou enquanto a lista estava na tela.
      Refazer(/*foco=*/false);
      return;
    }
    const bool outra_janela = janela != browser();
    Fechar();
    if (indice != modelo->active_index()) {
      modelo->ActivateTabAt(
          indice, TabStripUserGestureDetails(
                      TabStripUserGestureDetails::GestureType::kOther));
    } else {
      // Já na frente: o foco pode ter voltado pra barra de endereço.
      modelo->GetWebContentsAt(indice)->Focus();
    }
    if (outra_janela) {
      janela->GetWindow()->Activate();
    }
  }

  // O container em que as abas novas do espaço abrem.
  std::string ContainerDo(const std::string& espaco) const {
    return anonima_ || espaco.empty()
               ? std::string()
               : containers::ContainerDoEspaco(perfil_->GetOriginalProfile(),
                                               espaco)
                     .value_or(std::string());
  }

  std::string EspacoAtual() const {
    return containers::EspacoFocado(browser()).value_or(std::string());
  }

  // Numa aba nova logo depois da atual, ou na própria, se ela é uma "Nova
  // aba" que ninguém usou.
  void AbrirEndereco(const Item& item,
                     ui::PageTransition transicao,
                     bool ao_fundo) {
    TabStripModel* modelo = browser()->GetTabStripModel();
    if (ao_fundo) {
      // A Paleta fica: dá pra abrir vários.
      segurar_ = true;
      // Depois da última aberta daqui: elas ficam na ordem em que foram
      // pedidas.
      int depois_de = modelo->active_index();
      if (tabs::TabInterface* ultima = ultima_ao_fundo_.Get()) {
        const int i = modelo->GetIndexOfTab(ultima);
        if (i != TabStripModel::kNoTab &&
            modelo->GetTabGroupForTab(i) ==
                modelo->GetTabGroupForTab(depois_de)) {
          depois_de = i;
        }
      }
      const int nova = containers::AbrirEmContainer(
          modelo, item.url, ContainerDo(EspacoAtual()), depois_de,
          /*ativar=*/false, transicao);
      segurar_ = false;
      ultima_ao_fundo_ = modelo->GetTabAtIndex(nova)->GetHandle();
      MarcarAberto(item, modelo->GetTabAtIndex(nova));
      return;
    }
    Fechar();
    content::WebContents* ativa = modelo->GetActiveWebContents();
    if (ativa && ativa->GetVisibleURL() == GURL(chrome::kChromeUINewTabURL) &&
        !ativa->GetController().CanGoBack()) {
      content::NavigationController::LoadURLParams carregar(item.url);
      carregar.transition_type = transicao;
      ativa->GetController().LoadURLWithParams(carregar);
      ativa->Focus();
      return;
    }
    const int nova = containers::AbrirEmContainer(
        modelo, item.url, ContainerDo(EspacoAtual()), modelo->active_index(),
        /*ativar=*/true, transicao);
    modelo->GetWebContentsAt(nova)->Focus();
  }

  // Como o clique na lateral: no espaço do site, numa aba ligada a ele.
  void AbrirFixado(const Item& item, bool ao_fundo) {
    BrowserWindowInterface* janela = browser();
    TabStripModel* modelo = janela->GetTabStripModel();
    int depois_de = modelo->active_index();
    if (ao_fundo && item.espaco != EspacoAtual()) {
      depois_de = FimDoEspaco(item.espaco);
      // O espaço ainda não tem abas nesta janela: só dá pra abrir indo pra
      // ele.
      ao_fundo = depois_de != TabStripModel::kNoTab;
    }
    base::WeakPtr<content::WebContents> vazia;
    if (!ao_fundo) {
      Fechar();
      if (item.espaco != EspacoAtual()) {
        // Num espaço sem abas, a troca cria uma "Nova aba", que sobra.
        const int antes = modelo->count();
        espacos::IrPara(janela, item.espaco);
        if (modelo->count() > antes && modelo->GetActiveWebContents()) {
          vazia = modelo->GetActiveWebContents()->GetWeakPtr();
        }
      }
      depois_de = modelo->active_index();
    }
    segurar_ = true;
    const int nova = containers::AbrirEmContainer(
        modelo, item.url, ContainerDo(item.espaco), depois_de, !ao_fundo,
        ui::PAGE_TRANSITION_AUTO_BOOKMARK);
    tabs::TabInterface* da_nova = modelo->GetTabAtIndex(nova);
    content::WebContents* aba = da_nova->GetContents();
    LigarAoSite(aba, item.id);
    if (!ao_fundo) {
      aba->Focus();
      rotas::FecharVazia(janela, vazia);
    }
    segurar_ = false;
    if (ao_fundo) {
      MarcarAberto(item, da_nova);
    }
  }

  // A última aba do espaço nesta janela, ou kNoTab.
  int FimDoEspaco(const std::string& espaco) const {
    TabStripModel* modelo = browser()->GetTabStripModel();
    Profile* original = perfil_->GetOriginalProfile();
    for (int i = modelo->count() - 1; i >= 0; --i) {
      if (const std::optional<tab_groups::TabGroupId> grupo =
              modelo->GetTabGroupForTab(i);
          grupo && espacos::EspacoDoGrupo(original, grupo->ToString()) ==
                       espaco) {
        return i;
      }
    }
    return TabStripModel::kNoTab;
  }

  // A aba já nasce no lugar do site na lateral, e volta ligada na próxima
  // sessão (o mesmo do Ligar em fixos.cc).
  void LigarAoSite(content::WebContents* aba, const std::string& site) {
    fixos::LigarAba(aba, site);
    if (SessionService* sessao =
            SessionServiceFactory::GetForProfileIfExisting(perfil_)) {
      sessao->AddTabExtraData(
          sessions::SessionTabHelper::IdForWindowContainingTab(aba),
          sessions::SessionTabHelper::IdForTab(aba), fixos::kSessionKey, site);
    }
  }

  void MarcarAberto(const Item& item, tabs::TabInterface* aba) {
    recolher_ = true;
    abertos_[item.chave] = aba->GetHandle();
    for (size_t i = 0; i < itens_.size(); ++i) {
      if (itens_[i].chave == item.chave) {
        linhas_[i]->SchedulePaint();
      }
    }
    AtualizarDicas();
  }

  void FecharAba(size_t indice) {
    tabs::TabInterface* aba =
        indice < itens_.size() ? itens_[indice].aba.Get() : nullptr;
    BrowserWindowInterface* janela =
        aba ? aba->GetBrowserWindowInterface() : nullptr;
    TabStripModel* modelo = janela ? janela->GetTabStripModel() : nullptr;
    const int lugar =
        modelo ? modelo->GetIndexOfTab(aba) : TabStripModel::kNoTab;
    if (lugar != TabStripModel::kNoTab) {
      fechadas_.insert(aba->GetHandle().raw_value());
      // Fechar a última aba da anônima leva a janela, e a Paleta com ela.
      base::WeakPtr<Painel> ainda_aqui = weak_factory_.GetWeakPtr();
      segurar_ = true;
      modelo->CloseWebContentsAt(lugar,
                                 TabCloseTypes::CLOSE_USER_GESTURE |
                                     TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB);
      if (!ainda_aqui) {
        return;
      }
      segurar_ = false;
    }
    Refazer(/*foco=*/true);
  }

  // A lista com as abas de agora, na mesma escolha. `foco`: fechar a aba da
  // frente levou o foco pra página da seguinte.
  void Refazer(bool foco) {
    if (fechando() || janela_fechando()) {
      return;
    }
    if (foco && GetWidget()->IsActive()) {
      campo()->RequestFocus();
    } else if (foco) {
      // Um diálogo na frente: pedir o foco tomaria o teclado dele.
      GetFocusManager()->SetStoredFocusView(campo());
    }
    Recolher();
    Buscar(Escolha::kMesmo);
  }

  // Fora do aviso do TabStripModel: a aba nova ainda vai ganhar o espaço dela
  // e ser ligada ao site fixado.
  void RefazerDepois(bool foco) {
    refazer_com_foco_ |= foco;
    foco_volta_ = refazer_com_foco_;
    if (std::exchange(refazer_pendente_, true)) {
      return;
    }
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&Painel::RefazerAgora,
                                  weak_factory_.GetWeakPtr()));
  }

  void RefazerAgora() {
    refazer_pendente_ = false;
    foco_volta_ = false;
    Refazer(std::exchange(refazer_com_foco_, false));
  }

  const raw_ptr<Profile> perfil_;
  const bool anonima_;

  raw_ptr<views::ScrollView> rolagem_ = nullptr;
  raw_ptr<Lista> lista_ = nullptr;
  raw_ptr<views::Label> aviso_ = nullptr;
  raw_ptr<painel::Rodape> rodape_ = nullptr;
  std::vector<raw_ptr<Linha>> linhas_;
  std::vector<raw_ptr<views::Label>> titulos_;

  // Onde se busca.
  std::vector<Candidato> candidatos_;
  // As abas, da usada por último pra trás (posição em `candidatos_`).
  std::vector<std::pair<base::Time, size_t>> recentes_;
  std::vector<Pagina> favoritos_;
  std::vector<Pagina> historico_;
  // As abas mudaram: recolher de novo na próxima busca.
  bool recolher_ = false;
  bool refazer_pendente_ = false;
  bool refazer_com_foco_ = false;

  // O que está na tela.
  std::vector<Item> itens_;
  // Onde cada seção começa e o título dela (vazio: sem título).
  std::vector<std::pair<size_t, std::u16string>> secoes_;
  std::optional<size_t> escolhido_;
  // Os abertos daqui numa aba de fundo (Item::chave) e a aba de cada um.
  std::map<std::string, tabs::TabHandle> abertos_;
  tabs::TabHandle ultima_ao_fundo_;
  // As abas que a lista fechou (o id do TabHandle).
  std::set<int32_t> fechadas_;
  std::optional<gfx::Point> ultimo_ponto_;
  std::optional<size_t> linha_dita_;
  std::u16string dito_;
  std::optional<std::tuple<std::optional<Tipo>, bool, bool>> dicas_de_;

  // A altura do cartão.
  int altura_da_lista_ = 0;
  int altura_antes_ = 0;
  bool montada_ = false;
  gfx::Rect cartao_pintado_;
  gfx::LinearAnimation animacao_{this};

  std::map<std::string, gfx::ImageSkia> icones_;
  std::set<std::string> icones_pedidos_;
  // Os ícones e o histórico: fechando, o que não começou nem roda.
  base::CancelableTaskTracker tarefas_;

  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
  Item item_do_menu_;

  base::WeakPtrFactory<Painel> weak_factory_{this};
};

BEGIN_METADATA(Painel)
END_METADATA

}  // namespace

bool Abrir(BrowserWindowInterface* browser, const std::u16string& texto) {
  using painel::PainelCentral;
  if (!browser ||
      browser->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
      !PainelCentral::Area(browser)) {
    return false;
  }
  if (PainelCentral* aberta =
          PainelCentral::Aberto(browser, visual::kIdPaleta)) {
    aberta->Focar(texto);
  } else {
    PainelCentral::Mostrar(browser, std::make_unique<Painel>(browser), texto);
  }
  return true;
}

}  // namespace navegador::paleta
