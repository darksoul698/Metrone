# Arquitetura — Metrone (novo)

## Por que recomeçar

O projeto antigo concentrou ~14.000 linhas no `main`: qualquer
alteração virava um parto e o visual não agradava. Este esqueleto
nasce com a regra inversa: arquivos pequenos, responsabilidade
única, layout como dado.

## Camadas

1. **Portável** (`theme`, `core`, `ui`, `data`, `config`, `net`,
   `assets`, `render`, `app`): C++17 contido, sem header de console. Compila e
   testa com g++ no Linux. É onde mora o visual: estante, grade
   configurável, wallpaper (zoom lento `1,10+0,07·sin(t)`, ~40 s,
   crossfade 1/14 por frame), foco 1,25/1,07 com lerp 0,25.
2. **Plataforma** (`platform/`): interface `IPlatform` — frame,
   quads, texto, controle, launch, textura. Implementação única em
   `platform/xsdk/`, somente xsdk: `xsdk_gpu_open`,
   `xsdk_present_open` 720p, resolve p/ front buffer, shaders GLSL
   via `xsdk_add_shaders`, texto da fonte .bin externa, controle via
   XAM, `xsdk_launch` para abrir jogo.
3. **Shaders** (`shaders/`): quad com SDF de canto arredondado,
   borda e blur de 4 taps; fundo procedural senoidal com vinheta.
   Reimplementados do comportamento medido, sem copiar fonte alheio.

## Layout orientado a dados

- `RowConfig`: fonte (recentes, favoritos, coleção, categoria,
  pasta, plataforma, atalhos), ordenação, limite, escala do bloco,
  espaçamento, visibilidade.
- `GridConfig`: colunas, proporção do cartão, vão, informações
  embaixo do cartão e ordem, faixa da plataforma.
- Presets: estante Series, grade densa, minimalista.
- Persistência em `config.ini` legível (editável via FTP), com
  `fileiras=` serializando o layout; parse tolerante com fallback.

## Rede (função nova)

O Series360 não configura a rede do console (confirmado na
extração: sem imports Xnp). Aqui a tela de rede é nova: modelo
validado em `src/net/` (DHCP/manual, DNS, PPPoE, Wi-Fi) e backend
via imports XAM por ordinal no xsdk —
`XnpLoadConfigParams`/`XnpSaveConfigParams`/`XnpConfig` — com backup
da configuração antes de gravar (M4). Senha de PPPoE/Wi-Fi nunca vai
para config, log ou chat.

## Limites conhecidos

- Backend xsdk ainda não compilado aqui (sem autorização p/ instalar
  a toolchain): assinaturas seguem `docs/GUIDE.md` do xsdk e os
  pontos incertos estão `TODO(xsdk)`.
- Fonte/faixas são assets externos `.bin` (MTF1/MTBX, docs/ASSETS.md)
  com fallback embutido; upload do atlas p/ GPU é `TODO(xsdk)`.
  Guia e perfil ficam para o M5.
- Medidas finas do topo/abas e ordem de enums ainda pedem captura
  no console para conferir ritmo.

## OTA

`src/update/` é módulo isolado (semver, parser de releases, SHA-256, máquina de estados, portas de rede/arquivo/launch). Ver `docs/OTA.md`.
