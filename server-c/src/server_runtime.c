#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "server_runtime.h"
#include "wasapi_capture.h"
#include "wavelink_protocol.h"

#define WL_MAX_SUBSCRIBERS 32u
#define WL_AUDIO_QUEUE_CAPACITY 64u
#define WL_SUBSCRIBER_TIMEOUT_MS 30000u
#define WL_SOCKET_TIMEOUT_MS 500u

typedef struct {
    struct sockaddr_in address;
    ULONGLONG last_seen;
    int active;
} WLSubscriber;

typedef struct {
    int16_t samples[WL_AUDIO_SAMPLE_COUNT];
} WLAudioQueueEntry;

struct WLServer {
    volatile LONG running;
    int winsock_started;
    SOCKET discovery_socket;
    SOCKET data_socket;
    HANDLE discovery_thread;
    HANDLE subscribe_thread;
    HANDLE audio_thread;
    HANDLE queue_event;
    WLAudioCapture *capture;
    CRITICAL_SECTION subscribers_lock;
    CRITICAL_SECTION queue_lock;
    CRITICAL_SECTION state_lock;
    WLSubscriber subscribers[WL_MAX_SUBSCRIBERS];
    WLAudioQueueEntry queue[WL_AUDIO_QUEUE_CAPACITY];
    size_t queue_head;
    size_t queue_count;
    uint32_t sequence;
    uint32_t sample_clock;
    char server_name_utf8[512];
    WCHAR last_error[WL_AUDIO_ERROR_CCH];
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

static void set_local_error(WCHAR *error, size_t capacity, const WCHAR *message)
{
    copy_wide(error, capacity, message);
}

static void server_set_error(WLServer *server, const WCHAR *message)
{
    if (server == NULL || message == NULL) return;
    EnterCriticalSection(&server->state_lock);
    copy_wide(server->last_error, WL_AUDIO_ERROR_CCH, message);
    LeaveCriticalSection(&server->state_lock);
}

static void server_set_socket_error(WLServer *server, const WCHAR *operation,
                                    int code)
{
    WCHAR message[WL_AUDIO_ERROR_CCH];
    _snwprintf(message, WL_AUDIO_ERROR_CCH - 1u,
               L"%ls falhou (Winsock %d)", operation, code);
    message[WL_AUDIO_ERROR_CCH - 1u] = L'\0';
    server_set_error(server, message);
}

static int server_is_running(const WLServer *server)
{
    return server != NULL &&
        InterlockedCompareExchange((volatile LONG *)&server->running, 0, 0) != 0;
}

static void audio_block_callback(const int16_t *mono_44100, void *context)
{
    WLServer *server = (WLServer *)context;
    size_t tail;
    if (server == NULL || mono_44100 == NULL || !server_is_running(server)) return;
    EnterCriticalSection(&server->queue_lock);
    if (server->queue_count == WL_AUDIO_QUEUE_CAPACITY) {
        server->queue_head = (server->queue_head + 1u) % WL_AUDIO_QUEUE_CAPACITY;
        --server->queue_count;
    }
    tail = (server->queue_head + server->queue_count) % WL_AUDIO_QUEUE_CAPACITY;
    memcpy(server->queue[tail].samples, mono_44100,
           sizeof server->queue[tail].samples);
    ++server->queue_count;
    LeaveCriticalSection(&server->queue_lock);
    SetEvent(server->queue_event);
}

static void subscriber_register(WLServer *server, const struct sockaddr_in *address)
{
    ULONGLONG now = GetTickCount64();
    size_t i;
    size_t free_slot = WL_MAX_SUBSCRIBERS;
    size_t oldest_slot = WL_MAX_SUBSCRIBERS;
    size_t candidate;
    ULONGLONG oldest = (ULONGLONG)-1;

    EnterCriticalSection(&server->subscribers_lock);
    for (i = 0u; i < WL_MAX_SUBSCRIBERS; ++i) {
        WLSubscriber *entry = &server->subscribers[i];
        if (entry->active && now - entry->last_seen > WL_SUBSCRIBER_TIMEOUT_MS)
            entry->active = 0;
        if (entry->active && entry->address.sin_addr.s_addr == address->sin_addr.s_addr &&
            entry->address.sin_port == address->sin_port) {
            entry->last_seen = now;
            LeaveCriticalSection(&server->subscribers_lock);
            return;
        }
        if (!entry->active && free_slot == WL_MAX_SUBSCRIBERS) free_slot = i;
        else if (entry->active && entry->last_seen < oldest) {
            oldest = entry->last_seen;
            oldest_slot = i;
        }
    }
    candidate = free_slot != WL_MAX_SUBSCRIBERS ? free_slot : oldest_slot;
    if (candidate != WL_MAX_SUBSCRIBERS) {
        server->subscribers[candidate].address = *address;
        server->subscribers[candidate].last_seen = now;
        server->subscribers[candidate].active = 1;
    }
    LeaveCriticalSection(&server->subscribers_lock);
}

static size_t subscriber_snapshot(WLServer *server,
                                  struct sockaddr_in *addresses,
                                  size_t capacity)
{
    ULONGLONG now = GetTickCount64();
    size_t count = 0u;
    size_t i;
    EnterCriticalSection(&server->subscribers_lock);
    for (i = 0u; i < WL_MAX_SUBSCRIBERS; ++i) {
        WLSubscriber *entry = &server->subscribers[i];
        if (entry->active && now - entry->last_seen > WL_SUBSCRIBER_TIMEOUT_MS)
            entry->active = 0;
        if (entry->active && count < capacity) addresses[count++] = entry->address;
    }
    LeaveCriticalSection(&server->subscribers_lock);
    return count;
}

static DWORD WINAPI discovery_thread_proc(LPVOID parameter)
{
    WLServer *server = (WLServer *)parameter;
    const size_t query_length = sizeof(WL_DISCOVERY_QUERY) - 1u;
    char input[512];
    uint8_t response[1024];
    while (server_is_running(server)) {
        struct sockaddr_in origin;
        int origin_length = (int)sizeof origin;
        int received = recvfrom(server->discovery_socket, input, (int)sizeof input,
                                0, (struct sockaddr *)&origin, &origin_length);
        if (received == SOCKET_ERROR) {
            int code = WSAGetLastError();
            if (!server_is_running(server)) break;
            if (code == WSAETIMEDOUT || code == WSAEWOULDBLOCK) continue;
            server_set_socket_error(server, L"Receber descoberta UDP", code);
            Sleep(50u);
            continue;
        }
        if ((size_t)received == query_length &&
            memcmp(input, WL_DISCOVERY_QUERY, query_length) == 0) {
            size_t response_length = 0u;
            if (wl_build_discovery_response(response, sizeof response,
                                            server->server_name_utf8,
                                            &response_length)) {
                int sent = sendto(server->discovery_socket, (const char *)response,
                                  (int)response_length, 0,
                                  (const struct sockaddr *)&origin,
                                  origin_length);
                if (sent == SOCKET_ERROR && server_is_running(server))
                    server_set_socket_error(server, L"Responder à descoberta UDP",
                                            WSAGetLastError());
            }
        }
    }
    return 0;
}

static DWORD WINAPI subscribe_thread_proc(LPVOID parameter)
{
    WLServer *server = (WLServer *)parameter;
    uint8_t input[256];
    while (server_is_running(server)) {
        struct sockaddr_in origin;
        int origin_length = (int)sizeof origin;
        int received = recvfrom(server->data_socket, (char *)input, (int)sizeof input,
                                0, (struct sockaddr *)&origin, &origin_length);
        if (received == SOCKET_ERROR) {
            int code = WSAGetLastError();
            if (!server_is_running(server)) break;
            if (code == WSAETIMEDOUT || code == WSAEWOULDBLOCK) continue;
            server_set_socket_error(server, L"Receber inscrição UDP", code);
            Sleep(50u);
            continue;
        }
        if (wl_is_subscribe(input, (size_t)received))
            subscriber_register(server, &origin);
    }
    return 0;
}

static int audio_queue_pop(WLServer *server, int16_t *samples)
{
    int available = 0;
    EnterCriticalSection(&server->queue_lock);
    if (server->queue_count > 0u) {
        memcpy(samples, server->queue[server->queue_head].samples,
               WL_AUDIO_PAYLOAD_SIZE);
        server->queue_head = (server->queue_head + 1u) % WL_AUDIO_QUEUE_CAPACITY;
        --server->queue_count;
        available = 1;
    }
    LeaveCriticalSection(&server->queue_lock);
    return available;
}

static DWORD WINAPI audio_thread_proc(LPVOID parameter)
{
    WLServer *server = (WLServer *)parameter;
    int16_t samples[WL_AUDIO_SAMPLE_COUNT];
    uint8_t packet[WL_AUDIO_PACKET_SIZE];
    struct sockaddr_in recipients[WL_MAX_SUBSCRIBERS];
    while (server_is_running(server)) {
        WaitForSingleObject(server->queue_event, 500u);
        while (server_is_running(server) && audio_queue_pop(server, samples)) {
            size_t count = subscriber_snapshot(server, recipients, WL_MAX_SUBSCRIBERS);
            size_t i;
            if (!wl_build_audio_packet(packet, sizeof packet, server->sequence,
                                       server->sample_clock, samples)) {
                server_set_error(server, L"Falha ao serializar bloco de áudio");
                continue;
            }
            for (i = 0u; i < count; ++i) {
                int sent = sendto(server->data_socket, (const char *)packet,
                                  (int)sizeof packet, 0,
                                  (const struct sockaddr *)&recipients[i],
                                  (int)sizeof recipients[i]);
                if (sent == SOCKET_ERROR && server_is_running(server))
                    server_set_socket_error(server, L"Enviar áudio UDP",
                                            WSAGetLastError());
            }
            ++server->sequence;
            server->sample_clock += WL_AUDIO_SAMPLE_COUNT;
        }
    }
    return 0;
}

static int set_receive_timeout(SOCKET socket_handle)
{
    DWORD timeout = WL_SOCKET_TIMEOUT_MS;
    return setsockopt(socket_handle, SOL_SOCKET, SO_RCVTIMEO,
                      (const char *)&timeout, (int)sizeof timeout) != SOCKET_ERROR;
}

static int make_discovery_socket(WLServer *server, WCHAR *error, size_t capacity)
{
    struct sockaddr_in local;
    struct ip_mreq membership;
    BOOL reuse = TRUE;
    server->discovery_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (server->discovery_socket == INVALID_SOCKET) {
        _snwprintf(error, capacity > 0u ? capacity - 1u : 0u,
                   L"Criar socket de descoberta falhou (Winsock %d)", WSAGetLastError());
        if (capacity > 0u) error[capacity - 1u] = L'\0';
        return 0;
    }
    setsockopt(server->discovery_socket, SOL_SOCKET, SO_REUSEADDR,
               (const char *)&reuse, (int)sizeof reuse);
    memset(&local, 0, sizeof local);
    local.sin_family = AF_INET;
    local.sin_port = htons((u_short)WL_DISCOVERY_PORT);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(server->discovery_socket, (const struct sockaddr *)&local,
             (int)sizeof local) == SOCKET_ERROR) {
        _snwprintf(error, capacity > 0u ? capacity - 1u : 0u,
                   L"Vincular UDP/%u para descoberta falhou (Winsock %d)",
                   (unsigned)WL_DISCOVERY_PORT, WSAGetLastError());
        if (capacity > 0u) error[capacity - 1u] = L'\0';
        return 0;
    }
    membership.imr_multiaddr.s_addr = inet_addr(WL_DISCOVERY_MULTICAST);
    membership.imr_interface.s_addr = htonl(INADDR_ANY);
    if (setsockopt(server->discovery_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                   (const char *)&membership, (int)sizeof membership) == SOCKET_ERROR) {
        _snwprintf(error, capacity > 0u ? capacity - 1u : 0u,
                   L"Entrar no multicast de descoberta falhou (Winsock %d)", WSAGetLastError());
        if (capacity > 0u) error[capacity - 1u] = L'\0';
        return 0;
    }
    set_receive_timeout(server->discovery_socket);
    return 1;
}

static int make_data_socket(WLServer *server, WCHAR *error, size_t capacity)
{
    struct sockaddr_in local;
    BOOL reuse = TRUE;
    server->data_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (server->data_socket == INVALID_SOCKET) {
        _snwprintf(error, capacity > 0u ? capacity - 1u : 0u,
                   L"Criar socket de áudio falhou (Winsock %d)", WSAGetLastError());
        if (capacity > 0u) error[capacity - 1u] = L'\0';
        return 0;
    }
    setsockopt(server->data_socket, SOL_SOCKET, SO_REUSEADDR,
               (const char *)&reuse, (int)sizeof reuse);
    memset(&local, 0, sizeof local);
    local.sin_family = AF_INET;
    local.sin_port = htons((u_short)WL_DATA_PORT);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(server->data_socket, (const struct sockaddr *)&local,
             (int)sizeof local) == SOCKET_ERROR) {
        _snwprintf(error, capacity > 0u ? capacity - 1u : 0u,
                   L"Vincular UDP/%u para dados falhou (Winsock %d)",
                   (unsigned)WL_DATA_PORT, WSAGetLastError());
        if (capacity > 0u) error[capacity - 1u] = L'\0';
        return 0;
    }
    set_receive_timeout(server->data_socket);
    return 1;
}

WLServer *wl_server_create(void)
{
    WLServer *server = (WLServer *)calloc(1u, sizeof *server);
    if (server == NULL) return NULL;
    server->discovery_socket = INVALID_SOCKET;
    server->data_socket = INVALID_SOCKET;
    InitializeCriticalSection(&server->subscribers_lock);
    InitializeCriticalSection(&server->queue_lock);
    InitializeCriticalSection(&server->state_lock);
    server->queue_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (server->queue_event == NULL) {
        DeleteCriticalSection(&server->state_lock);
        DeleteCriticalSection(&server->queue_lock);
        DeleteCriticalSection(&server->subscribers_lock);
        free(server);
        return NULL;
    }
    return server;
}

int wl_server_start(WLServer *server, const WCHAR *device_id,
                    const WCHAR *server_name, WCHAR *error,
                    size_t error_capacity)
{
    WSADATA wsa_data;
    int result;
    if (error != NULL && error_capacity > 0u) error[0] = L'\0';
    if (server == NULL) {
        set_local_error(error, error_capacity, L"Servidor não inicializado");
        return 0;
    }
    if (server_is_running(server)) {
        set_local_error(error, error_capacity, L"Servidor já está transmitindo");
        return 0;
    }
    memset(server->last_error, 0, sizeof server->last_error);
    EnterCriticalSection(&server->queue_lock);
    server->queue_head = 0u;
    server->queue_count = 0u;
    LeaveCriticalSection(&server->queue_lock);
    EnterCriticalSection(&server->subscribers_lock);
    memset(server->subscribers, 0, sizeof server->subscribers);
    LeaveCriticalSection(&server->subscribers_lock);
    server->sequence = 0u;
    server->sample_clock = 0u;

    result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        _snwprintf(error, error_capacity > 0u ? error_capacity - 1u : 0u,
                   L"WSAStartup falhou (Winsock %d)", result);
        if (error_capacity > 0u) error[error_capacity - 1u] = L'\0';
        return 0;
    }
    server->winsock_started = 1;

    if (server_name == NULL || server_name[0] == L'\0') server_name = L"WaveLink PC";
    if (WideCharToMultiByte(CP_UTF8, 0, server_name, -1,
                            server->server_name_utf8,
                            (int)sizeof server->server_name_utf8, NULL, NULL) <= 0) {
        copy_wide(error, error_capacity, L"Não foi possível converter o nome do servidor para UTF-8");
        wl_server_stop(server);
        return 0;
    }
    InterlockedExchange(&server->running, 1);
    if (!make_discovery_socket(server, error, error_capacity) ||
        !make_data_socket(server, error, error_capacity)) {
        wl_server_stop(server);
        return 0;
    }
    server->capture = wl_wasapi_start(device_id, audio_block_callback, server,
                                      error, error_capacity);
    if (server->capture == NULL) {
        wl_server_stop(server);
        return 0;
    }

    server->discovery_thread = CreateThread(NULL, 0u, discovery_thread_proc,
                                            server, 0u, NULL);
    server->subscribe_thread = CreateThread(NULL, 0u, subscribe_thread_proc,
                                           server, 0u, NULL);
    server->audio_thread = CreateThread(NULL, 0u, audio_thread_proc,
                                        server, 0u, NULL);
    if (server->discovery_thread == NULL || server->subscribe_thread == NULL ||
        server->audio_thread == NULL) {
        set_local_error(error, error_capacity, L"Não foi possível iniciar todas as threads de rede");
        wl_server_stop(server);
        return 0;
    }
    return 1;
}

void wl_server_stop(WLServer *server)
{
    HANDLE threads[3];
    size_t i;
    if (server == NULL) return;
    InterlockedExchange(&server->running, 0);
    if (server->queue_event != NULL) SetEvent(server->queue_event);
    if (server->capture != NULL) {
        wl_wasapi_stop(server->capture);
        server->capture = NULL;
    }
    if (server->discovery_socket != INVALID_SOCKET) {
        closesocket(server->discovery_socket);
        server->discovery_socket = INVALID_SOCKET;
    }
    if (server->data_socket != INVALID_SOCKET) {
        closesocket(server->data_socket);
        server->data_socket = INVALID_SOCKET;
    }
    threads[0] = server->discovery_thread;
    threads[1] = server->subscribe_thread;
    threads[2] = server->audio_thread;
    for (i = 0u; i < 3u; ++i) {
        if (threads[i] != NULL) {
            WaitForSingleObject(threads[i], INFINITE);
            CloseHandle(threads[i]);
        }
    }
    server->discovery_thread = NULL;
    server->subscribe_thread = NULL;
    server->audio_thread = NULL;
    if (server->winsock_started) {
        WSACleanup();
        server->winsock_started = 0;
    }
}

void wl_server_destroy(WLServer *server)
{
    if (server == NULL) return;
    wl_server_stop(server);
    if (server->queue_event != NULL) CloseHandle(server->queue_event);
    DeleteCriticalSection(&server->state_lock);
    DeleteCriticalSection(&server->queue_lock);
    DeleteCriticalSection(&server->subscribers_lock);
    free(server);
}

int wl_server_is_running(const WLServer *server)
{
    return server_is_running(server) && server->capture != NULL &&
           wl_wasapi_is_running(server->capture);
}

size_t wl_server_subscriber_count(WLServer *server)
{
    struct sockaddr_in snapshot[WL_MAX_SUBSCRIBERS];
    if (server == NULL) return 0u;
    return subscriber_snapshot(server, snapshot, WL_MAX_SUBSCRIBERS);
}

void wl_server_get_device_name(const WLServer *server, WCHAR *buffer,
                               size_t capacity)
{
    if (server == NULL || server->capture == NULL) {
        copy_wide(buffer, capacity, L"");
        return;
    }
    wl_wasapi_get_device_name(server->capture, buffer, capacity);
}

void wl_server_get_error(const WLServer *server, WCHAR *buffer,
                         size_t capacity)
{
    WCHAR message[WL_AUDIO_ERROR_CCH];
    if (server == NULL || buffer == NULL || capacity == 0u) return;
    message[0] = L'\0';
    EnterCriticalSection((CRITICAL_SECTION *)&server->state_lock);
    copy_wide(message, WL_AUDIO_ERROR_CCH, server->last_error);
    LeaveCriticalSection((CRITICAL_SECTION *)&server->state_lock);
    if (message[0] != L'\0') {
        copy_wide(buffer, capacity, message);
        return;
    }
    if (server->capture != NULL) {
        wl_wasapi_get_error(server->capture, buffer, capacity);
        return;
    }
    copy_wide(buffer, capacity, L"");
}
