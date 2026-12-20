"""Protect every pre-AURA Mac binding, macro, combo, and encoder direction."""
import hashlib
import json
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
BINDING = re.compile(r"&\w+(?:[ \t]+(?!&)[^ \t\n<>;]+)*")
LAYER = re.compile(r'(\w+)\s*\{\s*display-name\s*=\s*"([^"]+)";\s*bindings\s*=\s*<(.*?)>;', re.S)


class MacInvariance(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = (ROOT / "config/lism.keymap").read_text()
        cls.aura = (ROOT / "config/lism-aura.dtsi").read_text()
        cls.baseline = json.loads((ROOT / "tests/mac-baseline.json").read_text())
        routes = re.findall(
            r'(host_\w+):\s*\w+\s*\{.*?bindings\s*=\s*<([^>]+)>,\s*<([^>]+)>;', cls.aura, re.S)
        cls.routes = {name: mac.strip() for name, mac, _aura in routes}

    def test_all_320_mac_positions(self):
        found = {}
        for m in LAYER.finditer(self.source):
            found[m.group(1)] = [self.routes.get(b[1:], b) for b in
                                 (x.group(0).strip() for x in BINDING.finditer(m.group(3)))]
        self.assertEqual(set(found), set(self.baseline["layers"]))
        for name, baseline in self.baseline["layers"].items():
            with self.subTest(layer=name):
                self.assertEqual(len(found[name]), 40)
                self.assertEqual(found[name], baseline["bindings"])

    def test_mac_macros_combos_and_timing_unchanged(self):
        preamble = self.source[:self.source.index("    keymap {")]
        preamble = preamble.replace('#include "lism-aura.dtsi"\n', '')
        self.assertEqual(hashlib.sha256(preamble.encode()).hexdigest(),
                         self.baseline["original_preamble_sha256"])

    def test_all_mac_encoder_bindings(self):
        for m in LAYER.finditer(self.source):
            tail = self.source[m.end():]
            sensor = re.match(r'\s*sensor-bindings\s*=\s*<(.*?)>;', tail, re.S)
            current = sensor.group(1).strip() if sensor else None
            old = self.baseline["layers"][m.group(1)]["sensor"]
            if current == "&host_shortcut_encoder":
                self.assertEqual(self.routes["host_encoder_cw"], "&kp LA(LG(LEFT))")
                self.assertEqual(self.routes["host_encoder_ccw"], "&kp LA(LG(RIGHT_ARROW))")
                self.assertIn('tap-ms = <5>;', self.aura)
                self.assertEqual(old, "&inc_dec_kp LA(LG(LEFT)) LA(LG(RIGHT_ARROW))")
            else:
                self.assertEqual(current, old)

    def test_no_new_layers_or_dependency_upgrade(self):
        self.assertEqual(len(list(LAYER.finditer(self.source))), 8)
        self.assertIn("revision: v0.3.0", (ROOT / "config/west.yml").read_text())
        self.assertNotIn("CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE", (ROOT / "Kconfig").read_text())


if __name__ == "__main__":
    unittest.main()
