#include "dms_research_stage.h"
#include "dms_research_hash_internal.h"
#include "dms_research_candidate_internal.h"

#include <string.h>

#define MEMBER_LIMIT 262144UL
#define ARCHIVE_LIMIT 524288UL
#define MANIFEST_LIMIT 512U
#define CENTRAL_SIZE 115UL
#define ZIP_OVERHEAD 220UL

typedef struct Measure {
    DmsResearchHash hash;
    unsigned long size,crc;
    char sha[65];
} Measure;

static void measure_init(Measure *m)
{
    dms_research_hash_init(&m->hash);
    m->size=0;
}
static int measure(void *context,const char *bytes,unsigned size)
{
    Measure *m=(Measure *)context;
    if (!dms_research_hash_add(&m->hash,(const unsigned char *)bytes,size)) return 0;
    m->size+=size;
    return 1;
}
static void measure_finish(Measure *m)
{ dms_research_hash_finish(&m->hash,m->sha,&m->crc); }

/* Explicit little-endian writes: no packing, pointer casts, native
   structure padding or host integer-width assumptions. */
static void le16(unsigned char *p,unsigned n)
{
    p[0]=(unsigned char)n; p[1]=(unsigned char)(n>>8);
}
static void le32(unsigned char *p,unsigned long n)
{
    unsigned i;
    for (i=0;i<4;++i) p[i]=(unsigned char)(n>>(8U*i));
}

typedef struct Writer {
    DmsResearchEncodeSink sink;
    void *context;
    unsigned long bytes;
    Measure check;
} Writer;
static int write_bytes(Writer *w,const void *bytes,unsigned n)
{
    if ((unsigned long)n>ARCHIVE_LIMIT-w->bytes||!w->sink(w->context,(const char *)bytes,n))
        return 0;
    w->bytes+=n;
    return 1;
}
static int write_delta(void *context,const char *bytes,unsigned n)
{
    Writer *w=(Writer *)context;
    return measure(&w->check,bytes,n)&&write_bytes(w,bytes,n);
}
static int local(Writer *w,const char *name,unsigned long size,unsigned long crc)
{
    unsigned char h[30];
    unsigned n=(unsigned)strlen(name);
    memset(h,0,sizeof h);
    le32(h,0x04034b50UL); le16(h+4,20); le16(h+12,33);
    le32(h+14,crc); le32(h+18,size); le32(h+22,size); le16(h+26,n);
    return write_bytes(w,h,sizeof h)&&write_bytes(w,name,n);
}
static int central(Writer *w,const char *name,unsigned long offset,unsigned long size,unsigned long crc)
{
    unsigned char h[46];
    unsigned n=(unsigned)strlen(name);
    memset(h,0,sizeof h);
    le32(h,0x02014b50UL); le16(h+4,20); le16(h+6,20); le16(h+14,33);
    le32(h+16,crc); le32(h+20,size); le32(h+24,size); le16(h+28,n);
    le32(h+38,0x20UL); le32(h+42,offset);
    return write_bytes(w,h,sizeof h)&&write_bytes(w,name,n);
}
static int end_record(Writer *w,unsigned long central_offset)
{
    unsigned char h[22];
    memset(h,0,sizeof h);
    le32(h,0x06054b50UL); le16(h+8,2); le16(h+10,2);
    le32(h+12,CENTRAL_SIZE); le32(h+16,central_offset);
    return write_bytes(w,h,sizeof h);
}
static unsigned make_manifest(char out[MANIFEST_LIMIT+1],const DmsResearchEnvelope *source,
                              const char hash[65])
{
    /* Only tokens from validated immutable source and computed digest.
       Fixed format + max 15/64/64-character tokens fit the array. */
    int n=sprintf(out,"{\"anchor\":\"%s\",\"basis_sha256\":\"%s\",\"delta_sha256\":\"%s\","
        "\"format\":\"d1-three-room-research\",\"profile\":\"%c\","
        "\"rules\":\"9e5f9c170830d58f0566a850b975109b0a899019\",\"version\":1}",
        source->anchor,source->basis_sha256,hash,source->profile);
    return n>0&&(unsigned)n<=MANIFEST_LIMIT?(unsigned)n:0U;
}
static int same_counts(const DmsResearchEncodeInfo *a,const DmsResearchEncodeInfo *b)
{
    return a->delta_size==b->delta_size&&a->scalar_count==b->scalar_count&&
        a->collection_count==b->collection_count&&a->collection_leaf_count==b->collection_leaf_count;
}
static DmsResearchStageStatus encode_failure(DmsResearchEncodeStatus s)
{
    if (s==DMS_ENCODE_ARGUMENT) return DMS_STAGE_ARGUMENT;
    if (s==DMS_ENCODE_SOURCE) return DMS_STAGE_SOURCE;
    if (s==DMS_ENCODE_SINK) return DMS_STAGE_SINK;
    return DMS_STAGE_ENCODING;
}

DmsResearchStageStatus dms_research_stage_plan(const DmsResearchEditPlan *plan,
    FILE *source_archive,FILE *basis,DmsResearchEncodeSink sink,void *context,
    DmsResearchStageInfo *out)
{
    const DmsResearchDeltaInfo *source=dms_research_edit_plan_source_info(plan);
    DmsResearchStageInfo result;
    DmsResearchEncodeInfo repeated;
    DmsResearchEncodeStatus e;
    Measure first,m;
    Writer w;
    char manifest[MANIFEST_LIMIT+1];
    unsigned n;
    unsigned long delta_offset,central_offset;
    if (!source||!source_archive||!basis||source_archive==basis||!sink||!out)
        return DMS_STAGE_ARGUMENT;
    memset(&result,0,sizeof result);
    measure_init(&first);
    e=dms_research_encode_plan(plan,source_archive,basis,measure,&first,&result.delta);
    if (e!=DMS_ENCODE_DELTA_ONLY) return encode_failure(e);
    measure_finish(&first);
    if (first.size!=result.delta.delta_size||!first.size||first.size>MEMBER_LIMIT)
        return DMS_STAGE_ENCODING;
    n=make_manifest(manifest,&source->envelope,first.sha);
    if (!n||ZIP_OVERHEAD+(unsigned long)n+first.size>ARCHIVE_LIMIT)
        return DMS_STAGE_ENCODING;
    measure_init(&m);
    if (!measure(&m,manifest,n)) return DMS_STAGE_ENCODING;
    measure_finish(&m);
    result.archive_size=ZIP_OVERHEAD+(unsigned long)n+first.size;
    strcpy(result.delta_sha256,first.sha);
    w.sink=sink; w.context=context; w.bytes=0; measure_init(&w.check);
    if (!local(&w,"manifest.json",n,m.crc)||!write_bytes(&w,manifest,n))
        return DMS_STAGE_SINK;
    delta_offset=w.bytes;
    if (!local(&w,"delta.json",first.size,first.crc)) return DMS_STAGE_SINK;
    e=dms_research_encode_plan(plan,source_archive,basis,write_delta,&w,&repeated);
    if (e!=DMS_ENCODE_DELTA_ONLY) return encode_failure(e);
    measure_finish(&w.check);
    if (!same_counts(&result.delta,&repeated)||w.check.size!=first.size||
        w.check.crc!=first.crc||strcmp(w.check.sha,first.sha))
        return DMS_STAGE_ENCODING;
    central_offset=w.bytes;
    if (!central(&w,"manifest.json",0,n,m.crc)||
        !central(&w,"delta.json",delta_offset,first.size,first.crc)||
        w.bytes-central_offset!=CENTRAL_SIZE||!end_record(&w,central_offset))
        return DMS_STAGE_SINK;
    if (w.bytes!=result.archive_size) return DMS_STAGE_ENCODING;
    *out=result;
    return DMS_STAGE_STAGED_ONLY;
}
static int plan_rows(const void *source,DmsResearchCandidateRow row,void *context)
{ return dms_research_edit_plan_rows((const DmsResearchEditPlan *)source,row,context); }

DmsResearchStageStatus dms_research_verify_stage(const DmsResearchEditPlan *plan,
    FILE *staged_archive,FILE *basis,const DmsResearchStageInfo *receipt,unsigned *matched)
{
    const DmsResearchDeltaInfo *source=dms_research_edit_plan_source_info(plan),*actual;
    DmsResearchCandidate *candidate=NULL;
    DmsResearchStageStatus status=DMS_STAGE_MISMATCH;
    long size;
    unsigned count;
    if (!source||!staged_archive||!basis||staged_archive==basis||!receipt||!matched)
        return DMS_STAGE_ARGUMENT;
    if (fseek(staged_archive,0,SEEK_END)||(size=ftell(staged_archive))<0||
        fseek(staged_archive,0,SEEK_SET)) return DMS_STAGE_READBACK;
    if (dms_research_build_candidate(staged_archive,basis,&candidate)!=DMS_DELTA_CANDIDATE_ONLY)
        return DMS_STAGE_READBACK;
    actual=dms_research_candidate_info(candidate);
    /* All candidate metadata derives from actual validated bytes.
       Receipt comparison is bounded even if caller corrupts its string. */
    if ((unsigned long)size==receipt->archive_size&&
        actual->envelope.profile==source->envelope.profile&&
        !strcmp(actual->envelope.anchor,source->envelope.anchor)&&
        !strcmp(actual->envelope.basis_sha256,source->envelope.basis_sha256)&&
        !memcmp(actual->envelope.delta_sha256,receipt->delta_sha256,65)&&
        actual->envelope.delta_size==receipt->delta.delta_size&&
        actual->scalar_count==receipt->delta.scalar_count&&
        actual->collection_count==receipt->delta.collection_count&&
        actual->collection_leaf_count==receipt->delta.collection_leaf_count&&
        dms_research_candidate_matches_rows(candidate,plan_rows,plan,&count)) {
        *matched=count;
        status=DMS_STAGE_VERIFIED_STAGE;
    }
    dms_research_free_candidate(candidate);
    return status;
}
const char *dms_research_stage_status(DmsResearchStageStatus status)
{
    switch (status) {
    case DMS_STAGE_STAGED_ONLY: return "STAGED_ONLY";
    case DMS_STAGE_VERIFIED_STAGE: return "VERIFIED_STAGE";
    case DMS_STAGE_ARGUMENT: return "ARGUMENT";
    case DMS_STAGE_SOURCE: return "SOURCE";
    case DMS_STAGE_ENCODING: return "ENCODING";
    case DMS_STAGE_SINK: return "SINK";
    case DMS_STAGE_READBACK: return "READBACK";
    case DMS_STAGE_MISMATCH: return "MISMATCH";
    }
    return "UNKNOWN";
}
