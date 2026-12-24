#ifndef DMS_D1_STRUCTURE_H
#define DMS_D1_STRUCTURE_H

#include "dms_read_access.h"
#include "dms_d1_ai.h"

/* Structural check only; success is never permission to write. */
typedef enum DmsD1StructureStatus {
    DMS_D1_STRUCTURE_OK = 0,
    DMS_D1_STRUCTURE_ARGUMENT,
    DMS_D1_STRUCTURE_IO,
    DMS_D1_STRUCTURE_UNSUPPORTED,
    DMS_D1_STRUCTURE_TRUNCATED,
    DMS_D1_STRUCTURE_COUNT,
    DMS_D1_STRUCTURE_TRAILING,
    DMS_D1_STRUCTURE_REFERENCE,
    DMS_D1_STRUCTURE_RESOURCE,
    DMS_D1_STRUCTURE_GEOMETRY,
    DMS_D1_STRUCTURE_MEMORY,
    DMS_D1_STRUCTURE_POSITION,
    DMS_D1_STRUCTURE_SETTINGS
} DmsD1StructureStatus;

typedef struct DmsD1StructureReport {
    const char *section; /* static diagnostic name */
    unsigned long offset;
    int between_levels;
} DmsD1StructureReport;

/* segments must be obtained from the independently resolved RDL, never
   inferred from the save length. The between-level layout is shape-only. */
DmsD1StructureStatus dms_check_d1_structure(const char *path,
    unsigned int segments, DmsD1StructureReport *report);

/* Adds selected in-level reference checks and conservative profile
   exclusions, not a full semantic validator. Between-level saves
   still receive shape-only validation. */
DmsD1StructureStatus dms_check_d1_references(const char *path,
    unsigned int segments, DmsD1StructureReport *report);

/* In-level reference and resource check. PIG is read once, before the save.
   Still not full validation or permission to write; between-level unsupported. */
DmsD1StructureStatus dms_check_d1_resources(const char *path,
    unsigned int segments, const char *pig_path, DmsD1StructureReport *report);

/* Opt-in read-only unified resource diagnostics; the same structural
   walker, one combined PIG summary, no change to write authorization. */
DmsD1StructureStatus dms_check_d1_integrated_resources(const char *path,
    unsigned int segments, const char *pig_path, DmsD1StructureReport *report);

/* Additionally check texture references using independently resolved RDL
   geometry. Caller must establish the correct level and PIG identity.
   level_entry is NULL for a loose RDL, otherwise the explicit HOG entry. */
DmsD1StructureStatus dms_check_d1_geometry(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report);

/* Diagnostic only. An outside center is counted, not a rejection.
   Report is cleared on failure. First offset is the position's first
   byte in the save; mask zero means no outside occurrence. */
typedef struct DmsD1PositionReport {
    unsigned int objects, objects_outside, ai_points, ai_outside;
    unsigned long first_object_offset, first_ai_offset;
    unsigned int first_object_mask, first_ai_mask;
} DmsD1PositionReport;

DmsD1StructureStatus dms_check_d1_positions(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions);

/* Optional alternative lookup. Counts partition the outside observations.
   First alternative offsets/segment IDs are meaningful only if the
   corresponding alternative count is nonzero. Reports clear on failure. */
typedef struct DmsD1LocationReport {
    unsigned int objects_alternative, objects_unmatched;
    unsigned int ai_alternative, ai_unmatched;
    /* Subset of ai_alternative, never a replacement for the raw count. */
    unsigned int ai_portal_witness;
    unsigned long first_object_alternative_offset, first_ai_alternative_offset;
    unsigned int first_object_alternative_segment, first_ai_alternative_segment;
    /* Conditional AI reference observations, independent of spatial policy. */
    DmsD1AiConsumerReport ai_consumers;
} DmsD1LocationReport;

DmsD1StructureStatus dms_locate_d1_positions(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations);

DmsD1StructureStatus dms_locate_d1_integrated_positions(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations);

DmsD1StructureStatus dms_locate_d1_integrated_positions_access(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations, DmsReadAccess *access);

#endif
