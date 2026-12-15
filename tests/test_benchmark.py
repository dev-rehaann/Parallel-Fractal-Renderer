import unittest

from scripts.benchmark import make_svg, parse_seconds


class BenchmarkTests(unittest.TestCase):
    def test_parses_renderer_timing(self):
        self.assertEqual(parse_seconds("mode=sequential seconds=1.25 output=x.ppm"), 1.25)

    def test_svg_contains_series(self):
        svg = make_svg([
            {"mode": "openmp-dynamic", "workers": 1, "speedup": 1.0},
            {"mode": "openmp-dynamic", "workers": 4, "speedup": 3.5},
        ])
        self.assertIn("openmp-dynamic", svg)
        self.assertIn("<svg", svg)


if __name__ == "__main__":
    unittest.main()
