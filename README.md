# zovfmt

**Status:** Early development prototype. The formatter is written in Zov and is not production-ready.

zovfmt formats source files for the [Zov programming language](https://github.com/entropiee12/zov). Its application logic, lossless lexer, syntax parser, layout pass, and command-line interface are implemented in `src/main.zov`. Zov's C interoperability is used only for operating-system interfaces; there is no separate C implementation of zovfmt.

## Build

Install the Zov compiler and run:

```sh
make
```

To select a compiler that is not on `PATH`:

```sh
make ZOV=/path/to/zov
```

## Use

```sh
./zovfmt file.zov
./zovfmt --check file.zov
./zovfmt --diff file.zov
cat file.zov | ./zovfmt
cat file.zov | ./zovfmt --stdin-filepath file.zov
```

With no path, zovfmt reads standard input and writes formatted output to standard output. `--stdin-filepath` supplies the filename shown in stdin diagnostics. Explicit regular files are formatted in place; symbolic links are reported and skipped. Directory arguments are traversed recursively, formatting files with the `.zov` extension and skipping symbolic links.

Formatted source and diff output go to standard output. Diagnostics include source line and column where available; diagnostics and `--check` notices go to standard error.

In-place writes use an exclusive same-directory temporary file and rename. The new file follows the current process umask; original permission bits are not preserved yet.

The lexer retains raw tokens, comments, literals, and numeric spellings. The syntax-validation pass recognizes the current compiler's declaration, type, statement, expression, match, and test forms. It rejects malformed syntax before formatting or writing a file. Before returning output, zovfmt re-lexes it and compares every token kind and spelling against the input; a mismatch aborts before output or replacement. Formatting itself remains a conservative token-layout pass: it uses four-space indentation, validates delimiter nesting, preserves C-header import interiors, re-lexes output and verifies the complete token stream is unchanged, keeps same-line comments attached, emits one unified diff hunk, and wraps parenthesized and bracketed lists after commas once a line exceeds 100 columns. It does not yet make grammar-aware line-break decisions, preserve original permission bits during replacement, or load `zovfmt.toml`.

The Zov compiler successfully compiled `src/main.zov` on the development host. The generated C emitted compiler warnings. This build check is not evidence of corpus compatibility, formatting idempotence, token-preservation under formatting, or platform safety; those acceptance gates remain open. Review output before adopting the formatter.

AI assistance was used to draft the initial design and implementation under maintainer direction. The implementation remains an early prototype and has not completed the specification's compatibility or safety gates.
