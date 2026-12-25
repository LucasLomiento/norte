#include "navegador/browser/ui/comandos.h"

#include <array>
#include <optional>
#include <string_view>

#include "base/containers/fixed_flat_map.h"
#include "base/containers/fixed_flat_set.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/toasts/api/toast_id.h"
#include "chrome/browser/ui/toasts/toast_controller.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/common/webui_url_constants.h"
#include "components/tabs/public/tab_interface.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/web_contents.h"
#include "navegador/browser/containers/containers.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "navegador/browser/ui/atalhos.h"
#include "navegador/browser/ui/containers/espaco.h"
#include "navegador/browser/ui/espacos.h"
#include "navegador/icones/menu/vector_icons.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/clipboard/scoped_clipboard_writer.h"
#include "url/gurl.h"

namespace navegador::comandos {

namespace {

// Os do Chromium, com o id "nativo:<IDC>".
constexpr std::string_view kNativo = "nativo:";

struct DoChromium {
  int comando;
  std::u16string_view titulo;
  // Palavras a mais que acham o comando.
  std::u16string_view palavras;
};

constexpr auto kNativos = std::to_array<DoChromium>({
    {IDC_NEW_TAB, u"Nova aba", u"guia tab"},
    {IDC_RESTORE_TAB, u"Reabrir a aba fechada", u"guia recuperar restaurar"},
    {IDC_NEW_WINDOW, u"Nova janela", u""},
    {IDC_NEW_INCOGNITO_WINDOW, u"Nova janela anônima", u"privada incognito"},
    {IDC_SHOW_HISTORY, u"Abrir o histórico", u"visitados history"},
    {IDC_SHOW_DOWNLOADS, u"Abrir os downloads", u"baixados arquivos"},
    {IDC_MANAGE_EXTENSIONS, u"Gerenciar as extensões", u"plugins addons"},
    {IDC_SHOW_BOOKMARK_MANAGER, u"Gerenciar a barra de favoritos",
     u"marcadores bookmarks"},
    {IDC_FIND, u"Procurar na página", u"localizar buscar texto find"},
    {IDC_PRINT, u"Imprimir a página", u"pdf print"},
    {IDC_FULLSCREEN, u"Tela cheia", u"fullscreen"},
    {IDC_CLEAR_BROWSING_DATA, u"Limpar os dados de navegação",
     u"apagar cookies cache historico"},
    {IDC_DEV_TOOLS, u"Ferramentas do desenvolvedor",
     u"devtools inspecionar console"},
});

// O IDC de "nativo:<IDC>".
std::optional<int> ComandoNativo(std::string_view id) {
  int comando = 0;
  if (id.starts_with(kNativo) &&
      base::StringToInt(id.substr(kNativo.size()), &comando)) {
    return comando;
  }
  return std::nullopt;
}

// Precisam de um espaço (ou dos fixados dele): na janela anônima não fazem
// nada.
bool SoComEspaco(std::string_view acao) {
  static constexpr auto kAcoes = base::MakeFixedFlatSet<std::string_view>({
      "favoritar",
      "fechar_espaco",
      "fechar_repetidas",
      "fixar_no_espaco",
      "renomear_aba",
  });
  return espacos::AcaoDeEspaco(acao) || kAcoes.contains(acao);
}

// Palavras a mais que acham o comando ("> sidebar", "> split").
std::u16string Palavras(std::string_view acao) {
  if (acao == "alternar_lateral") {
    return u"abas sidebar barra lateral";
  }
  if (acao == "alternar_barra") {
    return u"url endereco toolbar";
  }
  if (acao == "modo_foco") {
    return u"zen compacto tela";
  }
  if (acao == "dividir_lado" || acao == "dividir_cima" ||
      acao == "dividir_grade" || acao == "desfazer_divisao" ||
      acao == "trocar_lados") {
    return u"split divisao";
  }
  if (acao == "copiar_endereco") {
    return u"link url limpo";
  }
  if (acao == "fixar_no_espaco" || acao == "favoritar") {
    return u"pin";
  }
  if (acao == "proximo_espaco" || acao == "espaco_anterior" ||
      acao == "novo_espaco" || acao == "fechar_espaco") {
    return u"workspace";
  }
  if (acao == "memoria") {
    return u"historico buscar procurar lembrar lido texto pagina";
  }
  if (acao == "configuracoes") {
    return u"opcoes preferencias settings";
  }
  return std::u16string();
}

// A janela ativa do perfil (a da barra em que o comando foi escolhido).
BrowserWindowInterface* Janela(Profile* perfil) {
  BrowserWindowInterface* achada = nullptr;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* janela) {
        if (janela->GetProfile() == perfil) {
          achada = janela;
        }
        return !achada;
      });
  return achada;
}

std::vector<NavegadorComando> Montar(Profile* perfil,
                                     BrowserWindowInterface* janela) {
  std::vector<NavegadorComando> lista;
  const bool anonima = perfil->IsOffTheRecord();
  const tabs::TabInterface* ativa =
      janela ? janela->GetTabStripModel()->GetActiveTab() : nullptr;
  const bool dividida = ativa && ativa->GetSplit().has_value();
  for (const espacos::Atalho& atalho : espacos::Atalhos()) {
    // "espaco_1" a "espaco_9" viram um comando por espaço, pelo nome (o
    // "espaco_anterior" fica).
    const bool espaco_numerado = atalho.acao.size() == 8 &&
                                 atalho.acao.starts_with("espaco_") &&
                                 base::IsAsciiDigit(atalho.acao.back());
    if (espaco_numerado || (anonima && SoComEspaco(atalho.acao))) {
      continue;
    }
    // Sem a tela dividida, não há o que desfazer nem trocar.
    if (!dividida && (atalho.acao == "desfazer_divisao" ||
                      atalho.acao == "trocar_lados")) {
      continue;
    }
    lista.push_back({atalho.acao, atalho.descricao, Palavras(atalho.acao)});
  }
  if (!anonima) {
    lista.push_back(
        {"fechar_repetidas", u"Fechar as abas repetidas", u"duplicadas"});
  }
  lista.push_back(
      {"copiar_enderecos", u"Copiar os endereços das abas", u"links url"});
  for (const DoChromium& nativo : kNativos) {
    if (janela && chrome::IsCommandEnabled(janela, nativo.comando)) {
      lista.push_back(
          {Nativo(nativo.comando), std::u16string(nativo.titulo),
           std::u16string(nativo.palavras)});
    }
  }
  if (anonima) {
    return lista;
  }
  lista.push_back({"descarregar_outros", u"Descarregar os outros espaços",
                   u"memoria workspace"});
  Profile* original = perfil->GetOriginalProfile();
  // Os da janela em que o comando roda: o temporário (o do Claude) só na
  // janela dele.
  const std::optional<std::string> atual =
      janela ? containers::EspacoFocado(janela) : std::nullopt;
  for (const espacos::Espaco& espaco :
       espacos::DaJanela(original, espacos::GruposDaJanela(janela))) {
    // Ir pra onde já se está não faz nada.
    if (espaco.id == atual) {
      continue;
    }
    lista.push_back({"espaco:" + espaco.id,
                     u"Ir para o espaço " + base::UTF8ToUTF16(espaco.nome),
                     u"workspace"});
  }
  for (const containers::Container& container :
       containers::GetAll(original)) {
    if (container.temporario) {
      continue;
    }
    lista.push_back({"container:" + container.id,
                     u"Nova aba no container " +
                         base::UTF8ToUTF16(container.name),
                     u"container"});
  }
  lista.push_back({"temporario", u"Nova aba num container temporário",
                   u"container"});
  return lista;
}

}  // namespace

std::vector<NavegadorComando> Lista(Profile* perfil) {
  return Montar(perfil, Janela(perfil));
}

std::vector<NavegadorComando> Lista(BrowserWindowInterface* janela) {
  return Montar(janela->GetProfile(), janela);
}

void Executar(Profile* perfil, const std::string& id) {
  BrowserWindowInterface* janela = Janela(perfil);
  // Veio de uma sugestão da barra de endereço, que já terminou: o painel
  // devolve o foco pra página, e não pro meio do endereço.
  if (janela && (id == "paleta" || id.starts_with("memoria"))) {
    content::WebContents* ativa =
        janela->GetTabStripModel()->GetActiveWebContents();
    if (ativa && ativa->GetVisibleURL() != GURL(chrome::kChromeUINewTabURL)) {
      ativa->Focus();
    }
  }
  Executar(janela, id);
}

void Executar(BrowserWindowInterface* janela, const std::string& id) {
  if (id.starts_with("copiar:")) {
    {
      ui::ScopedClipboardWriter escrever(ui::ClipboardBuffer::kCopyPaste);
      escrever.WriteText(base::UTF8ToUTF16(id.substr(7)));
    }
    if (ToastController* avisos =
            janela ? ToastController::From(janela) : nullptr) {
      avisos->MaybeShowToast(ToastParams(ToastId::kCopiedToClipboard));
    }
    return;
  }
  if (!janela) {
    return;
  }
  if (std::optional<int> nativo = ComandoNativo(id)) {
    chrome::ExecuteCommand(janela, *nativo);
    return;
  }
  espacos::ExecutarAcao(janela, id);
}

std::string Nativo(int comando) {
  return std::string(kNativo) + base::NumberToString(comando);
}

const gfx::VectorIcon& Icone(std::string_view id) {
  if (std::optional<int> nativo = ComandoNativo(id)) {
    switch (*nativo) {
      case IDC_NEW_TAB:
        return kAddIcon;
      case IDC_RESTORE_TAB:
        return icones_menu::kUndo2Icon;
      case IDC_NEW_WINDOW:
        return icones_menu::kAppWindowIcon;
      case IDC_NEW_INCOGNITO_WINDOW:
        return icones_menu::kHatGlassesIcon;
      case IDC_SHOW_HISTORY:
        return vector_icons::kHistoryIcon;
      case IDC_SHOW_DOWNLOADS:
        return icones_menu::kDownloadIcon;
      case IDC_MANAGE_EXTENSIONS:
        return vector_icons::kChromeExtensionIcon;
      case IDC_SHOW_BOOKMARK_MANAGER:
        return kStarIcon;
      case IDC_FIND:
        return icones_menu::kSearchIcon;
      case IDC_PRINT:
        return icones_menu::kPrinterIcon;
      case IDC_FULLSCREEN:
        return kFullscreenIcon;
      case IDC_CLEAR_BROWSING_DATA:
        return icones_menu::kTrashIcon;
      default:
        return icones_menu::kCodeIcon;
    }
  }
  static constexpr auto kIcones =
      base::MakeFixedFlatMap<std::string_view, const gfx::VectorIcon*>({
          {"alternar_barra", &kSplitSceneUpIcon},
          {"alternar_lateral", &kSplitSceneLeftIcon},
          {"apagar_do_site", &icones_menu::kSquareMousePointerIcon},
          {"configuracoes", &vector_icons::kSettingsIcon},
          {"copiar_endereco", &icones_menu::kLinkIcon},
          {"copiar_enderecos", &icones_menu::kLinkIcon},
          {"descarregar_outros", &icones_menu::kMinimize2Icon},
          {"desfazer_divisao", &icones_menu::kAppWindowIcon},
          {"dividir_cima", &icones_menu::kRows3Icon},
          {"dividir_grade", &kGridViewIcon},
          {"dividir_lado", &icones_menu::kColumns2Icon},
          {"espaco_anterior", &icones_menu::kArrowLeftIcon},
          {"favoritar", &kStarIcon},
          {"fechar_espaco", &vector_icons::kCloseIcon},
          {"fechar_repetidas", &vector_icons::kCloseIcon},
          {"fixar_no_espaco", &kKeepIcon},
          {"memoria", &icones_menu::kBookTextIcon},
          {"modo_foco", &kFullscreenIcon},
          {"novo_espaco", &kAddIcon},
          {"proximo_espaco", &icones_menu::kArrowRightIcon},
          {"renomear_aba", &icones_menu::kTextCursorIcon},
          {"temporario", &icones_menu::kTimerIcon},
          {"trocar_lados", &icones_menu::kRepeatIcon},
      });
  if (const auto it = kIcones.find(id); it != kIcones.end()) {
    return *it->second;
  }
  return id == "containers" || id.starts_with("container:")
             ? icones_menu::kBriefcaseIcon
             : icones_menu::kLayoutDashboardIcon;
}

std::u16string Teclas(BrowserWindowInterface* janela, std::string_view id) {
  std::string atalho;
  if (std::optional<int> nativo = ComandoNativo(id)) {
    ui::Accelerator tecla;
    if (const BrowserView* view = BrowserView::GetBrowserViewForBrowser(janela);
        view && view->GetAcceleratorForCommandId(*nativo, &tecla)) {
      atalho = atalhos::Escrever(tecla);
    }
  } else {
    atalho =
        espacos::AtalhoDe(janela->GetProfile()->GetOriginalProfile(), id);
  }
  return atalho.empty() ? std::u16string() : atalhos::Mostrar(atalho);
}

}  // namespace navegador::comandos
