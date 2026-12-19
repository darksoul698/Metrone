#pragma once
// Biblioteca automatica (duvida do dono, 2026-12-19: "como
// adiciono os games e pq nao atualiza as capas"): o Metrone le
// salvia.cfg + config/<emu>.cfg (rom_directory/executable/name),
// lista as ROMs de cada sistema e monta a biblioteca sozinho.
// biblioteca.txt vira complemento opcional (nome melhorado/jogo
// fora das pastas), nao pre-requisito. Indice em
// cache\biblioteca-index.txt p/ abrir rapido como o Series360;
// revarredura automatica logo apos a abertura e manual em
// Configuracoes > Atualizar biblioteca.
#include <string>
#include <vector>
#include "config/config.h"
#include "paths/state.h"
#include "retro/retro_tab.h"
namespace metrone {
struct RetroLibraryLoadResult {
  std::vector<RetroTabSystem> systems;  // so sistemas com jogo
  int gameCount=0;
  int systemCount=0;
  int added=0;    // vs. previous (0 na primeira carga)
  int removed=0;
  bool fromCache=false;
  bool scanned=false;
  std::string message;  // curto p/ tela/log
};
// Abas do Salvia como estao na instalacao (somente leitura).
std::vector<SalviaEmuConfig> loadSalviaEmuConfigs(
    IStateFiles& files,const Config& cfg);
std::string retroLibraryCachePath(const Paths& paths);
// Capa composta pelo X (faixa+logo) ao lado do stub gerado.
std::string generatedRetroCoverPath(const Config& cfg,
                                    const RetroTabSystem& sys,
                                    const Game& game);
// Prioridade da capa do tile: gerada (capa.png do stub) >
// baixada libretro (capas\<TitleID>.png) > arte do Salvia
// (box2d/cart/snap solta ou extraida do images.bin p/ o cache).
// Tambem resolve fundo/cartucho e limpa caminho que nao existe.
void resolveRetroCoverPaths(IStateFiles& files,const Config& cfg,
                            const Paths& paths,
                            std::vector<RetroTabSystem>& systems);
// forceScan=false: usa o indice se existir (abertura rapida);
// sem indice, varre. forceScan=true: revarre as pastas agora.
// previous preserva capa ja conhecida e alimenta added/removed.
RetroLibraryLoadResult loadRetroLibrary(
    IStateFiles& files,const Config& cfg,const Paths& paths,
    const std::vector<RetroTabSystem>& complement,
    const std::vector<RetroTabSystem>& previous,
    bool forceScan);
} // namespace metrone
