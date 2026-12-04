/* Read-only Win32 save overview. Native API only; shared C89 reader unchanged. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <string.h>

#include "../core/dms_probe.h"
#include "../core/dms_format.h"
#include "../core/dms_fields.h"
#include "dms_build_info.h"

#if defined(_WIN64)
#error This target must be compiled for Win32 (x86).
#endif

#define DMS_BUTTON_OPEN 1001
#define DMS_WINDOW_CLASS "DmsEditorWin32"

#define DMS_DEFAULT_DPI 96
#define DMS_CLIENT_WIDTH 580
#define DMS_CLIENT_HEIGHT 393
#define DMS_FIELD_COUNT 6

enum DmsFieldIndex {
    DMS_FIELD_DESCRIPTION = 0,
    DMS_FIELD_MISSION,
    DMS_FIELD_LEVEL,
    DMS_FIELD_LIVES,
    DMS_FIELD_ENERGY,
    DMS_FIELD_SHIELDS
};

static HWND file_control = NULL;
static HWND status_control = NULL;
static HWND field_controls[DMS_FIELD_COUNT];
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

static HWND create_control(HWND parent, const char *window_class,
                           const char *caption, DWORD style,
                           int x, int y, int width, int height,
                           HMENU control_id)
{
    HWND control = CreateWindowA(
        window_class, caption, WS_CHILD | WS_VISIBLE | style,
        scale_x(x), scale_y(y), scale_x(width), scale_y(height),
        parent, control_id, (HINSTANCE)GetModuleHandleA(NULL), NULL);

    apply_ui_font(control);
    return control;
}

static int create_field_row(HWND window, const char *caption,
                            int field_index, int y)
{
    HWND label = create_control(window, "STATIC", caption, SS_LEFT,
                                34, y, 112, 22, NULL);

    field_controls[field_index] = create_control(window, "STATIC", "-",
                                                  SS_LEFT, 153, y, 391, 22, NULL);

    return label != NULL && field_controls[field_index] != NULL;
}

static void clear_field_values(void)
{
    int index;

    for (index = 0; index < DMS_FIELD_COUNT; ++index) {
        if (field_controls[index] != NULL) {
            SetWindowTextA(field_controls[index], "-");
        }
    }
}

/* The original Descent I 1.5 source stores an empty filename for its
   built-in mission. Its display name is "Descent: First Strike".
   Distinguish this inferred label from text actually stored in the save. */
static const char *mission_display_name(const DmsSaveFields *fields)
{
    if (fields->mission[0] != '\0') {
        return fields->mission;
    }

    if (fields->format == DMS_FORMAT_DESCENT1_SAVE) {
        return "Descent: First Strike (built-in, inferred)";
    }

    return "(empty in save file)";
}

static void show_field_values(const DmsSaveFields *fields)
{
    char number[64];

    SetWindowTextA(field_controls[DMS_FIELD_DESCRIPTION], fields->description);
    SetWindowTextA(field_controls[DMS_FIELD_MISSION],
                   mission_display_name(fields));

    sprintf(number, "%ld", fields->current_level);
    SetWindowTextA(field_controls[DMS_FIELD_LEVEL], number);

    sprintf(number, "%u", fields->lives);
    SetWindowTextA(field_controls[DMS_FIELD_LIVES], number);

    sprintf(number, "%.2f", fields->energy);
    SetWindowTextA(field_controls[DMS_FIELD_ENERGY], number);

    sprintf(number, "%.2f", fields->shields);
    SetWindowTextA(field_controls[DMS_FIELD_SHIELDS], number);
}

static const char *file_name_only(const char *path)
{
    const char *name = path;
    const char *separator = strrchr(path, '\\');
    const char *slash = strrchr(path, '/');

    if (separator != NULL) {
        name = separator + 1;
    }
    if (slash != NULL && slash >= name) {
        name = slash + 1;
    }

    return name;
}

static void show_file_dialog(HWND window)
{
    OPENFILENAMEA dialog;
    char file_name[MAX_PATH];
    char message[400];
    DmsProbeResult probe;
    DmsProbeStatus probe_status;
    DmsFormatKind kind;
    DmsSaveFields fields;
    DmsFieldsStatus field_status;
    unsigned long version;
    char magic[5];

    memset(&dialog, 0, sizeof(dialog));
    memset(file_name, 0, sizeof(file_name));

    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window;
    dialog.lpstrFilter = "Descent saves (*.sg?;*.mg?)\0*.sg?;*.mg?\0"
                         "All files (*.*)\0*.*\0\0";
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = sizeof(file_name);
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    if (!GetOpenFileNameA(&dialog)) {
        if (CommDlgExtendedError() != 0U) {
            SetWindowTextA(status_control, "Cannot open the file selection dialog.");
        }
        return; /* Cancellation retains the previous preview. */
    }

    clear_field_values();
    SetWindowTextA(file_control, file_name_only(file_name));

    probe_status = dms_probe_file(file_name, &probe);
    if (probe_status != DMS_PROBE_OK) {
        SetWindowTextA(status_control, dms_probe_status_text(probe_status));
        return;
    }

    kind = dms_identify_format(&probe, &version);
    if (kind != DMS_FORMAT_DESCENT1_SAVE &&
        kind != DMS_FORMAT_DESCENT2_SAVE) {
        dms_format_magic(probe.magic, magic);
        sprintf(message, "Header: %s (signature %s, version %lu, size %lu bytes).\r\n"
                         "No save values available for this file.",
                dms_format_kind_name(kind), magic, version, probe.file_size);
        SetWindowTextA(status_control, message);
        return;
    }

    field_status = dms_read_save_fields(file_name, &fields);
    if (field_status != DMS_FIELDS_OK) {
        sprintf(message, "%s\r\nFields unavailable: %s.",
                dms_format_kind_name(kind),
                dms_fields_status_text(field_status));
        SetWindowTextA(status_control, message);
        return;
    }

    show_field_values(&fields);
    sprintf(message, "%s  |  version %lu  |  %lu bytes\r\n"
                     "Read-only preview loaded. Full save integrity not verified.",
            dms_format_kind_name(fields.format), version, probe.file_size);
    SetWindowTextA(status_control, message);
}

static int create_overview(HWND window)
{
    HWND open_button;
    HWND file_label;
    HWND save_group;
    HWND player_group;
    HWND footer;

    open_button = create_control(window, "BUTTON", "Open save...",
                                 BS_PUSHBUTTON, 16, 14, 136, 29,
                                 (HMENU)DMS_BUTTON_OPEN);
    file_label = create_control(window, "STATIC", "File:", SS_LEFT,
                                166, 20, 32, 23, NULL);
    file_control = create_control(window, "STATIC", "No file selected",
                                  SS_LEFT, 204, 20, 351, 23, NULL);
    status_control = create_control(window, "STATIC",
                                    "Open a Descent I/II save to inspect its values.",
                                    SS_LEFT, 16, 57, 548, 43, NULL);

    save_group = create_control(window, "BUTTON", "Savegame",
                                BS_GROUPBOX, 16, 110, 548, 126, NULL);
    player_group = create_control(window, "BUTTON", "Player values",
                                  BS_GROUPBOX, 16, 247, 548, 108, NULL);

    footer = create_control(window, "STATIC",
                            "Read-only: no files are modified. Weapon details are not yet decoded.",
                            SS_LEFT, 16, 369, 548, 18, NULL);

    if (open_button == NULL || file_label == NULL || file_control == NULL ||
        status_control == NULL || save_group == NULL ||
        player_group == NULL || footer == NULL) {
        return 0;
    }

    if (!create_field_row(window, "Description:", DMS_FIELD_DESCRIPTION, 138) ||
        !create_field_row(window, "Mission:", DMS_FIELD_MISSION, 166) ||
        !create_field_row(window, "Current level:", DMS_FIELD_LEVEL, 194) ||
        !create_field_row(window, "Lives:", DMS_FIELD_LIVES, 273) ||
        !create_field_row(window, "Energy:", DMS_FIELD_ENERGY, 301) ||
        !create_field_row(window, "Shields:", DMS_FIELD_SHIELDS, 329)) {
        return 0;
    }

    return 1;
}

static LRESULT CALLBACK editor_window_proc(HWND window, UINT message,
                                           WPARAM w_param, LPARAM l_param)
{
    (void)l_param;

    switch (message) {
        case WM_CREATE:
            return create_overview(window) ? 0 : -1;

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
    char window_title[128];
    DWORD window_style = WS_OVERLAPPED | WS_CAPTION |
                         WS_SYSMENU | WS_MINIMIZEBOX;

    (void)previous_instance;
    (void)command_line;

    initialize_system_dpi();

    /* MS Shell Dlg resolves to the classic system dialog font. */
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
        if (ui_font != NULL) {
            DeleteObject(ui_font);
        }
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

    sprintf(window_title, "Descent Save Editor - %s", DMS_BUILD_LABEL);

    window = CreateWindowA(DMS_WINDOW_CLASS, window_title,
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
