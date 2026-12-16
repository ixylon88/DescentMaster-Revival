#include "../core/dms_d1_position_policy.h"
#include <stdio.h>
#include <string.h>

static int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

int main(void)
{
    DmsD1StructureReport s;
    DmsD1PositionReport p;
    DmsD1LocationReport l;
    unsigned int status;
    memset(&s, 0, sizeof(s));
    memset(&p, 0, sizeof(p));
    memset(&l, 0, sizeof(l));
    s.section = "end of file";
    s.offset = 111000UL;
    p.objects = 2U;
    p.ai_points = 2U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_ACCEPTED, "inside");
    p.ai_points = 0U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_ACCEPTED, "no active AI");
    p.ai_points = 2U;
    p.objects_outside = l.objects_alternative = 1U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_HOLD_ALTERNATIVE, "object alternative");
    p.objects_outside = l.objects_alternative = 0U;
    p.ai_outside = l.ai_alternative = 1U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_HOLD_ALTERNATIVE, "AI alternative");
    l.ai_portal_witness = 1U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_ACCEPTED, "exact AI portal");
    p.ai_outside = l.ai_alternative = 2U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_HOLD_ALTERNATIVE, "partial witness coverage");
    p.ai_outside = l.ai_alternative = 1U;
    l.objects_alternative = p.objects_outside = 1U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_HOLD_ALTERNATIVE, "object alternative with exact AI portal");
    l.objects_alternative = p.objects_outside = 0U;
    l.ai_portal_witness = 2U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "witness exceeds raw alternatives");
    l.ai_portal_witness = 0U;
    l.ai_alternative = 0U; l.ai_unmatched = 1U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_HOLD_UNMATCHED, "AI unmatched");
    p.ai_outside = l.ai_unmatched = 0U;
    p.objects_outside = l.objects_unmatched = 1U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_HOLD_UNMATCHED, "object unmatched");
    p.ai_outside = l.ai_alternative = 1U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_HOLD_UNMATCHED, "mixed priority");
    memset(&l, 0, sizeof(l));
    p.objects_outside = p.ai_outside = 0U;
    for (status = 1U; status <= (unsigned int)DMS_D1_STRUCTURE_SETTINGS; ++status)
        check(dms_d1_position_decision((DmsD1StructureStatus)status, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "parser failure dominates clean counts");
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, NULL, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "missing structure");
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, NULL, &l) == DMS_D1_POSITION_UNAVAILABLE, "missing positions");
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, NULL) == DMS_D1_POSITION_UNAVAILABLE, "missing lookup");
    s.between_levels = 1;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "between levels");
    s.between_levels = 0; s.section = "objects";
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "incomplete parse");
    s.section = NULL;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "missing section");
    s.section = "end of file"; p.objects = 0U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "empty report");
    p.objects = 351U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "object bound");
    p.objects = 2U; p.ai_points = 2501U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "AI bound");
    p.ai_points = 2U; p.objects_outside = 3U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "outside bound");
    p.objects_outside = 1U; l.objects_alternative = 2U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "alternative bound");
    l.objects_alternative = 0U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "partition mismatch");
    l.objects_unmatched = 1U; p.ai_outside = 1U; l.ai_alternative = 1U; l.ai_unmatched = 65535U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_OK, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "AI partition overflow");
    l.ai_unmatched = 0U;
    check(dms_d1_position_decision(DMS_D1_STRUCTURE_POSITION, &s, &p, &l) == DMS_D1_POSITION_UNAVAILABLE, "failure dominates holds");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
