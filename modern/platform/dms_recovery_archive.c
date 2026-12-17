#include "dms_recovery_archive.h"
#include <string.h>

int dms_recovery_archive_leaf(unsigned int number,
                              char leaf[DMS_ARCHIVE_LEAF_SIZE])
{
    int i;
    if (!leaf || number >= DMS_ARCHIVE_COUNT) return 0;
    memcpy(leaf, "DMSR0000.RCV", DMS_ARCHIVE_LEAF_SIZE);
    for (i = 7; i >= 4; --i) {
        leaf[i] = (char)('0' + number % 10U);
        number /= 10U;
    }
    return 1;
}

static unsigned char upper_ascii(unsigned char c)
{
    return (unsigned char)(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
}

static int same_leaf(const char *a, const char *b)
{
    while (*a && *b && upper_ascii((unsigned char)*a) ==
           upper_ascii((unsigned char)*b)) { ++a; ++b; }
    return *a == *b;
}

DmsArchiveOffer dms_recovery_archive_offer(const DmsArchiveProbe *p)
{
    DmsRecoveryReview review;
    DmsActivationReceipt r;
    char leaf[DMS_ARCHIVE_LEAF_SIZE];
    int i;
    if (!p || p->validation != DMS_ARCHIVE_VALIDATED ||
        p->destination != DMS_LOOKUP_ABSENT ||
        !dms_recovery_archive_leaf(p->number, leaf)) return DMS_ARCHIVE_NONE;
    review = dms_recovery_review(&p->recovery);
    if (review.discovery != DMS_DISC_OBSERVED ||
        (review.state != DMS_REC_ORIGINAL_IN_SLOT &&
         review.state != DMS_REC_STAGE_IN_SLOT) ||
        !dms_receipt_decode(p->recovery.receipt_wire, p->recovery.receipt_size, &r))
        return DMS_ARCHIVE_NONE;
    for (i = 0; i < 3; ++i)
        if (same_leaf(leaf, r.leaf[i])) return DMS_ARCHIVE_NONE;
    return review.state == DMS_REC_ORIGINAL_IN_SLOT ?
        DMS_ARCHIVE_KEEP_ORIGINAL : DMS_ARCHIVE_KEEP_STAGE;
}

DmsRecoveryConfirmation dms_recovery_archive_confirm(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice)
{
    DmsArchiveOffer expected;
    if (choice == DMS_ARCHIVE_CANCEL) return DMS_CONFIRM_CANCELLED;
    if (choice == DMS_ARCHIVE_ACCEPT_ORIGINAL) expected = DMS_ARCHIVE_KEEP_ORIGINAL;
    else if (choice == DMS_ARCHIVE_ACCEPT_STAGE) expected = DMS_ARCHIVE_KEEP_STAGE;
    else return DMS_CONFIRM_UNAVAILABLE;
    if (dms_recovery_archive_offer(shown) != expected) return DMS_CONFIRM_UNAVAILABLE;
    if (dms_recovery_archive_offer(fresh) != expected ||
        shown->number != fresh->number ||
        !dms_recovery_same_evidence(&shown->recovery, &fresh->recovery))
        return DMS_CONFIRM_STALE;
    return DMS_CONFIRM_MATCHED;
}

int dms_recovery_archive_completed(const DmsArchiveProbe *before,
                                    const DmsArchiveAfter *after)
{
    if (dms_recovery_archive_offer(before) == DMS_ARCHIVE_NONE ||
        !after || after->active != DMS_LOOKUP_ABSENT ||
        before->number != after->number) return 0;
    return dms_recovery_same_evidence(&before->recovery, &after->archived);
}
