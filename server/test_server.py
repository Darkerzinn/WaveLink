"""Unit tests only; no real WASAPI loopback device is used or validated."""
import struct
import io
import contextlib
import queue
import types
import unittest
from unittest.mock import patch

import server
from gui import _QueueWriter, get_lan_ip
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


class DeviceEnumerationTests(unittest.TestCase):
    def test_enumeration_returns_structured_wasapi_outputs(self):
        class FakeAudio:
            def __enter__(self): return self
            def __exit__(self, *args): pass
            def get_host_api_info_by_type(self, kind): return {"index": 7}
            def get_device_info_generator_by_host_api(self, host_api_index):
                self.asserted = host_api_index
                return iter([
                    {"index": 2, "name": "Speakers", "maxOutputChannels": 2,
                     "defaultSampleRate": 48000},
                    {"index": 3, "name": "Mic", "maxOutputChannels": 0,
                     "defaultSampleRate": 44100},
                ])
        class FakePA:
            paWASAPI = 13
            PyAudio = FakeAudio
        with patch.object(server, "_import_audio_api", return_value=FakePA):
            self.assertEqual(server.get_wasapi_output_devices(), [
                {"index": 2, "name": "Speakers", "channels": 2, "rate": 48000}
            ])

    def test_list_devices_preserves_human_readable_cli(self):
        with patch.object(server, "get_wasapi_output_devices", return_value=[
            {"index": 4, "name": "Speakers", "channels": 2, "rate": 44100}
        ]), contextlib.redirect_stdout(io.StringIO()) as output:
            server.list_devices()
        self.assertIn("4: Speakers (WASAPI outputs=2, rate=44100)", output.getvalue())

    def test_lan_ip_utility_has_fallback_value(self):
        class FakeSocket:
            def connect(self, address): raise OSError("offline")
            def close(self): pass
        with patch("gui.socket.socket", return_value=FakeSocket()), \
             patch("gui.socket.getaddrinfo", side_effect=OSError("offline")):
            self.assertEqual(get_lan_ip(), "Indisponível")

    def test_no_arguments_launches_gui_only(self):
        fake_gui = types.ModuleType("gui")
        fake_gui.launch_gui = lambda module: None
        with patch.dict("sys.modules", {"gui": fake_gui}), \
             patch.object(server, "WaveCueServer", side_effect=AssertionError("CLI server started")):
            self.assertEqual(server.main([]), 0)


class GuiUtilityTests(unittest.TestCase):
    def test_queue_writer_delivers_lines_and_flushes_partial_text(self):
        events = queue.Queue()
        writer = _QueueWriter(events)
        writer.write("captura ativa\nWASAPI ")
        writer.write("pronto\n")
        writer.write("final")
        writer.flush()
        self.assertEqual(events.get_nowait(), ("log", "captura ativa"))
        self.assertEqual(events.get_nowait(), ("log", "WASAPI pronto"))
        self.assertEqual(events.get_nowait(), ("log", "final"))


if __name__ == "__main__":
    unittest.main()
