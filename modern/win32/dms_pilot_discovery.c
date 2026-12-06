/* Native Win32 read-only pilot discovery. No directory recursion and no
   file writes. The shared C89 core verifies actual RLPD formats. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

#include "dms_pilot_discovery.h"

static int append_component(const char *base, const char *component,
                            char *out, unsigned int capacity)
{
    unsigned int a, b;
    int slash;

    if (base == NULL || component == NULL || out == NULL ||
        base[0] == '\0' || component[0] == '\0') {
        return 0;
    }
    a = (unsigned int)strlen(base);
    b = (unsigned int)strlen(component);
    slash = base[a - 1U] != '\\' && base[a - 1U] != '/';
    if (a + (slash ? 1U : 0U) + b + 1U > capacity) {
        return 0;
    }
    memcpy(out, base, a);
    if (slash) {
        out[a++] = '\\';
    }
    memcpy(out + a, component, b + 1U);
    return 1;
}

static void add_sorted(DmsPilotCatalog *catalog, const DmsPilotInfo *pilot)
{
    unsigned int pos;
    unsigned int i;
    int compare;

    if (catalog->count >= DMS_PILOT_CATALOG_LIMIT) {
        catalog->truncated = 1;
        return;
    }

    pos = catalog->count;
    for (i = 0U; i < catalog->count; ++i) {
        compare = lstrcmpiA(pilot->callsign, catalog->entries[i].callsign);
        if (compare < 0 || (compare == 0 &&
            lstrcmpiA(pilot->directory, catalog->entries[i].directory) < 0)) {
            pos = i;
            break;
        }
    }

    for (i = catalog->count; i > pos; --i) {
        catalog->entries[i] = catalog->entries[i - 1U];
    }
    catalog->entries[pos] = *pilot;
    ++catalog->count;
}

static void scan_folder(const char *directory, DmsPilotCatalog *catalog)
{
    WIN32_FIND_DATAA entry;
    HANDLE search;
    char pattern[DMS_PILOT_PATH_CAPACITY];
    char full_path[DMS_PILOT_PATH_CAPACITY];
    DmsPilotInfo pilot;

    if (!append_component(directory, "*.plr", pattern, sizeof(pattern))) {
        catalog->truncated = 1;
        return;
    }
    search = FindFirstFileA(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if ((entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0U ||
            !append_component(directory, entry.cFileName, full_path,
                              sizeof(full_path))) {
            continue;
        }
        if (dms_pilot_open(full_path, &pilot) == DMS_PILOT_OK) {
            add_sorted(catalog, &pilot);
        }
    } while (FindNextFileA(search, &entry));

    FindClose(search);
}

int dms_discover_pilots(const char *directory, DmsPilotCatalog *catalog)
{
    DWORD attributes;
    char players_dir[DMS_PILOT_PATH_CAPACITY];

    if (catalog == NULL) {
        return 0;
    }
    memset(catalog, 0, sizeof(*catalog));

    if (directory == NULL || directory[0] == '\0' ||
        strlen(directory) >= DMS_PILOT_PATH_CAPACITY) {
        return 0;
    }
    attributes = GetFileAttributesA(directory);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0U) {
        return 0;
    }
    scan_folder(directory, catalog);

    /* Some ports use a Players subfolder. Search it only one level deep;
       the canonical DOS/Win32 game directory is always checked first. */
    if (append_component(directory, "Players", players_dir,
                         sizeof(players_dir))) {
        attributes = GetFileAttributesA(players_dir);
        if (attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0U) {
            scan_folder(players_dir, catalog);
        }
    } else {
        catalog->truncated = 1;
    }
    return 1;
}
