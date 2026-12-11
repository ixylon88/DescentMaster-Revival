#ifndef DMS_D1_STRUCTURE_H
#define DMS_D1_STRUCTURE_H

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
    DMS_D1_STRUCTURE_RESOURCE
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

/* Adds selected in-level reference checks, not a full semantic validator.
   Between-level saves still receive shape-only validation. */
DmsD1StructureStatus dms_check_d1_references(const char *path,
    unsigned int segments, DmsD1StructureReport *report);

/* In-level reference and resource check. PIG is read once, before the save.
   Still not full validation or permission to write; between-level unsupported. */
DmsD1StructureStatus dms_check_d1_resources(const char *path,
    unsigned int segments, const char *pig_path, DmsD1StructureReport *report);

#endif
