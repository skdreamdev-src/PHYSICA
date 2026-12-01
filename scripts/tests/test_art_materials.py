"""Checks that each scripted asset's Unreal material definitions match its Blender materials.

unreal_materials.json copies colours, metallic and roughness from the material() calls in the
asset's model.py; this test fails when either side changes without the other.
"""
import ast
import json
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
ASSETS = sorted(p.parent for p in (REPO / "Art" / "Source").glob("*/unreal_materials.json"))
MASTERS = {"Surface", "Glass", "Indicator"}


def blender_materials(model_path):
    """{name: {"color": [...], "metallic": x, "roughness": y, ...}} from material(...) calls."""
    tree = ast.parse(model_path.read_text(encoding="utf-8"))
    found = {}
    for node in ast.walk(tree):
        if not (isinstance(node, ast.Call) and getattr(node.func, "id", None) == "material"):
            continue
        if len(node.args) < 2 or not isinstance(node.args[0], ast.Constant):
            continue
        name = node.args[0].value
        if not name.startswith("M_") or name.startswith("M_Preview"):
            continue
        entry = {"color": list(ast.literal_eval(node.args[1])), "metallic": 0.0, "roughness": 0.5}
        for keyword in node.keywords:
            entry[keyword.arg] = ast.literal_eval(keyword.value)
        found[name] = entry
    return found


class ArtMaterialTests(unittest.TestCase):
    def test_assets_found(self):
        self.assertTrue(ASSETS, "no Art/Source/*/unreal_materials.json")

    def test_definitions_match_blender(self):
        for asset in ASSETS:
            with self.subTest(asset=asset.name):
                definitions = json.loads((asset / "unreal_materials.json").read_text(encoding="utf-8"))
                self.assertTrue(definitions["destination"].startswith("/Game/Art/"))
                blender = blender_materials(asset / "model.py")
                slots = {d["slot"]: d for d in definitions["instances"]}
                self.assertEqual(set(slots), set(blender), "one Unreal instance per Blender material")
                for name, source in blender.items():
                    instance = slots[name]
                    self.assertIn(instance["master"], MASTERS)
                    self.assertEqual(instance["vectors"]["BaseColor"], source["color"], f"{name} base colour")
                    scalars = instance.get("scalars", {})
                    self.assertAlmostEqual(scalars.get("Roughness", 0.5), source["roughness"], msg=f"{name} roughness")
                    if instance["master"] != "Glass":
                        self.assertAlmostEqual(scalars.get("Metallic", 0.0), source["metallic"], msg=f"{name} metallic")
                    # Blender emission only on materials that glow in Unreal, with the same colour.
                    if source.get("emission", 0.0) > 0.0:
                        self.assertIn(instance["master"], {"Surface", "Indicator"})
                        self.assertEqual(instance["vectors"].get("EmissiveColor"),
                                         list(source.get("emission_color") or source["color"]), f"{name} emission colour")
                    if source.get("transmission", 0.0) > 0.0:
                        self.assertEqual(instance["master"], "Glass", f"{name} transmits light, so it must be glass")


if __name__ == "__main__":
    unittest.main()
