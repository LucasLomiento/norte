// A barra pode omitir https:// e o www inicial sem trocar de site quando
// a pessoa edita o caminho. O Chromium continua decidindo o que abreviar.
#ifndef NAVEGADOR_BROWSER_OMNIBOX_ENDERECO_H_
#define NAVEGADOR_BROWSER_OMNIBOX_ENDERECO_H_

#include <cstddef>
#include <string>
#include <string_view>

namespace navegador {

class EnderecoAbreviado {
 public:
  // Recebe os dois textos já formatados pelo Chromium. Guarde somente
  // a origem, inclusive a porta. Nunca extraia o host do texto digitado.
  void Iniciar(std::u16string_view exibido, std::u16string_view completo) {
    *this = {};
    if (exibido == completo || exibido.empty() ||
        (!completo.starts_with(u"https://") &&
         !completo.starts_with(u"http://"))) {
      return;
    }
    const auto visivel = Origem(exibido);
    const auto real = Origem(completo);
    const bool http = real.starts_with(u"http://");
    const auto host = real.substr(http ? 7 : 8);
    if (visivel.empty() || real.size() <= visivel.size() ||
        http != visivel.starts_with(u"http://")) {
      return;
    }
    const auto abreviado = visivel.substr(http ? 7 : 0);
    if (host == abreviado ||
        (host.starts_with(u"www.") && host.substr(4) == abreviado)) {
      visivel_ = visivel;
      real_ = real;
    }
  }

  bool ativo() const { return !visivel_.empty(); }

  // Alterar o domínio, trocar a porta ou colar por cima do endereço todo
  // é começar outro endereço, mesmo que o novo comece com o mesmo texto.
  void Editar(size_t inicio, std::u16string_view texto) {
    if (inicio < visivel_.size() || !Corresponde(texto)) {
      *this = {};
    }
  }

  // Só no texto entregue à navegação ou à cópia. O campo e a seleção
  // continuam contando posições no texto que a pessoa está vendo.
  bool Completar(std::u16string& texto, size_t* cursor = nullptr) const {
    if (!Corresponde(texto)) {
      return false;
    }
    if (cursor && *cursor >= visivel_.size()) {
      *cursor += real_.size() - visivel_.size();
    }
    texto.replace(0, visivel_.size(), real_);
    return true;
  }

 private:
  static std::u16string_view Origem(std::u16string_view texto) {
    size_t inicio = 0;
    if (texto.starts_with(u"https://")) {
      inicio = 8;
    } else if (texto.starts_with(u"http://")) {
      inicio = 7;
    }
    return texto.substr(0, texto.find_first_of(u"/?#", inicio));
  }

  bool Corresponde(std::u16string_view texto) const {
    return !visivel_.empty() && Origem(texto) == visivel_;
  }

  std::u16string visivel_;
  std::u16string real_;
};

}  // namespace navegador

#endif  // NAVEGADOR_BROWSER_OMNIBOX_ENDERECO_H_
