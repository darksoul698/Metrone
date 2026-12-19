# Salvia Config: enriquecer a biblioteca estilo XboxUnity

Pedido do dono em 2026-12-19: um `.xex` companheiro que enriquece
só a biblioteca do Salvia — capas, descrições e traduções buscadas
como o XboxUnity faz por TitleID — e serve de tela de configuração
bonita do Salvia, no lugar do menu feio dele. Complementa
`docs/SALVIA-XEX-POR-ROM.md` (stub por ROM, Series360, `.opt`).

**Veredito:** viável em fases, offline primeiro. O núcleo é
identificar o jogo **pelo conteúdo da ROM**, não pelo nome do
arquivo (detalhe do projeto antigo do dono). Rede no console é a
última fase: o mesmo BearSSL+sockets pendente do OTA. Até lá, o
PC enriquece e gera a fila; o xex no console mostra, aprova e
configura. Nada de ROM baixada ou distribuída, em nenhuma fase:
tradução é patch IPS/BPS/UPS referenciado, aplicado em runtime
onde o core suporta ou em cópia local gerada da ROM do dono.

## 1. Identificação pelo conteúdo (núcleo)

Nome de arquivo é dica, nunca identidade. Para cada ROM:

1. **Header interno por sistema** (`read_header` no protótipo):
   NES iNES (mapper, PRG/CHR), SNES header interno LoROM/HiROM/
   ExHiROM (título, região, revisão, checksum+complemento
   validados), Mega Drive (título doméstico/externo, serial
   `GM ...`, região), GB/GBC (título, código, revisão), GBA
   (título, código de 4 letras, revisão), PS1 (`SYSTEM.CNF` →
   serial `SLUS-xxxxx`), arcade (driver = nome do zip, convenção
   MAME/FBNeo, + CRC de cada arquivo interno do zip).
2. **Hashes do conteúdo**: CRC32, MD5 e SHA1 — do arquivo e do
   corpo sem header (iNES 16 B, copiador SNES 512 B quando
   `tamanho % 1024 == 512`). DAT de cartucho casa pelo CRC do
   corpo; é assim que No-Intro/libretro-database indexam.
3. **Casamento com DAT** (libretro-database: No-Intro, Redump,
   TOSEC + suplementares `metadat/genre|developer|publisher|
   releaseyear|...`, chave CRC em cartucho, serial em disco):
   nome canônico, região e revisão (do nome DAT), gênero,
   desenvolvedora, distribuidora, ano. Esse registro é a chave
   certa para capa (nome No-Intro no libretro-thumbnails),
   descrição e tradução.
4. **Casos especiais, sem fingir certeza** (campo `confianca`):
   - `dat-crc`: casamento exato. Identidade fechada.
   - `serial-sem-crc (patcheada/variante?)`: CRC não casa, mas o
     serial do header casa com o DAT — ROM patcheada/traduzida ou
     variante. Usa o registro como referência e **avisa**; capa e
     descrição valem, tradução nova não se aplica por cima sem o
     dono confirmar a base.
   - `sem-dat`: homebrew ou dump desconhecido. Título interno do
     header manda; nome do arquivo é só `nome_dica_arquivo`.
   - Multidisco: um jogo, `.m3u`/`.cue` como entrada; serial do
     disco 1 identifica; discos seguintes não duplicam a fila.

## 2. Fontes de enriquecimento

| Fonte | O que dá | Acesso/limite | Licença/risco | Papel aqui |
|---|---|---|---|---|
| libretro-thumbnails | capa/snaps/titles/logos por nome No-Intro | cache local ou `thumbnails.libretro.com` estático, sem chave | arte dos publishers, sem licença declarada: uso pessoal, não redistribuir pacote | **primária de arte** |
| libretro-database | DATs: nome canônico, CRC/serial, gênero, dev, ano | repo público, baixar DAT e usar offline | dados factuais de catálogo | **primária de identidade** |
| Internet Archive | manuais, arte e metadados de coleções | API de metadados pública, sem chave p/ leitura; respeitar 429/User-Agent | direitos **por item**, sem garantia: conferir `rights`/`licenseurl` de cada item; nunca ROM | complementar (manual/descrição), item a item |
| ScreenScraper | capa/fundo/logo/vídeo, sinopse multi-idioma, casamento por CRC | conta + credencial de dev; cota diária/minuto e threads por conta | uso pessoal; chave do dono, nunca embutida | fase rede, opcional |
| TheGamesDB | capa e metadados retro | chave própria pedida no fórum, cota mensal pequena, ~1 req/s | comunitário | reserva |
| IGDB | metadados ricos, capa | Twitch OAuth (Client ID/Secret do dono), 4 req/s, grátis **não-comercial** | termos Twitch; atribuição | reserva |
| romhacking.net / grupos | patches de tradução IPS/BPS/UPS + readme com CRC da base | download manual/catálogo do dono; sem API estável assumida | patch é obra do grupo; distribuir só com permissão — aqui só referenciar | **traduções** |
| XboxUnity (referência) | capa/TU/descrição por TitleID p/ Aurora | modelo de UX, não fonte retro | — | o desenho que imitamos |

Regra de casamento de tradução: **CRC obrigatório**. BPS/UPS já
carregam CRC da base e recusam ROM errada; IPS não carrega nada —
o readme/CRC publicado faz parte da segurança. Catálogo local
`patches.json` do dono: sistema, CRC, título, idioma, arquivo do
patch, formato, fonte e autor. Sem CRC, não casa — nem por nome.

## 3. O que o xex faz (desenho completo)

1. Varre a biblioteca (pastas do Salvia/`roms/<sistema>/` e/ou a
   fila gerada no PC), identifica pelo conteúdo (§1).
2. Mostra a **fila de enriquecimento** por jogo: o que falta
   (capa, fundo, descrição, metadados, tradução disponível),
   fonte de cada item e aprovação por item — nada grava sem o
   dono aprovar, igual ao Unity não trocar capa sozinho.
3. Grava nos formatos certos, com backup e escrita atômica:
   capas/fundos Series360 `.bin` (S3DV/S3DB), arte ao lado do
   stub p/ Metrone/Aurora, descrição via Lua/SQL gerado do Aurora
   (nunca direto no `content.db`), `<jogo>.opt` por jogo, patch
   IPS na pasta do FBNeo (`system/fbneo/ips/<driver>/`) onde o
   runtime suporta; fora dele, gera **cópia patcheada local** da
   ROM do dono só com aprovação explícita, original intacto.
4. **Tela de configuração bonita do Salvia**: som/MIDI, filtro/
   shader, conquistas, IPS e core options conhecidas, editando
   `salvia.cfg` (global) e `.opt` (jogo/core) — arquivos texto
   relidos a cada lançamento, como mapeado no doc do stub.
   O SELECT+Y continua existindo dentro do jogo; o dono só não
   precisa mais dele para configurar.

## 4. Arquitetura

- App xsdk próprio (`tools/salvia-config/`), reusando render,
  fonte `.bin` e ícones Fluent do Metrone nas fases visuais;
  modular, arquivos pequenos, `main` fino.
- **Offline primeiro**: fila gerada no PC (`biblioteca.txt`/
  `fila.json`) importada por USB/FTP. Rede HTTPS no console só
  com o backend BearSSL+sockets do OTA pronto, fila de downloads
  com cache local e rate limit por fonte; chave de API é do dono,
  digitada uma vez, nunca embutida no binário nem no repo.
- Sem código AGPL do Salvia: só arquivos dele (`.opt`,
  `salvia.cfg`, pastas de patch/save), lidos e escritos como
  qualquer dash faria. Salvia fechado ao editar config global
  (ele regrava ao salvar).

## 5. Protótipo entregue nesta etapa (2026-12-19)

Escolha: **enriquecedor completo no PC + esqueleto compilável do
xex** — entrega valor testável já sem depender de rede no console.

- `tools/enriquecer_salvia.py`: varre, identifica pelo conteúdo
  (header NES/SNES/MD/GB/GBA/PS1/arcade + CRC/MD5/SHA1 + DAT),
  casa capa/fundo no cache libretro-thumbnails, descrição local/
  DAT e tradução do catálogo por CRC; emite `fila.json` +
  `fila.txt` (aprovação por item, preservada ao revarrer) e
  `biblioteca.txt` p/ o xex. `--aplicar` grava aprovados: arte
  Series360 `.bin`, descrição, trecho `.opt` proposto e tradução
  referenciada (não aplicada). `--cfg chave=valor` edita
  `salvia.cfg` com backup. Testes com ROMs sintéticas geradas
  (iNES, SNES copiador+checksum, MD serial patcheada, GBA):
  `tests/test_enriquecer_salvia.py`, passando.
- `tools/salvia-config/`: xex xsdk compilado (468 KB, XEX2,
  SHA-256 `21ad0165…e71`, TitleID `0x4D545343` "MTC"): lista a
  biblioteca, detalhe por jogo, Y aprova gravando
  `aprovados.txt`, Back sai. Visual ainda é texto reserva xsdk;
  fonte/ícones do Metrone entram na fase 2.
- `dist/salvia-config-teste.zip`: pasta pronta + LEIA-ME.

## 6. Riscos

- **Direitos de arte/descrição**: capa é arte do publisher;
  descrição de terceiros tem autor. Uso pessoal na biblioteca do
  dono, sem redistribuir pacote enriquecido nem embutir arte no
  repo/release. Internet Archive: direito por item, conferir.
- **Chave/cota de API**: ScreenScraper/TheGamesDB/IGDB exigem
  conta/chave do dono e têm cota; desenho com cache e fila
  lenta, nunca rajada. Chave fora do repo e do binário.
- **Tradução errada**: CRC obrigatório + aviso de patcheada;
  IPS sem CRC publicado não entra no catálogo.
- **Biblioteca grande**: CRC/MD5/SHA1 de PS1/N64 custa tempo;
  serial primeiro em disco, hash completo só sob demanda.
  Encoder DXT1 em Python ~5 s/fundo: lote grande pede paciência
  ou otimização.
- **Retorno**: sair do Salvia Config cai na dash padrão do
  DashLaunch, como qualquer título; sem plugin, sem exceção.

## 7. Roadmap com teste no console por fase

1. **Offline (feita)**: fila no PC + xex lista/aprova.
   Teste: pacote de teste abre, lista, aprova, `aprovados.txt`.
2. **Visual + config**: fonte/ícones Metrone, capa procedural/
   real no detalhe, editar `.opt`/`salvia.cfg` na tela.
   Teste: mudar som/filtro de um jogo e conferir no SELECT+Y.
3. **Aplicar no console**: gravar arte Series360/descrição/.opt
   a partir da fila aprovada, sem PC.
   Teste: jogo enriquecido aparece com capa+descrição no
   Series360 e abre traduzido onde o core suporta.
4. **Rede**: BearSSL+sockets (com o OTA), busca capa/metadados
   nas fontes com chave do dono, cache e rate limit.
   Teste: enriquecer 1 jogo sem capa, só pelo console.
5. **Traduções**: catálogo sincronizado, download do patch da
   fonte com crédito, cópia local patcheada aprovada.
   Teste: tradução PT-BR casada por CRC abre e o original fica.

## Fontes

- libretro-thumbnails: https://github.com/libretro/libretro-thumbnails
  (layout Named_Boxarts/Snaps/Titles; servidor estático do RetroArch)
- libretro-database: https://github.com/libretro/libretro-database
  (DAT clrmamepro, `metadat/` por CRC/serial)
- IGDB API: https://api-docs.igdb.com/ (Twitch OAuth, 4 req/s,
  não-comercial)
- Internet Archive: API de metadados `archive.org/metadata/<id>`;
  direitos por item, sem garantia do Archive
- Patches IPS/BPS/UPS: BPS/UPS carregam CRC da base, IPS não —
  readme e CRC publicado são parte da segurança
- Salvia: comportamento já mapeado em `docs/SALVIA-XEX-POR-ROM.md`
  (launch data, `.opt`, `salvia.cfg`, SELECT+Y, IPS do FBNeo)
