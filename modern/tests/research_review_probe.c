#include "../platform/dms_research_review_files.h"
#include "../platform/dms_research_files_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

static int expected(DmsResearchFingerprint *p,const char *size,const char *sha)
{
    char *end;
    p->size=strtoul(size,&end,10);
    if (*end||strlen(sha)!=64U) return 0;
    memcpy(p->sha256,sha,65U);
    return 1;
}
static void print_fingerprint(const DmsResearchFingerprint *p)
{
    printf(" %lu %s",p->size,p->sha256);
}

int main(int argc,char **argv)
{
    DmsResearchReviewRequest req;
    DmsResearchReviewSnapshot result;
    DmsReadScopeReport scope;
    DmsResearchReviewStatus status;
    DmsResearchFingerprint fingerprint;
    unsigned char before[sizeof(result)],f_before[sizeof(fingerprint)];
    FILE *f;
    unsigned i;
    const char *restore;
    if (argc==4&&!strcmp(argv[1],"hash")) {
        f=fopen(argv[2],"rb");
        if (!f) return 1;
        memset(&fingerprint,0xa5,sizeof(fingerprint)); memcpy(f_before,&fingerprint,sizeof(fingerprint));
        i=(unsigned)dms_research_fingerprint(f,atoi(argv[3]),&fingerprint);
        if (!i&&memcmp(f_before,&fingerprint,sizeof(fingerprint))) return 2;
        if (fclose(f)) return 3;
        printf("%u",i);
        if (i) print_fingerprint(&fingerprint);
        putchar('\n'); return 0;
    }
    if (argc==7&&!strcmp(argv[1],"bindings")) {
        DmsResearchPrepareReport report;
        DmsResearchFiles *files;
        int guard=0;
        restore=strcmp(argv[6],"-")?argv[6]:NULL;
        memset(&report,0,sizeof(report));
        files=dms_research_files_open_review(argv[2],argv[3],argv[4],argv[5],restore,&report);
        if (!files) { puts("0 0 0"); return 0; }
        /* The review constructor never offers a writable stage. */
        if (dms_research_files_begin(files)) return 4;
#ifdef _WIN32
        {
            char path[520];
            HANDLE h;
            if (strlen(argv[2])+strlen(argv[5])+2U>sizeof(path)) return 5;
            strcpy(path,argv[2]); strcat(path,"\\"); strcat(path,argv[5]);
            h=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                          FILE_ATTRIBUTE_NORMAL,NULL);
            guard=h==INVALID_HANDLE_VALUE;
            if (!guard) CloseHandle(h);
        }
#else
        {
            char path[520];
            if (strlen(argv[2])+strlen(argv[5])+2U>sizeof(path)) return 5;
            strcpy(path,argv[2]); strcat(path,"/"); strcat(path,argv[5]);
            f=fopen(path,"ab");
            if (!f||fputc('X',f)==EOF||fclose(f)) return 6;
            guard=!dms_research_files_check(files);
        }
#endif
        i=(unsigned)dms_research_files_finish(files);
        printf("1 %d %u\n",guard,i); return 0;
    }
    if (argc<15||strcmp(argv[1],"review")) return 7;
    memset(&req,0,sizeof(req));
    req.operation=(unsigned)atoi(argv[7]);
    req.count=(unsigned)atoi(argv[8]);
    if (req.count>2U||argc!=15+(int)req.count*4||
        !expected(&req.original,argv[9],argv[10])||
        !expected(&req.basis,argv[11],argv[12])||
        !expected(&req.restore,argv[13],argv[14])) return 8;
    for (i=0;i<req.count;++i) {
        req.edit[i].key=argv[15+4U*i]; req.edit[i].type=argv[16+4U*i];
        req.edit[i].expected_old=argv[17+4U*i]; req.edit[i].new_value=argv[18+4U*i];
    }
    restore=strcmp(argv[6],"-")?argv[6]:NULL;
    memset(&result,0xa5,sizeof(result)); memcpy(before,&result,sizeof(result));
    status=dms_research_review_files(argv[2],argv[3],argv[4],argv[5],restore,&req,&result,&scope);
    if (status!=DMS_REVIEW_STREAMS_ONLY&&memcmp(before,&result,sizeof(result))) return 9;
    printf("%d %d %u",(int)status,(int)scope.status,scope.opened);
    if (status==DMS_REVIEW_STREAMS_ONLY) {
        printf(" %u",result.matched);
        print_fingerprint(&result.original); print_fingerprint(&result.basis);
        print_fingerprint(&result.stage);
        if (restore) print_fingerprint(&result.restore);
    }
    putchar('\n');
    return 0;
}
