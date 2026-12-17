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

static DmsArchiveOffer archive_offer(const DmsArchiveProbe *p, int schema)
{
    DmsRecoveryReview review;
    DmsActivationReceipt r;
    DmsActivationReceiptV2 stored;
    DmsActivationReceiptV3 stored3;
    char leaf[DMS_ARCHIVE_LEAF_SIZE];
    int i;
    if (!p || p->validation != DMS_ARCHIVE_VALIDATED ||
        p->destination != DMS_LOOKUP_ABSENT ||
        !dms_recovery_archive_leaf(p->number, leaf)) return DMS_ARCHIVE_NONE;
    memset(&stored, 0, sizeof(stored));
    memset(&stored3, 0, sizeof(stored3));
    if (schema == 3) review = dms_recovery_review_v3(&p->recovery, &stored3);
    else if (schema == 2) review = dms_recovery_review_v2(&p->recovery, &stored);
    else review = dms_recovery_review(&p->recovery);
    if (review.discovery != DMS_DISC_OBSERVED ||
        (review.state != DMS_REC_ORIGINAL_IN_SLOT &&
         review.state != DMS_REC_STAGE_IN_SLOT)) return DMS_ARCHIVE_NONE;
    if (schema == 3) r = stored3.activation.pair;
    else if (schema == 2) r = stored.pair;
    else if (!dms_receipt_decode(p->recovery.receipt_wire, p->recovery.receipt_size, &r))
        return DMS_ARCHIVE_NONE;
    for (i = 0; i < 3; ++i)
        if (same_leaf(leaf, r.leaf[i])) return DMS_ARCHIVE_NONE;
    return review.state == DMS_REC_ORIGINAL_IN_SLOT ?
        DMS_ARCHIVE_KEEP_ORIGINAL : DMS_ARCHIVE_KEEP_STAGE;
}

static DmsRecoveryConfirmation archive_confirm(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice, int schema)
{
    DmsArchiveOffer expected;
    if (choice == DMS_ARCHIVE_CANCEL) return DMS_CONFIRM_CANCELLED;
    if (choice == DMS_ARCHIVE_ACCEPT_ORIGINAL) expected = DMS_ARCHIVE_KEEP_ORIGINAL;
    else if (choice == DMS_ARCHIVE_ACCEPT_STAGE) expected = DMS_ARCHIVE_KEEP_STAGE;
    else return DMS_CONFIRM_UNAVAILABLE;
    if (archive_offer(shown, schema) != expected) return DMS_CONFIRM_UNAVAILABLE;
    if (archive_offer(fresh, schema) != expected ||
        shown->number != fresh->number ||
        !(schema == 3 ? dms_recovery_same_evidence_v3(&shown->recovery, &fresh->recovery) :
            schema == 2 ? dms_recovery_same_evidence_v2(&shown->recovery, &fresh->recovery) :
            dms_recovery_same_evidence(&shown->recovery, &fresh->recovery)))
        return DMS_CONFIRM_STALE;
    return DMS_CONFIRM_MATCHED;
}

static int archive_completed(const DmsArchiveProbe *before,
                             const DmsArchiveAfter *after, int schema)
{
    if (archive_offer(before, schema) == DMS_ARCHIVE_NONE ||
        !after || after->active != DMS_LOOKUP_ABSENT ||
        before->number != after->number) return 0;
    return schema == 3 ? dms_recovery_same_evidence_v3(&before->recovery, &after->archived) :
        schema == 2 ? dms_recovery_same_evidence_v2(&before->recovery, &after->archived) :
        dms_recovery_same_evidence(&before->recovery, &after->archived);
}

DmsArchiveOffer dms_recovery_archive_offer(const DmsArchiveProbe *p)
{
    return archive_offer(p, 1);
}

DmsRecoveryConfirmation dms_recovery_archive_confirm(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice)
{
    return archive_confirm(shown, fresh, choice, 1);
}

int dms_recovery_archive_completed(const DmsArchiveProbe *before,
    const DmsArchiveAfter *after)
{
    return archive_completed(before, after, 1);
}

DmsArchiveOffer dms_recovery_archive_offer_v2(const DmsArchiveProbe *p)
{
    return archive_offer(p, 2);
}

DmsRecoveryConfirmation dms_recovery_archive_confirm_v2(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice)
{
    return archive_confirm(shown, fresh, choice, 2);
}

int dms_recovery_archive_completed_v2(const DmsArchiveProbe *before,
    const DmsArchiveAfter *after)
{
    return archive_completed(before, after, 2);
}

DmsArchiveOffer dms_recovery_archive_offer_v3(const DmsArchiveProbe *p)
{
    return archive_offer(p, 3);
}

DmsRecoveryConfirmation dms_recovery_archive_confirm_v3(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice)
{
    return archive_confirm(shown, fresh, choice, 3);
}

int dms_recovery_archive_completed_v3(const DmsArchiveProbe *before,
    const DmsArchiveAfter *after)
{
    return archive_completed(before, after, 3);
}
