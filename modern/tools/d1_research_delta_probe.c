/* Development-only logical grammar probe. Neither output nor exit 0
   grants candidate validation, editor admission, or write permission. */
#include "../core/dms_research_delta.h"
#include <stdio.h>
#include <string.h>

int main(int argc,char **argv)
{
    FILE *archive,*basis;
    DmsResearchDeltaInfo result,before;
    DmsResearchDeltaStatus status;
    if (argc!=3) {
        fprintf(stderr,"usage: d1_research_delta_probe ARCHIVE BASIS\n");
        return 2;
    }
    archive=fopen(argv[1],"rb"); basis=fopen(argv[2],"rb");
    if (!archive||!basis) {
        if (archive) fclose(archive);
        if (basis) fclose(basis);
        puts("REFUSE IO"); return 1;
    }
    memset(&result,0x5a,sizeof result); memcpy(&before,&result,sizeof result);
    status=dms_research_check_delta(archive,basis,&result);
    fclose(archive); fclose(basis);
    if (status!=DMS_DELTA_FIELDS_ONLY) {
        if (memcmp(&result,&before,sizeof result)) {
            puts("ERROR OUTPUT_MUTATION"); return 2;
        }
        printf("REFUSE %s\n",dms_research_delta_status(status)); return 1;
    }
    printf("FIELDS_ONLY %c %s %u %u %u %lu %s %s\n",
           result.envelope.profile,result.envelope.anchor,result.scalar_count,
           result.collection_count,result.collection_leaf_count,result.envelope.delta_size,
           result.envelope.basis_sha256,result.envelope.delta_sha256);
    return 0;
}
