"""Unit tests only; no real WASAPI loopback device is used or validated."""
import struct
import unittest

from protocol import (AUDIO_HEADER, DATA_PORT, DISCOVERY_QUERY, PAYLOAD_BYTES,
                      discovery_response, parse_subscribe, serialize_audio,
                      serialize_subscribe)
from registry import SubscriberRegistry


class ProtocolTests(unittest.TestCase):
    def test_discovery_contract(self):
        self.assertEqual(DISCOVERY_QUERY, b"WAVECUE_DISCOVER_V1")
        self.assertEqual(discovery_response("PC"), b"WAVECUE_SERVER_V1|49771|PC")
        self.assertEqual(discovery_response("a|b\r\nc").decode(), "WAVECUE_SERVER_V1|49771|a_b  c")
        self.assertEqual(DATA_PORT, 49771)

    def test_subscribe_exact_network_order_bytes(self):
        expected = struct.pack("!4sBBH", b"WVC1", 1, 1, 0)
        self.assertEqual(serialize_subscribe(), expected)
        self.assertEqual(len(expected), 8)
        self.assertTrue(parse_subscribe(expected))
        for invalid in (expected + b"x", expected[:-1], b"NOPE" + expected[4:]):
            self.assertFalse(parse_subscribe(invalid))

    def test_audio_header_and_pcm_serialization(self):
        pcm = bytes(range(256)) * (PAYLOAD_BYTES // 256) + bytes(range(PAYLOAD_BYTES % 256))
        packet = serialize_audio(0x12345678, 0x90ABCDEF, pcm)
        self.assertEqual(len(packet), 16 + 882)
        self.assertEqual(packet[:16], struct.pack("!4sBBHII", b"WVC1", 1, 2, 0, 0x12345678, 0x90ABCDEF))
        self.assertEqual(AUDIO_HEADER.unpack(packet[:16]), (b"WVC1", 1, 2, 0, 0x12345678, 0x90ABCDEF))
        self.assertEqual(packet[16:], pcm)
        wrap = serialize_audio(-1, 0x1_0000_0001, pcm)
        self.assertEqual(AUDIO_HEADER.unpack(wrap[:16])[-2:], (0xFFFFFFFF, 1))
        with self.assertRaises(ValueError):
            serialize_audio(0, 0, pcm[:-1])


class RegistryTests(unittest.TestCase):
    def test_register_refresh_expire_and_deduplicate(self):
        now = [100.0]
        registry = SubscriberRegistry(timeout_seconds=5, clock=lambda: now[0])
        a, b = ("192.0.2.1", 5000), ("192.0.2.2", 6000)
        registry.register(a)
        self.assertEqual(registry.endpoints(), (a,))
        now[0] += 3
        registry.register(a)
        now[0] += 2
        registry.register(b)
        self.assertEqual(set(registry.endpoints()), {a, b})
        now[0] += 3
        self.assertEqual(registry.endpoints(), (b,))
        now[0] += 2
        self.assertEqual(registry.endpoints(), ())
        self.assertEqual(len(registry), 0)

    def test_timeout_must_be_positive(self):
        with self.assertRaises(ValueError):
            SubscriberRegistry(0)


if __name__ == "__main__":
    unittest.main()
