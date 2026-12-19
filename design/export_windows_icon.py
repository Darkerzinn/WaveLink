#!/usr/bin/env python3
"""Build a multi-resolution Windows ICO from the existing WaveLink Cydia icon."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "design" / "CydiaIcon.png"
OUTPUT = ROOT / "server-c" / "resources" / "wavelink.ico"
BACKGROUND = (39, 13, 76, 255)

OUTPUT.parent.mkdir(parents=True, exist_ok=True)
source = Image.open(SOURCE).convert("RGBA")
base = Image.new("RGBA", source.size, BACKGROUND)
icon = Image.alpha_composite(base, source)
icon.save(OUTPUT, format="ICO", sizes=[(16, 16), (24, 24), (32, 32), (40, 40), (48, 48), (64, 64), (96, 96)])
print(f"Wrote {OUTPUT} from {SOURCE}")
