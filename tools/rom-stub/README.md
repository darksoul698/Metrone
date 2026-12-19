# rom-stub

Stub mínimo nosso (xsdk, sem GPU): lê `rom.txt` ao lado do
`default.xex`, valida core+ROM, lança o core do Salvia com launch
data = caminho da ROM. Falha grava `stub.log` ao lado.

TitleID: build sai com base `0x4D54524F` ("MTRO") no execution info
do XEX2; `tools/gerar_rom_xex.py` remenda esse campo por jogo
(optional header `0x00040006`, title_id no offset +12 do bloco) e
recalcula o header digest SHA-1 (security info +0x164), mesmo
algoritmo do elf2xex do xsdk. Sem recurso de nome embutido, para o
remendo não deixar TitleID velho em texto dentro da imagem.
