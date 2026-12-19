#ifndef WAVELINK_PROTOCOL_H
#define WAVELINK_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WL_DISCOVERY_MULTICAST "239.255.74.73"
#define WL_DISCOVERY_PORT 49770u
#define WL_DATA_PORT 49771u
#define WL_DISCOVERY_QUERY "WAVECUE_DISCOVER_V1"
#define WL_MAGIC "WVC1"
#define WL_PROTOCOL_VERSION 1u
#define WL_SUBSCRIBE_TYPE 1u
#define WL_AUDIO_TYPE 2u
#define WL_SUBSCRIBE_SIZE 8u
#define WL_AUDIO_HEADER_SIZE 16u
#define WL_AUDIO_SAMPLE_COUNT 441u
#define WL_AUDIO_SAMPLE_RATE 44100u
#define WL_AUDIO_PAYLOAD_SIZE (WL_AUDIO_SAMPLE_COUNT * 2u)
#define WL_AUDIO_PACKET_SIZE (WL_AUDIO_HEADER_SIZE + WL_AUDIO_PAYLOAD_SIZE)

/* Builders return 1 on success and 0 on invalid arguments or insufficient capacity. */
void wl_build_subscribe(uint8_t out[WL_SUBSCRIBE_SIZE]);
int wl_is_subscribe(const uint8_t *data, size_t length);
int wl_build_discovery_response(uint8_t *out, size_t capacity,
                                const char *name, size_t *written);
int wl_build_audio_packet(uint8_t *out, size_t capacity, uint32_t seq,
                          uint32_t sample_clock,
                          const int16_t pcm[WL_AUDIO_SAMPLE_COUNT]);

#ifdef __cplusplus
}
#endif

#endif
