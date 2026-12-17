#include "dms_d1_vertices.h"
#include <string.h>

#define INVALID_PAGE 65535U

int dms_d1_vertices_init(DmsD1Vertices *v, FILE *file, long start,
    long end, unsigned int count)
{
    unsigned int i;
    if (!v) return 0;
    memset(v, 0, sizeof(*v));
    if (!file || start < 0L || end < start || count < 1U || count > 3600U ||
        (long)count * (long)DMS_D1_VERTEX_BYTES > end - start) return 0;
    v->file = file;
    v->start = start;
    v->count = count;
    for (i = 0U; i < DMS_D1_VERTEX_SLOTS; ++i)
        v->pages[i].number = INVALID_PAGE;
    return 1;
}

int dms_d1_vertices_read(DmsD1Vertices *v, unsigned int index,
    unsigned char out[DMS_D1_VERTEX_BYTES])
{
    DmsD1VertexPage *page;
    unsigned int number, first, count;
    long saved;
    int ok;
    if (!out) return 0;
    memset(out, 0, DMS_D1_VERTEX_BYTES);
    if (!v || !v->file || index >= v->count) return 0;
    number = index / DMS_D1_VERTEX_PAGE;
    page = &v->pages[number % DMS_D1_VERTEX_SLOTS];
    if (page->number != number) {
        page->number = INVALID_PAGE;
        first = number * DMS_D1_VERTEX_PAGE;
        count = v->count - first;
        if (count > DMS_D1_VERTEX_PAGE) count = DMS_D1_VERTEX_PAGE;
        saved = ftell(v->file);
        if (saved < 0L) return 0;
        ok = fseek(v->file, v->start + (long)first * DMS_D1_VERTEX_BYTES, SEEK_SET) == 0 &&
            fread(page->data, DMS_D1_VERTEX_BYTES, count, v->file) == count;
        if (fseek(v->file, saved, SEEK_SET) != 0 || !ok) return 0;
        page->number = number;
    }
    memcpy(out, page->data + (index % DMS_D1_VERTEX_PAGE) * DMS_D1_VERTEX_BYTES,
        DMS_D1_VERTEX_BYTES);
    return 1;
}
