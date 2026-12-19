#!/usr/bin/env python3
"""Capa com faixa embutida: tamanho, faixa por sistema, sem-faixa."""
import sys, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "tools"))
import capa_faixa, s3art


class TestCapaFaixa(unittest.TestCase):
    def test_tamanho_e_faixa(self):
        img = capa_faixa.compose_capa("genesis", "Mega Drive", "Vectorman")
        self.assertEqual(img.size, (424, 600))
        # Faixa preta com grade esverdeada (caixa Mega Drive).
        r, g, b = img.getpixel((400, 20))
        self.assertLess(max(r, g, b), 30)
        gr, gg, gb = img.getpixel((406, 20))  # linha vertical da grade
        self.assertGreater(gg, gr + 20)
        self.assertNotEqual(img.getpixel((400, 20)), img.getpixel((400, 300)))

    def test_master_system_padrao_tectoy_claro(self):
        img = capa_faixa.compose_capa("sms", "Master System", "Alex Kidd")
        r, g, b = img.getpixel((400, 20))
        self.assertGreater(min(r, g, b), 200)  # fundo claro/branco
        self.assertEqual(capa_faixa.faixa_info("sms")[0], "Master System")

    def test_nomes_e_cores(self):
        self.assertEqual(capa_faixa.faixa_info("snes")[0], "Super Nintendo")
        self.assertEqual(capa_faixa.faixa_info("gb")[0], "Game Boy")
        self.assertEqual(capa_faixa.faixa_info("psx")[0], "PlayStation")
        self.assertEqual(capa_faixa.faixa_info("xyz", "Outro")[0], "Outro")

    def test_sem_faixa_e_arte_sem_deformar(self):
        from PIL import Image
        art = Image.new("RGB", (200, 100), (10, 200, 10))
        img = capa_faixa.compose_capa("snes", "Super Nintendo", "Jogo",
                                      art, com_faixa=False)
        self.assertEqual(img.size, (424, 600))
        self.assertEqual(img.getpixel((212, 300)), (10, 200, 10))
        com = capa_faixa.compose_capa("snes", "Super Nintendo", "Jogo", art)
        # Horizontal: arte inteira pela largura (212 de altura),
        # terco superior do corpo; abaixo, fundo escurecido dela.
        self.assertEqual(com.getpixel((212, 250)), (10, 200, 10))
        r, g, b = com.getpixel((212, 560))
        self.assertLess(g, 140)

    def test_arte_horizontal_snes_inteira(self):
        from PIL import Image, ImageDraw
        # Caixa SNES sintetica 800x400: bordas esquerda/direita
        # marcadas -- crop cover cortaria as duas.
        art = Image.new("RGB", (800, 400), (240, 240, 240))
        d = ImageDraw.Draw(art)
        d.rectangle([0, 0, 39, 399], fill=(255, 0, 0))
        d.rectangle([760, 0, 799, 399], fill=(0, 0, 255))
        d.rectangle([380, 180, 420, 220], fill=(0, 200, 0))
        img = capa_faixa.compose_capa("snes", "Super Nintendo",
                                      "Jogo Horizontal", art)
        self.assertEqual(img.size, (424, 600))
        # Faixa no topo segue preta.
        self.assertLess(max(img.getpixel((400, 20))), 30)
        # Arte ajustada pela largura: altura 212, comeca em
        # 64 + (536-212)//3 = 172; bordas visiveis sem corte.
        r, g, b = img.getpixel((4, 278))
        self.assertGreater(r, 200); self.assertLess(b, 80)
        r, g, b = img.getpixel((419, 278))
        self.assertGreater(b, 200); self.assertLess(r, 80)
        r, g, b = img.getpixel((212, 278))  # centro verde intacto
        self.assertGreater(g, 150)
        # Espaco restante: fundo desfocado/escurecido da arte,
        # nao branco puro nem nome desenhado.
        self.assertLess(max(img.getpixel((212, 90))), 160)
        self.assertLess(max(img.getpixel((212, 560))), 160)

    def test_bin_s3dv(self):
        data = capa_faixa.capa_bin_faixa("gb", "Game Boy", "Tetris")
        self.assertEqual(s3art.parse_header(data), (b"S3DV", 424, 600))
        self.assertEqual(len(data), 127208)


class TestLogoSalvia(unittest.TestCase):
    def _assets(self, td, system="genesis"):
        from PIL import Image, ImageDraw
        d = Path(td) / system
        d.mkdir(parents=True)
        # Logo sintetico: branco s/ transparente, largo (sem deformar).
        logo = Image.new("RGBA", (600, 100), (0, 0, 0, 0))
        ImageDraw.Draw(logo).rectangle([50, 25, 550, 75],
                                       fill=(255, 255, 255, 255))
        logo.save(d / "title.png")
        return td

    def test_find_logo_e_fallback(self):
        import tempfile
        with tempfile.TemporaryDirectory() as td:
            self._assets(td)
            self.assertTrue(str(capa_faixa.find_logo(td, "genesis"))
                            .endswith("title.png"))
            self.assertIsNone(capa_faixa.find_logo(td, "snes"))
            self.assertIsNone(capa_faixa.find_logo(None, "genesis"))
            self.assertIsNone(capa_faixa.find_logo("/nada", "genesis"))

    def test_logo_centralizado_sem_deformar(self):
        import tempfile
        with tempfile.TemporaryDirectory() as td:
            self._assets(td)
            logo = capa_faixa.find_logo(td, "genesis")
            img = capa_faixa.compose_capa("genesis", "Mega Drive",
                                          "Vectorman", logo=logo)
            self.assertEqual(img.size, (424, 600))
            # Centro da faixa = logo branco; canto segue faixa preta.
            self.assertGreater(min(img.getpixel((212, 32))), 200)
            self.assertLess(max(img.getpixel((6, 6))), 60)

    def test_logo_fundo_branco_assenta_no_preto(self):
        from PIL import Image, ImageDraw
        logo = Image.new("RGB", (400, 80), (255, 255, 255))
        ImageDraw.Draw(logo).rectangle([100, 20, 300, 60],
                                       fill=(200, 0, 0))
        img = capa_faixa.compose_capa("snes", "Super Nintendo",
                                      "Jogo", logo=logo)
        # Vermelho do logo no centro, sem placa branca ao redor.
        r, g, b = img.getpixel((212, 32))
        self.assertGreater(r, 150); self.assertLess(g, 80)
        self.assertLess(max(img.getpixel((30, 32))), 60)


class TestDownloadCache(unittest.TestCase):
    def test_baixa_cacheia_e_falha_vira_none(self):
        import tempfile, thumb_download
        from PIL import Image
        import io
        buf = io.BytesIO(); Image.new("RGB", (10, 10)).save(buf, "PNG")
        png = buf.getvalue(); calls = []
        def fetch(url):
            calls.append(url)
            if "Vectorman" in url:
                return png
            raise OSError("404")
        with tempfile.TemporaryDirectory() as td:
            p = thumb_download.ensure_thumb(
                td, "Sega - Mega Drive - Genesis", "capa",
                ["Vectorman (USA)"], fetch=fetch)
            self.assertTrue(p.exists())
            n = len(calls)
            p2 = thumb_download.ensure_thumb(
                td, "Sega - Mega Drive - Genesis", "capa",
                ["Vectorman (USA)"], fetch=fetch)
            self.assertEqual(p, p2)
            self.assertEqual(len(calls), n)  # cache, sem rede
            self.assertIsNone(thumb_download.ensure_thumb(
                td, "Sega - Mega Drive - Genesis", "capa",
                ["Inexistente"], fetch=fetch))


if __name__ == "__main__":
    unittest.main()
