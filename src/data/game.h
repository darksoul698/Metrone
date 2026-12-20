#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
enum class Platform { Xbox360, Xbla, Indie, XboxOriginal, Homebrew, App,
                      Retro };
struct Game {
  std::uint32_t titleId=0;
  std::string name;
  std::string path;            // pasta ou .xex
  Platform platform=Platform::Xbox360;
  bool favorite=false, hidden=false, pinned=false;
  int lastPlayedRank=0;        // menor = mais recente (0 = nunca)
  int playCount=0;
  std::uint64_t playSeconds=0;  // tempo.txt
  std::vector<int> collectionIds;  // colecoes.txt
  std::uint64_t sizeBytes=0;
  bool hasCover=false, hasBackground=false;
  bool backgroundFallback=false;  // so o background.jpg do sistema
  // Retrogame (platform=Retro, docs/RETRO.md): sistema libretro,
  // core resolvido e arte do cache de thumbnails, se houver.
  std::string systemId, corePath, coverPath, backgroundPath;
  // Miniatura do cartucho/midia (assets do Salvia: cart/,
  // cartridge/, box3d/, support/ ou o proprio box2d, que no
  // Salvia e "imagem da caixa/cartucho"). Modal Y + arte
  // alternativa da capa quando nao ha boxart.
  std::string cartPath; bool hasCart=false;
  bool msu1=false;  // SNES com .msu+.pcm ao lado (selo [MSU-1])
  // Dados ja existentes na instalacao do Salvia (somente leitura):
  // data\saves\<rom>.srm, data\states\<rom>.state,
  // data\cheats\<core>\<rom>.cht, <rom>.opt ao lado da ROM.
  bool hasSave=false, hasState=false, hasCheat=false, hasOpt=false;
};
using GameList = std::vector<Game>;
} // namespace metrone
