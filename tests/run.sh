#!/bin/sh
# Testes portaveis sem xsdk: g++ direto, sem instalar nada.
set -e
cd "$(dirname "$0")/.."
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_main.cpp \
  src/config/config.cpp src/config/layout.cpp \
  src/data/catalog.cpp src/data/aurora_rxea.cpp src/data/aurora_import.cpp \
  src/net/network.cpp src/net/http.cpp src/net/libretro.cpp src/net/http_stub.cpp src/update/version.cpp src/update/release_json.cpp \
  src/update/sha256.cpp src/update/ota.cpp src/assets/font.cpp \
  src/assets/image.cpp src/assets/assets.cpp src/render/quad_batcher.cpp src/render/texture_slots.cpp \
  src/render/text.cpp \
  src/ui/shelf.cpp src/ui/cover.cpp src/ui/grid.cpp src/ui/wallpaper.cpp \
  src/ui/screens.cpp src/ui/library.cpp src/system/system_ui.cpp \
  src/system/settings_menu.cpp src/retro/systems.cpp \
  src/retro/retro.cpp src/retro/autoboot.cpp src/retro/retro_tab.cpp src/retro/library_scan.cpp src/retro/library_diag.cpp src/retro/library_index.cpp src/retro/png_min.cpp src/retro/jpeg_min.cpp src/retro/cover_gen.cpp src/retro/rom_id.cpp src/retro/cheats.cpp src/paths/state.cpp src/app/app.cpp src/app/library_screen.cpp src/app/library_refresh.cpp src/app/cover_choice.cpp \
  -o /tmp/metrone_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_update.cpp \
  src/config/config.cpp src/config/layout.cpp \
  src/update/version.cpp src/update/release_json.cpp \
  src/update/sha256.cpp src/update/ota.cpp \
  -o /tmp/metrone_update_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_assets.cpp \
  src/config/config.cpp src/config/layout.cpp \
  src/assets/font.cpp src/assets/image.cpp src/assets/assets.cpp \
  src/render/quad_batcher.cpp src/render/texture_slots.cpp src/render/text.cpp \
  -o /tmp/metrone_assets_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_system.cpp \
  src/system/system_ui.cpp src/system/settings_menu.cpp \
  src/ui/screens.cpp src/ui/library.cpp src/ui/grid.cpp \
  -o /tmp/metrone_system_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_retro.cpp \
  src/config/config.cpp src/config/layout.cpp src/data/catalog.cpp \
  src/retro/systems.cpp src/retro/retro.cpp src/retro/autoboot.cpp src/retro/retro_tab.cpp src/retro/library_scan.cpp src/retro/library_diag.cpp src/retro/library_index.cpp src/retro/png_min.cpp src/retro/jpeg_min.cpp src/retro/cover_gen.cpp src/retro/rom_id.cpp src/retro/cheats.cpp \
  src/paths/state.cpp src/ui/screens.cpp src/ui/library.cpp src/ui/grid.cpp \
  src/system/settings_menu.cpp \
  -o /tmp/metrone_retro_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_paths.cpp \
  src/config/config.cpp src/config/layout.cpp \
  src/data/catalog.cpp src/paths/state.cpp \
  -o /tmp/metrone_paths_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_library.cpp \
  src/config/config.cpp src/config/layout.cpp src/data/catalog.cpp \
  src/ui/library.cpp src/retro/systems.cpp src/retro/retro.cpp \
  src/retro/autoboot.cpp src/retro/retro_tab.cpp \
  src/retro/png_min.cpp src/retro/jpeg_min.cpp src/retro/cover_gen.cpp src/retro/rom_id.cpp src/retro/cheats.cpp src/paths/state.cpp \
  -o /tmp/metrone_library_tests
/tmp/metrone_library_tests
/tmp/metrone_paths_tests
/tmp/metrone_tests
/tmp/metrone_update_tests
/tmp/metrone_assets_tests
/tmp/metrone_system_tests
/tmp/metrone_retro_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_paths.cpp \
  src/config/config.cpp src/config/layout.cpp \
  src/data/catalog.cpp src/paths/state.cpp \
  -o /tmp/metrone_paths_tests
/tmp/metrone_paths_tests

g++ -std=c++17 -Wall -Wextra -Isrc tests/test_net.cpp \
  src/config/config.cpp src/config/layout.cpp src/data/catalog.cpp \
  src/net/http.cpp src/net/libretro.cpp src/retro/systems.cpp \
  src/retro/retro.cpp src/retro/autoboot.cpp src/retro/retro_tab.cpp src/retro/library_scan.cpp src/retro/library_diag.cpp src/retro/library_index.cpp \
  src/retro/png_min.cpp src/retro/jpeg_min.cpp src/retro/cover_gen.cpp src/retro/rom_id.cpp src/retro/cheats.cpp src/paths/state.cpp \
  src/ui/screens.cpp src/ui/library.cpp src/ui/grid.cpp \
  src/system/settings_menu.cpp \
  -o /tmp/metrone_net_tests
/tmp/metrone_net_tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_library_scan.cpp \
  src/net/http.cpp src/net/libretro.cpp src/config/config.cpp src/config/layout.cpp src/data/catalog.cpp \
  src/retro/systems.cpp src/retro/retro.cpp src/retro/autoboot.cpp src/retro/retro_tab.cpp src/retro/library_scan.cpp src/retro/library_diag.cpp src/retro/library_index.cpp \
  src/retro/png_min.cpp src/retro/jpeg_min.cpp src/retro/cover_gen.cpp src/retro/rom_id.cpp src/retro/cheats.cpp src/paths/state.cpp \
  -o /tmp/metrone_library_scan_tests
/tmp/metrone_library_scan_tests
