# Ícones do Metrone

Ícones da dash vêm dos **Fluent UI System Icons** da Microsoft
(github.com/microsoft/fluentui-system-icons), licença MIT — mesma
linguagem visual da dash do Xbox Series, sem usar asset extraído de
console. Os glifos de botões Xbox (A/B/X/Y/LB/RB/LT/RT/View/Menu/Guide)
são desenhados por nós, em traço consistente com o Fluent.

## Arquivos

| Caminho | O quê |
|---|---|
| `assets/icones-src/fluent/*.svg` | 100 SVGs oficiais baixados (50 ícones × regular/filled, tamanho 24) |
| `assets/icones-src/fluent/LICENSE` | MIT, Copyright (c) 2020 Microsoft Corporation |
| `assets/icones-src/proprios/*.svg` | 11 botões Xbox próprios |
| `assets/icones/icones.bin` | MTF1 (mesmo formato de `docs/ASSETS.md`) com 2 subfontes de ícones: 32 e 48 px, atlas A8 1024×1024 |
| `assets/icones/icones.json` | manifesto nome → codepoint (U+E000+) e retângulos por tamanho |
| `assets/icones-src/preview.png` | folha de contato para aprovação visual |
| `tools/pack_icons.py` | baixa, rasteriza e empacota |

No console vai só o `icones.bin` (ao lado do executável, como as
fontes/faixas); os SVGs são fonte de build e não precisam ir no pacote.

## Ícones incluídos

Regular + filled de cada um: home, search, library, apps, store
(Shopping Bag), settings, person, wifi (WiFi 1), power, download
(Arrow Download), star, folder, storage (Hard Drive), xbox_controller,
clock, history, thermometer (Temperature), play, pin, eye, eye_off,
lock (Lock Closed), checkmark, dismiss, chevron_down/up/left/right,
more (More Horizontal), sign_out, refresh (Arrow Sync), image, color,
text_font, trophy, cloud, usb (Usb Stick), volume (Speaker 2),
brightness (Brightness High), games, heart, delete, edit, add, info,
warning, globe, language (Local Language), battery (Battery 5),
bluetooth. Entre parênteses, o nome real no repositório quando difere
do nome usado no Metrone. Nenhum ícone pedido faltou; nenhum foi
substituído por outro conceito.

Próprios: btn_a, btn_b, btn_x, btn_y, btn_lb, btn_rb, btn_lt, btn_rt,
btn_view, btn_menu, btn_guide.

Total: 111 glifos por tamanho, codepoints U+E000–U+E06E na ordem do
manifesto (regular primeiro, filled com sufixo `_filled`).

## Como funciona

Sem cairosvg/rsvg/inkscape no ambiente de build, `tools/pack_icons.py`
rasteriza com parser próprio de path SVG (M/L/H/V/C/S/Q/T/A/Z, fill
nonzero e even-odd, stroke com juntas redondas), supersampling 4x e
cobertura A8 — o mesmo tipo de atlas das fontes. A validação embutida
confere: XML válido de todos os SVGs, manifesto batendo com as
entradas, glifos dentro do atlas, tamanho do `.bin` fechando e nenhum
ícone vazio após rasterizar.

Regerar: `python3 tools/pack_icons.py` (usa SVGs locais) ou
`--download` para baixar de novo do repositório oficial.

## Adicionar um ícone

1. Acrescentar `(slot, pasta_no_repo, nome)` em `ICONS` no
   `tools/pack_icons.py` — conferir a pasta real em
   `assets/<Pasta>/SVG/ic_fluent_<nome>_24_regular.svg` no repo
   (atenção a maiúsculas, ex.: `WiFi 1`).
2. Rodar com `--download` e conferir o `preview.png`.
3. Codepoints novos entram no fim da lista; não reordenar os
   existentes para não quebrar referências já gravadas em config.

## Integração pendente

O `icones.bin` é standalone de propósito: a subfonte de ícones
placeholder (índice 10, U+E700+) que `tools/pack_font.py` embute no
`fontes.bin` continua como está, para não atropelar o trabalho de
assets. Quando for integrar, o caminho é `pack_font.py` consumir os
glifos deste atlas (ou a dash carregar `icones.bin` como segunda fonte
MTF1) e a UI referenciar os codepoints do manifesto. Decisão e
execução ficam para a etapa de integração visual.
