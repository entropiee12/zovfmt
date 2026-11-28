# zovfmt

**Status:** Early development prototype. The formatter is written in Zov and is not production-ready.

zovfmt formats source files for the [Zov programming language](https://github.com/entropiee12/zov). Its application logic, lexer, layout pass, and command-line interface are implemented in `src/main.zov`. System calls needed for stdin use Zov's C interoperability; there is no C implementation of zovfmt.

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

With no path, zovfmt reads standard input and writes formatted output to standard output. `--stdin-filepath` supplies the filename shown in stdin diagnostics. Explicit regular files are formatted in place; symbolic links are reported and skipped.

Formatted source and diff output go to standard output. Diagnostics include source line and column where available; diagnostics and `--check` notices go to standard error.

In-place writes use an exclusive same-directory temporary file and rename. The new file follows the current process umask; original permission bits are not preserved yet.

This prototype performs lossless token lexing, validates delimiter types and nesting order, checks Zov string and character escapes, preserves numeric spelling and raw C header import paths, keeps same-line comments attached, skips explicitly supplied symbolic links, and prints a single-hunk unified diff in `--diff` mode. It breaks parenthesized and bracketed lists after commas when their line passes 100 columns; it does not yet parse the complete Zov grammar or choose grammar-aware breaks elsewhere. Recursive directory formatting, original permission-bit preservation during atomic replacement, and the specification's syntax-corpus and safety gates also remain outstanding. Its lexer is not a substitute for compilation. Review changes before formatting important files.

AI assistance was used to draft the initial design and implementation under maintainer direction. The implementation remains an early prototype and has not completed the specification's compatibility or safety gates.
