import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from render import ROOT, load_tracks


class Tracks(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name) / "tracks.json"
        self.rows = {
            "blue": [[100, 25, 30], [102, 35, 60]],
            "red": [[136, 0, 960]],
            "purple": [[164, 100, 120], [261, 540, 0]]
        }

    def sample(self):
        self.path.write_text(json.dumps(self.rows))
        return [tuple(map(float, row.split()))
                for row in load_tracks(self.path).splitlines()]

    def test_preset_length(self):
        lines = load_tracks(ROOT/"presets/default.json").splitlines()
        self.assertEqual(len(lines), 67+30+98)

    def test_interpolation_and_held_endpoints(self):
        data = self.sample()
        self.assertEqual(data[0], (25, 30))
        self.assertEqual(data[2], (30, 45))
        self.assertEqual(data[66], (35, 60))
        self.assertEqual(data[67], (0, 960))
        self.assertEqual(data[-1], (540, 0))

    def test_invalid_keys(self):
        for bad in ([], [[98, 1, 1]], [[105, 0, 0], [105, 10, 23]],
                    [[120, 541, 0]], [[122, 12, -1]], [[123, float("nan"), 50]],
                    [[110, 0, 3], [109, 0, 3]], [[120, 0, False]]):
            with self.subTest(rows=bad), self.assertRaises(ValueError):
                self.rows["blue"] = bad
                self.sample()

    def test_no_overwrite(self):
        out = self.path.with_suffix(".mp4")
        out.write_bytes(b"original")
        proc = subprocess.run([sys.executable, ROOT/"render.py", "--demo", "-o", out],
                              capture_output=True)
        self.assertEqual(proc.returncode, 2)
        self.assertEqual(out.read_bytes(), b"original")


if __name__ == "__main__":
    unittest.main()
