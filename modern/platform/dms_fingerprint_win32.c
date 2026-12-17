#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <bcrypt.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include "dms_fingerprint_win32.h"

static int ordinary_info(FILE *f, BY_HANDLE_FILE_INFORMATION *info)
{
    HANDLE h;
    if (!f) return 0;
    h = (HANDLE)_get_osfhandle(_fileno(f));
    return h != INVALID_HANDLE_VALUE && GetFileType(h) == FILE_TYPE_DISK &&
        GetFileInformationByHandle(h, info) && info->nNumberOfLinks == 1 &&
        (info->nFileIndexHigh || info->nFileIndexLow) &&
        !(info->dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

static void set_object(const BY_HANDLE_FILE_INFORMATION *info, DmsReceiptObject *o)
{
    memset(o, 0, sizeof(*o));
    o->id.volume = info->dwVolumeSerialNumber;
    o->id.high = info->nFileIndexHigh;
    o->id.low = info->nFileIndexLow;
    o->size_high = info->nFileSizeHigh;
    o->size_low = info->nFileSizeLow;
}

int dms_win32_stream_info(FILE *f, DmsReceiptObject *out)
{
    BY_HANDLE_FILE_INFORMATION info;
    if (!out || !ordinary_info(f, &info)) return 0;
    set_object(&info, out);
    return 1;
}

static int same_info(const BY_HANDLE_FILE_INFORMATION *a, const BY_HANDLE_FILE_INFORMATION *b)
{
    return a->dwVolumeSerialNumber == b->dwVolumeSerialNumber &&
        a->nFileIndexHigh == b->nFileIndexHigh && a->nFileIndexLow == b->nFileIndexLow &&
        a->nFileSizeHigh == b->nFileSizeHigh && a->nFileSizeLow == b->nFileSizeLow &&
        CompareFileTime(&a->ftLastWriteTime, &b->ftLastWriteTime) == 0 &&
        CompareFileTime(&a->ftCreationTime, &b->ftCreationTime) == 0;
}

int dms_win32_fingerprint(FILE *f, DmsReceiptObject *out)
{
    BY_HANDLE_FILE_INFORMATION before, after;
    DmsReceiptObject result;
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    unsigned char bytes[4096], *storage = NULL;
    DWORD length = 0, got = 0;
    ULONGLONG remaining;
    size_t n;
    int ok = 0;
    if (!out || !ordinary_info(f, &before)) return 0;
    clearerr(f);
    if (fseek(f, 0L, SEEK_SET) != 0) return 0;
    set_object(&before, &result);
    remaining = ((ULONGLONG)before.nFileSizeHigh << 32) | before.nFileSizeLow;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
        BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&length,
                         sizeof(length), &got, 0) < 0 ||
        got != sizeof(length) || !length) goto done;
    storage = (unsigned char *)malloc(length);
    if (!storage || BCryptCreateHash(alg, &hash, storage, length, NULL, 0, 0) < 0) goto done;
    while (remaining) {
        n = remaining < sizeof(bytes) ? (size_t)remaining : sizeof(bytes);
        if (fread(bytes, 1U, n, f) != n ||
            BCryptHashData(hash, bytes, (ULONG)n, 0) < 0) goto done;
        remaining -= n;
    }
    /* An extra byte, an I/O error, or changed native metadata holds. */
    if (fgetc(f) != EOF || ferror(f) || !feof(f) ||
        BCryptFinishHash(hash, result.sha256, DMS_RECEIPT_DIGEST, 0) < 0 ||
        !ordinary_info(f, &after) || !same_info(&before, &after) ||
        fseek(f, 0L, SEEK_SET) != 0) goto done;
    *out = result;
    ok = 1;
done:
    if (hash) BCryptDestroyHash(hash);
    free(storage);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}
