// Comandos do Norte na barra de endereço (">" e o nome da ação, ver
// navegador/browser/omnibox/navegador_provider.h) e na Paleta (paleta.h): a
// lista que elas mostram e quem roda o escolhido. A lista junta as ações dos
// atalhos (menos "ir pro espaço N", que vira um por espaço, pelo nome), os
// containers, algumas do menu do pé da lateral e as do Chromium que se
// procuram pelo nome (histórico, downloads, extensões, imprimir).
//
// Compilado dentro de //chrome/browser/ui:ui; chamado pelo
// ChromeAutocompleteProviderClient.

#ifndef NAVEGADOR_BROWSER_UI_COMANDOS_H_
#define NAVEGADOR_BROWSER_UI_COMANDOS_H_

#include <string>
#include <string_view>
#include <vector>

#include "components/omnibox/browser/autocomplete_provider_client.h"

class BrowserWindowInterface;
class Profile;

namespace gfx {
struct VectorIcon;
}  // namespace gfx

namespace navegador::comandos {

// Os que servem na janela ativa do perfil (a da barra) ou numa janela.
std::vector<NavegadorComando> Lista(Profile* perfil);
std::vector<NavegadorComando> Lista(BrowserWindowInterface* janela);

// Roda na janela ativa do perfil ou na janela dada. "copiar:<texto>" copia
// (a conta da calculadora).
void Executar(Profile* perfil, const std::string& id);
void Executar(BrowserWindowInterface* janela, const std::string& id);

// O id na lista de um comando do Chromium (IDC_*).
std::string Nativo(int comando);

const gfx::VectorIcon& Icone(std::string_view id);

// O atalho em uso, pra mostrar ("Ctrl+Alt+→"); vazio se não tem.
std::u16string Teclas(BrowserWindowInterface* janela, std::string_view id);

}  // namespace navegador::comandos

#endif  // NAVEGADOR_BROWSER_UI_COMANDOS_H_
