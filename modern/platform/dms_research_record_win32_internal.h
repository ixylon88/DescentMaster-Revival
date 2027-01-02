#ifndef DMS_RESEARCH_RECORD_WIN32_INTERNAL_H
#define DMS_RESEARCH_RECORD_WIN32_INTERNAL_H
#ifdef _WIN32
#include "dms_research_receipt_files.h"
#include "dms_research_files_internal.h"

/* Low-level write/readback diagnostic. Caller owns the validated held
   scope. This is not a semantic gate and is exercised independently with
   synthetic receipts. No native handle escapes; never use it to bypass
   dms_research_record_receipt. */
typedef struct DmsResearchRecordWriter DmsResearchRecordWriter;
int dms_research_record_absent(DmsResearchFiles *files,const char *directory,
    const DmsResearchReceiptNames *names);
DmsResearchRecordWriter *dms_research_record_begin(DmsResearchFiles *files,
    const char *directory,const DmsResearchReceiptNames *names,
    const DmsResearchReceipt *receipt,DmsResearchRecordReport *report);
int dms_research_record_check(DmsResearchRecordWriter *writer);
int dms_research_record_close(DmsResearchRecordWriter *writer);
#endif
#endif
