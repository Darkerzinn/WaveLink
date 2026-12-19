#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <initguid.h>
#include "wasapi_capture.h"
#include "wavelink_protocol.h"

#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <mmdeviceapi.h>
#include <propidl.h>
#include <propsys.h>
#include <mmreg.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct WLAudioCapture {
    HANDLE thread;
    HANDLE stop_event;
    HANDLE ready_event;
    CRITICAL_SECTION error_lock;
    volatile LONG running;
    WLAudioBlockCallback callback;
    void *context;
    WCHAR device_id[WL_AUDIO_DEVICE_ID_CCH];
    WCHAR device_name[WL_AUDIO_DEVICE_NAME_CCH];
    WCHAR error[WL_AUDIO_ERROR_CCH];
};

typedef struct {
    double previous;
    double next_position;
    uint64_t input_index;
    unsigned output_count;
    int have_previous;
    int16_t block[WL_AUDIO_SAMPLE_COUNT];
    unsigned source_rate;
    WLAudioBlockCallback callback;
    void *context;
} WLResampler;

static const GUID wl_subformat_pcm = {
    0x00000001, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}
};
static const GUID wl_subformat_float = {
    0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}
};

static void copy_wide(WCHAR *destination, size_t capacity, const WCHAR *source)
{
    size_t i = 0u;
    if (destination == NULL || capacity == 0u) return;
    if (source != NULL) {
        while (i + 1u < capacity && source[i] != L'\0') {
            destination[i] = source[i];
            ++i;
        }
    }
    destination[i] = L'\0';
}

static void set_error(WCHAR *buffer, size_t capacity, const WCHAR *operation,
                      HRESULT hr)
{
    if (buffer == NULL || capacity == 0u) return;
    if (operation == NULL) operation = L"WASAPI";
    _snwprintf(buffer, capacity - 1u, L"%ls falhou (HRESULT 0x%08lX)",
               operation, (unsigned long)hr);
    buffer[capacity - 1u] = L'\0';
}

static void set_capture_error(WLAudioCapture *capture, const WCHAR *operation,
                              HRESULT hr)
{
    WCHAR message[WL_AUDIO_ERROR_CCH];
    if (capture == NULL) return;
    set_error(message, WL_AUDIO_ERROR_CCH, operation, hr);
    EnterCriticalSection(&capture->error_lock);
    copy_wide(capture->error, WL_AUDIO_ERROR_CCH, message);
    LeaveCriticalSection(&capture->error_lock);
}

static void set_capture_message(WLAudioCapture *capture, const WCHAR *message)
{
    if (capture == NULL) return;
    EnterCriticalSection(&capture->error_lock);
    copy_wide(capture->error, WL_AUDIO_ERROR_CCH, message);
    LeaveCriticalSection(&capture->error_lock);
}

static int apartment_enter(WCHAR *error, size_t capacity)
{
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        set_error(error, capacity, L"CoInitializeEx", hr);
        return 0;
    }
    return 1;
}

static void device_friendly_name(IMMDevice *device, WCHAR *name, size_t capacity)
{
    IPropertyStore *store = NULL;
    PROPVARIANT value;
    HRESULT hr;
    copy_wide(name, capacity, L"Dispositivo de áudio");
    PropVariantInit(&value);
    hr = IMMDevice_OpenPropertyStore(device, STGM_READ, &store);
    if (SUCCEEDED(hr)) {
        hr = IPropertyStore_GetValue(store, &PKEY_Device_FriendlyName, &value);
        if (SUCCEEDED(hr) && value.vt == VT_LPWSTR && value.pwszVal != NULL)
            copy_wide(name, capacity, value.pwszVal);
    }
    PropVariantClear(&value);
    if (store != NULL) IPropertyStore_Release(store);
}

int wl_wasapi_enumerate_devices(WLAudioDevice *devices, size_t capacity,
                                size_t *count, WCHAR *error,
                                size_t error_capacity)
{
    IMMDeviceEnumerator *enumerator = NULL;
    IMMDeviceCollection *collection = NULL;
    UINT total = 0u;
    UINT index;
    size_t copied = 0u;
    HRESULT hr;
    int com_initialized = 0;

    if (count != NULL) *count = 0u;
    if (error != NULL && error_capacity > 0u) error[0] = L'\0';
    if (count == NULL || (capacity > 0u && devices == NULL)) {
        if (error != NULL && error_capacity > 0u)
            copy_wide(error, error_capacity, L"Argumento inválido ao enumerar dispositivos");
        return 0;
    }
    if (!apartment_enter(error, error_capacity)) return 0;
    com_initialized = 1;

    hr = CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                          &IID_IMMDeviceEnumerator, (void **)&enumerator);
    if (FAILED(hr)) {
        set_error(error, error_capacity, L"CoCreateInstance(MMDeviceEnumerator)", hr);
        goto fail;
    }
    hr = IMMDeviceEnumerator_EnumAudioEndpoints(enumerator, eRender,
                                                 DEVICE_STATE_ACTIVE, &collection);
    if (FAILED(hr)) {
        set_error(error, error_capacity, L"EnumAudioEndpoints", hr);
        goto fail;
    }
    hr = IMMDeviceCollection_GetCount(collection, &total);
    if (FAILED(hr)) {
        set_error(error, error_capacity, L"IMMDeviceCollection::GetCount", hr);
        goto fail;
    }

    for (index = 0u; index < total && copied < capacity; ++index) {
        IMMDevice *device = NULL;
        LPWSTR id = NULL;
        hr = IMMDeviceCollection_Item(collection, index, &device);
        if (FAILED(hr)) continue;
        hr = IMMDevice_GetId(device, &id);
        if (SUCCEEDED(hr) && id != NULL) {
            copy_wide(devices[copied].id, WL_AUDIO_DEVICE_ID_CCH, id);
            device_friendly_name(device, devices[copied].name,
                                 WL_AUDIO_DEVICE_NAME_CCH);
            ++copied;
        }
        if (id != NULL) CoTaskMemFree(id);
        IMMDevice_Release(device);
    }
    *count = copied;
    if (collection != NULL) IMMDeviceCollection_Release(collection);
    if (enumerator != NULL) IMMDeviceEnumerator_Release(enumerator);
    if (com_initialized) CoUninitialize();
    return 1;

fail:
    if (collection != NULL) IMMDeviceCollection_Release(collection);
    if (enumerator != NULL) IMMDeviceEnumerator_Release(enumerator);
    if (com_initialized) CoUninitialize();
    return 0;
}

static int get_format_info(const WAVEFORMATEX *format, int *is_float,
                           unsigned *container_bits, unsigned *valid_bits)
{
    GUID subtype;
    unsigned valid;
    if (format == NULL || format->nChannels == 0u ||
        format->nSamplesPerSec == 0u || format->nBlockAlign == 0u)
        return 0;
    valid = format->wBitsPerSample;
    if (format->wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
        format->cbSize >= (USHORT)sizeof(WAVEFORMATEXTENSIBLE) -
                          (USHORT)sizeof(WAVEFORMATEX)) {
        const WAVEFORMATEXTENSIBLE *ext = (const WAVEFORMATEXTENSIBLE *)format;
        subtype = ext->SubFormat;
        if (IsEqualGUID(&subtype, &wl_subformat_float)) {
            *is_float = 1;
        } else if (IsEqualGUID(&subtype, &wl_subformat_pcm)) {
            *is_float = 0;
        } else {
            return 0;
        }
        if (ext->Samples.wValidBitsPerSample != 0u)
            valid = ext->Samples.wValidBitsPerSample;
    } else if (format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
        *is_float = 1;
    } else if (format->wFormatTag == WAVE_FORMAT_PCM) {
        *is_float = 0;
    } else {
        return 0;
    }
    if (*is_float) {
        if (format->wBitsPerSample != 32u && format->wBitsPerSample != 64u)
            return 0;
        valid = format->wBitsPerSample;
    } else if (format->wBitsPerSample != 8u && format->wBitsPerSample != 16u &&
               format->wBitsPerSample != 24u && format->wBitsPerSample != 32u) {
        return 0;
    }
    if (valid == 0u || valid > format->wBitsPerSample) return 0;
    if (format->nBlockAlign < format->nChannels * (format->wBitsPerSample / 8u))
        return 0;
    *container_bits = format->wBitsPerSample;
    *valid_bits = valid;
    return 1;
}

static double decode_sample(const BYTE *bytes, unsigned container_bits,
                            unsigned valid_bits, int is_float)
{
    double value;
    if (is_float) {
        if (container_bits == 32u) {
            float f;
            memcpy(&f, bytes, sizeof f);
            value = (double)f;
        } else {
            memcpy(&value, bytes, sizeof value);
        }
        if (!isfinite(value)) return 0.0;
        if (value < -1.0) value = -1.0;
        if (value > 1.0) value = 1.0;
        return value;
    }
    if (container_bits == 8u) {
        int32_t sample = (int32_t)bytes[0] - 128;
        value = (double)sample / 128.0;
        return value;
    }
    if (container_bits == 16u) {
        int16_t sample;
        memcpy(&sample, bytes, sizeof sample);
        value = (double)sample;
    } else if (container_bits == 24u) {
        int32_t sample = (int32_t)((uint32_t)bytes[0] |
                                   ((uint32_t)bytes[1] << 8) |
                                   ((uint32_t)bytes[2] << 16));
        if ((sample & 0x00800000) != 0) sample |= (int32_t)0xff000000u;
        value = (double)sample;
    } else {
        int32_t sample;
        memcpy(&sample, bytes, sizeof sample);
        value = (double)sample;
    }
    if (valid_bits < container_bits)
        value = trunc(value / ldexp(1.0, (int)(container_bits - valid_bits)));
    return value / ldexp(1.0, (int)(valid_bits - 1u));
}

static void emit_normalized(WLResampler *resampler, double value)
{
    double scaled = value * 32768.0;
    int32_t sample;
    if (scaled < -32768.0) scaled = -32768.0;
    if (scaled > 32767.0) scaled = 32767.0;
    sample = (int32_t)lrint(scaled);
    resampler->block[resampler->output_count++] = (int16_t)sample;
    if (resampler->output_count == WL_AUDIO_SAMPLE_COUNT) {
        resampler->callback(resampler->block, resampler->context);
        resampler->output_count = 0u;
    }
}

static void resample_input(WLResampler *resampler, double value)
{
    if (!resampler->have_previous) {
        resampler->previous = value;
        resampler->input_index = 0u;
        resampler->next_position = 0.0;
        resampler->have_previous = 1;
        emit_normalized(resampler, value);
        resampler->next_position +=
            (double)resampler->source_rate / (double)WL_AUDIO_SAMPLE_RATE;
        return;
    }

    ++resampler->input_index;
    while (resampler->next_position <= (double)resampler->input_index) {
        double start = (double)(resampler->input_index - 1u);
        double fraction = resampler->next_position - start;
        if (fraction < 0.0) fraction = 0.0;
        if (fraction > 1.0) fraction = 1.0;
        emit_normalized(resampler,
                        resampler->previous + (value - resampler->previous) * fraction);
        resampler->next_position +=
            (double)resampler->source_rate / (double)WL_AUDIO_SAMPLE_RATE;
    }
    resampler->previous = value;
}

static void release_audio_interfaces(IAudioCaptureClient *capture_client,
                                     IAudioClient *audio_client,
                                     IMMDevice *device,
                                     IMMDeviceEnumerator *enumerator,
                                     WAVEFORMATEX *mix_format,
                                     int started)
{
    if (started && audio_client != NULL) IAudioClient_Stop(audio_client);
    if (capture_client != NULL) IAudioCaptureClient_Release(capture_client);
    if (audio_client != NULL) IAudioClient_Release(audio_client);
    if (mix_format != NULL) CoTaskMemFree(mix_format);
    if (device != NULL) IMMDevice_Release(device);
    if (enumerator != NULL) IMMDeviceEnumerator_Release(enumerator);
}

static DWORD WINAPI capture_thread(LPVOID parameter)
{
    WLAudioCapture *capture = (WLAudioCapture *)parameter;
    IMMDeviceEnumerator *enumerator = NULL;
    IMMDevice *device = NULL;
    IAudioClient *audio_client = NULL;
    IAudioCaptureClient *capture_client = NULL;
    WAVEFORMATEX *mix_format = NULL;
    HRESULT hr;
    int com_initialized = 0;
    int started = 0;
    int is_float = 0;
    unsigned container_bits = 0u;
    unsigned valid_bits = 0u;
    UINT32 channel_count = 0u;
    UINT32 source_rate = 0u;
    WLResampler resampler;
    WCHAR *actual_id = NULL;

    memset(&resampler, 0, sizeof resampler);
    resampler.callback = capture->callback;
    resampler.context = capture->context;

    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        set_capture_error(capture, L"CoInitializeEx", hr);
        goto ready;
    }
    com_initialized = 1;

    hr = CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                          &IID_IMMDeviceEnumerator, (void **)&enumerator);
    if (FAILED(hr)) {
        set_capture_error(capture, L"CoCreateInstance(MMDeviceEnumerator)", hr);
        goto ready;
    }
    if (capture->device_id[0] != L'\0') {
        hr = IMMDeviceEnumerator_GetDevice(enumerator, capture->device_id, &device);
    } else {
        hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(enumerator, eRender,
                                                         eConsole, &device);
    }
    if (FAILED(hr)) {
        set_capture_error(capture, L"Obter endpoint de saída", hr);
        goto ready;
    }
    hr = IMMDevice_GetId(device, &actual_id);
    if (SUCCEEDED(hr) && actual_id != NULL)
        copy_wide(capture->device_id, WL_AUDIO_DEVICE_ID_CCH, actual_id);
    if (actual_id != NULL) {
        CoTaskMemFree(actual_id);
        actual_id = NULL;
    }
    device_friendly_name(device, capture->device_name, WL_AUDIO_DEVICE_NAME_CCH);

    hr = IMMDevice_Activate(device, &IID_IAudioClient, CLSCTX_ALL, NULL,
                            (void **)&audio_client);
    if (FAILED(hr)) {
        set_capture_error(capture, L"Ativar IAudioClient", hr);
        goto ready;
    }
    hr = IAudioClient_GetMixFormat(audio_client, &mix_format);
    if (FAILED(hr)) {
        set_capture_error(capture, L"IAudioClient::GetMixFormat", hr);
        goto ready;
    }
    if (!get_format_info(mix_format, &is_float, &container_bits, &valid_bits)) {
        set_capture_message(capture, L"Formato de áudio do dispositivo não suportado");
        goto ready;
    }
    channel_count = mix_format->nChannels;
    source_rate = mix_format->nSamplesPerSec;
    if (channel_count == 0u || channel_count > 32u || source_rate < 8000u ||
        source_rate > 384000u) {
        set_capture_message(capture,
                            L"Dispositivo reportou canais ou taxa de amostragem inválidos");
        goto ready;
    }
    resampler.source_rate = source_rate;

    hr = IAudioClient_Initialize(audio_client, AUDCLNT_SHAREMODE_SHARED,
                                 AUDCLNT_STREAMFLAGS_LOOPBACK, 100000, 0,
                                 mix_format, NULL);
    if (FAILED(hr)) {
        set_capture_error(capture, L"IAudioClient::Initialize loopback", hr);
        goto ready;
    }
    hr = IAudioClient_GetService(audio_client, &IID_IAudioCaptureClient,
                                 (void **)&capture_client);
    if (FAILED(hr)) {
        set_capture_error(capture, L"IAudioClient::GetService", hr);
        goto ready;
    }
    hr = IAudioClient_Start(audio_client);
    if (FAILED(hr)) {
        set_capture_error(capture, L"IAudioClient::Start", hr);
        goto ready;
    }
    started = 1;
    InterlockedExchange(&capture->running, 1);
    SetEvent(capture->ready_event);

    while (WaitForSingleObject(capture->stop_event, 0) == WAIT_TIMEOUT) {
        UINT32 packet_frames = 0u;
        hr = IAudioCaptureClient_GetNextPacketSize(capture_client, &packet_frames);
        if (FAILED(hr)) {
            set_capture_error(capture, L"IAudioCaptureClient::GetNextPacketSize", hr);
            break;
        }
        if (packet_frames == 0u) {
            Sleep(2u);
            continue;
        }
        while (packet_frames > 0u && WaitForSingleObject(capture->stop_event, 0) == WAIT_TIMEOUT) {
            BYTE *data = NULL;
            UINT32 frame_count = 0u;
            DWORD flags = 0u;
            hr = IAudioCaptureClient_GetBuffer(capture_client, &data, &frame_count,
                                               &flags, NULL, NULL);
            if (FAILED(hr)) {
                set_capture_error(capture, L"IAudioCaptureClient::GetBuffer", hr);
                goto capture_done;
            }
            if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0u) {
                for (UINT32 frame = 0u; frame < frame_count; ++frame)
                    resample_input(&resampler, 0.0);
            } else if (data != NULL) {
                const unsigned bytes_per_sample = container_bits / 8u;
                for (UINT32 frame = 0u; frame < frame_count; ++frame) {
                    double sum = 0.0;
                    for (UINT32 channel = 0u; channel < channel_count; ++channel) {
                        const BYTE *sample = data +
                            ((size_t)frame * mix_format->nBlockAlign) +
                            ((size_t)channel * bytes_per_sample);
                        sum += decode_sample(sample, container_bits, valid_bits, is_float);
                    }
                    resample_input(&resampler, sum / (double)channel_count);
                }
            }
            hr = IAudioCaptureClient_ReleaseBuffer(capture_client, frame_count);
            if (FAILED(hr)) {
                set_capture_error(capture, L"IAudioCaptureClient::ReleaseBuffer", hr);
                goto capture_done;
            }
            hr = IAudioCaptureClient_GetNextPacketSize(capture_client, &packet_frames);
            if (FAILED(hr)) {
                set_capture_error(capture, L"IAudioCaptureClient::GetNextPacketSize", hr);
                goto capture_done;
            }
        }
    }

capture_done:
    InterlockedExchange(&capture->running, 0);
ready:
    if (actual_id != NULL) CoTaskMemFree(actual_id);
    release_audio_interfaces(capture_client, audio_client, device, enumerator,
                             mix_format, started);
    if (com_initialized) CoUninitialize();
    SetEvent(capture->ready_event);
    return 0;
}

WLAudioCapture *wl_wasapi_start(const WCHAR *device_id,
                                WLAudioBlockCallback callback,
                                void *context,
                                WCHAR *error,
                                size_t error_capacity)
{
    WLAudioCapture *capture;
    DWORD wait_result;
    if (error != NULL && error_capacity > 0u) error[0] = L'\0';
    if (callback == NULL) {
        if (error != NULL && error_capacity > 0u)
            copy_wide(error, error_capacity, L"Callback de áudio ausente");
        return NULL;
    }
    capture = (WLAudioCapture *)calloc(1u, sizeof *capture);
    if (capture == NULL) {
        if (error != NULL && error_capacity > 0u)
            copy_wide(error, error_capacity, L"Memória insuficiente para WASAPI");
        return NULL;
    }
    InitializeCriticalSection(&capture->error_lock);
    capture->callback = callback;
    capture->context = context;
    copy_wide(capture->device_id, WL_AUDIO_DEVICE_ID_CCH, device_id);
    capture->stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    capture->ready_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (capture->stop_event == NULL || capture->ready_event == NULL) {
        if (error != NULL && error_capacity > 0u)
            copy_wide(error, error_capacity, L"Não foi possível criar eventos WASAPI");
        if (capture->stop_event != NULL) CloseHandle(capture->stop_event);
        if (capture->ready_event != NULL) CloseHandle(capture->ready_event);
        DeleteCriticalSection(&capture->error_lock);
        free(capture);
        return NULL;
    }
    capture->thread = CreateThread(NULL, 0u, capture_thread, capture, 0u, NULL);
    if (capture->thread == NULL) {
        if (error != NULL && error_capacity > 0u)
            copy_wide(error, error_capacity, L"Não foi possível iniciar a thread WASAPI");
        CloseHandle(capture->stop_event);
        CloseHandle(capture->ready_event);
        DeleteCriticalSection(&capture->error_lock);
        free(capture);
        return NULL;
    }
    wait_result = WaitForSingleObject(capture->ready_event, 10000u);
    if (wait_result != WAIT_OBJECT_0 || InterlockedCompareExchange(&capture->running, 0, 0) == 0) {
        SetEvent(capture->stop_event);
        WaitForSingleObject(capture->thread, INFINITE);
        if (error != NULL && error_capacity > 0u) {
            EnterCriticalSection(&capture->error_lock);
            if (capture->error[0] != L'\0')
                copy_wide(error, error_capacity, capture->error);
            else
                copy_wide(error, error_capacity,
                          L"Tempo esgotado ao iniciar WASAPI loopback");
            LeaveCriticalSection(&capture->error_lock);
        }
        CloseHandle(capture->thread);
        CloseHandle(capture->stop_event);
        CloseHandle(capture->ready_event);
        DeleteCriticalSection(&capture->error_lock);
        free(capture);
        return NULL;
    }
    return capture;
}

void wl_wasapi_stop(WLAudioCapture *capture)
{
    if (capture == NULL) return;
    SetEvent(capture->stop_event);
    WaitForSingleObject(capture->thread, INFINITE);
    CloseHandle(capture->thread);
    CloseHandle(capture->stop_event);
    CloseHandle(capture->ready_event);
    DeleteCriticalSection(&capture->error_lock);
    free(capture);
}

int wl_wasapi_is_running(const WLAudioCapture *capture)
{
    if (capture == NULL) return 0;
    return InterlockedCompareExchange((volatile LONG *)&capture->running, 0, 0) != 0;
}

void wl_wasapi_get_device_name(const WLAudioCapture *capture,
                               WCHAR *buffer, size_t capacity)
{
    if (capture == NULL) copy_wide(buffer, capacity, L"");
    else copy_wide(buffer, capacity, capture->device_name);
}

void wl_wasapi_get_error(const WLAudioCapture *capture,
                         WCHAR *buffer, size_t capacity)
{
    if (capture == NULL) copy_wide(buffer, capacity, L"");
    else {
        EnterCriticalSection((CRITICAL_SECTION *)&capture->error_lock);
        copy_wide(buffer, capacity, capture->error);
        LeaveCriticalSection((CRITICAL_SECTION *)&capture->error_lock);
    }
}
