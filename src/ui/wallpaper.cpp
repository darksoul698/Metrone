#include "ui/wallpaper.h"
#include <cmath>
#include "theme/theme.h"
namespace metrone {
void Wallpaper::setTarget(int artId){
  if(artId==current_) return;
  previous_=current_; current_=artId; fade_=0.0f;
}
void Wallpaper::step(bool animated){
  frames_++;
  if(fade_<1.0f){ fade_+=theme::kCrossfadeStep; if(fade_>1.0f)fade_=1.0f; }
  (void)animated; // zoom usa frames_; desligado => uv() neutro via flag abaixo
}
float Wallpaper::zoomScale() const {
  float t=(float)frames_*theme::kZoomRate;
  return theme::kZoomBase+theme::kZoomAmp*std::sin(t);
}
UvRect Wallpaper::uv() const {
  float t=(float)frames_*theme::kZoomRate;
  float scale=zoomScale();
  float m=(1.0f-1.0f/scale)*0.5f;
  float panX=std::sin(0.7f*t)*m*theme::kZoomPanX;
  float panY=std::cos(0.5f*t)*m*theme::kZoomPanY;
  return {m+panX,m+panY,1.0f-m+panX,1.0f-m+panY};
}
} // namespace metrone
