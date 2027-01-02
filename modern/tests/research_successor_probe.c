#include "../platform/dms_research_generation.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test-only argument and fixture reader. Native mode never consumes
   these synthetic IDs; it independently acquires all actual bindings. */
static const char *archive="record.archived.d1rx";
static void names(DmsResearchReceiptNames *p,DmsResearchReceiptNames *n,int pr,int nr)
{
    p->original=n->original="slot.zip"; p->basis=n->basis="basis.tsv";
    p->backup="slot.bak"; p->stage="next.tmp"; p->receipt="record.d1rx";
    p->restore=pr?"history.zip":NULL;
    n->backup="generation2.bak"; n->stage="generation2.tmp"; n->receipt="generation2.d1rx";
    n->restore=nr?"generation2-history.zip":NULL;
}
static int fp(DmsResearchFingerprint *p,const char *size,const char *sha)
{
    char *end;
    p->size=strtoul(size,&end,10);
    if (*end||strlen(sha)!=64U) return 0;
    memcpy(p->sha256,sha,65U); return 1;
}
static int request(int argc,char **argv,int *pos,DmsResearchReviewRequest *q)
{
    unsigned i;
    int j=*pos;
    memset(q,0,sizeof(*q));
    if (argc-j<7) return 0;
    if (strcmp(argv[j],"0")&&strcmp(argv[j],"1")&&strcmp(argv[j],"2")) return 0;
    q->count=(unsigned)atoi(argv[j++]); q->operation=q->count?1U:2U;
    if (argc-j<6+(int)q->count*4||!fp(&q->original,argv[j],argv[j+1])||
        !fp(&q->basis,argv[j+2],argv[j+3])||!fp(&q->restore,argv[j+4],argv[j+5])) return 0;
    j+=6;
    for (i=0;i<q->count;++i) {
        q->edit[i].key=argv[j++]; q->edit[i].type=argv[j++];
        q->edit[i].expected_old=argv[j++]; q->edit[i].new_value=argv[j++];
    }
    *pos=j; return 1;
}
static int open_one(const char *dir,const char *leaf,unsigned long id,FILE **f,DmsReceiptObject *meta)
{
    char path[520];
    long size;
    *f=NULL;
    if (!leaf||strlen(dir)+strlen(leaf)+2U>sizeof(path)) return 0;
    strcpy(path,dir); strcat(path,"/"); strcat(path,leaf);
    errno=0; *f=fopen(path,"rb");
    if (!*f) return errno==ENOENT;
    if (fseek(*f,0L,SEEK_END)||(size=ftell(*f))<0||fseek(*f,0L,SEEK_SET)) return 0;
    meta->id.volume=9; meta->id.low=id; meta->size_low=(unsigned long)size;
    return 1;
}
static int present(const char *dir,const char *leaf,int *value)
{
    DmsReceiptObject meta;
    FILE *f;
    int ok=open_one(dir,leaf,99,&f,&meta);
    *value=f!=NULL;
    if (f&&fclose(f)) ok=0;
    return ok;
}
static int fixture(const char *dir,const DmsResearchReceiptNames *p,const DmsResearchReviewRequest *pq,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *nq,char **ids,int alias,
    DmsResearchSuccessorReport *r)
{
    DmsResearchSuccessorStreams s;
    const char *roles[6];
    unsigned i;
    int ok=1;
    memset(&s,0,sizeof(s));
    roles[0]=p->original; roles[1]=p->backup; roles[2]=p->stage; roles[3]=p->basis;
    roles[4]=archive; roles[5]=p->restore;
    s.predecessor.directory.volume=9; s.predecessor.directory.low=1;
    for (i=0;i<(p->restore?6U:5U);++i)
        if (!open_one(dir,roles[i],strtoul(ids[i],NULL,10),
            &s.predecessor.stream[i],&s.predecessor.metadata[i])) { ok=0; goto done; }
    if (!present(dir,p->receipt,&s.prior_active_present)||!present(dir,n->backup,&s.next_backup_present)||
        !present(dir,n->receipt,&s.next_receipt_present)||
        !open_one(dir,n->stage,alias==1?2UL:7UL,&s.next_stage,&s.stage_meta)||
        (n->restore&&!open_one(dir,n->restore,alias==2?7UL:8UL,&s.next_restore,&s.restore_meta))) {
        ok=0; goto done;
    }
    dms_research_successor_streams(p,archive,pq,n,nq,&s,r);
done:
    for (i=0;i<6U;++i) if (s.predecessor.stream[i]&&fclose(s.predecessor.stream[i])) ok=0;
    if (s.next_stage&&fclose(s.next_stage)) ok=0;
    if (s.next_restore&&fclose(s.next_restore)) ok=0;
    return ok;
}
static int name_matrix(void)
{
    DmsResearchReceiptNames p,n,c;
    unsigned checks=0;
    int pr,nr;
    for (pr=0;pr<2;++pr) for (nr=0;nr<2;++nr) {
        names(&p,&n,pr,nr);
        if (!dms_research_successor_targets(&p,archive,&n)) return 2;
        ++checks;
#define REFUSE(expr) do { c=n; expr; if (dms_research_successor_targets(&p,archive,&c)) return 3; ++checks; } while (0)
        REFUSE(c.original="SLOT.zip");
        REFUSE(c.original="other.zip");
        REFUSE(c.basis="BASIS.tsv");
        REFUSE(c.basis="other.tsv");
        REFUSE(c.backup="SLOT.bak");
        REFUSE(c.stage="NEXT.tmp");
        REFUSE(c.receipt="RECORD.d1rx");
        REFUSE(c.receipt=archive);
        REFUSE(c.stage="slot.zip");
        REFUSE(c.restore=p.backup);
        REFUSE(c.restore=archive);
        REFUSE(c.restore=n.stage);
        if (pr) REFUSE(c.restore=p.restore);
#undef REFUSE
    }
    printf("%u\n",checks); return 0;
}
/* Test-only reopen of separately persisted fixture bytes. The participant
   metadata comes from the independent driver, not the stored link. */
static int link_check(int argc,char **v)
{
    FILE *f,*a,*n,*e;
    DmsResearchGeneration g,expected;
    DmsReceiptObject meta;
    int read=0,equal=0,archived=0,next=0;
    if (argc!=13) return 1;
    memset(&meta,0,sizeof(meta));
    meta.id.volume=strtoul(v[9],NULL,10); meta.id.high=strtoul(v[10],NULL,10);
    meta.id.low=strtoul(v[11],NULL,10); meta.size_low=strtoul(v[12],NULL,10);
    f=fopen(v[2],"rb"); a=fopen(v[4],"rb"); n=fopen(v[6],"rb"); e=fopen(v[8],"rb");
    read=dms_research_generation_read(f,v[3],&g);
    if (read) {
        equal=dms_research_generation_read(e,v[3],&expected)&&dms_research_generation_equal(&g,&expected);
        archived=dms_research_generation_archive(&g,a,v[5],&meta);
        next=dms_research_generation_next(&g,n,v[7]);
    }
    if (f&&fclose(f)) return 2;
    if (a&&fclose(a)) return 2;
    if (n&&fclose(n)) return 2;
    if (e&&fclose(e)) return 2;
    printf("%d %d %d %d\n",read,equal,archived,next); return 0;
}
static int link_mutations(const char *path)
{
    FILE *f=fopen(path,"rb");
    unsigned char b[DMS_RESEARCH_GENERATION_SIZE],first[sizeof(b)];
    DmsResearchGeneration g,sentinel;
    unsigned i;
    if (!f) return 1;
    if (fread(b,1,sizeof(b),f)!=sizeof(b)||fgetc(f)!=EOF||ferror(f)) { fclose(f); return 2; }
    if (fclose(f)||!dms_research_generation_decode(b,sizeof(b),&g)||
        !dms_research_generation_encode(&g,first,sizeof(first))||memcmp(first,b,sizeof(b))) return 3;
    memset(&sentinel,0xa5,sizeof(sentinel));
    for (i=0;i<sizeof(b);++i) {
        memcpy(&g,&sentinel,sizeof(g)); b[i]^=1U;
        if (dms_research_generation_decode(b,sizeof(b),&g)||memcmp(&g,&sentinel,sizeof(g))) return 4;
        b[i]^=1U;
    }
    printf("%u\n",(unsigned)sizeof(b)); return 0;
}
int main(int argc,char **argv)
{
    DmsResearchReceiptNames p,n;
    DmsResearchReviewRequest pq,nq;
    DmsResearchSuccessorReport r;
    int pos=3,alias,link_mode;
    DmsResearchGeneration g;
    unsigned char link[DMS_RESEARCH_GENERATION_SIZE];
    unsigned i;
    if (argc==2&&!strcmp(argv[1],"names")) return name_matrix();
    if (argc>1&&!strcmp(argv[1],"link-check")) return link_check(argc,argv);
    if (argc==3&&!strcmp(argv[1],"link-mutations")) return link_mutations(argv[2]);
    if (argc<3||(!request(argc,argv,&pos,&pq))||(!request(argc,argv,&pos,&nq))||argc!=pos+7) return 1;
    alias=atoi(argv[pos+6]);
    names(&p,&n,pq.count==0,nq.count==0);
    memset(&r,0,sizeof(r));
    link_mode=!strcmp(argv[1],"native-link")||!strcmp(argv[1],"model-link");
    if (!strcmp(argv[1],"native")||!strcmp(argv[1],"native-link"))
        dms_research_successor_inspect(argv[2],&p,archive,&pq,&n,&nq,&r);
    else if ((strcmp(argv[1],"model")&&strcmp(argv[1],"model-link"))||!fixture(argv[2],&p,&pq,&n,&nq,argv+pos,alias,&r)) return 4;
    printf("%d %d %d %d %u ",(int)r.status,(int)r.predecessor.state,(int)r.predecessor.status,
        (int)r.next_review,r.matched);
    for (i=0;i<sizeof(r.prospective);++i) printf("%02x",(unsigned)r.prospective[i]);
    if (link_mode) {
        memset(link,0,sizeof(link));
        if (dms_research_generation_prepare(&r,"generation2.d1gl",&g)) {
            if (r.status!=DMS_SUCCESSOR_REVIEWED_ONLY||
                !dms_research_generation_encode(&g,link,sizeof(link))) return 5;
        } else if (r.status==DMS_SUCCESSOR_REVIEWED_ONLY) return 5;
        putchar(' ');
        for (i=0;i<sizeof(link);++i) printf("%02x",(unsigned)link[i]);
    }
    putchar('\n'); return 0;
}
