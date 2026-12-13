"""Regression check for compiled route data and the offline browser build."""
import shutil
import unittest
from build_tideworks import ROOT, build


@unittest.skipUnless(shutil.which("g++"), "Requires a C++17 compiler")
class TideworksRoutes(unittest.TestCase):
    def test_layout_and_browser_match(self):
        self.assertEqual((ROOT/'docs/Tideworks.html').read_text(), build())
