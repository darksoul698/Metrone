cmake_minimum_required(VERSION 3.25)
# Salvia Config (xsdk). Build:
#   cmake -S tools/salvia-config -B build-salvia-config \
#     -G "Unix Makefiles" \
#     -DCMAKE_TOOLCHAIN_FILE=$HOME/workspace/xsdk/cmake/xsdk.cmake
#   cmake --build build-salvia-config
project(salvia_config C CXX)
set(CMAKE_CXX_STANDARD 17)
# Capa no console: mesmo modulo do Metrone (PNG proprio +
# compositor faixa/logo + S3DV), API C.
add_executable(salvia-config main.c
  ../../src/retro/png_min.cpp ../../src/retro/cover_gen.cpp)
target_include_directories(salvia-config PRIVATE ../../src)
xsdk_add_xex(salvia-config TITLE_ID 0x4D545343 VERSION 0.1.0.1
             NAME "Salvia Config")
