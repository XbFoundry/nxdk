#ifndef OPENSSL_NXDK_SYS_STAT_H
#define OPENSSL_NXDK_SYS_STAT_H

#include <errno.h>
#include <sys/types.h>
#include <windows.h>

#define S_IFMT 0170000
#define S_IFDIR 0040000
#define S_IFREG 0100000
#define S_ISDIR(mode) (((mode) & S_IFMT) == S_IFDIR)
#define S_ISREG(mode) (((mode) & S_IFMT) == S_IFREG)

struct stat {
    mode_t st_mode;
    off_t st_size;
};

static inline int stat(const char *path, struct stat *result)
{
    WIN32_FILE_ATTRIBUTE_DATA attributes;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &attributes)) {
        errno = GetLastError() == ERROR_ACCESS_DENIED ? EACCES : ENOENT;
        return -1;
    }
    result->st_mode = attributes.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY
                          ? S_IFDIR
                          : S_IFREG;
    result->st_size =
        ((uint64_t)attributes.nFileSizeHigh << 32) | attributes.nFileSizeLow;
    return 0;
}

#endif
