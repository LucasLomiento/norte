// Estilos por site (fase 1): um CSS próprio e o modo escuro automático do
// Blink, cada um só no site escolhido. Clique direito na página → "Estilo
// deste site…" (o editor fica nas Configurações, configuracoes.h). O CSS
// entra no começo de cada página do site, como folha do autor depois das do
// site (style_sheet_collection.cc; bloqueador.cc manda junto com as regras do bloqueador); o modo
// escuro vai pelas preferências da página
// (ChromeContentBrowserClient::OverrideWebPreferences).
//
// Compilado dentro de //chrome/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_ESTILOS_H_
#define NAVEGADOR_BROWSER_UI_ESTILOS_H_

#include <string>
#include <string_view>
#include <vector>

#include "base/memory/weak_ptr.h"

class GURL;
class Profile;

namespace content {
class WebContents;
}  // namespace content

namespace navegador::estilos {

// A chave do site: o host, sem "www." (vazio fora de http/https).
std::string Chave(const GURL& url);

// O CSS que a pessoa escreveu pro site de `url` (vazio se nenhum).
std::string CssDoSite(Profile* perfil, const GURL& url);

// O modo escuro do Blink está ligado no site de `url`?
bool EscuroNoSite(Profile* perfil, const GURL& url);

// O seletor pode virar uma regra na folha da página? Um só, sem nada que
// feche a regra ou a folha, e nunca a página inteira. Quem os escreve é o
// apagador, mas a lista também vem de um arquivo importado.
bool SeletorValido(std::string_view seletor);

// Os seletores que a pessoa apagou no site de `url` (apagador.h), na ordem;
// os que não são válidos ficam de fora.
std::vector<std::string> Apagados(Profile* perfil, const GURL& url);
// Troca a lista de apagados do site `chave` (vazia: tira o site da pref), sem
// os repetidos e os inválidos.
void DefinirApagados(Profile* perfil,
                     const std::string& chave,
                     const std::vector<std::string>& seletores);

// As regras dos apagados do site de `url`. Entram com origem de usuário: o
// !important delas ganha de qualquer um da página.
std::string CssDosApagados(Profile* perfil, const GURL& url);

// Junto da cortina apagada (aviso, assinatura) vai a trava de rolagem que ela
// pôs na página. Na lista dos apagados é um destes, em vez de um seletor; no
// segundo caso, o site prendeu a página com `position: fixed` no body.
inline constexpr std::string_view kSoltarRolagem = "!rolagem";
inline constexpr std::string_view kSoltarRolagemFixa = "!rolagem-fixa";

// As páginas que o Voltar e o Avançar desta aba guardam inteiras têm as regras
// de quando carregaram: depois de mudar uma regra, elas carregam de novo.
void EsquecerPaginasGuardadas(base::WeakPtr<content::WebContents> aba);

// Grava o estilo do site `chave` (CSS vazio e sem modo escuro: apaga).
void Definir(Profile* perfil,
             const std::string& chave,
             const std::string& css,
             bool escuro);

}  // namespace navegador::estilos

#endif  // NAVEGADOR_BROWSER_UI_ESTILOS_H_
