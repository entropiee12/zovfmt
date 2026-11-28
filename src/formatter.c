#include "zovfmt.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum TokenKind {
    TOK_WORD,
    TOK_LITERAL,
    TOK_OPERATOR,
    TOK_PUNCT,
    TOK_OPEN,
    TOK_CLOSE,
    TOK_COMMENT
} TokenKind;

typedef struct Token {
    TokenKind kind;
    const char *start;
    size_t length;
    size_t line;
    size_t column;
} Token;

typedef struct Tokens {
    Token *items;
    size_t length;
    size_t capacity;
} Tokens;

typedef struct Buffer {
    char *data;
    size_t length;
    size_t capacity;
    size_t column;
    size_t indent;
    int line_start;
} Buffer;

static int fail(ZovfmtError *error, size_t line, size_t column,
                const char *message)
{
    if (error) {
        error->line = line;
        error->column = column;
        snprintf(error->message, sizeof(error->message), "%s", message);
    }
    return 0;
}

static int grow(void **data, size_t *capacity, size_t need, size_t item_size)
{
    size_t next;
    void *replacement;
    if (*capacity >= need)
        return 1;
    next = *capacity ? *capacity : 32;
    while (next < need) {
        if (next > ((size_t)-1) / 2)
            return 0;
        next *= 2;
    }
    replacement = realloc(*data, next * item_size);
    if (!replacement)
        return 0;
    *data = replacement;
    *capacity = next;
    return 1;
}

static int add_token(Tokens *tokens, TokenKind kind, const char *start,
                     size_t length, size_t line, size_t column)
{
    Token token;
    if (!grow((void **)&tokens->items, &tokens->capacity,
              tokens->length + 1, sizeof(*tokens->items)))
        return 0;
    token.kind = kind;
    token.start = start;
    token.length = length;
    token.line = line;
    token.column = column;
    tokens->items[tokens->length++] = token;
    return 1;
}

static int is_ident_start(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int is_ident_continue(unsigned char c)
{
    return is_ident_start(c) || (c >= '0' && c <= '9');
}

static int is_number_continue(unsigned char c)
{
    return is_ident_continue(c) || c == '.';
}

static int operator_length(const char *p)
{
    static const char *const operators[] = {
        "<<=", ">>=", "=+", "=-", "=*", "=/", "=%", "=&", "=|",
        "=^", "==", "!=", "<=", ">=", "&&", "||", "::", "=>",
        "..", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
        "<<", ">>", NULL
    };
    size_t i;
    for (i = 0; operators[i]; i++) {
        size_t n = strlen(operators[i]);
        if (strncmp(p, operators[i], n) == 0)
            return (int)n;
    }
    return 0;
}

static int tokenize(const char *source, Tokens *tokens, ZovfmtError *error)
{
    const char *p = source;
    size_t line = 1, column = 1;
    while (*p) {
        const char *start = p;
        size_t start_line = line, start_column = column;
        unsigned char c = (unsigned char)*p;
        TokenKind kind;
        size_t length = 1;

        if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') {
            p++;
            column++;
            continue;
        }
        if (c == '\n') {
            p++;
            line++;
            column = 1;
            continue;
        }
        if (p[0] == '/' && p[1] == '/') {
            kind = TOK_COMMENT;
            p += 2;
            column += 2;
            while (*p && *p != '\n') {
                p++;
                column++;
            }
            length = (size_t)(p - start);
        } else if (p[0] == '/' && p[1] == '*') {
            kind = TOK_COMMENT;
            p += 2;
            column += 2;
            while (*p && !(p[0] == '*' && p[1] == '/')) {
                if (*p == '\n') {
                    p++;
                    line++;
                    column = 1;
                } else {
                    p++;
                    column++;
                }
            }
            if (!*p)
                return fail(error, start_line, start_column,
                            "unterminated block comment");
            p += 2;
            column += 2;
            length = (size_t)(p - start);
        } else if (c == '"' || c == '\'') {
            int quote = c;
            kind = TOK_LITERAL;
            p++;
            column++;
            while (*p && *p != quote) {
                if (*p == '\n' && quote == '"')
                    return fail(error, start_line, start_column,
                                "newline in string literal");
                if (*p == '\\' && p[1]) {
                    if (p[1] == '\n') {
                        p += 2;
                        line++;
                        column = 1;
                    } else {
                        p += 2;
                        column += 2;
                    }
                } else {
                    p++;
                    column++;
                }
            }
            if (*p != quote)
                return fail(error, start_line, start_column,
                            "unterminated string or character literal");
            p++;
            column++;
            length = (size_t)(p - start);
        } else if (is_ident_start(c)) {
            kind = TOK_WORD;
            p++;
            column++;
            while (is_ident_continue((unsigned char)*p)) {
                p++;
                column++;
            }
            length = (size_t)(p - start);
        } else if (c >= '0' && c <= '9') {
            kind = TOK_LITERAL;
            p++;
            column++;
            while (is_number_continue((unsigned char)*p)) {
                if (*p == '.' && p[1] == '.')
                    break;
                p++;
                column++;
            }
            length = (size_t)(p - start);
        } else {
            int op_len = operator_length(p);
            if (op_len) {
                kind = TOK_OPERATOR;
                length = (size_t)op_len;
            } else if (strchr("=+-*/%&|^<>!?~", c)) {
                kind = TOK_OPERATOR;
            } else if (strchr("()[]{}", c)) {
                kind = (c == '(' || c == '[' || c == '{') ? TOK_OPEN : TOK_CLOSE;
            } else if (strchr(",;:.", c)) {
                kind = TOK_PUNCT;
            } else {
                return fail(error, line, column, "unsupported source character");
            }
            p += length;
            column += length;
        }
        if (!add_token(tokens, kind, start, length, start_line, start_column))
            return fail(error, line, column, "out of memory while tokenizing");
    }
    return 1;
}

static int reserve(Buffer *buffer, size_t extra)
{
    return grow((void **)&buffer->data, &buffer->capacity,
                buffer->length + extra + 1, sizeof(*buffer->data));
}

static int append_n(Buffer *buffer, const char *text, size_t length)
{
    size_t i;
    if (!reserve(buffer, length))
        return 0;
    if (buffer->line_start && length) {
        size_t n = buffer->indent * 4;
        size_t j;
        if (!reserve(buffer, n))
            return 0;
        for (j = 0; j < n; j++)
            buffer->data[buffer->length++] = ' ';
        buffer->column = n;
        buffer->line_start = 0;
    }
    for (i = 0; i < length; i++) {
        char c = text[i];
        buffer->data[buffer->length++] = c;
        if (c == '\n') {
            buffer->column = 0;
            buffer->line_start = 1;
        } else {
            buffer->column++;
        }
    }
    buffer->data[buffer->length] = '\0';
    return 1;
}

static int append_token(Buffer *buffer, const Token *token)
{
    return append_n(buffer, token->start, token->length);
}

static int append_raw_newline(Buffer *buffer)
{
    if (!reserve(buffer, 1))
        return 0;
    buffer->data[buffer->length++] = '\n';
    buffer->data[buffer->length] = '\0';
    buffer->column = 0;
    buffer->line_start = 1;
    return 1;
}

static int newline(Buffer *buffer, int blank)
{
    size_t n = 0;
    while (buffer->length > n && buffer->data[buffer->length - 1 - n] == '\n')
        n++;
    if (n >= (size_t)(blank ? 2 : 1))
        return 1;
    return append_raw_newline(buffer);
}

static int token_is(const Token *token, const char *text)
{
    size_t n = strlen(text);
    return token && token->length == n && memcmp(token->start, text, n) == 0;
}

static int wordlike(const Token *token)
{
    return token && (token->kind == TOK_WORD || token->kind == TOK_LITERAL);
}

static int binary_operator(const Token *token)
{
    static const char *const ops[] = {
        "=", "+", "-", "*", "/", "%", "&", "|", "^", "<", ">",
        "==", "!=", "<=", ">=", "&&", "||", "=+", "=-", "=*",
        "=/", "=%", "=&", "=|", "=^", "+=", "-=", "*=", "/=",
        "%=", "&=", "|=", "^=", "<<", ">>", "<<=", ">>=", "=>",
        "orelse", NULL
    };
    size_t i;
    for (i = 0; ops[i]; i++)
        if (token_is(token, ops[i]))
            return 1;
    return 0;
}

static int control_word(const Token *token)
{
    return token_is(token, "if") || token_is(token, "while") ||
           token_is(token, "for") || token_is(token, "match");
}

static int format_tokens(const Tokens *tokens, Buffer *out, ZovfmtError *error)
{
    size_t i;
    size_t parens = 0, brackets = 0, braces = 0;
    const Token *previous = NULL;
    for (i = 0; i < tokens->length; i++) {
        const Token *token = &tokens->items[i];
        const Token *next = i + 1 < tokens->length ? &tokens->items[i + 1] : NULL;

        if (token->kind == TOK_COMMENT) {
            int line_comment = token->length >= 2 && token->start[1] == '/';
            if (!out->line_start && out->length &&
                out->data[out->length - 1] != ' ' &&
                out->data[out->length - 1] != '\n' &&
                !append_n(out, " ", 1))
                goto oom;
            if (!append_token(out, token))
                goto oom;
            if (line_comment || memchr(token->start, '\n', token->length)) {
                if (!newline(out, 0))
                    goto oom;
            } else if (next && !newline(out, 0) && !append_n(out, " ", 1)) {
                goto oom;
            }
            previous = token;
            continue;
        }

        if (token_is(token, "{")) {
            if (!out->line_start && out->length &&
                out->data[out->length - 1] != ' ' &&
                out->data[out->length - 1] != '\n' &&
                !append_n(out, " ", 1))
                goto oom;
            if (!append_token(out, token))
                goto oom;
            if (next && token_is(next, "}")) {
                if (!append_token(out, next))
                    goto oom;
                i++;
                previous = next;
                continue;
            }
            braces++;
            out->indent++;
            if (!newline(out, 0))
                goto oom;
            previous = token;
            continue;
        }

        if (token_is(token, "}")) {
            if (!braces)
                return fail(error, token->line, token->column,
                            "unmatched closing brace");
            braces--;
            if (out->indent)
                out->indent--;
            if (!newline(out, 0) || !append_token(out, token))
                goto oom;
            if (next && (token_is(next, "else") || token_is(next, ";") ||
                         token_is(next, ",") || token_is(next, ")") ||
                         token_is(next, "]"))) {
                /* The following token belongs to the same construct. */
                if (token_is(next, "else") && !append_n(out, " ", 1))
                    goto oom;
            } else if (!newline(out, braces == 0)) {
                goto oom;
            }
            previous = token;
            continue;
        }

        if (token_is(token, "(")) {
            if (previous && (control_word(previous) || token_is(previous, "fn")) && !out->line_start &&
                out->data[out->length - 1] != ' ' &&
                !append_n(out, " ", 1))
                goto oom;
            if (!append_token(out, token))
                goto oom;
            parens++;
            previous = token;
            continue;
        }
        if (token_is(token, ")")) {
            if (!parens)
                return fail(error, token->line, token->column,
                            "unmatched closing parenthesis");
            if (!append_token(out, token))
                goto oom;
            parens--;
            previous = token;
            continue;
        }
        if (token_is(token, "[")) {
            if (!append_token(out, token))
                goto oom;
            brackets++;
            previous = token;
            continue;
        }
        if (token_is(token, "]")) {
            if (!brackets)
                return fail(error, token->line, token->column,
                            "unmatched closing bracket");
            if (!append_token(out, token))
                goto oom;
            brackets--;
            previous = token;
            continue;
        }

        if (token_is(token, ";")) {
            if (!append_token(out, token))
                goto oom;
            if (next && next->kind == TOK_COMMENT && next->line == token->line) {
                if (!append_n(out, " ", 1))
                    goto oom;
            } else if (braces && !parens && !brackets) {
                if (!newline(out, 0))
                    goto oom;
            } else if (!braces) {
                if (!newline(out, 1))
                    goto oom;
            } else if (!append_n(out, " ", 1)) {
                goto oom;
            }
            previous = token;
            continue;
        }
        if (token_is(token, ",")) {
            if (!append_token(out, token))
                goto oom;
            if (next && next->kind == TOK_COMMENT && next->line == token->line) {
                if (!append_n(out, " ", 1))
                    goto oom;
            } else if (braces && !parens && !brackets) {
                if (!newline(out, 0))
                    goto oom;
            } else if (!append_n(out, " ", 1)) {
                goto oom;
            }
            previous = token;
            continue;
        }
        if (token_is(token, ":")) {
            if (!append_token(out, token) || !append_n(out, " ", 1))
                goto oom;
            previous = token;
            continue;
        }
        if (token_is(token, ".") || token_is(token, "::")) {
            if (!append_token(out, token))
                goto oom;
            previous = token;
            continue;
        }

        if (binary_operator(token)) {
            int unary = (token_is(token, "-") || token_is(token, "*") ||
                         token_is(token, "&") || token_is(token, "!") ||
                         token_is(token, "~")) &&
                        (!previous || token_is(previous, "(") ||
                         token_is(previous, "[") || token_is(previous, "{") ||
                         token_is(previous, ",") || token_is(previous, ":") ||
                         binary_operator(previous) ||
                         (token_is(token, "*") && token_is(previous, "nullable")));
            int nullable_pointer = unary && token_is(token, "*") &&
                                   token_is(previous, "nullable");
            if (!unary && !out->line_start && out->length &&
                out->data[out->length - 1] != ' ' &&
                out->data[out->length - 1] != '\n' &&
                !append_n(out, " ", 1))
                goto oom;
            if (nullable_pointer && !out->line_start && out->length &&
                out->data[out->length - 1] != ' ' &&
                out->data[out->length - 1] != '\n' &&
                !append_n(out, " ", 1))
                goto oom;
            if (!append_token(out, token))
                goto oom;
            if (!unary && !append_n(out, " ", 1))
                goto oom;
            previous = token;
            continue;
        }

        if (previous && (token_is(previous, ")") || token_is(previous, "]")) &&
            wordlike(token) && !out->line_start && out->length &&
            out->data[out->length - 1] != ' ' &&
            out->data[out->length - 1] != '\n' &&
            !append_n(out, " ", 1))
            goto oom;
        if (previous && token_is(previous, "nullable") && token_is(token, "*") &&
            !out->line_start && out->length &&
            out->data[out->length - 1] != ' ' &&
            !append_n(out, " ", 1))
            goto oom;
        if (previous &&
            ((wordlike(previous) && wordlike(token)) ||
             (previous->kind == TOK_COMMENT && !out->line_start)) &&
            !out->line_start && out->length &&
            out->data[out->length - 1] != ' ' &&
            out->data[out->length - 1] != '\n' &&
            !append_n(out, " ", 1))
            goto oom;
        if (!append_token(out, token))
            goto oom;
        previous = token;
    }
    if (braces || parens || brackets)
        return fail(error, 1, 1, "unclosed delimiter");
    while (out->length && out->data[out->length - 1] == '\n') {
        out->length--;
        out->column = 0;
    }
    if (out->data)
        out->data[out->length] = '\0';
    if (out->length && !append_raw_newline(out))
        goto oom;
    if (!reserve(out, 0))
        goto oom;
    if (!out->data)
        out->data = calloc(1, 1);
    return out->data != NULL;

oom:
    return fail(error, 1, 1, "out of memory while formatting");
}

char *zovfmt_format(const char *source, ZovfmtError *error)
{
    Tokens tokens = {0};
    Buffer output = {0};
    char *result = NULL;
    if (error)
        memset(error, 0, sizeof(*error));
    if (!source) {
        fail(error, 1, 1, "source is null");
        return NULL;
    }
    if (!tokenize(source, &tokens, error))
        goto done;
    if (!format_tokens(&tokens, &output, error))
        goto done;
    result = output.data;
    output.data = NULL;
done:
    free(tokens.items);
    free(output.data);
    return result;
}
