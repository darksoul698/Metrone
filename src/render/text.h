#pragma once
// Texto a partir da fonte .bin externa: cada glifo vira um quad
// texturizado do atlas A8 (textureId do atlas, upload na platform).
#include <cstdint>
#include <string>
#include "assets/font.h"
#include "render/quad_batcher.h"
namespace metrone {
// Largura em pixels do texto no tamanho nominal (escala 1 = nominal).
float measureText(const Font& font,int nominal,const std::string& utf8,
                  float scale=1.0f);
// Trunca com reticencias p/ caber em maxW px (medido na fonte).
// Nunca devolve texto mais largo que maxW (vazio se nem "..." cabe).
std::string truncateText(const Font& font,int nominal,
                         const std::string& utf8,float maxW,
                         float scale=1.0f);
// Desenha com baseline em y. Retorna a largura desenhada.
float drawTextQuads(QuadBatcher& batch,const Font& font,int nominal,
                    const std::string& utf8,float x,float baselineY,
                    std::uint32_t argb,int atlasTextureId,
                    float scale=1.0f);
// Icone Fluent/proprio da subfonte de icones (codepoint 0xE000+,
// assets/icones/icones.json), desenhado em size x size com baseline
// em y. Sem glifo = nada desenhado, largura 0 (fallback honesto).
float drawIcon(QuadBatcher& batch,const Font& font,
               std::uint32_t codepoint,float size,float x,
               float baselineY,std::uint32_t argb,int atlasTextureId);
} // namespace metrone
