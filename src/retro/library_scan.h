#pragma once
// Biblioteca automatica (duvida do dono, 2026-12-19: "como
// adiciono os games e pq nao atualiza as capas"): o Metrone le
// salvia.cfg + config/<emu>.cfg (rom_directory/executable/name),
// lista as ROMs de cada sistema e monta a biblioteca sozinho.
// biblioteca.txt vira complemento opcional (nome melhorado/jogo
// fora das pastas), nao pre-requisito. Indice em
// cache\biblioteca-index.txt p/ abrir rapido como o Series360.
// Abertura NUNCA varre pastas (travava a interface, 2026-12-19):
// sem indice, avisa e espera o comando manual em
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
  // Sem indice na abertura: nada foi varrido; o dono precisa
  // rodar Configuracoes > Atualizar biblioteca uma vez.
  bool needsManualUpdate=false;
  // Varredura achou 0 jogos nas pastas e havia biblioteca
  // anterior/indice: manteve a anterior, indice NAO sobrescrito
  // (bug 2026-12-19: so o Vectorman do complemento sobrava).
  bool scanEmptyKept=false;
  std::string message;     // curto p/ tela/log
  std::string diagnostic;  // multi-linha p/ Configuracoes (TV)
};
// Resumo por sistema da varredura, p/ diagnostico na tela sem
// precisar pegar o metrone.log com pendrive.
struct RetroScanDiag {
  std::string id;
  std::string mainDir;  // 1a pasta tentada (rom_directory)
  int seen=0,accepted=0,listFail=0;
  bool fromConfig=false;  // aba do salvia.cfg (nao so reserva)
  std::string assetsDir;  // pasta de arte escolhida (scraper)
  bool packedArt=false;   // images.bin achado em alguma pasta
  int cheatGames=0;       // jogos com .cht achado
};
// Carimbo do build (data/hora da compilacao), p/ o dono
// confirmar na tela que esta rodando o pacote novo.
std::string metroneBuildStamp();
// Linhas legiveis na TV: total da varredura + build + sistemas
// da config que falharam (pasta tentada e motivo).
std::string buildRetroScanDiagnostic(
    const std::string& headline,int scannedGames,
    int scannedSystems,const std::vector<RetroScanDiag>& diags,
    int emuCount);
// Abas do Salvia como estao na instalacao (somente leitura).
std::vector<SalviaEmuConfig> loadSalviaEmuConfigs(
    IStateFiles& files,const Config& cfg);
std::string retroLibraryCachePath(const Paths& paths);
// Indice em cache\biblioteca-index.txt (library_index.cpp).
std::string serializeRetroLibraryIndex(
    const std::vector<RetroTabSystem>& systems);
std::vector<RetroTabSystem> parseRetroLibraryIndex(
    const std::string& text);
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
// forceScan=false: SOMENTE indice (abertura imediata, sem
// tocar nas pastas); sem indice, retorna vazio pedindo a
// atualizacao manual. forceScan=true: varre as pastas agora
// (comando manual em Configuracoes).
// previous preserva capa ja conhecida e alimenta added/removed.
RetroLibraryLoadResult loadRetroLibrary(
    IStateFiles& files,const Config& cfg,const Paths& paths,
    const std::vector<RetroTabSystem>& complement,
    const std::vector<RetroTabSystem>& previous,
    bool forceScan);
} // namespace metrone
