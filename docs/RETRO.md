# Retrogames na biblioteca (libretro/RetroArch)

Cada ROM aparece como um jogo normal do Metrone — na estante, na
grade configurável, nas coleções por sistema e na busca — e ao
abrir, o Metrone chama o RetroArch com o core libretro do sistema.
**Nenhuma ROM, core ou thumbnail acompanha o Metrone**: os arquivos
são do dono, colocados nas pastas abaixo (FTP/USB).

## Estrutura no console

Base configurável (`retro_pasta_base`, padrão `game:/retro`):

```
game:/retro/
  retroarch.xex            (retro_retroarch; build 360 do RetroArch)
  retroarch.cfg            (opcional, passado com --config)
  roms/
    nes/  snes/  genesis/  sms/  gb/  gba/
    pce/  neogeo/  arcade/  ps1/  n64/
  cores/
    fceumm_libretro.xex  snes9x_libretro.xex  ...
  thumbnails/              (convencao libretro-thumbnails)
    Nintendo - Super Nintendo Entertainment System/
      Named_Boxarts/Super Mario World (USA).png
      Named_Snaps/...      (fundo/screenshot, opcional)
      Named_Titles/...     (tela de titulo, opcional)
```

O scanner varre `roms/<sistema>/` (um nível de subpasta), ignora
lixo (`.txt`, `.png`, `.srm`, BIOS `[BIOS]...`), deduplica
`.cue`+`.bin` do mesmo jogo e ordena por nome. O título sai limpo
do nome do arquivo: `Super Mario World (USA) [!].sfc` vira
"Super Mario World" (`(Disc 1)` é mantido). A pasta decide o
sistema — `.zip`/`.bin` sozinhos são ambíguos.

## Sistemas e cores padrão

| id | sistema | core padrão | extensões |
|---|---|---|---|
| nes | NES | fceumm | nes zip 7z |
| snes | Super Nintendo | snes9x | sfc smc zip 7z |
| genesis | Mega Drive | genesis_plus_gx | md gen smd bin zip 7z |
| sms | Master System | genesis_plus_gx | sms gg zip 7z |
| gb | Game Boy / Color | gambatte | gb gbc zip 7z |
| gba | Game Boy Advance | mgba | gba zip 7z |
| pce | PC Engine | mednafen_pce_fast | pce zip 7z |
| neogeo | Neo Geo | fbneo | zip 7z |
| arcade | Arcade | fbneo | zip 7z |
| ps1 | PlayStation | pcsx_rearmed | cue chd pbp iso m3u bin |
| n64 | Nintendo 64 | mupen64plus_next | n64 z64 v64 zip 7z |

Core é arquivo `cores/<nome>_libretro.xex`, trocável por sistema:
`retro_core_snes=snes9x2005_libretro.xex` (ou caminho completo).
**Limite honesto:** o RetroArch do Xbox 360 é build antiga; nem
todo core da tabela existe para 360, e PS1/N64 são pesados para o
hardware. A tabela é o ponto de partida usual do libretro — quais
cores realmente rodam só valida no console, um por um. Core que
não existir não derruba a dash: o lançamento falha e volta.

## Capas e fundos (assets libretro)

Capa/fundo vêm do cache local em `thumbnails/` na convenção
libretro-thumbnails: `Named_Boxarts/<nome da ROM>.png` (nome
original do arquivo, com região), `Named_Snaps/` para fundo.
Sem capa, o bloco usa fallback procedural: cor do sistema +
inicial do título, com a faixa lateral de `assets/faixas/`
(variante homebrew). **Nada é baixado sozinho**:
`retro_baixar_capas=0` é o padrão; ligar é decisão do dono, e o
download em si ainda não está implementado (só a chave).

## Lançamento e retorno

Comando montado (`buildRetroCommand`, testado):

```
game:/retro/retroarch.xex -L game:/retro/cores/snes9x_libretro.xex \
  [--config game:/retro/retroarch.cfg] "game:/retro/roms/snes/....sfc"
```

**Incerteza central — `TODO(xsdk)`:** passar argumento ao lançar
um `.xex` no 360 não é confirmado. `XLaunchNewImage`/launch data
não tem argv padrão documentado, e o xsdk ainda não foi compilado
aqui. Rotas a validar no console, nesta ordem:

1. **Launch data**: gravar o comando na launch data do título e
   lançar o RetroArch; só funciona se a build 360 dele ler isso.
2. **Arquivo de comando/autoboot**: escrever um arquivo que o
   RetroArch 360 leia na abertura (config com `libretro_path` +
   conteúdo, ou playlist/autoboot se a build suportar) e lançar o
   `.xex` puro. É a rota mais provável de funcionar sem argv.
3. **Core como título**: alguns cores 360 são `.xex` próprios;
   lançar o core direto com a ROM em arquivo de comando ao lado.

Antes de sair, o Metrone grava o marcador de retorno
(`game:/retorno.txt`: tela/fileira/foco/sistema, mesmo espírito do
estágio XAM); ao voltar (sair do RetroArch cai no DashLaunch, que
aponta para o Metrone), a tela é restaurada onde estava.

## Config (`config.ini`)

```
retro_ativado=1
retro_pasta_base=game:/retro
retro_retroarch=game:/retro/retroarch.xex
retro_baixar_capas=0
retro_core_snes=snes9x2005_libretro.xex
```

Coleções automáticas na home: fileira "Retrogames" com tudo e uma
por sistema com ROM (`collection:retro`, `collection:retro:snes`),
usáveis em qualquer fileira/grade configurável.
