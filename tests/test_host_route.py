from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class HostRouting(unittest.TestCase):
    def test_production_c_routing(self):
        for split in (0, 1):
            with self.subTest(split=split), tempfile.TemporaryDirectory() as directory:
                executable = str(Path(directory) / "host-route")
                subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-Wall", "-Wextra",
                                "-Werror", f"-DCONFIG_ZMK_SPLIT={split}",
                                "-I", str(ROOT / "tests/stubs"),
                                str(ROOT / "tests/host_route_test.c"), "-o", executable], check=True)
                subprocess.run([executable], check=True)


if __name__ == "__main__":
    unittest.main()
