#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include "dms_rename_win32.h"
#include <stdlib.h>

int dms_win32_rename_no_replace(HANDLE object, HANDLE root,
    const char *destination, DWORD *error)
{
    FILE_RENAME_INFO *info;
    DWORD size, failure = ERROR_INVALID_PARAMETER;
    int count, ok = 0;
    if (error) *error = failure;
    if (object == INVALID_HANDLE_VALUE || !destination || !*destination) return 0;
    count = MultiByteToWideChar(CP_ACP, 0, destination, -1, NULL, 0);
    if (count <= 0 || count > MAX_PATH) return 0;
    size = (DWORD)(sizeof(*info) + (size_t)count * sizeof(WCHAR));
    info = (FILE_RENAME_INFO *)calloc(1U, size);
    if (!info) {
        if (error) *error = ERROR_NOT_ENOUGH_MEMORY;
        return 0;
    }
    info->ReplaceIfExists = FALSE;
    info->RootDirectory = root;
    info->FileNameLength = (DWORD)((count - 1) * sizeof(WCHAR));
    if (MultiByteToWideChar(CP_ACP, 0, destination, -1,
                            info->FileName, count) == count) {
        ok = SetFileInformationByHandle(object, FileRenameInfo, info, size) != 0;
        failure = ok ? ERROR_SUCCESS : GetLastError();
    }
    free(info);
    if (error) *error = failure;
    return ok;
}
