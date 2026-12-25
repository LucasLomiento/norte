#ifndef NAVEGADOR_BROWSER_UI_ARRASTO_DOS_FIXOS_H_
#define NAVEGADOR_BROWSER_UI_ARRASTO_DOS_FIXOS_H_

#include <map>
#include <memory>

#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/vector2d.h"
#include "ui/views/view_tracker.h"

namespace navegador::fixos {

// A prévia só mexe nas camadas. As posições de layout continuam servindo de
// referência para escolher onde soltar, mesmo ao inverter o gesto no meio.
class PreviaDeArrasto {
 public:
  PreviaDeArrasto();
  ~PreviaDeArrasto();

  // A primeira linha e, numa pasta aberta, as que vão junto com ela.
  void Levar(views::View* lateral, views::View* linha, int y);
  void TrocarFormato(std::unique_ptr<views::View> outro);
  void Acompanhar(gfx::Point origem, bool sobre_pasta, int altura_maxima);
  gfx::Point origem() const;
  void Devolver();

  void Deslizar(views::View* linha, gfx::Vector2d para);
  void Encaixar(views::View* linha,
                gfx::Vector2d de,
                views::View* recorte = nullptr);
  void Repor();
  void Limpar();

 private:
  class Deslize;
  views::ViewTracker cartao_;
  std::map<views::View*, std::unique_ptr<Deslize>> deslizes_;
};

}  // namespace navegador::fixos

#endif  // NAVEGADOR_BROWSER_UI_ARRASTO_DOS_FIXOS_H_
