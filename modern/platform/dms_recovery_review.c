#include "dms_recovery_review.h"
#include <string.h>

static int valid_id(const DmsReceiptId *id)
{
    return (id->high || id->low) && id->volume <= 0xffffffffUL &&
        id->high <= 0xffffffffUL && id->low <= 0xffffffffUL;
}

static unsigned char upper_ascii(unsigned char c)
{
    return (unsigned char)(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
}

static int reserved_leaf(const char *leaf)
{
    const char *reserved = DMS_RECOVERY_RECEIPT_LEAF;
    while (*leaf && *reserved && upper_ascii((unsigned char)*leaf) ==
           upper_ascii((unsigned char)*reserved)) { ++leaf; ++reserved; }
    return *leaf == *reserved;
}

static DmsRecoveryObservation observe(const DmsRecoveryProbe *p,
                                     const DmsActivationReceipt *r, int i)
{
    const DmsRecoveryCandidate *c = &p->name[i];
    if (c->lookup == DMS_LOOKUP_ABSENT) return DMS_REC_ABSENT;
    if (c->lookup != DMS_LOOKUP_OBJECT ||
        dms_receipt_id_equal(&c->object.id, &p->receipt_id)) return DMS_REC_UNKNOWN;
    return dms_receipt_observe(r, &c->object);
}

DmsRecoveryReview dms_recovery_review(const DmsRecoveryProbe *p)
{
    DmsRecoveryReview review;
    DmsActivationReceipt r;
    int i;
    review.discovery = DMS_DISC_DIRECTORY_UNVERIFIED;
    review.state = DMS_REC_UNVERIFIED;
    review.offer = DMS_OFFER_NONE;
    for (i = 0; i < 3; ++i) review.observed[i] = DMS_REC_UNKNOWN;
    if (!p || p->directory_verified != 1 || !valid_id(&p->directory))
        return review;
    if (p->receipt_lookup == DMS_LOOKUP_ABSENT) {
        review.discovery = DMS_DISC_NO_RECEIPT;
        return review;
    }
    review.discovery = DMS_DISC_RECEIPT_UNREADABLE;
    if (p->receipt_lookup != DMS_LOOKUP_OBJECT || !valid_id(&p->receipt_id) ||
        p->receipt_id.volume != p->directory.volume ||
        dms_receipt_id_equal(&p->receipt_id, &p->directory)) return review;
    review.discovery = DMS_DISC_RECEIPT_INVALID;
    if (!dms_receipt_decode(p->receipt_wire, p->receipt_size, &r) ||
        reserved_leaf(r.leaf[0]) || reserved_leaf(r.leaf[1]) ||
        reserved_leaf(r.leaf[2]) ||
        dms_receipt_id_equal(&p->receipt_id, &r.original.id) ||
        dms_receipt_id_equal(&p->receipt_id, &r.stage.id)) return review;
    review.discovery = DMS_DISC_WRONG_DIRECTORY;
    if (!dms_receipt_id_equal(&p->directory, &r.directory)) return review;

    review.discovery = DMS_DISC_OBSERVED;
    for (i = 0; i < 3; ++i) review.observed[i] = observe(p, &r, i);
    review.state = dms_activation_recovery_classify(1, review.observed[0],
        review.observed[1], review.observed[2]);
    if (review.state == DMS_REC_ORIGINAL_IN_BACKUP)
        review.offer = DMS_OFFER_RETURN_ORIGINAL;
    return review;
}

int dms_recovery_select_pair(const DmsRecoveryProbe *p,
                             DmsRecoveryPairSelection *out)
{
    DmsRecoveryReview review;
    DmsActivationReceipt r;
    DmsRecoveryPairSelection selected;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    review = dms_recovery_review(p);
    if (review.discovery != DMS_DISC_OBSERVED ||
        !dms_receipt_decode(p->receipt_wire, p->receipt_size, &r)) return 0;
    selected.operation = r.operation;
    switch (review.state) {
    case DMS_REC_ORIGINAL_IN_SLOT:
        selected.original = DMS_ACT_SLOT; selected.staged = DMS_ACT_TEMP;
        break;
    case DMS_REC_ORIGINAL_IN_BACKUP:
        selected.original = DMS_ACT_BACKUP; selected.staged = DMS_ACT_TEMP;
        break;
    case DMS_REC_STAGE_IN_SLOT:
        selected.original = DMS_ACT_BACKUP; selected.staged = DMS_ACT_SLOT;
        break;
    default:
        return 0;
    }
    *out = selected;
    return 1;
}

static int same_object(const DmsReceiptObject *a, const DmsReceiptObject *b)
{
    return dms_receipt_id_equal(&a->id, &b->id) &&
        a->size_high == b->size_high && a->size_low == b->size_low &&
        !memcmp(a->sha256, b->sha256, DMS_RECEIPT_DIGEST);
}

int dms_recovery_same_evidence(const DmsRecoveryProbe *shown,
                               const DmsRecoveryProbe *fresh)
{
    DmsRecoveryReview a, b;
    int i;
    if (!shown || !fresh || shown == fresh) return 0;
    a = dms_recovery_review(shown);
    b = dms_recovery_review(fresh);
    if (a.discovery != DMS_DISC_OBSERVED || b.discovery != DMS_DISC_OBSERVED ||
        !dms_receipt_id_equal(&shown->directory, &fresh->directory) ||
        !dms_receipt_id_equal(&shown->receipt_id, &fresh->receipt_id) ||
        memcmp(shown->receipt_wire, fresh->receipt_wire, DMS_RECEIPT_SIZE)) return 0;
    for (i = 0; i < 3; ++i) {
        if (a.observed[i] == DMS_REC_UNKNOWN ||
            b.observed[i] == DMS_REC_UNKNOWN ||
            shown->name[i].lookup != fresh->name[i].lookup ||
            (shown->name[i].lookup == DMS_LOOKUP_OBJECT &&
             !same_object(&shown->name[i].object, &fresh->name[i].object))) return 0;
    }
    return 1;
}

DmsRecoveryConfirmation dms_recovery_confirm(const DmsRecoveryProbe *shown,
    const DmsRecoveryProbe *fresh, DmsRecoveryChoice choice)
{
    DmsRecoveryReview a;
    if (choice == DMS_CHOICE_CANCEL) return DMS_CONFIRM_CANCELLED;
    if (choice != DMS_CHOICE_RETURN_ORIGINAL) return DMS_CONFIRM_UNAVAILABLE;
    a = dms_recovery_review(shown);
    if (a.offer != DMS_OFFER_RETURN_ORIGINAL) return DMS_CONFIRM_UNAVAILABLE;
    return dms_recovery_same_evidence(shown, fresh) ?
        DMS_CONFIRM_MATCHED : DMS_CONFIRM_STALE;
}
