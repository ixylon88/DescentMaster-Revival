#include "dms_level.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8)
         | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static unsigned char ascii_lower(unsigned char ch)
{
    return (ch >= 'A' && ch <= 'Z') ? (unsigned char)(ch + ('a' - 'A')) : ch;
}

static int same_name(const unsigned char *a, const char *b)
{
    while (*a != 0U && *b != '\0') {
        if (ascii_lower(*a++) != ascii_lower((unsigned char)*b++)) {
            return 0;
        }
    }
    return *a == 0U && *b == '\0';
}

static int valid_entry(const char *entry)
{
    size_t n = strlen(entry);
    size_t i;

    if (n < 5U || n > 12U || n - 4U > 8U ||
        !same_name((const unsigned char *)(entry + n - 4U), ".rdl")) {
        return 0;
    }
    for (i = 0U; i < n - 4U; ++i) {
        unsigned char ch = ascii_lower((unsigned char)entry[i]);
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
              ch == '_' || ch == '-')) {
            return 0;
        }
    }
    return 1;
}

static DmsLevelStatus read_at(FILE *input, long offset, unsigned char *p,
                              size_t count)
{
    if (fseek(input, offset, SEEK_SET) != 0) {
        return DMS_LEVEL_IO_ERROR;
    }
    if (fread(p, 1U, count, input) != count) {
        return ferror(input) ? DMS_LEVEL_IO_ERROR : DMS_LEVEL_MALFORMED;
    }
    return DMS_LEVEL_OK;
}

/* The DOS Registered v25 game header has a 119-byte packed layout.
   The loader copies matcen records, then rebuilds only fuelcen_num. */
static DmsLevelStatus read_robot_centers(FILE *input, long start,
    unsigned long game, unsigned long end, DmsD1Geometry *geometry)
{
    unsigned char header[119], record[16];
    unsigned long offset, count;
    unsigned int i, seg;
    DmsLevelStatus status;
    if (end - game < sizeof(header)) return DMS_LEVEL_MALFORMED;
    status = read_at(input, start + (long)game, header, sizeof(header));
    if (status != DMS_LEVEL_OK) return status;
    if (le16(header) != 0x6705U) return DMS_LEVEL_MALFORMED;
    if (le16(header + 2U) != 25U) return DMS_LEVEL_UNSUPPORTED;
    if (le32(header + 4U) != sizeof(header)) return DMS_LEVEL_MALFORMED;
    offset = le32(header + 107U);
    count = le32(header + 111U);
    if (count != geometry->robot_centers || le32(header + 115U) != 16UL)
        return DMS_LEVEL_MALFORMED;
    if (count == 0UL && offset == 0xffffffffUL) return DMS_LEVEL_OK;
    if (offset < game + sizeof(header) || offset > end || count * 16UL > end - offset)
        return DMS_LEVEL_MALFORMED;
    for (i = 0U; i < (unsigned int)count; ++i) {
        status = read_at(input, start + (long)(offset + 16UL*i), record, sizeof(record));
        if (status != DMS_LEVEL_OK) return status;
        seg = le16(record + 12U);
        if (seg >= geometry->segments) return DMS_LEVEL_MALFORMED;
        geometry->robot_original_segment[i] = (unsigned short)seg;
    }
    return DMS_LEVEL_OK;
}

/* All bounds are relative to this entry, never the surrounding archive. */
static DmsLevelStatus read_rdl(FILE *input, long start, long size,
                              DmsLevelMetadata *result, DmsD1Geometry *geometry,
                              DmsD1LevelIndex *index)
{
    unsigned char header[20];
    unsigned char mine_header[5];
    unsigned long mine, game, hostage;
    unsigned int vertices, segments;
    DmsLevelStatus status;

    if (size < 25L) {
        return DMS_LEVEL_MALFORMED;
    }
    status = read_at(input, start, header, sizeof(header));
    if (status != DMS_LEVEL_OK) {
        return status;
    }
    if (memcmp(header, "LVLP", 4U) != 0 || le32(header + 4U) != 1UL) {
        return DMS_LEVEL_UNSUPPORTED;
    }
    mine = le32(header + 8U);
    game = le32(header + 12U);
    hostage = le32(header + 16U);
    if (mine < 20UL || game > (unsigned long)size || game < mine ||
        game - mine < 5UL || hostage < game || hostage > (unsigned long)size) {
        return DMS_LEVEL_MALFORMED;
    }
    status = read_at(input, start + (long)mine, mine_header, sizeof(mine_header));
    if (status != DMS_LEVEL_OK) {
        return status;
    }
    if (mine_header[0] != 0U) {
        return DMS_LEVEL_UNSUPPORTED;
    }
    vertices = le16(mine_header + 1U);
    segments = le16(mine_header + 3U);
    if (vertices == 0U || vertices > 3600U || segments == 0U ||
        segments > 900U || (unsigned long)vertices * 12UL > game - mine - 5UL) {
        return DMS_LEVEL_MALFORMED;
    }
    if (geometry && !dms_d1_geometry_read_indexed(input,
        start + (long)(mine + 5UL + (unsigned long)vertices * 12UL),
        start + (long)game, vertices, segments, geometry,
        index ? index->segments : NULL)) {
        return ferror(input) ? DMS_LEVEL_IO_ERROR : DMS_LEVEL_MALFORMED;
    }
    if (geometry) {
        status = read_robot_centers(input, start, game, hostage, geometry);
        if (status != DMS_LEVEL_OK) return status;
    }
    if (index) {
        index->vertex_start = start + (long)mine + 5L;
        index->vertex_end = index->vertex_start + (long)vertices * 12L;
    }
    result->vertices = vertices;
    result->segments = segments;
    return DMS_LEVEL_OK;
}

static DmsLevelStatus read_hog(FILE *input, long size, const char *entry,
                              DmsLevelMetadata *result, DmsD1Geometry *geometry,
                              DmsD1LevelIndex *index)
{
    unsigned char header[17];
    long pos = 3L;
    long found_start = 0L, found_size = 0L;
    unsigned long length;
    int found = 0;
    DmsLevelStatus status;

    if (size < 3L) {
        return DMS_LEVEL_MALFORMED;
    }
    status = read_at(input, 0L, header, 3U);
    if (status != DMS_LEVEL_OK) {
        return status;
    }
    if (memcmp(header, "DHF", 3U) != 0) {
        return DMS_LEVEL_UNSUPPORTED;
    }
    while (pos < size) {
        if (size - pos < 17L) {
            return DMS_LEVEL_MALFORMED;
        }
        status = read_at(input, pos, header, sizeof(header));
        if (status != DMS_LEVEL_OK) {
            return status;
        }
        pos += 17L;
        length = le32(header + 13U);
        if (header[0] == 0U || memchr(header, 0, 13U) == NULL ||
            length > (unsigned long)(size - pos)) {
            return DMS_LEVEL_MALFORMED;
        }
        if (same_name(header, entry)) {
            if (found) {
                return DMS_LEVEL_AMBIGUOUS;
            }
            found = 1;
            found_start = pos;
            found_size = (long)length;
        }
        /* This cannot overflow long: the entry must fit in size - pos. */
        pos += (long)length;
    }
    if (!found) {
        return DMS_LEVEL_NOT_FOUND;
    }
    return read_rdl(input, found_start, found_size, result, geometry, index);
}

static DmsLevelStatus read_level(const char *path, const char *entry,
    DmsLevelMetadata *result, DmsD1Geometry *geometry,
    DmsD1LevelIndex *index, FILE **stream, DmsReadAccess *access)
{
    FILE *input;
    long size;
    DmsLevelStatus status;

    if (stream) *stream = NULL;
    if (geometry) memset(geometry, 0, sizeof(*geometry));
    if (result == NULL) {
        return DMS_LEVEL_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof(*result));
    if (path == NULL || path[0] == '\0' || (entry != NULL && !valid_entry(entry))) {
        return DMS_LEVEL_INVALID_ARGUMENT;
    }
    errno = 0;
    input = DMS_READ_OPEN(access, path);
    if (input == NULL) {
#ifdef ENOENT
        if (errno == ENOENT) {
            return DMS_LEVEL_FILE_MISSING;
        }
#endif
        return DMS_LEVEL_OPEN_FAILED;
    }
    if (fseek(input, 0L, SEEK_END) != 0 || (size = ftell(input)) < 0L) {
        status = DMS_LEVEL_IO_ERROR;
    } else if (entry == NULL) {
        status = read_rdl(input, 0L, size, result, geometry, index);
    } else {
        status = read_hog(input, size, entry, result, geometry, index);
    }
    if (status == DMS_LEVEL_OK && stream) {
        *stream = input;
        return status;
    }
    if (DMS_READ_CLOSE(access, input) != 0 && status == DMS_LEVEL_OK) {
        status = DMS_LEVEL_IO_ERROR;
    }
    if (status != DMS_LEVEL_OK) {
        if (geometry) memset(geometry, 0, sizeof(*geometry));
        memset(result, 0, sizeof(*result));
    }
    return status;
}

DmsLevelStatus dms_read_d1_level_metadata(const char *path, const char *entry,
    DmsLevelMetadata *result)
{
    return dms_read_d1_level_metadata_access(path, entry, result, NULL);
}

DmsLevelStatus dms_read_d1_level_geometry(const char *path, const char *entry,
    DmsLevelMetadata *result, DmsD1Geometry *geometry)
{
    if (!geometry) {
        if (result) memset(result, 0, sizeof(*result));
        return DMS_LEVEL_INVALID_ARGUMENT;
    }
    return read_level(path, entry, result, geometry, NULL, NULL, NULL);
}

DmsLevelStatus dms_open_d1_level_index(const char *path, const char *entry,
    DmsLevelMetadata *result, DmsD1Geometry *geometry,
    DmsD1LevelIndex *index, FILE **stream)
{
    return dms_open_d1_level_index_access(path, entry, result, geometry, index, stream, NULL);
}

DmsLevelStatus dms_open_d1_level_index_access(const char *path, const char *entry,
    DmsLevelMetadata *result, DmsD1Geometry *geometry, DmsD1LevelIndex *index,
    FILE **stream, DmsReadAccess *access)
{
    if (stream) *stream = NULL;
    if (!geometry || !index || !stream) {
        if (result) memset(result, 0, sizeof(*result));
        if (geometry) memset(geometry, 0, sizeof(*geometry));
        return DMS_LEVEL_INVALID_ARGUMENT;
    }
    return read_level(path, entry, result, geometry, index, stream, access);
}

DmsLevelStatus dms_read_d1_level_metadata_access(const char *path, const char *entry,
    DmsLevelMetadata *result, DmsReadAccess *access)
{
    return read_level(path, entry, result, NULL, NULL, NULL, access);
}

const char *dms_level_status_text(DmsLevelStatus status)
{
    switch (status) {
        case DMS_LEVEL_OK: return "D1 level metadata read";
        case DMS_LEVEL_INVALID_ARGUMENT: return "Invalid level filename or argument";
        case DMS_LEVEL_FILE_MISSING: return "Game data file missing";
        case DMS_LEVEL_OPEN_FAILED: return "Could not open game data";
        case DMS_LEVEL_IO_ERROR: return "Could not read game data";
        case DMS_LEVEL_MALFORMED: return "Malformed or truncated game data";
        case DMS_LEVEL_UNSUPPORTED: return "Unsupported game data format";
        case DMS_LEVEL_NOT_FOUND: return "Level not found in HOG";
        case DMS_LEVEL_AMBIGUOUS: return "Duplicate level entries in HOG";
        default: return "Unknown level error";
    }
}
