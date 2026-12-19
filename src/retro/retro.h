#pragma once
// Retrogames na biblioteca: cada ROM vira um Game igual aos do 360,
// lancado via RetroArch + core libretro (docs/RETRO.md).
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "config/config.h"
#include "config/layout.h"
#include "data/game.h"
#include "retro/systems.h"
namespace metrone {
// "Super Mario World (USA) [!].sfc" -> "Super Mario World"
// Mantem "(Disc 1)"; remove regiao/revisao/tags e underscores.
std::string cleanRomTitle(const std::string& fileName);
// Core resolvido: retro_core_<sistema> da config, senao o padrao da
// tabela. Retorna caminho completo (retro_pasta_base/cores/<core>),
// ou o valor da config como veio se ja tiver pasta.
std::string resolveCorePath(const Config& cfg,const RetroSystem& sys);
// Convencao libretro-thumbnails: Named_Boxarts/Snaps/Titles/<rom>.png
std::string retroThumbPath(const Config& cfg,const RetroSystem& sys,
                           const std::string& romFileName,
                           const std::string& kind);  // Boxarts|Snaps|Titles
// Fallback sem capa: inicial do titulo + cor do sistema.
char retroFallbackInitial(const std::string& title);

struct DirEntry { std::string name; bool isDir=false;
                  std::uint64_t sizeBytes=0; };
// Listagem injetavel (console: xsdk; teste: fake em memoria).
using DirLister=std::function<std::vector<DirEntry>(const std::string&)>;
using FileExists=std::function<bool(const std::string&)>;
// Varre retro_pasta_base/roms/<sistema>/ de cada sistema (1 nivel de
// subpasta), ignora lixo/BIOS, deduplica .cue+.bin, ordena por nome.
// Item sai com platform=Retro, systemId, corePath, capa/fundo se
// existirem no cache de thumbnails. Desativado na config: vazio.
GameList scanRetroRoms(const Config& cfg,const DirLister& list,
                       const FileExists& exists);
// Colecoes automaticas: uma fileira por sistema com ROM, mais
// "Retrogames" com tudo (chaves collection:retro[:<sistema>]).
std::vector<RowConfig> retroCollections(const GameList& games);

// Comando RetroArch: -L <core> [--config <cfg>] <rom>
struct RetroCommand {
  std::string program;                 // retro_retroarch (.xex)
  std::vector<std::string> args;
  std::string quoted;                  // p/ log/arquivo de comando
};
RetroCommand buildRetroCommand(const Config& cfg,const Game& game,
                               const std::string& configPath="");
std::string quoteArg(const std::string& arg);

// Lancamento atras da platform. TODO(xsdk): passar argumento a um
// .xex no 360 nao e confirmado (launch data/XLaunchNewImage nao tem
// argv padrao); alternativas em docs/RETRO.md (arquivo de comando /
// autoboot do RetroArch). Stub falha fechado, sem crash.
struct IRetroLauncher {
  virtual ~IRetroLauncher()=default;
  virtual bool launch(const RetroCommand& cmd)=0;
};
struct StubRetroLauncher : IRetroLauncher {
  bool launch(const RetroCommand&) override { return false; }
};
struct FakeRetroLauncher : IRetroLauncher {
  RetroCommand last; int calls=0;
  bool launch(const RetroCommand& c) override {
    last=c; calls++; return true; }
};

// Marcador de retorno (mesmo espirito do estagio XAM): gravar antes
// de sair p/ o RetroArch, restaurar tela/fileira/foco ao voltar.
struct ReturnMarker {
  std::string screen="home", systemId;
  std::string category;  // biblioteca: categoria restaurada
  int row=0, focus=0;
  std::string game;   // jogo focado (aba Retro: restaura pelo nome)
  int scroll=0;       // rolagem vertical em px
};
std::string serializeReturnMarker(const ReturnMarker& m);
bool parseReturnMarker(const std::string& text,ReturnMarker& out);
} // namespace metrone
