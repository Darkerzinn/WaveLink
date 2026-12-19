#!/usr/bin/env python3
"""Export the existing WaveLink icon into opaque iOS app-icon PNG resources."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "design" / "CydiaIcon.png"
OUTPUT = ROOT / "ios" / "Resources"
BACKGROUND = (39, 13, 76, 255)  # sampled from the existing icon's purple field
SIZES = {
    "Icon.png": 57,
    "Icon@2x.png": 114,
    "Icon-60@2x.png": 120,
    "Icon-60@3x.png": 180,
    "Icon-40@2x.png": 80,
    "Icon-29@2x.png": 58,
    "Icon-76@2x.png": 152,
}

OUTPUT.mkdir(parents=True, exist_ok=True)
source = Image.open(SOURCE).convert("RGBA")
base = Image.new("RGBA", source.size, BACKGROUND)
opaque = Image.alpha_composite(base, source).convert("RGB")
for filename, size in SIZES.items():
    icon = opaque.resize((size, size), Image.Resampling.LANCZOS)
    icon.save(OUTPUT / filename, format="PNG", optimize=True)
large = opaque.resize((512, 512), Image.Resampling.LANCZOS)
large.save(ROOT / "design" / "wavelink_app_icon_512.png", format="PNG", optimize=True)
print(f"Exported {len(SIZES)} icons from {SOURCE} into {OUTPUT}")
