#pragma once
// Aba Retro integrada a dash (decisao do dono, 2026-12-19): o
// Salvia Config vira aba do Metrone. Sistemas e jogos vem de
// biblioteca.txt (enriquecedor no PC, identificacao por CRC);
// A lanca via autoboot, Y abre o Modal, X gera executavel solto,
// B volta p/ a home. Sair do jogo reabre a dash na mesma aba
// (retorno.txt), parecendo que nunca saiu -- ciclo completo exige
// Metrone como dash padrao do DashLaunch (docs/RETRO.md).
#include <cstdint>
#include <string>
#include <vector>
#include "config/config.h"
#include "data/game.h"
#include "paths/state.h"
namespace metrone {
struct RetroTabSystem {
  std::string id;       // genesis, snes...
  std::string display;  // Genesis, Super Nintendo...
  GameList games;
};
// biblioteca.txt v2: sistema|display|nome|rom|crc32|capa|traducoes
// ROM mora em <retro_cores_pasta>\roms\<pasta>\<rom>; pasta do dono
// preserva caixa (Genesis com G maiusculo). Linha quebrada ignora.
std::string retroRomFolder(const std::string& systemId);
std::vector<RetroTabSystem> parseRetroLibrary(const std::string& text,
                                              const Config& cfg);
// X na aba: executavel solto do jogo focado, mesmo formato do
// Salvia Config/gerador PC: <retro_saida>\<Display>\<Nome>\
// default.xex (copia do stub template, TitleID remendado) +
// rom.txt. Idempotente: nao sobrescreve o que ja existe.
std::uint32_t retroTitleId(const std::string& systemId,
                           const std::string& name);
bool patchXexTitleId(std::vector<std::uint8_t>& xex,
                     std::uint32_t titleId);
struct RetroGenerateResult {
  bool ok=false; bool created=false;
  std::string dir, message;
};
RetroGenerateResult generateRetroShortcut(
    IStateFiles& files,const Config& cfg,const Game& game,
    const std::string& display);
} // namespace metrone
