#ifndef OPENSSL_NXDK_DIRENT_H
#define OPENSSL_NXDK_DIRENT_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

struct dirent {
    char d_name[MAX_PATH];
};

typedef struct {
    HANDLE search;
    WIN32_FIND_DATAA current;
    struct dirent entry;
    int first;
} DIR;

static inline DIR *opendir(const char *path)
{
    char pattern[MAX_PATH];
    int written = snprintf(pattern, sizeof(pattern), "%s\\*", path);
    if (written < 0 || (size_t)written >= sizeof(pattern)) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    DIR *directory = malloc(sizeof(*directory));
    if (directory == NULL)
        return NULL;
    directory->search = FindFirstFileA(pattern, &directory->current);
    if (directory->search == INVALID_HANDLE_VALUE) {
        free(directory);
        errno = GetLastError() == ERROR_ACCESS_DENIED ? EACCES : ENOENT;
        return NULL;
    }
    directory->first = 1;
    return directory;
}

static inline struct dirent *readdir(DIR *directory)
{
    if (!directory->first &&
        !FindNextFileA(directory->search, &directory->current)) {
        if (GetLastError() != ERROR_NO_MORE_FILES)
            errno = EIO;
        return NULL;
    }
    directory->first = 0;
    memcpy(directory->entry.d_name, directory->current.cFileName,
           sizeof(directory->entry.d_name));
    return &directory->entry;
}

static inline int closedir(DIR *directory)
{
    BOOL closed = FindClose(directory->search);
    free(directory);
    if (!closed) {
        errno = EIO;
        return -1;
    }
    return 0;
}

#endif
