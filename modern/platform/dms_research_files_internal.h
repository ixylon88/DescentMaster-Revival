#ifndef DMS_RESEARCH_FILES_INTERNAL_H
#define DMS_RESEARCH_FILES_INTERNAL_H

#include "dms_research_prepare.h"
#ifdef _WIN32
#include "dms_activation_receipt.h"
#endif

/* Shared diagnostic file lane; the public research preparation API is
   the only format-aware caller. Test probes also use it with newly
   generated meaningless bytes. These operations confer no admission. */
typedef struct DmsResearchFiles DmsResearchFiles;
typedef enum DmsResearchFileRole {
    DMS_RESEARCH_FILE_SOURCE=0, DMS_RESEARCH_FILE_BASIS=1,
    DMS_RESEARCH_FILE_STAGE=2, DMS_RESEARCH_FILE_RESTORE=3
} DmsResearchFileRole;

int dms_research_leaf_names(const char *source,const char *basis,const char *stage);
/* report is zero-initialized by the caller and lives until finish. */
DmsResearchFiles *dms_research_files_open(const char *directory,const char *source,
    const char *basis,const char *stage,DmsResearchPrepareReport *report);
DmsResearchFiles *dms_research_files_open_review(const char *directory,const char *source,
    const char *basis,const char *stage,const char *restore,DmsResearchPrepareReport *report);
FILE *dms_research_files_borrow(DmsResearchFiles *files,DmsResearchFileRole role);
int dms_research_files_release(DmsResearchFiles *files,FILE *stream);
int dms_research_files_check(DmsResearchFiles *files);
#ifdef _WIN32
/* Bound review directory only; the spelling must match the pinned chain. */
int dms_research_files_directory_id(DmsResearchFiles *files,const char *directory,DmsReceiptId *id);
#endif
/* Writer borrowed for writes only; release it ONLY via seal. */
FILE *dms_research_files_begin(DmsResearchFiles *files);
int dms_research_files_seal(DmsResearchFiles *files,FILE *writer);
/* Always consumes files. Does not remove any stage, even on failure. */
int dms_research_files_finish(DmsResearchFiles *files);

#endif
