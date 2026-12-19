# third_party

## BearSSL (vendorizado em 2026-12-19)

TLS do OTA e do download libretro (`src/update/https_bearssl.cpp`,
`docs/REDE.md`). Licença MIT em `bearssl/LICENSE.txt`; código em
`bearssl/src` + `bearssl/inc`, compilado junto do título pelo
CMake do xsdk. Raízes embutidas em `src/update/trust_anchors.h`
(geradas com a ferramenta `brssl ta` do próprio BearSSL).
