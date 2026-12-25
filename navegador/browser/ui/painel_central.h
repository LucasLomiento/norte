// O que os painéis por cima da página (a Memória e a Paleta) têm em comum: a
// página escurecida e desfocada atrás, o cartão com o campo de busca no alto,
// as fontes e as teclas desenhadas, o rodapé, e como eles abrem, fecham e
// devolvem o foco. O que é de um só mora no arquivo dele.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_PAINEL_CENTRAL_H_
#define NAVEGADOR_BROWSER_UI_PAINEL_CENTRAL_H_

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ref.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/color/color_id.h"
#include "ui/events/event_observer.h"
#include "ui/gfx/font.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/text_constants.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/controls/textfield/textfield_controller.h"
#include "ui/views/event_monitor.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/view.h"
#include "ui/views/view_tracker.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_observer.h"

class BrowserWindowInterface;

namespace gfx {
class Canvas;
class RenderText;
struct VectorIcon;
}  // namespace gfx

namespace navegador::painel {

// --- Medidas -----------------------------------------------------------------

inline constexpr int kRaio = 14;
// Folga do cartão até a borda da página.
inline constexpr int kMargem = 28;
inline constexpr int kCabecalho = 60;
inline constexpr int kRodape = 36;
// Onde o texto do campo começa, a partir da borda do cartão (depois da lupa).
inline constexpr int kInicioDoCampo = 54;

// --- Desenho -----------------------------------------------------------------

gfx::FontList Fonte(int tamanho,
                    gfx::Font::Weight peso = gfx::Font::Weight::NORMAL);

bool Escuro(const views::View* view);
SkColor Cor(const views::View* view, ui::ColorId id);

// Texto com corte, em até `linhas` linhas (a altura de cada uma vale só com
// mais de uma).
std::unique_ptr<gfx::RenderText> Texto(std::u16string_view texto,
                                       const gfx::FontList& fonte,
                                       SkColor cor,
                                       const gfx::Rect& area,
                                       size_t linhas,
                                       int entrelinha,
                                       gfx::ElideBehavior corte);

// Uma linha de texto cortada com "…" (ou no meio, pra endereço).
void Escrever(gfx::Canvas* canvas,
              std::u16string_view texto,
              const gfx::FontList& fonte,
              SkColor cor,
              const gfx::Rect& area,
              gfx::ElideBehavior corte = gfx::ELIDE_TAIL);

// Tecla desenhada ("esc", "↵"): o texto num retângulo de contorno. Devolve a
// largura (a mesma do LarguraDaTecla).
int LarguraDaTecla(std::u16string_view texto);
int DesenharTecla(gfx::Canvas* canvas,
                  const views::View* view,
                  std::u16string_view texto,
                  int x,
                  int centro_y);

// --- Peças --------------------------------------------------------------------

// O campo de busca: o Tab vai pro HandleKeyEvent do painel, em vez de levar o
// foco pra fora, como o FocusManager faria; e o Esc também, em vez de parar a
// página que carrega ou fechar a busca dela.
class CampoDeBusca : public views::Textfield {
  METADATA_HEADER(CampoDeBusca, views::Textfield)

 public:
  CampoDeBusca();
  ~CampoDeBusca() override;

  // views::Textfield:
  bool SkipDefaultKeyEventProcessing(const ui::KeyEvent& tecla) override;
};

// A tecla e o que ela faz, no rodapé. Textos fixos: ficam por referência.
struct Dica {
  std::u16string_view tecla;
  std::u16string_view faz;
};

class Rodape : public views::View {
  METADATA_HEADER(Rodape, views::View)

 public:
  // `nota`: à direita, com um cadeado (onde fica guardado). Vazia, só as
  // teclas.
  explicit Rodape(std::u16string nota = std::u16string());
  ~Rodape() override;

  // Aparecem as que cabem, na ordem.
  void SetDicas(std::vector<Dica> dicas);

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override;
  void OnThemeChanged() override;

 private:
  const std::u16string nota_;
  std::vector<Dica> dicas_;
};

// --- O painel -------------------------------------------------------------------

// A casca: ocupa a área da página (o layout do MultiContentsView estica pelo
// id, ver visual::CobreAPagina), escurece e desfoca o que está atrás e
// desenha o cartão com o campo. Fecha com um clique fora dele, quando a aba
// ativa troca, quando o foco vai pra fora da página (a barra de endereço, a
// lateral) e com a janela. Quem herda diz o tamanho do cartão e enche o
// resto.
class PainelCentral : public views::View,
                      public views::TextfieldController,
                      public TabStripModelObserver,
                      public views::FocusChangeListener,
                      public views::WidgetObserver,
                      public ui::EventObserver {
  METADATA_HEADER(PainelCentral, views::View)

 public:
  // `icone`: o que fica antes do campo.
  PainelCentral(BrowserWindowInterface* browser,
                int id,
                const gfx::VectorIcon& icone);
  PainelCentral(const PainelCentral&) = delete;
  PainelCentral& operator=(const PainelCentral&) = delete;
  ~PainelCentral() override;

  // A área da página na janela, onde os painéis entram (nulo se ela não tem
  // ou está fechando).
  static views::View* Area(BrowserWindowInterface* browser);
  // O painel `id` aberto na janela (nulo se não há, ou se já está sumindo).
  static PainelCentral* Aberto(BrowserWindowInterface* browser, int id);
  // Põe `painel` por cima da página e o foco no campo, com `texto`. Só um por
  // vez: o que estava aberto fecha. A janela precisa ter a Area.
  static void Mostrar(BrowserWindowInterface* browser,
                      std::unique_ptr<PainelCentral> painel,
                      const std::u16string& texto);

  // O foco no campo, com `texto` (vazio num painel já aberto: fica o que
  // estava escrito, selecionado).
  void Focar(const std::u16string& texto);
  // Some esmaecendo e sai da janela (fora da pilha de quem pediu).
  void Fechar();
  bool fechando() const { return fechando_; }

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override;
  bool OnMousePressed(const ui::MouseEvent& evento) override;
  void OnThemeChanged() override;
  void AddedToWidget() override;
  void RemovedFromWidget() override;

  // views::FocusChangeListener:
  void OnDidChangeFocus(views::View* antes, views::View* agora) override;
  void OnFocusManagerDestroying(views::FocusManager* foco) override;

  // TabStripModelObserver:
  void OnTabStripModelChanged(TabStripModel* modelo,
                              const TabStripModelChange& mudanca,
                              const TabStripSelectionChange& selecao) override;

  // views::WidgetObserver:
  void OnWidgetDestroying(views::Widget* widget) override;

  // ui::EventObserver: os cliques na janela toda. Na lateral (a aba em que já
  // se está, a área vazia) nem o foco nem a aba mudam.
  using views::View::OnEvent;
  void OnEvent(const ui::Event& evento) override;

 protected:
  // Onde fica o cartão, nas coordenadas do painel.
  virtual gfx::Rect Cartao() const = 0;
  // O texto do campo foi posto por quem abriu (`primeira_vez`: o painel
  // acabou de aparecer): buscar.
  virtual void AoFocar(bool primeira_vez) = 0;
  // O que mais o cabeçalho e o cartão têm, por cima do fundo e por baixo das
  // peças. `x_esc`: onde começa a tecla "esc", à direita do campo.
  virtual void PintarCartao(gfx::Canvas* canvas,
                            const gfx::Rect& cartao,
                            int x_esc) {}

  // Fio de um lado ao outro do cartão.
  void PintarFio(gfx::Canvas* canvas, const gfx::Rect& cartao, int y) const;

  BrowserWindowInterface* browser() const { return browser_; }
  CampoDeBusca* campo() const { return campo_; }
  bool janela_fechando() const { return janela_fechando_; }

  // Enquanto liga, trocar de aba não fecha o painel (abrir numa aba de fundo,
  // fechar uma aba pela lista).
  bool segurar_ = false;
  // O foco já volta pro campo numa tarefa marcada: perdê-lo agora não fecha o
  // painel.
  bool foco_volta_ = false;

 private:
  // O foco do teclado está no painel (ou volta pra ele quando a janela for
  // ativada).
  bool TemOFoco();
  void DevolverOFoco();
  void FecharSeSemFoco();
  void Aparecer();
  void Tirar();

  const raw_ptr<BrowserWindowInterface> browser_;
  const raw_ref<const gfx::VectorIcon> icone_;
  raw_ptr<CampoDeBusca> campo_ = nullptr;
  bool primeira_vez_ = true;
  // Quem tinha o foco quando o painel abriu (a página, a prévia por cima dela,
  // a barra de endereço): recebe de volta.
  views::ViewTracker foco_antes_;
  raw_ptr<views::FocusManager> observado_ = nullptr;
  std::unique_ptr<views::EventMonitor> cliques_;
  // O botão desceu fora da área da página, com o painel já aberto.
  bool apertou_fora_ = false;
  bool fechando_ = false;
  bool janela_fechando_ = false;

  base::ScopedObservation<views::Widget, views::WidgetObserver> janela_widget_{
      this};
  base::WeakPtrFactory<PainelCentral> weak_factory_{this};
};

}  // namespace navegador::painel

#endif  // NAVEGADOR_BROWSER_UI_PAINEL_CENTRAL_H_
