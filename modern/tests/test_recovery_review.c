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
    check(dms_receipt_encode(r, p->receipt_wire, sizeof(p->receipt_wire)), "encode fixture");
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
        check(dms_receipt_encode(&changed, fresh.receipt_wire, sizeof(fresh.receipt_wire)),
              "reserved receipt leaf encodes in old codec");
        hold(&fresh, DMS_DISC_RECEIPT_INVALID);
    }
    for (operation = 1; operation <= 2; ++operation) {
        r.operation = (unsigned int)operation;
        check(dms_receipt_encode(&r, p.receipt_wire, sizeof(p.receipt_wire)), "operation");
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
    check(dms_receipt_encode(&changed, fresh.receipt_wire, sizeof(fresh.receipt_wire)) &&
          dms_recovery_review(&fresh).offer == DMS_OFFER_RETURN_ORIGINAL &&
          dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "valid changed intent, same namespace");
    fresh = shown; changed = r; changed.directory.low += 20;
    fresh.directory = changed.directory;
    check(dms_receipt_encode(&changed, fresh.receipt_wire, sizeof(fresh.receipt_wire)) &&
          dms_recovery_review(&fresh).offer == DMS_OFFER_RETURN_ORIGINAL &&
          dms_recovery_confirm(&shown, &fresh, DMS_CHOICE_RETURN_ORIGINAL) ==
          DMS_CONFIRM_STALE, "matching receipt in different directory");
    fresh = shown; changed = r; changed.original.sha256[0] ^= 1;
    fresh.name[1].object = changed.original;
    check(dms_receipt_encode(&changed, fresh.receipt_wire, sizeof(fresh.receipt_wire)) &&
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
    printf("Recovery discovery and confirmation: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
