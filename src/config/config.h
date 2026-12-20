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
  bool hdFont=true;                // variante _hd (atlas 150%)
  bool showBanner=true;             // faixa lateral na capa
  std::string bannerVariant="auto"; // auto | 360 | xbla | indie | xbox | homebrew
  // Retrogames (docs/RETRO.md): ROM na biblioteca, core libretro.
  bool retroEnabled=true;
  std::string retroBase="game:/retro";       // roms/ cores/ thumbnails/
  std::string retroArch="game:/retro/retroarch.xex";
  bool retroDownloadCovers=true;
  bool retroCoverBanner=true;    // faixa do console em TODA capa; retro_faixa_capa=0 = capa limpa explicita   // dono pediu download libretro (2026-12-19); retro_baixar_capas=0 desliga
  std::map<std::string,std::string> retroCores;  // retro_core_<sistema>
  // Salvia/autoboot (docs/RETRO.md): A grava autoboot.ini e lanca o
  // runner; sem patch no core, retro_modo=launchdata usa a launch
  // data nativa (so o caminho da ROM).
  bool retroAutoboot=true;                  // retro_modo=autoboot|launchdata
  std::string retroCoresDir="Hdd1:/Apps/Salvia360";  // Salvia do dono
  std::string retroRunner="";  // vazio = .xex do core do sistema
  std::map<std::string,std::string> retroRunners;  // retro_runner_<sistema>
  std::string retroReturn="game:/default.xex";  // volta p/ a dash
  std::string retroSalviaCfg="Hdd1:/Apps/Salvia360/salvia.cfg";
  // Aba Retro integrada: biblioteca do enriquecedor ao lado da
  // dash, saida dos executaveis soltos (X) e stub template.
  std::string retroLibrary="game:\\biblioteca.txt";
  std::string retroOutputDir="Hdd1:\\Games\\Retro";
  std::string retroStubTemplate="game:\\rom-stub.xex";
  // Atalhos dentro do jogo. Codigo publico do Salvia: SELECT+Y abre
  // opcoes; o projeto antigo do dono usava Back+Y. Configuravel,
  // sem afirmar um dos dois errado (docs/RETRO.md).
  std::string retroShortcutOptions="select+y";
  std::string retroShortcutExit="back+start";
  // RetroAchievements: login unico da dash, injetado no .cfg antes
  // do boot. Token so no config.ini do console: nunca logar, nunca
  // commitar; tela mostra mascarado. Prefira token revogavel.
  std::string raUser, raToken;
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
