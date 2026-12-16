#pragma once
#include <map>
#include <string>
#include "config/layout.h"
namespace metrone {
enum class BackgroundMode { GameArt, Dark, MyImages, Abstract, XboxGreen, Accent };
struct Config {
  int accentIndex=0;
  BackgroundMode background=BackgroundMode::GameArt;
  bool animatedBackground=true;   // zoom lento
  bool showApps=true;
  bool squareCovers=false;
  bool force720p=false;
  int overscanPercent=0;          // 0 = tela inteira
  bool clock24h=true;
  int soundVolume=100;
  int screensaverMinutes=0;       // 0 = desligada
  HomeConfig home=presetShelf();
  // OTA via GitHub Releases (docs/OTA.md)
  std::string otaRepo="darksoul698/Metrone";
  int otaChannel=0;          // 0=stable, 1=beta
  bool otaAutomatic=false;   // baixar sozinho (aplicar pede confirmacao)
  // Assets externos .bin (docs/ASSETS.md): fonte/faixa fora do .xex
  std::string fontFamily="padrao";  // padrao | alternativa
  bool compactText=false;           // variante _c da fonte
  bool hdFont=false;                // variante _hd (atlas 150%)
  bool showBanner=true;             // faixa lateral na capa
  std::string bannerVariant="auto"; // auto | 360 | xbla | indie | xbox | homebrew
  // Retrogames (docs/RETRO.md): ROM na biblioteca, core libretro.
  bool retroEnabled=true;
  std::string retroBase="game:/retro";       // roms/ cores/ thumbnails/
  std::string retroArch="game:/retro/retroarch.xex";
  bool retroDownloadCovers=false;  // nunca baixar capa sem o dono ligar
  std::map<std::string,std::string> retroCores;  // retro_core_<sistema>
  // Importador Series360 somente-leitura; vazio = desligado.
  std::string importSeries360;
  bool debugVisual=false;  // debug_visual=1: tela de teste geometria/texto
};
// Texto chave=valor (config.ini proprio, editavel via FTP).
// Parse tolerante: chave desconhecida e ignorada; valor invalido mantem
// o padrao. Nunca lanca excecao por arquivo quebrado.
Config parseConfig(const std::string& text);
std::string serializeConfig(const Config& cfg);
std::string serializeRows(const std::vector<RowConfig>& rows);
bool parseRows(const std::string& csv, std::vector<RowConfig>& out);
} // namespace metrone
