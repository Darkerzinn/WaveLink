#!/usr/bin/env python3
"""Static assertions for the exact WaveLink v1 packet constants and audio framing."""
from pathlib import Path
s=Path(__file__).parents[1].joinpath('src/org/wavelink/client/MainActivity.java').read_text()
checks=['239.255.74.73','WAVECUE_DISCOVER_V1','49770','byte[] b={\'W\',\'V\',\'C\',\'1\',1,1,0,0}','n!=898','buf[o+5]!=2','44100']
for c in checks:
    assert c in s, f'missing protocol invariant: {c}'
print(f'PASS: {len(checks)} protocol invariants')
