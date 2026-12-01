/* Minimal read-only Win32 shell. System DPI aware; no MFC or C++ runtime. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <string.h>

#include "../core/dms_probe.h"
#include "../core/dms_format.h"
#include "../core/dms_fields.h"

#if defined(_WIN64)
#error This target must be compiled for Win32 (x86).
#endif

#define DMS_BUTTON_OPEN 1001
#define DMS_WINDOW_CLASS "DmsEditorWin32"

/* System-DPI scaling uses Win32 functions available on legacy Windows. */
#define DMS_DEFAULT_DPI 96
#define DMS_CLIENT_WIDTH 480
#define DMS_CLIENT_HEIGHT 230

static HWND status_control = NULL;
static HFONT ui_font = NULL;
static int system_dpi_x = DMS_DEFAULT_DPI;
static int system_dpi_y = DMS_DEFAULT_DPI;

static int scale_x(int value)
{
    return MulDiv(value, system_dpi_x, DMS_DEFAULT_DPI);
}

static int scale_y(int value)
{
    return MulDiv(value, system_dpi_y, DMS_DEFAULT_DPI);
}

static void initialize_system_dpi(void)
{
    HDC screen = GetDC(NULL);

    if (screen != NULL) {
        int x = GetDeviceCaps(screen, LOGPIXELSX);
        int y = GetDeviceCaps(screen, LOGPIXELSY);

        if (x > 0) {
            system_dpi_x = x;
        }
        if (y > 0) {
            system_dpi_y = y;
        }

        ReleaseDC(NULL, screen);
    }
}

static void apply_ui_font(HWND control)
{
    if (control != NULL && ui_font != NULL) {
        SendMessageA(control, WM_SETFONT, (WPARAM)ui_font, (LPARAM)TRUE);
    }
}

static void show_file_dialog(HWND window)
{
    OPENFILENAMEA dialog;
    char file_name[MAX_PATH];
    DmsProbeResult probe;
    DmsProbeStatus status;
    char message[512];
    DmsSaveFields fields;
    DmsFieldsStatus field_status;
    DmsFormatKind kind;
    unsigned long version;
    char magic[5];
    DWORD dialog_error;

    memset(&dialog, 0, sizeof(dialog));
    memset(file_name, 0, sizeof(file_name));
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window;
    dialog.lpstrFilter = "All files (*.*)\0*.*\0\0";
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = sizeof(file_name);
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    if (!GetOpenFileNameA(&dialog)) {
        dialog_error = CommDlgExtendedError();
        if (dialog_error != 0U) {
            SetWindowTextA(status_control, "Cannot open the file selection dialog.");
        }
        return; /* User cancellation leaves previous status intact. */
    }

    status = dms_probe_file(file_name, &probe);
    if (status != DMS_PROBE_OK) {
        SetWindowTextA(status_control, dms_probe_status_text(status));
        return;
    }

    kind = dms_identify_format(&probe, &version);
    dms_format_magic(probe.magic, magic);

    if (kind == DMS_FORMAT_DESCENT1_SAVE ||
        kind == DMS_FORMAT_DESCENT2_SAVE) {
        field_status = dms_read_save_fields(file_name, &fields);
        if (field_status == DMS_FIELDS_OK) {
            sprintf(message, "%s\r\n"
                             "Description: %s | Mission: %s\r\n"
                             "Level: %ld | Lives: %u\r\n"
                             "Energy: %.2f | Shields: %.2f\r\n"
                             "Read-only preview; full file not validated.",
                    dms_format_kind_name(fields.format),
                    fields.description, fields.mission,
                    fields.current_level, fields.lives,
                    fields.energy, fields.shields);
        } else {
            sprintf(message, "%s\r\n"
                             "Fields unavailable: %s\r\n"
                             "No file was modified.",
                    dms_format_kind_name(kind),
                    dms_fields_status_text(field_status));
        }
    } else {
        sprintf(message, "Header: %s\r\n"
                         "Signature: %s | Version: %lu | Size: %lu bytes\r\n"
                         "Field preview only supports known DGSS saves.\r\n"
                         "No file was modified.",
                dms_format_kind_name(kind), magic, version, probe.file_size);
    }

    SetWindowTextA(status_control, message);
}

static LRESULT CALLBACK editor_window_proc(HWND window, UINT message,
                                           WPARAM w_param, LPARAM l_param)
{
    (void)l_param;

    switch (message) {
        case WM_CREATE:
        {
            HWND open_button = CreateWindowA(
                "BUTTON", "Open file...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                scale_x(16), scale_y(16), scale_x(136), scale_y(28),
                window, (HMENU)DMS_BUTTON_OPEN,
                (HINSTANCE)GetModuleHandleA(NULL), NULL);

            status_control = CreateWindowA(
                "STATIC", "Select a file to inspect its header (read only).",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                scale_x(16), scale_y(60), scale_x(445), scale_y(155),
                window, NULL, (HINSTANCE)GetModuleHandleA(NULL), NULL);

            apply_ui_font(open_button);
            apply_ui_font(status_control);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(w_param) == DMS_BUTTON_OPEN) {
                show_file_dialog(window);
                return 0;
            }
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(window, message, w_param, l_param);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous_instance,
                   LPSTR command_line, int show_command)
{
    WNDCLASSA window_class;
    HWND window;
    MSG message;
    RECT client_rect;
    DWORD window_style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

    (void)previous_instance;
    (void)command_line;

    initialize_system_dpi();

    /* "MS Shell Dlg" maps to the system's dialog font on classic Windows. */
    ui_font = CreateFontA(-MulDiv(9, system_dpi_y, 72),
                          0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                          CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                          FF_DONTCARE, "MS Shell Dlg");

    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = editor_window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = DMS_WINDOW_CLASS;
    window_class.hCursor = LoadCursor(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    if (!RegisterClassA(&window_class)) {
        return 1;
    }

    client_rect.left = 0;
    client_rect.top = 0;
    client_rect.right = scale_x(DMS_CLIENT_WIDTH);
    client_rect.bottom = scale_y(DMS_CLIENT_HEIGHT);

    if (!AdjustWindowRect(&client_rect, window_style, FALSE)) {
        if (ui_font != NULL) {
            DeleteObject(ui_font);
        }
        return 1;
    }

    window = CreateWindowA(DMS_WINDOW_CLASS, "Descent Save Editor - Win32 prototype",
                           window_style, CW_USEDEFAULT, CW_USEDEFAULT,
                           client_rect.right - client_rect.left,
                           client_rect.bottom - client_rect.top,
                           NULL, NULL, instance, NULL);
    if (window == NULL) {
        if (ui_font != NULL) {
            DeleteObject(ui_font);
        }
        return 1;
    }

    ShowWindow(window, show_command);
    UpdateWindow(window);

    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    if (ui_font != NULL) {
        DeleteObject(ui_font);
    }

    return (int)message.wParam;
}
