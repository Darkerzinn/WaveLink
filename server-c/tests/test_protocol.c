#include "wavelink_protocol.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_query_and_subscribe(void)
{
    static const char query[] = "WAVECUE_DISCOVER_V1";
    static const uint8_t expected[] = {'W', 'V', 'C', '1', 1, 1, 0, 0};
    uint8_t packet[WL_SUBSCRIBE_SIZE];

    assert(sizeof query - 1u == 19u);
    assert(strcmp(query, WL_DISCOVERY_QUERY) == 0);
    wl_build_subscribe(packet);
    assert(memcmp(packet, expected, sizeof expected) == 0);
    assert(wl_is_subscribe(packet, sizeof packet));
    assert(!wl_is_subscribe(packet, sizeof packet - 1u));
    assert(!wl_is_subscribe(packet, sizeof packet + 1u));
    packet[7] = 1u;
    assert(!wl_is_subscribe(packet, sizeof packet));
    assert(!wl_is_subscribe(NULL, 0u));
}

static void test_discovery_response(void)
{
    static const char expected[] = "WAVECUE_SERVER_V1|49771|Studio_Name  One";
    const char name[] = "Studio|Name\r\nOne";
    uint8_t output[64];
    size_t written = 999u;

    memset(output, 0xa5, sizeof output);
    assert(wl_build_discovery_response(output, sizeof output, name, &written));
    assert(written == sizeof expected - 1u);
    assert(memcmp(output, expected, written) == 0);
    assert(output[written] == 0xa5u); /* No NUL terminator is appended. */

    written = 99u;
    assert(!wl_build_discovery_response(output, 1u, name, &written));
    assert(written == 0u);
    assert(!wl_build_discovery_response(output, sizeof output, NULL, &written));
    assert(!wl_build_discovery_response(output, sizeof output, name, NULL));
}

static void test_audio_packet(void)
{
    int16_t pcm[WL_AUDIO_SAMPLE_COUNT] = {0};
    uint8_t packet[WL_AUDIO_PACKET_SIZE + 1u];
    const uint32_t seq = UINT32_MAX;
    const uint32_t clock = UINT32_MAX - 440u;
    size_t i;

    pcm[0] = INT16_MIN;
    pcm[1] = -1;
    pcm[2] = 0;
    pcm[3] = 1;
    pcm[4] = INT16_MAX;
    memset(packet, 0xa5, sizeof packet);
    assert(wl_build_audio_packet(packet, WL_AUDIO_PACKET_SIZE, seq, clock, pcm));
    assert(memcmp(packet, "WVC1", 4u) == 0);
    assert(packet[4] == 1u && packet[5] == 2u);
    assert(packet[6] == 0u && packet[7] == 0u); /* flags */
    assert(packet[8] == 0xffu && packet[9] == 0xffu &&
           packet[10] == 0xffu && packet[11] == 0xffu);
    assert(packet[12] == 0xffu && packet[13] == 0xffu &&
           packet[14] == 0xfeu && packet[15] == 0x47u);
    assert(packet[16] == 0x00u && packet[17] == 0x80u);
    assert(packet[18] == 0xffu && packet[19] == 0xffu);
    assert(packet[20] == 0x00u && packet[21] == 0x00u);
    assert(packet[22] == 0x01u && packet[23] == 0x00u);
    assert(packet[24] == 0xffu && packet[25] == 0x7fu);
    assert(packet[WL_AUDIO_PACKET_SIZE] == 0xa5u);
    assert(!wl_build_audio_packet(packet, WL_AUDIO_PACKET_SIZE - 1u,
                                  seq, clock, pcm));
    assert(!wl_build_audio_packet(packet, sizeof packet, seq, clock, NULL));

    /* uint32 increments wrap modulo 2^32, independently of packet serialization. */
    assert((uint32_t)(seq + 1u) == 0u);
    assert((uint32_t)(clock + 441u) == 0u);
    for (i = 26u; i < WL_AUDIO_PACKET_SIZE; ++i) {
        assert(packet[i] == 0u);
    }
}

int main(void)
{
    assert(WL_DISCOVERY_PORT == 49770u);
    assert(WL_DATA_PORT == 49771u);
    assert(WL_AUDIO_SAMPLE_RATE == 44100u);
    assert(WL_AUDIO_SAMPLE_COUNT == 441u);
    assert(WL_AUDIO_PAYLOAD_SIZE == 882u);
    assert(WL_AUDIO_PACKET_SIZE == 898u);

    test_query_and_subscribe();
    test_discovery_response();
    test_audio_packet();
    puts("protocol tests passed");
    return 0;
}
