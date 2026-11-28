#define _POSIX_C_SOURCE 200809L

#include "zovfmt.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct Options {
    int check;
    int diff;
    const char *stdin_path;
} Options;

static int changed_any;
static int errors_any;

static char *read_stream(FILE *stream, size_t *length)
{
    size_t used = 0, capacity = 8192;
    char *data = malloc(capacity + 1);
    if (!data)
        return NULL;
    for (;;) {
        size_t count;
        if (used == capacity) {
            size_t next = capacity * 2;
            char *replacement = realloc(data, next + 1);
            if (!replacement) {
                free(data);
                return NULL;
            }
            data = replacement;
            capacity = next;
        }
        count = fread(data + used, 1, capacity - used, stream);
        used += count;
        if (count == 0) {
            if (ferror(stream)) {
                free(data);
                return NULL;
            }
            break;
        }
    }
    data[used] = '\0';
    *length = used;
    return data;
}

static int write_atomic(const char *path, const char *data, size_t length,
                        mode_t mode)
{
    size_t n = strlen(path);
    char *temporary = malloc(n + sizeof(".zovfmt.XXXXXX"));
    int fd, ok = 0;
    FILE *stream;
    if (!temporary)
        return 0;
    memcpy(temporary, path, n);
    memcpy(temporary + n, ".zovfmt.XXXXXX", sizeof(".zovfmt.XXXXXX"));
    fd = mkstemp(temporary);
    if (fd < 0) {
        free(temporary);
        return 0;
    }
    if (fchmod(fd, mode & 07777) != 0) {
        close(fd);
        unlink(temporary);
        free(temporary);
        return 0;
    }
    stream = fdopen(fd, "wb");
    if (!stream) {
        close(fd);
        unlink(temporary);
        free(temporary);
        return 0;
    }
    if (fwrite(data, 1, length, stream) == length && fflush(stream) == 0 &&
        fsync(fileno(stream)) == 0) {
        if (fclose(stream) == 0 && rename(temporary, path) == 0)
            ok = 1;
    } else {
        fclose(stream);
    }
    if (!ok)
        unlink(temporary);
    free(temporary);
    return ok;
}

static size_t count_lines(const char *text)
{
    size_t n = 0;
    const char *p;
    for (p = text; *p; p++)
        if (*p == '\n')
            n++;
    return n ? n : 1;
}

static void print_diff(const char *path, const char *before, const char *after)
{
    const char *p;
    size_t old_lines = count_lines(before), new_lines = count_lines(after);
    printf("--- %s\n+++ %s (zovfmt)\n@@ -1,%lu +1,%lu @@\n",
           path, path, (unsigned long)old_lines, (unsigned long)new_lines);
    for (p = before; *p;) {
        const char *end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p + 1) : strlen(p);
        putchar('-');
        fwrite(p, 1, n, stdout);
        if (!end)
            putchar('\n');
        p += n;
    }
    for (p = after; *p;) {
        const char *end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p + 1) : strlen(p);
        putchar('+');
        fwrite(p, 1, n, stdout);
        if (!end)
            putchar('\n');
        p += n;
    }
}

static int process_buffer(const char *path, const char *source, size_t size,
                          const Options *options, mode_t mode)
{
    ZovfmtError error;
    char *formatted = zovfmt_format(source, &error);
    size_t formatted_size;
    int differs;
    if (!formatted) {
        fprintf(stderr, "%s:%lu:%lu: %s\n", path,
                (unsigned long)(error.line ? error.line : 1),
                (unsigned long)(error.column ? error.column : 1),
                error.message[0] ? error.message : "formatting failed");
        errors_any = 1;
        return 0;
    }
    formatted_size = strlen(formatted);
    differs = size != formatted_size || memcmp(source, formatted, size) != 0;
    if (differs) {
        changed_any = 1;
        if (options->diff) {
            print_diff(path, source, formatted);
        } else if (!options->check && mode != (mode_t)-1) {
            if (!write_atomic(path, formatted, formatted_size, mode)) {
                fprintf(stderr, "%s: cannot replace file: %s\n", path,
                        strerror(errno));
                errors_any = 1;
            }
        } else if (!options->check && mode == (mode_t)-1) {
            if (fwrite(formatted, 1, formatted_size, stdout) != formatted_size) {
                fprintf(stderr, "stdout: write failed\n");
                errors_any = 1;
            }
        }
    } else if (!options->check && !options->diff && mode == (mode_t)-1) {
        if (fwrite(source, 1, size, stdout) != size) {
            fprintf(stderr, "stdout: write failed\n");
            errors_any = 1;
        }
    }
    free(formatted);
    return !errors_any;
}

static int has_zov_extension(const char *path)
{
    size_t n = strlen(path);
    return n >= 4 && strcmp(path + n - 4, ".zov") == 0;
}

static char *join_path(const char *directory, const char *name)
{
    size_t a = strlen(directory), b = strlen(name);
    int slash = a && directory[a - 1] != '/';
    char *joined = malloc(a + (size_t)slash + b + 1);
    if (!joined)
        return NULL;
    memcpy(joined, directory, a);
    if (slash)
        joined[a++] = '/';
    memcpy(joined + a, name, b + 1);
    return joined;
}

static int process_path(const char *path, const Options *options)
{
    struct stat st;
    FILE *stream;
    char *source;
    size_t size;
    if (lstat(path, &st) != 0) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        errors_any = 1;
        return 0;
    }
    if (S_ISLNK(st.st_mode)) {
        fprintf(stderr, "%s: skipping symbolic link\n", path);
        return 1;
    }
    if (S_ISDIR(st.st_mode)) {
        DIR *directory = opendir(path);
        struct dirent *entry;
        int ok = 1;
        if (!directory) {
            fprintf(stderr, "%s: %s\n", path, strerror(errno));
            errors_any = 1;
            return 0;
        }
        while ((entry = readdir(directory)) != NULL) {
            char *child;
            struct stat child_st;
            if (strcmp(entry->d_name, ".") == 0 ||
                strcmp(entry->d_name, "..") == 0)
                continue;
            child = join_path(path, entry->d_name);
            if (!child) {
                errors_any = 1;
                ok = 0;
                continue;
            }
            if (lstat(child, &child_st) == 0 && S_ISDIR(child_st.st_mode)) {
                if (!process_path(child, options))
                    ok = 0;
            } else if (has_zov_extension(child)) {
                if (!process_path(child, options))
                    ok = 0;
            }
            free(child);
        }
        closedir(directory);
        return ok;
    }
    if (!S_ISREG(st.st_mode)) {
        fprintf(stderr, "%s: not a regular file\n", path);
        errors_any = 1;
        return 0;
    }
    stream = fopen(path, "rb");
    if (!stream) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        errors_any = 1;
        return 0;
    }
    source = read_stream(stream, &size);
    if (fclose(stream) != 0 || !source) {
        fprintf(stderr, "%s: cannot read file\n", path);
        free(source);
        errors_any = 1;
        return 0;
    }
    process_buffer(path, source, size, options, st.st_mode);
    free(source);
    return !errors_any;
}

static void usage(FILE *stream)
{
    fprintf(stream,
            "Usage: zovfmt [--check | --diff] [--stdin-filepath PATH] [PATH ...]\n"
            "Format Zov source files in place, or read stdin and write stdout.\n"
            "Directories are searched recursively for .zov files.\n");
}

int main(int argc, char **argv)
{
    Options options = {0, 0, "<stdin>"};
    const char **paths = calloc((size_t)argc, sizeof(*paths));
    size_t path_count = 0, i;
    int parse_options = 1;
    if (!paths) {
        fprintf(stderr, "zovfmt: out of memory\n");
        return 2;
    }
    for (i = 1; i < (size_t)argc; i++) {
        const char *arg = argv[i];
        if (parse_options && strcmp(arg, "--") == 0) {
            parse_options = 0;
        } else if (parse_options && strcmp(arg, "--help") == 0) {
            usage(stdout);
            free(paths);
            return 0;
        } else if (parse_options && strcmp(arg, "--version") == 0) {
            puts("zovfmt 0.1.0-dev");
            free(paths);
            return 0;
        } else if (parse_options && strcmp(arg, "--check") == 0) {
            options.check = 1;
        } else if (parse_options && strcmp(arg, "--diff") == 0) {
            options.diff = 1;
        } else if (parse_options && strcmp(arg, "--stdin-filepath") == 0) {
            if (++i >= (size_t)argc) {
                fprintf(stderr, "zovfmt: --stdin-filepath requires a path\n");
                free(paths);
                return 2;
            }
            options.stdin_path = argv[i];
        } else if (parse_options && arg[0] == '-') {
            fprintf(stderr, "zovfmt: unknown option: %s\n", arg);
            usage(stderr);
            free(paths);
            return 2;
        } else {
            paths[path_count++] = arg;
        }
    }
    if (options.check && options.diff) {
        fprintf(stderr, "zovfmt: --check and --diff cannot be combined\n");
        free(paths);
        return 2;
    }
    if (!path_count) {
        size_t length;
        char *source = read_stream(stdin, &length);
        if (!source) {
            fprintf(stderr, "%s: cannot read stdin\n", options.stdin_path);
            free(paths);
            return 2;
        }
        process_buffer(options.stdin_path, source, length, &options, (mode_t)-1);
        free(source);
    } else {
        for (i = 0; i < path_count; i++)
            process_path(paths[i], &options);
    }
    free(paths);
    if (errors_any)
        return 2;
    if (changed_any && (options.check || options.diff))
        return 1;
    return 0;
}
