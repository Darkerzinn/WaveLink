#ifndef WAVELINK_WASAPI_CAPTURE_H
#define WAVELINK_WASAPI_CAPTURE_H

#include <windows.h>
#include <stddef.h>
#include <stdint.h>

#define WL_MAX_AUDIO_DEVICES 32
#define WL_AUDIO_DEVICE_ID_CCH 512
#define WL_AUDIO_DEVICE_NAME_CCH 256
#define WL_AUDIO_ERROR_CCH 512

typedef struct {
    WCHAR id[WL_AUDIO_DEVICE_ID_CCH];
    WCHAR name[WL_AUDIO_DEVICE_NAME_CCH];
} WLAudioDevice;

typedef void (*WLAudioBlockCallback)(const int16_t *mono_44100,
                                     void *context);
typedef struct WLAudioCapture WLAudioCapture;

/* Enumerates active WASAPI render endpoints. Returns 1 on success, 0 on error. */
int wl_wasapi_enumerate_devices(WLAudioDevice *devices,
                                size_t capacity,
                                size_t *count,
                                WCHAR *error,
                                size_t error_capacity);

/* A NULL or empty device_id selects the current default render endpoint. */
WLAudioCapture *wl_wasapi_start(const WCHAR *device_id,
                                WLAudioBlockCallback callback,
                                void *context,
                                WCHAR *error,
                                size_t error_capacity);
void wl_wasapi_stop(WLAudioCapture *capture);
int wl_wasapi_is_running(const WLAudioCapture *capture);
void wl_wasapi_get_device_name(const WLAudioCapture *capture,
                               WCHAR *buffer,
                               size_t capacity);
void wl_wasapi_get_error(const WLAudioCapture *capture,
                         WCHAR *buffer,
                         size_t capacity);

#endif
