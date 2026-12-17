#ifndef DMS_ACTIVATION_TEST_CHECKPOINT_H
#define DMS_ACTIVATION_TEST_CHECKPOINT_H

/* Diagnostic build only. The implementation lives in the test executable;
   no callback, environment variable or process exit in ordinary builds. */
typedef enum DmsActivationTestPoint {
    DMS_ACT_TEST_BEFORE_STAGE = 1,
    DMS_ACT_TEST_EMPTY_STAGE,
    DMS_ACT_TEST_SEALED_STAGE,
    DMS_ACT_TEST_EMPTY_RECEIPT,
    DMS_ACT_TEST_VERIFIED_RECEIPT,
    DMS_ACT_TEST_AFTER_BACKUP,
    DMS_ACT_TEST_AFTER_ACTIVATE,
    DMS_ACT_TEST_RETURN_BEFORE_CHECK,
    DMS_ACT_TEST_RETURN_BEFORE_MOVE,
    DMS_ACT_TEST_RETURN_AFTER_MOVE,
    DMS_ACT_TEST_ARCHIVE_BEFORE_CHECK,
    DMS_ACT_TEST_ARCHIVE_BEFORE_MOVE,
    DMS_ACT_TEST_ARCHIVE_AFTER_MOVE
} DmsActivationTestPoint;

#ifdef DMS_ACTIVATION_TEST_CHECKPOINTS
void dms_activation_test_checkpoint(DmsActivationTestPoint point);
#define DMS_ACT_TEST_POINT(point) dms_activation_test_checkpoint(point)
#else
#define DMS_ACT_TEST_POINT(point) ((void)0)
#endif

#endif
