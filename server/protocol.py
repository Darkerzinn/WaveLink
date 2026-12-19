"""WaveCue UDP protocol constants and packet serialization."""
import struct

DISCOVERY_GROUP = "239.255.74.73"
DISCOVERY_PORT = 49770
DATA_PORT = 49771
DISCOVERY_QUERY = b"WAVECUE_DISCOVER_V1"
MAGIC = b"WVC1"
VERSION = 1
TYPE_SUBSCRIBE = 1
TYPE_AUDIO = 2
SUBSCRIBE = struct.Struct("!4sBBH")
AUDIO_HEADER = struct.Struct("!4sBBHII")
FRAMES_PER_PACKET = 441
SAMPLE_RATE = 44_100
CHANNELS = 1
SAMPLE_BYTES = 2
PAYLOAD_BYTES = FRAMES_PER_PACKET * SAMPLE_BYTES


def serialize_subscribe() -> bytes:
    return SUBSCRIBE.pack(MAGIC, VERSION, TYPE_SUBSCRIBE, 0)


def parse_subscribe(packet: bytes) -> bool:
    return len(packet) == SUBSCRIBE.size and packet == serialize_subscribe()


def serialize_audio(sequence: int, sample_clock: int, pcm: bytes) -> bytes:
    if len(pcm) != PAYLOAD_BYTES:
        raise ValueError(f"PCM payload must be exactly {PAYLOAD_BYTES} bytes")
    return AUDIO_HEADER.pack(MAGIC, VERSION, TYPE_AUDIO, 0,
                             sequence & 0xFFFFFFFF, sample_clock & 0xFFFFFFFF) + pcm


def discovery_response(server_name: str) -> bytes:
    clean_name = server_name.replace("|", "_").replace("\r", " ").replace("\n", " ")
    return f"WAVECUE_SERVER_V1|{DATA_PORT}|{clean_name}".encode("utf-8")
