# Assets externos — Metrone

Fonte e faixas vivem em arquivos `.bin` **fora do executável**, ao
lado dele no console. Trocar fonte ou faixa é substituir o arquivo
(FTP/pendrive), sem recompilar. Estrutura inspirada na observada no
Series360; formatos, magics e arte são próprios do Metrone — nenhum
arquivo ou asset de outro projeto é reutilizado.

## Layout no console

```
game:\default.xex
game:\config.ini
game:\assets\fontes\fontes.bin          família padrão
game:\assets\fontes\fontes_c.bin        texto compacto
game:\assets\fontes\fontes_hd.bin       atlas 150% (1080p)
game:\assets\fontes\fontes_c_hd.bin
game:\assets\fontes\fontes_alt*.bin     família alternativa (mesmos sufixos)
game:\assets\faixas\faixa_360.bin       faixa lateral da capa
game:\assets\faixas\faixa_xbla.bin
game:\assets\faixas\faixa_indie.bin
game:\assets\faixas\faixa_xbox.bin
game:\assets\faixas\faixa_homebrew.bin
game:\assets\sons\padrao\mover.wav      PCM 16-bit mono 48 kHz
game:\assets\sons\padrao\confirmar.wav
game:\assets\sons\padrao\voltar.wav
game:\capas\                            cache de capas (M3, MTBX)
game:\fundos\                           cache de fundos (M3, MTBX)
game:\cache\                            assinaturas/cache (preguiçoso)
game:\config.ini                        config única (raiz)
game:\colecoes.txt  recentes.txt  tempo.txt  pastas.txt  nomes.txt
game:\metrone.log   retorno.txt         log e marcador de retorno
```

No repositório, a mesma árvore fica em `assets/`, `capas/`, `fundos/`
na raiz. Assets de exemplo gerados por `tools/make_assets.py`:
`fontes.bin` e `fontes_c.bin` (DejaVu Sans), `fontes_alt.bin`
(Liberation Sans), as 5 faixas procedurais e os 3 sons. Variantes
`_hd`/`_c_hd` e o restante da família alternativa são geradas pelo
mesmo script quando necessário (cada fonte ~1 MB; HD ~2,1 MB).

## Configuração (`config.ini`)

| chave | valores | efeito |
|---|---|---|
| `fonte` | `padrao` \| `alternativa` | família (`fontes` vs `fontes_alt`) |
| `textocompacto` | `0` \| `1` | sufixo `_c` |
| `fonte_hd` | `0` \| `1` | sufixo `_hd`, atlas em 150% |
| `faixa` | `0` \| `1` | mostra a faixa lateral na capa |
| `faixa_variante` | `auto` \| `360` \| `xbla` \| `indie` \| `xbox` \| `homebrew` | `auto` = pela plataforma do jogo |

O caminho montado é
`assets/fontes/fontes[_alt][_c][_hd].bin` e
`assets/faixas/faixa_<variante>.bin`.

## Formato MTF1 — fonte

Inteiros **big-endian** (nativo do Xenon).

```
header 16 B:  magic "MTF1", u16 versao=1, u16 atlasW, u16 atlasH,
              u16 nSubfontes, u16 escalaPct (100 ou 150), u16 reservado
por subfonte: u16 nominal, u16 ascendente, u16 alturaLinha, u16 nGlifos
              nGlifos registros de 18 B:
                u32 codepoint, u16 x, u16 y, u16 w, u16 h,
                i16 offX, i16 offY, u16 advance
atlas:        atlasW*atlasH bytes A8 (cobertura), row-major
```

- Subfontes de texto nos nominais 11, 13, 15, 17, 20, 22, 26, 30, 32,
  44 (índices 0–9) e uma de ícones procedurais (índice 10,
  U+E700–U+E713). Charset: ASCII, Latin-1 (U+00A0–U+00FF) e
  pontuação tipográfica (– — ‘ ’ “ ” • … ™).
- `offY` é o deslocamento do topo do glifo a partir do topo da linha
  (`topo = baseline - ascendente + offY`); métricas estão na escala
  do atlas — em HD tudo é 1,5× e o render normaliza por `escalaPct`.
- Tamanho exato obrigatório: header + subfontes + atlas. Magic,
  versão, limites (atlas ≤ 4096², subfontes ≤ 32, glifos ≤ 4096) e
  retângulos dentro do atlas são validados no loader
  (`src/assets/font.cpp`).

## Formato MTBX — faixa/imagem

```
header 16 B:  magic "MTBX", u16 versao=1, u16 formato (0=ARGB, 1=DXT1),
              u16 largura, u16 altura, u32 payloadBytes
payload:      ARGB big-endian (A,R,G,B) row-major, ou blocos DXT1
              4x4 de 8 B (endpoints RGB565 big-endian + índices 2-bit)
```

Faixas padrão: 94×512 em DXT1 (~24 KB cada, contra 192 KB em ARGB).
O mesmo contêiner serve para capas/fundos do cache no M3. Loader em
`src/assets/image.cpp`, com decode DXT1→ARGB para upload/teste.

## Fallback seguro

Asset ausente, truncado ou corrompido **não derruba a dash**:

- fonte → placeholder embutido (glifos-caixa ASCII com avanços
  plausíveis; medir/desenhar continua funcionando);
- faixa → gradiente procedural gerado em código, cor da plataforma;
- o fato é registrado no log (`assets: ... usando fallback`).

## Gerar/trocar assets sem recompilar

```bash
# fonte nova a partir de qualquer TTF aberto
python3 tools/pack_font.py --font MinhaFonte.ttf \
    --out assets/fontes/fontes.bin
python3 tools/pack_font.py --font MinhaFonte.ttf \
    --out assets/fontes/fontes_c.bin --compact
python3 tools/pack_font.py --font MinhaFonte.ttf \
    --out assets/fontes/fontes_hd.bin --hd

# faixas procedurais próprias, ou a partir de arte PNG/PPM
python3 tools/pack_banner.py --all --out-dir assets/faixas
python3 tools/pack_banner.py --image arte.png \
    --out assets/faixas/faixa_360.bin

# regenerar todos os exemplos (fontes, faixas, sons)
python3 tools/make_assets.py
```

Depois é copiar o `.bin` para `game:\assets\...` no console. Sem PIL,
o empacotador de fonte gera atlas sintético de teste e avisa.

## Relação com OTA

Assets atualizam **separados do `.xex`**: uma release pode trazer só
`assets/` novo (fonte/faixas/sons) sem trocar o executável. O OTA só
troca `default.xex` e `assets\`; preserva `config.ini`, o estado
`.txt` da raiz e os caches `capas\`, `fundos\` e `cache\`
(regra testada em `otaMayReplacePath()`, ver `docs/OTA.md`). Como o
loader tem fallback, asset novo incompatível degrada para o
placeholder em vez de quebrar a dash — mas confira o hash do pacote
de assets na release do mesmo jeito que o do `.xex` (docs/OTA.md).

## O que só valida no console

Upload do atlas A8 e das faixas para a GPU Xenos (textura tiled,
fetch constant, amostragem do A8 como alpha no shader) está atrás de
`IPlatform::uploadTexture`, marcado `TODO(xsdk)`. Leitura de
`game:\assets\...` via fopen do xsdk também precisa confirmar no
hardware. Parse, métricas, fallback e decode já estão testados fora
do console (`tests/test_assets.cpp`).
