"""Conservative source guard for common UnrealHeaderTool reflection mistakes."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1] / "unreal/MGRemaster/Source"

class UnrealReflection(unittest.TestCase):
    def test_reflected_declarations(self):
        for path in ROOT.rglob("*.h"):
            source = path.read_text(encoding="utf-8")
            for match in re.finditer(
                r"(?m)^\s*(UFUNCTION|UPROPERTY)\(([^\n]*)\)\s*\n\s*([^;{\n]+)",
                source,
            ):
                macro, specifiers, declaration = match.groups()
                line = source.count("\n", 0, match.start()) + 1
                with self.subTest(file=path.name, line=line):
                    # Native namespace-qualified types are not reflected UHT types.
                    # Ignore initializers, which may legitimately use scoped enums.
                    signature = declaration.split("=", 1)[0]
                    self.assertNotRegex(signature, r"\b\w+::\w+")
                    if macro == "UFUNCTION" and "BlueprintPure" in specifiers:
                        self.assertNotRegex(signature, r"^\s*void\s+\w+\s*\(")

    def test_generated_header_is_last_include(self):
        for path in ROOT.rglob("*.h"):
            includes = re.findall(r'^\s*#\s*include\s*["<]([^">]+)[">]', path.read_text(encoding="utf-8"), re.M)
            generated = [name for name in includes if name.endswith(".generated.h")]
            if generated:
                with self.subTest(file=path.name):
                    self.assertEqual(generated, [path.stem + ".generated.h"])
                    self.assertEqual(includes[-1], generated[0])
