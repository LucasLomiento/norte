#include "navegador/browser/ui/desfazer.h"

#include <algorithm>
#include <map>
#include <utility>

#include "base/auto_reset.h"
#include "base/functional/bind.h"
#include "base/location.h"
#include "base/scoped_observation.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "chrome/browser/performance_manager/public/background_tab_loading_policy.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/tab_restore_service_factory.h"
#include "chrome/browser/ui/browser_live_tab_context.h"
#include "chrome/browser/ui/browser_tabrestore.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "components/sessions/content/content_live_tab.h"
#include "components/sessions/content/content_platform_specific_tab_data.h"
#include "components/sessions/core/serialized_navigation_entry.h"
#include "components/sessions/core/serialized_user_agent_override.h"
#include "components/sessions/core/session_constants.h"
#include "components/sessions/core/session_id.h"
#include "components/sessions/core/tab_restore_service.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/tabs/public/split_tab_data.h"
#include "components/tabs/public/tab_group.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_observer.h"
#include "navegador/browser/containers/containers.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/ui/espacos.h"
#include "navegador/browser/ui/pilula.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/ui_base_types.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/range/range.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/label.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/view_utils.h"

namespace navegador::desfazer {

namespace {

constexpr int kAltura = 40;
constexpr int kAlturaDoBotao = 28;
// Metade da altura: acompanha a curva da pílula.
constexpr int kRaioDoBotao = 14;
constexpr base::TimeDelta kTempo = base::Seconds(6);
// Quem tirou o ponteiro de cima no fim da conta ainda tem este tanto.
constexpr base::TimeDelta kTempoMinimo = base::Seconds(2);
constexpr base::TimeDelta kEntrar = base::Milliseconds(150);
constexpr base::TimeDelta kSair = base::Milliseconds(220);
// As abas que conferem algo antes de sair fecham uma a uma, logo depois das
// outras: um aviso só, com a conta certa.
constexpr base::TimeDelta kEsperaPelasOutras = base::Milliseconds(120);

// O "Desfazer" da pílula: com fundo próprio (tem cara de botão) nas cores do
// aviso, que nos dois temas é escuro sobre claro ou claro sobre escuro.
class Botao : public views::MdTextButton {
  METADATA_HEADER(Botao, views::MdTextButton)

 public:
  Botao(PressedCallback ao_clicar, base::RepeatingClosure ao_mudar_o_foco)
      : views::MdTextButton(std::move(ao_clicar), u"Desfazer"),
        ao_mudar_o_foco_(std::move(ao_mudar_o_foco)) {
    SetStyle(ui::ButtonStyle::kTonal);
    SetCornerRadius(kRaioDoBotao);
    SetMinSize(gfx::Size(0, kAlturaDoBotao));
    SetCustomPadding(gfx::Insets::VH(4, 12));
    SetEnabledTextColors(ui::kColorToastForeground);
    SetTextSubpixelRenderingEnabled(false);
    // O realce do tema é feito pro fundo da janela; o do aviso é o oposto
    // dele no claro.
    views::InkDrop::Get(this)->SetBaseColorCallback(
        base::BindRepeating([](const Botao* botao) { return botao->Realce(); },
                            base::Unretained(this)));
  }

  // views::MdTextButton:
  void OnThemeChanged() override {
    views::MdTextButton::OnThemeChanged();
    SetBgColorOverride(ui::ColorVariant(Realce()));
  }
  void OnFocus() override {
    views::MdTextButton::OnFocus();
    ao_mudar_o_foco_.Run();
  }
  void OnBlur() override {
    views::MdTextButton::OnBlur();
    ao_mudar_o_foco_.Run();
  }

 private:
  SkColor Realce() const {
    return SkColorSetA(GetColorProvider()->GetColor(ui::kColorToastForeground),
                       0x24);
  }

  const base::RepeatingClosure ao_mudar_o_foco_;
};

BEGIN_METADATA(Botao)
END_METADATA

// A pílula, filha da área das páginas: não some ao trocar de aba.
class Aviso : public views::View, public views::ViewObserver {
  METADATA_HEADER(Aviso, views::View)

 public:
  explicit Aviso(BrowserWindowInterface* browser) : browser_(browser) {
    pilula::Preparar(this, pilula::kIdDesfazer);
    // Entrar no botão também é estar em cima da pílula.
    SetNotifyEnterExitOnChild(true);
    GetViewAccessibility().SetRole(ax::mojom::Role::kStatus);
    layout_ = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 12));
    layout_->set_minimum_cross_axis_size(kAltura);
    layout_->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    rotulo_ = AddChildView(std::make_unique<views::Label>());
    rotulo_->SetFontList(gfx::FontList());
    rotulo_->SetEnabledColor(ui::kColorToastForeground);
    rotulo_->SetAutoColorReadabilityEnabled(false);
    rotulo_->SetSubpixelRenderingEnabled(false);
    rotulo_->SetElideBehavior(gfx::ELIDE_TAIL);
    layout_->SetFlexForView(rotulo_, 1);
    botao_ = AddChildView(std::make_unique<Botao>(
        base::BindRepeating(&Aviso::Clicou, base::Unretained(this)),
        base::BindRepeating(&Aviso::Contar, base::Unretained(this))));
    AddAccelerator(ui::Accelerator(ui::VKEY_ESCAPE, ui::EF_NONE));
  }

  void Mostrar(const std::u16string& texto, base::OnceClosure acao) {
    const bool a_vista = tempo_.IsRunning() || Parado();
    // Se o anterior já estava sumindo, a remoção dele não pode levar este.
    weak_factory_.InvalidateWeakPtrs();
    saindo_ = false;
    acao_ = std::move(acao);
    const bool com_botao = !acao_.is_null();
    rotulo_->SetText(texto);
    if (!com_botao) {
      DevolverFoco();
    }
    botao_->SetVisible(com_botao);
    botao_->GetViewAccessibility().SetDescription(texto);
    layout_->set_inside_border_insets(
        gfx::Insets::TLBR(0, 18, 0, com_botao ? 8 : 18));
    if (!area_.IsObserving()) {
      area_.Observe(parent());
    }
    Posicionar();
    SchedulePaint();
    if (!a_vista) {
      pilula::Aparecer(this, kEntrar);
    }
    tempo_.Stop();
    falta_ = kTempo;
    Contar();
    GetViewAccessibility().SetName(texto);
    GetViewAccessibility().AnnouncePolitely(
        com_botao ? texto + u". Botão Desfazer disponível." : texto);
  }

  bool TemAcao() const { return !saindo_ && !acao_.is_null(); }

  void Dispensar() {
    DevolverFoco();
    weak_factory_.InvalidateWeakPtrs();
    tempo_.Stop();
    acao_.Reset();
    pilula::Dispensar(weak_factory_.GetWeakPtr());
  }

  // views::View:
  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    SchedulePaint();
  }
  void OnPaint(gfx::Canvas* canvas) override {
    pilula::PintarFundo(canvas, this);
  }
  void OnMouseEntered(const ui::MouseEvent& event) override {
    em_cima_ = true;
    if (std::exchange(saindo_, false)) {
      // Chegou nela no meio da saída: volta.
      weak_factory_.InvalidateWeakPtrs();
      falta_ = kTempoMinimo;
      pilula::Aparecer(this, kEntrar);
    }
    Contar();
  }
  void OnMouseExited(const ui::MouseEvent& event) override {
    em_cima_ = false;
    Contar();
  }
  // Esc dispensa, só com o foco no botão: no resto do tempo o Esc é da
  // página.
  bool CanHandleAccelerators() const override {
    return views::View::CanHandleAccelerators() && botao_->HasFocus();
  }
  bool AcceleratorPressed(const ui::Accelerator& atalho) override {
    Dispensar();
    return true;
  }

  // views::ViewObserver (a área das páginas):
  void OnViewBoundsChanged(views::View* area) override { Posicionar(); }
  void OnViewIsDeleting(views::View* area) override { area_.Reset(); }

 private:
  bool Parado() const { return em_cima_ || botao_->HasFocus(); }

  // O tempo para com o ponteiro em cima ou o foco no botão.
  void Contar() {
    if (Parado()) {
      if (tempo_.IsRunning()) {
        falta_ = std::max(kTempoMinimo,
                          tempo_.desired_run_time() - base::TimeTicks::Now());
        tempo_.Stop();
      }
    } else if (!tempo_.IsRunning() && !saindo_ && GetVisible()) {
      tempo_.Start(FROM_HERE, falta_,
                   base::BindOnce(&Aviso::Esconder, base::Unretained(this)));
    }
  }

  void Posicionar() {
    if (!subida_) {
      subida_ = pilula::SubidaAcimaDe(parent(), pilula::kIdAbaNova);
    }
    SetBoundsRect(pilula::NoPe(parent(), GetPreferredSize({}).width(), kAltura,
                               *subida_));
  }

  void Esconder() {
    saindo_ = true;
    pilula::Sumir(weak_factory_.GetWeakPtr(), kSair);
  }

  void Clicou() {
    if (saindo_ || acao_.is_null()) {
      return;
    }
    // Fora do clique: a ação mexe na janela inteira.
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, std::move(acao_));
    Dispensar();
  }

  // O botão vai sumir com o foco nele: volta pra página.
  void DevolverFoco() {
    if (!botao_->HasFocus()) {
      return;
    }
    if (content::WebContents* ativa =
            browser_->GetTabStripModel()->GetActiveWebContents()) {
      ativa->Focus();
    }
  }

  // A janela vive mais que a pílula.
  const raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<views::BoxLayout> layout_ = nullptr;
  raw_ptr<views::Label> rotulo_ = nullptr;
  raw_ptr<Botao> botao_ = nullptr;
  base::OnceClosure acao_;
  std::optional<int> subida_;
  bool em_cima_ = false;
  bool saindo_ = false;
  base::TimeDelta falta_ = kTempo;
  base::OneShotTimer tempo_;
  base::ScopedObservation<views::View, views::ViewObserver> area_{this};
  base::WeakPtrFactory<Aviso> weak_factory_{this};
};

BEGIN_METADATA(Aviso)
END_METADATA

views::View* AreaDasPaginas(BrowserWindowInterface* browser) {
  BrowserView* janela = BrowserView::GetBrowserViewForBrowser(browser);
  return janela ? janela->contents_container() : nullptr;
}

Aviso* AvisoDaJanela(views::View* area) {
  return area ? views::AsViewClass<Aviso>(
                    pilula::Achar(area, pilula::kIdDesfazer))
              : nullptr;
}

}  // namespace

void Avisar(BrowserWindowInterface* browser,
            const std::u16string& texto,
            base::OnceClosure ao_desfazer) {
  views::View* area = AreaDasPaginas(browser);
  if (!area || !area->GetWidget()) {
    return;
  }
  Aviso* aviso = AvisoDaJanela(area);
  if (!aviso) {
    aviso = area->AddChildView(std::make_unique<Aviso>(browser));
  }
  aviso->Mostrar(texto, std::move(ao_desfazer));
}

bool TemAcao(BrowserWindowInterface* browser) {
  const Aviso* aviso = AvisoDaJanela(AreaDasPaginas(browser));
  return aviso && aviso->TemAcao();
}

void Dispensar(BrowserWindowInterface* browser) {
  if (Aviso* aviso = AvisoDaJanela(AreaDasPaginas(browser))) {
    aviso->Dispensar();
  }
}

// --- Fechamento --------------------------------------------------------------

namespace {

// O TabRestoreServiceHelper::kMaxEntries.
constexpr size_t kMaximoDeRecentes = 25;

// A entrada está no Ctrl+Shift+T (solta: as de uma janela fechada não contam).
bool NaLista(const sessions::TabRestoreService* recentes, SessionID entrada) {
  return std::ranges::any_of(
      recentes->entries(),
      [entrada](const auto& outra) { return outra->id == entrada; });
}

}  // namespace

// Uma divisão de tela com abas entre as fechadas: volta se todas voltarem.
struct Fechamento::Divisao {
  split_tabs::SplitTabId id;
  split_tabs::SplitTabVisualData visual;
  size_t quantas;
};

// Uma aba, como estava antes de fechar. Observa a página só pra saber se a
// pessoa desistiu no "Sair do site?".
class Fechamento::Aba : public content::WebContentsObserver {
 public:
  Aba(content::WebContents* pagina, base::RepeatingClosure ao_desistir)
      : content::WebContentsObserver(pagina),
        ao_desistir_(std::move(ao_desistir)) {}

  bool Volta() const {
    return fechou && !temporaria && !vazia && !navegacoes.empty();
  }

  // content::WebContentsObserver:
  void BeforeUnloadDialogCancelled() override {
    desistiu = true;
    ao_desistir_.Run();
  }

  tabs::TabHandle aba;
  int posicao_no_grupo = 0;
  std::vector<sessions::SerializedNavigationEntry> navegacoes;
  int navegacao_atual = 0;
  sessions::SerializedUserAgentOverride agente;
  std::map<std::string, std::string> extra;
  std::unique_ptr<sessions::tab_restore::PlatformSpecificTabData> dados;
  std::optional<split_tabs::SplitTabId> divisao;
  // A entrada dela no Ctrl+Shift+T.
  std::optional<SessionID> entrada;
  // A entrada estava mesmo na lista quando a aba fechou (ela guarda poucas).
  std::optional<bool> na_lista;
  bool ativa = false;
  // De container temporário: os dados somem com a última aba dele, e ela
  // voltaria deslogada.
  bool temporaria = false;
  // "Nova guia" sem uso: fecha e não faz falta.
  bool vazia = false;
  bool fechou = false;
  bool desistiu = false;

 private:
  const base::RepeatingClosure ao_desistir_;
};

Fechamento::Fechamento(BrowserWindowInterface* browser,
                       const tab_groups::TabGroupId& grupo)
    : browser_(browser),
      model_(browser->GetTabStripModel()),
      grupo_(grupo),
      espaco_(espacos::EspacoDoGrupo(browser->GetProfile(), grupo.ToString())
                  .value_or(std::string())) {
  model_->AddObserver(this);
}

Fechamento::~Fechamento() {
  model_->RemoveObserver(this);
}

std::unique_ptr<Fechamento::Aba> Fechamento::Guardar(int index) {
  tabs::TabInterface* tab = model_->GetTabAtIndex(index);
  content::WebContents* pagina = tab->GetContents();
  auto aba = std::make_unique<Aba>(
      pagina, base::BindRepeating(&Fechamento::AvisarDepois,
                                  weak_factory_.GetWeakPtr()));
  aba->aba = tab->GetHandle();
  aba->posicao_no_grupo =
      index -
      static_cast<int>(
          model_->group_model()->GetTabGroup(grupo_)->ListTabs().start());
  aba->ativa = index == model_->active_index();
  aba->vazia = espacos::NovaGuiaSemUso(pagina);
  if (std::optional<std::string> container =
          containers::IdForWebContents(pagina)) {
    const std::optional<containers::Container> dados =
        containers::Get(browser_->GetProfile(), *container);
    aba->temporaria = !dados || dados->temporario;
  }
  if (aba->vazia || aba->temporaria) {
    return aba;
  }

  // O mesmo que o Chromium guarda pro Ctrl+Shift+T
  // (TabRestoreServiceHelper::PopulateTab).
  auto* viva = sessions::ContentLiveTab::GetOrCreateForWebContents(pagina);
  if (!viva->IsInitialBlankNavigation()) {
    const int atual = viva->GetCurrentEntryIndex();
    const int fim = std::min(viva->GetEntryCount() - 1,
                             atual + sessions::gMaxPersistNavigationCount);
    for (int i = std::max(0, atual - sessions::gMaxPersistNavigationCount);
         i <= fim; ++i) {
      sessions::SerializedNavigationEntry entrada = viva->GetEntryAtIndex(i);
      if (entrada.virtual_url().is_empty()) {
        continue;
      }
      if (i <= atual) {
        aba->navegacao_atual = static_cast<int>(aba->navegacoes.size());
      }
      aba->navegacoes.push_back(std::move(entrada));
    }
  }
  aba->agente = viva->GetUserAgentOverride();
  aba->dados = viva->GetPlatformSpecificTabData();
  if (auto* contexto = BrowserLiveTabContext::From(browser_)) {
    aba->extra = contexto->GetExtraDataForTab(index);
  }
  aba->divisao = tab->GetSplit();
  if (aba->divisao &&
      !std::ranges::contains(divisoes_, *aba->divisao, &Divisao::id)) {
    const split_tabs::SplitTabData* divisao =
        model_->GetSplitData(*aba->divisao);
    divisoes_.push_back(
        {*aba->divisao, *divisao->visual_data(), divisao->ListTabs().size()});
  }
  return aba;
}

void Fechamento::Fechar(const std::vector<int>& indices) {
  visual_ = *model_->group_model()->GetTabGroup(grupo_)->visual_data();
  for (int index : indices) {
    abas_.push_back(Guardar(index));
  }
  // De trás pra frente, com a ativa por último: a janela não pula pra outro
  // espaço no meio. A última que sai põe uma aba nova no espaço
  // (NavegadorManterEspaco).
  std::vector<tabs::TabHandle> ordem;
  for (const auto& aba : abas_) {
    ordem.push_back(aba->aba);
  }
  std::ranges::reverse(ordem);
  if (tabs::TabInterface* ativa = model_->GetActiveTab()) {
    std::ranges::stable_partition(ordem, [ativa](const tabs::TabHandle& aba) {
      return aba != ativa->GetHandle();
    });
  }
  {
    base::AutoReset fechando(&fechando_, true);
    for (const tabs::TabHandle& handle : ordem) {
      tabs::TabInterface* aba = handle.Get();
      const int index =
          aba ? model_->GetIndexOfTab(aba) : TabStripModel::kNoTab;
      if (index != TabStripModel::kNoTab) {
        model_->CloseWebContentsAt(
            index, TabCloseTypes::CLOSE_USER_GESTURE |
                       TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB);
      }
    }
  }
  AvisarDepois();
}

void Fechamento::OnTabStripModelChanged(
    TabStripModel* tab_strip_model,
    const TabStripModelChange& change,
    const TabStripSelectionChange& selection) {
  if (change.type() != TabStripModelChange::kRemoved) {
    return;
  }
  bool fechou = false;
  for (const auto& removida : change.GetRemove()->contents) {
    const auto it = std::ranges::find_if(abas_, [&removida](const auto& aba) {
      return aba->aba == removida.tab->GetHandle();
    });
    if (it == abas_.end() || (*it)->fechou) {
      continue;
    }
    // Foi pra outra janela, ou a pessoa ficou nela no "Sair do site?" e
    // fechou depois, por outro motivo: não é desta conta.
    if (removida.remove_reason != TabRemovedReason::kDeleted ||
        (*it)->desistiu) {
      abas_.erase(it);
      continue;
    }
    (*it)->fechou = true;
    (*it)->entrada = removida.session_id;
    fechou = true;
  }
  if (fechou && !fechando_) {
    AvisarDepois();
  }
}

void Fechamento::AvisarDepois() {
  // Com um "Sair do site?" na tela, o aviso contaria o tempo atrás dele: sai
  // quando a pessoa responder.
  if (std::ranges::any_of(abas_, [](const auto& aba) {
        return !aba->fechou && !aba->desistiu;
      })) {
    return;
  }
  espera_.Start(FROM_HERE, kEsperaPelasOutras,
                base::BindOnce(&Fechamento::Avisar, base::Unretained(this)));
}

void Fechamento::Avisar() {
  const auto fechadas =
      std::ranges::count_if(abas_, [](const auto& aba) { return aba->fechou; });
  if (fechadas == 0 || model_->closing_all()) {
    return;
  }
  if (const auto* recentes = TabRestoreServiceFactory::GetForProfileIfExisting(
          browser_->GetProfile())) {
    for (const auto& aba : abas_) {
      if (aba->entrada && !aba->na_lista) {
        aba->na_lista = NaLista(recentes, *aba->entrada);
      }
    }
  }
  base::ScopedClosureRunner soltar(base::BindOnce(
      &Fechamento::Soltar, weak_factory_.GetWeakPtr(), ++aviso_));
  base::OnceClosure ao_desfazer;
  if (std::ranges::any_of(abas_,
                          [](const auto& aba) { return aba->Volta(); })) {
    ao_desfazer = base::BindOnce(&Fechamento::Desfazer,
                                 weak_factory_.GetWeakPtr(), std::move(soltar));
  }
  desfazer::Avisar(browser_,
                   fechadas == 1
                       ? u"1 aba fechada"
                       : base::NumberToString16(fechadas) + u" abas fechadas",
                   std::move(ao_desfazer));
}

void Fechamento::Soltar(int aviso) {
  if (aviso == aviso_) {
    std::erase_if(abas_, [](const auto& aba) { return aba->fechou; });
  }
}

std::optional<tab_groups::TabGroupId> Fechamento::GrupoDoEspaco() const {
  for (const tab_groups::TabGroupId& id :
       model_->group_model()->ListTabGroups()) {
    if (id == grupo_ || (!espaco_.empty() &&
                         espacos::EspacoDoGrupo(browser_->GetProfile(),
                                                id.ToString()) == espaco_)) {
      return id;
    }
  }
  return std::nullopt;
}

void Fechamento::Desfazer(base::ScopedClosureRunner soltar) {
  if (!model_->group_model() || model_->closing_all()) {
    return;
  }
  // O grupo do espaço pode ter fechado (o espaço temporário vai embora com
  // ele): volta com o mesmo id, nome e cor, e as regras do espaço religam.
  const std::optional<tab_groups::TabGroupId> existente = GrupoDoEspaco();
  const tab_groups::TabGroupId grupo = existente.value_or(grupo_);
  auto* recentes =
      TabRestoreServiceFactory::GetForProfileIfExisting(browser_->GetProfile());

  // `abas_` está na ordem da lateral: cada uma entra com as anteriores já no
  // lugar, menos as que fecharam e não voltam (`faltam`).
  int faltam = 0;
  std::vector<content::WebContents*> paginas;
  std::map<split_tabs::SplitTabId, std::vector<tabs::TabHandle>> metades;
  tabs::TabHandle ativa;
  for (const auto& aba : abas_) {
    if (!aba->Volta()) {
      faltam += aba->fechou ? 1 : 0;
      // Ficou aberta ("Sair do site?" e Cancelar): a divisão dela volta com
      // as outras.
      tabs::TabInterface* const ficou = aba->fechou ? nullptr : aba->aba.Get();
      if (ficou && aba->divisao && !ficou->IsSplit() &&
          model_->GetIndexOfTab(ficou) != TabStripModel::kNoTab &&
          ficou->GetGroup() == grupo) {
        metades[*aba->divisao].push_back(aba->aba);
      }
      continue;
    }
    // A pessoa já trouxe esta de volta pelo Ctrl+Shift+T. (Com a lista
    // cheia, pode ter saído dela por falta de lugar.)
    if (recentes && aba->entrada && aba->na_lista.value_or(false) &&
        recentes->entries().size() < kMaximoDeRecentes &&
        !NaLista(recentes, *aba->entrada)) {
      continue;
    }
    int index = model_->count();
    if (model_->group_model()->ContainsTabGroup(grupo)) {
      const gfx::Range faixa =
          model_->group_model()->GetTabGroup(grupo)->ListTabs();
      index = std::min(static_cast<int>(faixa.end()),
                       static_cast<int>(faixa.start()) +
                           std::max(0, aba->posicao_no_grupo - faltam));
      // Uma divisão feita enquanto o aviso estava à vista: entrar no meio
      // dela a desmontaria.
      while (index > 0 && index < model_->count() &&
             model_->GetSplitForTab(index).has_value() &&
             model_->GetSplitForTab(index) ==
                 model_->GetSplitForTab(index - 1)) {
        ++index;
      }
    }
    const auto* dados =
        static_cast<const sessions::ContentPlatformSpecificTabData*>(
            aba->dados.get());
    content::WebContents* pagina = chrome::AddRestoredTab(
        browser_, aba->navegacoes, index, aba->navegacao_atual,
        /*extension_app_id=*/std::string(), grupo, /*select=*/false,
        /*pin=*/false, base::TimeTicks(), base::Time(),
        dados ? dados->session_storage_namespace() : nullptr, aba->agente,
        aba->extra, /*from_session_restore=*/false,
        /*is_active_browser=*/std::nullopt);
    // Voltou: no Ctrl+Shift+T ela seria uma repetida.
    if (recentes && aba->entrada) {
      recentes->RemoveEntryById(*aba->entrada);
    }
    paginas.push_back(pagina);
    const tabs::TabHandle handle =
        tabs::TabInterface::GetFromContents(pagina)->GetHandle();
    if (aba->ativa) {
      ativa = handle;
    }
    if (aba->divisao) {
      metades[*aba->divisao].push_back(handle);
    }
  }
  // Fechar a última aba do container temporário apaga os dados dele: a aba
  // voltaria deslogada, em outro container.
  const auto temporarias = std::ranges::count_if(abas_, [](const auto& aba) {
    return aba->fechou && aba->temporaria;
  });
  if (temporarias > 0) {
    desfazer::Avisar(browser_,
                     temporarias == 1
                         ? u"A aba de container temporário não volta"
                         : u"As abas de container temporário não voltam");
  }
  if (paginas.empty()) {
    return;
  }
  if (!existente && visual_) {
    model_->ChangeTabGroupVisuals(grupo, *visual_);
  }
  if (performance_manager::policies::CanScheduleLoadForRestoredTabs()) {
    performance_manager::policies::ScheduleLoadForRestoredTabs(paginas);
  } else {
    for (content::WebContents* pagina : paginas) {
      pagina->GetController().LoadIfNecessary();
    }
  }

  for (const Divisao& divisao : divisoes_) {
    const auto it = metades.find(divisao.id);
    if (it == metades.end() || it->second.size() != divisao.quantas ||
        divisao.quantas < 2) {
      continue;
    }
    std::vector<int> indices;
    for (const tabs::TabHandle& handle : it->second) {
      indices.push_back(model_->GetIndexOfTab(handle.Get()));
    }
    std::ranges::sort(indices);
    model_->RestoreSplit(split_tabs::SplitTabId::GenerateNew(), indices,
                         divisao.visual);
  }

  // A janela volta pra onde estava: a aba em uso, se ela fechou junto.
  if (tabs::TabInterface* aba = ativa.Get()) {
    model_->ActivateTabAt(model_->GetIndexOfTab(aba));
  } else if (model_->GetFocusedGroup() != grupo) {
    model_->EnterFocusMode(grupo);
  }
}

}  // namespace navegador::desfazer
