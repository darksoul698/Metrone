#pragma once
// JPEG p/ background/fanart do scraper (background.jpg e
// fanart/<rom>.jpg nos assets do Salvia): stb_image vendorizado
// (dominio publico/MIT, third_party/stb), so o decoder JPEG,
// sem stdio. PNG continua no decoder proprio (png_min).
#include <string>
#include "retro/png_min.h"
namespace metrone {
bool decodeJpeg(const std::string& bytes,RgbaImage& out);
// PNG ou JPEG pela assinatura; reduz p/ no maximo maxW de
// largura (fundo 720p nao precisa de textura gigante na GPU).
bool decodeImageAuto(const std::string& bytes,RgbaImage& out,
                     int maxW=1280);
} // namespace metrone
