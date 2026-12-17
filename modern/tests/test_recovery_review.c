#include <stdio.h>
#include <string.h>
#include "../platform/dms_recovery_review.h"

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static void initialize(DmsRecoveryProbe *p, DmsActivationReceipt *r)
{
    memset(p, 0, sizeof(*p));
    memset(r, 0, sizeof(*r));
    p->directory_verified = 1;
    p->directory.volume = p->receipt_id.volume = 17;
    p->directory.low = 100; p->receipt_id.low = 101;
    p->receipt_lookup = DMS_LOOKUP_OBJECT;
    p->receipt_size = DMS_RECEIPT_SIZE;
    r->operation = 1;
    strcpy(r->leaf[0], "slot.sg0");
    strcpy(r->leaf[1], "slot.bak");
    strcpy(r->leaf[2], "slot.tmp");
    r->directory = p->directory;
    r->original.id.volume = r->stage.id.volume = p->directory.volume;
    r->original.id.low = 102; r->stage.id.low = 103;
    r->original.size_low = 25; r->stage.size_low = 25;
    memset(r->original.sha256, 0x11, DMS_RECEIPT_DIGEST);
    memset(r->stage.sha256, 0x22, DMS_RECEIPT_DIGEST);
    check(dms_receipt_encode(r, p->receipt_wire, DMS_RECEIPT_SIZE), "encode fixture");
}

static void candidate(DmsRecoveryCandidate *c, const DmsActivationReceipt *r,
                      int obs)
{
    memset(c, 0, sizeof(*c));
    if (obs == DMS_REC_ABSENT) c->lookup = DMS_LOOKUP_ABSENT;
    else if (obs == DMS_REC_UNKNOWN) c->lookup = DMS_LOOKUP_UNKNOWN;
    else {
        c->lookup = DMS_LOOKUP_OBJECT;
        c->object = obs == DMS_REC_STAGE ? r->stage : r->original;
        if (obs == DMS_REC_OTHER) c->object.id.low = 104;
    }
}

static void names(DmsRecoveryProbe *p, const DmsActivationReceipt *r,
                  int slot, int backup, int temporary)
{
    candidate(&p->name[0], r, slot);
    candidate(&p->name[1], r, backup);
    candidate(&p->name[2], r, temporary);
}

/* Independent truth table; do not call the existing classifier to
   calculate expected outputs of a test of its integration. */
static DmsRecoveryState expected(int a, int b, int c)
{
    if (a == DMS_REC_UNKNOWN || b == DMS_REC_UNKNOWN || c == DMS_REC_UNKNOWN)
        return DMS_REC_UNRESOLVED;
    if (a == DMS_REC_ORIGINAL && b == DMS_REC_ABSENT && c == DMS_REC_STAGE)
        return DMS_REC_ORIGINAL_IN_SLOT;
    if (a == DMS_REC_ABSENT && b == DMS_REC_ORIGINAL && c == DMS_REC_STAGE)
        return DMS_REC_ORIGINAL_IN_BACKUP;
    if (a == DMS_REC_STAGE && b == DMS_REC_ORIGINAL && c == DMS_REC_ABSENT)
        return DMS_REC_STAGE_IN_SLOT;
    if (a == DMS_REC_OTHER && b == DMS_REC_ORIGINAL && c == DMS_REC_STAGE)
        return DMS_REC_FOREIGN_SLOT;
    return DMS_REC_INCONSISTENT;
}

static void hold(const DmsRecoveryProbe *p, DmsRecoveryDiscovery status)
{
    DmsRecoveryReview review = dms_recovery_review(p);
    DmsRecoveryPairSelection selection;
    check(!dms_recovery_select_pair(p, &selection) && !selection.operation,
          "unverified discovery cannot select pair");
    check(review.discovery == status && review.state == DMS_REC_UNVERIFIED &&
          review.offer == DMS_OFFER_NONE &&
          review.observed[0] == DMS_REC_UNKNOWN &&
          review.observed[1] == DMS_REC_UNKNOWN &&
          review.observed[2] == DMS_REC_UNKNOWN, "discovery hold");
}

static void schema2(void)
{
    DmsRecoveryProbe p, fresh, legacy, gap, terminal;
    DmsActivationReceipt pair;
    DmsActivationReceiptV2 r, decoded, changed;
    DmsRecoveryReview review;
    DmsRecoveryPairSelection selected;
    DmsRecoveryState state;
    int op, a, b, c, valid;
    initialize(&legacy, &pair);
    for (op = 1; op <= 2; ++op) {
        memset(&r, 0, sizeof(r));
        r.pair = pair;
        r.pair.operation = (unsigned int)op;
        if (op == 1) r.intent.save.lives = 3U;
        else {
            r.intent.restore.parent = pair.directory;
            r.intent.restore.parent.low += 40UL;
            r.intent.restore.source = pair.stage;
            r.intent.restore.source.id.low += 40UL;
        }
        p = legacy;
        p.receipt_size = DMS_RECEIPT_V2_SIZE;
        check(dms_receipt_v2_encode(&r, p.receipt_wire, p.receipt_size), "V2 encode");
        gap = terminal = p;
        names(&gap, &r.pair, DMS_REC_ABSENT, DMS_REC_ORIGINAL, DMS_REC_STAGE);
        names(&terminal, &r.pair, DMS_REC_ORIGINAL, DMS_REC_ABSENT, DMS_REC_STAGE);
        for (a = 0; a <= 4; ++a)
            for (b = 0; b <= 4; ++b)
                for (c = 0; c <= 4; ++c) {
                    names(&p, &r.pair, a, b, c);
                    review = dms_recovery_review_v2(&p, &decoded);
                    state = expected(a, b, c);
                    check(review.discovery == DMS_DISC_OBSERVED && review.state == state &&
                          review.offer == DMS_OFFER_NONE && decoded.pair.operation == (unsigned int)op,
                          "V2 state and no offer");
                    valid = state == DMS_REC_ORIGINAL_IN_SLOT ||
                            state == DMS_REC_ORIGINAL_IN_BACKUP || state == DMS_REC_STAGE_IN_SLOT;
                    check(dms_recovery_select_pair_v2(&p, &selected) == valid &&
                          (valid ? (selected.operation == (unsigned int)op &&
                            selected.original == (state == DMS_REC_ORIGINAL_IN_SLOT ? DMS_ACT_SLOT : DMS_ACT_BACKUP) &&
                            selected.staged == (state == DMS_REC_STAGE_IN_SLOT ? DMS_ACT_SLOT : DMS_ACT_TEMP))
                           : !selected.operation), "V2 role selection");
                    check(dms_recovery_return_completed_v2(&gap, &p) ==
                          (state == DMS_REC_ORIGINAL_IN_SLOT), "V2 exact return destination");
                    check(dms_recovery_return_completed_v2(&p, &terminal) ==
                          (state == DMS_REC_ORIGINAL_IN_BACKUP), "V2 exact return origin");
                    fresh = p;
                    check(dms_recovery_same_evidence_v2(&p, &fresh) ==
                          (a != DMS_REC_UNKNOWN && b != DMS_REC_UNKNOWN && c != DMS_REC_UNKNOWN),
                          "V2 complete evidence only");
                }
        names(&p, &r.pair, DMS_REC_ABSENT, DMS_REC_ORIGINAL, DMS_REC_STAGE);
        fresh = p;
        check(dms_recovery_review(&p).discovery == DMS_DISC_RECEIPT_INVALID &&
              !dms_recovery_select_pair(&p, &selected) &&
              !dms_recovery_same_evidence(&p, &fresh) &&
              dms_recovery_confirm(&p, &fresh, DMS_CHOICE_RETURN_ORIGINAL) == DMS_CONFIRM_UNAVAILABLE,
              "V1 cannot read or confirm V2 gap");
        changed = r;
        if (op == 1) changed.intent.save.lives++;
        else changed.intent.restore.source.id.low++;
        check(dms_receipt_v2_encode(&changed, fresh.receipt_wire, fresh.receipt_size) &&
              dms_recovery_review_v2(&fresh, NULL).state == DMS_REC_ORIGINAL_IN_BACKUP &&
              !dms_recovery_same_evidence_v2(&p, &fresh), "changed valid intent is stale");
        fresh = terminal;
        check(dms_receipt_v2_encode(&changed, fresh.receipt_wire, fresh.receipt_size) &&
              !dms_recovery_return_completed_v2(&gap, &fresh), "return changed intent");
        fresh = terminal; fresh.receipt_id.low += 50UL;
        check(!dms_recovery_return_completed_v2(&gap, &fresh), "return changed receipt ID");
        fresh = terminal; fresh.directory.low += 50UL;
        check(!dms_recovery_return_completed_v2(&gap, &fresh), "return changed directory");
        fresh = terminal; fresh.name[2].object.sha256[0] ^= 1;
        check(!dms_recovery_return_completed_v2(&gap, &fresh), "return changed stage");
        check(!dms_recovery_return_completed_v2(&legacy, &terminal) &&
              !dms_recovery_return_completed_v2(&gap, &legacy), "return rejects V1");
        fresh = p; fresh.receipt_id.low += 50UL;
        check(!dms_recovery_same_evidence_v2(&p, &fresh), "receipt ID changed");
        fresh = p; fresh.receipt_size--;
        check(dms_recovery_review_v2(&fresh, &decoded).discovery == DMS_DISC_RECEIPT_INVALID &&
              !decoded.pair.operation, "truncated V2");
        fresh = p; fresh.receipt_size++;
        check(dms_recovery_review_v2(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID,
              "oversized V2");
        fresh = p; fresh.receipt_wire[350] ^= 1;
        check(!dms_recovery_same_evidence_v2(&p, &fresh), "V2 corrupt payload");
        fresh = p; fresh.directory.low += 50UL;
        check(dms_recovery_review_v2(&fresh, NULL).discovery == DMS_DISC_WRONG_DIRECTORY,
              "V2 wrong directory");
        fresh = p; fresh.name[1].object.sha256[0] ^= 1;
        check(!dms_recovery_same_evidence_v2(&p, &fresh), "V2 changed actual original");
        check(!dms_recovery_same_evidence_v2(&p, &p), "V2 same pointer is not reobservation");
        if (op == 2) {
            fresh = p; fresh.receipt_id = r.intent.restore.source.id;
            check(dms_recovery_review_v2(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID,
                  "receipt cannot alias recorded source");
            fresh = p; fresh.receipt_id = r.intent.restore.parent;
            check(dms_recovery_review_v2(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID,
                  "receipt cannot alias recorded source parent");
        }
    }
    check(dms_recovery_review_v2(&legacy, NULL).discovery == DMS_DISC_RECEIPT_INVALID &&
          !dms_recovery_select_pair_v2(&legacy, &selected), "V2 rejects legacy receipt");
}

static void schema3(void)
{
    DmsRecoveryProbe p, fresh, legacy, v2, gap, terminal;
    DmsActivationReceipt pair;
    DmsActivationReceiptV3 r, decoded, changed;
    DmsRecoveryReview review;
    DmsRecoveryPairSelection selected;
    DmsRecoveryState state;
    int op, a, b, c, valid;
    initialize(&legacy, &pair);
    for (op = 1; op <= 2; ++op) {
        memset(&r, 0, sizeof(r));
        r.activation.pair = pair;
        r.activation.pair.operation = (unsigned int)op;
        if (op == 1) r.activation.intent.save.lives = 3U;
        else {
            r.activation.intent.restore.parent = pair.directory;
            r.activation.intent.restore.parent.low += 40UL;
            r.activation.intent.restore.source = pair.stage;
            r.activation.intent.restore.source.id.low += 40UL;
        }
        r.game_directory = pair.directory;
        r.game_directory.low += 50UL;
        r.resource_count = 3U;
        strcpy(r.resource[0].leaf, "DESCENT.HOG");
        strcpy(r.resource[1].leaf, "DESCENT.PIG");
        strcpy(r.resource[2].leaf, "LEVEL01.RDL");
        r.resource[0].present = r.resource[1].present = 1U;
        r.resource[0].object = pair.original;
        r.resource[0].object.id.low += 60UL;
        r.resource[1].object = pair.stage;
        r.resource[1].object.id.low += 60UL;
        p = legacy;
        p.receipt_size = DMS_RECEIPT_V3_SIZE;
        check(dms_receipt_v3_encode(&r, p.receipt_wire, p.receipt_size), "V3 encode");
        gap = terminal = p;
        names(&gap, &r.activation.pair, DMS_REC_ABSENT, DMS_REC_ORIGINAL, DMS_REC_STAGE);
        names(&terminal, &r.activation.pair, DMS_REC_ORIGINAL, DMS_REC_ABSENT, DMS_REC_STAGE);
        for (a = 0; a <= 4; ++a)
            for (b = 0; b <= 4; ++b)
                for (c = 0; c <= 4; ++c) {
                    names(&p, &r.activation.pair, a, b, c);
                    review = dms_recovery_review_v3(&p, &decoded);
                    state = expected(a, b, c);
                    check(review.discovery == DMS_DISC_OBSERVED && review.state == state &&
                          review.offer == DMS_OFFER_NONE && decoded.activation.pair.operation == (unsigned int)op &&
                          decoded.resource_count == 3U &&
                          dms_receipt_object_equal(&decoded.resource[0].object, &r.resource[0].object),
                          "V3 state, decoded manifest and no offer");
                    valid = state == DMS_REC_ORIGINAL_IN_SLOT ||
                            state == DMS_REC_ORIGINAL_IN_BACKUP || state == DMS_REC_STAGE_IN_SLOT;
                    check(dms_recovery_select_pair_v3(&p, &selected) == valid &&
                          (valid ? (selected.operation == (unsigned int)op &&
                            selected.original == (state == DMS_REC_ORIGINAL_IN_SLOT ? DMS_ACT_SLOT : DMS_ACT_BACKUP) &&
                            selected.staged == (state == DMS_REC_STAGE_IN_SLOT ? DMS_ACT_SLOT : DMS_ACT_TEMP))
                           : !selected.operation), "V3 role selection");
                    check(dms_recovery_return_completed_v3(&gap, &p) ==
                          (state == DMS_REC_ORIGINAL_IN_SLOT), "V3 exact return destination");
                    check(dms_recovery_return_completed_v3(&p, &terminal) ==
                          (state == DMS_REC_ORIGINAL_IN_BACKUP), "V3 exact return origin");
                    fresh = p;
                    check(dms_recovery_same_evidence_v3(&p, &fresh) ==
                          (a != DMS_REC_UNKNOWN && b != DMS_REC_UNKNOWN && c != DMS_REC_UNKNOWN),
                          "V3 receipt and object evidence only");
                }
        names(&p, &r.activation.pair, DMS_REC_ABSENT, DMS_REC_ORIGINAL, DMS_REC_STAGE);
        fresh = p;
        check(dms_recovery_review(&p).discovery == DMS_DISC_RECEIPT_INVALID &&
              dms_recovery_review_v2(&p, NULL).discovery == DMS_DISC_RECEIPT_INVALID &&
              !dms_recovery_select_pair(&p, &selected) &&
              !dms_recovery_select_pair_v2(&p, &selected) &&
              !dms_recovery_same_evidence_v2(&p, &fresh) &&
              dms_recovery_confirm(&p, &fresh, DMS_CHOICE_RETURN_ORIGINAL) == DMS_CONFIRM_UNAVAILABLE &&
              !dms_recovery_return_completed_v2(&p, &fresh), "older models cannot use V3 gap");
        changed = r; changed.resource[0].object.sha256[0] ^= 1;
        check(dms_receipt_v3_encode(&changed, fresh.receipt_wire, fresh.receipt_size) &&
              dms_recovery_review_v3(&fresh, NULL).state == DMS_REC_ORIGINAL_IN_BACKUP &&
              !dms_recovery_same_evidence_v3(&p, &fresh), "changed manifest is stale");
        fresh = terminal;
        check(dms_receipt_v3_encode(&changed, fresh.receipt_wire, fresh.receipt_size) &&
              !dms_recovery_return_completed_v3(&gap, &fresh), "V3 return changed manifest");
        changed = r;
        if (op == 1) changed.activation.intent.save.lives++;
        else changed.activation.intent.restore.source.id.low++;
        fresh = terminal;
        check(dms_receipt_v3_encode(&changed, fresh.receipt_wire, fresh.receipt_size) &&
              !dms_recovery_return_completed_v3(&gap, &fresh), "V3 return changed intent");
        fresh = terminal; fresh.receipt_id.low += 50UL;
        check(!dms_recovery_return_completed_v3(&gap, &fresh), "V3 return changed receipt ID");
        fresh = terminal; fresh.directory.low += 50UL;
        check(!dms_recovery_return_completed_v3(&gap, &fresh), "V3 return changed directory");
        fresh = terminal; fresh.name[2].object.sha256[0] ^= 1;
        check(!dms_recovery_return_completed_v3(&gap, &fresh), "V3 return changed Stage");
        fresh = terminal; fresh.name[0].object.id.low += 50UL;
        check(!dms_recovery_return_completed_v3(&gap, &fresh), "V3 return changed Original");
        fresh = terminal; fresh.receipt_wire[400] ^= 1;
        check(!dms_recovery_return_completed_v3(&gap, &fresh), "V3 return corrupt receipt");
        check(!dms_recovery_return_completed_v3(&legacy, &terminal) &&
              !dms_recovery_return_completed_v3(&gap, &legacy) &&
              !dms_recovery_return_completed_v2(&gap, &terminal), "return rejects other schemas");
        fresh = p; fresh.receipt_id = r.game_directory;
        check(dms_recovery_review_v3(&fresh, &decoded).discovery == DMS_DISC_RECEIPT_INVALID &&
              !decoded.activation.pair.operation, "receipt cannot alias game directory");
        for (a = 0; a < 2; ++a) {
            fresh = p; fresh.receipt_id = r.resource[a].object.id;
            check(dms_recovery_review_v3(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID,
                  "receipt cannot alias any present resource");
        }
        fresh = p; fresh.receipt_id = r.activation.pair.stage.id;
        check(dms_recovery_review_v3(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID,
              "receipt cannot alias recorded stage");
        if (op == 2) {
            fresh = p; fresh.receipt_id = r.activation.intent.restore.source.id;
            check(dms_recovery_review_v3(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID,
                  "receipt cannot alias recorded Restore source");
            fresh = p; fresh.receipt_id = r.activation.intent.restore.parent;
            check(dms_recovery_review_v3(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID,
                  "receipt cannot alias recorded Restore parent");
        }
        fresh = p; fresh.receipt_size--;
        check(dms_recovery_review_v3(&fresh, &decoded).discovery == DMS_DISC_RECEIPT_INVALID &&
              !decoded.resource_count, "truncated V3");
        fresh = p; fresh.receipt_size++;
        check(dms_recovery_review_v3(&fresh, NULL).discovery == DMS_DISC_RECEIPT_INVALID, "oversized V3");
        fresh = p; fresh.receipt_wire[850] ^= 1;
        check(!dms_recovery_same_evidence_v3(&p, &fresh), "V3 corrupt manifest");
        fresh = p; fresh.directory.low += 70UL;
        check(dms_recovery_review_v3(&fresh, NULL).discovery == DMS_DISC_WRONG_DIRECTORY,
              "V3 wrong save directory");
        fresh = p; fresh.name[1].object.sha256[0] ^= 1;
        check(!dms_recovery_same_evidence_v3(&p, &fresh), "V3 changed original");
        check(!dms_recovery_same_evidence_v3(&p, &p), "V3 same pointer not fresh evidence");
        v2 = legacy; v2.receipt_size = DMS_RECEIPT_V2_SIZE;
        check(dms_receipt_v2_encode(&r.activation, v2.receipt_wire, v2.receipt_size) &&
              dms_recovery_review_v3(&v2, NULL).discovery == DMS_DISC_RECEIPT_INVALID &&
              !dms_recovery_select_pair_v3(&v2, &selected) &&
              !dms_recovery_return_completed_v3(&v2, &terminal) &&
              !dms_recovery_return_completed_v3(&gap, &v2), "V3 rejects V2");
    }
    check(dms_recovery_review_v3(&legacy, NULL).discovery == DMS_DISC_RECEIPT_INVALID &&
          !dms_recovery_select_pair_v3(&legacy, &selected), "V3 rejects V1");
}

int main(void)
{
    DmsRecoveryProbe p, fresh, shown, independent;
    DmsActivationReceipt r, changed;
    DmsRecoveryReview review;
    DmsRecoveryState state;
    DmsRecoveryPairSelection selection;
    int a, b, c, operation, selected;
    initialize(&p, &r);
    names(&p, &r, DMS_REC_ABSENT, DMS_REC_ORIGINAL, DMS_REC_STAGE);
    shown = p;
    hold(NULL, DMS_DISC_DIRECTORY_UNVERIFIED);
    fresh = p; fresh.directory_verified = 0;
    hold(&fresh, DMS_DISC_DIRECTORY_UNVERIFIED);
    fresh = p; fresh.directory_verified = -1;
    hold(&fresh, DMS_DISC_DIRECTORY_UNVERIFIED);
    fresh = p; fresh.directory.low = 0;
    hold(&fresh, DMS_DISC_DIRECTORY_UNVERIFIED);
    fresh = p; fresh.receipt_lookup = DMS_LOOKUP_ABSENT;
    hold(&fresh, DMS_DISC_NO_RECEIPT);
    fresh = p; fresh.receipt_lookup = DMS_LOOKUP_UNKNOWN;
    hold(&fresh, DMS_DISC_RECEIPT_UNREADABLE);
    fresh = p; fresh.receipt_lookup = (DmsRecoveryLookup)99;
    hold(&fresh, DMS_DISC_RECEIPT_UNREADABLE);
    fresh = p; fresh.receipt_id = p.directory;
    hold(&fresh, DMS_DISC_RECEIPT_UNREADABLE);
    fresh = p; fresh.receipt_id.low = 0;
    hold(&fresh, DMS_DISC_RECEIPT_UNREADABLE);
    fresh = p; fresh.receipt_id.volume++;
    hold(&fresh, DMS_DISC_RECEIPT_UNREADABLE);
    fresh = p; fresh.receipt_size--;
    hold(&fresh, DMS_DISC_RECEIPT_INVALID);
    fresh = p; fresh.receipt_size++;
    hold(&fresh, DMS_DISC_RECEIPT_INVALID);
    fresh = p; fresh.receipt_wire[20] ^= 1;
    hold(&fresh, DMS_DISC_RECEIPT_INVALID);
    fresh = p; fresh.receipt_id = r.original.id;
    hold(&fresh, DMS_DISC_RECEIPT_INVALID);
    fresh = p; fresh.receipt_id = r.stage.id;
    hold(&fresh, DMS_DISC_RECEIPT_INVALID);
    fresh = p; fresh.directory.low += 10;
    hold(&fresh, DMS_DISC_WRONG_DIRECTORY);
    for (a = 0; a < 3; ++a) {
        changed = r; memset(changed.leaf[a], 0, DMS_RECEIPT_LEAF);
        strcpy(changed.leaf[a], "dmsrcv.bin");
        fresh = p;
        check(dms_receipt_encode(&changed, fresh.receipt_wire, DMS_RECEIPT_SIZE),
              "reserved receipt leaf encodes in old codec");
        hold(&fresh, DMS_DISC_RECEIPT_INVALID);
    }
    for (operation = 1; operation <= 2; ++operation) {
        r.operation = (unsigned int)operation;
        check(dms_receipt_encode(&r, p.receipt_wire, DMS_RECEIPT_SIZE), "operation");
        names(&p, &r, DMS_REC_ABSENT, DMS_REC_ORIGINAL, DMS_REC_STAGE);
        shown = p;
        for (a = DMS_REC_ABSENT; a <= DMS_REC_UNKNOWN; ++a)
            for (b = DMS_REC_ABSENT; b <= DMS_REC_UNKNOWN; ++b)
                for (c = DMS_REC_ABSENT; c <= DMS_REC_UNKNOWN; ++c) {
                    fresh = p; names(&fresh, &r, a, b, c);
                    state = expected(a, b, c);
                    review = dms_recovery_review(&fresh);
                    check(review.discovery == DMS_DISC_OBSERVED &&
                          review.state == state &&
                          review.observed[0] == (DmsRecoveryObservation)a &&
                          review.observed[1] == (DmsRecoveryObservation)b &&
                          review.observed[2] == (DmsRecoveryObservation)c,
                          "observed state integration");
                    selected = dms_recovery_select_pair(&fresh, &selection);
                    if (state == DMS_REC_ORIGINAL_IN_SLOT ||
                        state == DMS_REC_ORIGINAL_IN_BACKUP ||
                        state == DMS_REC_STAGE_IN_SLOT)
                        check(selected && selection.operation == (unsigned int)operation &&
                              selection.original == (state == DMS_REC_ORIGINAL_IN_SLOT ?
                                  DMS_ACT_SLOT : DMS_ACT_BACKUP) &&
                              selection.staged == (state == DMS_REC_STAGE_IN_SLOT ?
                                  DMS_ACT_SLOT : DMS_ACT_TEMP),
                              "receipt-derived pair and operation");
                    else
                        check(!selected && !selection.operation, "other state has no pair");
                    check(review.offer == (state == DMS_REC_ORIGINAL_IN_BACKUP ?
                          DMS_OFFER_RETURN_ORIGINAL : DMS_OFFER_NONE), "only gap offers return");
                    check(dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
                          (state == DMS_REC_ORIGINAL_IN_BACKUP ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_STALE),
                          "confirmation against fresh namespace");
                    independent = fresh;
                    check(dms_recovery_confirm(&fresh, &independent, DMS_CHOICE_RETURN_ORIGINAL) ==
                          (state == DMS_REC_ORIGINAL_IN_BACKUP ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_UNAVAILABLE),
                          "no confirmation without eligible shown offer");
                    check(dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_CANCEL) ==
                          DMS_CONFIRM_CANCELLED, "cancel is final");
                }
    }
    check(dms_recovery_confirm(&shown, &shown, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "cannot pass same snapshot by address");
    fresh = shown; fresh.receipt_id.low += 10;
    check(dms_recovery_review(&fresh).offer == DMS_OFFER_RETURN_ORIGINAL &&
          dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "identical receipt bytes but different receipt ID");
    fresh = shown; changed = r; changed.operation = 1;
    check(dms_receipt_encode(&changed, fresh.receipt_wire, DMS_RECEIPT_SIZE) &&
          dms_recovery_review(&fresh).offer == DMS_OFFER_RETURN_ORIGINAL &&
          dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "valid changed intent, same namespace");
    fresh = shown; changed = r; changed.directory.low += 20;
    fresh.directory = changed.directory;
    check(dms_receipt_encode(&changed, fresh.receipt_wire, DMS_RECEIPT_SIZE) &&
          dms_recovery_review(&fresh).offer == DMS_OFFER_RETURN_ORIGINAL &&
          dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "matching receipt in different directory");
    fresh = shown; changed = r; changed.original.sha256[0] ^= 1;
    fresh.name[1].object = changed.original;
    check(dms_receipt_encode(&changed, fresh.receipt_wire, DMS_RECEIPT_SIZE) &&
          dms_recovery_review(&fresh).offer == DMS_OFFER_RETURN_ORIGINAL &&
          dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "rewritten receipt agrees with changed backup but not shown evidence");
    fresh = shown; fresh.name[1].object.sha256[0] ^= 1;
    check(dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "same ID changed bytes");
    fresh = shown; fresh.name[2].object.id.low += 20;
    check(dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "same stage bytes different ID");
    fresh = shown; fresh.name[1].object.id = shown.receipt_id;
    check(dms_recovery_review(&fresh).state == DMS_REC_UNRESOLVED, "receipt aliases candidate");
    fresh = shown; fresh.name[1].lookup = (DmsRecoveryLookup)99;
    check(dms_recovery_review(&fresh).state == DMS_REC_UNRESOLVED, "unknown lookup value");
    fresh = shown; fresh.receipt_lookup = DMS_LOOKUP_ABSENT;
    check(dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "receipt disappeared");
    check(dms_recovery_confirm(&shown, NULL, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "null fresh evidence");
    check(dms_recovery_confirm(NULL, &shown, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_UNAVAILABLE, "null shown evidence");
    check(dms_recovery_confirm(&shown, &shown, (DmsRecoveryChoice)99) ==
          DMS_CONFIRM_UNAVAILABLE, "unknown user action");
    check(dms_recovery_confirm(NULL, NULL, DMS_CHOICE_CANCEL) ==
          DMS_CONFIRM_CANCELLED, "cancel needs no evidence");
    schema2();
    schema3();
    printf("Recovery discovery and confirmation: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
