"""WaveCue server: Windows WASAPI loopback audio to subscribed UDP clients."""
import argparse
import queue
import socket
import threading
import time

from protocol import (AUDIO_HEADER, DATA_PORT, DISCOVERY_GROUP, DISCOVERY_PORT,
                      DISCOVERY_QUERY, FRAMES_PER_PACKET, PAYLOAD_BYTES,
                      SAMPLE_RATE, discovery_response, parse_subscribe,
                      serialize_audio)
from registry import SubscriberRegistry


def list_devices():
    try:
        import sounddevice as sd
    except ImportError as exc:
        raise RuntimeError("Install dependencies with: python -m pip install -r requirements.txt") from exc
    for index, device in enumerate(sd.query_devices()):
        if device.get("max_output_channels", 0) > 0:
            print(f"{index}: {device['name']} (outputs={device['max_output_channels']}, rate={device['default_samplerate']})")


class WasapiLoopback:
    """Capture WASAPI render audio; no synthetic/fallback samples are generated."""
    def __init__(self, device=None, channels=None):
        try:
            import sounddevice as sd
            import numpy as np
        except ImportError as exc:
            raise RuntimeError("Audio capture requires sounddevice and numpy; install requirements.txt") from exc
        if not hasattr(sd, "WasapiSettings"):
            raise RuntimeError("WASAPI loopback is available only on Windows with PortAudio WASAPI")
        self.sd, self.np = sd, np
        devices = sd.query_devices()
        if device is None:
            candidates = [i for i, d in enumerate(devices) if d.get("max_output_channels", 0) > 0]
            if not candidates:
                raise RuntimeError("No audio output device found")
            device = candidates[0]
        info = sd.query_devices(device)
        if info.get("max_output_channels", 0) < 1:
            raise RuntimeError("Selected device has no output channels for loopback")
        self.channels = min(channels or info["max_output_channels"], info["max_output_channels"])
        self.rate = int(info["default_samplerate"])
        self.queue = queue.Queue(maxsize=64)
        self._pending = np.empty(0, dtype=np.float32)
        self._lock = threading.Lock()
        self.stream = sd.InputStream(device=device, samplerate=self.rate,
                                     channels=self.channels, dtype="float32",
                                     blocksize=0, extra_settings=sd.WasapiSettings(loopback=True),
                                     callback=self._callback)

    def _callback(self, indata, frames, time_info, status):
        if status:
            # Audio callback status is diagnostic; never substitute fabricated audio.
            print(f"WASAPI capture status: {status}")
        np = self.np
        mono = np.asarray(indata, dtype=np.float32).mean(axis=1)
        if self.rate != SAMPLE_RATE and len(mono):
            count = max(1, round(len(mono) * SAMPLE_RATE / self.rate))
            old_x = np.arange(len(mono), dtype=np.float64)
            new_x = np.arange(count, dtype=np.float64) * self.rate / SAMPLE_RATE
            mono = np.interp(new_x, old_x, mono).astype(np.float32)
        # Clamp before conversion, then serialize signed PCM little-endian.
        samples = (np.clip(mono, -1.0, 1.0) * 32767.0).astype("<i2")
        with self._lock:
            self._pending = np.concatenate((self._pending, samples))
            while len(self._pending) >= FRAMES_PER_PACKET:
                block = self._pending[:FRAMES_PER_PACKET].tobytes()
                self._pending = self._pending[FRAMES_PER_PACKET:]
                try:
                    self.queue.put_nowait(block)
                except queue.Full:
                    # Drop the oldest queued block to bound latency under load.
                    try:
                        self.queue.get_nowait()
                        self.queue.put_nowait(block)
                    except queue.Empty:
                        pass

    def start(self):
        self.stream.start()

    def close(self):
        self.stream.stop()
        self.stream.close()


class WaveCueServer:
    def __init__(self, server_name="WaveCue PC", device=None, channels=None,
                 subscriber_timeout=30.0):
        self.server_name = server_name.replace("|", "_").replace("\r", " ").replace("\n", " ")
        self.registry = SubscriberRegistry(subscriber_timeout)
        self.stop_event = threading.Event()
        self.capture = WasapiLoopback(device, channels)
        self.data_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.discovery_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
        self.discovery_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.discovery_socket.bind(("", DISCOVERY_PORT))
        membership = socket.inet_aton(DISCOVERY_GROUP) + socket.inet_aton("0.0.0.0")
        self.discovery_socket.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, membership)
        self.discovery_socket.settimeout(0.5)
        self.data_socket.bind(("", DATA_PORT))
        self.threads = []

    def _discovery_loop(self):
        while not self.stop_event.is_set():
            try:
                packet, origin = self.discovery_socket.recvfrom(2048)
                if packet == DISCOVERY_QUERY:
                    self.discovery_socket.sendto(discovery_response(self.server_name), origin)
            except socket.timeout:
                continue
            except OSError:
                if not self.stop_event.is_set():
                    raise

    def _subscribe_loop(self):
        self.data_socket.settimeout(0.5)
        while not self.stop_event.is_set():
            try:
                packet, origin = self.data_socket.recvfrom(2048)
                if parse_subscribe(packet):
                    self.registry.register(origin)
                    print(f"Subscribed: {origin[0]}:{origin[1]}")
            except socket.timeout:
                continue
            except OSError:
                if not self.stop_event.is_set():
                    raise

    def _audio_loop(self):
        sequence = sample_clock = 0
        while not self.stop_event.is_set():
            try:
                pcm = self.capture.queue.get(timeout=0.5)
            except queue.Empty:
                continue
            packet = serialize_audio(sequence, sample_clock, pcm)
            for endpoint in self.registry.endpoints():
                try:
                    self.data_socket.sendto(packet, endpoint)
                except OSError as exc:
                    print(f"UDP send to {endpoint} failed: {exc}")
            sequence = (sequence + 1) & 0xFFFFFFFF
            sample_clock = (sample_clock + FRAMES_PER_PACKET) & 0xFFFFFFFF

    def run(self):
        self.capture.start()
        self.threads = [threading.Thread(target=self._discovery_loop, daemon=True),
                        threading.Thread(target=self._subscribe_loop, daemon=True),
                        threading.Thread(target=self._audio_loop, daemon=True)]
        for thread in self.threads:
            thread.start()
        print(f"WaveCue listening: discovery UDP {DISCOVERY_PORT}, audio UDP {DATA_PORT}; Ctrl+C to stop")
        try:
            while any(thread.is_alive() for thread in self.threads):
                time.sleep(0.5)
        except KeyboardInterrupt:
            pass
        finally:
            self.close()

    def close(self):
        if self.stop_event.is_set():
            return
        self.stop_event.set()
        for sock in (self.discovery_socket, self.data_socket):
            try:
                sock.close()
            except OSError:
                pass
        try:
            self.capture.close()
        except Exception as exc:
            print(f"Audio stream shutdown warning: {exc}")
        for thread in self.threads:
            thread.join(timeout=1.5)


def main(argv=None):
    parser = argparse.ArgumentParser(description="WaveCue PC-to-iPod UDP audio server (Windows WASAPI loopback)")
    parser.add_argument("--list-devices", action="store_true", help="list audio output devices and exit")
    parser.add_argument("--device", type=int, help="sounddevice output device index for WASAPI loopback")
    parser.add_argument("--channels", type=int, help="number of output channels to downmix (default: all)")
    parser.add_argument("--name", default="WaveCue PC", help="server name advertised to clients")
    parser.add_argument("--subscriber-timeout", type=float, default=30.0, help="expire idle subscribers in seconds")
    args = parser.parse_args(argv)
    if args.list_devices:
        list_devices()
        return 0
    try:
        WaveCueServer(args.name, args.device, args.channels, args.subscriber_timeout).run()
    except (OSError, RuntimeError, ValueError) as exc:
        parser.error(str(exc))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
