#pragma once
#include "config/layout.h"
#include "data/game.h"
namespace metrone {
// Filtro/ordenacao de uma fileira sobre o catalogo (portavel).
GameList selectRow(const GameList& all,const RowConfig& cfg);
GameList sortGames(GameList games,SortMode mode);
GameList fakeCatalog();
// Busca por trecho do nome (sem caixa), p/ biblioteca e fileiras.
GameList searchGames(const GameList& all,const std::string& query);   // M1: dados falsos p/ navegar sem disco
// M3 (TODO): varredura de pastas hdd:/usb:, leitura de default.xex
// (titleId/nome), cache proprio de capas/fundos, download XboxUnity.
} // namespace metrone
