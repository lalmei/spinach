from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOXYFILE = ROOT / "Doxyfile"
DOXYGEN_XML = ROOT / "build" / "doxygen" / "xml"
API_DIR = ROOT / "docs" / "reference" / "api"
DOXYBOOK_CONFIG = ROOT / ".doxybook" / "config.json"
TOOLS_DIR = ROOT / ".tools"
DOXYBOOK2 = TOOLS_DIR / "bin" / "doxybook2"
PUBLIC_HEADERS = ROOT / "include" / "spinach"
