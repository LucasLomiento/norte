#include "navegador/browser/ui/apagador.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/json/json_writer.h"
#include "base/location.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "components/input/native_web_keyboard_event.h"
#include "content/public/browser/page.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/render_widget_host.h"
#include "content/public/browser/render_widget_host_observer.h"
#include "content/public/browser/visibility.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"
#include "navegador/browser/ui/apagador_js.h"
#include "navegador/browser/ui/estilos.h"
#include "third_party/blink/public/common/input/web_input_event.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/color_utils.h"
#include "url/gurl.h"

namespace navegador::apagador {

namespace {

// De quanto em quanto tempo se pergunta à página o que foi apagado: o mundo
// isolado não tem como chamar o navegador, e abrir um canal só pra isto daria
// à página um lugar pra forjar mensagens.
constexpr base::TimeDelta kLeitura = base::Milliseconds(120);

// O modo de apagar numa aba: vive do Comecar() até a pessoa sair, a página
// trocar ou a aba fechar.
class Apagador : public content::WebContentsObserver,
                 public content::WebContentsUserData<Apagador>,
                 public content::RenderWidgetHostObserver {
 public:
  ~Apagador() override { SoltarTeclas(); }

  void Ligar() {
    const ui::ColorProvider& cores = web_contents()->GetColorProvider();
    const auto cor = [&cores](ui::ColorId id) {
      return color_utils::SkColorToRgbaString(cores.GetColor(id));
    };
    const std::string config =
        base::WriteJson(
            base::DictValue()
                .Set("fundo", cor(ui::kColorToastBackground))
                .Set("texto", cor(ui::kColorToastForeground))
                .Set("acento", cor(ui::kColorButtonBackgroundProminent))
                .Set("sobre", cor(ui::kColorButtonForegroundProminent))
                .Set("salvar", Guarda()))
            .value_or("{}");
    web_contents()->Focus();
    PegarTeclas();
    Rodar(base::StrCat({kJsDoApagador, u"(", base::UTF8ToUTF16(config), u")"}));
    leitura_.Start(FROM_HERE, kLeitura,
                   base::BindRepeating(&Apagador::Ler, base::Unretained(this)));
  }

  // content::WebContentsObserver:
  void PrimaryPageChanged(content::Page& page) override { Encerrar(); }
  void PrimaryMainFrameRenderProcessGone(
      base::TerminationStatus status) override {
    Encerrar();
  }
  void OnVisibilityChanged(content::Visibility visibility) override {
    // Numa aba escondida ninguém apaga nada.
    if (visibility == content::Visibility::HIDDEN) {
      leitura_.Stop();
    } else if (!leitura_.IsRunning()) {
      leitura_.Reset();
    }
  }

  // content::RenderWidgetHostObserver:
  void RenderWidgetHostDestroyed(content::RenderWidgetHost* widget) override {
    widget_.Reset();
  }

 private:
  friend class content::WebContentsUserData<Apagador>;
  explicit Apagador(content::WebContents* pagina)
      : content::WebContentsObserver(pagina),
        content::WebContentsUserData<Apagador>(*pagina),
        url_(pagina->GetLastCommittedURL()) {
    teclas_ = base::BindRepeating(&Apagador::AoTeclar, fracos_.GetWeakPtr());
  }

  Profile* Perfil() const {
    return Profile::FromBrowserContext(web_contents()->GetBrowserContext());
  }

  // A janela anônima só tira da página aberta: a lista é a do perfil normal.
  bool Guarda() const { return !Perfil()->IsOffTheRecord(); }

  // --- Teclas ---

  void PegarTeclas() {
    content::RenderWidgetHost* widget =
        web_contents()->GetPrimaryMainFrame()->GetRenderWidgetHost();
    widget->AddKeyPressEventCallback(teclas_);
    widget_.Observe(widget);
  }

  void SoltarTeclas() {
    if (widget_.IsObserving()) {
      widget_.GetSource()->RemoveKeyPressEventCallback(teclas_);
      widget_.Reset();
    }
  }

  // Antes da página, que podia usar as mesmas teclas (ou engolir o Esc).
  // Estática por causa do WeakPtr: um retorno com valor não pode ser
  // cancelado.
  static bool AoTeclar(base::WeakPtr<Apagador> apagador,
                       const input::NativeWebKeyboardEvent& evento) {
    return apagador && apagador->Tecla(evento);
  }

  bool Tecla(const input::NativeWebKeyboardEvent& evento) {
    using blink::WebInputEvent;
    if (evento.GetType() != WebInputEvent::Type::kRawKeyDown) {
      return false;
    }
    const int modificadores =
        evento.GetModifiers() & WebInputEvent::kKeyModifiers;
    const bool repetida = evento.GetModifiers() & WebInputEvent::kIsAutoRepeat;
    std::u16string_view nome;
    switch (evento.windows_key_code) {
      case ui::VKEY_ESCAPE:
        nome = modificadores == 0 ? u"sair" : u"";
        break;
      case ui::VKEY_RETURN:
        // Com o Shift, só o apontado (e não os iguais).
        nome =
            (modificadores & ~WebInputEvent::kShiftKey) == 0 ? u"apagar" : u"";
        break;
      case ui::VKEY_UP:
        nome = modificadores == 0 ? u"alargar" : u"";
        break;
      case ui::VKEY_DOWN:
        nome = modificadores == 0 ? u"estreitar" : u"";
        break;
      case ui::VKEY_Z:
        nome = modificadores == WebInputEvent::kControlKey ? u"desfazer" : u"";
        break;
      default:
        break;
    }
    if (nome.empty()) {
      return false;
    }
    // Segurar as setas vai longe; segurar o Enter apagaria o que aparecesse
    // no lugar.
    if (!repetida || nome == u"alargar" || nome == u"estreitar") {
      Rodar(base::StrCat({u"globalThis.norteApagador?.tecla('", nome, u"')"}));
    }
    return true;
  }

  // --- Página ---

  void Rodar(const std::u16string& js) {
    content::RenderFrameHost* quadro = web_contents()->GetPrimaryMainFrame();
    if (quadro->IsRenderFrameLive()) {
      esperando_ = true;
      quadro->ExecuteJavaScriptInIsolatedWorld(
          js, base::BindOnce(&Apagador::Leu, fracos_.GetWeakPtr()),
          ISOLATED_WORLD_ID_NAVEGADOR);
    }
  }

  void Ler() {
    // Numa página travada, as perguntas só fariam fila.
    if (!esperando_) {
      Rodar(u"globalThis.norteApagador?.ler()");
    }
  }

  void Leu(base::Value resultado) {
    esperando_ = false;
    const base::DictValue* lido = resultado.GetIfDict();
    const base::ListValue* lista = lido ? lido->FindList("seletores") : nullptr;
    if (!lista) {
      Encerrar();
      return;
    }
    std::vector<std::string> seletores;
    for (const base::Value& seletor : *lista) {
      if (seletor.is_string() && estilos::SeletorValido(seletor.GetString())) {
        seletores.push_back(seletor.GetString());
      }
    }
    Guardar(std::move(seletores));
    if (!lido->FindBool("aberto").value_or(false)) {
      Encerrar();
    }
  }

  // Troca na lista do site só o que é desta vez: o que já estava apagado, e o
  // que outra aba do mesmo site apagar enquanto isto, fica.
  void Guardar(std::vector<std::string> seletores) {
    if (seletores == desta_vez_) {
      return;
    }
    if (Guarda()) {
      std::vector<std::string> todos = estilos::Apagados(Perfil(), url_);
      std::erase_if(todos, [this](const std::string& seletor) {
        return std::ranges::contains(desta_vez_, seletor);
      });
      todos.insert(todos.end(), seletores.begin(), seletores.end());
      estilos::DefinirApagados(Perfil(), estilos::Chave(url_), todos);
    }
    desta_vez_ = std::move(seletores);
    // As páginas de trás guardadas inteiras (Voltar) ainda têm a folha de
    // antes, com o que foi apagado à vista.
    estilos::EsquecerPaginasGuardadas(web_contents()->GetWeakPtr());
  }

  // Apaga `this`.
  void Encerrar() {
    web_contents()->RemoveUserData(UserDataKey());
  }

  const GURL url_;
  // Os seletores apagados desde o Ligar(), já guardados.
  std::vector<std::string> desta_vez_;
  base::RepeatingTimer leitura_;
  // Uma pergunta à página ainda sem resposta.
  bool esperando_ = false;
  base::ScopedObservation<content::RenderWidgetHost,
                          content::RenderWidgetHostObserver>
      widget_{this};
  // Guardada: é por ela que se tira do widget.
  content::RenderWidgetHost::KeyPressEventCallback teclas_;
  base::WeakPtrFactory<Apagador> fracos_{this};

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(Apagador);

}  // namespace

void Comecar(content::WebContents* pagina) {
  // A página de erro é do navegador, com o endereço do site: o que saísse dela
  // sumiria do site de verdade.
  if (!pagina || estilos::Chave(pagina->GetLastCommittedURL()).empty() ||
      !pagina->GetPrimaryMainFrame()->IsRenderFrameLive() ||
      pagina->GetPrimaryMainFrame()->IsErrorDocument()) {
    return;
  }
  if (Apagador::FromWebContents(pagina)) {
    // Já está ligado: só devolve o teclado à página.
    pagina->Focus();
    return;
  }
  Apagador::CreateForWebContents(pagina);
  Apagador::FromWebContents(pagina)->Ligar();
}

bool Ligado(content::WebContents* pagina) {
  return pagina && Apagador::FromWebContents(pagina);
}

}  // namespace navegador::apagador
