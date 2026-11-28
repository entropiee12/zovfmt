#ifndef ZOVFMT_H
#define ZOVFMT_H

#include <stddef.h>

typedef struct ZovfmtError {
    size_t line;
    size_t column;
    char message[160];
} ZovfmtError;

/* Returns a malloc-allocated formatted string, or NULL on lexical failure. */
char *zovfmt_format(const char *source, ZovfmtError *error);

#endif
