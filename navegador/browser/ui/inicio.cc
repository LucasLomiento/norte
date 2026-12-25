#include "navegador/browser/ui/inicio.h"

#include <algorithm>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/functional/function_ref.h"
#include "base/location.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/tab_restore_service_factory.h"
#include "chrome/browser/ui/browser_tabrestore.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/global_browser_collection.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/grit/generated_resources.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/prefs/pref_service.h"
#include "components/sessions/content/content_platform_specific_tab_data.h"
#include "components/sessions/core/session_id.h"
#include "components/sessions/core/tab_restore_service.h"
#include "components/sessions/core/tab_restore_service_observer.h"
#include "components/sessions/core/tab_restore_types.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "navegador/browser/containers/containers.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/containers/fixos.h"
#include "navegador/browser/containers/titulos.h"
#include "navegador/browser/ui/containers/containers_ui.h"
#include "navegador/browser/ui/matiz.h"
#include "ui/webui/webui_util.h"
#include "url/gurl.h"

namespace navegador::inicio {

namespace {

namespace tab_restore = sessions::tab_restore;

// "Continuar" mostra no máximo estas abas fechadas.
constexpr size_t kFechadasNaPagina = 4;

// De onde a página é: a janela, o grupo de abas e o espaço.
struct Lugar {
  raw_ptr<const TabStripModel> abas = nullptr;
  std::optional<tab_groups::TabGroupId> grupo;
  std::string espaco;
};

std::string EspacoDe(Profile* perfil,
                     const std::optional<tab_groups::TabGroupId>& grupo) {
  const std::optional<std::string> espaco =
      grupo ? espacos::EspacoDoGrupo(perfil, grupo->ToString()) : std::nullopt;
  return espaco.value_or(espacos::Ativo(perfil));
}

Lugar LugarDaPagina(Profile* perfil, content::WebContents* pagina) {
  Lugar lugar;
  if (tabs::TabInterface* aba =
          pagina ? tabs::TabInterface::MaybeGetFromContents(pagina) : nullptr) {
    if (BrowserWindowInterface* janela = aba->GetBrowserWindowInterface()) {
      lugar.abas = janela->GetTabStripModel();
    }
    lugar.grupo = aba->GetGroup();
  }
  lugar.espaco = EspacoDe(perfil, lugar.grupo);
  return lugar;
}

// Antes de a página existir (a fonte é do perfil, não da aba): a janela em
// uso, que é onde a nova aba está nascendo.
Lugar LugarDaJanelaEmUso(Profile* perfil) {
  Lugar lugar;
  BrowserWindowInterface* janela =
      GlobalBrowserCollection::GetInstance()->GetLastActiveBrowser();
  if (janela && janela->GetProfile() == perfil) {
    lugar.abas = janela->GetTabStripModel();
    lugar.grupo = lugar.abas->GetFocusedGroup();
  }
  lugar.espaco = EspacoDe(perfil, lugar.grupo);
  return lugar;
}

// A cor do espaço ("#RRGGBB"), pra luz da página; vazia num espaço preto,
// cinza ou branco: tingir com ela deixava uma mancha.
std::string CorDoEspaco(Profile* perfil, const std::string& id) {
  const std::optional<espacos::Espaco> espaco = espacos::Get(perfil, id);
  if (!espaco) {
    return std::string();
  }
  const SkColor cor = containers::Cor(espaco->cor);
  return matiz::Tem(cor) ? containers::Hex(cor) : std::string();
}

// --- Continuar ---------------------------------------------------------------

// Passa pelas abas fechadas, da mais nova pra mais velha, com a entrada de
// cada uma: ela mesma ou a divisão, o grupo ou a janela com que ela fechou
// (na janela, a que estava em uso vem primeiro). Para quando `ver` devolve
// falso.
void Percorrer(const sessions::TabRestoreService& servico,
               base::FunctionRef<bool(const tab_restore::Entry&,
                                      const tab_restore::Tab&)> ver) {
  const auto todas = [&ver](const tab_restore::Entry& entrada,
                            const auto& abas) {
    return std::ranges::all_of(
        abas, [&](const auto& aba) { return ver(entrada, *aba); });
  };
  for (const auto& entrada : servico.entries()) {
    bool continuar = true;
    switch (entrada->type) {
      case tab_restore::Type::TAB:
        continuar =
            ver(*entrada, static_cast<const tab_restore::Tab&>(*entrada));
        break;
      case tab_restore::Type::SPLIT:
        continuar = todas(
            *entrada, static_cast<const tab_restore::Split&>(*entrada).tabs);
        break;
      case tab_restore::Type::GROUP:
        continuar = todas(
            *entrada, static_cast<const tab_restore::Group&>(*entrada).tabs);
        break;
      case tab_restore::Type::WINDOW: {
        const auto& janela = static_cast<const tab_restore::Window&>(*entrada);
        // Janela de app ou pop-up: as abas dela não são de um espaço.
        if (janela.window_type != sessions::SessionWindow::TYPE_NORMAL ||
            !janela.app_name.empty()) {
          break;
        }
        const size_t em_uso = static_cast<size_t>(janela.selected_tab_index);
        if (janela.selected_tab_index >= 0 && em_uso < janela.tabs.size()) {
          continuar = ver(*entrada, *janela.tabs[em_uso]);
        }
        // A em uso passa de novo aqui: quem monta a lista tira as repetidas.
        continuar = continuar && todas(*entrada, janela.tabs);
        break;
      }
    }
    if (!continuar) {
      return;
    }
  }
}

// A aba fechou no espaço `espaco`? As de outro não aparecem: cada espaço tem
// as próprias abas.
bool FechouNoEspaco(Profile* perfil,
                    const tab_restore::Tab& aba,
                    const std::string& espaco) {
  // O id do espaço vai com a aba, e fica no disco; o grupo dela não.
  if (const auto it = aba.extra_data.find(containers::kSessaoEspacoKey);
      it != aba.extra_data.end() && !it->second.empty()) {
    return it->second == espaco;
  }
  const std::optional<tab_groups::TabGroupId>& grupo =
      aba.group ? aba.group : aba.ephemeral_group;
  if (!grupo) {
    return true;
  }
  if (const std::optional<std::string> dono =
          espacos::EspacoDoGrupo(perfil, grupo->ToString())) {
    return *dono == espaco;
  }
  // De antes de o navegador reabrir (os grupos voltam com outro id): vale o
  // nome do grupo, que é o do espaço. O de um espaço que não existe mais (o
  // temporário de uma extensão, por exemplo) fica de fora.
  const std::string titulo =
      aba.group_visual_data ? base::UTF16ToUTF8(aba.group_visual_data->title())
                            : std::string();
  if (titulo.empty()) {
    return true;
  }
  const std::optional<espacos::Espaco> atual = espacos::Get(perfil, espaco);
  return atual &&
         (titulo == atual->nome || titulo == atual->icone + " " + atual->nome);
}

const sessions::SerializedNavigationEntry& PaginaDe(
    const tab_restore::Tab& aba) {
  return aba.navigations[aba.normalized_navigation_index()];
}

// O site fixado já está na lateral: não precisa voltar por aqui.
bool DeSiteFixado(Profile* perfil, const tab_restore::Tab& aba) {
  const auto it = aba.extra_data.find(fixos::kSessionKey);
  return it != aba.extra_data.end() &&
         fixos::SitePorId(perfil, it->second).has_value();
}

std::string TituloDe(const tab_restore::Tab& aba) {
  if (const auto it = aba.extra_data.find(titulos::kSessionKey);
      it != aba.extra_data.end() && !it->second.empty()) {
    return it->second;
  }
  const sessions::SerializedNavigationEntry& pagina = PaginaDe(aba);
  return pagina.title().empty() ? pagina.virtual_url().GetContent()
                                : base::UTF16ToUTF8(pagina.title());
}

// Era de um container que não existe mais: voltaria na conta comum.
bool SemContainer(Profile* perfil, const tab_restore::Tab& aba) {
  const auto it = aba.extra_data.find(containers::kSessionExtraDataKey);
  if (it == aba.extra_data.end() || it->second.empty()) {
    return false;
  }
  const std::optional<containers::Container> container =
      containers::Get(perfil, it->second);
  return !container || container->temporario;
}

base::ListValue Fechadas(Profile* perfil,
                         const sessions::TabRestoreService& servico,
                         const Lugar& lugar) {
  // Os endereços que não entram (de novo): os já abertos no espaço e os que
  // já estão na lista.
  std::set<GURL> fora;
  for (int i = 0; lugar.abas && i < lugar.abas->count(); ++i) {
    if (lugar.abas->GetTabGroupForTab(i) == lugar.grupo) {
      fora.insert(lugar.abas->GetWebContentsAt(i)->GetVisibleURL());
    }
  }
  base::ListValue lista;
  Percorrer(servico, [&](const tab_restore::Entry& entrada,
                         const tab_restore::Tab& aba) {
    if (aba.navigations.empty()) {
      return true;
    }
    const GURL& url = PaginaDe(aba).virtual_url();
    if ((!url.SchemeIsHTTPOrHTTPS() && !url.SchemeIsFile()) ||
        fora.contains(url) || DeSiteFixado(perfil, aba) ||
        SemContainer(perfil, aba) || !FechouNoEspaco(perfil, aba, lugar.espaco)) {
      return true;
    }
    fora.insert(url);
    lista.Append(base::DictValue()
                     .Set("id", aba.id.id())
                     .Set("titulo", TituloDe(aba))
                     .Set("url", url.spec()));
    return lista.size() < kFechadasNaPagina;
  });
  return lista;
}

// Reabre a aba fechada `id` com o histórico dela no lugar de `pagina` (uma
// nova aba, que some), no espaço em que a página está. Fora da classe das
// mensagens, que morre junto com a página no meio disto.
void Reabrir(base::WeakPtr<content::WebContents> pagina, SessionID id) {
  tabs::TabInterface* aba =
      pagina ? tabs::TabInterface::MaybeGetFromContents(pagina.get()) : nullptr;
  BrowserWindowInterface* janela =
      aba ? aba->GetBrowserWindowInterface() : nullptr;
  if (!janela) {
    return;
  }
  TabStripModel* abas = janela->GetTabStripModel();
  const int indice = abas->GetIndexOfTab(aba);
  sessions::TabRestoreService* servico =
      TabRestoreServiceFactory::GetForProfile(janela->GetProfile());
  if (indice == TabStripModel::kNoTab || !servico || servico->IsRestoring()) {
    return;
  }
  const tab_restore::Tab* fechada = nullptr;
  bool sozinha = false;
  Percorrer(*servico, [&](const tab_restore::Entry& entrada,
                          const tab_restore::Tab& candidata) {
    if (candidata.id != id || candidata.navigations.empty()) {
      return true;
    }
    fechada = &candidata;
    sozinha = entrada.type == tab_restore::Type::TAB;
    return false;
  });
  if (!fechada) {
    return;
  }
  content::SessionStorageNamespaceHandle* armazenamento =
      fechada->platform_data
          ? static_cast<const sessions::ContentPlatformSpecificTabData*>(
                fechada->platform_data.get())
                ->session_storage_namespace()
          : nullptr;
  if (!aba->IsActivated()) {
    abas->ActivateTabAt(indice);
  }
  // Não pelo RestoreEntryById: ele devolve a aba ao grupo de onde ela saiu,
  // que pode estar noutra janela, e trocando a aba em uso por uma de uma
  // janela fechada ele fecha a que acabou de abrir.
  if (aba->IsSplit()) {
    // Num painel da divisão: entra escondida e toma o lugar desta nele.
    content::WebContents* nova = chrome::AddRestoredTab(
        janela, fechada->navigations, abas->count(),
        fechada->normalized_navigation_index(), fechada->extension_app_id,
        aba->GetGroup(), /*select=*/false, /*pin=*/false, base::TimeTicks(),
        base::Time(), armazenamento, fechada->user_agent_override,
        fechada->extra_data, /*from_session_restore=*/false,
        /*is_active_browser=*/std::nullopt);
    abas->UpdateTabInSplit(
        aba->GetHandle(),
        tabs::TabInterface::GetFromContents(nova)->GetHandle(),
        TabStripModel::SplitUpdateType::kReplace);
  } else {
    chrome::ReplaceRestoredTab(
        janela, fechada->navigations, fechada->normalized_navigation_index(),
        fechada->extension_app_id, armazenamento, fechada->user_agent_override,
        fechada->extra_data, /*from_session_restore=*/false);
  }
  // A que fechou com outras (janela, grupo, divisão) continua guardada com
  // elas, pro Ctrl+Shift+T trazer tudo junto.
  if (sozinha) {
    servico->RemoveEntryById(id);
  }
}

// --- Estado ------------------------------------------------------------------

// Tudo que a página mostra (a interface Estado do
// new_tab_page_third_party.ts).
base::DictValue Estado(Profile* perfil, const Lugar& lugar) {
  const PrefService* prefs = perfil->GetPrefs();
  // A janela anônima lê as prefs do perfil normal: o que é dele (a cor do
  // espaço, a contagem, as abas fechadas) fica de fora.
  const bool anonima = perfil->IsOffTheRecord();
  const bool continuar =
      !anonima && prefs->GetBoolean(espacos::kInicioContinuarPref);
  const sessions::TabRestoreService* servico =
      continuar ? TabRestoreServiceFactory::GetForProfile(perfil) : nullptr;
  return base::DictValue()
      .Set("hora", prefs->GetBoolean(espacos::kInicioHoraPref))
      .Set("data", prefs->GetBoolean(espacos::kInicioDataPref))
      .Set("continuar", continuar)
      .Set("contagem", prefs->GetBoolean(espacos::kInicioContagemPref))
      .Set("atalhos", static_cast<int>(LerAtalhos(prefs)))
      .Set("cor", anonima ? std::string() : CorDoEspaco(perfil, lugar.espaco))
      .Set("fechadas",
           servico ? Fechadas(perfil, *servico, lugar) : base::ListValue())
      .Set("carregando", servico && !servico->IsLoaded())
      .Set("barrados", anonima ? 0.0
                               : static_cast<double>(
                                     prefs->GetInt64(espacos::kBarradosPref)));
}

class Mensagens : public content::WebUIMessageHandler,
                  public sessions::TabRestoreServiceObserver {
 public:
  explicit Mensagens(Profile* perfil) : perfil_(perfil) {}
  ~Mensagens() override = default;

  // content::WebUIMessageHandler:
  void RegisterMessages() override {
    web_ui()->RegisterMessageCallback(
        "navegadorInicioPronto",
        base::BindRepeating(&Mensagens::Pronto, base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "navegadorInicioDefinir",
        base::BindRepeating(&Mensagens::Definir, base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "navegadorInicioReabrir",
        base::BindRepeating(&Mensagens::ReabrirFechada,
                            base::Unretained(this)));
  }

  void OnJavascriptAllowed() override {
    registrar_.Init(perfil_->GetPrefs());
    // A lista dos espaços: trocar a cor deste muda a luz na hora. Os grupos:
    // a aba pode entrar no espaço depois de a página abrir.
    for (const char* pref :
         {espacos::kInicioHoraPref, espacos::kInicioDataPref,
          espacos::kInicioContinuarPref, espacos::kInicioContagemPref,
          espacos::kBarradosPref, espacos::kListaPref, espacos::kGruposPref,
          ntp_prefs::kNtpShortcutsVisible, ntp_prefs::kNtpCustomLinksVisible}) {
      registrar_.Add(pref, base::BindRepeating(&Mensagens::Avisar,
                                               base::Unretained(this)));
    }
    if (tabs::TabInterface* aba = tabs::TabInterface::MaybeGetFromContents(
            web_ui()->GetWebContents())) {
      mudou_de_grupo_ = aba->RegisterGroupChanged(
          base::IgnoreArgs<tabs::TabInterface*,
                           std::optional<tab_groups::TabGroupId>>(
              base::BindRepeating(&Mensagens::Avisar, base::Unretained(this))));
    }
    if (sessions::TabRestoreService* servico =
            TabRestoreServiceFactory::GetForProfile(perfil_)) {
      fechadas_.Observe(servico);
    }
  }

  void OnJavascriptDisallowed() override {
    registrar_.Reset();
    mudou_de_grupo_ = base::CallbackListSubscription();
    fechadas_.Reset();
  }

  // sessions::TabRestoreServiceObserver:
  void TabRestoreServiceChanged(sessions::TabRestoreService* servico) override {
    if (perfil_->GetPrefs()->GetBoolean(espacos::kInicioContinuarPref)) {
      Avisar();
    }
  }
  void TabRestoreServiceLoaded(sessions::TabRestoreService* servico) override {
    TabRestoreServiceChanged(servico);
  }
  void TabRestoreServiceDestroyed(
      sessions::TabRestoreService* servico) override {
    fechadas_.Reset();
  }

 private:
  void Pronto(const base::ListValue& args) {
    AllowJavascript();
    Avisar();
  }

  void Definir(const base::ListValue& args) {
    AllowJavascript();
    if (args.size() != 2 || !args[0].is_string()) {
      return;
    }
    PrefService* prefs = perfil_->GetPrefs();
    const std::string& chave = args[0].GetString();
    if (args[1].is_bool()) {
      static constexpr std::pair<std::string_view, const char*> kChaves[] = {
          {"hora", espacos::kInicioHoraPref},
          {"data", espacos::kInicioDataPref},
          {"continuar", espacos::kInicioContinuarPref},
          {"contagem", espacos::kInicioContagemPref},
      };
      for (const auto& [nome, pref] : kChaves) {
        if (chave == nome) {
          prefs->SetBoolean(pref, args[1].GetBool());
        }
      }
    } else if (chave == "atalhos" && args[1].is_int() &&
               args[1].GetInt() >= 0 &&
               args[1].GetInt() <= static_cast<int>(Atalhos::kNenhum)) {
      DefinirAtalhos(prefs, static_cast<Atalhos>(args[1].GetInt()));
    }
  }

  void ReabrirFechada(const base::ListValue& args) {
    AllowJavascript();
    if (args.size() != 1 || !args[0].is_int()) {
      return;
    }
    // Depois desta mensagem: a página que a mandou fecha no meio da troca.
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&Reabrir, web_ui()->GetWebContents()->GetWeakPtr(),
                       SessionID::FromSerializedValue(args[0].GetInt())));
    // Se a aba já tinha saído da lista, a página volta a aceitar cliques.
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&Mensagens::AvisarSePuder, fracos_.GetWeakPtr()));
  }

  void AvisarSePuder() {
    if (IsJavascriptAllowed()) {
      Avisar();
    }
  }

  void Avisar() {
    // As abas fechadas na sessão anterior só são lidas do disco quando alguém
    // pede (e uma vez só); chegam pelo TabRestoreServiceLoaded.
    if (fechadas_.IsObserving() &&
        perfil_->GetPrefs()->GetBoolean(espacos::kInicioContinuarPref)) {
      fechadas_.GetSource()->LoadTabsFromLastSession();
    }
    FireWebUIListener(
        "navegador-inicio",
        Estado(perfil_, LugarDaPagina(perfil_, web_ui()->GetWebContents())));
  }

  const raw_ptr<Profile> perfil_;
  PrefChangeRegistrar registrar_;
  base::CallbackListSubscription mudou_de_grupo_;
  base::ScopedObservation<sessions::TabRestoreService,
                          sessions::TabRestoreServiceObserver>
      fechadas_{this};
  base::WeakPtrFactory<Mensagens> fracos_{this};
};

}  // namespace

void PrepararFonte(content::WebUIDataSource* fonte, Profile* perfil) {
  // A nova aba do Chromium pra outros buscadores deixava a edição de atalhos
  // sem texto (só mostrava os mais visitados); aqui ela edita "meus atalhos".
  static constexpr webui::LocalizedString kTextos[] = {
      {"addLinkTitle", IDS_NTP_CUSTOM_LINKS_ADD_SHORTCUT_TITLE},
      {"editLinkTitle", IDS_NTP_CUSTOM_LINKS_EDIT_SHORTCUT},
      {"invalidUrl", IDS_NTP_CUSTOM_LINKS_INVALID_URL},
      {"linkAddedMsg", IDS_NTP_CONFIRM_MSG_SHORTCUT_ADDED},
      {"linkCancel", IDS_NTP_CUSTOM_LINKS_CANCEL},
      {"linkCantCreate", IDS_NTP_CUSTOM_LINKS_CANT_CREATE},
      {"linkCantEdit", IDS_NTP_CUSTOM_LINKS_CANT_EDIT},
      {"linkDone", IDS_NTP_CUSTOM_LINKS_DONE},
      {"linkEditedMsg", IDS_NTP_CONFIRM_MSG_SHORTCUT_EDITED},
      {"shortcutMoreActions", IDS_NTP_CUSTOM_LINKS_MORE_ACTIONS},
      {"nameField", IDS_NTP_CUSTOM_LINKS_NAME},
      {"restoreDefaultLinks", IDS_NTP_CONFIRM_MSG_RESTORE_DEFAULTS},
      {"shortcutAlreadyExists", IDS_NTP_CUSTOM_LINKS_ALREADY_EXISTS},
      {"urlField", IDS_NTP_CUSTOM_LINKS_URL},
  };
  fonte->AddLocalizedStrings(kTextos);

  // A primeira pintura já sai com tudo no lugar, sem esperar a mensagem.
  fonte->AddLocalizedStrings(base::DictValue().Set(
      "navegadorInicio", Estado(perfil, LugarDaJanelaEmUso(perfil))));
}

std::unique_ptr<content::WebUIMessageHandler> CriarMensagens(Profile* perfil) {
  return std::make_unique<Mensagens>(perfil);
}

}  // namespace navegador::inicio
