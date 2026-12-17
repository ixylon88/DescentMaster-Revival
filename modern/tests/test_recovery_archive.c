#include <stdio.h>
#include <string.h>
#include "../platform/dms_recovery_archive.h"

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static void fixture(DmsArchiveProbe *p, DmsActivationReceipt *r)
{
    memset(p, 0, sizeof(*p));
    memset(r, 0, sizeof(*r));
    p->recovery.directory_verified = 1;
    p->recovery.directory.volume = p->recovery.receipt_id.volume = 7;
    p->recovery.directory.low = 1; p->recovery.receipt_id.low = 2;
    p->recovery.receipt_lookup = DMS_LOOKUP_OBJECT;
    p->recovery.receipt_size = DMS_RECEIPT_SIZE;
    p->destination = DMS_LOOKUP_ABSENT;
    p->validation = DMS_ARCHIVE_VALIDATED;
    r->operation = 1;
    strcpy(r->leaf[0], "slot.sg0");
    strcpy(r->leaf[1], "slot.bak");
    strcpy(r->leaf[2], "slot.tmp");
    r->directory = p->recovery.directory;
    r->original.id.volume = r->stage.id.volume = 7;
    r->original.id.low = 3; r->stage.id.low = 4;
    r->original.size_low = r->stage.size_low = 1;
    memset(r->original.sha256, 0xa3, DMS_RECEIPT_DIGEST);
    memset(r->stage.sha256, 0xa4, DMS_RECEIPT_DIGEST);
    check(dms_receipt_encode(r, p->recovery.receipt_wire, DMS_RECEIPT_SIZE), "encode fixture");
}

static void candidate(DmsRecoveryCandidate *c, const DmsActivationReceipt *r, int obs)
{
    memset(c, 0, sizeof(*c));
    if (obs == DMS_REC_ABSENT) c->lookup = DMS_LOOKUP_ABSENT;
    else if (obs == DMS_REC_UNKNOWN) c->lookup = DMS_LOOKUP_UNKNOWN;
    else {
        c->lookup = DMS_LOOKUP_OBJECT;
        c->object = obs == DMS_REC_STAGE ? r->stage : r->original;
        if (obs == DMS_REC_OTHER) c->object.id.low = 5;
    }
}

static void names(DmsArchiveProbe *p, const DmsActivationReceipt *r, int a, int b, int c)
{
    candidate(&p->recovery.name[0], r, a);
    candidate(&p->recovery.name[1], r, b);
    candidate(&p->recovery.name[2], r, c);
}

static void schema2(void)
{
    DmsArchiveProbe p, shown, fresh;
    DmsArchiveAfter after;
    DmsActivationReceipt r;
    DmsActivationReceiptV2 v2, changed;
    DmsArchiveOffer expected;
    DmsArchiveChoice choice;
    int op, a, b, c, validation, destination, terminal;
    fixture(&p, &r);
    check(dms_recovery_archive_offer_v2(&p) == DMS_ARCHIVE_NONE,
          "explicit V2 rejects V1");
    p.recovery.receipt_size = DMS_RECEIPT_V2_SIZE;
    for (op = 1; op <= 2; ++op) {
        memset(&v2, 0, sizeof(v2));
        v2.pair = r;
        v2.pair.operation = (unsigned int)op;
        if (op == 1) v2.intent.save.lives = 3U;
        else {
            v2.intent.restore.parent = r.directory;
            v2.intent.restore.parent.low += 40UL;
            v2.intent.restore.source = r.stage;
            v2.intent.restore.source.id.low += 40UL;
        }
        check(dms_receipt_v2_encode(&v2, p.recovery.receipt_wire, p.recovery.receipt_size),
              "V2 encode");
        for (a = DMS_REC_ABSENT; a <= DMS_REC_UNKNOWN; ++a)
            for (b = DMS_REC_ABSENT; b <= DMS_REC_UNKNOWN; ++b)
                for (c = DMS_REC_ABSENT; c <= DMS_REC_UNKNOWN; ++c)
                    for (validation = 0; validation <= 1; ++validation)
                        for (destination = DMS_LOOKUP_UNKNOWN; destination <= DMS_LOOKUP_OBJECT; ++destination) {
                            names(&p, &r, a, b, c);
                            p.validation = (DmsArchiveValidation)validation;
                            p.destination = (DmsRecoveryLookup)destination;
                            expected = DMS_ARCHIVE_NONE;
                            if (validation == 1 && destination == DMS_LOOKUP_ABSENT) {
                                if (a == DMS_REC_ORIGINAL && b == DMS_REC_ABSENT && c == DMS_REC_STAGE)
                                    expected = DMS_ARCHIVE_KEEP_ORIGINAL;
                                if (a == DMS_REC_STAGE && b == DMS_REC_ORIGINAL && c == DMS_REC_ABSENT)
                                    expected = DMS_ARCHIVE_KEEP_STAGE;
                            }
                            check(dms_recovery_archive_offer_v2(&p) == expected,
                                  "V2 archive terminal truth table");
                            fresh = p;
                            for (choice = DMS_ARCHIVE_ACCEPT_ORIGINAL; choice <= DMS_ARCHIVE_ACCEPT_STAGE;
                                 choice = (DmsArchiveChoice)(choice + 1))
                                check(dms_recovery_archive_confirm_v2(&p, &fresh, choice) ==
                                      ((int)choice == (int)expected ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_UNAVAILABLE),
                                      "V2 explicit terminal choice");
                            check(dms_recovery_archive_confirm_v2(&p, &fresh, DMS_ARCHIVE_CANCEL) ==
                                  DMS_CONFIRM_CANCELLED, "V2 cancel");
                        }
        for (terminal = 1; terminal <= 2; ++terminal) {
            p.validation = DMS_ARCHIVE_VALIDATED;
            p.destination = DMS_LOOKUP_ABSENT;
            if (terminal == 1) names(&p, &r, DMS_REC_ORIGINAL, DMS_REC_ABSENT, DMS_REC_STAGE);
            else names(&p, &r, DMS_REC_STAGE, DMS_REC_ORIGINAL, DMS_REC_ABSENT);
            choice = (DmsArchiveChoice)terminal;
            shown = p;
            fresh = shown; fresh.number++;
            check(dms_recovery_archive_confirm_v2(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V2 archive number cannot change");
            fresh = shown; fresh.destination = DMS_LOOKUP_OBJECT;
            check(dms_recovery_archive_confirm_v2(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V2 collision stale");
            fresh = shown; fresh.recovery.receipt_id.low++;
            check(dms_recovery_archive_confirm_v2(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V2 receipt replacement");
            fresh = shown; changed = v2;
            if (op == 1) ++changed.intent.save.lives;
            else ++changed.intent.restore.source.id.low;
            check(dms_receipt_v2_encode(&changed, fresh.recovery.receipt_wire, fresh.recovery.receipt_size),
                  "V2 changed valid intent encodes");
            check(dms_recovery_archive_confirm_v2(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V2 valid changed intent stale");
            fresh = shown;
            for (a = 0; a < 3; ++a) {
                changed = v2;
                strcpy(changed.pair.leaf[a], "dmsr0000.rcv");
                check(dms_receipt_v2_encode(&changed, fresh.recovery.receipt_wire, fresh.recovery.receipt_size),
                      "V2 alias encodes");
                check(dms_recovery_archive_offer_v2(&fresh) == DMS_ARCHIVE_NONE,
                      "V2 case-insensitive archive alias holds");
            }
            check(dms_recovery_archive_confirm_v2(&shown, &shown, choice) == DMS_CONFIRM_STALE,
                  "V2 same snapshot refused");
            memset(&after, 0, sizeof(after));
            after.archived = shown.recovery;
            after.number = shown.number;
            after.active = DMS_LOOKUP_ABSENT;
            check(dms_recovery_archive_completed_v2(&shown, &after),
                  "V2 model completion: unchanged receipt and names");
            check(!dms_recovery_archive_completed(&shown, &after), "V1 completion rejects V2");
            after.active = DMS_LOOKUP_UNKNOWN;
            check(!dms_recovery_archive_completed_v2(&shown, &after), "V2 active unknown");
            after.active = DMS_LOOKUP_OBJECT;
            check(!dms_recovery_archive_completed_v2(&shown, &after), "V2 active occupied");
            after.active = DMS_LOOKUP_ABSENT; ++after.number;
            check(!dms_recovery_archive_completed_v2(&shown, &after), "V2 wrong archive number");
            after.number = shown.number; ++after.archived.receipt_id.low;
            check(!dms_recovery_archive_completed_v2(&shown, &after), "V2 wrong archived object");
            after.archived = shown.recovery; after.archived.receipt_wire[320] ^= 1;
            check(!dms_recovery_archive_completed_v2(&shown, &after), "V2 changed archived bytes");
            after.archived = shown.recovery; after.archived.name[0].object.sha256[0] ^= 1;
            check(!dms_recovery_archive_completed_v2(&shown, &after), "V2 changed terminal object");
        }
    }
}

static void schema3(void)
{
    DmsArchiveProbe p, shown, fresh, older;
    DmsActivationReceipt r;
    DmsArchiveAfter after;
    DmsActivationReceiptV3 v3, changed;
    DmsArchiveOffer expected;
    DmsArchiveChoice choice;
    int op, a, b, c, validation, destination, terminal;
    fixture(&p, &r);
    check(dms_recovery_archive_offer_v3(&p) == DMS_ARCHIVE_NONE,
          "V3 rejects V1");
    for (op = 1; op <= 2; ++op) {
        memset(&v3, 0, sizeof(v3));
        v3.activation.pair = r;
        v3.activation.pair.operation = (unsigned int)op;
        if (op == 1) v3.activation.intent.save.lives = 3U;
        else {
            v3.activation.intent.restore.parent = r.directory;
            v3.activation.intent.restore.parent.low += 40UL;
            v3.activation.intent.restore.source = r.stage;
            v3.activation.intent.restore.source.id.low += 40UL;
        }
        v3.game_directory = r.directory;
        v3.game_directory.low += 50UL;
        v3.resource_count = 3U;
        strcpy(v3.resource[0].leaf, "DESCENT.HOG");
        strcpy(v3.resource[1].leaf, "DESCENT.PIG");
        strcpy(v3.resource[2].leaf, "LEVEL01.RDL");
        v3.resource[0].present = v3.resource[1].present = 1U;
        v3.resource[0].object = r.original;
        v3.resource[0].object.id.low += 60UL;
        v3.resource[1].object = r.stage;
        v3.resource[1].object.id.low += 60UL;
        p.recovery.receipt_size = DMS_RECEIPT_V3_SIZE;
        check(dms_receipt_v3_encode(&v3, p.recovery.receipt_wire, p.recovery.receipt_size),
              "V3 archive encode");
        for (a = DMS_REC_ABSENT; a <= DMS_REC_UNKNOWN; ++a)
            for (b = DMS_REC_ABSENT; b <= DMS_REC_UNKNOWN; ++b)
                for (c = DMS_REC_ABSENT; c <= DMS_REC_UNKNOWN; ++c)
                    for (validation = 0; validation <= 1; ++validation)
                        for (destination = DMS_LOOKUP_UNKNOWN; destination <= DMS_LOOKUP_OBJECT; ++destination) {
                            names(&p, &r, a, b, c);
                            p.validation = (DmsArchiveValidation)validation;
                            p.destination = (DmsRecoveryLookup)destination;
                            expected = DMS_ARCHIVE_NONE;
                            if (validation == 1 && destination == DMS_LOOKUP_ABSENT) {
                                if (a == DMS_REC_ORIGINAL && b == DMS_REC_ABSENT && c == DMS_REC_STAGE)
                                    expected = DMS_ARCHIVE_KEEP_ORIGINAL;
                                if (a == DMS_REC_STAGE && b == DMS_REC_ORIGINAL && c == DMS_REC_ABSENT)
                                    expected = DMS_ARCHIVE_KEEP_STAGE;
                            }
                            check(dms_recovery_archive_offer_v3(&p) == expected,
                                  "V3 terminal truth table");
                            memset(&after, 0, sizeof(after));
                            after.archived = p.recovery;
                            after.number = p.number;
                            after.active = DMS_LOOKUP_ABSENT;
                            check(dms_recovery_archive_completed_v3(&p, &after) ==
                                  (expected != DMS_ARCHIVE_NONE),
                                  "V3 completion requires terminal validated pre-state");
                            fresh = p;
                            for (choice = DMS_ARCHIVE_ACCEPT_ORIGINAL; choice <= DMS_ARCHIVE_ACCEPT_STAGE;
                                 choice = (DmsArchiveChoice)(choice + 1))
                                check(dms_recovery_archive_confirm_v3(&p, &fresh, choice) ==
                                      ((int)choice == (int)expected ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_UNAVAILABLE),
                                      "V3 explicit terminal choice");
                            check(dms_recovery_archive_confirm_v3(&p, &fresh, DMS_ARCHIVE_CANCEL) ==
                                  DMS_CONFIRM_CANCELLED, "V3 cancel");
                        }
        for (terminal = 1; terminal <= 2; ++terminal) {
            p.validation = DMS_ARCHIVE_VALIDATED;
            p.destination = DMS_LOOKUP_ABSENT;
            if (terminal == 1) names(&p, &r, DMS_REC_ORIGINAL, DMS_REC_ABSENT, DMS_REC_STAGE);
            else names(&p, &r, DMS_REC_STAGE, DMS_REC_ORIGINAL, DMS_REC_ABSENT);
            shown = p;
            choice = (DmsArchiveChoice)terminal;
            check(dms_recovery_archive_offer(&shown) == DMS_ARCHIVE_NONE &&
                  dms_recovery_archive_offer_v2(&shown) == DMS_ARCHIVE_NONE,
                  "older archive models reject V3");
            older = shown;
            older.recovery.receipt_size = DMS_RECEIPT_V2_SIZE;
            check(dms_receipt_v2_encode(&v3.activation, older.recovery.receipt_wire,
                    older.recovery.receipt_size), "V2 counterpart encodes");
            check(dms_recovery_archive_offer_v3(&older) == DMS_ARCHIVE_NONE &&
                  dms_recovery_archive_confirm_v3(&shown, &older, choice) == DMS_CONFIRM_STALE,
                  "V3 rejects V2 counterpart");
            fresh = shown; fresh.number++;
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 fixed target number");
            fresh = shown; fresh.number = DMS_ARCHIVE_COUNT;
            check(dms_recovery_archive_offer_v3(&fresh) == DMS_ARCHIVE_NONE, "V3 bounded namespace");
            fresh = shown; fresh.destination = DMS_LOOKUP_OBJECT;
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 archive collision");
            fresh = shown; fresh.destination = DMS_LOOKUP_UNKNOWN;
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 unknown archive destination");
            fresh = shown; fresh.validation = DMS_ARCHIVE_NOT_VALIDATED;
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 missing fresh validation");
            fresh = shown; fresh.recovery.receipt_id.low++;
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 receipt replacement");
            fresh = shown; fresh.recovery.name[0].object.sha256[0] ^= 1;
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 changed slot fingerprint");
            fresh = shown; changed = v3;
            changed.resource[0].object.sha256[0] ^= 1;
            check(dms_receipt_v3_encode(&changed, fresh.recovery.receipt_wire, fresh.recovery.receipt_size),
                  "V3 changed manifest encodes");
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 coherent manifest change stale");
            fresh = shown; changed = v3; changed.game_directory.low++;
            check(dms_receipt_v3_encode(&changed, fresh.recovery.receipt_wire, fresh.recovery.receipt_size),
                  "V3 changed installation encodes");
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 game directory change stale");
            fresh = shown; changed = v3;
            if (op == 1) ++changed.activation.intent.save.lives;
            else ++changed.activation.intent.restore.source.id.low;
            check(dms_receipt_v3_encode(&changed, fresh.recovery.receipt_wire, fresh.recovery.receipt_size),
                  "V3 changed intent encodes");
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 changed intent stale");
            for (a = 0; a < 3; ++a) {
                fresh = shown; changed = v3;
                memset(changed.activation.pair.leaf[a], 0, DMS_RECEIPT_LEAF);
                strcpy(changed.activation.pair.leaf[a], "dmsr0000.rcv");
                check(dms_receipt_v3_encode(&changed, fresh.recovery.receipt_wire, fresh.recovery.receipt_size),
                      "V3 alias encodes");
                check(dms_recovery_archive_offer_v3(&fresh) == DMS_ARCHIVE_NONE,
                      "V3 case-insensitive archive alias holds");
            }
            fresh = shown; fresh.recovery.receipt_wire[400] ^= 1;
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, choice) == DMS_CONFIRM_STALE,
                  "V3 corrupt wire");
            check(dms_recovery_archive_confirm_v3(&shown, &shown, choice) == DMS_CONFIRM_STALE,
                  "V3 same snapshot refused");
            check(dms_recovery_archive_confirm_v3(&shown, NULL, choice) == DMS_CONFIRM_STALE &&
                  dms_recovery_archive_confirm_v3(NULL, &shown, choice) == DMS_CONFIRM_UNAVAILABLE,
                  "V3 no fresh / no shown");
            check(dms_recovery_archive_confirm_v3(&shown, &fresh, (DmsArchiveChoice)99) ==
                  DMS_CONFIRM_UNAVAILABLE, "V3 unknown choice");
            memset(&after, 0, sizeof(after));
            after.archived = shown.recovery;
            after.active = DMS_LOOKUP_ABSENT;
            after.number = shown.number;
            check(dms_recovery_archive_completed_v3(&shown, &after),
                  "V3 identical receipt at selected archive");
            check(!dms_recovery_archive_completed(&shown, &after) &&
                  !dms_recovery_archive_completed_v2(&shown, &after),
                  "older completion models reject V3");
            check(!dms_recovery_archive_completed_v3(&older, &after), "V3 rejects V2 before");
            after.archived = older.recovery;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 rejects V2 after");
            after.archived = shown.recovery;
            after.active = DMS_LOOKUP_UNKNOWN;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 active unknown");
            after.active = DMS_LOOKUP_OBJECT;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 active occupied");
            after.active = DMS_LOOKUP_ABSENT; ++after.number;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 wrong archive leaf");
            after.number = shown.number; ++after.archived.receipt_id.low;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 wrong archived identity");
            after.archived = shown.recovery; after.archived.directory.low++;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 changed directory");
            after.archived = shown.recovery; after.archived.receipt_wire[800] ^= 1;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 corrupted archived receipt");
            after.archived = shown.recovery; changed = v3;
            changed.resource[0].object.sha256[0] ^= 1;
            check(dms_receipt_v3_encode(&changed, after.archived.receipt_wire, after.archived.receipt_size),
                  "V3 valid rewritten archived manifest encodes");
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 changed manifest");
            after.archived = shown.recovery;
            after.archived.receipt_lookup = DMS_LOOKUP_ABSENT;
            check(!dms_recovery_archive_completed_v3(&shown, &after), "V3 archive absent");
            check(!dms_recovery_archive_completed_v3(&shown, NULL), "V3 no post evidence");
            for (a = DMS_REC_ABSENT; a <= DMS_REC_UNKNOWN; ++a)
                for (b = DMS_REC_ABSENT; b <= DMS_REC_UNKNOWN; ++b)
                    for (c = DMS_REC_ABSENT; c <= DMS_REC_UNKNOWN; ++c) {
                        fresh = shown;
                        names(&fresh, &r, a, b, c);
                        after.archived = fresh.recovery;
                        check(dms_recovery_archive_completed_v3(&shown, &after) ==
                            (terminal == 1 ?
                              a == DMS_REC_ORIGINAL && b == DMS_REC_ABSENT && c == DMS_REC_STAGE :
                              a == DMS_REC_STAGE && b == DMS_REC_ORIGINAL && c == DMS_REC_ABSENT),
                            "V3 all terminal role changes rejected");
                    }
        }
    }
}

int main(void)
{
    DmsArchiveProbe p, fresh, shown;
    DmsArchiveAfter after;
    DmsActivationReceipt r, changed;
    DmsActivationReceiptV2 v2;
    DmsArchiveOffer expect;
    DmsArchiveChoice choice;
    int a, b, c, validation, destination, op;
    unsigned int n;
    char leaf[DMS_ARCHIVE_LEAF_SIZE], expected[DMS_ARCHIVE_LEAF_SIZE];
    fixture(&p, &r);
    for (n = 0; n < DMS_ARCHIVE_COUNT; ++n) {
        sprintf(expected, "DMSR%04u.RCV", n);
        check(dms_recovery_archive_leaf(n, leaf) && !strcmp(leaf, expected),
              "canonical 8.3 archive leaf");
    }
    strcpy(leaf, "UNCHANGED");
    check(!dms_recovery_archive_leaf(DMS_ARCHIVE_COUNT, leaf) &&
          !strcmp(leaf, "UNCHANGED"), "exhausted namespace leaves output unchanged");
    check(!dms_recovery_archive_leaf(0, NULL), "null output");
    for (op = 1; op <= 2; ++op) {
        r.operation = (unsigned int)op;
        check(dms_receipt_encode(&r, p.recovery.receipt_wire, DMS_RECEIPT_SIZE), "operation");
        for (a = DMS_REC_ABSENT; a <= DMS_REC_UNKNOWN; ++a)
            for (b = DMS_REC_ABSENT; b <= DMS_REC_UNKNOWN; ++b)
                for (c = DMS_REC_ABSENT; c <= DMS_REC_UNKNOWN; ++c)
                    for (validation = 0; validation <= 1; ++validation)
                        for (destination = DMS_LOOKUP_UNKNOWN; destination <= DMS_LOOKUP_OBJECT; ++destination) {
                            names(&p, &r, a, b, c);
                            p.validation = (DmsArchiveValidation)validation;
                            p.destination = (DmsRecoveryLookup)destination;
                            expect = DMS_ARCHIVE_NONE;
                            if (validation == 1 && destination == DMS_LOOKUP_ABSENT) {
                                if (a == DMS_REC_ORIGINAL && b == DMS_REC_ABSENT && c == DMS_REC_STAGE)
                                    expect = DMS_ARCHIVE_KEEP_ORIGINAL;
                                if (a == DMS_REC_STAGE && b == DMS_REC_ORIGINAL && c == DMS_REC_ABSENT)
                                    expect = DMS_ARCHIVE_KEEP_STAGE;
                            }
                            check(dms_recovery_archive_offer(&p) == expect, "archive offer truth table");
                            fresh = p;
                            for (choice = DMS_ARCHIVE_ACCEPT_ORIGINAL; choice <= DMS_ARCHIVE_ACCEPT_STAGE;
                                 choice = (DmsArchiveChoice)(choice + 1))
                                check(dms_recovery_archive_confirm(&p, &fresh, choice) ==
                                      ((int)choice == (int)expect ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_UNAVAILABLE),
                                      "explicit choice must match terminal offer");
                            check(dms_recovery_archive_confirm(&p, &fresh, DMS_ARCHIVE_CANCEL) ==
                                  DMS_CONFIRM_CANCELLED, "cancel all states");
                        }
    }
    p.destination = DMS_LOOKUP_ABSENT; p.validation = DMS_ARCHIVE_VALIDATED;
    names(&p, &r, DMS_REC_ORIGINAL, DMS_REC_ABSENT, DMS_REC_STAGE);
    shown = p;
    fresh = shown; fresh.number++;
    check(dms_recovery_archive_offer(&fresh) == DMS_ARCHIVE_KEEP_ORIGINAL &&
          dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "destination selection cannot silently change");
    fresh = shown; fresh.destination = DMS_LOOKUP_OBJECT;
    check(dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "new archive collision");
    fresh = shown; fresh.destination = DMS_LOOKUP_UNKNOWN;
    check(dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "unknown archive destination");
    fresh = shown; fresh.validation = DMS_ARCHIVE_NOT_VALIDATED;
    check(dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "validation not repeated");
    fresh = shown; fresh.recovery.receipt_id.low += 10;
    check(dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "receipt ID changed with same bytes");
    fresh = shown; fresh.recovery.name[2].object.sha256[0] ^= 1;
    check(dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "stage changed");
    fresh = shown; names(&fresh, &r, DMS_REC_STAGE, DMS_REC_ORIGINAL, DMS_REC_ABSENT);
    check(dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "terminal disposition changed");
    fresh = shown; fresh.recovery.receipt_lookup = DMS_LOOKUP_ABSENT;
    check(dms_recovery_archive_confirm(&shown, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "active receipt disappeared");
    check(dms_recovery_archive_confirm(&shown, &shown, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "same snapshot pointer refused");
    check(dms_recovery_archive_confirm(&shown, NULL, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_STALE,
          "no fresh evidence");
    check(dms_recovery_archive_confirm(NULL, &shown, DMS_ARCHIVE_ACCEPT_ORIGINAL) == DMS_CONFIRM_UNAVAILABLE,
          "no displayed offer");
    check(dms_recovery_archive_confirm(&shown, &shown, (DmsArchiveChoice)99) == DMS_CONFIRM_UNAVAILABLE,
          "invalid choice");
    for (a = 0; a < 3; ++a) {
        changed = r; memset(changed.leaf[a], 0, DMS_RECEIPT_LEAF);
        strcpy(changed.leaf[a], "dmsr0000.rcv");
        fresh = shown;
        check(dms_receipt_encode(&changed, fresh.recovery.receipt_wire, DMS_RECEIPT_SIZE),
              "conflicting leaf encodes");
        check(dms_recovery_archive_offer(&fresh) == DMS_ARCHIVE_NONE,
              "archive destination aliases recorded leaf");
    }
    fresh = shown; fresh.number = DMS_ARCHIVE_COUNT;
    check(dms_recovery_archive_offer(&fresh) == DMS_ARCHIVE_NONE, "exhausted numbering");
    fresh = shown; fresh.validation = (DmsArchiveValidation)99;
    check(dms_recovery_archive_offer(&fresh) == DMS_ARCHIVE_NONE, "invalid validation flag");
    memset(&after, 0, sizeof(after));
    after.archived = shown.recovery; after.number = shown.number; after.active = DMS_LOOKUP_ABSENT;
    check(dms_recovery_archive_completed(&shown, &after), "same receipt and terminal files at selected archive");
    after.active = DMS_LOOKUP_OBJECT;
    check(!dms_recovery_archive_completed(&shown, &after), "new active intent holds completion");
    after.active = DMS_LOOKUP_UNKNOWN;
    check(!dms_recovery_archive_completed(&shown, &after), "unknown active intent");
    after.active = DMS_LOOKUP_ABSENT; after.number++;
    check(!dms_recovery_archive_completed(&shown, &after), "wrong archive name");
    after.number = shown.number; after.archived.receipt_id.low++;
    check(!dms_recovery_archive_completed(&shown, &after), "same archival bytes different object");
    after.archived = shown.recovery; after.archived.name[0].object.sha256[0] ^= 1;
    check(!dms_recovery_archive_completed(&shown, &after), "terminal slot changed");
    after.archived = shown.recovery; after.archived.receipt_wire[20] ^= 1;
    check(!dms_recovery_archive_completed(&shown, &after), "archived receipt damaged");
    after.archived = shown.recovery; after.archived.receipt_lookup = DMS_LOOKUP_ABSENT;
    check(!dms_recovery_archive_completed(&shown, &after), "archive missing");
    check(!dms_recovery_archive_completed(NULL, &after) &&
          !dms_recovery_archive_completed(&shown, NULL), "missing evidence");
    fixture(&p, &r);
    memset(&v2, 0, sizeof(v2));
    v2.pair = r;
    p.recovery.receipt_size = DMS_RECEIPT_V2_SIZE;
    check(dms_receipt_v2_encode(&v2, p.recovery.receipt_wire, p.recovery.receipt_size),
          "V2 archive exclusion fixture");
    names(&p, &r, DMS_REC_ORIGINAL, DMS_REC_ABSENT, DMS_REC_STAGE);
    fresh = p;
    check(dms_recovery_archive_offer(&p) == DMS_ARCHIVE_NONE &&
          dms_recovery_archive_confirm(&p, &fresh, DMS_ARCHIVE_ACCEPT_ORIGINAL) ==
              DMS_CONFIRM_UNAVAILABLE, "legacy archive must reject V2 original terminal");
    names(&p, &r, DMS_REC_STAGE, DMS_REC_ORIGINAL, DMS_REC_ABSENT);
    fresh = p;
    check(dms_recovery_archive_offer(&p) == DMS_ARCHIVE_NONE &&
          dms_recovery_archive_confirm(&p, &fresh, DMS_ARCHIVE_ACCEPT_STAGE) ==
              DMS_CONFIRM_UNAVAILABLE, "legacy archive must reject V2 stage terminal");
    schema2();
    schema3();
    printf("Recovery archive: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
