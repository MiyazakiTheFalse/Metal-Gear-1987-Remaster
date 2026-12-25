"""Compile editor scripts without importing Unreal or executing asset generation."""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

class UnrealPythonSyntax(unittest.TestCase):
    def test_editor_scripts_parse(self):
        paths = sorted((ROOT / 'unreal' / 'MGRemaster' / 'Python').rglob('*.py'))
        self.assertTrue(paths)
        paths.extend(sorted((ROOT / 'unreal' / 'MGRemaster' / 'Content' / 'Python').rglob('*.py')))
        paths.append(ROOT / 'tools' / 'prepare_unreal_content.py')
        for path in paths:
            with self.subTest(path=str(path.relative_to(ROOT))):
                compile(path.read_bytes(), str(path), 'exec')
