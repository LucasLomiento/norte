#include "navegador/browser/ui/recentes.h"

#include <algorithm>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/bind.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_restore.h"
#include "chrome/browser/sessions/tab_restore_service_factory.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/sessions/core/session_id.h"
#include "components/sessions/core/session_types.h"
#include "components/sessions/core/tab_restore_service.h"
#include "components/sessions/core/tab_restore_service_observer.h"
#include "components/sessions/core/tab_restore_types.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/web_contents.h"
#include "navegador/browser/containers/containers.h"
#include "url/gurl.h"

namespace navegador::recentes {
namespace {

namespace tab_restore = sessions::tab_restore;

// Container e endereço: a mesma página em dois containers são duas.
using Pagina = std::pair<std::string, GURL>;
// As páginas de cada janela aberta.
using Janelas = std::vector<std::multiset<Pagina>>;

Janelas JanelasAbertas(Profile* perfil) {
  Janelas janelas;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* janela) {
        if (janela->GetProfile() != perfil ||
            janela->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL) {
          return true;
        }
        std::multiset<Pagina> paginas;
        TabStripModel* abas = janela->GetTabStripModel();
        for (int i = 0; i < abas->count(); ++i) {
          content::WebContents* aba = abas->GetWebContentsAt(i);
          content::NavigationEntry* pagina =
              aba->GetController().GetLastCommittedEntry();
          if (pagina) {
            paginas.emplace(containers::IdForWebContents(aba).value_or(""),
                            pagina->GetVirtualURL());
          }
        }
        janelas.push_back(std::move(paginas));
        return true;
      });
  return janelas;
}

// A entrada é a cópia da janela `aberta`: as mesmas páginas ou, sem `igual`,
// todas as dela estão nela. (A janela de uma aba só fica guardada como aba.)
bool Voltou(const tab_restore::Entry& entrada,
            const std::multiset<Pagina>& aberta,
            bool igual) {
  std::multiset<Pagina> paginas;
  const auto juntar = [&paginas](const tab_restore::Tab& aba) {
    if (!aba.navigations.empty()) {
      const auto container =
          aba.extra_data.find(containers::kSessionExtraDataKey);
      paginas.emplace(
          container == aba.extra_data.end() ? "" : container->second,
          aba.navigations[aba.normalized_navigation_index()].virtual_url());
    }
  };
  const bool so_uma = entrada.type == tab_restore::Type::TAB;
  if (so_uma) {
    juntar(static_cast<const tab_restore::Tab&>(entrada));
  } else if (entrada.type == tab_restore::Type::WINDOW) {
    const auto& janela = static_cast<const tab_restore::Window&>(entrada);
    if (janela.window_type != sessions::SessionWindow::TYPE_NORMAL ||
        !janela.app_name.empty()) {
      return false;
    }
    for (const auto& aba : janela.tabs) {
      juntar(*aba);
    }
  }
  if (paginas.empty()) {
    return false;
  }
  return igual ? aberta == paginas
               : (!so_uma || aberta.size() == 1) &&
                     std::ranges::includes(aberta, paginas);
}

void TirarAsQueVoltaram(sessions::TabRestoreService* servico,
                        const Janelas& janelas) {
  std::vector<SessionID> copias;
  // Primeiro as iguais (podem ser várias, de saídas antigas). Só a janela que
  // não achou a dela aceita uma com páginas a menos (a do aviso de queda ganha
  // uma): senão sumia uma janela menor que a pessoa fechou.
  std::set<size_t> explicadas;
  for (const bool igual : {true, false}) {
    bool no_comeco = true;
    for (const auto& entrada : servico->entries()) {
      if (std::ranges::contains(copias, entrada->id)) {
        continue;
      }
      size_t qual = 0;
      while (qual < janelas.size() &&
             ((!igual && explicadas.contains(qual)) ||
              !Voltou(*entrada, janelas[qual], igual))) {
        ++qual;
      }
      const bool voltou = qual < janelas.size();
      // As da saída são as últimas que entraram. Uma aba solta igual, mais pra
      // trás, foi a pessoa que fechou.
      if (voltou &&
          (no_comeco || entrada->type == tab_restore::Type::WINDOW)) {
        copias.push_back(entrada->id);
        explicadas.insert(qual);
      }
      no_comeco = no_comeco && voltou;
    }
  }
  for (const SessionID& id : copias) {
    servico->RemoveEntryById(id);
  }
}

// Espera a lista vir do disco. Apaga a si mesma.
class Espera : public sessions::TabRestoreServiceObserver {
 public:
  Espera(sessions::TabRestoreService* servico, Janelas janelas)
      : janelas_(std::move(janelas)) {
    lista_.Observe(servico);
  }

  // sessions::TabRestoreServiceObserver:
  void TabRestoreServiceLoaded(sessions::TabRestoreService* servico) override {
    lista_.Reset();
    TirarAsQueVoltaram(servico, janelas_);
    delete this;
  }
  void TabRestoreServiceDestroyed(
      sessions::TabRestoreService* servico) override {
    delete this;
  }

 private:
  ~Espera() override = default;

  const Janelas janelas_;
  base::ScopedObservation<sessions::TabRestoreService,
                          sessions::TabRestoreServiceObserver>
      lista_{this};
};

void SessaoVoltou(Profile* perfil, int abas) {
  sessions::TabRestoreService* servico =
      TabRestoreServiceFactory::GetForProfile(perfil);
  Janelas janelas = JanelasAbertas(perfil);
  if (!servico || janelas.empty()) {
    return;
  }
  if (servico->IsLoaded()) {
    TirarAsQueVoltaram(servico, janelas);
    return;
  }
  new Espera(servico, std::move(janelas));
  servico->LoadTabsFromLastSession();
}

}  // namespace

void Vigiar() {
  static const base::NoDestructor<base::CallbackListSubscription> sessao(
      SessionRestore::RegisterOnSessionRestoredCallback(
          base::BindRepeating(&SessaoVoltou)));
}

}  // namespace navegador::recentes
