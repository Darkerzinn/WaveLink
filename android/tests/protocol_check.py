#!/usr/bin/env python3
"""Static checks for WaveLink v1 framing and Android API compatibility metadata."""
from pathlib import Path

root = Path(__file__).parents[2]
source = root / "android/src/org/wavelink/client/MainActivity.java"
manifest = root / "android/AndroidManifest.xml"
text = source.read_text()
xml = manifest.read_text()
checks = [
    ("239.255.74.73" in text, "multicast group"),
    ("WAVECUE_DISCOVER_V1" in text, "discovery query"),
    ("49770" in text and "49771" in text, "UDP ports"),
    ("byte[] packet = {'W', 'V', 'C', '1', 1, 1, 0, 0};" in text, "subscribe packet"),
    ("length != 898" in text, "audio packet length"),
    ("buffer[offset + 5] != 2" in text, "PCM packet format"),
    ("44100" in text and "882" in text, "audio sample framing"),
    ('android:minSdkVersion="14"' in xml, "Android 4.0 minimum API"),
    ('android:targetSdkVersion="36"' in xml, "Android 16 target API"),
    ("NEARBY_WIFI_DEVICES" in xml and "requestPermissions" in text, "modern local-network permission"),
    ("Build.VERSION.SDK_INT >= 21" in text and "Build.VERSION.SDK_INT >= 33" in text, "guarded recent APIs"),
]
for ok, name in checks:
    assert ok, "missing invariant: " + name
print("PASS: %d WaveLink protocol and compatibility invariants" % len(checks))
