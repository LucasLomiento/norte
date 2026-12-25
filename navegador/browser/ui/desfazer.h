// Aviso com "Desfazer": uma pílula no pé da página ("7 abas fechadas ·
// Desfazer") por uns segundos, depois de uma ação que mexe em várias coisas
// de uma vez. Sem ação pra desfazer, só o texto.
//
// Compilado dentro de //navegador/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_DESFAZER_H_
#define NAVEGADOR_BROWSER_UI_DESFAZER_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/functional/callback_helpers.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"

class BrowserWindowInterface;
class TabStripModel;

namespace navegador::desfazer {

// `ao_desfazer` nulo: só o texto, sem o botão. Um aviso novo toma o lugar do
// anterior na mesma janela; quando o aviso sai sem o clique, a ação é solta.
void Avisar(BrowserWindowInterface* browser,
            const std::u16string& texto,
            base::OnceClosure ao_desfazer = base::OnceClosure());

// Há um "Desfazer" à vista nesta janela? Um aviso só de texto não deve tomar o
// lugar dele.
bool TemAcao(BrowserWindowInterface* browser);

// Tira o aviso da janela, se houver.
void Dispensar(BrowserWindowInterface* browser);

// Fecha várias abas de um espaço de uma vez e avisa quantas fecharam, com o
// "Desfazer" que traz todas de volta: no mesmo lugar, na mesma divisão, com o
// histórico, o container e o nome. Guarda as abas por conta própria porque o
// Ctrl+Shift+T do Chromium só lembra das 25 últimas.
//
// A aba que confere algo antes de sair (beforeunload) fecha depois, ou nem
// fecha se a pessoa desistir: a conta é das que fecharam de verdade.
class Fechamento : public TabStripModelObserver {
 public:
  // `grupo`: o do espaço nesta janela. Só em janela com espaços (nunca na
  // anônima).
  Fechamento(BrowserWindowInterface* browser,
             const tab_groups::TabGroupId& grupo);
  Fechamento(const Fechamento&) = delete;
  Fechamento& operator=(const Fechamento&) = delete;
  ~Fechamento() override;

  // As posições na janela, em ordem crescente. Uma vez só por objeto.
  void Fechar(const std::vector<int>& indices);

  // TabStripModelObserver:
  void OnTabStripModelChanged(
      TabStripModel* tab_strip_model,
      const TabStripModelChange& change,
      const TabStripSelectionChange& selection) override;

 private:
  struct Divisao;
  class Aba;

  std::unique_ptr<Aba> Guardar(int index);
  void AvisarDepois();
  void Avisar();
  // `soltar` acaba junto com o aviso, com ou sem o clique.
  void Desfazer(base::ScopedClosureRunner soltar);
  // O aviso número `aviso` saiu: as abas guardadas pra ele não servem mais.
  void Soltar(int aviso);
  std::optional<tab_groups::TabGroupId> GrupoDoEspaco() const;

  const raw_ptr<BrowserWindowInterface> browser_;
  const raw_ptr<TabStripModel> model_;
  const tab_groups::TabGroupId grupo_;
  const std::string espaco_;
  std::optional<tab_groups::TabGroupVisualData> visual_;
  std::vector<std::unique_ptr<Aba>> abas_;
  std::vector<Divisao> divisoes_;
  bool fechando_ = false;
  int aviso_ = 0;
  base::OneShotTimer espera_;
  base::WeakPtrFactory<Fechamento> weak_factory_{this};
};

}  // namespace navegador::desfazer

#endif  // NAVEGADOR_BROWSER_UI_DESFAZER_H_
