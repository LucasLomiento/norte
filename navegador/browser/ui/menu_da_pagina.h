// Itens do Norte no menu do botão direito das páginas: "Copiar link limpo" e
// "Copiar link como Markdown" (num link), "Desligar o bloqueador neste
// site" (na página; antes, só pelas informações do site, como "Anúncios
// invasivos"), "Estilo deste site", "Não lembrar deste site" (a Memória) e
// "Apagar elementos deste site" (também sobre imagem, link e quadro, que é o
// que se quer apagar). Os comandos são nossos e quem atende é um observador
// do menu, como o do corretor ortográfico.
//
// Compilado dentro de //chrome/browser/ui:ui.

#ifndef NAVEGADOR_BROWSER_UI_MENU_DA_PAGINA_H_
#define NAVEGADOR_BROWSER_UI_MENU_DA_PAGINA_H_

#include <memory>

class RenderViewContextMenuObserver;
class RenderViewContextMenuProxy;

namespace content {
class WebContents;
}  // namespace content

namespace ui {
class SimpleMenuModel;
}  // namespace ui

namespace navegador::menu_da_pagina {

// Numa faixa sem comandos do Chromium (chrome_command_ids.h, entre os do
// modo tablet e os do preenchimento automático).
inline constexpr int kCopiarLinkLimpo = 52700;
inline constexpr int kCopiarLinkComoMarkdown = 52701;
inline constexpr int kBloqueadorNoSite = 52702;
inline constexpr int kEstiloDoSite = 52703;
// "Não lembrar deste site" / "Voltar a lembrar deste site" (a Memória,
// navegador/browser/memoria/memoria.h).
inline constexpr int kMemoriaNoSite = 52704;
// "Apagar elementos deste site…" (navegador/browser/ui/apagador.h).
inline constexpr int kApagarDoSite = 52705;
// A faixa inteira (fora da tabela de métricas do menu, ver
// RenderViewContextMenu::RecordUsedItem).
inline constexpr int kPrimeiroComando = kCopiarLinkLimpo;
inline constexpr int kUltimoComando = kApagarDoSite;

// O observador do menu de `pagina`: põe os itens no InitMenu e atende os
// comandos.
std::unique_ptr<RenderViewContextMenuObserver> Criar(
    RenderViewContextMenuProxy* menu,
    content::WebContents* pagina);

// Leva os itens pros lugares (eles entram no fim): os do link logo depois do
// "Copiar endereço do link"; os do site antes do "Ver código-fonte" (ou do
// "Inspecionar", num link ou numa imagem).
void Arrumar(ui::SimpleMenuModel& menu);

}  // namespace navegador::menu_da_pagina

#endif  // NAVEGADOR_BROWSER_UI_MENU_DA_PAGINA_H_
