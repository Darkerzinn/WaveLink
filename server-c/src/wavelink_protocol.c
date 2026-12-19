#include "wavelink_protocol.h"

#include <limits.h>
#include <string.h>

_Static_assert(CHAR_BIT == 8, "WaveLink protocol requires 8-bit bytes");
_Static_assert(sizeof(int16_t) == 2, "WaveLink protocol requires int16_t");

static const uint8_t wl_magic_bytes[4] = {'W', 'V', 'C', '1'};

void wl_build_subscribe(uint8_t out[WL_SUBSCRIBE_SIZE])
{
    if (out == NULL) {
        return;
    }
    memcpy(out, wl_magic_bytes, sizeof wl_magic_bytes);
    out[4] = (uint8_t)WL_PROTOCOL_VERSION;
    out[5] = (uint8_t)WL_SUBSCRIBE_TYPE;
    out[6] = 0u;
    out[7] = 0u;
}

int wl_is_subscribe(const uint8_t *data, size_t length)
{
    uint8_t expected[WL_SUBSCRIBE_SIZE];
    if (data == NULL || length != WL_SUBSCRIBE_SIZE) {
        return 0;
    }
    wl_build_subscribe(expected);
    return memcmp(data, expected, sizeof expected) == 0;
}

int wl_build_discovery_response(uint8_t *out, size_t capacity,
                                const char *name, size_t *written)
{
    static const char prefix[] = "WAVECUE_SERVER_V1|49771|";
    size_t name_length;
    size_t total;
    size_t i;

    if (written != NULL) {
        *written = 0u;
    }
    if (out == NULL || name == NULL || written == NULL) {
        return 0;
    }
    name_length = strlen(name);
    if (name_length > SIZE_MAX - (sizeof prefix - 1u)) {
        return 0;
    }
    total = (sizeof prefix - 1u) + name_length;
    if (capacity < total) {
        return 0;
    }
    memcpy(out, prefix, sizeof prefix - 1u);
    for (i = 0u; i < name_length; ++i) {
        const unsigned char ch = (unsigned char)name[i];
        if (ch == (unsigned char)'|') {
            out[(sizeof prefix - 1u) + i] = (uint8_t)'_';
        } else if (ch == (unsigned char)'\r' || ch == (unsigned char)'\n') {
            out[(sizeof prefix - 1u) + i] = (uint8_t)' ';
        } else {
            out[(sizeof prefix - 1u) + i] = (uint8_t)ch;
        }
    }
    *written = total;
    return 1;
}

static void wl_write_u32_be(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

int wl_build_audio_packet(uint8_t *out, size_t capacity, uint32_t seq,
                          uint32_t sample_clock,
                          const int16_t pcm[WL_AUDIO_SAMPLE_COUNT])
{
    size_t i;
    if (out == NULL || pcm == NULL || capacity < WL_AUDIO_PACKET_SIZE) {
        return 0;
    }
    memcpy(out, wl_magic_bytes, sizeof wl_magic_bytes);
    out[4] = (uint8_t)WL_PROTOCOL_VERSION;
    out[5] = (uint8_t)WL_AUDIO_TYPE;
    out[6] = 0u;
    out[7] = 0u;
    wl_write_u32_be(out + 8u, seq);
    wl_write_u32_be(out + 12u, sample_clock);

    for (i = 0u; i < WL_AUDIO_SAMPLE_COUNT; ++i) {
        const uint16_t bits = (uint16_t)pcm[i];
        const size_t offset = WL_AUDIO_HEADER_SIZE + (i * 2u);
        out[offset] = (uint8_t)(bits & 0xffu);
        out[offset + 1u] = (uint8_t)(bits >> 8);
    }
    return 1;
}
