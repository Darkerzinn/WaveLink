#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "server_runtime.h"
#include "wasapi_capture.h"
#include "wavelink_protocol.h"

#define APP_NAME L"WaveLink PC"
#define APP_CLASS L"WaveLinkNativeServerWindow"
#define IDI_WAVELINK 101
#define ID_DEVICE 1001
#define ID_SERVER_NAME 1002
#define ID_START 1003
#define ID_MINIMIZE_TRAY 1004
#define ID_STATUS 1005
#define ID_CLIENTS 1006
#define ID_HELP 1007
#define WM_TRAY_ICON (WM_APP + 1)
#define TIMER_STATUS 1
#define TRAY_ICON_ID 1
#define MENU_RESTORE 4001
#define MENU_EXIT 4002

static HINSTANCE g_instance;
static HWND g_window;
static HWND g_device_combo;
static HWND g_name_edit;
static HWND g_start_button;
static HWND g_status_label;
static HWND g_clients_label;
static HFONT g_font;
static HFONT g_small_font;
static HBRUSH g_input_brush;
static HICON g_brand_icon;
static WLServer *g_server;
static WLAudioDevice g_devices[WL_MAX_AUDIO_DEVICES];
static size_t g_device_count;
static BOOL g_tray_added;
static BOOL g_tray_version4;
static BOOL g_exiting;
static UINT g_taskbar_created;
static WCHAR g_status_cache[WL_AUDIO_ERROR_CCH];
static WCHAR g_clients_cache[128];

static void copy_wide(WCHAR *destination, size_t capacity, const WCHAR *source);

static void set_text_if_changed(HWND control, WCHAR *cache, size_t capacity,
                                const WCHAR *text)
{
    if (control == NULL || text == NULL) return;
    if (wcscmp(cache, text) != 0) {
        copy_wide(cache, capacity, text);
        SetWindowTextW(control, text);
    }
}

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

static HICON create_brand_icon(void)
{
    return (HICON)LoadImageW(g_instance, MAKEINTRESOURCEW(IDI_WAVELINK),
                             IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
}

static void draw_gradient(HDC dc, RECT rect, COLORREF first, COLORREF last)
{
    TRIVERTEX vertex[2];
    GRADIENT_RECT gradient = {0, 1};
    vertex[0].x = rect.left;
    vertex[0].y = rect.top;
    vertex[0].Red = (COLOR16)(GetRValue(first) << 8);
    vertex[0].Green = (COLOR16)(GetGValue(first) << 8);
    vertex[0].Blue = (COLOR16)(GetBValue(first) << 8);
    vertex[0].Alpha = 0xffff;
    vertex[1].x = rect.right;
    vertex[1].y = rect.bottom;
    vertex[1].Red = (COLOR16)(GetRValue(last) << 8);
    vertex[1].Green = (COLOR16)(GetGValue(last) << 8);
    vertex[1].Blue = (COLOR16)(GetBValue(last) << 8);
    vertex[1].Alpha = 0xffff;
    GradientFill(dc, vertex, 2, &gradient, 1, GRADIENT_FILL_RECT_H);
}

static void draw_card(HDC dc, const RECT *rect, COLORREF fill, COLORREF border)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ old_brush = SelectObject(dc, brush);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    RoundRect(dc, rect->left, rect->top, rect->right, rect->bottom, 16, 16);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void draw_text(HDC dc, HFONT font, const WCHAR *text, int x, int y,
                      COLORREF color)
{
    HGDIOBJ old_font = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, text, (int)wcslen(text));
    SelectObject(dc, old_font);
}

static BOOL add_tray_icon(void)
{
    NOTIFYICONDATAW data;
    if (g_tray_added) return TRUE;
    if (g_window == NULL) return FALSE;
    memset(&data, 0, sizeof data);
    data.cbSize = sizeof data;
    data.hWnd = g_window;
    data.uID = TRAY_ICON_ID;
    data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    data.uCallbackMessage = WM_TRAY_ICON;
    data.hIcon = g_brand_icon != NULL ? g_brand_icon : LoadIconW(NULL, IDI_APPLICATION);
    copy_wide(data.szTip, sizeof data.szTip / sizeof data.szTip[0],
              L"WaveLink — servidor de áudio");
    if (Shell_NotifyIconW(NIM_ADD, &data)) {
        data.uVersion = NOTIFYICON_VERSION_4;
        g_tray_version4 = Shell_NotifyIconW(NIM_SETVERSION, &data);
        g_tray_added = TRUE;
    }
    return g_tray_added;
}

static void remove_tray_icon(void)
{
    NOTIFYICONDATAW data;
    if (!g_tray_added || g_window == NULL) return;
    memset(&data, 0, sizeof data);
    data.cbSize = sizeof data;
    data.hWnd = g_window;
    data.uID = TRAY_ICON_ID;
    Shell_NotifyIconW(NIM_DELETE, &data);
    g_tray_added = FALSE;
    g_tray_version4 = FALSE;
}

static void hide_to_tray(void)
{
    if (g_window == NULL) return;
    if (!add_tray_icon()) {
        ShowWindow(g_window, SW_RESTORE);
        MessageBoxW(g_window, L"O Windows não conseguiu adicionar o WaveLink à bandeja. A janela continuará aberta.",
                    APP_NAME, MB_OK | MB_ICONWARNING);
        return;
    }
    ShowWindow(g_window, SW_HIDE);
}

static void restore_from_tray(void)
{
    if (g_window == NULL) return;
    remove_tray_icon();
    ShowWindow(g_window, SW_SHOW);
    ShowWindow(g_window, SW_RESTORE);
    SetForegroundWindow(g_window);
}

static void show_tray_menu(void)
{
    POINT point;
    HMENU menu = CreatePopupMenu();
    if (menu == NULL) return;
    AppendMenuW(menu, MF_STRING, MENU_RESTORE, L"Abrir WaveLink");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, MENU_EXIT, L"Sair");
    GetCursorPos(&point);
    SetForegroundWindow(g_window);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
                   point.x, point.y, 0, g_window, NULL);
    DestroyMenu(menu);
}

static void update_start_button(void)
{
    if (g_start_button == NULL) return;
    SetWindowTextW(g_start_button,
                   wl_server_is_running(g_server) ? L"PARAR TRANSMISSÃO" :
                                                   L"INICIAR TRANSMISSÃO");
    InvalidateRect(g_start_button, NULL, TRUE);
}

static void update_status(void)
{
    WCHAR status[WL_AUDIO_ERROR_CCH];
    WCHAR device[WL_AUDIO_DEVICE_NAME_CCH];
    WCHAR clients[128];
    size_t count;
    if (g_status_label == NULL || g_server == NULL) return;
    if (wl_server_is_running(g_server)) {
        wl_server_get_device_name(g_server, device,
                                  sizeof device / sizeof device[0]);
        if (device[0] != L'\0')
            _snwprintf(status, WL_AUDIO_ERROR_CCH - 1u,
                       L"Capturando saída do sistema: %ls", device);
        else
            copy_wide(status, WL_AUDIO_ERROR_CCH,
                      L"Captura WASAPI ativa — aguardando cliente");
        status[WL_AUDIO_ERROR_CCH - 1u] = L'\0';
    } else {
        wl_server_get_error(g_server, status, WL_AUDIO_ERROR_CCH);
        if (status[0] == L'\0')
            copy_wide(status, WL_AUDIO_ERROR_CCH,
                      L"Pronto para iniciar a transmissão");
    }
    count = wl_server_subscriber_count(g_server);
    _snwprintf(clients, sizeof clients / sizeof clients[0] - 1u,
               L"%u cliente(s)", (unsigned)count);
    clients[sizeof clients / sizeof clients[0] - 1u] = L'\0';
    set_text_if_changed(g_status_label, g_status_cache,
                        sizeof g_status_cache / sizeof g_status_cache[0], status);
    set_text_if_changed(g_clients_label, g_clients_cache,
                        sizeof g_clients_cache / sizeof g_clients_cache[0], clients);
    update_start_button();
}

static void start_or_stop_server(void)
{
    WCHAR error[WL_AUDIO_ERROR_CCH];
    WCHAR name[128];
    LRESULT selected;
    const WCHAR *device_id = NULL;
    if (g_server == NULL) {
        MessageBoxW(g_window, L"O servidor não pôde ser inicializado.",
                    APP_NAME, MB_OK | MB_ICONERROR);
        return;
    }
    if (wl_server_is_running(g_server)) {
        wl_server_stop(g_server);
        update_status();
        return;
    }
    /* Clean up a prior capture/network failure before retrying. */
    wl_server_stop(g_server);
    selected = SendMessageW(g_device_combo, CB_GETCURSEL, 0, 0);
    if (selected != CB_ERR) {
        LRESULT device_index = SendMessageW(g_device_combo, CB_GETITEMDATA,
                                            (WPARAM)selected, 0);
        if (device_index >= 0 && (size_t)device_index < g_device_count)
            device_id = g_devices[device_index].id;
    }
    GetWindowTextW(g_name_edit, name, (int)(sizeof name / sizeof name[0]));
    if (!wl_server_start(g_server, device_id, name, error,
                         sizeof error / sizeof error[0])) {
        if (error[0] == L'\0') copy_wide(error, sizeof error / sizeof error[0],
                                         L"Não foi possível iniciar o servidor");
        set_text_if_changed(g_status_label, g_status_cache,
                            sizeof g_status_cache / sizeof g_status_cache[0], error);
        MessageBoxW(g_window, error, L"WaveLink — falha ao iniciar",
                    MB_OK | MB_ICONWARNING);
    }
    update_status();
}

static HWND create_control(DWORD ex_style, const WCHAR *class_name,
                           const WCHAR *text, DWORD style, int x, int y,
                           int width, int height, int id)
{
    HWND control = CreateWindowExW(ex_style, class_name, text,
                                   WS_CHILD | WS_VISIBLE | style,
                                   x, y, width, height, g_window,
                                   (HMENU)(INT_PTR)id, g_instance, NULL);
    if (control != NULL && g_font != NULL)
        SendMessageW(control, WM_SETFONT, (WPARAM)g_font, TRUE);
    return control;
}

static void populate_devices(void)
{
    WCHAR error[WL_AUDIO_ERROR_CCH];
    size_t count = 0u;
    size_t i;
    LRESULT item;
    item = SendMessageW(g_device_combo, CB_ADDSTRING, 0,
                        (LPARAM)L"Padrão do Windows (saída atual)");
    if (item != CB_ERR && item != CB_ERRSPACE)
        SendMessageW(g_device_combo, CB_SETITEMDATA, (WPARAM)item, (LPARAM)-1);
    if (wl_wasapi_enumerate_devices(g_devices, WL_MAX_AUDIO_DEVICES,
                                    &count, error,
                                    sizeof error / sizeof error[0])) {
        g_device_count = count;
        for (i = 0u; i < g_device_count; ++i) {
            item = SendMessageW(g_device_combo, CB_ADDSTRING, 0,
                                (LPARAM)g_devices[i].name);
            if (item != CB_ERR && item != CB_ERRSPACE)
                SendMessageW(g_device_combo, CB_SETITEMDATA, (WPARAM)item,
                             (LPARAM)i);
        }
    }
    if (SendMessageW(g_device_combo, CB_GETCOUNT, 0, 0) > 0)
        SendMessageW(g_device_combo, CB_SETCURSEL, 0, 0);
}

static void create_controls(HWND window)
{
    (void)window;
    g_small_font = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                         CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                         DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_input_brush = CreateSolidBrush(RGB(24, 26, 42));

    create_control(0, L"STATIC", L"DISPOSITIVO DE SAÍDA (WASAPI LOOPBACK)",
                   0, 48, 228, 400, 20, 0);
    g_device_combo = create_control(0, L"COMBOBOX", L"",
                   CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL,
                   48, 252, 420, 240, ID_DEVICE);
    if (g_device_combo != NULL) populate_devices();

    create_control(0, L"STATIC", L"NOME EXIBIDO NO IPOD", 0,
                   492, 228, 245, 20, 0);
    g_name_edit = create_control(WS_EX_CLIENTEDGE, L"EDIT", L"WaveLink PC",
                   ES_AUTOHSCROLL, 492, 252, 245, 34, ID_SERVER_NAME);

    g_start_button = create_control(0, L"BUTTON", L"INICIAR TRANSMISSÃO",
                   BS_OWNERDRAW | WS_TABSTOP, 48, 316, 242, 50, ID_START);
    create_control(0, L"BUTTON", L"MINIMIZAR PARA BANDEJA",
                   BS_OWNERDRAW | WS_TABSTOP, 306, 316, 230, 50,
                   ID_MINIMIZE_TRAY);

    create_control(0, L"STATIC", L"STATUS", 0, 48, 430, 120, 18, 0);
    g_status_label = create_control(0, L"STATIC",
                   L"Pronto para iniciar a transmissão", 0,
                   48, 458, 530, 26, ID_STATUS);
    g_clients_label = create_control(0, L"STATIC", L"0 cliente(s)", 0,
                   620, 458, 120, 24, ID_CLIENTS);
    create_control(0, L"STATIC", L"DESCOBERTA AUTOMÁTICA", 0,
                   48, 510, 200, 18, 0);
    create_control(0, L"STATIC", L"Multicast 239.255.74.73 · UDP 49770  |  Áudio UDP 49771",
                   0, 48, 532, 560, 20, 0);

    if (g_small_font != NULL) {
        HWND control = GetDlgItem(g_window, ID_STATUS);
        if (control != NULL) SendMessageW(control, WM_SETFONT,
                                          (WPARAM)g_font, TRUE);
    }
}

static void paint_window(HWND window)
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    RECT client;
    RECT header;
    RECT configuration;
    RECT status_card;
    HBRUSH background;
    GetClientRect(window, &client);
    background = CreateSolidBrush(RGB(17, 19, 32));
    FillRect(dc, &client, background);
    DeleteObject(background);

    header.left = 0;
    header.top = 0;
    header.right = client.right;
    header.bottom = 190;
    draw_gradient(dc, header, RGB(58, 34, 123), RGB(110, 52, 177));
    {
        HBRUSH orb = CreateSolidBrush(RGB(126, 79, 206));
        HGDIOBJ old = SelectObject(dc, orb);
        HPEN pen = CreatePen(PS_NULL, 0, RGB(126, 79, 206));
        HGDIOBJ old_pen = SelectObject(dc, pen);
        Ellipse(dc, client.right - 165, -82, client.right + 10, 93);
        SelectObject(dc, old_pen);
        SelectObject(dc, old);
        DeleteObject(pen);
        DeleteObject(orb);
    }
    draw_text(dc, g_small_font, L"WAVELINK  /  WINDOWS PC", 48, 29,
              RGB(222, 211, 255));
    {
        HFONT title = CreateFontW(-34, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE,
                                  FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                  CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                  DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        draw_text(dc, title, L"WaveLink", 46, 55, RGB(255, 255, 255));
        DeleteObject(title);
    }
    draw_text(dc, g_font,
              L"Áudio do sistema para seu iPod — transmissão local, sem cabos.",
              49, 111, RGB(232, 225, 248));
    draw_text(dc, g_small_font, L"WASAPI  ·  UDP  ·  44,1 kHz mono", 49, 151,
              RGB(213, 196, 248));

    configuration.left = 28;
    configuration.top = 208;
    configuration.right = client.right - 28;
    configuration.bottom = 390;
    draw_card(dc, &configuration, RGB(28, 30, 48), RGB(62, 57, 88));
    draw_text(dc, g_small_font, L"CONFIGURAÇÃO DA TRANSMISSÃO", 48, 211,
              RGB(191, 174, 241));

    status_card.left = 28;
    status_card.top = 408;
    status_card.right = client.right - 28;
    status_card.bottom = 492;
    draw_card(dc, &status_card, RGB(28, 30, 48), RGB(62, 57, 88));
    draw_text(dc, g_small_font, L"●", 48, 425,
              wl_server_is_running(g_server) ? RGB(107, 230, 177) :
                                               RGB(174, 163, 207));
    draw_text(dc, g_small_font, L"ESTADO DO SERVIDOR", 68, 425,
              RGB(191, 174, 241));
    draw_text(dc, g_small_font, L"VERSÃO ESTÁVEL 1.0.0  ·  protocolo WaveLink v1", 48, 568,
              RGB(133, 127, 154));
    EndPaint(window, &paint);
}

static void exit_application(HWND window)
{
    if (g_exiting) return;
    g_exiting = TRUE;
    KillTimer(window, TIMER_STATUS);
    remove_tray_icon();
    if (g_server != NULL) wl_server_stop(g_server);
    DestroyWindow(window);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE:
        g_window = window;
        if (g_brand_icon != NULL) {
            SendMessageW(window, WM_SETICON, ICON_BIG, (LPARAM)g_brand_icon);
            SendMessageW(window, WM_SETICON, ICON_SMALL, (LPARAM)g_brand_icon);
        }
        create_controls(window);
        g_server = wl_server_create();
        if (g_server == NULL)
            set_text_if_changed(g_status_label, g_status_cache,
                                sizeof g_status_cache / sizeof g_status_cache[0],
                                L"Falha ao inicializar os recursos do servidor");
        SetTimer(window, TIMER_STATUS, 500u, NULL);
        g_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
        return 0;
    case WM_PAINT:
        paint_window(window);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wparam;
        HWND control = (HWND)lparam;
        int control_id = GetDlgCtrlID(control);
        SetBkMode(dc, TRANSPARENT);
        if (control_id == ID_STATUS) {
            SetTextColor(dc, wl_server_is_running(g_server) ?
                         RGB(220, 247, 234) : RGB(221, 218, 235));
        } else if (control_id == ID_CLIENTS) {
            SetTextColor(dc, RGB(196, 181, 230));
        } else {
            SetTextColor(dc, RGB(220, 216, 235));
        }
        return (LRESULT)GetStockObject(NULL_BRUSH);
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC dc = (HDC)wparam;
        SetTextColor(dc, RGB(242, 239, 250));
        SetBkColor(dc, RGB(24, 26, 42));
        return (LRESULT)g_input_brush;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *draw = (DRAWITEMSTRUCT *)lparam;
        if (draw != NULL && (draw->CtlID == ID_START ||
                             draw->CtlID == ID_MINIMIZE_TRAY)) {
            BOOL primary = draw->CtlID == ID_START;
            BOOL active = primary && wl_server_is_running(g_server);
            BOOL disabled = (draw->itemState & ODS_DISABLED) != 0;
            COLORREF fill = disabled ? RGB(71, 70, 84) :
                (active ? RGB(176, 67, 91) :
                 (primary ? RGB(113, 72, 220) : RGB(53, 54, 76)));
            COLORREF border = primary ? RGB(160, 126, 255) : RGB(79, 78, 103);
            COLORREF text = disabled ? RGB(160, 158, 171) : RGB(255, 255, 255);
            HBRUSH brush = CreateSolidBrush(fill);
            HPEN pen = CreatePen(PS_SOLID, 1, border);
            HGDIOBJ old_brush = SelectObject(draw->hDC, brush);
            HGDIOBJ old_pen = SelectObject(draw->hDC, pen);
            RECT r = draw->rcItem;
            RoundRect(draw->hDC, r.left + 1, r.top + 1,
                      r.right - 1, r.bottom - 1, 12, 12);
            SelectObject(draw->hDC, old_brush);
            SelectObject(draw->hDC, old_pen);
            SetBkMode(draw->hDC, TRANSPARENT);
            SetTextColor(draw->hDC, text);
            SelectObject(draw->hDC, g_font);
            DrawTextW(draw->hDC, primary ?
                      (active ? L"PARAR TRANSMISSÃO" : L"INICIAR TRANSMISSÃO") :
                      L"MINIMIZAR PARA BANDEJA", -1, &r,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            if ((draw->itemState & ODS_FOCUS) != 0) {
                InflateRect(&r, -5, -5);
                DrawFocusRect(draw->hDC, &r);
            }
            DeleteObject(brush);
            DeleteObject(pen);
            return TRUE;
        }
        break;
    }
    case WM_COMMAND:
        if (LOWORD(wparam) == ID_START && HIWORD(wparam) == BN_CLICKED) {
            start_or_stop_server();
            InvalidateRect(window, NULL, FALSE);
            return 0;
        }
        if (LOWORD(wparam) == ID_MINIMIZE_TRAY && HIWORD(wparam) == BN_CLICKED) {
            hide_to_tray();
            return 0;
        }
        break;
    case WM_TIMER:
        if (wparam == TIMER_STATUS) {
            update_status();
            InvalidateRect(window, NULL, FALSE);
            return 0;
        }
        break;
    case WM_SIZE:
        if (wparam == SIZE_MINIMIZED) hide_to_tray();
        return 0;
    case WM_CLOSE:
        if (!g_exiting) {
            hide_to_tray();
            return 0;
        }
        break;
    case WM_TRAY_ICON:
        {
            UINT tray_event;
            UINT icon_id;
            if (g_tray_version4) {
                tray_event = LOWORD((UINT_PTR)lparam);
                icon_id = HIWORD((UINT_PTR)lparam);
            } else {
                tray_event = (UINT)lparam;
                icon_id = (UINT)wparam;
            }
            if (icon_id == TRAY_ICON_ID &&
                (tray_event == WM_LBUTTONDBLCLK || tray_event == NIN_SELECT ||
                 tray_event == NIN_KEYSELECT))
                restore_from_tray();
            else if (icon_id == TRAY_ICON_ID &&
                     (tray_event == WM_RBUTTONUP || tray_event == WM_CONTEXTMENU))
                show_tray_menu();
        }
        return 0;
    case WM_COMMAND + 0x10000:
        break;
    case WM_DESTROY:
        remove_tray_icon();
        if (g_server != NULL) {
            wl_server_destroy(g_server);
            g_server = NULL;
        }
        if (g_font != NULL) DeleteObject(g_font);
        if (g_small_font != NULL) DeleteObject(g_small_font);
        if (g_input_brush != NULL) DeleteObject(g_input_brush);
        if (g_brand_icon != NULL) DestroyIcon(g_brand_icon);
        PostQuitMessage(0);
        return 0;
    default:
        if (g_taskbar_created != 0u && message == g_taskbar_created &&
            IsWindowVisible(window) == FALSE) {
            g_tray_added = FALSE;
            add_tray_icon();
        }
        break;
    }
    if (message == WM_COMMAND && LOWORD(wparam) == MENU_RESTORE) {
        restore_from_tray();
        return 0;
    }
    if (message == WM_COMMAND && LOWORD(wparam) == MENU_EXIT) {
        exit_application(window);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous,
                    PWSTR command_line, int show_command)
{
    WNDCLASSEXW window_class;
    RECT bounds = {0, 0, 800, 610};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    MSG message;
    (void)previous;
    (void)command_line;
    g_instance = instance;
    g_brand_icon = create_brand_icon();
    memset(&window_class, 0, sizeof window_class);
    window_class.cbSize = sizeof window_class;
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hIcon = g_brand_icon;
    window_class.hIconSm = g_brand_icon;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    window_class.lpszClassName = APP_CLASS;
    if (!RegisterClassExW(&window_class)) return 1;
    AdjustWindowRect(&bounds, style, FALSE);
    g_window = CreateWindowExW(0, APP_CLASS, APP_NAME, style,
                               CW_USEDEFAULT, CW_USEDEFAULT,
                               bounds.right - bounds.left,
                               bounds.bottom - bounds.top,
                               NULL, NULL, instance, NULL);
    if (g_window == NULL) {
        if (g_brand_icon != NULL) DestroyIcon(g_brand_icon);
        return 2;
    }
    ShowWindow(g_window, show_command == SW_HIDE ? SW_SHOWNORMAL : show_command);
    UpdateWindow(g_window);
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return (int)message.wParam;
}
