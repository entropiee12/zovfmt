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

Directory arguments are traversed recursively. Only files ending in `.zov` are selected from directories; explicitly named regular files are formatted regardless of extension. Symbolic links are skipped, including links encountered during traversal. In-place replacement uses a same-directory temporary file and atomic rename, and preserves the original permission bits.

Formatted source and diff output go to standard output. Diagnostics include source line and column where available; diagnostics and `--check` notices go to standard error.

## Tests

Run the end-to-end filesystem checks with:

```sh
make test
```

The smoke test checks recursive discovery, symlink handling, permission preservation, generic-call and generic-struct-literal parsing, inline comment attachment, stdin formatting, and that a second `--check` pass is clean.

This prototype performs lossless token lexing and partial grammar validation for declarations, statements, types, and expressions. It checks delimiter types and nesting order and Zov string and character escapes, preserves numeric spelling and raw C header import paths, keeps same-line comments attached, and prints a single-hunk unified diff in `--diff` mode. It targets 100 columns using list commas and binary operators identified by the parser. It preserves the original contents of assertion parentheses because Zov includes that source text in runtime diagnostics.

For compiler compatibility, run `python3 tests/corpus.py /path/to/zov-checkout/zov` after building the formatter. The harness copies the compiler fixtures, formats each numbered input, checks idempotence, and compares generated C before and after formatting. It normalizes source coordinates in runtime checks. The corpus input digest identifies the fixture snapshot. The CI workflow pins a compiler revision and runs the checks on macOS and Ubuntu. The compiler remains authoritative for semantic validation.

AI assistance was used to draft the initial design and implementation under maintainer direction. The implementation remains an early prototype and has not completed the specification's compatibility or safety gates.
