# Metrone — dashboard Xbox 360

Projeto **novo, do zero**, nome decidido pelo dono em 2026-12-16.
Não usa código nem visual do repositório antigo `darksoul698/Metro720`
(visual rejeitado; `main` com ~14 mil linhas). Ideias/arquitetura
daquele projeto foram liberadas pelo dono em 2026-12-19 e estão
avaliadas item a item em `docs/IDEIAS-METRO720.md`.

Base visual: camada visual do Series360, reimplementada a partir de
medidas/comportamento extraídos (estante estilo Xbox Series S/X,
wallpaper com movimento, grades totalmente configuráveis). Nenhum
código ou asset do Series360 é reutilizado.

**Toolchain: somente [xsdk](https://github.com/xenosworks/xsdk)**
(MIT, GCC próprio, GPU Xenos direta, imports kernel/XAM por ordinal,
ELF→XEX2). Nada de XDK oficial, VS2010, D3D9 ou XUI.

## Regras de arquitetura (o motivo do recomeço)

- `src/main.cpp` com no máximo ~150 linhas: só inicializa e roda o loop.
- Nenhum arquivo acima de ~600 linhas (`tools/check_sizes.sh` confere).
- Um módulo por responsabilidade, interface `.h` enxuta.
- Lógica portável (layout, animação, config, catálogo) separada da
  plataforma; só `src/platform/xsdk/` conhece o xsdk.
- Constantes visuais num único lugar: `src/theme/theme.h`.
- Layout orientado a dados: fileira/grade são configuração, não código.

## Estrutura

```
src/main.cpp            entrada enxuta
src/theme/              constantes visuais extraídas
src/core/               geometria e animação (lerp)
src/platform/           interface do console + implementação xsdk
src/render/             batcher de quads (SDF/borda/blur no shader)
src/ui/                 estante, grade configurável, wallpaper, telas
src/data/               catálogo, seleção de fileiras, Aurora RXEA (leitura)
src/config/             config.ini, layout serializado, presets
src/net/                modelo da tela de rede (Xnp via xsdk, M4)
src/assets/             fonte/faixas .bin externos, fallback (docs/ASSETS.md)
src/update/             OTA via GitHub Releases + BearSSL (docs/OTA.md)
src/system/             telas originais via XAM, estagio 2 (docs/XAM-CONFIG.md)
src/retro/              retrogames na biblioteca, libretro (docs/RETRO.md)
src/paths/              layout da pasta, estado .txt, importador Series360
src/app/                estado, navegação e loop
shaders/                GLSL p/ xsdk (quad.vert/frag, bg.frag)
assets/                 fontes/faixas/icones/sons (OTA pode trocar)
capas/ fundos/ cache/   cache por TitleID (OTA nunca apaga)
config.ini + *.txt      estado legivel na raiz (colecoes/recentes/...)
tools/                  pack_font/pack_banner/make_assets/check_sizes
tests/                  testes da lógica portável (g++ no Linux)
```

## Layout no console

Pasta única autossuficiente (ex. `Hdd1:\apps\Metrone\`), adotada do
mapeamento em `docs/ESTRUTURA-SERIES360.md`: `default.xex`,
`config.ini` e estado `.txt` legível na raiz (`colecoes.txt`,
`recentes.txt`, `tempo.txt`, `pastas.txt`, `nomes.txt` — criados só
quando a função é usada), `assets\fontes|faixas|icones|sons`
substituíveis pelo OTA e cache `capas\`/`fundos\`/`cache\` que o OTA
nunca apaga. Sem segredo em texto puro. Importador opcional
somente-leitura do Series360: `importar_series360=<pasta>` no
`config.ini` (vazio = desligado) mescla coleções/recentes/tempo/
pastas/nomes e chaves equivalentes, sem escrever na pasta dele e sem
importar capas/fundos/assets dele.

## Compilar

Pré-requisito: xsdk compilado conforme o `GETTING_STARTED.md` dele
(toolchain GCC 15.3 em `~/xsdk-gcc`, `libxsdk.a`, glslang-xenon em
`~/xsdk-gcc/bin/glslang`). Build validado em 2026-12-16 nesta
máquina (sem Ninja: Make; dependências gmp/mpfr/mpc/m4 compiladas
localmente em `~/workspace/xsdk-deps`, sem pacote de sistema):

```bash
# toolchain (uma vez; ~1 h nesta VM de 4 núcleos)
cd ~/workspace/xsdk && PREFIX=$HOME/xsdk-gcc WORK=$HOME/xsdk-gcc-work \
  JOBS=4 bash tools/toolchain/build.sh
make -j4   # libxsdk.a + xsdk_test.xex
# título .xex
cd ~/workspace/metrone
cmake -S . -B build-xsdk -G "Unix Makefiles" \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/workspace/xsdk/cmake/xsdk.cmake \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build-xsdk -j4   # -> build-xsdk/metrone.xex (XEX2)
```

Binários gerados (`.xex`, `assets/**/*.bin`, sons e prévias) não ficam no repositório: são regeneráveis pelas ferramentas em `tools/` e o `.xex` publicado vai como asset da release do GitHub (OTA).

Pacote de teste em `dist/` (`default.xex` + assets +
`LEIA-ME-TESTE.txt`): copiar para pasta própria no console e
lançar pelo Aurora/XeXMenu, sem tocar no `launch.ini`.

Teste rápido sem console: Xenia Canary roda o `.xex` como smoke test
(crash/tela), mas não substitui o console RGH/JTAG — GPU, guia,
perfil e rede só validam no hardware.

Testes da lógica portável, sem xsdk:

```bash
tests/run.sh          # g++ direto
# ou: cmake -S . -B build-host && cmake --build build-host && ctest --test-dir build-host
tools/check_sizes.sh  # main pequeno, arquivos pequenos
```

## Roadmap

- **M1** — tela com wallpaper animado (zoom lento + crossfade) e uma
  fileira navegável com dados falsos. *(compilado com xsdk em
  2026-12-16: `metrone.xex` XEX2 gerado; falta rodar no console e
  ajustar o visual)*
- **M1.5** — OTA via GitHub Releases com BearSSL: publica release,
  console baixa, confere SHA-256, troca com backup/rollback e
  relança. Logo após a primeira tela, porque acelera todo o teste
  seguinte. *(lógica pronta e testada; falta HTTPS real via xsdk)*
- **Estágio 2** (após M1/M1.5) — chamar telas originais do console
  via XAM em vez de reimplementar sistema: signin, teclado e
  message box (ordinais confirmados na extração), seletor de
  dispositivo e saída para a dash original/Configurações do
  console (sem rota direta conhecida; volta via DashLaunch).
  Amigos/conquistas/gamercard só se validarem no console — sem
  promessa. Esqueleto pronto (`src/system/`, stub que falha
  fechado); desenho e confiança por tela em `docs/XAM-CONFIG.md`.
- **M2** — biblioteca com grade totalmente configurável + Personalizar
  (fileiras mostrar/esconder, subir/descer, presets).
- **M3** — dados reais: varredura de jogos, capas/fundos, cache
  próprio, leitura somente leitura do Aurora (RXEA), launch de título.
- **M3.5** — retrogames na biblioteca: cada ROM como jogo nas
  fileiras/grade/busca, coleções por sistema, capa/fundo do cache
  libretro-thumbnails, comando RetroArch `-L <core> <rom>` e
  marcador de retorno. *(lógica pronta e testada; lançamento no
  360 depende de validar como passar comando ao .xex — launch
  data, arquivo de comando/autoboot ou core como título — e quais
  cores existem na build antiga do RetroArch 360; sem promessa de
  core, nenhuma ROM incluída. Ver `docs/RETRO.md`.)*
- **M4** — configurações completas + tela de rede nova
  (`XnpLoadConfigParams`/`XnpSaveConfigParams`/`XnpConfig`, Wi-Fi,
  PPPoE, teste de conexão) e FTP.
- **M5** — guia, perfil, polimento e proteção de tela.

Assets externos: fonte e faixas em `.bin` fora do executável
(formatos próprios MTF1/MTBX, variantes compacta/HD/alternativa,
fallback embutido), gerados por `tools/` e trocáveis sem recompilar
— ver `docs/ASSETS.md`.

## Estado honesto

A lógica portável compila e passa nos testes com g++ no Linux.
Em 2026-12-16, com autorização do dono, a toolchain do xsdk foi
compilada nesta máquina, um sample do xsdk gerou `.xex` e o
Metrone compilou de ponta a ponta: `build-xsdk/metrone.xex`
(1.662.976 bytes, magic XEX2). A camada `platform/xsdk` usa as
APIs reais (GPU/present 720p, shaders GLSL, textura tiled A8/ARGB,
controle XAM, launch). **Ainda não rodou em console nem Xenia** —
visual, ritmo e leitura de assets só o hardware confirma; o log
`metrone.log` ao lado do `.xex` é o retorno esperado do teste.
