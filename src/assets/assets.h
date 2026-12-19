#pragma once
// Gerenciador de assets externos: fonte/faixas em .bin ao lado do
// executavel (game:\assets\...), com cache e fallback seguro.
// Asset faltando ou corrompido nunca derruba a dash.
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "assets/font.h"
#include "assets/image.h"
#include "config/config.h"
namespace metrone {
// Leitor de arquivo injetavel (console: game:\; teste: memoria/disco).
using FileReader=std::function<bool(const std::string&,
                                    std::vector<std::uint8_t>&)>;
bool readFileBytes(const std::string& path,
                   std::vector<std::uint8_t>& out);
// Caminhos (relativos a pasta do executavel) a partir da config.
std::string fontAssetPath(const Config& cfg);
std::string bannerAssetPath(const Config& cfg,Platform platform);
class Assets {
 public:
  explicit Assets(FileReader reader=readFileBytes):reader_(reader){}
  // Carrega fonte escolhida na config; fallback embutido se falhar.
  // Retorna true se veio do arquivo, false se caiu no placeholder.
  bool loadFont(const Config& cfg);
  const Font& font() const { return font_; }
  bool fontFromFile() const { return fontFromFile_; }
  // Faixa da plataforma (cache por nome); fallback procedural.
  const Image& banner(const Config& cfg,Platform platform);
  void clearCache(){ banners_.clear(); }
 private:
  void mergeIcons();
  FileReader reader_;
  Font font_=fallbackFont();
  bool fontFromFile_=false;
  std::map<std::string,Image> banners_;
};
} // namespace metrone
