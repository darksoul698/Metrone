# Rede — download libretro e OTA (2026-12-19)

Prioridade do dono: baixar capa/fundo/descrição do libretro
direto no app (o Salvia dele não baixou arte; capa procedural era
o esperado até aqui) e destravar o OTA. Y também corrigido: na
Biblioteca e no modal, Y abre as opções retro do jogo focado,
sempre com log (`metrone: Y apertado tela=...`) e aviso na tela
quando não há jogo retro focado — Y nunca é mudo.

## Transporte HTTPS

- BearSSL vendorizado em `third_party/bearssl/` (MIT, ver
  LICENSE.txt), compilado junto do título no xsdk.
- Sockets POSIX do xsdk sobre XAM (IPv4): `getaddrinfo`,
  `socket/connect/send/recv`, timeout de 15 s.
- Certificado verificado contra raízes embutidas
  (`src/update/trust_anchors.h`, gerado com `brssl ta`:
  DigiCert Global Root G2, DigiCert Assured ID Root G2, ISRG
  Root X1/X2, USERTrust RSA, Sectigo R46, Amazon Root CA 1,
  GlobalSign R3) — cobrem GitHub e libretro. SNI ligado.
- Entropia: `XeCryptRandom` do kernel. Relógio:
  `KeQuerySystemTime` (data/hora errada no console = certificado
  recusado, com aviso no log/tela).
- Só https; redirect seguido (até 6); teto de tamanho por
  download; progresso desenhado em overlay sem travar a dash;
  falha é aviso curto, nunca tela preta.

## Download libretro

Ao gerar executável+capa (X/modal) sem arte local do Salvia, com
`retro_baixar_capas=1` (padrão desde 2026-12-19):

1. Capa `Named_Boxarts`, fundo `Named_Snaps`/`Named_Titles`,
   nomes candidatos No-Intro com variantes de região
   (USA > USA,Europe > World > Europe > Japan > Brazil).
2. Fonte primária `raw.githubusercontent.com/libretro-thumbnails`
   (o servidor `thumbnails.libretro.com` estava vazio em
   2026-12-19; fica como reserva). Symlink do repo servido como
   texto é seguido uma vez.
3. Descrição dos DATs `metadat` do libretro-database
   (developer/publisher/releaseyear/genre), cacheados por
   sistema em `cache\dat\` (~1 MB, uma vez por sistema).
4. Cache uma vez por jogo: `capas\<TitleID>.png`,
   `fundos\<TitleID>.png`, `cache\<TitleID>.txt`. Depois, offline.
5. A capa gerada usa a arte baixada com faixa+logo; a descrição
   aparece no modal do jogo. Nunca baixa ROM.

## OTA GitHub Releases

Configurações → **X** verifica, **A** baixa e confere SHA-256,
**A** de novo aplica (confirmação explícita em cada passo).
Backup `default.xex.bak`, marcador `ota_boot_pending.txt`,
rollback automático se a versão nova não abrir, `markBootOk`
após a abertura. Ver `docs/OTA.md`.

## Verificação feita fora do console

- Suíte portável completa (`tests/run.sh`), incluindo
  `tests/test_net.cpp`: parse HTTP (content-length/chunked/
  redirect/teto), candidatos/URLs libretro, DAT, download com
  mock e cache (segunda vez não baixa).
- Transporte TLS real contra servidor HTTPS local com CA
  própria: certificado verificado, redirect 302 seguido, corpo
  íntegro. (Egress direto do ambiente de build é interceptado,
  então GitHub/libretro reais não foram alcançados daqui.)
- Build xsdk PowerPC OK com BearSSL ligado no `.xex`.

## Só o console com rede prova

DNS/XAM no aparelho, certificado real do GitHub/libretro com a
data do console, download da capa do Vectorman, OTA contra a
release real e o overlay de progresso na TV. Se falhar, o
`metrone.log` diz a etapa e o erro BearSSL/HTTP.
