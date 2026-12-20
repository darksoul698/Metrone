#pragma once
#include "assets/assets.h"
#include "config/config.h"
#include "data/catalog.h"
#include "platform/platform.h"
#include "render/quad_batcher.h"
#include "ui/screens.h"
#include "ui/library.h"
#include "ui/wallpaper.h"
#include "paths/state.h"
#include "system/system_ui.h"
#include "retro/autoboot.h"
#include "retro/cheats.h"
#include "retro/library_scan.h"
#include "retro/retro_tab.h"
#include "net/http_factory.h"
#include "net/libretro.h"
#include "update/ota.h"
#include <memory>
#include <map>
namespace metrone {
class App {
 public:
  explicit App(IPlatform& platform):platform_(platform){}
  bool init();        // config + catalogo (M1: dados falsos)
  int run();          // loop principal; sai no Back da home
 private:
  void frame(const PadState& pad);
  void drawHome(QuadBatcher& batch);
  void drawTile(QuadBatcher& batch,const Rect& r,const Game& game,
                bool focused,float focusAnim);
  void drawLibrary(QuadBatcher& batch);
  void drawSettings(QuadBatcher& batch);
  void drawGameOptions(QuadBatcher& batch);
  // Modal de trapacas sobre o modal do jogo: lista do .cht do
  // Salvia, A liga/desliga gravando cheatN_enable no arquivo.
  void openCheatModal(const Game& g,int retroSystem=-1);
  // Modal Alterar capa: scraper primeiro; libretro por CRC/nome
  // com previa COM faixa, A grava e atualiza o tile, B volta.
  struct CoverChoice{ std::string label,previewPath,rawBytes;
    std::string url,cachePath;  // libretro: download sob demanda
    bool loaded=false,failed=false; };
  void openCoverChoice(const Game& g,int retroSystem);
  void drawCoverChoice(QuadBatcher& batch);
  bool coverChoiceFrame(const PadState& pad);
  bool loadCoverChoice(int index);  // inicia download fatiado
  void finishCoverChoice(int index,const std::string& raw);
  void failCoverChoice(int index);
  std::unique_ptr<IHttpJob> coverJob_;  // download por quadro
  int coverJobIndex_=-1;
  std::uint64_t coverJobStartMs_=0,coverBuildStartMs_=0;
  void drawCheatModal(QuadBatcher& batch);
  void rebuildLibrary();
  const LibraryItem* focusedLibraryItem() const;
  void toggleLibraryFlag(bool favorite);
  bool libraryFrame(const PadState& pad);  // true = consumiu
  void drawRetroTab(QuadBatcher& batch);
  void restoreReturnMarker();  // retorno.txt: reabre onde saiu
  void drawDebug(QuadBatcher& batch);
  void drawSplash(QuadBatcher& batch);
  // Retro/Salvia: A grava autoboot.ini e lanca o runner; Y abre o
  // Modal de melhorias do jogo em foco (docs/RETRO.md).
  const Game* focusedGame() const;
  RetroGameOptions optionsFor(const Game& g) const;
  void saveRetroCache();
  bool launchRetro(const Game& g);
  void drawRetroModal(QuadBatcher& batch);
  // Rede (2026-12-19): download libretro + OTA GitHub.
  void netProgress(const std::string& msg);  // overlay + frame
  LibretroArtResult ensureLibretroArt(const Game& g);
  // Fundo 720p do focado: scraper primeiro (resolvido na
  // varredura); sem arte, baixa libretro sob demanda com foco
  // estavel, progresso discreto, uma vez por jogo/sessao.
  void drawGameBackground(QuadBatcher& batch,const Game& g,
                          float alpha);
  void maybeDownloadFocusedBackground();
  std::string bgCurrPath_,bgPrevPath_;
  float bgFade_=1.0f;
  std::string bgFocusKey_; int bgFocusFrames_=0;
  std::map<std::string,bool> bgTried_;
  bool netDiscreet_=false;
  RetroGenerateResult generateExecutable(const Game& g,
                                      const RetroTabSystem& sys);
  void openRetroModal(const Game& g,const char* origem);
  void otaFrame(bool xEdge,bool aEdge);  // Configuracoes: X/A
  // Biblioteca: indice na abertura (sem varrer); varredura so
  // no comando manual Configuracoes > Atualizar biblioteca.
  void loadRetroLibraryInitial();
  void refreshRetroLibrary(bool forceScan,bool announce);
  void drawLibraryDiag(QuadBatcher& batch);  // rodape Config.
  void invalidateCoverTextures(const Game& before,
                               const Game& after);
  std::unique_ptr<IHttpClient> http_;
  std::unique_ptr<OtaUpdater> ota_;
  std::string netStatus_;   // overlay de progresso/aviso curto
  std::string otaStatus_;
  // PNG dos assets do Salvia (logo/capa/cartucho) decodificado
  // no app e cacheado por caminho; -1 = sem arte (fallback).
  int pngTexture(const std::string& alias,int& w,int& h);
  float splashAlpha() const;
  IPlatform& platform_;
  Config config_;
  GameList catalog_;
  NavState nav_;
  Wallpaper wallpaper_;
  StubSystemUi systemUi_;  // estagio 2: backend XAM via xsdk
  Assets assets_;                 // fonte/faixas .bin externos
  StdStateFiles files_;
  StateStore store_{files_};
  UserState state_;
  int fontTextureId_=-1;
  int frames_=0;  // splash proprio: primeiros ~72 frames (1,2 s)
  std::map<std::string,int> bannerTextureIds_;
  std::map<std::string,std::pair<int,std::pair<int,int>>>
      pngTextureIds_;
  LibraryState lib_;
  std::vector<LibraryItem> libItems_;
  std::vector<LibraryCategory> libCats_;
  bool gameModalOpen_=false; int gameModalField_=0;
  bool cheatModalOpen_=false; int cheatModalField_=0;
  bool coverChoiceOpen_=false; int coverChoiceField_=0;
  int coverChoiceMode_=0;  // 0=capa, 1=fundo (Y alterna)
  void buildCoverChoices();
  std::vector<CoverChoice> coverChoices_;
  std::string coverChoiceGame_,coverChoiceId_,coverChoiceStatus_;
  Game coverChoiceTarget_; int coverChoiceSystem_=-1;
  std::vector<CheatEntry> cheatEntries_;
  std::string cheatPath_, cheatGameName_, cheatStatus_;
  std::vector<std::string> cheatTried_;  // caminhos tentados
  StorageInfo storage_;
  RetroOptionsCache retroCache_;   // retro.cache (Modal Y)
  std::vector<RetroTabSystem> retroTab_;  // varredura Salvia+complemento
  std::string retroStatus_;        // aviso da aba (X gerou/falhou)
  std::string libraryStatus_;      // resultado da atualizacao
  std::string libraryDiag_;        // diagnostico multi-linha
  bool retroModalOpen_=false;
  int retroModalField_=0;
  std::string retroModalRom_;
  PadState prevPad_;               // borda p/ Y/A fora do navigate
};
} // namespace metrone
