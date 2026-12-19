#pragma once
// Tema unico do Metrone (novo). Todas as medidas vem da extracao do
// Series360 (CONSTANTES-VISUAIS.md). Nenhum numero magico fora daqui.
#include <cstdint>
namespace metrone::theme {
inline constexpr float kCanvasW = 1280.0f;
inline constexpr float kCanvasH = 720.0f;
inline constexpr float kMarginX = 69.0f;          // margem esquerda/direita
inline constexpr float kTileW = 126.125f;         // largura do bloco
inline constexpr float kTileStepX = 145.125f;     // passo (vao de 19)
inline constexpr float kTileGap = 19.0f;
inline constexpr float kPortraitAspect = 1.41f;   // altura = largura * 1.41
inline constexpr float kRowTileH = 149.0f;        // altura nas fileiras
inline constexpr float kRowLabelReserve = 71.0f;  // reserva do rotulo
inline constexpr float kCornerRadius = 4.0f;
inline constexpr float kCornerRadiusMax = 6.0f;   // clamp duro do SDF
inline constexpr std::uint32_t kBgTop = 0xFF0B0F14u;    // fundo escuro
inline constexpr std::uint32_t kBgBottom = 0xFF1C2836u; // gradiente Series
inline constexpr float kRowTitleGap = 14.0f;     // titulo acima da fileira
inline constexpr float kTileNamePad = 8.0f;      // nome dentro do tile
inline constexpr float kTileScrimH = 30.0f;      // faixa escura do nome
inline constexpr float kFocusBorderW = 3.0f;     // borda branca do foco
inline constexpr std::uint32_t kFocusBorder = 0xFFFFFFFFu;
inline constexpr float kShadowDx = 3.0f;
inline constexpr float kShadowDy = 2.0f;
inline constexpr float kMainRowBaseY = 440.0f;    // 2 fileiras cabem em 720
inline constexpr float kBlocksRowY = 660.0f;      // base da 2a fileira
inline constexpr int   kBlocksColumns = 8;        // grade da 2a fileira
inline constexpr float kFocusScaleMain = 1.25f;   // foco fileira principal
inline constexpr float kFocusScale = 1.07f;       // foco demais blocos
inline constexpr float kFocusLerp = 0.25f;        // por frame @60fps
inline constexpr float kScrollLerp = 0.20f;       // rolagem vertical
inline constexpr float kCrossfadeStep = 1.0f/14.0f; // wallpaper, por frame
inline constexpr float kZoomBase = 1.10f;         // zoom lento: 1.10+0.07*sin(t)
inline constexpr float kZoomAmp = 0.07f;
inline constexpr float kZoomRate = 0.0026167f;    // t = frames*rate (~40s)
inline constexpr float kZoomPanX = 0.6f;
inline constexpr float kZoomPanY = 0.4f;
inline constexpr int   kSlideshowFrames = 1800;
inline constexpr float kBlurCoverBrightness = 140.0f/255.0f;
inline constexpr float kBlurTapX = 0.02f;         // capa desfocada (4 taps)
inline constexpr float kBlurTapY = -0.035f;
inline constexpr float kBannerRatio = 0.18359375f; // faixa 94/512
struct Accent { std::uint32_t light; std::uint32_t dark; };
// 6 cores de destaque extraidas (ordem nome<->indice a confirmar no console)
inline constexpr Accent kAccents[6] = {
  {0xFF43943Fu,0xFF154628u},{0xFFFF4C73u,0xFF6E1027u},
  {0xFF2F8CF0u,0xFF0F3566u},{0xFFF08A1Cu,0xFF6B3A08u},
  {0xFF9A6CF6u,0xFF3B2470u},{0xFFE5343Cu,0xFF5E1014u}};
// Tela Biblioteca (foto Series360): coluna de categorias + grade
// de 6 colunas de capas retrato, foco verde da foto.
inline constexpr float kLibCatX = 56.0f;
inline constexpr float kLibCatW = 236.0f;
inline constexpr float kLibCatRowH = 37.0f;
inline constexpr float kLibGridX = 330.0f;
inline constexpr float kLibGridY = 196.0f;
inline constexpr float kLibTileW = 126.125f;
inline constexpr float kLibTileStepX = 145.125f;
inline constexpr float kLibTileH = 178.0f;   // retrato x1,41
inline constexpr float kLibTileStepY = 196.0f;
inline constexpr std::uint32_t kLibFocus = 0xFF52C234u;  // verde foto
inline constexpr std::uint32_t kLibPanel = 0xFF161E28u;
inline constexpr std::uint32_t kEmptyPanel = 0x961E1E1Eu;
} // namespace metrone::theme
