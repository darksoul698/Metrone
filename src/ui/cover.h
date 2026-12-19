#pragma once
// Capa procedural (ate o M3 trazer capas reais do cache): cor
// derivada de hash estavel do TitleID+nome numa paleta escura, mais
// a inicial grande do titulo. Mesmo jogo = mesma cor, sempre.
#include <cstdint>
#include <string>
#include "data/game.h"
namespace metrone {
std::uint32_t coverColor(const Game& game);       // base escura
std::uint32_t coverColorLight(const Game& game);  // realce da base
std::string coverInitial(const std::string& name); // "F" de Forza
// Faixa pela categoria real do titulo (ideia Metro720 s3cv):
// content_type 0x000D0000 ou TitleID 0x5841xxxx = XBLA,
// 0x00005000 = Xbox classico, 0x00007000 = GOD/360.
Platform platformForContentType(std::uint32_t titleId,
                                std::uint32_t contentType);
} // namespace metrone
