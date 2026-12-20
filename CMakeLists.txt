cmake_minimum_required(VERSION 3.25)
# Metrone (novo): SOMENTE xsdk (xenosworks/xsdk, MIT).
# Build do titulo (Linux, com xsdk ja compilado; Ninja ou Make):
#   cmake -S . -B build-xsdk -G "Unix Makefiles" \
#     -DCMAKE_TOOLCHAIN_FILE=$HOME/workspace/xsdk/cmake/xsdk.cmake
#   cmake --build build-xsdk   # -> build-xsdk/metrone.xex
# Sem a toolchain do xsdk, este CMake monta so os testes portaveis.
project(metrone C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(PORTABLE_SOURCES
  src/config/config.cpp
  src/config/layout.cpp
  src/data/catalog.cpp
  src/data/aurora_rxea.cpp src/data/aurora_import.cpp
  src/net/network.cpp src/net/http.cpp src/net/libretro.cpp
  src/update/version.cpp
  src/update/release_json.cpp
  src/update/sha256.cpp
  src/update/ota.cpp
  src/assets/font.cpp
  src/assets/image.cpp
  src/assets/assets.cpp
  src/render/quad_batcher.cpp src/render/texture_slots.cpp
  src/render/text.cpp
  src/ui/shelf.cpp
  src/ui/cover.cpp
  src/ui/grid.cpp
  src/ui/wallpaper.cpp
  src/ui/screens.cpp src/ui/library.cpp
  src/system/system_ui.cpp
  src/system/settings_menu.cpp
  src/retro/systems.cpp
  src/retro/retro.cpp
  src/retro/autoboot.cpp src/retro/retro_tab.cpp
  src/retro/library_scan.cpp src/retro/library_diag.cpp
  src/retro/library_index.cpp
  src/retro/png_min.cpp src/retro/jpeg_min.cpp src/retro/cover_gen.cpp src/retro/rom_id.cpp src/retro/cheats.cpp
  src/paths/state.cpp
  src/app/app.cpp src/app/library_screen.cpp
  src/app/library_refresh.cpp src/app/cover_choice.cpp)
add_library(metrone_core STATIC ${PORTABLE_SOURCES})
target_include_directories(metrone_core PUBLIC src)
target_compile_options(metrone_core PRIVATE -Wall -Wextra)
if(CMAKE_SYSTEM_NAME STREQUAL "Xbox360" OR DEFINED XSDK_TOOLCHAIN
   OR CMAKE_TOOLCHAIN_FILE MATCHES "xsdk")
  # Titulo .xex via xsdk (samples/template: alvo nomeia o .xex).
  file(GLOB_RECURSE BEARSSL_SOURCES third_party/bearssl/src/*.c)
  add_executable(metrone src/main.cpp src/platform/xsdk/platform_xsdk.cpp
                         src/update/https_bearssl.cpp ${BEARSSL_SOURCES})
  target_include_directories(metrone PRIVATE third_party/bearssl/inc third_party/bearssl/src)
  target_link_libraries(metrone PRIVATE metrone_core)
  target_compile_definitions(metrone PRIVATE METRONE_XSDK)
  xsdk_add_shaders(metrone shaders/quad.vert shaders/quad.frag)
  xsdk_add_xex(metrone NAME "Metrone" VERSION 0.1.0.1)
else()
  enable_testing()
  add_executable(metrone_tests tests/test_main.cpp src/net/http_stub.cpp)
  target_link_libraries(metrone_tests PRIVATE metrone_core)
  add_test(NAME metrone_tests COMMAND metrone_tests)
  add_executable(metrone_assets_tests tests/test_assets.cpp)
  target_link_libraries(metrone_assets_tests PRIVATE metrone_core)
  add_test(NAME metrone_assets_tests COMMAND metrone_assets_tests
           WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  add_executable(metrone_system_tests tests/test_system.cpp)
  target_link_libraries(metrone_system_tests PRIVATE metrone_core)
  add_test(NAME metrone_system_tests COMMAND metrone_system_tests)
  add_executable(metrone_retro_tests tests/test_retro.cpp)
  add_executable(metrone_library_scan_tests tests/test_library_scan.cpp)
  target_link_libraries(metrone_library_scan_tests PRIVATE metrone_core)
  add_test(NAME metrone_library_scan_tests COMMAND metrone_library_scan_tests)
  target_link_libraries(metrone_retro_tests PRIVATE metrone_core)
  add_test(NAME metrone_retro_tests COMMAND metrone_retro_tests)
  add_executable(metrone_update_tests tests/test_update.cpp)
  target_link_libraries(metrone_update_tests PRIVATE metrone_core)
  add_test(NAME metrone_update_tests COMMAND metrone_update_tests)
  add_executable(metrone_library_tests tests/test_library.cpp)
  target_link_libraries(metrone_library_tests PRIVATE metrone_core)
  add_test(NAME metrone_library_tests COMMAND metrone_library_tests)
  add_executable(metrone_paths_tests tests/test_paths.cpp)
  target_link_libraries(metrone_paths_tests PRIVATE metrone_core)
  add_test(NAME metrone_paths_tests COMMAND metrone_paths_tests)
endif()
