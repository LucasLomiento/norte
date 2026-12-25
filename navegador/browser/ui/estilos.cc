#include "navegador/browser/ui/estilos.h"

#include <algorithm>
#include <utility>

#include "base/strings/string_util.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "content/public/browser/back_forward_cache.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "navegador/browser/containers/espacos_dados.h"
#include "url/gurl.h"

namespace navegador::estilos {

namespace {

// As do perfil normal: a anônima lê as mesmas (e não grava nada).
PrefService* Prefs(Profile* perfil) {
  return perfil->GetOriginalProfile()->GetPrefs();
}

constexpr size_t kTamanhoDoSeletor = 512;
// Passando disto, saem os mais antigos: cada um é uma regra em toda página do
// site.
constexpr size_t kApagadosPorSite = 200;

// O último pedaço do seletor (o elemento que ele pega) é a página inteira?
bool PegaAPagina(std::string_view alvo) {
  const std::string_view elemento = alvo.substr(0, alvo.find_first_of("#.[:"));
  return alvo == "*" || alvo.starts_with(":root") ||
         base::EqualsCaseInsensitiveASCII(elemento, "html") ||
         base::EqualsCaseInsensitiveASCII(elemento, "body");
}

}  // namespace

bool SeletorValido(std::string_view seletor) {
  if (seletor == kSoltarRolagem || seletor == kSoltarRolagemFixa) {
    return true;
  }
  if (seletor.empty() || seletor.size() > kTamanhoDoSeletor ||
      seletor.front() == '@' || !base::IsStringUTF8(seletor) ||
      seletor.find("/*") != std::string_view::npos ||
      std::ranges::any_of(seletor, [](char c) {
        return base::IsAsciiControl(c) || c == '{' || c == '}' || c == '<';
      })) {
    return false;
  }
  // Os parênteses, colchetes e aspas abertos, do lado de fora pra dentro: um
  // que sobrasse engolia as regras seguintes.
  std::string abertos;
  size_t alvo = 0;
  bool escapado = false;
  for (size_t i = 0; i < seletor.size(); ++i) {
    const char c = seletor[i];
    if (escapado) {
      escapado = false;
    } else if (c == '\\') {
      escapado = true;
    } else if (!abertos.empty() &&
               (abertos.back() == '"' || abertos.back() == '\'')) {
      if (c == abertos.back()) {
        abertos.pop_back();
      }
    } else if (c == '"' || c == '\'') {
      abertos.push_back(c);
    } else if (c == '(' || c == '[') {
      abertos.push_back(c == '(' ? ')' : ']');
    } else if (c == ')' || c == ']') {
      if (abertos.empty() || abertos.back() != c) {
        return false;
      }
      abertos.pop_back();
    } else if (abertos.empty()) {
      if (c == ',' || c == ';') {
        return false;
      }
      if (c == ' ' || c == '>' || c == '+' || c == '~') {
        alvo = i + 1;
      }
    }
  }
  return !escapado && abertos.empty() && alvo < seletor.size() &&
         !PegaAPagina(seletor.substr(alvo));
}

std::string Chave(const GURL& url) {
  if (!url.SchemeIsHTTPOrHTTPS() || !url.has_host()) {
    return std::string();
  }
  std::string host = base::ToLowerASCII(url.host());
  if (host.starts_with("www.")) {
    host.erase(0, 4);
  }
  return host;
}

std::string CssDoSite(Profile* perfil, const GURL& url) {
  const std::string chave = Chave(url);
  if (chave.empty()) {
    return std::string();
  }
  const std::string* css =
      Prefs(perfil)->GetDict(espacos::kEstilosCssPref).FindString(chave);
  return css ? *css : std::string();
}

std::vector<std::string> Apagados(Profile* perfil, const GURL& url) {
  std::vector<std::string> seletores;
  const std::string chave = Chave(url);
  const base::ListValue* lista =
      chave.empty()
          ? nullptr
          : Prefs(perfil)->GetDict(espacos::kApagadosPref).FindList(chave);
  if (lista) {
    for (const base::Value& valor : *lista) {
      if (valor.is_string() && SeletorValido(valor.GetString())) {
        seletores.push_back(valor.GetString());
      }
    }
  }
  return seletores;
}

void DefinirApagados(Profile* perfil,
                     const std::string& chave,
                     const std::vector<std::string>& seletores) {
  if (chave.empty()) {
    return;
  }
  base::ListValue lista;
  for (const std::string& seletor : seletores) {
    if (SeletorValido(seletor) && !lista.contains(seletor)) {
      lista.Append(seletor);
    }
  }
  while (lista.size() > kApagadosPorSite) {
    lista.erase(lista.begin());
  }
  ScopedDictPrefUpdate apagados(Prefs(perfil), espacos::kApagadosPref);
  if (lista.empty()) {
    apagados->Remove(chave);
  } else {
    apagados->Set(chave, std::move(lista));
  }
}

std::string CssDosApagados(Profile* perfil, const GURL& url) {
  // Uma regra por seletor: um inválido não derruba os outros.
  std::string css;
  for (const std::string& seletor : Apagados(perfil, url)) {
    if (seletor == kSoltarRolagem || seletor == kSoltarRolagemFixa) {
      // Só o eixo que a pessoa rola: o `overflow-x: hidden` do site segue
      // cortando o que passa da largura.
      css += "html,body{overflow-y:visible !important}\n";
      if (seletor == kSoltarRolagemFixa) {
        css += "body{position:static !important}\n";
      }
      continue;
    }
    // O `html` prende a regra ao documento: a folha de usuário vale também
    // dentro dos componentes (shadow DOM), que a escolha não enxerga.
    css += "html " + seletor + "{display:none !important}\n";
  }
  return css;
}

void EsquecerPaginasGuardadas(base::WeakPtr<content::WebContents> aba) {
  if (aba) {
    aba->GetController().GetBackForwardCache().Flush();
  }
}

bool EscuroNoSite(Profile* perfil, const GURL& url) {
  const std::string chave = Chave(url);
  return !chave.empty() && Prefs(perfil)
                               ->GetDict(espacos::kEstilosEscuroPref)
                               .FindBool(chave)
                               .value_or(false);
}

void Definir(Profile* perfil,
             const std::string& chave,
             const std::string& css,
             bool escuro) {
  if (chave.empty()) {
    return;
  }
  {
    ScopedDictPrefUpdate estilos(Prefs(perfil), espacos::kEstilosCssPref);
    if (base::TrimWhitespaceASCII(css, base::TRIM_ALL).empty()) {
      estilos->Remove(chave);
    } else {
      estilos->Set(chave, css);
    }
  }
  ScopedDictPrefUpdate escuros(Prefs(perfil), espacos::kEstilosEscuroPref);
  if (escuro) {
    escuros->Set(chave, true);
  } else {
    escuros->Remove(chave);
  }
}

}  // namespace navegador::estilos
