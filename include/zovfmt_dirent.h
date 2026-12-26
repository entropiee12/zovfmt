#ifndef ZOVFMT_DIRENT_H
#define ZOVFMT_DIRENT_H

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

/* Keep platform calls here; traversal and writing policy belong in Zov. */
static inline const char *zovfmt_readdir_name(DIR *directory)
{
    struct dirent *entry = readdir(directory);
    return entry == NULL ? NULL : entry->d_name;
}

static inline int zovfmt_path_separator(int byte)
{
#ifdef _WIN32
    if (byte == '\\')
        return 1;
#endif
    return byte == '/';
}

static inline int zovfmt_is_link(const char *path)
{
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
#else
    struct stat info;
    return lstat(path, &info) == 0 && S_ISLNK(info.st_mode);
#endif
}

static inline int zovfmt_stat_mode(const char *path, unsigned int *mode_out)
{
#ifdef _WIN32
    struct _stat64 info;
    if (zovfmt_is_link(path) || _stat64(path, &info) != 0 || (info.st_mode & _S_IFMT) != _S_IFREG)
        return -1;
    *mode_out = (unsigned int)info.st_mode;
#else
    struct stat info;
    if (lstat(path, &info) != 0 || !S_ISREG(info.st_mode))
        return -1;
    *mode_out = (unsigned int)(info.st_mode & 07777);
#endif
    return 0;
}

static inline int zovfmt_fchmod(int fd, unsigned int mode)
{
#ifdef _WIN32
    (void)fd;
    /* Windows has no POSIX mode bits. Do not replace a read-only file. */
    return (mode & _S_IWRITE) != 0 ? 0 : -1;
#else
    return fchmod(fd, (mode_t)mode);
#endif
}

static inline int zovfmt_tempfile(char *path, size_t capacity, const char *prefix)
{
#ifdef _WIN32
    char directory[MAX_PATH];
    DWORD length = GetTempPathA((DWORD)sizeof(directory), directory);
    if (length == 0 || length >= sizeof(directory))
        return -1;
    int written = snprintf(path, capacity, "%s%sXXXXXX", directory, prefix);
    if (written < 0 || (size_t)written >= capacity)
        return -1;
    if (!_mktemp(path))
        return -1;
    return _open(path, _O_CREAT | _O_EXCL | _O_RDWR | _O_BINARY,
                 _S_IREAD | _S_IWRITE);
#else
    const char *directory = getenv("TMPDIR");
    if (directory == NULL || directory[0] == '\0')
        directory = "/tmp";
    int written = snprintf(path, capacity, "%s/%sXXXXXX", directory, prefix);
    if (written < 0 || (size_t)written >= capacity)
        return -1;
    return mkstemp(path);
#endif
}

static inline int zovfmt_mkstemp(char *path)
{
#ifdef _WIN32
    if (!_mktemp(path))
        return -1;
    return _open(path, _O_CREAT | _O_EXCL | _O_RDWR | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
    return mkstemp(path);
#endif
}

static inline int zovfmt_write_bytes(const char *path, const void *bytes, size_t length)
{
    FILE *stream = fopen(path, "wb");
    if (stream == NULL)
        return -1;
    size_t written = fwrite(bytes, 1, length, stream);
    int closed = fclose(stream);
    return written == length && closed == 0 ? 0 : -1;
}

static inline FILE *zovfmt_fdopen(int fd)
{
#ifdef _WIN32
    return _fdopen(fd, "wb");
#else
    return fdopen(fd, "wb");
#endif
}

static inline void zovfmt_close(int fd)
{
#ifdef _WIN32
    _close(fd);
#else
    close(fd);
#endif
}

static inline void zovfmt_unlink(const char *path)
{
#ifdef _WIN32
    _unlink(path);
#else
    unlink(path);
#endif
}

static inline int zovfmt_replace(const char *from, const char *to)
{
#ifdef _WIN32
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
#else
    return rename(from, to);
#endif
}

static inline void zovfmt_binary_stdio(void)
{
#ifdef _WIN32
    _setmode(0, _O_BINARY);
    _setmode(1, _O_BINARY);
#endif
}

static inline int zovfmt_read_stdin(void *buf, unsigned int capacity)
{
#ifdef _WIN32
    return _read(0, buf, capacity);
#else
    return (int)read(0, buf, capacity);
#endif
}

/* Pipes and redirected files retain the stdin formatter interface. */
static inline int zovfmt_stdin_is_stream(void)
{
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD kind = GetFileType(input);
    return kind == FILE_TYPE_DISK || kind == FILE_TYPE_PIPE;
#else
    struct stat info;
    return fstat(0, &info) == 0 && !S_ISCHR(info.st_mode);
#endif
}

#endif
