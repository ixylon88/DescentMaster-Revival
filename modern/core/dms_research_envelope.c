#include "dms_research_stream.h"
#include "dms_research_hash_internal.h"

#include <limits.h>
#include <string.h>

/* Exact 32-bit unsigned arithmetic, including 16-bit-int targets.
   No C99 integer types, runtime endian assumption or external crypto
   dependency. SHA-256 per FIPS 180-4; CRC32 reflected ZIP polynomial. */
typedef DmsResearchWord Word;
typedef DmsResearchDigest Digest;

#define ARCHIVE_LIMIT 524288UL
#define MEMBER_LIMIT 262144UL
#define MANIFEST_LIMIT 512U
#define CHUNK 512U

static const Word sha_k[64] = {
    0x428a2f98UL,0x71374491UL,0xb5c0fbcfUL,0xe9b5dba5UL,0x3956c25bUL,0x59f111f1UL,0x923f82a4UL,0xab1c5ed5UL,
    0xd807aa98UL,0x12835b01UL,0x243185beUL,0x550c7dc3UL,0x72be5d74UL,0x80deb1feUL,0x9bdc06a7UL,0xc19bf174UL,
    0xe49b69c1UL,0xefbe4786UL,0x0fc19dc6UL,0x240ca1ccUL,0x2de92c6fUL,0x4a7484aaUL,0x5cb0a9dcUL,0x76f988daUL,
    0x983e5152UL,0xa831c66dUL,0xb00327c8UL,0xbf597fc7UL,0xc6e00bf3UL,0xd5a79147UL,0x06ca6351UL,0x14292967UL,
    0x27b70a85UL,0x2e1b2138UL,0x4d2c6dfcUL,0x53380d13UL,0x650a7354UL,0x766a0abbUL,0x81c2c92eUL,0x92722c85UL,
    0xa2bfe8a1UL,0xa81a664bUL,0xc24b8b70UL,0xc76c51a3UL,0xd192e819UL,0xd6990624UL,0xf40e3585UL,0x106aa070UL,
    0x19a4c116UL,0x1e376c08UL,0x2748774cUL,0x34b0bcb5UL,0x391c0cb3UL,0x4ed8aa4aUL,0x5b9cca4fUL,0x682e6ff3UL,
    0x748f82eeUL,0x78a5636fUL,0x84c87814UL,0x8cc70208UL,0x90befffaUL,0xa4506cebUL,0xbef9a3f7UL,0xc67178f2UL
};

static Word rotate(Word x, unsigned n)
{
    return (x >> n) | (x << (32U - n));
}

static Word be32(const unsigned char *p)
{
    return ((Word)p[0] << 24) | ((Word)p[1] << 16) |
           ((Word)p[2] << 8) | (Word)p[3];
}

static void sha_block(Digest *d)
{
    Word w[64], a, b, c, e, f, g, h, k, s0, s1, t1, t2;
    unsigned i;
    for (i = 0; i < 16; ++i)
        w[i] = be32(d->block + 4U*i);
    for (; i < 64; ++i) {
        s0 = rotate(w[i-15],7) ^ rotate(w[i-15],18) ^ (w[i-15] >> 3);
        s1 = rotate(w[i-2],17) ^ rotate(w[i-2],19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a=d->h[0]; b=d->h[1]; c=d->h[2]; k=d->h[3];
    e=d->h[4]; f=d->h[5]; g=d->h[6]; h=d->h[7];
    for (i = 0; i < 64; ++i) {
        s1=rotate(e,6)^rotate(e,11)^rotate(e,25);
        s0=rotate(a,2)^rotate(a,13)^rotate(a,22);
        t1=h+s1+((e&f)^((~e)&g))+sha_k[i]+w[i];
        t2=s0+((a&b)^(a&c)^(b&c));
        h=g; g=f; f=e; e=k+t1; k=c; c=b; b=a; a=t1+t2;
    }
    d->h[0]+=a; d->h[1]+=b; d->h[2]+=c; d->h[3]+=k;
    d->h[4]+=e; d->h[5]+=f; d->h[6]+=g; d->h[7]+=h;
}

static void sha_init(Digest *d)
{
    static const Word initial[8] = {
        0x6a09e667UL,0xbb67ae85UL,0x3c6ef372UL,0xa54ff53aUL,
        0x510e527fUL,0x9b05688cUL,0x1f83d9abUL,0x5be0cd19UL
    };
    memcpy(d->h, initial, sizeof initial);
    d->used=0;
    d->length=0;
}

static void sha_byte(Digest *d, unsigned char v)
{
    d->block[d->used++]=v;
    if (d->used == 64U) {
        sha_block(d);
        d->used=0;
    }
}

static void sha_add(Digest *d, const unsigned char *p, unsigned n)
{
    unsigned i;
    d->length += n;
    for (i=0; i<n; ++i)
        sha_byte(d,p[i]);
}

static void sha_hex(Digest *d, char hex[65])
{
    static const char digits[]="0123456789abcdef";
    /* Length is bounded by ARCHIVE_LIMIT; high 32 bits of bit length zero. */
    Word bits=(Word)(d->length*8UL), value;
    unsigned i,j;
    sha_byte(d,128);
    while (d->used != 56)
        sha_byte(d,0);
    for (i=0; i<4; ++i)
        sha_byte(d,0);
    for (i=0; i<4; ++i)
        sha_byte(d,(unsigned char)(bits >> (24U-8U*i)));
    for (i=0; i<8; ++i) {
        value=d->h[i];
        for (j=0; j<8; ++j)
            hex[i*8U+j]=digits[(value >> (28U-4U*j)) & 15U];
    }
    hex[64]='\0';
}

static Word crc_add(Word crc, const unsigned char *p, unsigned n)
{
    unsigned i,j;
    for (i=0; i<n; ++i) {
        crc ^= p[i];
        for (j=0; j<8; ++j) {
            if (crc & 1U)
                crc=(crc >> 1)^((Word)0xedb88320UL);
            else
                crc >>= 1;
        }
    }
    return crc;
}

void dms_research_hash_init(DmsResearchHash *hash)
{
    sha_init(&hash->digest);
    hash->crc=(Word)0xffffffffUL;
}
static int hash_add_bounded(DmsResearchHash *hash,const unsigned char *bytes,unsigned size,
    unsigned long limit)
{
    if (hash->digest.length>limit||(unsigned long)size>limit-hash->digest.length) return 0;
    sha_add(&hash->digest,bytes,size);
    hash->crc=crc_add(hash->crc,bytes,size);
    return 1;
}
int dms_research_hash_add(DmsResearchHash *hash,const unsigned char *bytes,unsigned size)
{
    return hash_add_bounded(hash,bytes,size,MEMBER_LIMIT);
}
int dms_research_hash_add_archive(DmsResearchHash *hash,const unsigned char *bytes,unsigned size)
{
    return hash_add_bounded(hash,bytes,size,ARCHIVE_LIMIT);
}
void dms_research_hash_finish(DmsResearchHash *hash,char sha256[65],unsigned long *crc32)
{
    sha_hex(&hash->digest,sha256);
    *crc32=(unsigned long)(hash->crc^(Word)0xffffffffUL);
}

/* One buffered, hashed pass per input stream. Hash/CRC are fed when a
   chunk is fetched, regardless of how many bytes the visitor consumes. */
struct DmsResearchStream {
    FILE *file;
    unsigned long left;
    unsigned at, used;
    unsigned char buffer[CHUNK];
    Word crc;
    Digest digest;
    int failed;
};

static void stream_init(DmsResearchStream *s, FILE *file, unsigned long size)
{
    s->file=file;
    s->left=size;
    s->at=s->used=0;
    s->crc=(Word)0xffffffffUL;
    s->failed=0;
    sha_init(&s->digest);
}

int dms_research_stream_get(DmsResearchStream *s)
{
    unsigned n;
    if (s->failed)
        return EOF;
    if (s->at==s->used) {
        if (!s->left)
            return EOF;
        n=(unsigned)(s->left>CHUNK?CHUNK:s->left);
        if (fread(s->buffer,1,n,s->file)!=n) {
            s->failed=1;
            return EOF;
        }
        s->left-=n;
        s->at=0;
        s->used=n;
        s->crc=crc_add(s->crc,s->buffer,n);
        sha_add(&s->digest,s->buffer,n);
    }
    return s->buffer[s->at++];
}

static int stream_finish(DmsResearchStream *s, char hash[65])
{
    while (dms_research_stream_get(s)!=EOF)
        ;
    if (s->failed || s->left)
        return 0;
    sha_hex(&s->digest,hash);
    return 1;
}

static unsigned le16(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static Word le32(const unsigned char *p)
{
    return (Word)p[0] | ((Word)p[1] << 8) |
           ((Word)p[2] << 16) | ((Word)p[3] << 24);
}

typedef struct Member {
    unsigned long offset, size;
    Word crc;
} Member;

static int exact(FILE *f, void *b, unsigned len)
{
    return fread(b,1,len,f)==len;
}

static int file_size(FILE *f, unsigned long *size)
{
    long end;
    if (fseek(f,0,SEEK_END) != 0 || (end=ftell(f)) < 0 ||
        fseek(f,0,SEEK_SET) != 0)
        return 0;
    *size=(unsigned long)end;
    return 1;
}

/* Validate exact local record, then consume bytes sequentially.
   Bounds use subtraction after checking offset, avoiding overflow. */
static DmsResearchEnvelopeStatus local_member(
    FILE *f, unsigned long total, unsigned long *position, const char *name,
    Member *m, char *manifest, char *delta_hash, DmsResearchVisit visit,
    void *context, DmsResearchStream *basis_stream)
{
    unsigned char h[30], actual[16];
    unsigned n;
    unsigned long i;
    char unused_hash[65];
    int c;
    DmsResearchStream stream;
    m->offset=*position;
    n=(unsigned)strlen(name);
    if (*position > total || total-*position < 30UL+n)
        return DMS_RESEARCH_ZIP;
    if (!exact(f,h,30) || !exact(f,actual,n))
        return DMS_RESEARCH_IO;
    if (le32(h)!=0x04034b50UL || le16(h+4)!=20 || le16(h+6)!=0 ||
        le16(h+8)!=0 || le16(h+10)!=0 || le16(h+12)!=33 ||
        le16(h+26)!=n || le16(h+28)!=0 || memcmp(actual,name,n)!=0 ||
        le32(h+18)!=le32(h+22))
        return DMS_RESEARCH_ZIP;
    m->size=le32(h+22);
    m->crc=le32(h+14);
    *position+=30UL+n;
    if (m->size>MEMBER_LIMIT || m->size>total-*position)
        return DMS_RESEARCH_ZIP;
    if (manifest && m->size>MANIFEST_LIMIT)
        return DMS_RESEARCH_MANIFEST;
    stream_init(&stream,f,m->size);
    if (manifest) {
        for (i=0;i<m->size;++i) {
            c=dms_research_stream_get(&stream);
            if (c==EOF)
                return DMS_RESEARCH_IO;
            manifest[i]=(char)c;
        }
        manifest[m->size]='\0';
    } else if (visit && basis_stream) {
        visit(context,&stream,basis_stream);
    }
    if (!stream_finish(&stream,delta_hash?delta_hash:unused_hash))
        return DMS_RESEARCH_IO;
    *position+=m->size;
    if ((stream.crc^(Word)0xffffffffUL)!=m->crc)
        return DMS_RESEARCH_ZIP;
    if (manifest && memchr(manifest,0,(size_t)m->size)!=NULL)
        return DMS_RESEARCH_MANIFEST;
    return DMS_RESEARCH_ENVELOPE_ONLY;
}

static int central_member(FILE *f, const char *name, const Member *m)
{
    unsigned char h[46], actual[16];
    unsigned n=(unsigned)strlen(name);
    return exact(f,h,46) && exact(f,actual,n) &&
        le32(h)==0x02014b50UL && le16(h+4)==20 && le16(h+6)==20 &&
        le16(h+8)==0 && le16(h+10)==0 && le16(h+12)==0 && le16(h+14)==33 &&
        le32(h+16)==m->crc && le32(h+20)==m->size && le32(h+24)==m->size &&
        le16(h+28)==n && le16(h+30)==0 && le16(h+32)==0 &&
        le16(h+34)==0 && le16(h+36)==0 && le32(h+38)==0x20UL &&
        le32(h+42)==m->offset && memcmp(actual,name,n)==0;
}

static int literal(const char **p, const char *expected)
{
    size_t n=strlen(expected);
    if (strncmp(*p,expected,n)!=0)
        return 0;
    *p+=n;
    return 1;
}

static int hex_value(const char **p, char dst[65])
{
    unsigned i;
    char c;
    for (i=0; i<64; ++i) {
        c=**p;
        if (!((c>='0' && c<='9') || (c>='a' && c<='f')))
            return 0;
        dst[i]=c;
        ++*p;
    }
    dst[64]='\0';
    return 1;
}

static int valid_anchor(const char *anchor, char profile)
{
    unsigned tick=0;
    const char *p=anchor;
    if (!strcmp(p,"first") || !strcmp(p,"buffered"))
        return 1;
    if (profile=='P' && !strcmp(p,"cue-consumed"))
        return 1;
    if (!literal(&p,"tick") || *p<'1' || *p>'9')
        return 0;
    while (*p>='0' && *p<='9' && tick<=40)
        tick=tick*10U+(unsigned)(*p++-'0');
    return *p=='\0' && tick>=2 && tick<=40;
}

/* Single fixed canonical manifest grammar, not a general JSON parser.
   Exact literals reject unknown/duplicate/reordered keys and coercion. */
static int parse_manifest(const char *p, DmsResearchEnvelope *out)
{
    unsigned n=0;
    if (!literal(&p,"{\"anchor\":\""))
        return 0;
    while (*p && *p!='"' && n<sizeof out->anchor-1)
        out->anchor[n++]=*p++;
    out->anchor[n]='\0';
    if (!literal(&p,"\",\"basis_sha256\":\"") ||
        !hex_value(&p,out->basis_sha256) ||
        !literal(&p,"\",\"delta_sha256\":\"") ||
        !hex_value(&p,out->delta_sha256) ||
        !literal(&p,"\",\"format\":\"d1-three-room-research\",\"profile\":\"") ||
        (*p!='A' && *p!='P'))
        return 0;
    out->profile=*p++;
    return valid_anchor(out->anchor,out->profile) &&
        literal(&p,"\",\"rules\":\"9e5f9c170830d58f0566a850b975109b0a899019\",\"version\":1}") &&
        *p=='\0';
}

static int check_basis(DmsResearchStream *basis, const DmsResearchEnvelope *result)
{
    static const char *registered[2]={
        "0d5b7e94664cd1e0545db0c82e665c8f615559f7e017a94ba7e0f37e46e3684c",
        "903ee735cbf7f51f55b5bc3731ef1d12f66a806e1b0294bfc72740935ec5ddef"
    };
    char hash[65];
    return strcmp(result->basis_sha256,registered[result->profile=='P'])==0 &&
        stream_finish(basis,hash) && fgetc(basis->file)==EOF &&
        !ferror(basis->file) && !strcmp(hash,result->basis_sha256);
}

DmsResearchEnvelopeStatus dms_research_visit_envelope(
    FILE *archive, FILE *basis, DmsResearchEnvelope *out,
    DmsResearchVisit visit, void *context)
{
    unsigned long total,pos=0,basis_size;
    unsigned char end[22];
    char manifest[MANIFEST_LIMIT+1], delta_hash[65];
    Member m[2];
    DmsResearchEnvelope result;
    DmsResearchEnvelopeStatus status;
    DmsResearchStream basis_stream;
    int basis_bounded;
    const unsigned long central_size=46UL+13UL+46UL+10UL;
    if (!archive || !basis || archive==basis || !out ||
        !file_size(archive,&total))
        return DMS_RESEARCH_IO;
    if (total>ARCHIVE_LIMIT)
        return DMS_RESEARCH_ZIP;
    basis_bounded=file_size(basis,&basis_size) && basis_size<=MEMBER_LIMIT;
    if (basis_bounded)
        stream_init(&basis_stream,basis,basis_size);
    memset(&result,0,sizeof result);
    status=local_member(archive,total,&pos,"manifest.json",m,manifest,NULL,
                        NULL,NULL,NULL);
    if (status!=DMS_RESEARCH_ENVELOPE_ONLY)
        return status;
    status=local_member(archive,total,&pos,"delta.json",m+1,NULL,delta_hash,
                        visit,context,basis_bounded?&basis_stream:NULL);
    if (status!=DMS_RESEARCH_ENVELOPE_ONLY)
        return status;
    if (total-pos!=central_size+22UL ||
        !central_member(archive,"manifest.json",m) ||
        !central_member(archive,"delta.json",m+1) || !exact(archive,end,22) ||
        le32(end)!=0x06054b50UL || le16(end+4)!=0 || le16(end+6)!=0 ||
        le16(end+8)!=2 || le16(end+10)!=2 || le32(end+12)!=central_size ||
        le32(end+16)!=pos || le16(end+20)!=0 ||
        fgetc(archive)!=EOF || ferror(archive))
        return DMS_RESEARCH_ZIP;
    if (!parse_manifest(manifest,&result))
        return DMS_RESEARCH_MANIFEST;
    if (strcmp(delta_hash,result.delta_sha256))
        return DMS_RESEARCH_DELTA_DIGEST;
    if (!basis_bounded || !check_basis(&basis_stream,&result))
        return DMS_RESEARCH_BASIS;
    result.delta_size=m[1].size;
    *out=result;
    return DMS_RESEARCH_ENVELOPE_ONLY;
}

DmsResearchEnvelopeStatus dms_research_check_envelope(
    FILE *archive, FILE *basis, DmsResearchEnvelope *out)
{
    return dms_research_visit_envelope(archive,basis,out,NULL,NULL);
}

const char *dms_research_envelope_status(DmsResearchEnvelopeStatus status)
{
    switch (status) {
    case DMS_RESEARCH_ENVELOPE_ONLY: return "ENVELOPE_ONLY";
    case DMS_RESEARCH_IO: return "IO";
    case DMS_RESEARCH_ZIP: return "ZIP";
    case DMS_RESEARCH_MANIFEST: return "MANIFEST";
    case DMS_RESEARCH_BASIS: return "BASIS";
    case DMS_RESEARCH_DELTA_DIGEST: return "DELTA_DIGEST";
    }
    return "UNKNOWN";
}
