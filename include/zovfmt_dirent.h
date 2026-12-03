#ifndef ZOVFMT_DIRENT_H
#define ZOVFMT_DIRENT_H

#include <dirent.h>
#include <sys/stat.h>

/* The Zov C importer treats struct dirent as opaque. Keep this tiny ABI
 * adapter here; directory traversal and all formatter behavior stay in Zov. */
static inline const char *zovfmt_readdir_name(DIR *directory)
{
    struct dirent *entry = readdir(directory);
    return entry == NULL ? NULL : entry->d_name;
}

static inline int zovfmt_stat_mode(const char *path, unsigned int *mode_out)
{
    struct stat info;
    if (lstat(path, &info) != 0 || !S_ISREG(info.st_mode))
        return -1;
    *mode_out = (unsigned int)(info.st_mode & 07777);
    return 0;
}

static inline int zovfmt_fchmod(int fd, unsigned int mode)
{
    return fchmod(fd, (mode_t)mode);
}

/* Pipes and redirected files retain the stdin formatter interface. */
static inline int zovfmt_stdin_is_stream(void)
{
    struct stat info;
    return fstat(0, &info) == 0 && !S_ISCHR(info.st_mode);
}

#endif
