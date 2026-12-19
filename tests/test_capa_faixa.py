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
        self.assertEqual(com.getpixel((212, 400)), (10, 200, 10))

    def test_bin_s3dv(self):
        data = capa_faixa.capa_bin_faixa("gb", "Game Boy", "Tetris")
        self.assertEqual(s3art.parse_header(data), (b"S3DV", 424, 600))
        self.assertEqual(len(data), 127208)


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
