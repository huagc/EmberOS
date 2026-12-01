import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class CardputerDisplayConfigTest(unittest.TestCase):
    def test_adv_rotation_is_landscape_240x135(self):
        main = (ROOT / "src" / "main.cpp").read_text()
        match = re.search(r"setRotation\((\d+)\)", main)
        self.assertIsNotNone(match, "main.cpp has no explicit rotation")
        rotation = int(match.group(1))

        data_path = ROOT / "tests" / "fixtures" / "cardputer_adv_panel.h"
        data = data_path.read_text()
        panel_width = int(re.search(r"constexpr int width = (\d+);", data).group(1))
        panel_height = int(re.search(r"constexpr int height = (\d+);", data).group(1))
        offset = int(re.search(r"constexpr int rotation_offset = (\d+);", data).group(1))

        internal_rotation = (rotation + offset) & 3
        logical_width, logical_height = (
            (panel_height, panel_width) if internal_rotation & 1
            else (panel_width, panel_height)
        )
        self.assertEqual(
            (logical_width, logical_height),
            (240, 135),
            f"setRotation({rotation}) + ADV offset {offset} gives internal rotation {internal_rotation}",
        )


if __name__ == "__main__":
    unittest.main()
