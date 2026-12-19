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


def _import_audio_api():
    try:
        import pyaudiowpatch as pyaudio
    except ImportError as exc:
        raise RuntimeError(
            "Install dependencies with: python -m pip install -r requirements.txt"
        ) from exc
    return pyaudio


def get_wasapi_output_devices():
    """Return output devices as data, suitable for both CLI and GUI consumers."""
    pyaudio = _import_audio_api()
    with pyaudio.PyAudio() as audio:
        try:
            wasapi = audio.get_host_api_info_by_type(pyaudio.paWASAPI)
        except OSError as exc:
            raise RuntimeError(f"WASAPI is unavailable: {exc}") from exc

        found = []
        devices = audio.get_device_info_generator_by_host_api(
            host_api_index=wasapi["index"]
        )
        for device in devices:
            outputs = int(device.get("maxOutputChannels", 0))
            if outputs > 0:
                found.append({"index": int(device["index"]),
                              "name": str(device["name"]),
                              "channels": outputs,
                              "rate": int(device["defaultSampleRate"])})
        return found


def list_devices():
    devices = get_wasapi_output_devices()
    for device in devices:
        print(f"{device['index']}: {device['name']} "
              f"(WASAPI outputs={device['channels']}, rate={device['rate']})")
    if not devices:
        print("No WASAPI output devices found")


class WasapiLoopback:
    """Capture a real WASAPI loopback input device; never synthesize audio."""

    def __init__(self, device=None, channels=None):
        pyaudio = _import_audio_api()
        try:
            import numpy as np
        except ImportError as exc:
            raise RuntimeError(
                "Audio conversion requires numpy; install requirements.txt"
            ) from exc

        if channels is not None and channels < 1:
            raise ValueError("channels must be a positive integer")

        self.pyaudio = pyaudio
        self.np = np
        self.audio = pyaudio.PyAudio()
        self.stream = None

        try:
            wasapi = self.audio.get_host_api_info_by_type(pyaudio.paWASAPI)
            wasapi_index = int(wasapi["index"])
            if device is None:
                loopback_info = self.audio.get_default_wasapi_loopback()
            else:
                requested = self.audio.get_device_info_by_index(device)
                if not requested.get("isLoopbackDevice") and int(requested["hostApi"]) != wasapi_index:
                    raise ValueError(
                        "--device must be a WASAPI output device listed by --list-devices"
                    )
                loopback_info = self.audio.get_wasapi_loopback_analogue_by_index(device)

            if not loopback_info.get("isLoopbackDevice"):
                raise RuntimeError("The selected WASAPI device is not a loopback input")

            available_channels = int(loopback_info.get("maxInputChannels", 0))
            if available_channels < 1:
                raise RuntimeError("The WASAPI loopback device has no input channels")

            self.device_index = int(loopback_info["index"])
            self.device_name = str(loopback_info["name"])
            self.channels = min(channels or available_channels, available_channels)
            self.rate = int(loopback_info["defaultSampleRate"])
            if self.rate < 1:
                raise RuntimeError("The WASAPI loopback device reported an invalid sample rate")

            self.queue = queue.Queue(maxsize=64)
            self._pending = np.empty(0, dtype=np.int16)
            self._lock = threading.Lock()
            self.stream = self.audio.open(
                format=pyaudio.paInt16,
                channels=self.channels,
                rate=self.rate,
                input=True,
                input_device_index=self.device_index,
                frames_per_buffer=FRAMES_PER_PACKET,
                start=False,
                stream_callback=self._callback,
            )
        except BaseException:
            self.audio.terminate()
            raise

    def _callback(self, in_data, frame_count, time_info, status):
        if status:
            print(f"WASAPI capture status: {status}")
        if in_data:
            try:
                np = self.np
                interleaved = np.frombuffer(in_data, dtype="<i2")
                if interleaved.size % self.channels:
                    raise ValueError("WASAPI returned an incomplete interleaved audio frame")
                frames = interleaved.reshape((-1, self.channels))
                # Work in float32 so averaging multiple int16 channels cannot overflow.
                mono = frames.astype(np.float32).mean(axis=1)
                if self.rate != SAMPLE_RATE and mono.size:
                    count = max(1, round(len(mono) * SAMPLE_RATE / self.rate))
                    old_x = np.arange(len(mono), dtype=np.float64)
                    new_x = np.arange(count, dtype=np.float64) * self.rate / SAMPLE_RATE
                    mono = np.interp(new_x, old_x, mono)
                pcm = np.clip(np.rint(mono), -32768, 32767).astype("<i2")

                with self._lock:
                    self._pending = np.concatenate((self._pending, pcm))
                    while len(self._pending) >= FRAMES_PER_PACKET:
                        block = self._pending[:FRAMES_PER_PACKET].tobytes()
                        self._pending = self._pending[FRAMES_PER_PACKET:]
                        try:
                            self.queue.put_nowait(block)
                        except queue.Full:
                            try:
                                self.queue.get_nowait()
                            except queue.Empty:
                                pass
                            try:
                                self.queue.put_nowait(block)
                            except queue.Full:
                                pass
            except Exception as exc:
                print(f"WASAPI audio conversion failed: {exc}")
                return (None, self.pyaudio.paAbort)
        return (None, self.pyaudio.paContinue)

    def start(self):
        self.stream.start_stream()

    def close(self):
        if self.stream is not None:
            try:
                self.stream.stop_stream()
            except Exception as exc:
                print(f"WASAPI stream shutdown warning: {exc}")
            try:
                self.stream.close()
            except Exception as exc:
                print(f"WASAPI stream close warning: {exc}")
            self.stream = None
        try:
            self.audio.terminate()
        except Exception as exc:
            print(f"PortAudio shutdown warning: {exc}")


class WaveCueServer:
    def __init__(self, server_name="WaveCue PC", device=None, channels=None,
                 subscriber_timeout=30.0):
        self.server_name = server_name.replace("|", "_").replace("\r", " ").replace("\n", " ")
        self.registry = SubscriberRegistry(subscriber_timeout)
        self.stop_event = threading.Event()
        self._close_lock = threading.Lock()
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
        self._started = False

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

    def start(self):
        if self._started:
            return
        self._started = True
        try:
            self.capture.start()
            self.threads = [threading.Thread(target=self._discovery_loop, daemon=True),
                            threading.Thread(target=self._subscribe_loop, daemon=True),
                            threading.Thread(target=self._audio_loop, daemon=True)]
            for thread in self.threads:
                thread.start()
        except BaseException:
            self.close()
            raise
        print(
            f"WaveLink capturing {self.capture.device_name}; discovery UDP "
            f"{DISCOVERY_PORT}, audio UDP {DATA_PORT}; Ctrl+C to stop"
        )

    def wait(self):
        if not self._started:
            self.start()
        try:
            while not self.stop_event.is_set() and any(thread.is_alive() for thread in self.threads):
                time.sleep(0.5)
        except KeyboardInterrupt:
            pass
        finally:
            self.close()

    def run(self):
        try:
            self.start()
            self.wait()
        finally:
            self.close()

    def close(self):
        with self._close_lock:
            if self.stop_event.is_set():
                return
            self.stop_event.set()
            for sock in (self.discovery_socket, self.data_socket):
                try:
                    sock.close()
                except OSError:
                    pass
            self.capture.close()
            for thread in self.threads:
                thread.join(timeout=1.5)


def main(argv=None):
    import sys
    if argv is None:
        argv = sys.argv[1:]
    if not argv:
        from gui import launch_gui
        launch_gui(sys.modules[__name__])
        return 0
    parser = argparse.ArgumentParser(
        description="WaveLink PC-to-iPod UDP audio server (WASAPI loopback)"
    )
    parser.add_argument("--list-devices", action="store_true",
                        help="list WASAPI output devices and exit")
    parser.add_argument("--device", type=int,
                        help="WASAPI output device index from --list-devices; default: default output")
    parser.add_argument("--channels", type=int,
                        help="number of loopback channels to capture before mono downmix")
    parser.add_argument("--name", default="WaveCue PC",
                        help="server name advertised to clients")
    parser.add_argument("--subscriber-timeout", type=float, default=30.0,
                        help="expire idle subscribers in seconds")
    args = parser.parse_args(argv)
    if args.list_devices:
        try:
            list_devices()
        except RuntimeError as exc:
            parser.error(str(exc))
        return 0
    try:
        WaveCueServer(args.name, args.device, args.channels,
                      args.subscriber_timeout).run()
    except (OSError, RuntimeError, ValueError, LookupError) as exc:
        parser.error(str(exc))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
