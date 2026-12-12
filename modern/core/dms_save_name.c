#include "dms_save_name.h"

#include <string.h>

static const char *base_name(const char *path)
{
    const char *name;
    const char *cursor;

    name = path;
    for (cursor = path; *cursor != '\0'; ++cursor) {
        if (*cursor == '\\' || *cursor == '/') {
            name = cursor + 1;
        }
    }
    return name;
}

static int is_hex_digit(char c)
{
    return (c >= '0' && c <= '9') ||
           (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}

const char *dms_source_save_extension(const char *source_path)
{
    const char *dot;
    const char *name;

    if (source_path == NULL || source_path[0] == '\0') {
        return "sg0";
    }
    name = base_name(source_path);
    dot = strrchr(name, '.');

    if (dot != NULL && (dot[1] == 's' || dot[1] == 'S') &&
        (dot[2] == 'g' || dot[2] == 'G') &&
        is_hex_digit(dot[3]) && dot[4] == '\0') {
        return dot + 1;
    }
    /* The DGSS signature identifies the data, not the filename.
       A non-slot source path gets a valid single-player default. */
    return "sg0";
}

int dms_suggest_save_name(char *output, unsigned int capacity,
                          const char *source_path)
{
    const char *extension;
    unsigned int required;

    if (output == NULL || capacity == 0U) {
        return 0;
    }
    extension = dms_source_save_extension(source_path);
    required = 5U + (unsigned int)strlen(extension) + 1U;
    if (required > capacity) {
        output[0] = '\0';
        return 0;
    }
    strcpy(output, "TEST.");
    strcat(output, extension);
    return 1;
}

int dms_complete_save_name(char *destination, unsigned int capacity,
                           const char *source_path)
{
    const char *extension;
    const char *name;
    const char *dot;
    unsigned int length;
    unsigned int ext_length;

    if (destination == NULL || capacity == 0U) {
        return 0;
    }
    length = (unsigned int)strlen(destination);
    if (length == 0U || length >= capacity) {
        return 0;
    }
    name = base_name(destination);
    if (name[0] == '\0') {
        return 0;
    }
    dot = strrchr(name, '.');
    if (dot != NULL && dot[1] != '\0') {
        /* Explicit user-selected extensions are kept as typed. */
        return 1;
    }

    /* Treat trailing dot as absent extension, but do not erase it:
       Windows removes trailing dots in the common Save dialog. */
    extension = dms_source_save_extension(source_path);
    ext_length = (unsigned int)strlen(extension);
    if (length + (dot == NULL ? 1U : 0U) + ext_length + 1U >
        capacity) {
        return 0;
    }
    if (dot == NULL) {
        strcat(destination, ".");
    }
    strcat(destination, extension);
    return 1;
}
