#include "dms_d1_structure.h"

#include <stdio.h>
#include <string.h>

#define PREFIX_END 0x143FUL
#define BETWEEN_OFFSET 0x13A4UL
#define AI_BYTES (8UL + 350UL * 184UL + 2500UL * 16UL + 8UL * 16UL + 13UL * 4UL)

typedef struct Reader {
    FILE *file;
    DmsD1StructureReport *report;
    DmsD1StructureStatus status;
} Reader;

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static int take(Reader *r, unsigned char *p, unsigned int size)
{
    size_t n = fread(p, 1U, size, r->file);
    r->report->offset += (unsigned long)n;
    if (n != size) {
        r->status = ferror(r->file) ? DMS_D1_STRUCTURE_IO : DMS_D1_STRUCTURE_TRUNCATED;
        return 0;
    }
    return 1;
}

static int consume(Reader *r, unsigned long size)
{
    unsigned char buffer[256];
    while (size) {
        unsigned int n = size > sizeof(buffer) ? (unsigned int)sizeof(buffer) : (unsigned int)size;
        if (!take(r, buffer, n)) return 0;
        size -= n;
    }
    return 1;
}

static int section(Reader *r, const char *name, unsigned long size)
{
    r->report->section = name;
    return consume(r, size);
}

static int counted(Reader *r, const char *name, unsigned long min,
    unsigned long max, unsigned long width)
{
    unsigned char raw[4];
    unsigned long count;
    r->report->section = name;
    if (!take(r, raw, sizeof(raw))) return 0;
    count = le32(raw);
    if (count < min || count > max) {
        r->status = DMS_D1_STRUCTURE_COUNT;
        return 0;
    }
    /* Every caller bounds count before multiplication; widths are fixed. */
    return consume(r, count * width);
}

static void parse(Reader *r, unsigned int segments)
{
    unsigned char raw[8];
    unsigned long between;
    int extra;
    r->report->section = "header";
    if (!take(r, raw, sizeof(raw))) return;
    if (memcmp(raw, "DGSS", 4U) != 0 || le32(raw + 4U) != 7UL) {
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return;
    }
    if (!section(r, "description and thumbnail", BETWEEN_OFFSET - 8UL)) return;
    r->report->section = "between-level flag";
    if (!take(r, raw, 4U)) return;
    between = le32(raw);
    if (between > 1UL) {
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return;
    }
    r->report->between_levels = (int)between;
    if (!section(r, "mission, player and settings", PREFIX_END - BETWEEN_OFFSET - 4UL)) return;
    if (!between) {
        if (!counted(r, "objects", 1UL, 350UL, 264UL) ||
            !counted(r, "walls", 0UL, 175UL, 24UL) ||
            !counted(r, "doors", 0UL, 50UL, 16UL) ||
            !counted(r, "triggers", 0UL, 100UL, 54UL) ||
            !section(r, "segment sides", (unsigned long)segments * 36UL) ||
            !section(r, "reactor timer", 8UL) ||
            !counted(r, "robot centers", 0UL, 20UL, 16UL) ||
            !section(r, "reactor triggers", 42UL) ||
            !counted(r, "fuel centers", 0UL, 50UL, 40UL) ||
            !section(r, "reactor state", 20UL) ||
            !section(r, "AI state", AI_BYTES) ||
            !section(r, "automap", 900UL)) return;
    }
    if (!section(r, "v7 footer", 24UL)) return;
    r->report->section = "end of file";
    extra = fgetc(r->file);
    if (extra != EOF) r->status = DMS_D1_STRUCTURE_TRAILING;
    else if (ferror(r->file)) r->status = DMS_D1_STRUCTURE_IO;
}

DmsD1StructureStatus dms_check_d1_structure(const char *path,
    unsigned int segments, DmsD1StructureReport *report)
{
    Reader r;
    if (report == NULL) return DMS_D1_STRUCTURE_ARGUMENT;
    memset(report, 0, sizeof(*report));
    if (path == NULL || !*path || segments < 1U || segments > 900U)
        return DMS_D1_STRUCTURE_ARGUMENT;
    r.file = fopen(path, "rb");
    if (r.file == NULL) return DMS_D1_STRUCTURE_IO;
    r.report = report;
    r.status = DMS_D1_STRUCTURE_OK;
    parse(&r, segments);
    if (fclose(r.file) != 0 && r.status == DMS_D1_STRUCTURE_OK)
        r.status = DMS_D1_STRUCTURE_IO;
    return r.status;
}
