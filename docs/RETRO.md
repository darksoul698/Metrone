# Retrogames na biblioteca: autoboot Salvia + Modal Y

Cada ROM aparece como um jogo normal do Metrone — na estante, na
grade configurável, nas coleções por sistema e na busca. O desenho
de lançamento é o do projeto antigo do dono (Metro720), incorporado
em 2026-12-19, fundido com o stub .xex-por-ROM: **um contrato único,
`autoboot.ini`, vale para a dash e para o jogo solto em qualquer
dash**.

Nenhuma ROM, core ou thumbnail acompanha o Metrone: os arquivos são
do dono. Tradução é patch (IPS/BPS/UPS/PPF) referenciado e casado
por CRC — nunca ROM baixada ou distribuída.

## Caminhos: alias Aurora x device path (bug real 2026-12-19)

`Hdd1:\`/`Usb0:\` sao aliases do Aurora/DashLaunch e **nao
resolvem** no xsdk/kernel (drives do xsdk: `hdd:`, `usb0:`...);
passar `Hdd1:\...` ao `NtCreateFile` devolve `0xC000003A`.
Stub, Metrone e Salvia Config traduzem antes de abrir/lancar:
`Hdd1:\` -> `\Device\Harddisk0\Partition1\`,
`Usb0:\` -> `\Device\Mass0\`, `Usb1:` -> `Mass1`,
`Usb2:` -> `Mass2`, e tentam os outros dispositivos com o mesmo
resto do caminho se o primeiro nao existir (Salvia no externo,
config dizendo Hdd1, ou o contrario). `autoboot.ini` e gravado ao
lado do runner encontrado. Launch data e o conteudo do autoboot
vao no formato que o **Salvia** monta (`Launcher::initDrives` no
codigo publico): `Hdd:\`, `Usb0:\`, `Usb1:\`, `Usb2:\` --
**nunca `Hdd1:`**, que ele nao monta. Era o segundo bug real de
2026-12-19: Vectorman.SMD abria normal no menu do Salvia, mas via
stub com launch data `Hdd1:\...` o core dizia "nao foi possivel
descompactar a rom" (nao abria o arquivo; nao era o formato SMD).
O menu monta `game:\roms\...` a partir da pasta do core. No
`stub.log`: `runner resolvido: \Device\... (salvia Hdd:\...)`,
idem `rom`, e `launch data (formato Salvia): Hdd:\...`; se nada
abrir, lista todos os caminhos tentados. `rom.txt`/config do dono
continuam aceitando `Hdd1:` na entrada, sem edicao.


## O contrato autoboot.ini

Apertar **A** na capa retro no Metrone grava
`game:/Cores/autoboot.ini` e dispara `xsdk_launch()` no runner do
sistema. O stub por ROM (`tools/rom-stub`, gerado pelo PC ou pelo
Salvia Config no console) faz **exatamente o mesmo** a partir do
`rom.txt` ao lado dele — por isso o jogo abre solto de Aurora,
Series360, XeXMenu ou Metrone, com nome/capa/descrição próprios
(TitleID único, arte Series360/Aurora: `docs/SALVIA-XEX-POR-ROM.md`).

```ini
# Metrone autoboot: contrato dash/stub -> runner Salvia.
versao=1
rom=Usb0:\roms\genesis\Sonic.md
sistema=genesis
runner=Hdd1:\Apps\Salvia360\Genesis-Plus-GX.xex
retorno=Hdd1:\Apps\Metrone\default.xex
atalho_opcoes=select+y
atalho_sair=back+start
shader=1
proporcao=2
colunas_wide=20
overclock=100
fastboot=0
patch=game:/patches/sonic.ips
patch_crc32=1234ABCD
patch_idioma=pt-BR
patch_modo=0
controle=0
msu1=0
ra=1
```

Runner por sistema (configurável, `retro_runner_<sistema>`), nomes
exatos da pasta `Hdd1:\Apps\Salvia360` do dono (foto 2026-12-19;
FATX ignora caixa, mas o nome exato elimina dúvida):
NES `Nestopia.xex`, SNES `Snes9x.xex` (alt. `Snes9x2010.xex`),
Mega Drive/SMS `Genesis-Plus-GX.xex`, GB/GBC `Gambatte.xex`,
GBA `mgba.xex`, PC Engine `beetle-pce.xex`, PS1 `pcsxr-360.xex`,
N64 `xbox64.xex`, Arcade/Neo Geo `mame-2003-plus.xex` (não há
`fbneo.xex` na pasta dele). Todos em `retro_cores_pasta`
(padrão `Hdd1:/Apps/Salvia360`, onde mora o `autoboot.ini`).

### O que exige patch no core vs o que funciona hoje

| | Sem patch (hoje) | Com patch curto no core |
|---|---|---|
| Abrir direto no jogo | **Sim**: launch data nativa do Salvia = caminho da ROM (o stub e a dash sempre mandam) | Sim, pelo `autoboot.ini` |
| Shader/controle por jogo | Valem pelo `.cfg`/`.opt` que a dash grava antes do boot | Core lê do `autoboot.ini` e aplica |
| Pular menu do Salvia | Já pula no lançamento direto | Pula sempre, mesmo sem launch data |
| Sair (Back+Start) | Cai na **dash padrão do DashLaunch** | Devolve para o campo `retorno=` (dash de origem) em ~1,6 s |
| Menu rápido no jogo | SELECT+Y (código público) | Atalho do campo `atalho_opcoes=` |

Ou seja: **abrir solto em qualquer dash já funciona sem patch** —
o `autoboot.ini` é gravado mesmo assim, pronto para o core
patcheado, e `retro_modo=launchdata` desliga a gravação para quem
não quer o arquivo. O que só o patch entrega é o retorno para a
dash de origem e aplicar shader/controle vindos do arquivo.

**Patch e licença:** o Salvia é AGPL-3.0. Um core patcheado
distribuído em binário obriga publicar o fonte do fork. Os caminhos
limpos são: propor o autoboot upstream ao Salvia (é o desenho
preferido — todo mundo ganha), ou o dono compilar o patch para uso
próprio. O Metrone não embute nem distribui código do Salvia; o
diff conceitual abaixo é pseudocódigo nosso, para ele aplicar:

```c
// main() do runner/core, antes de abrir o menu (~15 linhas):
if (ler_ini("game:\\Cores\\autoboot.ini", &ab) && existe(ab.rom)) {
    aplicar_shader(ab.shader);
    aplicar_controle(ab.controle);
    aplicar_patch_se_crc_confere(ab.patch, ab.patch_crc32);
    carregar_jogo(ab.rom);            // tela cheia, sem menu
    ao_sair_back_start: lancar(ab.retorno);
} else {
    menu_normal_do_salvia();          // sem autoboot, nada muda
}
```

Apagar o `autoboot.ini` volta o runner ao comportamento normal —
o contrato é opt-in por arquivo, nunca uma trava.

### Divergência de atalho: SELECT+Y vs Back+Y

A pesquisa no código público do Salvia achou **SELECT+Y** abrindo o
overlay de opções (SELECT+START sai para a seleção). O desenho do
projeto antigo do dono usa **Back+Y** para o menu rápido e
**Back+Start** para sair devolvendo à dash. Não afirmamos um dos
dois errado: pode ser build/patch dele, remapeamento ou memória de
outro frontend. Por isso o atalho é **configurável**
(`retro_atalho_opcoes=`, `retro_atalho_sair=` no `config.ini`,
campos `atalho_opcoes=`/`atalho_sair=` no `autoboot.ini`/`rom.txt`),
padrão `select+y`/`back+start`, e o core patcheado honra o campo.

## Modal Y: melhorias antes de iniciar

**Y** na capa retro abre o Modal de Detalhes/Melhorias no Metrone.
As escolhas gravam no `retro.cache` da dash (opções por ROM) e são
espelhadas nos arquivos do Salvia antes do boot (`salvia.cfg`:
`shaderMode`, proporção, perfil de controle, conquistas; `<jogo>.opt`:
opções do core). No stub solto, as mesmas opções vão pré-gravadas
no `rom.txt` pelo gerador — o Modal é a tela, o contrato é o mesmo.

- **Estilo visual / shaders**: Pixel Puro, Integer Scaling,
  Upscale HD (5xBR, xBR, HQ2x–4x), TV de tubo/portátil
  (CRT-Lottes, CRT-EasyMode, Scanlines, LCD3x). Portátil nasce
  LCD3x, arcade CRT, PS1/N64 upscale.
- **Proporção e widescreen 16:9 real**: 4:3 original vs 16:9.
  Mega Drive (Genesis Plus GX Wide): colunas extras ajustáveis por
  jogo. PS1/N64: hack 16:9 3D, overclock de CPU e fast boot.
  Campo que não se aplica ao sistema nem aparece — e é clampado
  na serialização, nunca vaza para outro sistema.
- **Traduções PT-BR e patches** (.ips/.bps/.ups/.ppf): selo
  `[PT-BR Disponível]` só quando o CRC32 da ROM confere com o CRC
  da base do patch (anti-tela-preta; sem CRC, sem selo e sem
  aplicar no escuro). Modo automático, softpatch em RAM onde o
  core suporta (FBNeo: IPS em runtime, sem alterar a ROM) ou
  aplicador embutido na dash (zlib) gerando cópia local da ROM do
  dono com aprovação — original intacto. **Limite honesto:** o
  aplicador em C na dash ainda não foi implementado; hoje o patch
  é referenciado no `autoboot.ini`/`.opt` e quem aplica é o core.
- **Perfis de controle e pistola**: padrão, GunCon, Zapper,
  Super Scope, Light Phaser, mouse USB (`hidmouse.xex`, plugin
  DashLaunch + kernel 17559 — precisa estar no `launch.ini`).
- **MSU-1 (SNES)**: `.msu` + `.pcm` ao lado da ROM são detectados
  no scanner, ganham selo `[MSU-1]` na capa e os arquivos
  auxiliares (`.msu/.pcm/.ips/.bps/.ups/.ppf/.opt`) somem da
  biblioteca — não são jogos.
- **RetroAchievements, login único**: usuário/token configurados
  uma vez no `config.ini` da dash (`ra_usuario=`, `ra_token=`) e
  injetados no `salvia.cfg` antes do boot; por jogo, liga/desliga
  no Modal. **Aviso:** o token mora em texto no `config.ini` do
  console (como moraria no `salvia.cfg`) — nunca vai para log
  (só mascarado `********`), repo ou pacote; prefira token
  revogável a senha da conta.

Durante a partida, o atalho de opções continua abrindo o menu
rápido do Salvia (options, cheats, troca de disco) — o Modal Y é
para não precisar dele antes de jogar.

### Modal de trapaças (cheats traduzidos)

No modal completo do jogo (X na Biblioteca), a opção **Trapaças
(cheats)** abre a lista do arquivo que o Salvia baixa:
`data/cheats/<core libretro>/<nome da ROM>.cht`, formato padrão
RetroArch (`cheatN_desc`, `cheatN_code`, `cheatN_enable`; variantes
RA-handled com `address`/`value` também são lidas). A descrição é
traduzida para português por dicionário local dos termos comuns
(infinite health → vida infinita, invincibility → invencibilidade,
level select → selecionar fase...); sem tradução conhecida, mostra
o original. **A** liga/desliga gravando `cheatN_enable` no próprio
`.cht`, preservando todas as outras linhas. Sem `.cht`, o modal
mostra o caminho esperado e como baixar no Salvia (menu Cheats >
Download cheats). **Limite honesto:** o README do Salvia diz que as
trapaças começam desligadas a cada carga do jogo; o estado fica
gravado no arquivo no formato padrão, mas se a build dele zerar na
abertura, é ligar de novo no menu do jogo — só o console prova.

## Gerar executáveis: PC ou dentro do próprio config

O mesmo jogo solto pode nascer em dois lugares, mesmo formato:

- **No PC** (`tools/gerar_rom_xex.py`): varre `roms/<sistema>/`,
  gera `Retro/<Sistema>/<Nome do Jogo>/default.xex` (stub com
  TitleID remendado) + `rom.txt` com runner/retorno/melhorias, e
  com `--series360` capa/fundo `.bin`, coleções e descrição
  Aurora. Idempotente, `--dry-run`, nenhuma ROM copiada.
- **No console** (Salvia Config, `tools/salvia-config`): ação
  **X — Gerar executáveis** sobre a fila aprovada (Y aprova item a
  item; sem aprovação, gera o focado). Identidade vem da fila
  gerada no PC com identificação pelo conteúdo/CRC
  (`biblioteca.txt` v2: sistema, nome, arquivo, CRC). Cria a mesma
  pasta `Retro/<Sistema>/<Nome>/`, copia o stub template ao lado
  (`rom-stub.xex`, configurável em `salvia-config.ini`), remenda o
  TitleID **no console** (FNV igual ao PC, tabela `titleids.txt`
  anti-colisão, digest SHA-1 recalculado) e grava o `rom.txt`.
  Idempotente: não sobrescreve `rom.txt` editado nem
  `default.xex` existente.

Limites da geração no console: escrever em Hdd/Usb depende dos
caminhos em `salvia-config.ini` (`retro_console=`, `roms_console=`,
`cores_console=`, `retorno=`); capa/descrição Series360/Aurora
ainda são geradas no PC (arte DXT1 e descrição são pesadas para o
360 nesta fase) — roadmap: gerar capa procedural no console e
descrição via Lua do Aurora a partir da fila. Teste: gerar 1 jogo
pelo X, abrir solto pelo Aurora/Series360, conferir nome/capa e
abertura direta; gerar de novo e conferir que nada foi sobrescrito.

## Estrutura no console

```
Hdd1:/Apps/Salvia360/
  Nestopia.xex  Snes9x.xex  Genesis-Plus-GX.xex  Gambatte.xex
  mgba.xex  beetle-pce.xex  pcsxr-360.xex  xbox64.xex
  mame-2003-plus.xex  default.xex (frontend)
  autoboot.ini            (gravado a cada lançamento)
  salvia.cfg              (espelho shader/controle/RA)
game:/retro.cache         (opções do Modal Y por ROM)
game:/retorno.txt         (tela/fileira/foco p/ restaurar)
game:/retro/              (retro_pasta_base)
  roms/<sistema>/  thumbnails/ (libretro-thumbnails)
Usb0:\Retro\<Sistema limpo>\<Jogo sanitizado>\
  default.xex  rom.txt    (jogo solto, qualquer dash)
```

**Regra de nome de pasta (correção 2026-12-19): um componente por
nível, sem barra.** A pasta do sistema é o primeiro segmento do
display antes de `/` ou `\`, com trim — `Megadrive / Genesis` →
`Megadrive`, `Super Nintendo / Super Famicom` → `Super Nintendo`;
display vindo do `name=` do Salvia sem barra mantém como está, só
sanitizado. A pasta do jogo é o nome sanitizado para FATX (sem
`\ / : * ? " < > |` nem caracteres de controle, espaços colapsados,
sem ponto/espaço no fim). Display e nome completos seguem na tela,
na capa, na descrição, na coleção e no `rom.txt` — só o componente
de pasta muda. Antes, o display cru virava caminho e a barra
aninhava um nível a mais (`Games\Retro\Megadrive \ Genesis\<Jogo>`,
com espaços), podendo furar a profundidade de varredura da dash.
Vale igual nos três geradores: aba Retro do Metrone
(`src/retro/retro_tab.cpp`), `tools/gerar_rom_xex.py` (pasta e
`console_path` da coleção) e Salvia Config
(`tools/salvia-config/main.c`). O enriquecedor
(`tools/enriquecer_salvia.py`) não monta pasta com display/nome:
grava arte por `<TitleID>.bin` e o `biblioteca.txt` com o display
completo, que quem gera sanitiza.

Onde mora a capa gerada no console (X da aba Retro, saída padrão
`retro_saida=Hdd1:\Games\Retro`):

```
Hdd1:\Games\Retro\<Sistema limpo>\<Jogo>\capa.png
  + <TitleID>.bin + default.xex + rom.txt   (mesma pasta)
```

Ex.: `Hdd1:\Games\Retro\Megadrive\Vectorman\capa.png`. Capa antiga
gerada antes da correção pode estar na pasta aninhada
`Hdd1:\Games\Retro\Megadrive \ Genesis\Vectorman\capa.png`; gerar de
novo com o X cria a pasta limpa (a antiga não é apagada sozinha).

O scanner varre `roms/<sistema>/`, ignora lixo/BIOS/auxiliares,
deduplica `.cue`+`.bin`, detecta MSU-1 e ordena por nome. A pasta
decide o sistema.

### Capas com faixa embutida (fluxo num passo só)

`tools/gerar_rom_xex.py` e `tools/enriquecer_salvia.py` fazem tudo
de uma vez: identificar o jogo pelo conteúdo (CRC/header/DAT) →
baixar capa/fundo do libretro-thumbnails para o cache local
(`<out>/.thumbs-cache`, uso pessoal, `--sem-baixar` desliga) →
embutir a faixa do console na capa (`tools/capa_faixa.py`: topo
colorido com o nome original — Mega Drive, Super Nintendo, Game
Boy, PlayStation... — sem logo oficial) → emitir stub `.xex` +
`rom.txt` + `capa.png` 424×600 ao lado e, com `--series360`,
`capas/<TitleID>.bin` S3DV 424×600 + `fundos/<TitleID>.bin` S3DB.
A arte entra abaixo da faixa sem deformar. Se o download falhar,
capa procedural com faixa e aviso na fila/saída — nunca jogo sem
capa. `--sem-faixa` devolve a capa limpa.

Como a faixa já vai embutida, a faixa lateral do Series360 pode
ficar oculta para não duplicar: `faixa=0` no `config.ini` dele
(global; `faixas.txt` força variante por jogo). No Salvia não há
faixa de capa para ocultar — a arte dele é `assets/<emu>/box2d/`.

Amostras p/ aprovação: `dist/amostras-capas/` (PNG + .bin).

Logo original na faixa: `--salvia-assets <pasta assets do Salvia
no PC>` (gerador e enriquecedor; ex. `F:/Apps/Salvia360/assets`)
lê `assets/<sistema>/title.png` da instalação do dono — os logos
das abas dele (Mega Drive, Master System, Nintendo 64, Super
Nintendo, NES, PlayStation...) — e assenta centralizado na faixa
preta quadriculada (Master System claro TecToy), sem deformar,
transparência/fundo branco tratados. Somente leitura: logo nunca
é copiado para o repo; sem logo, fallback é o nome em texto. Na
aba Retro o cabeçalho da fileira usa o mesmo `title.png`
localizado (`titlePath`).

### Geração completa dentro do app (sem PC, 2026-12-19)

O X da aba Retro (e o X do Salvia Config, em lote nos aprovados)
gera tudo no console num passo: stub `default.xex` + `rom.txt` +
`capa.png` 424×600 com faixa/logo + `<TitleID>.bin` S3DV ao lado.
Decoder PNG próprio mínimo (`src/retro/png_min.cpp`: inflate
próprio, tipos 0/2/3/4/6, 1/2/4/8/16 bits, Adam7 — sem biblioteca
externa) e compositor em `src/retro/cover_gen.cpp`, espelhando o
`tools/capa_faixa.py` do PC. Logo lido de
`Hdd:\Apps\Salvia360\assets\<sistema>\title.png` (via
`config/<emu>.cfg` quando houver); arte na ordem
box2d → cartucho → snap; sem logo/arte, fallback texto/procedural
com aviso na tela. Capa sempre regerada no X; stub/rom.txt
idempotentes. Download de capa libretro no console fica para a
fase de rede (BearSSL/OTA) — registrado, não bloqueia: a arte que
o scraper do Salvia já baixou cobre o caso do dono.

Onde mora cada arte nos assets dele (`assets/<emu>/`, somente
leitura, nada copiado para o repo):

| Arte | Caminho | Uso no Metrone |
|---|---|---|
| Logo do console | `title.png` | cabeçalho da fileira + faixa da capa |
| Capa/caixa-cartucho | `box2d/<rom>.png` | tile da aba + arte da capa |
| Miniatura do cartucho/mídia | `cart/`, `cartridge/`, `box3d/`, `support/` ou `media/<rom>.png` (candidatos; o box2d dele já é "imagem da caixa/cartucho") | Modal Y (mídia do jogo) + arte alternativa da capa sem boxart |
| Background/fanart | `background/<rom>.jpg`, `fanart/<rom>.jpg` (ou no `images.bin`) | fundo 720p da Biblioteca/modal, PRIMEIRO |
| Tela de título | `snaptit/<rom>.png` | alternativa de arte (Salvia Config) |
| Sinopse | `synopsis/<rom>.txt` | detalhes (futuro) |
| Screenshot | `snap/<rom>.png`, `snaptit/<rom>.png` | fundo se nao houver background/fanart |
| Fundo da aba | `background.jpg` | ultimo recurso de fundo; JPG decodifica (stb_image) |
| Pacote | `images.bin` (`packedImages=yes`) | localizado; formato ainda não aberto |

Na aba, tile com arte desenha a capa de verdade (box2d/cartucho),
o cabeçalho da fileira desenha o logo e o Modal Y mostra a
miniatura do cartucho com selo `[cartucho]`.

## Config (`config.ini`)

```
retro_ativado=1
retro_pasta_base=game:/retro
retro_modo=autoboot
retro_cores_pasta=Hdd1:/Apps/Salvia360
# retro_runner_ps1=pcsxr-360.xex
# retro_runner_n64=xbox64.xex
retro_retorno=game:/default.xex
retro_salvia_cfg=Hdd1:/Apps/Salvia360/salvia.cfg
retro_atalho_opcoes=select+y
retro_atalho_sair=back+start
ra_usuario=
ra_token=
```

Coleções automáticas: fileira "Retrogames" e uma por sistema com
ROM (`collection:retro`, `collection:retro:snes`).

## Pasta com default.xex vs contêiner Content (STFS/GOD)

Caminho apontado pelo dono: empacotar o stub também como contêiner
na árvore `Content/0000000000000000/<TitleID>/<tipo>/`, onde o Xbox
guarda os arquivos data/bin dele. Pesquisa e veredito:

### A árvore Content e os tipos

`Content/0000000000000000/` é a área pública de downloads;
dentro, uma pasta por TitleID e uma subpasta por tipo de conteúdo
(o nome da subpasta é o tipo em 8 dígitos hex):

| Subpasta | Tipo | O que é |
|---|---|---|
| `00007000` | Games on Demand (0x7000) | jogo 360 completo, SVOD |
| `00005000` | Xbox Original (0x5000) | jogo do Xbox clássico, SVOD |
| `000D0000` | Arcade (0xD0000) | XBLA, pacote STFS único |
| `000B0000` | Title Update | atualização de título |
| `00000002` | DLC / Indie | conteúdo adicional, STFS |
| `00000001` | Save | save de perfil, STFS (CON) |

Fora dessa árvore, GOD/XBLA continuam abrindo em dash customizada
(Aurora varre onde mandar); **só a dash original (NXE) exige a
árvore certa** para listar o título na biblioteca dela.

### GOD (SVOD) é imagem de disco — ferramenta errada para stub

GOD não é um zip do jogo: é um pacote SVOD (Secure Virtual
Optical Disc), parente do STFS dividido em partes para caber nos
limites do FATX. No disco são duas peças inseparáveis: o arquivo
de header (CON/LIVE: tipo, TitleID, MediaID, título UTF-16BE,
ícone PNG, hash raiz) e a pasta `<nome>.data/` com `Data0000`,
`Data0001`... — blocos de dados com tabelas de hash SHA-1
intercaladas formando uma árvore de Merkle. Dentro, o conteúdo é
um **filesystem de disco (GDF)**, não uma pasta solta: para o stub
virar GOD seria preciso montar uma imagem de disco mínima com
`default.xex` dentro, gerar hash tree e header — trabalho de
iso2god (que converte ISO de jogo 360, não pasta homebrew), com
overhead e fragilidade desproporcionais para um stub de 413 KB.
E `rom.txt`/opções dentro do contêiner seriam somente-leitura na
prática: editar opção = reempacotar. **GOD: descartado para ROM.**

### STFS arcade/atalho é o contêiner certo

O pacote STFS de arquivo único (tipo arcade `000D0000`) é um
filesystem transacional com header XContent: magic CON/LIVE/PIRS,
licenças, hash do header, metadados com **nome e descrição de
exibição em vários idiomas embutidos**, publisher, título e duas
miniaturas PNG (ícone do pacote e do título, ~64×64). Dentro vão
arquivos de verdade (`default.xex`, e poderia ir `rom.txt`).
É o formato do XBLA — e o do atalho estilo Shortcut360/QuickBoot,
que cria um contêiner LIVE mínimo apontando para um `.xex` fora
dele, só para o título aparecer e abrir na dash original.

Assinatura: LIVE/PIRS são assinados com chave da Microsoft (não
temos); CON é assinado pelo console. Em console destravado
(RGH/JTAG + DashLaunch), pacote com licença desbloqueada e hash
recalculado abre — é assim que iso2god/Shortcut360 funcionam; em
console travado, nada disso roda, igual ao stub solto. Escrever
STFS do zero é viável (header + tabela de arquivos + blocos de
0x1000 com hash tree, especificação pública do Free60), mas é um
formato a mais para manter e validar; reaproveitar ferramenta de
terceiros exige conferir a licença dela antes (não embutir binário
alheio no gerador).

### Como cada dash enxerga

| Dash | Pasta `default.xex` | STFS arcade/atalho | GOD |
|---|---|---|---|
| NXE (original) | não lista | **lista e abre** (nome/ícone do header) | lista e abre |
| Aurora | lista (scan path) | lista | lista |
| Series360 | lista (pastas de jogos) | lista pelo TitleID | lista |
| Metrone | lista (nós controlamos) | lista pelo TitleID | lista |
| XeXMenu | abre arquivo | não é o forte dele | idem |

### Veredito

**Pasta com `default.xex` continua sendo a forma principal** —
editável, idempotente, `rom.txt` ao lado, capa/descrição pelos
caches das dashes, geração no PC e no console já prontas. O
contêiner só compra uma coisa: **aparecer na dash original**.
Se isso importar, o gerador/config emite **os dois**: a pasta como
fonte da verdade e um atalho STFS arcade opcional em
`Content/0000000000000000/<TitleID>/000D0000/` apontando para o
stub da pasta (nome/descrição/ícone no header), sem duplicar
lógica. `rom.txt`, `autoboot.ini` e opções moram **fora** do
contêiner, nos caminhos fixos de sempre — contêiner é vitrine,
não lugar de config editável. GOD fica fora: custo de imagem de
disco para ganhar o mesmo que o atalho STFS entrega.

Roadmap: escritor STFS mínimo nosso (header XContent + 1 arquivo
de atalho, hash recalculado) como `--content` no gerador e ação
no Salvia Config, validado com 1 jogo na NXE antes de gerar a
biblioteca. Fontes: ConsoleMods (Playing Game Backups,
Shortcut360), Free60 STFS, iso2god (formato GOD/SVOD).

## Estado e limites honestos

- Implementado e testado (portável): modelo de opções do Modal Y,
  serialização `autoboot.ini`/`retro.cache`, escrita `.cfg`/`.opt`
  atrás de interface, plano de lançamento autoboot vs launch data,
  runner por sistema, selos PT-BR/MSU-1, stub gravando o mesmo
  `autoboot.ini`, geração de executáveis no Salvia Config.
- Só prova no console: runner real lendo `autoboot.ini` (exige o
  patch), retorno em ~1,6 s, chaves exatas do `salvia.cfg`/`.opt`
  dele (`shaderMode` é a citada pelo dono; conferir as demais),
  escrita em Hdd/Usb pelo Salvia Config, TitleID remendado no
  console aceito pelas dashes.
- Não implementado: aplicador de patch em C na dash, capa/
  descrição geradas no console, rede (BearSSL, fase do OTA).

### Pastas reais e patch solto (foto do dono, 2026-12-19)

`roms/` do dono tem 39 pastas por sistema (`3do`, `amiga500/1200/cd32`,
`arcade`, `atari800/2600/5200/lynx`, `c64`, `cannonball`, `dos`,
`fbneo`, `gb`, `gba`, `Genesis` com G maiúsculo, `gg`, `mame2003`,
`megacd`, `msx`, `msx2`, `n64`, `snes`...). O gerador mapeia
pasta→core exato e preserva a caixa da pasta no caminho da ROM
(`roms\Genesis\...`). `fbneo`/`mame2003` caem em
`mame-2003-plus.xex` porque não há `fbneo.xex` na pasta dele.

Patch solto ao lado da ROM é uso real dele (`.ips` junto da ROM de
SNES): gerador/config detectam `.ips/.bps/.ups/.ppf` com o mesmo
nome base, preenchem `patch=` e oferecem o selo PT-BR. Softpatch
depende do core — o Snes9x pode não aplicar sozinho; sem prometer,
o caminho garantido é o aplicador da dash ou cópia patcheada local.

## Aba Retro integrada (2026-12-19)

Decisão do dono: o Salvia Config vira **aba da dash**. RB na home
entra na aba Retro; B volta para a home, sem sair do Metrone.
Sistemas e jogos vêm de `biblioteca.txt` (enriquecedor no PC,
identificação por CRC) ao lado do `default.xex`
(`retro_biblioteca=` no config.ini). Uma fileira por sistema,
capa procedural/arte quando houver, foco animado igual ao da
estante. **A** joga (autoboot + launch do core), **Y** abre o
Modal de opções (shader, proporção, patch, controle), **X** gera
o executável solto do jogo focado em `retro_saida=`
(padrão `Hdd1:\Games\Retro\<Sistema limpo>\<Jogo>\default.xex+rom.txt`
+ `capa.png` + `<TitleID>.bin`, regra de pasta acima,
cópia do `rom-stub.xex` ao lado da dash, TitleID remendado,
idempotente). Sem `biblioteca.txt`, a aba mostra tela vazia
honesta com a instrução de gerar a biblioteca — nunca tela preta.

### Retorno perfeito

Antes de lançar, a aba grava `retorno.txt` com
`tela=retro`, sistema, jogo focado, fileira/coluna e rolagem.
Ao abrir, o Metrone lê, restaura aba+foco e consome o marcador.
Sair do jogo cai na **dash padrão do DashLaunch**: para o ciclo
fechar sozinho ("parecendo que nunca saiu"), o Metrone precisa
ser a dash padrão. Sem isso, volta para a dash atual e o estado
da aba espera a próxima abertura do Metrone, restaurando igual.

### Paridade visual com o Series360 (padrão adotado)

O Series360 é o padrão de layout e de núcleo de fontes. A aba
usa as constantes já extraídas dele (`src/theme/theme.h`), sem
copiar assets nem fontes — só padrão/constantes observadas;
fontes seguem `.bin` substituíveis em `assets/fontes/`
(`fontes[_alt][_c][_hd].bin`, docs/ASSETS.md).

Checklist de paridade (conferir no console, foto ao lado):

- [ ] Canvas lógico 1280×720, margem lateral 69
- [ ] Bloco 126,125 de largura, passo 145,125 (vão 19)
- [ ] Retrato ×1,41; fileiras com altura 149; raio de canto 4
- [ ] Sombra deslocada (+3,+2); faixa lateral 94/512 da altura
- [ ] Foco 1,25× na fileira principal, 1,07× nas demais,
      borda branca 3px, lerp 0,25/frame
- [ ] Rolagem vertical lerp 0,20; título sempre acima da fileira
- [ ] Nome dentro do bloco, truncado, sem vazar para o vizinho
- [ ] Fonte `.bin` substituível carregando (sem fallback)
- [ ] Fundo gradiente escuro sem banding; crossfade +1/14

### Teste do ciclo com o Series360 hoje (dash padrão atual)

1. Copie a pasta `Metrone\` do `Metrone-teste.zip` inteira para
   o console (ex. `Hdd1:\apps\Metrone\`), com o `biblioteca.txt`
   de exemplo (Vectorman) e o `rom-stub.xex` ao lado do
   `default.xex`. Não mexa no `launch.ini`.
2. Pelo Series360, abra o Metrone, aperte **RB** (aba Retro),
   foque o Vectorman e aperte **A**: o jogo abre direto no
   Salvia. Saia do jogo (Back+Start / sair do Salvia): volta
   para o **Series360**, que é a dash padrão de hoje.
3. Abra o Metrone de novo pelo Series360: ele reabre **na aba
   Retro, com o Vectorman focado** — o estado esperou. B volta
   para a home. (Se a ROM ainda for `.SMD`, converta com
   `tools/smd2bin.py` e ajuste o nome no `biblioteca.txt`.)

### Teste do ciclo com o Metrone como padrão (depois)

1. Quando o Metrone estiver pronto para ser a dash padrão,
   aponte o DashLaunch para ele (decisão e backup do
   `launch.ini` antes; Series360 continua instalado).
2. RB → aba Retro → A no jogo → sair do jogo: cai direto no
   Metrone, na mesma aba e no mesmo foco, sem passar por outra
   dash. É o ciclo "nunca saiu da dash" fechado.

## Biblioteca numa tela so (2026-12-19)

Decisao do dono a partir da foto da Biblioteca do Series360:
tudo numa tela, sem navegacao por RB/LB. A antiga aba Retro
(RB) vira categorias dentro da Biblioteca: Emuladores (todos os
retro) + uma categoria por sistema (Megadrive / Genesis, Super
Nintendo...), ao lado das categorias da foto (Todos, Favoritos,
Xbox 360, Arcade, Xbox Original, SEGA, Aplicativos, Homebrew,
Kinect, Ocultos), com contagem por categoria e foco verde.

- Grade de 6 colunas de capas retrato (8 sem categorias), nome
  e categoria do jogo focado embaixo, rolagem vertical animada.
- Topo: Inicio/Biblioteca/Config, Buscar na biblioteca (teclado
  XAM `XamShowKeyboardUI`; backend stub avisa e nao finge) e
  Ordenar (A-Z, Recentes, Mais jogados, Tamanho, Plataforma).
- LT/RT troca categoria, Y mostra/esconde categorias, esquerda
  da primeira coluna entra nas categorias (A volta pras capas),
  cima da primeira fileira sobe para o topo, B volta para a home.
- X abre opcoes do jogo em modal: jogar, detalhes, gerar
  executavel + capa (retro), favorito, ocultar e opcoes retro
  (shader/patch/controle, o Modal existente). Favorito/oculto
  gravam em colecoes.txt (0=Favoritos, 999=Ocultos).
- Opcoes gerais na engrenagem/Start: tela Configuracoes
  (aparencia, grade, fontes, rede, console original via XAM).
- Armazenamento no pe das categorias (anel % + livre/total)
  via statvfs do xsdk sobre `game:\`; se nao responder, some.
- Retorno de jogo restaura categoria + foco na Biblioteca
  (`categoria=` no retorno.txt; marcador antigo `tela=retro`
  tambem cai aqui). So o console prova: desenho/foco verde,
  LT/RT nos gatilhos reais, teclado XAM, statvfs e o ciclo de
  retorno com Series360 como dash padrao.

## Biblioteca (varredura manual) e capas que atualizam (2026-12-19)

Duvida do dono: como adicionar jogos e por que as capas nao
atualizavam. Causa: a biblioteca vinha so do `biblioteca.txt`
manual e a capa gerada pelo X nao era ligada ao tile (cache de
textura por caminho, sem invalidacao).

- **Varredura somente manual** (correcao 2026-12-19 22:35, a
  varredura na abertura travava a interface): ao abrir, o app
  carrega so o indice/cache e mostra a interface na hora, sem
  listar pasta nenhuma. A varredura le `salvia.cfg`
  (`emulators=`) e cada `config/<emu>.cfg` (`name=`,
  `executable=`, `rom_directory=`); lista as ROMs da pasta de
  cada sistema (+ 1 nivel de subpasta), ignorando BIOS/lixo/
  auxiliares e deduplicando `.bin` com `.cue`. `rom_directory`
  vazio cai para `<retro_cores_pasta>\roms\<pasta>` (fallback
  `Hdd:\Apps\Salvia360\roms\<pasta>`); sistemas da tabela sem
  aba no Salvia tambem varrem `roms\<pasta>`. Titulo limpo,
  TitleID deterministico sistema+nome.
- **Indice**: `cache\biblioteca-index.txt` (texto v1) p/ abrir
  rapido como o Series360. Com indice, abre por ele e NAO
  revarre. Sem indice (primeira abertura), biblioteca vazia +
  aviso curto orientando Configuracoes > Atualizar biblioteca;
  nenhuma varredura automatica.
- **`biblioteca.txt` vira complemento opcional**: jogo ja
  varrido mantem caminho/arte da varredura (pode ganhar nome
  melhor); jogo so no complemento entra.
- **Atualizar biblioteca**: Configuracoes (Start/engrenagem) >
  "Atualizar biblioteca" e o unico caminho de varredura; mostra
  overlay de progresso durante e o total ao fim
  ("biblioteca atualizada: N jogos em M sistemas (+K novos)").
- **Capa do tile**, prioridade: 1) capa gerada pelo X
  (`retro_saida\<Sistema limpo>\<Jogo>\capa.png`); 2) arte
  baixada libretro (`capas\<TitleID>.png`); 3) arte solta do
  Salvia (`box2d/cart/...`); 4) arte do `images.bin` extraida
  p/ `cache\arte\<TitleID>.png`. Gerar/baixar invalida a
  textura (inclusive o "sem capa" cacheado): tile atualiza na
  hora, sem reabrir.
- **Arte horizontal** (caixa SNES/N64): compositor do app e do
  PC (`tools/capa_faixa.py`) assenta a arte inteira ajustada
  pela largura na capa 424x600, faixa no topo, resto do corpo
  com a propria arte desfocada/escurecida; nome do jogo so no
  corpo procedural (sem arte). Vertical/quadrada segue cover
  ancorado no topo. Teste com arte sintetica 800x400 nos dois.
- So o console prova: `opendir/readdir` do xsdk sobre device
  paths na atualizacao manual com muitas ROMs (abertura nao
  varre, entao nao trava).
  Log esperado: linhas `metrone: biblioteca ...`.

## Fundo 720p e runner do cfg (2026-12-19 noite)

Biblioteca e modal desenham o fundo do jogo focado em 1280x720
cover-crop escurecido, crossfade ao trocar o foco. Ordem:
escolha manual (cache/fundo-escolhido) > background/fanart do
scraper (solto ou images.bin, PNG/JPG) > snap/snaptit > cache
libretro fundos/<TitleID>.png > background.jpg do sistema >
gradiente escuro. Sem arte do scraper, o fundo baixa sob
demanda do libretro (Named_Snaps/Titles pelo nome) com foco
estavel, progresso discreto e cache de falha de 7 dias. No
modal Alterar capa, Y alterna capa/fundo; A grava a escolha.

Lancamento usa o executable= do config/<emu>.cfg do Salvia
(o core que abre direto la, ex. Snes9x2010.xex) antes da
tabela; runner/ROM inexistentes nao lancam e o aviso na tela
mostra o caminho. Log: runner, rom e launchData exatos
(Hdd:\\... formato Salvia).
