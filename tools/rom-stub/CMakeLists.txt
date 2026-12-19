cmake_minimum_required(VERSION 3.25)
# Stub .xex-por-ROM (xsdk). Build:
#   cmake -S tools/rom-stub -B build-rom-stub -G "Unix Makefiles" \
#     -DCMAKE_TOOLCHAIN_FILE=$HOME/workspace/xsdk/cmake/xsdk.cmake
#   cmake --build build-rom-stub   # -> build-rom-stub/rom-stub.xex
project(rom_stub C)
add_executable(rom-stub main.c)
# TITLE_ID base; o gerador remenda o execution info por jogo
# (tools/gerar_rom_xex.py: patch_title_id) e recalcula o digest.
# Sem NAME: recurso de nome embutiria o TitleID base no texto.
xsdk_add_xex(rom-stub TITLE_ID 0x4D54524F VERSION 0.1.0.1)
