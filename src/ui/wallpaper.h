#pragma once
// Wallpaper vivo: crossfade + zoom lento (matematica portavel).
#include "core/geometry.h"
namespace metrone {
class Wallpaper {
 public:
  void setTarget(int artId);          // troca de jogo em foco
  void step(bool animated);           // 1 frame
  int currentArt() const { return current_; }
  int previousArt() const { return previous_; }
  float fade() const { return fade_; }        // 0..1 do atual
  UvRect uv() const;                          // zoom lento aplicado
  float zoomScale() const;
 private:
  int current_=-1, previous_=-1;
  float fade_=1.0f;
  long frames_=0;
};
} // namespace metrone
