# O que aproveitar do Salvia na aba Retro (sem fork)

Inventário de 2026-12-19, pedido do dono: nomes das abas dos
cores no formato original dos consoles e demais assets/dados
reaproveitáveis sem fork e sem copiar código AGPL. Fontes: repo
público `danibiker/Salvia` somente leitura (README, `src/io/
cfgloader.cpp`, `src/const/constant.*`, `src/http/scrapper.cpp`)
e a estrutura conhecida da instalação dele
(`Hdd1:\Apps\Salvia360`: `assets/ config/ data/ plugins/ roms/
shadercache/ system/ tmp/` + ~35 cores `.xex`).

Regra: **ler da pasta dele em tempo de execução, somente leitura;
nada copiado para o repo do Metrone.** Asset que falta ou não
decodifica cai no fallback procedural da dash.

## 1. Nomes das abas (formato original do console)

O nome exato de cada aba **não está no código**: mora na
instalação. `salvia.cfg` traz `emulators=<lista na ordem das
abas>` e cada `config/<emu>.cfg` traz `name=` (nome da aba),
`system=`, `executable=` (core `.xex`, pode listar vários com
`;`), `rom_directory=`, `assets=`, `title_bkg_assets=`,
`music_file=`, `rom_extension=`, `description=`.

Implementado: na abertura, o Metrone lê `salvia.cfg` +
`config/<emu>.cfg` (com tradução `Hdd1:` → device path e
fallback de dispositivo), casa cada sistema da aba pela pasta
da ROM/executável/nome interno e usa o `name=` dele como título
da fileira. Sem config, vale a tabela de reserva em
`src/retro/systems.cpp` com os nomes do README do Salvia:

| Pasta roms/ | Aba (formato original) | Core .xex |
|---|---|---|
| nes | NES / Famicom | Nestopia.xex |
| snes | Super Nintendo / Super Famicom | Snes9x.xex |
| Genesis | Megadrive / Genesis | Genesis-Plus-GX.xex |
| megacd | Mega CD / Sega CD | Genesis-Plus-GX.xex |
| sega32x | Sega 32X | picodrive.xex |
| sms | Master System / SG-1000 | Genesis-Plus-GX.xex |
| gg | Game Gear | Genesis-Plus-GX.xex |
| gb | Game Boy / Game Boy Color | Gambatte.xex |
| gba | Game Boy Advance | mgba.xex |
| n64 | Nintendo 64 | xbox64.xex |
| virtualboy | Virtual Boy | beetle-vb.xex |
| pce | PC Engine / TurboGrafx-16 | beetle-pce.xex |
| pcecd | PC Engine CD / TurboGrafx-CD | beetle-pce.xex |
| pcfx | PC-FX / SuperGrafx | beetle-pce-fx.xex |
| psx | PlayStation | pcsxr-360.xex |
| 3do | 3DO | 3dox.xex |
| fbneo | Arcade FBNeo | mame-2003-plus.xex |
| mame2003 | M.A.M.E. | mame-2003-plus.xex |
| ngp / ngp-beetle | Neo Geo Pocket | mame-2003-plus / beetle-ngp |
| atarilynx | Atari Lynx | beetle-lynx.xex |
| atari2600 / 5200 / atari800 | Atari 2600 / 5200 / 8-bit | stella2014 / atari-800 |
| c64 | Commodore 64 | frodo-c64_sc.xex |
| amiga500 / 1200 / amigacd32 | Amiga 500 / 1200 / CD32 | puae / puae2021 |
| msx / msx2 | MSX / MSX2 / MSX2+ | mame-2003-plus / blueMSX |
| spectrum | ZX Spectrum | mame-2003-plus.xex |
| wonderswan | WonderSwan / Color | beetle-wswan.xex |
| x68000 | Sharp X68000 | px68k.xex |
| dos | MS-DOS | dosbox-pure.xex |
| scummvm | ScummVM | scummvm.xex |
| prboom / quake / cannonball | Doom / Quake / OutRun | prboom / tyrquake / cannonball |

## 2. Assets por sistema (ler da pasta dele)

Por sistema, `assets=` (ou `title_bkg_assets=`) guarda:

- `title.png` — logo/título do console exibido na aba dele;
- `background.jpg` — fundo da aba (fundo animado HLSL é outra
  opção, `animBG` no `salvia.cfg`);
- `box2d/<rom>.png`, `snap/<rom>.png`, `snaptit/<rom>.png`,
  `synopsis/` — arte e sinopse baixadas pelo scraper dele
  (ScreenScraper/TheGamesDB), **ou** tudo empacotado em
  `images.bin` quando `packedImages=yes` (padrão);
- `music_file=` por sistema; global em `assets\music\menu.mp3`.

Globais: `assets\xmb\retrosystem\png\` (ícones XMB, incl.
`input_*.png` de botões), `assets\fonts\` (fonte do menu +
reserva CJK), `assets\shaders\*.hlslp` (presets externos,
descobertos em runtime), `assets\i18n\<idioma>.ini` (pt.ini
incluído), `assets\extra\system_bios.xml`.

Implementado agora: detecção de `title.png`, `background.jpg`,
`images.bin`, `box2d/<rom>.png` → capa do jogo e
`snap/<rom>.png` → fundo, com caminho guardado e fallback
procedural. Atualização 2026-12-19: decoder PNG próprio mínimo entrou
(`src/retro/png_min.cpp`) — logo no cabeçalho da fileira, capa
box2d/cartucho no tile, miniatura do cartucho no Modal Y e
geração de capa completa no app (X). JPG (`background.jpg`) e o
pacote `images.bin` seguem só localizados. Ícones/fonte/música
dele: idem, referenciados, não desenhados/tocados ainda.

## 3. Dados do dono (somente leitura)

- `data\saves\<rom>.srm` — SRAM do jogo → selo `[save]`;
- `data\states\<rom>.state` (+ `.png` do slot) → selo
  `[state - continuar]`, base do "continuar jogando" retro;
- `data\cheats\<core libretro>\<rom>.cht` → selo `[cheats]`
  (download automático dele vem do libretro-database);
- `<rom>.opt` ao lado da ROM — opções de core por jogo →
  selo `[opcoes do core]`; camadas: padrões →
  `config\core_<core>.opt` → `<jogo>.opt`;
- `<rom>.joy` — mapeamento de joystick por jogo;
  `retropad.ini` global;
- `salvia.cfg` — shader, proporção, idioma, scraper, RA
  (usuário/senha em texto: **nunca logar nem copiar**),
  `roms_path` (`usb:\roms` varre Usb0/1/2; `Hdd:\` p/ interno);
- `menu.tmp` — última posição do menu dele (binário próprio);
- `system\` — BIOS/SBI/soundfonts; `system\salvia_crc.cache`;
- favoritos/recentes/tempo jogado: **não existem** no Salvia
  (sem busca por favorit/historial no código). Recentes e tempo
  são da dash (estado próprio do Metrone), não dele.

Implementado: selos de save/state/cheat/.opt no Modal Y.

## 4. Formato original de cada console

Tabela em `systems.cpp`: proporção, resolução típica, mídia e
botões do controle original por sistema (ex. Megadrive
`4:3 - 320x224 - cartucho - A B C X Y Z Start`; Game Boy
`10:9 - 160x144 - cartucho - A B Start Select`; PlayStation
`4:3 - 320x240 - CD - triangulo circulo X quadrado...`).
Aparece ao lado do título da fileira na aba e no cabeçalho do
Modal Y, junto dos selos. É dado de hardware, não código dele.

## O que fica para depois

1. Decodificar JPG e `images.bin` (PNG já desenha:
   title/box2d/cartucho/snap);
2. música por sistema (`music_file=`) na aba;
3. "continuar" a partir do `.state` (lançar já no slot);
4. sinopse (`synopsis/`) na tela de detalhes;
5. shaders `.hlslp` dele como opções do Modal Y (nome do
   preset já é a chave `shaderMode` do `salvia.cfg`).
