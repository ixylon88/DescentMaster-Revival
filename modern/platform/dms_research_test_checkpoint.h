#ifndef DMS_RESEARCH_TEST_CHECKPOINT_H
#define DMS_RESEARCH_TEST_CHECKPOINT_H

/* Diagnostic builds only. The test executable supplies the callback;
   the parent terminates the child externally, never in ordinary builds.
   AFTER_CALL is reached even when the native rename refuses. */
typedef enum DmsResearchTestPoint {
    DMS_RX_TEST_OFFER=1,
    DMS_RX_TEST_BEFORE_MOVE,
    DMS_RX_TEST_AFTER_CALL,
    DMS_RX_TEST_VERIFIED,
    DMS_RX_TEST_CLOSED
} DmsResearchTestPoint;

#ifdef DMS_RESEARCH_TEST_CHECKPOINTS
void dms_research_test_checkpoint(DmsResearchTestPoint point);
#define DMS_RX_TEST_POINT(point) dms_research_test_checkpoint(point)
#else
#define DMS_RX_TEST_POINT(point) ((void)0)
#endif
#endif
