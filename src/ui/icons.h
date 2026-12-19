#pragma once
// Codepoints dos icones Fluent/proprios empacotados na subfonte
// de icones da fonte .bin (assets/icones/icones.json, base 0xE000).
// Desenho via drawIcon (render/text.h); sem glifo, nada aparece.
#include <cstdint>
namespace metrone::icon {
inline constexpr std::uint32_t kHome=0xE000, kHomeFilled=0xE001;
inline constexpr std::uint32_t kSearch=0xE002;
inline constexpr std::uint32_t kLibrary=0xE004, kLibraryFilled=0xE005;
inline constexpr std::uint32_t kSettings=0xE00A, kSettingsFilled=0xE00B;
inline constexpr std::uint32_t kDownload=0xE012;
inline constexpr std::uint32_t kStar=0xE014, kStarFilled=0xE015;
inline constexpr std::uint32_t kClock=0xE01C, kHistory=0xE01E;
inline constexpr std::uint32_t kPlay=0xE022, kPin=0xE024;
inline constexpr std::uint32_t kEyeOff=0xE028, kCheck=0xE02C;
inline constexpr std::uint32_t kImage=0xE03E, kTrophy=0xE044;
inline constexpr std::uint32_t kGames=0xE04E, kEdit=0xE054;
inline constexpr std::uint32_t kInfo=0xE058;
inline constexpr std::uint32_t kBtnA=0xE064, kBtnB=0xE065;
inline constexpr std::uint32_t kBtnX=0xE066, kBtnY=0xE067;
inline constexpr std::uint32_t kBtnLt=0xE06A, kBtnRt=0xE06B;
} // namespace metrone::icon
