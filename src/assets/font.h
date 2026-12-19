#pragma once
// Fonte externa .bin (MTF1): atlas A8 + metricas, fora do executavel.
// Trocar de fonte = trocar o arquivo, sem recompilar (docs/ASSETS.md).
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
struct Glyph {
  std::uint32_t codepoint=0;
  int x=0,y=0,w=0,h=0,offX=0,offY=0,advance=0;
};
struct Subfont {
  int nominal=0,ascent=0,lineHeight=0;
  std::vector<Glyph> glyphs;      // ordenados por codepoint
  const Glyph* find(std::uint32_t cp) const;
};
struct Font {
  int atlasW=0,atlasH=0,scalePct=100;
  std::vector<Subfont> subfonts;
  std::vector<std::uint8_t> atlas;  // A8, atlasW*atlasH
  bool fallback=false;              // placeholder embutido
  bool valid() const { return atlasW>0&&!subfonts.empty(); }
  // Subfonte de texto mais perto do tamanho nominal pedido.
  const Subfont* text(int nominal) const;
  const Subfont* icons() const;
};
// Parse tolerante: magic/tamanho errados -> false, sem excecao e sem
// tocar no destino alem do necessario. Limites sanos contra arquivo
// corrompido (atlas <= 4096x4096, subfontes <= 32, glifos <= 4096).
bool parseFont(const std::uint8_t* data,size_t size,Font& out);
// Funde a subfonte de icones Fluent (assets/icones/icones.bin,
// codepoints 0xE000+) no atlas da fonte de texto, empilhando os
// atlas A8 e substituindo a subfonte de icones (indice 10).
// Sem isso drawIcon nao acha glifo: a fonte de texto so traz 20
// formas antigas 0xE700+ (foto 2026-12-19, icones invisiveis).
// Retorna quantos glifos de icone entraram (0 = nao fundiu).
int mergeIconFont(Font& font,const Font& icons);
// Placeholder minimo embutido: glifos-caixa ASCII com avancos plausiveis.
// Asset ausente/corrompido nunca derruba a dash.
Font fallbackFont();
// Decodifica o proximo codepoint UTF-8; invalido vira U+FFFD.
std::uint32_t nextUtf8(const std::string& s,size_t& pos);
} // namespace metrone
