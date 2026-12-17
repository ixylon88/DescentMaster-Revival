#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <errno.h>
#include <string.h>
#include "dms_recovery_binding_win32.h"
#include "dms_read_scope_stage_internal.h"
#include "dms_fingerprint_win32.h"

static int local_directory(const char *input, char path[MAX_PATH])
{
    DWORD n;
    if (!input || !*input) return 0;
    n = GetFullPathNameA(input, MAX_PATH, path, NULL);
    if (n < 3 || n >= MAX_PATH ||
        !((path[0] >= 'A' && path[0] <= 'Z') ||
          (path[0] >= 'a' && path[0] <= 'z')) ||
        path[1] != ':' || path[2] != '\\' || strchr(path + 2, ':')) return 0;
    while (n > 3 && (path[n-1] == '\\' || path[n-1] == '/')) path[--n] = '\0';
    return 1;
}

static int join(char path[MAX_PATH], const char *directory, const char *leaf)
{
    size_t a = strlen(directory), b = strlen(leaf);
    if (!a || a + b + 2U > MAX_PATH) return 0;
    memcpy(path, directory, a);
    if (directory[a-1] != '\\') path[a++] = '\\';
    memcpy(path + a, leaf, b + 1U);
    return 1;
}

static HANDLE pin_directory(const char *path)
{
    return CreateFileA(path, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
}

static int directory_id(HANDLE h, DmsReceiptId *id)
{
    BY_HANDLE_FILE_INFORMATION info;
    if (h == INVALID_HANDLE_VALUE || GetFileType(h) != FILE_TYPE_DISK ||
        !GetFileInformationByHandle(h, &info) ||
        !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
        (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
        !(info.nFileIndexHigh || info.nFileIndexLow)) return 0;
    id->volume = info.dwVolumeSerialNumber;
    id->high = info.nFileIndexHigh;
    id->low = info.nFileIndexLow;
    return 1;
}

/* Check the selected directory leaf against the actual held handle.
   This is observed path binding, not a guarantee for all ancestors. */
static int directory_matches(HANDLE held, const char *path, DmsReceiptId *id)
{
    HANDLE named;
    DmsReceiptId actual;
    int ok;
    if (!directory_id(held, id)) return 0;
    named = pin_directory(path);
    if (named == INVALID_HANDLE_VALUE) return 0;
    ok = directory_id(named, &actual) && dms_receipt_id_equal(id, &actual);
    return CloseHandle(named) && ok;
}

static void read_receipt(DmsReadAccess *access, const char *path, DmsRecoveryProbe *p)
{
    FILE *f = DMS_READ_OPEN(access, path);
    DmsReceiptObject info;
    unsigned char bytes[DMS_RECEIPT_SIZE + 1];
    size_t n, expected;
    if (!f) {
        p->receipt_lookup = errno == ENOENT ? DMS_LOOKUP_ABSENT : DMS_LOOKUP_UNKNOWN;
        return;
    }
    if (dms_win32_stream_info(f, &info)) {
        expected = info.size_high || info.size_low > DMS_RECEIPT_SIZE ?
            DMS_RECEIPT_SIZE + 1U : (size_t)info.size_low;
        n = fread(bytes, 1U, sizeof(bytes), f);
        if (n == expected && !ferror(f)) {
            p->receipt_id = info.id;
            p->receipt_size = n;
            if (n == DMS_RECEIPT_SIZE) memcpy(p->receipt_wire, bytes, n);
            p->receipt_lookup = DMS_LOOKUP_OBJECT;
        }
    }
    if (DMS_READ_CLOSE(access, f) != 0) p->receipt_lookup = DMS_LOOKUP_UNKNOWN;
}

static void observe_candidate(DmsReadAccess *access, const char *path,
                              DmsRecoveryCandidate *candidate)
{
    FILE *f = DMS_READ_OPEN(access, path);
    if (!f) {
        candidate->lookup = errno == ENOENT ? DMS_LOOKUP_ABSENT : DMS_LOOKUP_UNKNOWN;
        return;
    }
    if (dms_win32_fingerprint(f, &candidate->object))
        candidate->lookup = DMS_LOOKUP_OBJECT;
    if (DMS_READ_CLOSE(access, f) != 0) candidate->lookup = DMS_LOOKUP_UNKNOWN;
}

/* Read fresh bytes from held streams. Cached missing leaves are checked
   against the namespace separately by the scope checkpoint. */
static void capture(DmsReadAccess *access, HANDLE held, const char *directory,
                     const char *receipt_path, DmsRecoveryProbe *p,
                     char names[3][MAX_PATH], const DmsRecoveryProbe *expected)
{
    DmsActivationReceipt receipt;
    DmsReceiptId after;
    int i;
    memset(p, 0, sizeof(*p));
    if (!directory_matches(held, directory, &p->directory)) return;
    p->directory_verified = 1;
    read_receipt(access, receipt_path, p);
    /* On reobservation, never consult newly decoded names from a changed
       receipt. The previously acquired set is the only admissible set. */
    if (expected && (p->receipt_lookup != DMS_LOOKUP_OBJECT ||
        p->receipt_size != DMS_RECEIPT_SIZE ||
        !dms_receipt_id_equal(&p->receipt_id, &expected->receipt_id) ||
        !dms_receipt_id_equal(&p->directory, &expected->directory) ||
        memcmp(p->receipt_wire, expected->receipt_wire, DMS_RECEIPT_SIZE))) return;
    /* Never consult a leaf from an invalid/unbound receipt. */
    if (dms_recovery_review(p).discovery == DMS_DISC_OBSERVED &&
        dms_receipt_decode(p->receipt_wire, p->receipt_size, &receipt)) {
        for (i = 0; i < 3; ++i) {
            if (join(names[i], directory, receipt.leaf[i]))
                observe_candidate(access, names[i], &p->name[i]);
        }
    }
    if (!directory_matches(held, directory, &after) ||
        !dms_receipt_id_equal(&p->directory, &after)) p->directory_verified = 0;
}

/* No new path acquisitions: both names must already be bound by the
   receipt, and their integrated candidate checks must have passed. */
static void check_edit(DmsReadAccess *access, const char *original,
    const char *staged, const DmsD1EditIntent *intent, DmsBoundRecoveryReport *out)
{
    FILE *a = DMS_READ_OPEN(access, original);
    FILE *b = a ? DMS_READ_OPEN(access, staged) : NULL;

    out->edit_status = DMS_D1_INTEGRITY_IO;
    if (a && b) {
        out->edit_checked = 1;
        out->edit_status = dms_d1_verify_edit_output(a, b, intent);
    }
    if (b && DMS_READ_CLOSE(access, b) != 0) out->edit_status = DMS_D1_INTEGRITY_IO;
    if (a && DMS_READ_CLOSE(access, a) != 0) out->edit_status = DMS_D1_INTEGRITY_IO;
}

static DmsBoundRecoveryStatus bound_recovery(const char *save_dir,
    const char *game_dir, int require_edit, const DmsD1EditIntent *intent,
    DmsBoundRecoveryReport *out)
{
    char saves[MAX_PATH], game[MAX_PATH], receipt[MAX_PATH], names[3][MAX_PATH];
    DmsReadScope *scope = NULL;
    DmsReadAccess *access;
    HANDLE save_handle = INVALID_HANDLE_VALUE, game_handle = INVALID_HANDLE_VALUE;
    DmsReceiptId save_id, game_id, after;
    DmsRecoveryProbe initial, final;
    DmsRecoveryReview review;
    DmsD1PairOperation operation;
    if (!out) return DMS_BOUND_ARGUMENT;
    memset(out, 0, sizeof(*out));
    out->edit_required = require_edit;
    if (require_edit && !intent) {
        out->edit_status = DMS_D1_INTEGRITY_ARGUMENT;
        return out->status;
    }
    if (!local_directory(save_dir, saves) || !local_directory(game_dir, game) ||
        !join(receipt, saves, DMS_RECOVERY_RECEIPT_LEAF)) return out->status;
    out->status = DMS_BOUND_SCOPE_HELD;
    save_handle = pin_directory(saves);
    game_handle = pin_directory(game);
    if (!directory_matches(save_handle, saves, &save_id) ||
        !directory_matches(game_handle, game, &game_id)) goto done;

    scope = dms_read_scope_create_recovery();
    if (!scope) goto done;
    access = dms_read_scope_access(scope);
    capture(access, save_handle, saves, receipt, &initial, names, NULL);
    review = dms_recovery_review(&initial);
    out->discovery = review.discovery;
    out->state = review.state;
    if (review.discovery != DMS_DISC_OBSERVED) {
        out->status = DMS_BOUND_DISCOVERY_HELD;
        goto done;
    }
    if (!dms_recovery_select_pair(&initial, &out->selection)) {
        out->status = DMS_BOUND_NAMESPACE_HELD;
        goto done;
    }
    /* The selected name entries are held in the same scope. A cache
       borrow rewinds that exact FILE, with no second data acquisition. */
    if (dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED) goto done;
    operation = out->selection.operation == 1U ? DMS_D1_PAIR_SAVE : DMS_D1_PAIR_RESTORE;
    out->pair_status = dms_d1_validate_installation_pair_access(
        names[out->selection.original], names[out->selection.staged], game,
        operation, &out->pair, access);

    /* A supplied Save intent is independent of the receipt and of both
       byte arrays. Do not infer a Restore proof from a Save comparison. */
    if (require_edit && out->pair_status == DMS_D1_PAIR_INCOMPLETE) {
        if (operation == DMS_D1_PAIR_SAVE)
            check_edit(access, names[out->selection.original],
                names[out->selection.staged], intent, out);
        else out->edit_status = DMS_D1_INTEGRITY_ARGUMENT;
    }

    /* Re-read receipt and re-hash actual held files, not the original
       snapshot. These observations are NOT a second UI confirmation. */
    capture(access, save_handle, saves, receipt, &final, names, &initial);
    if (!dms_recovery_same_evidence(&initial, &final)) {
        out->status = DMS_BOUND_EVIDENCE_HELD;
        goto done;
    }
    out->evidence_matched = 1;
    if (out->pair_status != DMS_D1_PAIR_INCOMPLETE)
        out->status = DMS_BOUND_PAIR_HELD;
    else if (require_edit && (!out->edit_checked ||
        out->edit_status != DMS_D1_INTEGRITY_OK))
        out->status = DMS_BOUND_EDIT_HELD;
    else out->status = DMS_BOUND_INCOMPLETE;
done:
    if (scope) {
        if (!directory_matches(save_handle, saves, &after) ||
            !dms_receipt_id_equal(&save_id, &after) ||
            !directory_matches(game_handle, game, &after) ||
            !dms_receipt_id_equal(&game_id, &after) ||
            dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED)
            out->status = DMS_BOUND_SCOPE_HELD;
        if (dms_read_scope_finish(scope, &out->scope) != DMS_SCOPE_STABLE_OBSERVED)
            out->status = DMS_BOUND_SCOPE_HELD;
    }
    if (save_handle != INVALID_HANDLE_VALUE && !CloseHandle(save_handle))
        out->status = DMS_BOUND_SCOPE_HELD;
    if (game_handle != INVALID_HANDLE_VALUE && !CloseHandle(game_handle))
        out->status = DMS_BOUND_SCOPE_HELD;
    if (out->status == DMS_BOUND_SCOPE_HELD) out->evidence_matched = 0;
    return out->status;
}

DmsBoundRecoveryStatus dms_d1_bound_recovery(const char *save_dir,
    const char *game_dir, DmsBoundRecoveryReport *out)
{
    return bound_recovery(save_dir, game_dir, 0, NULL, out);
}

DmsBoundRecoveryStatus dms_d1_bound_save_recovery(const char *save_dir,
    const char *game_dir, const DmsD1EditIntent *intent, DmsBoundRecoveryReport *out)
{
    DmsD1EditIntent requested;
    if (!intent) return bound_recovery(save_dir, game_dir, 1, NULL, out);
    requested = *intent;
    return bound_recovery(save_dir, game_dir, 1, &requested, out);
}
