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
} // namespace metrone
