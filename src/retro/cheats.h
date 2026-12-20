#pragma once
// Trapacas (cheats) do Salvia: arquivo .cht padrao RetroArch em
// data/cheats/<core libretro>/<nome da ROM>.cht (README do Salvia,
// secao Cheats). Formato real:
//   cheats = 2
//   cheat0_desc = "Infinite Health"
//   cheat0_code = "FF00:09"
//   cheat0_enable = false
// Variantes RA-handled trazem cheatN_address/value/handler etc.;
// o parser le desc/code/enable e a gravacao preserva TODAS as
// outras linhas, so alternando cheatN_enable -- o estado que o
// Salvia/RetroArch le ao abrir o jogo. Aviso honesto: o README
// do Salvia diz que as trapaças comecam desligadas a cada carga
// ("always start disabled"), entao ligar aqui grava o estado no
// arquivo; se a build dele zerar na abertura, liga de novo no
// menu do jogo (Select+Start > Cheats).
#include <string>
#include <vector>
#include "config/config.h"
#include "data/game.h"
namespace metrone {
struct CheatEntry {
  int index=0;          // N em cheatN_*
  std::string desc;     // cheatN_desc (original, geralmente ingles)
  std::string code;     // cheatN_code (pode faltar em RA-handled)
  bool enabled=false;   // cheatN_enable
};
std::vector<CheatEntry> parseCheats(const std::string& text);
// Devolve o texto com cheat<index>_enable = true/false, resto
// intacto; insere a linha apos o code/desc se ainda nao existir.
std::string setCheatEnabled(const std::string& text,int index,
                            bool enabled);
// Caminho principal do .cht do jogo (alias Hdd1:).
std::string cheatFilePath(const Config& cfg,const Game& game);
// Candidatos reais do .cht (2026-12-19: "nao tem os cht do
// Salvia"): subpasta varia por core libretro ("Genesis Plus GX"),
// executavel ("Genesis-Plus-GX"), sistema ("genesis"/pasta roms)
// e o arquivo pode ser stem, nome limpo ou com regiao. Quem le
// tenta cada um traduzido p/ device path; coreFile = .xex da aba.
std::vector<std::string> cheatFileCandidates(
    const Config& cfg,const Game& game,
    const std::string& coreFile="");
// Descricao em portugues por dicionario local de termos comuns
// (infinite health/lives/ammo, invincibility, level select...).
// Sem termo conhecido, devolve o original sem inventar.
std::string translateCheatDesc(const std::string& desc);
int cheatsEnabledCount(const std::vector<CheatEntry>& cheats);
} // namespace metrone
