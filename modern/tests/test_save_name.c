#include "../core/dms_save_name.h"

#include <stdio.h>
#include <string.h>

static int checks = 0;
static int failures = 0;

static void check(int good, const char *description)
{
    ++checks;
    if (!good) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", description);
    }
}

int main(void)
{
    char path[40];
    char tiny[8];
    char unchanged[40];

    check(strcmp(dms_source_save_extension("C:\\old\\PLAYER.SG4"),
                 "SG4") == 0, "original uppercase slot extension kept");
    check(strcmp(dms_source_save_extension("a/b/mygame.sga"),
                 "sga") == 0, "hexadecimal save slot kept");
    check(strcmp(dms_source_save_extension("a/b/data.SGF"),
                 "SGF") == 0, "final hexadecimal save slot kept");
    check(strcmp(dms_source_save_extension("a.b/file"), "sg0") == 0,
          "dots in directories are not extensions");
    check(strcmp(dms_source_save_extension("file.txt"), "sg0") == 0,
          "non-slot extension falls back to standard SG0");
    check(strcmp(dms_source_save_extension(NULL), "sg0") == 0,
          "null source falls back to SG0");

    check(dms_suggest_save_name(path, sizeof(path), "PLAYER.sg7"),
          "save suggestion generated");
    check(strcmp(path, "TEST.sg7") == 0,
          "save suggestion inherits exact source extension");
    check(!dms_suggest_save_name(tiny, 4U, "PLAYER.sg7"),
          "short output buffer rejected");

    strcpy(path, "NEW");
    check(dms_complete_save_name(path, sizeof(path), "PLAYER.SG4"),
          "missing extension supplied");
    check(strcmp(path, "NEW.SG4") == 0,
          "missing extension inherits original slot suffix");

    strcpy(path, "C:\\save.dir\\NEW");
    check(dms_complete_save_name(path, sizeof(path), "PLAYER.sg9"),
          "path with dots in directory accepted");
    check(strcmp(path, "C:\\save.dir\\NEW.sg9") == 0,
          "directory dots do not hide missing extension");

    strcpy(path, "other.sg2");
    strcpy(unchanged, path);
    check(dms_complete_save_name(path, sizeof(path), "PLAYER.sg9"),
          "explicit slot name accepted");
    check(strcmp(path, unchanged) == 0,
          "explicit slot not modified");

    strcpy(path, "custom.txt");
    check(dms_complete_save_name(path, sizeof(path), "PLAYER.sg9"),
          "explicit nonstandard extension permitted");
    check(strcmp(path, "custom.txt") == 0,
          "user-requested extension remains explicit");

    strcpy(path, "TEST");
    check(!dms_complete_save_name(path, 6U, "PLAYER.sg0"),
          "insufficient extension space rejected");
    check(strcmp(path, "TEST") == 0,
          "insufficient space does not write partial suffix");

    strcpy(path, "TEST.");
    check(dms_complete_save_name(path, sizeof(path), "PLAYER.sg1"),
          "trailing dot handled");
    check(strcmp(path, "TEST.sg1") == 0,
          "trailing dot filled without duplicate separator");

    check(!dms_complete_save_name(path, 0U, "PLAYER.sg0"),
          "zero-capacity output rejected");
    check(!dms_complete_save_name(NULL, 20U, "PLAYER.sg0"),
          "null output rejected");

    if (failures) {
        fprintf(stderr, "FAIL: %d of %d save-name checks\n",
                failures, checks);
        return 1;
    }
    printf("PASS: %d C89 save-name extension checks\n", checks);
    return 0;
}
