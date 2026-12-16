#include "dms_mission.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#define MAX_LEVELS 30
#define MAX_SECRETS 5

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static int upper(int c)
{
    return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;
}

static int equal(const char *a, const char *b)
{
    while (*a && *b && upper((unsigned char)*a) == upper((unsigned char)*b)) {
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int stem(const char *s, size_t n)
{
    size_t i;
    char name[9];
    if (n == 0U || n > 8U) return 0;
    for (i = 0U; i < n; ++i) {
        int c = upper((unsigned char)s[i]);
        name[i] = (char)c;
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '_' || c == '-')) return 0;
    }
    name[n] = '\0';
    if (equal(name, "CON") || equal(name, "PRN") || equal(name, "AUX") ||
        equal(name, "NUL") || (n == 4U &&
        (memcmp(name, "COM", 3U) == 0 || memcmp(name, "LPT", 3U) == 0) &&
        name[3] >= '0' && name[3] <= '9')) return 0;
    return 1;
}

static int filename(const char *s, const char *extension)
{
    size_t n = strlen(s);
    return n >= 5U && n <= 12U && stem(s, n - 4U) && equal(s + n - 4U, extension);
}

static int join(char *out, size_t capacity, const char *dir, const char *name)
{
    size_t n = strlen(dir), m = strlen(name);
    if (!n || n >= capacity || m + 2U > capacity - n) return 0;
    memcpy(out, dir, n);
    if (dir[n-1U] != '/' && dir[n-1U] != '\\') {
        out[n++] = strchr(dir, '\\') != NULL || strchr(dir, ':') != NULL ? '\\' : '/';
    }
    memcpy(out + n, name, m + 1U);
    return 1;
}

/* Reject long/binary lines; read DOS CRLF and Unix LF without relying on CRT translation. */
static int line(FILE *f, char s[80])
{
    size_t n = 0U;
    int c;
    while ((c = fgetc(f)) != EOF && c != '\n') {
        if (n == 79U || c == 0 || (c < 32 && c != '\r' && c != '\t') || c > 126) return -1;
        s[n++] = (char)c;
    }
    if (ferror(f)) return -2;
    if (c == EOF && !n) return 0;
    if (n && s[n-1U] == '\r') --n;
    s[n] = '\0';
    return strchr(s, '\r') == NULL ? 1 : -1;
}

static char *trim(char *s)
{
    size_t n;
    while (*s == ' ' || *s == '\t') ++s;
    n = strlen(s);
    while (n && (s[n-1U] == ' ' || s[n-1U] == '\t')) s[--n] = '\0';
    return s;
}

static int number(const char *s, int max)
{
    int n = 0;
    if (!*s) return -1;
    while (*s >= '0' && *s <= '9') {
        n = n * 10 + (*s++ - '0');
        if (n > max) return -1;
    }
    return *s == '\0' ? n : -1;
}

static DmsMissionStatus parse_msn(FILE *f, DmsMissionTarget *out)
{
    char buf[80], *key, *value, *comma;
    int rc, i, n, levels = 0, secrets = -1, hog = 0, phase = 0;
    int hog_whitespace;
    char *comment;
    while ((rc = line(f, buf)) > 0) {
        key = buf;
        if (!*key || *key == ';') {
            if (phase < 2) return DMS_MISSION_DESCRIPTOR_INVALID;
            continue;
        }
        value = strchr(key, '=');
        if (value == NULL || *key == ' ' || *key == '\t') return DMS_MISSION_DESCRIPTOR_INVALID;
        *value++ = '\0';
        key = trim(key);
        hog_whitespace = strchr(value, '\t') != NULL ||
                         (*value && value[strlen(value)-1U] == ' ');
        if (!equal(key, "hog")) {
            comment = strchr(value, ';');
            if (comment != NULL) *comment = '\0';
        }
        value = trim(value);
        if (phase == 0) {
            if (!equal(key, "name") || !*value) return DMS_MISSION_DESCRIPTOR_INVALID;
            ++phase;
        } else if (phase == 1) {
            if (!equal(key, "type") || !equal(value, "normal")) return DMS_MISSION_UNSUPPORTED;
            ++phase;
        } else if (equal(key, "hog")) {
            if (hog || hog_whitespace || !filename(value, ".HOG")) return DMS_MISSION_DESCRIPTOR_INVALID;
            strcpy(out->alternate_hog, value);
            hog = 1;
        } else if (equal(key, "num_levels") || equal(key, "num_secrets")) {
            int secret = equal(key, "num_secrets");
            if ((!secret && levels) || (secret && (!levels || secrets >= 0))) return DMS_MISSION_DESCRIPTOR_INVALID;
            n = number(value, secret ? MAX_SECRETS : MAX_LEVELS);
            if (n < 0 || (!secret && !n)) return DMS_MISSION_DESCRIPTOR_INVALID;
            if (secret) secrets = n; else levels = n;
            for (i = 1; i <= n; ++i) {
                rc = line(f, buf);
                if (rc != 1) return rc == -2 ? DMS_MISSION_IO_ERROR : DMS_MISSION_DESCRIPTOR_INVALID;
                comment = strchr(buf, ';');
                if (comment != NULL) {
                    /* The original filename token ends at whitespace; an
                       adjacent semicolon in a filename is not a comment. */
                    if (comment == buf || (comment[-1] != ' ' &&
                        comment[-1] != '\t' && (!secret || strchr(buf, ',') == NULL))) {
                        return DMS_MISSION_DESCRIPTOR_INVALID;
                    }
                    *comment = '\0';
                }
                if (secret) {
                    comma = strchr(buf, ',');
                    if (comma == NULL) return DMS_MISSION_DESCRIPTOR_INVALID;
                    *comma++ = '\0';
                    if (number(trim(comma), levels) < 1) return DMS_MISSION_DESCRIPTOR_INVALID;
                }
                if (buf[0] == ' ' || buf[0] == '\t' || !filename(trim(buf), ".RDL")) return DMS_MISSION_DESCRIPTOR_INVALID;
                if (out->level == (secret ? -i : i)) strcpy(out->level_file, buf);
            }
        } else if (!equal(key, "briefing") && !equal(key, "ending")) {
            return DMS_MISSION_UNSUPPORTED;
        }
    }
    if (rc < 0) return rc == -2 ? DMS_MISSION_IO_ERROR : DMS_MISSION_DESCRIPTOR_INVALID;
    if (phase != 2 || !levels) return DMS_MISSION_DESCRIPTOR_INVALID;
    return out->level_file[0] ? DMS_MISSION_OK : DMS_MISSION_LEVEL_NOT_FOUND;
}

static DmsMissionStatus read_target(const char *save, const char *dir, DmsMissionTarget *out, DmsReadAccess *access)
{
    unsigned char header[8], data[21];
    const unsigned char *end;
    unsigned long raw, between;
    FILE *f;
    char name[13], path[260];
    DmsMissionStatus status;
    int ok;
    f = DMS_READ_OPEN(access, save);
    if (f == NULL) return DMS_MISSION_SAVE_ERROR;
    ok = fread(header, 1U, sizeof(header), f) == sizeof(header) &&
         fseek(f, 0x13A4L, SEEK_SET) == 0 &&
         fread(data, 1U, sizeof(data), f) == sizeof(data);
    if (DMS_READ_CLOSE(access, f) != 0 || !ok) return DMS_MISSION_SAVE_ERROR;
    if (memcmp(header, "DGSS", 4U) || le32(header + 4U) != 7UL) return DMS_MISSION_UNSUPPORTED;
    between = le32(data);
    if (between > 1UL) return DMS_MISSION_UNSUPPORTED;
    end = (const unsigned char *)memchr(data + 4U, 0, 9U);
    if (end == NULL) return DMS_MISSION_UNSUPPORTED;
    memcpy(out->mission, data + 4U, (size_t)(end - (data + 4U)));
    if (out->mission[0] && !stem(out->mission, strlen(out->mission))) return DMS_MISSION_UNSUPPORTED;
    out->between_levels = (int)between;
    raw = le32(data + (between ? 17U : 13U));
    if (raw >= 1UL && raw <= MAX_LEVELS) out->level = (int)raw;
    else if (raw >= 0xFFFFFFFBUL) out->level = -1 - (int)(0xFFFFFFFFUL - raw);
    else return DMS_MISSION_LEVEL_NOT_FOUND;
    if (!out->mission[0]) {
        if (out->level > 27 || out->level < -3) return DMS_MISSION_LEVEL_NOT_FOUND;
        if (out->level > 0) {
            strcpy(out->level_file, "LEVEL00.RDL");
            out->level_file[5] = (char)('0' + out->level / 10);
            out->level_file[6] = (char)('0' + out->level % 10);
        } else {
            strcpy(out->level_file, "LEVELS0.RDL");
            out->level_file[6] = (char)('0' - out->level);
        }
        return DMS_MISSION_OK;
    }
    strcpy(name, out->mission);
    strcat(name, ".MSN");
    if (!join(path, sizeof(path), dir, name)) return DMS_MISSION_INVALID_ARGUMENT;
    strcpy(out->alternate_hog, out->mission);
    strcat(out->alternate_hog, ".HOG");
    errno = 0;
    f = DMS_READ_OPEN(access, path);
    if (f == NULL) {
#ifdef ENOENT
        if (errno == ENOENT) return DMS_MISSION_DESCRIPTOR_MISSING;
#endif
        return DMS_MISSION_IO_ERROR;
    }
    status = parse_msn(f, out);
    if (DMS_READ_CLOSE(access, f) != 0 && status == DMS_MISSION_OK) status = DMS_MISSION_IO_ERROR;
    return status;
}

static DmsMissionStatus read_mission_access(const char *save_path,
    const char *game_dir, DmsMissionTarget *result, DmsReadAccess *access)
{
    DmsMissionStatus status;
    if (result == NULL) return DMS_MISSION_INVALID_ARGUMENT;
    memset(result, 0, sizeof(*result));
    if (save_path == NULL || !*save_path || game_dir == NULL || !*game_dir) return DMS_MISSION_INVALID_ARGUMENT;
    status = read_target(save_path, game_dir, result, access);
    if (status != DMS_MISSION_OK) memset(result, 0, sizeof(*result));
    return status;
}

DmsMissionStatus dms_read_d1_mission_target(const char *save_path,
    const char *game_dir, DmsMissionTarget *result)
{
    return read_mission_access(save_path, game_dir, result, NULL);
}

const char *dms_mission_status_text(DmsMissionStatus status)
{
    switch (status) {
        case DMS_MISSION_OK: return "D1 mission target identified";
        case DMS_MISSION_INVALID_ARGUMENT: return "Invalid path or argument";
        case DMS_MISSION_SAVE_ERROR: return "Could not read save header";
        case DMS_MISSION_UNSUPPORTED: return "Unsupported save or mission layout";
        case DMS_MISSION_DESCRIPTOR_MISSING: return "Could not open mission MSN file";
        case DMS_MISSION_DESCRIPTOR_INVALID: return "Malformed mission descriptor";
        case DMS_MISSION_IO_ERROR: return "Could not read mission descriptor";
        case DMS_MISSION_LEVEL_NOT_FOUND: return "Level not defined for this mission";
        default: return "Unknown mission error";
    }
}

static DmsLevelStatus read_asset(const char *dir, const char *asset,
    const char *entry, DmsLevelSource source, DmsResolvedLevel *out, DmsReadAccess *access)
{
    char path[260];
    DmsLevelStatus status;

    strcpy(out->asset_file, asset);
    if (!join(path, sizeof(path), dir, asset)) {
        return DMS_LEVEL_INVALID_ARGUMENT;
    }
    status = dms_read_d1_level_metadata_access(path, entry, &out->metadata, access);
    if (status == DMS_LEVEL_OK) {
        out->source = source;
    }
    return status;
}

static DmsLevelStatus resolve_level_access(const char *game_dir,
    const DmsMissionTarget *target, DmsResolvedLevel *result, DmsReadAccess *access)
{
    DmsLevelStatus status;

    if (result == NULL) {
        return DMS_LEVEL_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof(*result));
    if (game_dir == NULL || !*game_dir || target == NULL ||
        memchr(target->level_file, 0, sizeof(target->level_file)) == NULL ||
        memchr(target->alternate_hog, 0, sizeof(target->alternate_hog)) == NULL ||
        !filename(target->level_file, ".RDL") ||
        (target->alternate_hog[0] && !filename(target->alternate_hog, ".HOG"))) {
        return DMS_LEVEL_INVALID_ARGUMENT;
    }

    status = read_asset(game_dir, target->level_file, NULL,
                        DMS_LEVEL_SOURCE_LOOSE, result, access);
    if (status != DMS_LEVEL_FILE_MISSING) {
        return status;
    }
    if (target->alternate_hog[0]) {
        status = read_asset(game_dir, target->alternate_hog, target->level_file,
                            DMS_LEVEL_SOURCE_MISSION_HOG, result, access);
        if (status != DMS_LEVEL_FILE_MISSING && status != DMS_LEVEL_NOT_FOUND) {
            return status;
        }
    }
    return read_asset(game_dir, "DESCENT.HOG", target->level_file,
                      DMS_LEVEL_SOURCE_BASE_HOG, result, access);
}

DmsLevelStatus dms_resolve_d1_level(const char *game_dir,
    const DmsMissionTarget *target, DmsResolvedLevel *result)
{
    return resolve_level_access(game_dir, target, result, NULL);
}

DmsD1ResolutionStatus dms_resolve_d1_installation_access(const char *save_path,
    const char *game_dir, DmsD1ResolvedResources *out, DmsReadAccess *access)
{
    if (!out) return DMS_D1_RESOLUTION_ARGUMENT;
    memset(out, 0, sizeof(*out));
    out->status = DMS_D1_RESOLUTION_ARGUMENT;
    /* Unattempted underlying stages must not be mistaken for success. */
    out->mission_status = DMS_MISSION_INVALID_ARGUMENT;
    out->level_status = DMS_LEVEL_INVALID_ARGUMENT;
    if (!save_path || !*save_path || !game_dir || !*game_dir) return out->status;
    out->mission_status = read_mission_access(save_path, game_dir, &out->target, access);
    if (out->mission_status != DMS_MISSION_OK)
        return out->status = DMS_D1_RESOLUTION_MISSION;
    if (out->target.between_levels)
        return out->status = DMS_D1_RESOLUTION_BETWEEN_LEVELS;
    out->level_status = resolve_level_access(game_dir, &out->target, &out->level, access);
    if (out->level_status != DMS_LEVEL_OK)
        return out->status = DMS_D1_RESOLUTION_LEVEL;
    if (!join(out->pig_path, sizeof(out->pig_path), game_dir, "DESCENT.PIG") ||
        !join(out->level_path, sizeof(out->level_path), game_dir, out->level.asset_file)) {
        out->pig_path[0] = out->level_path[0] = '\0';
        return out->status;
    }
    return out->status = DMS_D1_RESOLUTION_SELECTED;
}

DmsD1ResolutionStatus dms_resolve_d1_installation(const char *save_path,
    const char *game_dir, DmsD1ResolvedResources *out)
{
    return dms_resolve_d1_installation_access(save_path, game_dir, out, NULL);
}
