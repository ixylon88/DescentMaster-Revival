/* Standalone synthetic diagnostic. No file contents are read or written. */
#include "../platform/dms_directory_chain_win32.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    DmsDirectoryChainReport report;
    DmsDirectoryChain *chain;
    int matched, closed;
    if (argc != 2) return 2;
    chain = dms_directory_chain_open(argv[1], &report);
    printf("status=%d acquired=%lu\n", (int)report.status,
           (unsigned long)report.acquired);
    fflush(stdout);
    if (!chain) return report.status == DMS_CHAIN_ARGUMENT ? 2 : 1;
    /* Permit a synthetic driver to attempt ordinary competing access
       while all prefix handles stay held. No mutation by this program. */
    matched = getchar() == 'c' && dms_directory_chain_matches(chain);
    closed = dms_directory_chain_close(chain);
    printf("matched=%d closed=%d\n", matched, closed);
    return matched && closed ? 0 : 1;
}
