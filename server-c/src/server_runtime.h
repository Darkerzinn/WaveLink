#ifndef WAVELINK_SERVER_RUNTIME_H
#define WAVELINK_SERVER_RUNTIME_H

#include <stddef.h>
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WLServer WLServer;

WLServer *wl_server_create(void);
void wl_server_destroy(WLServer *server);
int wl_server_start(WLServer *server, const WCHAR *device_id,
                    const WCHAR *server_name, WCHAR *error,
                    size_t error_capacity);
void wl_server_stop(WLServer *server);
int wl_server_is_running(const WLServer *server);
size_t wl_server_subscriber_count(WLServer *server);
void wl_server_get_device_name(const WLServer *server, WCHAR *buffer,
                               size_t capacity);
void wl_server_get_error(const WLServer *server, WCHAR *buffer,
                         size_t capacity);

#ifdef __cplusplus
}
#endif

#endif
