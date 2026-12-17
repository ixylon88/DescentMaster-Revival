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

static DmsRecoveryReview review_schema(const DmsRecoveryProbe *p,
    int v2, DmsActivationReceiptV2 *decoded)
{
    DmsRecoveryReview review;
    DmsActivationReceipt r;
    DmsActivationReceiptV2 stored;
    int i;
    memset(&stored, 0, sizeof(stored));
    if (decoded) memset(decoded, 0, sizeof(*decoded));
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
    if (v2) {
        if (!dms_receipt_v2_decode(p->receipt_wire, p->receipt_size, &stored))
            return review;
        r = stored.pair;
        if (r.operation == 2U &&
            (dms_receipt_id_equal(&p->receipt_id, &stored.intent.restore.parent) ||
             dms_receipt_id_equal(&p->receipt_id, &stored.intent.restore.source.id)))
            return review;
    } else if (!dms_receipt_decode(p->receipt_wire, p->receipt_size, &r)) return review;
    if (reserved_leaf(r.leaf[0]) || reserved_leaf(r.leaf[1]) ||
        reserved_leaf(r.leaf[2]) ||
        dms_receipt_id_equal(&p->receipt_id, &r.original.id) ||
        dms_receipt_id_equal(&p->receipt_id, &r.stage.id)) return review;
    review.discovery = DMS_DISC_WRONG_DIRECTORY;
    if (!dms_receipt_id_equal(&p->directory, &r.directory)) return review;

    review.discovery = DMS_DISC_OBSERVED;
    for (i = 0; i < 3; ++i) review.observed[i] = observe(p, &r, i);
    review.state = dms_activation_recovery_classify(1, review.observed[0],
        review.observed[1], review.observed[2]);
    if (v2 && decoded) *decoded = stored;
    if (!v2 && review.state == DMS_REC_ORIGINAL_IN_BACKUP)
        review.offer = DMS_OFFER_RETURN_ORIGINAL;
    return review;
}

DmsRecoveryReview dms_recovery_review(const DmsRecoveryProbe *p)
{
    return review_schema(p, 0, NULL);
}

DmsRecoveryReview dms_recovery_review_v2(const DmsRecoveryProbe *p,
    DmsActivationReceiptV2 *decoded)
{
    return review_schema(p, 1, decoded);
}

static int select_pair(const DmsRecoveryProbe *p, int v2,
    DmsRecoveryPairSelection *out)
{
    DmsRecoveryReview review;
    DmsActivationReceipt r;
    DmsActivationReceiptV2 stored;
    DmsRecoveryPairSelection selected;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    review = review_schema(p, v2, &stored);
    if (review.discovery != DMS_DISC_OBSERVED) return 0;
    if (v2) r = stored.pair;
    else if (!dms_receipt_decode(p->receipt_wire, p->receipt_size, &r)) return 0;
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

int dms_recovery_select_pair(const DmsRecoveryProbe *p,
                             DmsRecoveryPairSelection *out)
{
    return select_pair(p, 0, out);
}

int dms_recovery_select_pair_v2(const DmsRecoveryProbe *p,
                                DmsRecoveryPairSelection *out)
{
    return select_pair(p, 1, out);
}

static int same_evidence(const DmsRecoveryProbe *shown,
    const DmsRecoveryProbe *fresh, int v2)
{
    DmsRecoveryReview a, b;
    int i;
    if (!shown || !fresh || shown == fresh) return 0;
    a = review_schema(shown, v2, NULL);
    b = review_schema(fresh, v2, NULL);
    if (a.discovery != DMS_DISC_OBSERVED || b.discovery != DMS_DISC_OBSERVED ||
        !dms_receipt_id_equal(&shown->directory, &fresh->directory) ||
        !dms_receipt_id_equal(&shown->receipt_id, &fresh->receipt_id) ||
        memcmp(shown->receipt_wire, fresh->receipt_wire,
            v2 ? DMS_RECEIPT_V2_SIZE : DMS_RECEIPT_SIZE)) return 0;
    for (i = 0; i < 3; ++i) {
        if (a.observed[i] == DMS_REC_UNKNOWN ||
            b.observed[i] == DMS_REC_UNKNOWN ||
            shown->name[i].lookup != fresh->name[i].lookup ||
            (shown->name[i].lookup == DMS_LOOKUP_OBJECT &&
             !dms_receipt_object_equal(&shown->name[i].object, &fresh->name[i].object))) return 0;
    }
    return 1;
}

int dms_recovery_same_evidence(const DmsRecoveryProbe *shown,
                               const DmsRecoveryProbe *fresh)
{
    return same_evidence(shown, fresh, 0);
}

int dms_recovery_same_evidence_v2(const DmsRecoveryProbe *shown,
                                  const DmsRecoveryProbe *fresh)
{
    return same_evidence(shown, fresh, 1);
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

/* Evidence of the only permitted gap transition. The caller observes
   the actual names while retaining the original and stage handles.
   Model equality alone neither authorizes nor performs a move. */
int dms_recovery_return_completed_v2(const DmsRecoveryProbe *before,
    const DmsRecoveryProbe *after)
{
    DmsRecoveryProbe expected;
    DmsRecoveryReview a = dms_recovery_review_v2(before, NULL);
    DmsRecoveryReview b = dms_recovery_review_v2(after, NULL);
    if (a.discovery != DMS_DISC_OBSERVED || a.state != DMS_REC_ORIGINAL_IN_BACKUP ||
        b.discovery != DMS_DISC_OBSERVED || b.state != DMS_REC_ORIGINAL_IN_SLOT)
        return 0;
    expected = *before;
    expected.name[DMS_ACT_SLOT] = before->name[DMS_ACT_BACKUP];
    expected.name[DMS_ACT_BACKUP] = before->name[DMS_ACT_SLOT];
    return dms_recovery_same_evidence_v2(&expected, after);
}
