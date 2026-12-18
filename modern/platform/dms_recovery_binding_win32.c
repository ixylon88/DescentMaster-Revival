#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <errno.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include "dms_recovery_binding_win32.h"
#include "dms_activation_prepare_win32.h"
#include "dms_read_scope_stage_internal.h"
#include "dms_fingerprint_win32.h"
#include "dms_rename_win32.h"
#include "dms_activation_test_checkpoint.h"
#include "dms_directory_chain_win32.h"

static int local_path(const char *input, char path[MAX_PATH], int strict)
{
    DWORD n;
    DmsDirectoryPrefixes plan;
    if (!input || !*input) return 0;
    /* V3 must inspect the original components. Normalizing ".." or
       another ambiguous spelling before the chain check loses evidence. */
    if (strict) {
        if (!dms_directory_prefixes(input, &plan)) return 0;
        memcpy(path, input, plan.end[plan.count-1U]+1U);
        return 1;
    }
    n = GetFullPathNameA(input, MAX_PATH, path, NULL);
    if (n < 3 || n >= MAX_PATH ||
        !((path[0] >= 'A' && path[0] <= 'Z') ||
          (path[0] >= 'a' && path[0] <= 'z')) ||
        path[1] != ':' || path[2] != '\\' || strchr(path + 2, ':')) return 0;
    return 1;
}

static int local_directory(const char *input, char path[MAX_PATH], int strict)
{
    size_t n;
    if (!local_path(input, path, strict)) return 0;
    n = strlen(path);
    while (n > 3U && (path[n-1] == '\\' || path[n-1] == '/')) path[--n] = '\0';
    return 1;
}

/* The source is an explicitly selected local file, not a receipt-derived
   leaf. Pin its parent separately, including when it lies outside saves. */
static int local_source(const char *input, char path[MAX_PATH], char parent[MAX_PATH], int strict)
{
    char *leaf;
    size_t n, len;
    if (!local_path(input, path, strict)) return 0;
    leaf = strrchr(path, '\\');
    if (!leaf || !leaf[1]) return 0;
    len = strlen(leaf + 1);
    if (leaf[len] == '.' || leaf[len] == ' ') return 0;
    n = (size_t)(leaf - path);
    if (n == 2U) ++n; /* root directory includes the backslash */
    memcpy(parent, path, n);
    parent[n] = '\0';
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

/* V1/V2 retain their original leaf-only observation. V3 exclusively
   owns the complete root-first chain instead, with no duplicate leaf
   handle and no fallback if a prefix cannot be held. */
typedef struct HeldDirectory {
    HANDLE leaf;
    DmsDirectoryChain *chain;
} HeldDirectory;

static int acquire_directory(HeldDirectory *held, const char *path, int v3)
{
    DmsDirectoryChainReport report;
    if (v3) {
        held->chain = dms_directory_chain_open(path, &report);
        return held->chain != NULL;
    }
    held->leaf = pin_directory(path);
    return held->leaf != INVALID_HANDLE_VALUE;
}

static int release_directory(HeldDirectory *held)
{
    if (held->chain) return dms_directory_chain_close(held->chain);
    return held->leaf == INVALID_HANDLE_VALUE || CloseHandle(held->leaf);
}

static int directory_matches(const HeldDirectory *held, const char *path, DmsReceiptId *id)
{
    HANDLE named;
    DmsReceiptId actual;
    int ok;
    if (held->chain) return dms_directory_chain_observe(held->chain, path, id);
    if (!directory_id(held->leaf, id)) return 0;
    named = pin_directory(path);
    if (named == INVALID_HANDLE_VALUE) return 0;
    ok = directory_id(named, &actual) && dms_receipt_id_equal(id, &actual);
    return CloseHandle(named) && ok;
}

static int unchanged_directory(const HeldDirectory *h, const char *path, const DmsReceiptId *id)
{
    DmsReceiptId after;
    return directory_matches(h, path, &after) && dms_receipt_id_equal(id, &after);
}

static void read_receipt(DmsReadAccess *access, const char *path, DmsRecoveryProbe *p,
    size_t wire_size)
{
    FILE *f = DMS_READ_OPEN(access, path);
    DmsReceiptObject info;
    unsigned char bytes[DMS_RECEIPT_V3_SIZE + 1];
    size_t n, expected;
    if (!f) {
        p->receipt_lookup = errno == ENOENT ? DMS_LOOKUP_ABSENT : DMS_LOOKUP_UNKNOWN;
        return;
    }
    if (dms_win32_stream_info(f, &info)) {
        expected = info.size_high || info.size_low > wire_size ?
            wire_size + 1U : (size_t)info.size_low;
        n = fread(bytes, 1U, wire_size + 1U, f);
        if (n == expected && !ferror(f)) {
            p->receipt_id = info.id;
            p->receipt_size = n;
            if (n == wire_size) memcpy(p->receipt_wire, bytes, n);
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
static void capture(DmsReadAccess *access, const HeldDirectory *held, const char *directory,
                     const char *receipt_path, DmsRecoveryProbe *p,
                     char names[3][MAX_PATH], const DmsRecoveryProbe *expected, int schema)
{
    DmsActivationReceipt receipt;
    DmsActivationReceiptV2 stored;
    DmsActivationReceiptV3 stored3;
    DmsRecoveryReview review;
    size_t wire_size = schema == 3 ? DMS_RECEIPT_V3_SIZE :
        schema == 2 ? DMS_RECEIPT_V2_SIZE : DMS_RECEIPT_SIZE;
    DmsReceiptId after;
    int i;
    memset(p, 0, sizeof(*p));
    memset(&stored, 0, sizeof(stored));
    memset(&stored3, 0, sizeof(stored3));
    if (!directory_matches(held, directory, &p->directory)) return;
    p->directory_verified = 1;
    read_receipt(access, receipt_path, p, wire_size);
    /* On reobservation, never consult newly decoded names from a changed
       receipt. The previously acquired set is the only admissible set. */
    if (expected && (p->receipt_lookup != DMS_LOOKUP_OBJECT ||
        p->receipt_size != wire_size || expected->receipt_size != wire_size ||
        !dms_receipt_id_equal(&p->receipt_id, &expected->receipt_id) ||
        !dms_receipt_id_equal(&p->directory, &expected->directory) ||
        memcmp(p->receipt_wire, expected->receipt_wire, wire_size))) return;
    /* Never consult a leaf from an invalid/unbound receipt. */
    review = schema == 3 ? dms_recovery_review_v3(p, &stored3) :
        schema == 2 ? dms_recovery_review_v2(p, &stored) : dms_recovery_review(p);
    if (review.discovery == DMS_DISC_OBSERVED) {
        if (schema == 3) receipt = stored3.activation.pair;
        else if (schema == 2) receipt = stored.pair;
        else if (!dms_receipt_decode(p->receipt_wire, p->receipt_size, &receipt)) return;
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
static DmsD1IntegrityStatus compare_held(DmsReadAccess *access,
    const char *source, const char *staged, const DmsD1EditIntent *intent,
    int *checked)
{
    FILE *a = DMS_READ_OPEN(access, source);
    FILE *b = a ? DMS_READ_OPEN(access, staged) : NULL;
    DmsD1IntegrityStatus status = DMS_D1_INTEGRITY_IO;
    *checked = 0;
    if (a && b) {
        *checked = 1;
        status = intent ? dms_d1_verify_edit_output(a, b, intent) :
            dms_d1_verify_restore_copy(a, b);
    }
    if (b && DMS_READ_CLOSE(access, b) != 0) status = DMS_D1_INTEGRITY_IO;
    if (a && DMS_READ_CLOSE(access, a) != 0) status = DMS_D1_INTEGRITY_IO;
    return status;
}

static void check_edit(DmsReadAccess *access, const char *original,
    const char *staged, const DmsD1EditIntent *intent, DmsBoundRecoveryReport *out)
{
    out->edit_status = compare_held(access, original, staged, intent, &out->edit_checked);
}

static void check_restore(DmsReadAccess *access, const char *source,
    const char *staged, DmsBoundRecoveryReport *out)
{
    out->restore_status = compare_held(access, source, staged, NULL, &out->restore_checked);
}

static int distinct_source(const DmsRecoveryProbe *p, const DmsReceiptObject *source)
{
    int i;
    if (dms_receipt_id_equal(&p->receipt_id, &source->id)) return 0;
    for (i = 0; i < 3; ++i)
        if (p->name[i].lookup == DMS_LOOKUP_OBJECT &&
            dms_receipt_id_equal(&p->name[i].object.id, &source->id)) return 0;
    return 1;
}

typedef struct BoundEvidence {
    DmsRecoveryProbe probe;
    DmsReceiptId game_directory;
    DmsRecoveryScopeEvidence scope;
    /* One digest per exact scope entry. Receipt, O/S, Restore source
       and absent paths are already bound separately and remain zero. */
    unsigned char resource_digest[DMS_RECOVERY_SCOPE_MAX][DMS_RECEIPT_DIGEST];
    unsigned int resources_hashed;
} BoundEvidence;

struct DmsBoundV2Offer {
    BoundEvidence evidence;
};

struct DmsBoundV3Offer {
    BoundEvidence evidence;
};

typedef struct BoundArchiveEvidence {
    BoundEvidence evidence;
    DmsArchiveProbe archive;
} BoundArchiveEvidence;

struct DmsBoundV2ArchiveOffer {
    BoundArchiveEvidence data;
};

struct DmsBoundV3ArchiveOffer {
    BoundArchiveEvidence data;
};

/* Only ERROR_FILE_NOT_FOUND in the already pinned directory is a miss.
   Any existing object (even a directory or reparse point) is occupied.
   This is read-only evidence, not a reservation of the leaf. */
static DmsRecoveryLookup namespace_lookup(const char *path)
{
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES)
        return DMS_LOOKUP_OBJECT;
    return GetLastError() == ERROR_FILE_NOT_FOUND ?
        DMS_LOOKUP_ABSENT : DMS_LOOKUP_UNKNOWN;
}

/* Complete the opaque offer evidence using the exact already held
   dependency set, not a directory scan or another native open.
   Receipt bytes, O/S fingerprints and Restore source fingerprints
   already have their own comparisons; never hash them redundantly. */
static int capture_scope_evidence(DmsReadScope *scope, DmsReadAccess *access,
    BoundEvidence *out, const char *receipt, char names[3][MAX_PATH],
    const char *source, int persistent_manifest)
{
    unsigned int i;
    DmsRecoveryCandidate observed;
    const DmsRecoveryScopeEntry *entry;
    out->resources_hashed = 0U;
    memset(out->resource_digest, 0, sizeof(out->resource_digest));
    if (!dms_read_scope_recovery_evidence(scope, &out->scope)) return 0;
    /* V3 already matched every full resource fingerprint against
       the exact persistent wire in this held scope. Do not hash twice.
       Retain the same volatile path and metadata checks as V2. */
    if (persistent_manifest)
        return dms_read_scope_check(scope) == DMS_SCOPE_STABLE_OBSERVED;
    for (i = 0U; i < out->scope.count; ++i) {
        entry = &out->scope.entry[i];
        if (!entry->present || !strcmp(entry->path, receipt) ||
            !strcmp(entry->path, names[0]) || !strcmp(entry->path, names[1]) ||
            !strcmp(entry->path, names[2]) ||
            (source && !strcmp(entry->path, source))) continue;
        memset(&observed, 0, sizeof(observed));
        observe_candidate(access, entry->path, &observed);
        if (observed.lookup != DMS_LOOKUP_OBJECT) return 0;
        memcpy(out->resource_digest[i], observed.object.sha256, DMS_RECEIPT_DIGEST);
        ++out->resources_hashed;
    }
    /* A successfully validated installation has at least PIG and
       level data. Recheck all bindings after the potentially long read. */
    return out->resources_hashed >= 2U &&
        dms_read_scope_check(scope) == DMS_SCOPE_STABLE_OBSERVED;
}

/* Conservatively separate roles before any resource resolution. An
   excluded save/source path in the game directory must not have a
   resource extension, even if currently unconsulted. This also covers
   a cached missing backup reused as a missing loose level probe. */
static int resource_extension(const char *leaf)
{
    const char *ext = strrchr(leaf, '.');
    return ext && (!_stricmp(ext, ".MSN") || !_stricmp(ext, ".RDL") ||
                   !_stricmp(ext, ".HOG") || !_stricmp(ext, ".PIG"));
}

static int resource_roles_distinct(const DmsActivationReceiptV2 *r,
    const DmsReceiptId *game_id, const char *source)
{
    unsigned int i;
    if (dms_receipt_id_equal(&r->pair.directory, game_id))
        for (i = 0U; i < 3U; ++i)
            if (resource_extension(r->pair.leaf[i])) return 0;
    if (source && dms_receipt_id_equal(&r->intent.restore.parent, game_id) &&
        resource_extension(strrchr(source, '\\') + 1)) return 0;
    return 1;
}

/* Derive only from the currently held set (including absence). Extract
   one direct game-directory leaf and uppercase its ASCII spelling.
   Reconstruct the exact cache key, rather than accepting a prefix. */
static int resource_leaf(const char *game, const char *path,
    char key[DMS_RECEIPT_RESOURCE_LEAF])
{
    const char *leaf = strrchr(path, '\\');
    char expected[MAX_PATH];
    size_t i, n;
    if (!leaf || !*++leaf || !join(expected, game, leaf) ||
        strcmp(expected, path)) return 0;
    n = strlen(leaf);
    if (n >= DMS_RECEIPT_RESOURCE_LEAF) return 0;
    memset(key, 0, DMS_RECEIPT_RESOURCE_LEAF);
    for (i = 0U; i < n; ++i) {
        unsigned char c = (unsigned char)leaf[i];
        key[i] = (char)(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
    }
    return 1; /* the V3 codec validates the full canonical alphabet */
}

/* Shared V3 manifest acquisition. Preparation has a sealed Stage and
   no cached receipt; recovery has the receipt and any of three verified
   namespace layouts. Only exact known role keys may be excluded. */
static int capture_resources(DmsReadScope *scope, DmsReadAccess *access,
    const char *game, char names[3][MAX_PATH], const char *source,
    const char *receipt, const DmsRecoveryProbe *probe, DmsActivationReceiptV3 *out,
    DmsRecoveryState activation_state, const char *moved_to, int into_cached_missing)
{
    DmsRecoveryScopeEvidence evidence, after;
    unsigned int i, j, count = 0U, excluded = 0U, required;
    if ((probe == NULL) != (receipt == NULL)) return 0;
    if (moved_to) {
        if (!probe || activation_state != DMS_REC_UNVERIFIED ||
            !dms_read_scope_recovery_move_evidence(scope, moved_to, into_cached_missing, &evidence))
            return 0;
    } else if (activation_state != DMS_REC_UNVERIFIED) {
        if (probe || !dms_read_scope_activation_evidence(scope, activation_state, &evidence))
            return 0;
    } else if (probe ? !dms_read_scope_recovery_evidence(scope, &evidence) :
                       !dms_read_scope_preparation_evidence(scope, &evidence)) return 0;
    out->resource_count = 0U;
    memset(out->resource, 0, sizeof(out->resource));
    required = 7U | (source ? 8U : 0U) | (receipt ? 16U : 0U);
    for (i = 0U; i < evidence.count; ++i) {
        const DmsRecoveryScopeEntry *e = &evidence.entry[i];
        DmsReceiptResource entry;
        DmsRecoveryCandidate observed;
        for (j = 0U; j < 3U; ++j)
            if (!strcmp(e->path, names[j])) break;
        if (j < 3U) {
            int present = probe ? probe->name[j].lookup == DMS_LOOKUP_OBJECT : j != 1U;
            if (e->present != present ||
                (probe && probe->name[j].lookup == DMS_LOOKUP_UNKNOWN)) return 0;
            excluded |= 1U << j;
            continue;
        }
        if (source && !strcmp(e->path, source)) {
            if (!e->present) return 0;
            excluded |= 8U;
            continue;
        }
        if (receipt && !strcmp(e->path, receipt)) {
            if (!e->present) return 0;
            excluded |= 16U;
            continue;
        }
        memset(&entry, 0, sizeof(entry));
        if (count == DMS_RECEIPT_RESOURCE_MAX ||
            !resource_leaf(game, e->path, entry.leaf)) return 0;
        if (e->present) {
            memset(&observed, 0, sizeof(observed));
            observe_candidate(access, e->path, &observed);
            if (observed.lookup != DMS_LOOKUP_OBJECT ||
                observed.object.id.volume != e->metadata[0] ||
                observed.object.id.high != e->metadata[1] ||
                observed.object.id.low != e->metadata[2] ||
                observed.object.size_high != e->metadata[3] ||
                observed.object.size_low != e->metadata[4]) return 0;
            entry.present = 1U;
            entry.object = observed.object;
        }
        /* Insertion into the bounded sorted set; a second exact cache
           key that normalizes to the same name is a hold, not dedup. */
        j = count;
        while (j && strcmp(out->resource[j-1U].leaf, entry.leaf) > 0) {
            out->resource[j] = out->resource[j-1U];
            --j;
        }
        if (j && !strcmp(out->resource[j-1U].leaf, entry.leaf)) return 0;
        out->resource[j] = entry;
        ++count;
    }
    if (excluded != required) return 0;
    out->resource_count = count;
    if (moved_to)
        return dms_read_scope_recovery_move_evidence(scope, moved_to, into_cached_missing, &after) &&
            dms_read_scope_same_recovery_evidence(&evidence, &after);
    if (activation_state != DMS_REC_UNVERIFIED)
        return dms_read_scope_activation_evidence(scope, activation_state, &after) &&
            dms_read_scope_same_recovery_evidence(&evidence, &after);
    return dms_read_scope_check(scope) == DMS_SCOPE_STABLE_OBSERVED;
}

/* The original pair and intent were checked independently on held
   streams. Re-encode with ONLY the fresh observed game directory and
   manifest; exact wire equality binds presence, count, name, ID, size
   and complete bytes, not just the selected archive or parsed fields. */
static int match_persistent_resources(DmsReadScope *scope, DmsReadAccess *access,
    const char *game, const DmsReceiptId *game_id, char names[3][MAX_PATH],
    const char *source, const char *receipt, const DmsRecoveryProbe *probe,
    const DmsActivationReceiptV3 *stored, unsigned int *count,
    const char *moved_to, int into_cached_missing)
{
    DmsActivationReceiptV3 actual;
    unsigned char wire[DMS_RECEIPT_V3_SIZE];
    memset(&actual, 0, sizeof(actual));
    actual.activation = stored->activation;
    actual.game_directory = *game_id;
    if (!capture_resources(scope, access, game, names, source, receipt, probe, &actual,
        DMS_REC_UNVERIFIED, moved_to, into_cached_missing))
        return 0;
    *count = actual.resource_count;
    return dms_receipt_v3_encode(&actual, wire, sizeof(wire)) &&
        probe->receipt_size == sizeof(wire) &&
        !memcmp(wire, probe->receipt_wire, sizeof(wire));
}

static int same_scope_metadata(const BoundEvidence *a, const BoundEvidence *b)
{
    return dms_receipt_id_equal(&a->game_directory, &b->game_directory) &&
        dms_read_scope_same_recovery_evidence(&a->scope, &b->scope);
}

static int same_scope_evidence(const BoundEvidence *a, const BoundEvidence *b)
{
    return same_scope_metadata(a, b) &&
        a->resources_hashed >= 2U && a->resources_hashed == b->resources_hashed &&
        !memcmp(a->resource_digest, b->resource_digest, sizeof(a->resource_digest));
}

static int same_gap_evidence(const BoundEvidence *a, const BoundEvidence *b, int v3)
{
    return v3 ?
        dms_recovery_same_evidence_v3(&a->probe, &b->probe) && same_scope_metadata(a, b) :
        dms_recovery_same_evidence_v2(&a->probe, &b->probe) && same_scope_evidence(a, b);
}

static int same_archive_evidence(const BoundEvidence *shown, const BoundEvidence *fresh,
    const DmsArchiveProbe *before, const DmsArchiveProbe *after, DmsArchiveChoice choice, int v3)
{
    return (v3 ? dms_recovery_archive_confirm_v3(before, after, choice) :
        dms_recovery_archive_confirm_v2(before, after, choice)) == DMS_CONFIRM_MATCHED &&
        (v3 ? same_scope_metadata(shown, fresh) : same_scope_evidence(shown, fresh));
}

typedef struct MoveExecution {
    const DmsArchiveProbe *archive_shown;
    DmsArchiveChoice archive_choice;
    DmsBoundMoveReport *report;
} MoveExecution;

static DmsArchiveOffer archive_kind(const DmsArchiveProbe *probe, int v3)
{
    return v3 ? dms_recovery_archive_offer_v3(probe) :
        dms_recovery_archive_offer_v2(probe);
}

static int choice_matches_archive(const DmsArchiveProbe *offer, DmsArchiveChoice choice, int v3)
{
    DmsArchiveOffer kind = archive_kind(offer, v3);
    return (choice == DMS_ARCHIVE_ACCEPT_ORIGINAL && kind == DMS_ARCHIVE_KEEP_ORIGINAL) ||
        (choice == DMS_ARCHIVE_ACCEPT_STAGE && kind == DMS_ARCHIVE_KEEP_STAGE);
}

typedef enum RecoveryMode {
    RECOVERY_PAIR, RECOVERY_SAVE, RECOVERY_RESTORE, RECOVERY_V2, RECOVERY_V3
} RecoveryMode;

static DmsBoundRecoveryStatus bound_recovery(const char *save_dir,
    const char *game_dir, RecoveryMode mode, const DmsD1EditIntent *intent,
    const char *backup_source, DmsBoundRecoveryReport *out,
    BoundEvidence *snapshot, const BoundEvidence *shown, DmsArchiveProbe *archive,
    MoveExecution *execution)
{
    char saves[MAX_PATH], game[MAX_PATH], receipt[MAX_PATH], names[3][MAX_PATH];
    char source[MAX_PATH], source_dir[MAX_PATH];
    char archive_leaf[DMS_ARCHIVE_LEAF_SIZE], archive_path[MAX_PATH] = {0};
    char backup_path[MAX_PATH] = {0}, slot_path[MAX_PATH] = {0};
    const char *move_from = NULL, *move_to = NULL;
    DmsReadScope *scope = NULL;
    DmsReadAccess *access = NULL;
    HeldDirectory save_dir_hold = {INVALID_HANDLE_VALUE, NULL};
    HeldDirectory game_dir_hold = {INVALID_HANDLE_VALUE, NULL};
    HeldDirectory source_dir_hold = {INVALID_HANDLE_VALUE, NULL};
    HeldDirectory *save_handle = &save_dir_hold, *game_handle = &game_dir_hold;
    HeldDirectory *source_handle = &source_dir_hold;
    DmsReceiptId save_id, game_id, source_id;
    DmsArchiveAfter archived;
    FILE *operand = NULL;
    DWORD move_error = ERROR_SUCCESS;
    DmsRecoveryCandidate source_before, source_after;
    int source_bound = 0, v3 = mode == RECOVERY_V3;
    int persisted = mode == RECOVERY_V2 || v3;
    int schema = v3 ? 3 : persisted ? 2 : 1;
    DmsRecoveryProbe initial, final, post_move;
    DmsRecoveryReview review;
    DmsActivationReceiptV2 stored;
    DmsActivationReceiptV3 stored3;
    DmsD1PairOperation operation;
    if (!out) return DMS_BOUND_ARGUMENT;
    memset(out, 0, sizeof(*out));
    memset(&source_before, 0, sizeof(source_before));
    memset(&stored, 0, sizeof(stored));
    memset(&stored3, 0, sizeof(stored3));
    memset(&final, 0, sizeof(final));
    memset(&save_id, 0, sizeof(save_id));
    memset(&game_id, 0, sizeof(game_id));
    memset(&source_id, 0, sizeof(source_id));
    out->edit_required = mode == RECOVERY_SAVE;
    out->restore_required = mode == RECOVERY_RESTORE;
    if (out->edit_required && !intent) {
        out->edit_status = DMS_D1_INTEGRITY_ARGUMENT;
        return out->status;
    }
    if (out->restore_required && !local_source(backup_source, source, source_dir, v3)) {
        out->restore_status = DMS_D1_INTEGRITY_ARGUMENT;
        return out->status;
    }
    if (!local_directory(save_dir, saves, v3) || !local_directory(game_dir, game, v3) ||
        !join(receipt, saves, DMS_RECOVERY_RECEIPT_LEAF)) return out->status;
    if (archive && (!dms_recovery_archive_leaf(archive->number, archive_leaf) ||
        !join(archive_path, saves, archive_leaf))) return out->status;
    out->status = DMS_BOUND_SCOPE_HELD;
    if (!acquire_directory(save_handle, saves, v3) ||
        !acquire_directory(game_handle, game, v3) ||
        !directory_matches(save_handle, saves, &save_id) ||
        !directory_matches(game_handle, game, &game_id)) goto done;

    if (shown && !dms_receipt_id_equal(&game_id, &shown->game_directory)) {
        out->status = DMS_BOUND_EVIDENCE_HELD;
        goto done;
    }
    if (execution) {
        if (!persisted || !shown || !snapshot) goto done;
        if (archive) {
            if (!execution->archive_shown) goto done;
            move_from = receipt;
            move_to = archive_path;
        } else {
            /* Derive only the designated acquisition path from the shown
               opaque gap evidence. capture still checks the freshly read
               receipt bytes and ID BEFORE opening any recorded game leaf. */
            if (v3) {
                review = dms_recovery_review_v3(&shown->probe, &stored3);
                stored = stored3.activation;
            } else review = dms_recovery_review_v2(&shown->probe, &stored);
            if (review.state != DMS_REC_ORIGINAL_IN_BACKUP ||
                !join(backup_path, saves, stored.pair.leaf[DMS_ACT_BACKUP]) ||
                !join(slot_path, saves, stored.pair.leaf[DMS_ACT_SLOT])) goto done;
            move_from = backup_path;
            move_to = slot_path;
        }
        scope = dms_read_scope_create_recovery_move(move_from, backup_source != NULL);
    } else
        scope = dms_read_scope_create_recovery(out->restore_required || (persisted && backup_source));
    if (!scope) goto done;
    access = dms_read_scope_access(scope);
    capture(access, save_handle, saves, receipt, &initial, names,
            shown ? &shown->probe : NULL, schema);
    review = v3 ? dms_recovery_review_v3(&initial, &stored3) :
        persisted ? dms_recovery_review_v2(&initial, &stored) : dms_recovery_review(&initial);
    if (v3 && review.discovery == DMS_DISC_OBSERVED) stored = stored3.activation;
    out->discovery = review.discovery;
    out->state = review.state;
    if (review.discovery != DMS_DISC_OBSERVED) {
        out->status = DMS_BOUND_DISCOVERY_HELD;
        goto done;
    }
    if (shown && !(v3 ? dms_recovery_same_evidence_v3(&shown->probe, &initial) :
        dms_recovery_same_evidence_v2(&shown->probe, &initial))) {
        out->status = DMS_BOUND_EVIDENCE_HELD;
        goto done;
    }
    if (v3 ? !dms_recovery_select_pair_v3(&initial, &out->selection) :
        persisted ? !dms_recovery_select_pair_v2(&initial, &out->selection) :
                    !dms_recovery_select_pair(&initial, &out->selection)) {
        out->status = DMS_BOUND_NAMESPACE_HELD;
        goto done;
    }
    if (persisted) {
        out->edit_required = stored.pair.operation == 1U;
        out->restore_required = stored.pair.operation == 2U;
        if (out->edit_required) {
            if (backup_source) {
                out->status = DMS_BOUND_ARGUMENT;
                goto done;
            }
            intent = &stored.intent.save;
        } else if (!local_source(backup_source, source, source_dir, v3)) {
            out->restore_status = DMS_D1_INTEGRITY_ARGUMENT;
            out->status = DMS_BOUND_RESTORE_HELD;
            goto done;
        }
    }
    if (v3 && (!dms_receipt_id_equal(&game_id, &stored3.game_directory) ||
        !resource_roles_distinct(&stored, &game_id, out->restore_required ? source : NULL))) {
        out->status = DMS_BOUND_RESOURCE_HELD;
        goto done;
    }
    /* A V3 Restore holds its independently selected source ancestry
       before validating either candidate. Never inspect the source
       through an unverified parent, even if the leaf ID would match. */
    if (v3 && out->restore_required) {
        if (!acquire_directory(source_handle, source_dir, 1) ||
            !directory_matches(source_handle, source_dir, &source_id)) goto done;
        source_bound = 1;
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
    if (out->edit_required && out->pair_status == DMS_D1_PAIR_INCOMPLETE) {
        if (operation == DMS_D1_PAIR_SAVE)
            check_edit(access, names[out->selection.original],
                names[out->selection.staged], intent, out);
        else out->edit_status = DMS_D1_INTEGRITY_ARGUMENT;
    }

    if (out->restore_required && out->pair_status == DMS_D1_PAIR_INCOMPLETE) {
        if (operation != DMS_D1_PAIR_RESTORE) {
            out->restore_status = DMS_D1_INTEGRITY_ARGUMENT;
        } else {
            if (!source_bound) {
                if (!acquire_directory(source_handle, source_dir, 0) ||
                    !directory_matches(source_handle, source_dir, &source_id)) goto done;
                source_bound = 1;
            }
            observe_candidate(access, source, &source_before);
            out->restore_status = DMS_D1_INTEGRITY_IO;
            if (source_before.lookup == DMS_LOOKUP_OBJECT) {
                if (!distinct_source(&initial, &source_before.object))
                    out->restore_status = DMS_D1_INTEGRITY_ARGUMENT;
                else if (persisted &&
                    (!dms_receipt_id_equal(&source_id, &stored.intent.restore.parent) ||
                     !dms_receipt_object_equal(&source_before.object, &stored.intent.restore.source)))
                    out->restore_status = DMS_D1_INTEGRITY_ARGUMENT;
                else if (dms_read_scope_check(scope) == DMS_SCOPE_STABLE_OBSERVED) {
                    out->restore_record_matched = persisted;
                    check_restore(access, source, names[out->selection.staged], out);
                }
            }
        }
    }

    /* Re-read receipt and re-hash actual held files, not the original
       snapshot. These observations are NOT a second UI confirmation. */
    capture(access, save_handle, saves, receipt, &final, names, &initial, schema);
    if (v3 ? !dms_recovery_same_evidence_v3(&initial, &final) :
        persisted ? !dms_recovery_same_evidence_v2(&initial, &final) :
                    !dms_recovery_same_evidence(&initial, &final)) {
        out->status = DMS_BOUND_EVIDENCE_HELD;
        goto done;
    }
    out->evidence_matched = 1;
    if (source_before.lookup == DMS_LOOKUP_OBJECT &&
        distinct_source(&initial, &source_before.object)) {
        memset(&source_after, 0, sizeof(source_after));
        observe_candidate(access, source, &source_after);
        if (source_after.lookup != DMS_LOOKUP_OBJECT ||
            !dms_receipt_object_equal(&source_before.object, &source_after.object)) {
            out->status = DMS_BOUND_EVIDENCE_HELD;
            goto done;
        }
        out->restore_reobserved = 1;
    }
    if (out->pair_status != DMS_D1_PAIR_INCOMPLETE)
        out->status = DMS_BOUND_PAIR_HELD;
    else if (out->edit_required && (!out->edit_checked ||
        out->edit_status != DMS_D1_INTEGRITY_OK))
        out->status = DMS_BOUND_EDIT_HELD;
    else if (out->restore_required && (!out->restore_checked ||
        !out->restore_reobserved || (persisted && !out->restore_record_matched) ||
        out->restore_status != DMS_D1_INTEGRITY_OK))
        out->status = DMS_BOUND_RESTORE_HELD;
    else if (v3) {
        out->resources_checked = 1;
        out->resources_matched = match_persistent_resources(scope, access, game, &game_id,
            names, source_bound ? source : NULL, receipt, &final, &stored3,
            &out->resource_count, NULL, 0);
        out->status = out->resources_matched ? DMS_BOUND_INCOMPLETE : DMS_BOUND_RESOURCE_HELD;
    } else out->status = DMS_BOUND_INCOMPLETE;
done:
    if (scope) {
        if (!unchanged_directory(save_handle, saves, &save_id) ||
            !unchanged_directory(game_handle, game, &game_id) ||
            (source_bound && !unchanged_directory(source_handle, source_dir, &source_id)) ||
            dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED)
            out->status = DMS_BOUND_SCOPE_HELD;
        if (archive && out->status == DMS_BOUND_INCOMPLETE) {
            archive->recovery = final;
            archive->validation = DMS_ARCHIVE_VALIDATED;
            archive->destination = namespace_lookup(archive_path);
            if (archive_kind(archive, v3) == DMS_ARCHIVE_NONE)
                out->status = DMS_BOUND_ARCHIVE_HELD;
        }
        if (snapshot && out->status == DMS_BOUND_INCOMPLETE &&
            (archive ? archive_kind(archive, v3) != DMS_ARCHIVE_NONE :
                out->state == DMS_REC_ORIGINAL_IN_BACKUP)) {
            if (!capture_scope_evidence(scope, access, snapshot, receipt, names,
                    source_bound ? source : NULL, v3) ||
                !unchanged_directory(save_handle, saves, &save_id) ||
                !unchanged_directory(game_handle, game, &game_id) ||
                (source_bound && !unchanged_directory(source_handle, source_dir, &source_id)))
                out->status = DMS_BOUND_SCOPE_HELD;
            else {
                snapshot->probe = final;
                snapshot->game_directory = game_id;
            }
        }
        if (execution && out->status == DMS_BOUND_INCOMPLETE) {
            /* Both paths compare the still-held fresh evidence before
               the single allowed mutation. Only the designated operand
               was acquired with DELETE and sharing zero. */
            if (archive ?
                    !same_archive_evidence(shown, snapshot, execution->archive_shown,
                        archive, execution->archive_choice, v3) :
                    (out->state != DMS_REC_ORIGINAL_IN_BACKUP ||
                     !same_gap_evidence(shown, snapshot, v3)))
                out->status = DMS_BOUND_EVIDENCE_HELD;
            else if (!dms_read_scope_recovery_move_handoff(scope, &operand))
                out->status = DMS_BOUND_SCOPE_HELD;
            else {
                if (v3) DMS_ACT_TEST_POINT(archive ? DMS_ACT_TEST_ARCHIVE_BEFORE_CHECK : DMS_ACT_TEST_RETURN_BEFORE_CHECK);
                if (!unchanged_directory(save_handle, saves, &save_id) ||
                    !unchanged_directory(game_handle, game, &game_id) ||
                    (source_bound && !unchanged_directory(source_handle, source_dir, &source_id)) ||
                    (v3 && dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED))
                    out->status = DMS_BOUND_SCOPE_HELD;
                else if (namespace_lookup(move_to) != DMS_LOOKUP_ABSENT)
                    out->status = archive ? DMS_BOUND_ARCHIVE_HELD : DMS_BOUND_NAMESPACE_HELD;
                else {
                    if (v3) DMS_ACT_TEST_POINT(archive ? DMS_ACT_TEST_ARCHIVE_BEFORE_MOVE : DMS_ACT_TEST_RETURN_BEFORE_MOVE);
                    /* The diagnostic seam intentionally permits another
                       process to change the namespace. Recheck ancestry
                       after it; the native no-replace call still handles
                       a newly occupied target without a retry. */
                    if (v3 && (!unchanged_directory(save_handle, saves, &save_id) ||
                        !unchanged_directory(game_handle, game, &game_id) ||
                        (source_bound && !unchanged_directory(source_handle, source_dir, &source_id)))) {
                        out->status = DMS_BOUND_SCOPE_HELD;
                        goto finish_move;
                    }
                    execution->report->attempted = 1;
                    execution->report->renamed = dms_win32_rename_no_replace(
                        (HANDLE)_get_osfhandle(_fileno(operand)), NULL, move_to, &move_error);
                    execution->report->win32_error = move_error;
                    if (execution->report->renamed) {
                        if (v3) DMS_ACT_TEST_POINT(archive ? DMS_ACT_TEST_ARCHIVE_AFTER_MOVE : DMS_ACT_TEST_RETURN_AFTER_MOVE);
                        /* Cache keys stay unchanged. Re-read the held
                           receipt/O/S streams; Finish binds actual new
                           and vacated leaves before releasing handles. */
                        capture(access, save_handle, saves, receipt, &post_move,
                            names, &final, schema);
                        if (archive) {
                            memset(&archived, 0, sizeof(archived));
                            archived.number = archive->number;
                            archived.archived = post_move;
                            archived.active = namespace_lookup(move_from);
                            if (!(v3 ? dms_recovery_archive_completed_v3(archive, &archived) :
                                      dms_recovery_archive_completed_v2(archive, &archived)))
                                out->status = DMS_BOUND_EVIDENCE_HELD;
                        } else {
                            /* The original is still read through the backup
                               cache key. Observe the actual vacated leaf. */
                            if (!(v3 ? dms_recovery_same_evidence_v3(&final, &post_move) :
                                      dms_recovery_same_evidence_v2(&final, &post_move)))
                                out->status = DMS_BOUND_EVIDENCE_HELD;
                            post_move.name[DMS_ACT_SLOT] = post_move.name[DMS_ACT_BACKUP];
                            memset(&post_move.name[DMS_ACT_BACKUP], 0,
                                sizeof(post_move.name[DMS_ACT_BACKUP]));
                            post_move.name[DMS_ACT_BACKUP].lookup = namespace_lookup(move_from);
                            if (!(v3 ? dms_recovery_return_completed_v3(&final, &post_move) :
                                      dms_recovery_return_completed_v2(&final, &post_move)))
                                out->status = DMS_BOUND_EVIDENCE_HELD;
                        }
                        if (source_bound) {
                            memset(&source_after, 0, sizeof(source_after));
                            observe_candidate(access, source, &source_after);
                            if (source_after.lookup != DMS_LOOKUP_OBJECT ||
                                !dms_receipt_object_equal(&source_before.object, &source_after.object))
                                out->status = DMS_BOUND_EVIDENCE_HELD;
                        }
                        /* Compare the same full persistent manifest again
                           with the mapped, still-held single-move scope. The
                           pre-move probe describes its ORIGINAL cache keys;
                           the nonclosing scope check binds their actual
                           new names and every resource/absent leaf. */
                        if (v3 && out->status == DMS_BOUND_INCOMPLETE) {
                            execution->report->resources_after_checked = 1;
                            execution->report->resources_after_matched =
                                match_persistent_resources(scope, access, game, &game_id,
                                    names, source_bound ? source : NULL, receipt, &final, &stored3,
                                    &execution->report->resources_after_count, move_to, archive == NULL);
                            if (!execution->report->resources_after_matched)
                                out->status = DMS_BOUND_RESOURCE_HELD;
                        }
                    }
                }
            }
        }
finish_move:
        if (execution && execution->report->attempted) {
            if (!unchanged_directory(save_handle, saves, &save_id) ||
                !unchanged_directory(game_handle, game, &game_id) ||
                (source_bound && !unchanged_directory(source_handle, source_dir, &source_id)))
                out->status = DMS_BOUND_SCOPE_HELD;
        }
        if (execution && execution->report->renamed) {
            if (dms_read_scope_recovery_move_finish(scope, move_to, archive == NULL, &out->scope) !=
                DMS_SCOPE_STABLE_OBSERVED) out->status = DMS_BOUND_SCOPE_HELD;
            if (!unchanged_directory(save_handle, saves, &save_id) ||
                namespace_lookup(move_from) != DMS_LOOKUP_ABSENT)
                out->status = DMS_BOUND_SCOPE_HELD;
        } else {
            if (dms_read_scope_finish(scope, &out->scope) != DMS_SCOPE_STABLE_OBSERVED)
                out->status = DMS_BOUND_SCOPE_HELD;
            if (archive && archive->validation == DMS_ARCHIVE_VALIDATED &&
                (!unchanged_directory(save_handle, saves, &save_id) ||
                 ((!execution || !execution->report->attempted || v3) &&
                  namespace_lookup(archive_path) != archive->destination)))
                out->status = DMS_BOUND_SCOPE_HELD;
        }
        /* All V3 directory chains remain held until the file scope
           finishes. A final whole-chain observation covers every role. */
        if (v3 && (!unchanged_directory(save_handle, saves, &save_id) ||
            !unchanged_directory(game_handle, game, &game_id) ||
            (source_bound && !unchanged_directory(source_handle, source_dir, &source_id))))
            out->status = DMS_BOUND_SCOPE_HELD;
    }
    if (!release_directory(save_handle))
        out->status = DMS_BOUND_SCOPE_HELD;
    if (!release_directory(game_handle))
        out->status = DMS_BOUND_SCOPE_HELD;
    if (!release_directory(source_handle))
        out->status = DMS_BOUND_SCOPE_HELD;
    if (out->status == DMS_BOUND_SCOPE_HELD) {
        out->evidence_matched = 0;
        out->restore_reobserved = 0;
        out->restore_record_matched = 0;
        out->resources_matched = 0;
        if (execution) execution->report->resources_after_matched = 0;
    }
    if (execution && execution->report->attempted) {
        if (out->status != DMS_BOUND_INCOMPLETE)
            execution->report->status = DMS_BOUND_MOVE_UNVERIFIED;
        else {
            execution->report->status = execution->report->renamed ?
                DMS_BOUND_MOVE_COMPLETED : DMS_BOUND_MOVE_REFUSED;
            if (execution->report->renamed) execution->report->final_state =
                archive ? out->state : DMS_REC_ORIGINAL_IN_SLOT;
        }
    }
    return out->status;
}

DmsBoundRecoveryStatus dms_d1_bound_recovery(const char *save_dir,
    const char *game_dir, DmsBoundRecoveryReport *out)
{
    return bound_recovery(save_dir, game_dir, RECOVERY_PAIR, NULL, NULL, out, NULL, NULL, NULL, NULL);
}

DmsBoundRecoveryStatus dms_d1_bound_save_recovery(const char *save_dir,
    const char *game_dir, const DmsD1EditIntent *intent, DmsBoundRecoveryReport *out)
{
    DmsD1EditIntent requested;
    if (!intent) return bound_recovery(save_dir, game_dir, RECOVERY_SAVE, NULL, NULL, out, NULL, NULL, NULL, NULL);
    requested = *intent;
    return bound_recovery(save_dir, game_dir, RECOVERY_SAVE, &requested, NULL, out, NULL, NULL, NULL, NULL);
}

DmsBoundRecoveryStatus dms_d1_bound_restore_recovery(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out)
{
    return bound_recovery(save_dir, game_dir, RECOVERY_RESTORE, NULL, backup_source, out, NULL, NULL, NULL, NULL);
}

DmsBoundRecoveryStatus dms_d1_bound_v2_recovery(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out)
{
    return bound_recovery(save_dir, game_dir, RECOVERY_V2, NULL, backup_source, out, NULL, NULL, NULL, NULL);
}

DmsBoundRecoveryStatus dms_d1_bound_v3_recovery(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out)
{
    return bound_recovery(save_dir, game_dir, RECOVERY_V3, NULL, backup_source,
        out, NULL, NULL, NULL, NULL);
}

static int capture_gap(const char *save_dir, const char *game_dir,
    const char *backup_source, RecoveryMode mode, DmsBoundRecoveryReport *out,
    BoundEvidence *fresh, const BoundEvidence *shown, MoveExecution *execution)
{
    bound_recovery(save_dir, game_dir, mode, NULL, backup_source,
        out, fresh, shown, NULL, execution);
    return out->status == DMS_BOUND_INCOMPLETE &&
        out->state == DMS_REC_ORIGINAL_IN_BACKUP && fresh->scope.count &&
        (mode != RECOVERY_V3 || (out->resources_checked && out->resources_matched));
}

static DmsBoundV2Offer *capture_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out,
    const DmsBoundV2Offer *shown, MoveExecution *execution)
{
    DmsBoundV2Offer *offer;
    if (!out) return NULL;
    offer = (DmsBoundV2Offer *)calloc(1U, sizeof(*offer));
    if (!offer) {
        memset(out, 0, sizeof(*out));
        out->status = DMS_BOUND_SCOPE_HELD;
        return NULL;
    }
    if (!capture_gap(save_dir, game_dir, backup_source, RECOVERY_V2,
        out, &offer->evidence, shown ? &shown->evidence : NULL, execution)) {
        free(offer);
        return NULL;
    }
    return offer;
}

DmsBoundV2Offer *dms_d1_bound_v2_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out)
{
    return capture_offer(save_dir, game_dir, backup_source, out, NULL, NULL);
}

void dms_d1_bound_v2_discard(DmsBoundV2Offer *offer)
{
    free(offer);
}

/* Shared read-only confirmation. The V3 wire already contains every
   resource digest and is checked independently in both acquisitions;
   V2 instead uses the volatile digest array. Neither returns a lease. */
static DmsRecoveryConfirmation confirm_gap(const BoundEvidence *old,
    RecoveryMode mode, DmsRecoveryChoice choice, const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out)
{
    BoundEvidence *fresh;
    int same;
    if (out) memset(out, 0, sizeof(*out));
    if (choice == DMS_CHOICE_CANCEL) return DMS_CONFIRM_CANCELLED;
    if (choice != DMS_CHOICE_RETURN_ORIGINAL || !old || !out)
        return DMS_CONFIRM_UNAVAILABLE;
    fresh = (BoundEvidence *)calloc(1U, sizeof(*fresh));
    if (!fresh) {
        out->status = DMS_BOUND_SCOPE_HELD;
        return DMS_CONFIRM_STALE;
    }
    same = capture_gap(save_dir, game_dir, backup_source, mode, out, fresh, old, NULL);
    if (same) {
        same = same_gap_evidence(old, fresh, mode == RECOVERY_V3);
        if (!same) out->status = DMS_BOUND_EVIDENCE_HELD;
    }
    free(fresh);
    return same ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_STALE;
}

DmsRecoveryConfirmation dms_d1_bound_v2_confirm(DmsBoundV2Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *out)
{
    DmsBoundV2Offer *old = shown ? *shown : NULL;
    DmsRecoveryConfirmation result;
    if (shown) *shown = NULL;
    result = confirm_gap(old ? &old->evidence : NULL, RECOVERY_V2,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

DmsBoundV3Offer *dms_d1_bound_v3_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out)
{
    DmsBoundV3Offer *offer;
    if (!out) return NULL;
    offer = (DmsBoundV3Offer *)calloc(1U, sizeof(*offer));
    if (!offer) {
        memset(out, 0, sizeof(*out));
        out->status = DMS_BOUND_SCOPE_HELD;
        return NULL;
    }
    if (!capture_gap(save_dir, game_dir, backup_source, RECOVERY_V3,
        out, &offer->evidence, NULL, NULL)) {
        free(offer);
        return NULL;
    }
    return offer;
}

void dms_d1_bound_v3_discard(DmsBoundV3Offer *offer)
{
    free(offer);
}

DmsRecoveryConfirmation dms_d1_bound_v3_confirm(DmsBoundV3Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *out)
{
    DmsBoundV3Offer *old = shown ? *shown : NULL;
    DmsRecoveryConfirmation result;
    if (shown) *shown = NULL;
    result = confirm_gap(old ? &old->evidence : NULL, RECOVERY_V3,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

static int capture_archive(const char *save_dir,
    const char *game_dir, const char *backup_source, unsigned int number,
    RecoveryMode mode, DmsBoundRecoveryReport *out, BoundArchiveEvidence *fresh,
    const BoundArchiveEvidence *shown, MoveExecution *execution)
{
    int v3 = mode == RECOVERY_V3;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (number >= DMS_ARCHIVE_COUNT) return 0;
    if (!fresh) {
        out->status = DMS_BOUND_SCOPE_HELD;
        return 0;
    }
    fresh->archive.number = number;
    bound_recovery(save_dir, game_dir, mode, NULL, backup_source, out,
        &fresh->evidence, shown ? &shown->evidence : NULL, &fresh->archive, execution);
    return out->status == DMS_BOUND_INCOMPLETE && fresh->evidence.scope.count &&
        archive_kind(&fresh->archive, v3) != DMS_ARCHIVE_NONE &&
        (!v3 || (out->resources_checked && out->resources_matched));
}

DmsBoundV2ArchiveOffer *dms_d1_bound_v2_archive_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, unsigned int number,
    DmsArchiveOffer *kind, DmsBoundRecoveryReport *out)
{
    DmsBoundV2ArchiveOffer *offer;
    if (out) memset(out, 0, sizeof(*out));
    if (!kind) return NULL;
    *kind = DMS_ARCHIVE_NONE;
    if (!out || number >= DMS_ARCHIVE_COUNT) return NULL;
    offer = (DmsBoundV2ArchiveOffer *)calloc(1U, sizeof(*offer));
    if (!capture_archive(save_dir, game_dir, backup_source, number, RECOVERY_V2,
            out, offer ? &offer->data : NULL, NULL, NULL)) {
        free(offer);
        return NULL;
    }
    *kind = dms_recovery_archive_offer_v2(&offer->data.archive);
    return offer;
}

void dms_d1_bound_v2_archive_discard(DmsBoundV2ArchiveOffer *offer)
{
    free(offer);
}

DmsBoundV3ArchiveOffer *dms_d1_bound_v3_archive_offer(const char *save_dir,
    const char *game_dir, const char *backup_source, unsigned int number,
    DmsArchiveOffer *kind, DmsBoundRecoveryReport *out)
{
    DmsBoundV3ArchiveOffer *offer;
    if (out) memset(out, 0, sizeof(*out));
    if (!kind) return NULL;
    *kind = DMS_ARCHIVE_NONE;
    if (!out || number >= DMS_ARCHIVE_COUNT) return NULL;
    offer = (DmsBoundV3ArchiveOffer *)calloc(1U, sizeof(*offer));
    if (!capture_archive(save_dir, game_dir, backup_source, number, RECOVERY_V3,
            out, offer ? &offer->data : NULL, NULL, NULL)) {
        free(offer);
        return NULL;
    }
    *kind = dms_recovery_archive_offer_v3(&offer->data.archive);
    return offer;
}

void dms_d1_bound_v3_archive_discard(DmsBoundV3ArchiveOffer *offer)
{
    free(offer);
}

static DmsRecoveryConfirmation confirm_archive(const BoundArchiveEvidence *old,
    RecoveryMode mode, DmsArchiveChoice choice, const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundRecoveryReport *out)
{
    BoundArchiveEvidence *fresh;
    int same, v3 = mode == RECOVERY_V3;
    if (out) memset(out, 0, sizeof(*out));
    if (choice == DMS_ARCHIVE_CANCEL) return DMS_CONFIRM_CANCELLED;
    if (!out || !old || !choice_matches_archive(&old->archive, choice, v3))
        return DMS_CONFIRM_UNAVAILABLE;
    fresh = (BoundArchiveEvidence *)calloc(1U, sizeof(*fresh));
    same = capture_archive(save_dir, game_dir, backup_source, old->archive.number,
        mode, out, fresh, old, NULL);
    if (same) {
        same = same_archive_evidence(&old->evidence, &fresh->evidence,
            &old->archive, &fresh->archive, choice, v3);
        if (!same) out->status = DMS_BOUND_EVIDENCE_HELD;
    }
    free(fresh);
    return same ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_STALE;
}

DmsRecoveryConfirmation dms_d1_bound_v2_archive_confirm(DmsBoundV2ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *out)
{
    DmsBoundV2ArchiveOffer *old = shown ? *shown : NULL;
    DmsRecoveryConfirmation result;
    if (shown) *shown = NULL;
    result = confirm_archive(old ? &old->data : NULL, RECOVERY_V2,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

DmsRecoveryConfirmation dms_d1_bound_v3_archive_confirm(DmsBoundV3ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundRecoveryReport *out)
{
    DmsBoundV3ArchiveOffer *old = shown ? *shown : NULL;
    DmsRecoveryConfirmation result;
    if (shown) *shown = NULL;
    result = confirm_archive(old ? &old->data : NULL, RECOVERY_V3,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

static DmsBoundMoveStatus execute_archive(const BoundArchiveEvidence *old,
    RecoveryMode mode, DmsArchiveChoice choice, const char *save_dir,
    const char *game_dir, const char *backup_source, DmsBoundMoveReport *out)
{
    BoundArchiveEvidence *fresh;
    DmsBoundMoveStatus result = DMS_BOUND_MOVE_UNAVAILABLE;
    MoveExecution execution;
    if (out) memset(out, 0, sizeof(*out));
    if (choice == DMS_ARCHIVE_CANCEL) result = DMS_BOUND_MOVE_CANCELLED;
    else if (out && old && choice_matches_archive(&old->archive, choice, mode == RECOVERY_V3)) {
        out->status = DMS_BOUND_MOVE_STALE;
        execution.archive_shown = &old->archive;
        execution.archive_choice = choice;
        execution.report = out;
        fresh = (BoundArchiveEvidence *)calloc(1U, sizeof(*fresh));
        (void)capture_archive(save_dir, game_dir, backup_source, old->archive.number,
            mode, &out->recovery, fresh, old, &execution);
        free(fresh);
        result = out->status;
    }
    if (out) out->status = result;
    return result;
}

DmsBoundArchiveMoveStatus dms_d1_bound_v2_archive_execute(DmsBoundV2ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundArchiveMoveReport *out)
{
    DmsBoundV2ArchiveOffer *old = shown ? *shown : NULL;
    DmsBoundMoveStatus result;
    if (shown) *shown = NULL;
    result = execute_archive(old ? &old->data : NULL, RECOVERY_V2,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

DmsBoundArchiveMoveStatus dms_d1_bound_v3_archive_execute(DmsBoundV3ArchiveOffer **shown,
    DmsArchiveChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundArchiveMoveReport *out)
{
    DmsBoundV3ArchiveOffer *old = shown ? *shown : NULL;
    DmsBoundMoveStatus result;
    if (shown) *shown = NULL;
    result = execute_archive(old ? &old->data : NULL, RECOVERY_V3,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

static DmsBoundMoveStatus return_gap(const BoundEvidence *old, RecoveryMode mode,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundMoveReport *out)
{
    BoundEvidence *fresh;
    DmsBoundMoveStatus result = DMS_BOUND_MOVE_UNAVAILABLE;
    MoveExecution execution;
    if (out) memset(out, 0, sizeof(*out));
    if (choice == DMS_CHOICE_CANCEL) result = DMS_BOUND_MOVE_CANCELLED;
    else if (old && out && choice == DMS_CHOICE_RETURN_ORIGINAL) {
        out->status = DMS_BOUND_MOVE_STALE;
        memset(&execution, 0, sizeof(execution));
        execution.report = out;
        fresh = (BoundEvidence *)calloc(1U, sizeof(*fresh));
        if (fresh) {
            (void)capture_gap(save_dir, game_dir, backup_source, mode, &out->recovery,
                fresh, old, &execution);
            free(fresh);
        } else out->recovery.status = DMS_BOUND_SCOPE_HELD;
        result = out->status;
    }
    if (out) out->status = result;
    return result;
}

DmsBoundMoveStatus dms_d1_bound_v2_return_original(DmsBoundV2Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundMoveReport *out)
{
    DmsBoundV2Offer *old = shown ? *shown : NULL;
    DmsBoundMoveStatus result;
    if (shown) *shown = NULL;
    result = return_gap(old ? &old->evidence : NULL, RECOVERY_V2,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

DmsBoundMoveStatus dms_d1_bound_v3_return_original(DmsBoundV3Offer **shown,
    DmsRecoveryChoice choice, const char *save_dir, const char *game_dir,
    const char *backup_source, DmsBoundMoveReport *out)
{
    DmsBoundV3Offer *old = shown ? *shown : NULL;
    DmsBoundMoveStatus result;
    if (shown) *shown = NULL;
    result = return_gap(old ? &old->evidence : NULL, RECOVERY_V3,
        choice, save_dir, game_dir, backup_source, out);
    free(old);
    return result;
}

/* The pre-transaction namespace requires an absent rotation backup.
   Neither the new Stage (continuous preparation only) nor the receipt
   may be cached as a miss: both are separate exclusive creations. */
static int prepare_leaves(DmsActivationReceipt *r, const char *slot,
    const char *backup, const char *stage)
{
    const char *leaves[3];
    int i;
    leaves[0] = slot; leaves[1] = backup; leaves[2] = stage;
    for (i = 0; i < 3; ++i) {
        if (!leaves[i] || strlen(leaves[i]) >= DMS_RECEIPT_LEAF ||
            !_stricmp(leaves[i], DMS_RECOVERY_RECEIPT_LEAF)) return 0;
        strcpy(r->leaf[i], leaves[i]);
    }
    return dms_receipt_names_valid(r);
}

static int absent_receipt(const char *path)
{
    return GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES &&
           GetLastError() == ERROR_FILE_NOT_FOUND;
}

static int reobserve_object(DmsReadAccess *access, const char *path,
                             const DmsReceiptObject *expected)
{
    DmsRecoveryCandidate after;
    memset(&after, 0, sizeof(after));
    observe_candidate(access, path, &after);
    return after.lookup == DMS_LOOKUP_OBJECT &&
        dms_receipt_object_equal(&after.object, expected);
}

static int receipt_handle_info(HANDLE h, DWORD size, DmsReceiptId *id)
{
    BY_HANDLE_FILE_INFORMATION info;
    if (h == INVALID_HANDLE_VALUE || GetFileType(h) != FILE_TYPE_DISK ||
        !GetFileInformationByHandle(h, &info) ||
        info.nNumberOfLinks != 1 || !(info.nFileIndexHigh || info.nFileIndexLow) ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
        info.nFileSizeHigh || info.nFileSizeLow != size) return 0;
    id->volume = info.dwVolumeSerialNumber;
    id->high = info.nFileIndexHigh; id->low = info.nFileIndexLow;
    return 1;
}

static int receipt_named(HANDLE held, const char *path, const DmsActivationReceiptV2 *r,
    const DmsActivationReceiptV3 *v3)
{
    HANDLE named;
    DmsReceiptId a, b;
    DWORD size = v3 ? DMS_RECEIPT_V3_SIZE : DMS_RECEIPT_V2_SIZE;
    unsigned int i;
    int ok;
    if (!receipt_handle_info(held, size, &a) ||
        a.volume != r->pair.directory.volume ||
        dms_receipt_id_equal(&a, &r->pair.directory) ||
        dms_receipt_id_equal(&a, &r->pair.original.id) ||
        dms_receipt_id_equal(&a, &r->pair.stage.id) ||
        (r->pair.operation == 2U &&
         (dms_receipt_id_equal(&a, &r->intent.restore.parent) ||
          dms_receipt_id_equal(&a, &r->intent.restore.source.id)))) return 0;
    if (v3) {
        if (dms_receipt_id_equal(&a, &v3->game_directory)) return 0;
        for (i = 0U; i < v3->resource_count; ++i)
            if (v3->resource[i].present &&
                dms_receipt_id_equal(&a, &v3->resource[i].object.id)) return 0;
    }
    named = CreateFileA(path, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (named == INVALID_HANDLE_VALUE) return 0;
    ok = receipt_handle_info(named, size, &b) && dms_receipt_id_equal(&a, &b);
    return CloseHandle(named) && ok;
}

/* Read only from the exclusive writer; repeat after rotation without
   writing or reopening the receipt. */
static int verify_receipt_v2(HANDLE h, const unsigned char *wire)
{
    unsigned char back[DMS_RECEIPT_V2_SIZE + 1], canonical[DMS_RECEIPT_V2_SIZE];
    DmsActivationReceiptV2 decoded;
    DWORD n = 0;
    return SetFilePointer(h, 0, NULL, FILE_BEGIN) == 0 &&
        ReadFile(h, back, sizeof(back), &n, NULL) && n == DMS_RECEIPT_V2_SIZE &&
        !memcmp(wire, back, DMS_RECEIPT_V2_SIZE) &&
        dms_receipt_v2_decode(back, n, &decoded) &&
        dms_receipt_v2_encode(&decoded, canonical, sizeof(canonical)) &&
        !memcmp(wire, canonical, sizeof(canonical));
}

/* Exact exclusive write, flush and canonical readback. */
static int write_receipt_bytes(HANDLE h, const unsigned char *wire, DWORD size)
{
    DWORD n = 0;
    return WriteFile(h, wire, size, &n, NULL) &&
        n == size && FlushFileBuffers(h);
}

static int verify_receipt_v3(HANDLE h, const unsigned char *wire)
{
    unsigned char back[DMS_RECEIPT_V3_SIZE + 1], canonical[DMS_RECEIPT_V3_SIZE];
    DmsActivationReceiptV3 decoded;
    DWORD n = 0;
    return SetFilePointer(h, 0, NULL, FILE_BEGIN) == 0 &&
        ReadFile(h, back, sizeof(back), &n, NULL) && n == DMS_RECEIPT_V3_SIZE &&
        !memcmp(wire, back, DMS_RECEIPT_V3_SIZE) &&
        dms_receipt_v3_decode(back, n, &decoded) &&
        dms_receipt_v3_encode(&decoded, canonical, sizeof(canonical)) &&
        !memcmp(wire, canonical, sizeof(canonical));
}

typedef struct ActivationExecution {
    DmsReadScope *scope;
    DmsReadAccess *access;
    const DmsActivationReceiptV2 *receipt;
    const DmsActivationReceiptV3 *v3;
    const unsigned char *wire;
    const char *saves, *game, *source, *source_dir, *receipt_path;
    char (*names)[MAX_PATH];
    const HeldDirectory *save_handle, *game_handle, *source_handle;
    HANDLE receipt_handle;
    HANDLE object[2];
    DmsReceiptId game_id;
    DmsRecoveryState state; /* last reported forward layout, not proof */
    DmsReceiptPrepareReport *out;
} ActivationExecution;

static int activation_bindings(ActivationExecution *x)
{
    const DmsActivationReceiptV2 *r = x->receipt;
    if (dms_read_scope_activation_check(x->scope, x->state) != DMS_SCOPE_STABLE_OBSERVED ||
        !unchanged_directory(x->save_handle, x->saves, &r->pair.directory) ||
        !unchanged_directory(x->game_handle, x->game, &x->game_id) ||
        (r->pair.operation == 2U && !unchanged_directory(x->source_handle,
            x->source_dir, &r->intent.restore.parent)) ||
        !receipt_named(x->receipt_handle, x->receipt_path, r, x->v3) ||
        !(x->v3 ? verify_receipt_v3(x->receipt_handle, x->wire) :
                  verify_receipt_v2(x->receipt_handle, x->wire))) return 0;
    return 1;
}

/* Rebuild the canonical set from the exact retained keys, even
   across a move. No resource name is obtained from the receipt. The
   mapped binding check covers misses, then full hashes cover content. */
static int activation_resources(ActivationExecution *x)
{
    DmsActivationReceiptV3 actual;
    unsigned char wire[DMS_RECEIPT_V3_SIZE];
    if (!x->v3) return 1;
    memset(&actual, 0, sizeof(actual));
    actual.activation = *x->receipt;
    actual.game_directory = x->game_id;
    if (!capture_resources(x->scope, x->access, x->game, x->names, x->source,
            NULL, NULL, &actual, x->state, NULL, 0) ||
        !dms_receipt_v3_encode(&actual, wire, sizeof(wire)) ||
        memcmp(wire, x->wire, sizeof(wire))) return 0;
    ++x->out->resource_rechecks;
    return 1;
}

static int activation_observe(ActivationExecution *x, int fingerprints)
{
    const DmsActivationReceiptV2 *r = x->receipt;
    if (!activation_bindings(x)) return 0;
    /* Old cache keys deliberately still identify the held streams.
       The scope above binds their actual names and the vacated leaf. */
    return !fingerprints ||
        (reobserve_object(x->access, x->names[DMS_ACT_SLOT], &r->pair.original) &&
         reobserve_object(x->access, x->names[DMS_ACT_TEMP], &r->pair.stage) &&
         (r->pair.operation != 2U ||
          reobserve_object(x->access, x->source, &r->intent.restore.source)) &&
         activation_resources(x) && activation_bindings(x));
}

static int activation_matches(void *context, DmsActivationObject object,
    DmsActivationName name)
{
    ActivationExecution *x = (ActivationExecution *)context;
    DmsActivationName expected;
    if (object == DMS_ACT_OLD)
        expected = x->state == DMS_REC_ORIGINAL_IN_SLOT ? DMS_ACT_SLOT : DMS_ACT_BACKUP;
    else if (object == DMS_ACT_STAGE)
        expected = x->state == DMS_REC_STAGE_IN_SLOT ? DMS_ACT_SLOT : DMS_ACT_TEMP;
    else return 0;
    return name == expected && activation_observe(x, 0);
}

static int activation_move(void *context, DmsActivationObject object,
    DmsActivationName destination)
{
    ActivationExecution *x = (ActivationExecution *)context;
    DmsRecoveryState next;
    DWORD error = ERROR_SUCCESS;
    if (x->state == DMS_REC_ORIGINAL_IN_SLOT && object == DMS_ACT_OLD &&
        destination == DMS_ACT_BACKUP) next = DMS_REC_ORIGINAL_IN_BACKUP;
    else if (x->state == DMS_REC_ORIGINAL_IN_BACKUP && object == DMS_ACT_STAGE &&
        destination == DMS_ACT_SLOT) next = DMS_REC_STAGE_IN_SLOT;
    else return 0;
    /* Recheck all data, namespace, directories and receipt before each
       move. Target absence is advisory; the native call is no-replace. */
    if (!activation_observe(x, 1) ||
        namespace_lookup(x->names[destination]) != DMS_LOOKUP_ABSENT) return 0;
    ++x->out->moves_attempted;
    if (!dms_win32_rename_no_replace(x->object[object], NULL,
        x->names[destination], &error)) {
        x->out->win32_error = error;
        return 0;
    }
    ++x->out->moves_succeeded;
    DMS_ACT_TEST_POINT(object == DMS_ACT_OLD ?
        DMS_ACT_TEST_AFTER_BACKUP : DMS_ACT_TEST_AFTER_ACTIVATE);
    x->state = next;
    return 1;
}

typedef enum PreparationMode {
    PREPARE_EXISTING, PREPARE_CREATE, PREPARE_ACTIVATE, PREPARE_CREATE_V3, PREPARE_ACTIVATE_V3
} PreparationMode;

static DmsReceiptPrepareStatus prepare_receipt(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    unsigned int operation, const DmsD1EditIntent *intent, const char *backup_source,
    PreparationMode mode, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *out)
{
    char saves[MAX_PATH], game[MAX_PATH], receipt[MAX_PATH], names[3][MAX_PATH];
    char source[MAX_PATH], source_dir[MAX_PATH];
    DmsActivationReceiptV2 r;
    DmsActivationReceiptV3 v3;
    unsigned char wire[DMS_RECEIPT_V3_SIZE];
    DmsRecoveryCandidate before[3], b;
    DmsReceiptId game_id;
    DmsBytePatch frozen[DMS_RECEIPT_PREPARE_MAX_PATCHES];
    union {
        DmsD1InstallationReviewReport save;
        DmsD1InstallationPairReport restore;
    } preflight;
    DmsReadScope *scope = NULL;
    DmsReadAccess *access = NULL;
    FILE *occupied;
    HeldDirectory save_dir_hold = {INVALID_HANDLE_VALUE, NULL};
    HeldDirectory game_dir_hold = {INVALID_HANDLE_VALUE, NULL};
    HeldDirectory source_dir_hold = {INVALID_HANDLE_VALUE, NULL};
    HeldDirectory *save_handle = &save_dir_hold, *game_handle = &game_dir_hold;
    HeldDirectory *source_handle = &source_dir_hold;
    HANDLE receipt_handle = INVALID_HANDLE_VALUE;
    ActivationExecution activation;
    DmsActivationOps ops;
    FILE *original_stream = NULL, *stage_stream = NULL;
    int i, restore = operation == 2U, create_stage = mode != PREPARE_EXISTING;
    int final_observed = 0, persist_v3 = mode == PREPARE_CREATE_V3 || mode == PREPARE_ACTIVATE_V3;
    int activate = mode == PREPARE_ACTIVATE || mode == PREPARE_ACTIVATE_V3;
    if (!out) return DMS_RECEIPT_PREPARE_ARGUMENT;
    memset(out, 0, sizeof(*out));
    memset(&r, 0, sizeof(r));
    memset(&v3, 0, sizeof(v3));
    memset(before, 0, sizeof(before));
    memset(&b, 0, sizeof(b));
    memset(&activation, 0, sizeof(activation));
    r.pair.operation = operation;
    if ((!restore && !intent) ||
        (restore && !local_source(backup_source, source, source_dir, persist_v3)) ||
        !prepare_leaves(&r.pair, slot, backup, stage) ||
        !local_directory(save_dir, saves, persist_v3) || !local_directory(game_dir, game, persist_v3) ||
        !join(receipt, saves, DMS_RECOVERY_RECEIPT_LEAF)) return out->status;
    for (i = 0; i < 3; ++i)
        if (!join(names[i], saves, r.pair.leaf[i])) return out->status;
    if (create_stage && (strlen(stage) < 5U ||
        strcmp(stage + strlen(stage) - 4U, ".tmp") ||
        count > DMS_RECEIPT_PREPARE_MAX_PATCHES || (count && !bytes)))
        return out->status;
    /* Freeze the raw request before any stream acquisition. The caller,
       not the prepared bytes, supplied it. */
    if (!restore) r.intent.save = *intent;
    if (count) memcpy(frozen, bytes, count * sizeof(frozen[0]));
    out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
    if (!acquire_directory(save_handle, saves, persist_v3) ||
        !acquire_directory(game_handle, game, persist_v3) ||
        !directory_matches(save_handle, saves, &r.pair.directory) ||
        !directory_matches(game_handle, game, &game_id)) goto done;
    if (restore) {
        if (!acquire_directory(source_handle, source_dir, persist_v3) ||
            !directory_matches(source_handle, source_dir, &r.intent.restore.parent)) goto done;
    }
    out->status = DMS_RECEIPT_PREPARE_NAMESPACE_HELD;
    if ((persist_v3 && !resource_roles_distinct(&r, &game_id, restore ? source : NULL)) ||
        !absent_receipt(receipt) ||
        (create_stage && namespace_lookup(names[2]) != DMS_LOOKUP_ABSENT)) goto done;
    out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
    scope = activate ?
        dms_read_scope_create_activation(names[0], names[2], restore) :
        create_stage ? dms_read_scope_create_preparation(names[2], restore) :
        dms_read_scope_create_recovery(restore);
    if (!scope) goto done;
    access = dms_read_scope_access(scope);
    out->status = DMS_RECEIPT_PREPARE_NAMESPACE_HELD;
    occupied = DMS_READ_OPEN(access, names[1]);
    if (occupied) {
        DMS_READ_CLOSE(access, occupied);
        goto done; /* No need to hash an occupied rotation backup. */
    }
    if (errno != ENOENT) goto done;
    observe_candidate(access, names[0], &before[0]);
    if (before[0].lookup != DMS_LOOKUP_OBJECT) goto done;
    r.pair.original = before[0].object;
    if (!create_stage) {
        observe_candidate(access, names[2], &before[2]);
        if (before[2].lookup != DMS_LOOKUP_OBJECT ||
            dms_receipt_id_equal(&before[0].object.id, &before[2].object.id)) goto done;
        r.pair.stage = before[2].object;
    }
    if (restore) {
        out->status = DMS_RECEIPT_PREPARE_INTENT_HELD;
        observe_candidate(access, source, &b);
        if (b.lookup != DMS_LOOKUP_OBJECT ||
            dms_receipt_id_equal(&b.object.id, &r.pair.original.id) ||
            (!create_stage && dms_receipt_id_equal(&b.object.id, &r.pair.stage.id))) goto done;
        r.intent.restore.source = b.object;
    }
    out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
    if (dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED) goto done;

    if (create_stage) {
        /* Validate all known input state and the independently supplied
           plan before creating even an exclusive temporary file. Restore
           preflights the actual selected source, not a presumed copy. */
        out->status = DMS_RECEIPT_PREPARE_PREFLIGHT_HELD;
        if (restore) {
            out->preflight_restore = dms_d1_validate_installation_pair_access(
                names[0], source, game, DMS_D1_PAIR_RESTORE, &preflight.restore, access);
            if (out->preflight_restore != DMS_D1_PAIR_INCOMPLETE) goto done;
        } else {
            out->preflight_save = dms_d1_review_installation_access(names[0], NULL, 0,
                game, &r.intent.save, frozen, count, &preflight.save, access);
            if (out->preflight_save != DMS_D1_REVIEW_INCOMPLETE) goto done;
        }
        out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
        if (!unchanged_directory(save_handle, saves, &r.pair.directory) ||
            !unchanged_directory(game_handle, game, &game_id) ||
            (restore && !unchanged_directory(source_handle, source_dir, &r.intent.restore.parent)) ||
            dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED) goto done;
        out->status = DMS_RECEIPT_PREPARE_NAMESPACE_HELD;
        if (!absent_receipt(receipt) ||
            namespace_lookup(names[2]) != DMS_LOOKUP_ABSENT) goto done;

        out->status = DMS_RECEIPT_PREPARE_STAGE_HELD;
        if (activate)
            DMS_ACT_TEST_POINT(DMS_ACT_TEST_BEFORE_STAGE);
        if (persist_v3 && (!unchanged_directory(save_handle, saves, &r.pair.directory) ||
            !unchanged_directory(game_handle, game, &game_id) ||
            (restore && !unchanged_directory(source_handle, source_dir, &r.intent.restore.parent)))) {
            out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
            goto done;
        }
        if (!dms_read_scope_copy_stage(scope, restore ? source : names[0],
            names[2], frozen, count, &out->stage_created, &out->stage_retained)) goto done;
        if (activate)
            DMS_ACT_TEST_POINT(DMS_ACT_TEST_SEALED_STAGE);
        observe_candidate(access, names[2], &before[2]);
        if (before[2].lookup != DMS_LOOKUP_OBJECT ||
            dms_receipt_id_equal(&before[2].object.id, &r.pair.original.id) ||
            (restore && dms_receipt_id_equal(&before[2].object.id, &b.object.id))) goto done;
        r.pair.stage = before[2].object;
        out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
        if (dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED) goto done;
    }
    out->pair_status = dms_d1_validate_installation_pair_access(names[0], names[2], game,
        restore ? DMS_D1_PAIR_RESTORE : DMS_D1_PAIR_SAVE, &out->pair, access);
    out->status = DMS_RECEIPT_PREPARE_PAIR_HELD;
    if (out->pair_status != DMS_D1_PAIR_INCOMPLETE) goto done;
    out->status = DMS_RECEIPT_PREPARE_INTENT_HELD;
    out->intent_status = compare_held(access, restore ? source : names[0], names[2],
        restore ? NULL : &r.intent.save, &out->intent_checked);
    if (out->intent_status != DMS_D1_INTEGRITY_OK || !out->intent_checked ||
        (!persist_v3 && !dms_receipt_v2_encode(&r, wire, DMS_RECEIPT_V2_SIZE))) goto done;

    /* Rehash exactly the held objects; checkpoint all resource names and
       the missing rotation backup before the receipt write. */
    out->status = DMS_RECEIPT_PREPARE_EVIDENCE_HELD;
    if (!reobserve_object(access, names[0], &r.pair.original) ||
        !reobserve_object(access, names[2], &r.pair.stage) ||
        (restore && !reobserve_object(access, source, &r.intent.restore.source))) goto done;
    if (persist_v3) {
        v3.activation = r;
        v3.game_directory = game_id;
        if (!capture_resources(scope, access, game, names,
                restore ? source : NULL, NULL, NULL, &v3,
                activate ? DMS_REC_ORIGINAL_IN_SLOT : DMS_REC_UNVERIFIED, NULL, 0) ||
            !dms_receipt_v3_encode(&v3, wire, sizeof(wire))) goto done;
        out->resources_bound = v3.resource_count;
    }
    out->evidence_matched = 1;
    out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
    if (!unchanged_directory(save_handle, saves, &r.pair.directory) ||
        !unchanged_directory(game_handle, game, &game_id) ||
        (restore && !unchanged_directory(source_handle, source_dir, &r.intent.restore.parent)) ||
        dms_read_scope_check(scope) != DMS_SCOPE_STABLE_OBSERVED) goto done;

    out->status = DMS_RECEIPT_PREPARE_PERSIST_HELD;
    receipt_handle = CreateFileA(receipt, GENERIC_READ | GENERIC_WRITE, 0,
        NULL, CREATE_NEW, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (receipt_handle == INVALID_HANDLE_VALUE) goto done;
    out->receipt_created = 1;
    if (activate)
        DMS_ACT_TEST_POINT(DMS_ACT_TEST_EMPTY_RECEIPT);
    if (!write_receipt_bytes(receipt_handle, wire,
            persist_v3 ? DMS_RECEIPT_V3_SIZE : DMS_RECEIPT_V2_SIZE) ||
        !(persist_v3 ? verify_receipt_v3(receipt_handle, wire) :
                       verify_receipt_v2(receipt_handle, wire))) goto done;
    out->receipt_readback = 1;
    if (!receipt_named(receipt_handle, receipt, &r, persist_v3 ? &v3 : NULL)) goto done;
    out->status = DMS_RECEIPT_PREPARE_INCOMPLETE;
    if (activate) {
        DMS_ACT_TEST_POINT(DMS_ACT_TEST_VERIFIED_RECEIPT);
        out->status = DMS_RECEIPT_ACTIVATION_HELD;
        if (!unchanged_directory(save_handle, saves, &r.pair.directory) ||
            !unchanged_directory(game_handle, game, &game_id) ||
            (restore && !unchanged_directory(source_handle, source_dir, &r.intent.restore.parent)) ||
            !receipt_named(receipt_handle, receipt, &r, persist_v3 ? &v3 : NULL) ||
            !dms_read_scope_activation_handoff(scope, names[1], &original_stream, &stage_stream))
            goto done;
        out->activation_handoff = 1;
        activation.scope = scope; activation.access = access;
        activation.receipt = &r; activation.v3 = persist_v3 ? &v3 : NULL;
        activation.wire = wire;
        activation.saves = saves; activation.game = game;
        activation.source = restore ? source : NULL;
        activation.source_dir = restore ? source_dir : NULL;
        activation.receipt_path = receipt; activation.names = names;
        activation.save_handle = save_handle; activation.game_handle = game_handle;
        activation.source_handle = source_handle; activation.receipt_handle = receipt_handle;
        activation.object[DMS_ACT_OLD] = (HANDLE)_get_osfhandle(_fileno(original_stream));
        activation.object[DMS_ACT_STAGE] = (HANDLE)_get_osfhandle(_fileno(stage_stream));
        activation.game_id = game_id; activation.state = DMS_REC_ORIGINAL_IN_SLOT;
        activation.out = out;
        ops.context = &activation; ops.matches = activation_matches;
        ops.move_no_replace = activation_move;
        out->rotation = dms_activation_rotate_hold_gap(&ops);
        final_observed = activation_observe(&activation, 1);
        if (out->rotation == DMS_ACT_COMPLETE && final_observed &&
            activation.state == DMS_REC_STAGE_IN_SLOT)
            out->status = DMS_RECEIPT_ACTIVATION_OBSERVED;
    }

done:
    if (scope) {
        if (!unchanged_directory(save_handle, saves, &r.pair.directory) ||
            !unchanged_directory(game_handle, game, &game_id) ||
            (restore && !unchanged_directory(source_handle, source_dir, &r.intent.restore.parent)))
            out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
        if (out->activation_handoff) {
            if (dms_read_scope_activation_finish(scope, activation.state, &out->scope) !=
                DMS_SCOPE_STABLE_OBSERVED) out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
        } else {
            if (dms_read_scope_finish(scope, &out->scope) != DMS_SCOPE_STABLE_OBSERVED)
                out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
        }
        if (out->activation_handoff &&
            (!unchanged_directory(save_handle, saves, &r.pair.directory) ||
             !unchanged_directory(game_handle, game, &game_id) ||
             (restore && !unchanged_directory(source_handle, source_dir, &r.intent.restore.parent)) ||
             !receipt_named(receipt_handle, receipt, &r, persist_v3 ? &v3 : NULL) ||
             !(persist_v3 ? verify_receipt_v3(receipt_handle, wire) :
                            verify_receipt_v2(receipt_handle, wire)) ||
             namespace_lookup(names[activation.state == DMS_REC_STAGE_IN_SLOT ?
                 DMS_ACT_TEMP : activation.state == DMS_REC_ORIGINAL_IN_BACKUP ?
                 DMS_ACT_SLOT : DMS_ACT_BACKUP]) != DMS_LOOKUP_ABSENT))
        {
            final_observed = 0;
            if (out->status != DMS_RECEIPT_PREPARE_SCOPE_HELD)
                out->status = DMS_RECEIPT_ACTIVATION_HELD;
        }
    }
    if (persist_v3 && out->status == DMS_RECEIPT_PREPARE_INCOMPLETE) {
        if (!unchanged_directory(save_handle, saves, &r.pair.directory) ||
            !unchanged_directory(game_handle, game, &game_id) ||
            (restore && !unchanged_directory(source_handle, source_dir, &r.intent.restore.parent)))
            out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
        else if (!receipt_named(receipt_handle, receipt, &r, &v3) ||
                 !verify_receipt_v3(receipt_handle, wire))
            out->status = DMS_RECEIPT_PREPARE_PERSIST_HELD;
    }
    if (receipt_handle != INVALID_HANDLE_VALUE && !CloseHandle(receipt_handle))
        out->status = DMS_RECEIPT_PREPARE_PERSIST_HELD;
    if (!release_directory(save_handle))
        out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
    if (!release_directory(game_handle))
        out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
    if (!release_directory(source_handle))
        out->status = DMS_RECEIPT_PREPARE_SCOPE_HELD;
    if (out->status == DMS_RECEIPT_PREPARE_SCOPE_HELD) out->evidence_matched = 0;
    if (final_observed && (out->status == DMS_RECEIPT_ACTIVATION_OBSERVED ||
        out->status == DMS_RECEIPT_ACTIVATION_HELD))
        out->final_state = activation.state;
    return out->status;
}

DmsReceiptPrepareStatus dms_d1_prepare_save_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        1U, intent, NULL, PREPARE_EXISTING, NULL, 0U, out);
}

DmsReceiptPrepareStatus dms_d1_prepare_restore_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *source, DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        2U, NULL, source, PREPARE_EXISTING, NULL, 0U, out);
}


DmsReceiptPrepareStatus dms_d1_create_save_stage_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        1U, intent, NULL, PREPARE_CREATE, bytes, count, out);
}

DmsReceiptPrepareStatus dms_d1_create_restore_stage_receipt_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *source, DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        2U, NULL, source, PREPARE_CREATE, NULL, 0U, out);
}


DmsReceiptPrepareStatus dms_d1_activate_save_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        1U, intent, NULL, PREPARE_ACTIVATE, bytes, count, out);
}

DmsReceiptPrepareStatus dms_d1_activate_restore_v2(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *source, DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        2U, NULL, source, PREPARE_ACTIVATE, NULL, 0U, out);
}

DmsReceiptPrepareStatus dms_d1_create_save_stage_receipt_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        1U, intent, NULL, PREPARE_CREATE_V3, bytes, count, out);
}

DmsReceiptPrepareStatus dms_d1_create_restore_stage_receipt_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *source, DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        2U, NULL, source, PREPARE_CREATE_V3, NULL, 0U, out);
}

DmsReceiptPrepareStatus dms_d1_activate_save_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count,
    DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        1U, intent, NULL, PREPARE_ACTIVATE_V3, bytes, count, out);
}

DmsReceiptPrepareStatus dms_d1_activate_restore_v3(const char *save_dir,
    const char *game_dir, const char *slot, const char *backup, const char *stage,
    const char *source, DmsReceiptPrepareReport *out)
{
    return prepare_receipt(save_dir, game_dir, slot, backup, stage,
        2U, NULL, source, PREPARE_ACTIVATE_V3, NULL, 0U, out);
}
