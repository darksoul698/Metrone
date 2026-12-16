#pragma once
#include "assets/assets.h"
#include "config/config.h"
#include "data/catalog.h"
#include "platform/platform.h"
#include "render/quad_batcher.h"
#include "ui/screens.h"
#include "ui/wallpaper.h"
#include "paths/state.h"
#include "system/system_ui.h"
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
  void drawDebug(QuadBatcher& batch);
  void drawSplash(QuadBatcher& batch);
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
};
} // namespace metrone
