#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "../platform/dms_research_files_internal.h"
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

static const char payload[]="independent artificial stage\n";

static int fullpath(char path[520],const char *dir,const char *leaf)
{
    size_t n=strlen(dir);
    if (n+strlen(leaf)+2U>520U) return 0;
    strcpy(path,dir);
#ifdef _WIN32
    path[n]='\\';
#else
    path[n]='/';
#endif
    strcpy(path+n+1U,leaf);
    return 1;
}

static int file_lane(int argc,char **argv)
{
    DmsResearchPrepareReport r;
    DmsResearchFiles *f;
    FILE *writer,*reader;
    char actual[sizeof payload],path[520];
#ifndef _WIN32
    char other[520];
#endif
    int ok=0,observed=0;
    const char *mode=argv[6];
    (void)argc;
    memset(&r,0,sizeof r);
    f=dms_research_files_open(argv[2],argv[3],argv[4],argv[5],&r);
    if (!f) goto report;
    if (!fullpath(path,argv[2],argv[3])) goto done;
#ifndef _WIN32
    if (!strcmp(mode,"source-change")) {
        reader=fopen(path,"ab");
        if (!reader) goto done;
        observed=fputc('!',reader)!=EOF;
        if (fclose(reader)!=0||!observed) goto done;
        observed=0;
    }
    if (!strcmp(mode,"directory-move")) {
        if (strlen(argv[2])+6U>=sizeof other) goto done;
        strcpy(other,argv[2]); strcat(other,"-moved");
        if (rename(argv[2],other)!=0||mkdir(argv[2],0700)!=0) goto done;
    }
#else
    if (!strcmp(mode,"sharing")) {
        reader=fopen(path,"r+b");
        if (reader) { fclose(reader); goto done; }
        observed=1;
    }
#endif
    writer=dms_research_files_begin(f);
    if (!writer) goto done;
    if (fwrite(payload,1U,sizeof payload-1U,writer)!=sizeof payload-1U) goto done;
    if (!fullpath(path,argv[2],argv[5])) goto done;
#ifndef _WIN32
    if (!strcmp(mode,"stage-link")) {
        if (!fullpath(other,argv[2],"extra-link.tmp")||link(path,other)!=0) goto done;
    }
    if (!strcmp(mode,"stage-move")) {
        if (!fullpath(other,argv[2],"moved.tmp")||rename(path,other)!=0) goto done;
        reader=fopen(path,"wb");
        if (!reader) goto done;
        observed=fputs("substitute",reader)!=EOF;
        if (fclose(reader)!=0||!observed) goto done;
        observed=0;
    }
#endif
    if (!dms_research_files_seal(f,writer)) goto done;
    reader=dms_research_files_borrow(f,DMS_RESEARCH_FILE_STAGE);
    if (!reader) goto done;
    ok=reader==writer&&fread(actual,1U,sizeof actual,reader)==sizeof payload-1U&&
        !memcmp(actual,payload,sizeof payload-1U);
    if (!dms_research_files_release(f,reader)) ok=0;
done:
    if (!dms_research_files_finish(f)) ok=0;
report:
    printf("%d %d %d %d %d %d\n",ok,r.directory_observed,r.stage_created,
           r.stage_sealed,(int)r.scope.status,observed);
    return 0;
}

int main(int argc,char **argv)
{
    DmsResearchPrepareReport r;
    DmsResearchEditRequest req[2];
    unsigned i,n;
    if (argc==7&&!strcmp(argv[1],"files")) return file_lane(argc,argv);
    if ((argc!=10&&argc!=14)||strcmp(argv[1],"prepare")) return 2;
    n=((unsigned)argc-6U)/4U;
    for (i=0;i<n;++i) {
        req[i].key=argv[6U+i*4U]; req[i].type=argv[7U+i*4U];
        req[i].expected_old=argv[8U+i*4U]; req[i].new_value=argv[9U+i*4U];
    }
    (void)dms_research_prepare(argv[2],argv[3],argv[4],argv[5],req,n,&r);
    printf("%d %d %d %d %d %d %d %d %d %d %d %d %u %d\n",(int)r.status,
        (int)r.scope.status,r.directory_observed,r.stage_created,r.stage_sealed,
        r.source_checked,(int)r.source_status,r.plan_checked,(int)r.plan_status,
        r.write_checked,r.readback_checked,(int)r.readback_status,r.matched,r.source_rechecked);
    return 0;
}
