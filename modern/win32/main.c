/* Minimal read-only Win32 shell. No MFC, C++ runtime or additional resources. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <string.h>

#include "../core/dms_probe.h"

#if defined(_WIN64)
#error This target must be compiled for Win32 (x86).
#endif

#define DMS_BUTTON_OPEN 1001
#define DMS_WINDOW_CLASS "DmsEditorWin32"

static HWND status_control = NULL;

static void show_file_dialog(HWND window)
{
    OPENFILENAMEA dialog;
    char file_name[MAX_PATH];
    DmsProbeResult probe;
    DmsProbeStatus status;
    char message[256];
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

    dms_format_magic(probe.magic, magic);
    sprintf(message, "Read-only inspection successful.\r\n"
                     "Size: %lu bytes\r\nFirst four bytes: %s\r\n"
                     "Game format not identified yet; no file was modified.",
            probe.file_size, magic);
    SetWindowTextA(status_control, message);
}

static LRESULT CALLBACK editor_window_proc(HWND window, UINT message,
                                           WPARAM w_param, LPARAM l_param)
{
    (void)l_param;

    switch (message) {
        case WM_CREATE:
            CreateWindowA("BUTTON", "Open file...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          16, 16, 136, 28, window, (HMENU)DMS_BUTTON_OPEN,
                          (HINSTANCE)GetModuleHandleA(NULL), NULL);
            status_control = CreateWindowA("STATIC",
                                          "Select a file to inspect its header (read only).",
                                          WS_CHILD | WS_VISIBLE | SS_LEFT,
                                          16, 60, 445, 105, window, NULL,
                                          (HINSTANCE)GetModuleHandleA(NULL), NULL);
            return 0;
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

    (void)previous_instance;
    (void)command_line;

    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = editor_window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = DMS_WINDOW_CLASS;
    window_class.hCursor = LoadCursor(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    if (!RegisterClassA(&window_class)) {
        return 1;
    }

    window = CreateWindowA(DMS_WINDOW_CLASS, "Descent Save Editor - Win32 prototype",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           CW_USEDEFAULT, CW_USEDEFAULT, 495, 220,
                           NULL, NULL, instance, NULL);
    if (window == NULL) {
        return 1;
    }

    ShowWindow(window, show_command);
    UpdateWindow(window);

    while (GetMessageA(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    return (int)message.wParam;
}
