/* Development probe only: metadata from an independently checked research
   envelope; never expose or accept any gameplay values or edit a file. */
#include "../core/dms_research_envelope.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    FILE *archive, *basis;
    DmsResearchEnvelope result, before;
    DmsResearchEnvelopeStatus status;
    if (argc!=3) {
        fprintf(stderr,"usage: d1_research_envelope_probe ARCHIVE BASIS\n");
        return 2;
    }
    archive=fopen(argv[1],"rb");
    basis=fopen(argv[2],"rb");
    if (!archive || !basis) {
        if (archive) fclose(archive);
        if (basis) fclose(basis);
        puts("REFUSE IO");
        return 1;
    }
    memset(&result,0x5a,sizeof result);
    memcpy(&before,&result,sizeof result);
    status=dms_research_check_envelope(archive,basis,&result);
    fclose(archive);
    fclose(basis);
    if (status!=DMS_RESEARCH_ENVELOPE_ONLY) {
        if (memcmp(&result,&before,sizeof result)!=0) {
            puts("ERROR OUTPUT_MUTATION");
            return 2;
        }
        printf("REFUSE %s\n",dms_research_envelope_status(status));
        return 1;
    }
    printf("ENVELOPE_ONLY %c %s %lu %s %s\n",result.profile,result.anchor,
           result.delta_size,result.basis_sha256,result.delta_sha256);
    return 0;
}
