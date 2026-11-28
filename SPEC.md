# zovfmt Specification

**Status:** Early implementation prototype; specification remains the target contract  
**Repository:** [entropiee12/zovfmt](https://github.com/entropiee12/zovfmt)  
**Scope:** A deterministic source formatter for the Zov programming language

## 1. Purpose

zovfmt formats Zov source into a consistent, readable style. It is a source-layout tool: it may change whitespace and line breaks, but must not change program meaning, token spelling, declaration order, comments, or literal contents.

Zov is an experimental systems language with C-like syntax, ownership and borrow checking, and a C99 compiler backend. zovfmt must follow the language accepted by the Zov compiler; it must not define a competing dialect or depend on C output.

The initial formatter is a standalone C99 program named `zovfmt`. It does not invoke the Zov compiler, a C compiler, a network service, or a formatter written in another language at runtime.

## 2. Goals

- Format valid Zov files consistently and reproducibly.
- Preserve every comment and the exact spelling of tokens and literals.
- Make formatting safe to run automatically: parse or I/O failures must never leave a partially rewritten file.
- Support editor and CI use through stdin/stdout, check mode, and diff output.
- Cover the language features present in the Zov compiler and its test corpus.
- Keep the implementation portable C99 with no mandatory third-party runtime dependencies.

## 3. Non-goals for the first release

- Changing syntax, inserting or removing semicolons, or fixing compiler errors.
- Semantic analysis, ownership checking, linting, import sorting, or code generation.
- Formatting C headers imported through Zov's C interop.
- Automatically choosing a project license.
- Range formatting, editor protocol implementation, or formatting generated C.
- Claiming formatter correctness proves compiler correctness.

## 4. Language compatibility

The compiler is the source of truth for Zov syntax. The current public compiler uses a C lexer/parser and represents declarations, statements, expressions, types, matches, and tests in an AST. Its lexer currently skips whitespace and comments. Therefore, feeding source through the current AST printer alone is not acceptable: it would lose comments.

The formatter must use one of these designs, selected before implementation:

1. Extend or expose the compiler front end with a lossless token/trivia interface, while keeping zovfmt independently buildable; or
2. Implement a lossless formatter lexer in this repository and maintain differential fixtures against the compiler parser.

Either design must retain source spans and raw token text. Do not copy compiler implementation wholesale or let the formatter's grammar silently drift. If language evolution changes syntax, update the formatter's compatibility fixtures in the same project window.

Formatting must not require semantic analysis. A syntactically valid program should format even if it later fails type checking, module resolution, or borrow checking.

## 5. Formatting contract

For valid input, zovfmt may change only whitespace and line breaks. It must preserve:

- The ordered sequence and spelling of all non-trivia tokens.
- String and character literal bytes and escape spelling.
- Numeric literal spelling, including separators and suffixes.
- Every line and block comment, including its text and relative attachment to code.
- Declaration and statement order.

Formatting must be deterministic and idempotent:

`format(format(source)) == format(source)`

The formatter must not guess at malformed syntax. On a lexical or parse error, it reports the file and location, exits unsuccessfully, and leaves the original file untouched.

## 6. Initial style

Defaults should match the existing Zov examples and remain intentionally small:

- Four spaces per indentation level; never emit tabs for indentation.
- Braces use the language's existing block syntax; opening braces stay on the declaration or control-flow line when it fits.
- One statement per line; preserve required semicolons exactly.
- A single space around binary and assignment operators, after commas, and after colons that introduce types.
- No spaces just inside call, grouping, indexing, or generic delimiters.
- Non-empty blocks are multiline and indented one level. Empty blocks stay on one line.
- Separate top-level declarations with one blank line; do not add runs of blank lines.
- End formatted files with one newline.
- Target line width: 100 columns. Prefer breaks at commas and other grammar-aware boundaries; do not split tokens or alter literals to meet the limit. A long indivisible expression may exceed the limit.
- Preserve comments and keep trailing comments attached to their original line when possible. Do not move a comment across a declaration or statement boundary.

The formatter must handle the syntax currently represented by Zov, including functions, types, structs, enums, imports, generic parameters and arguments, blocks, control flow, tests, match arms, references, pointers, arrays, slices, unions, and C imports. The list is a coverage requirement, not permission to invent syntax.

## 7. Command-line interface

Initial interface:

```text
zovfmt [OPTIONS] [PATH ...]
```

- With file paths, format each explicit file in place.
- With directory paths, recursively format `.zov` files. Do not follow directory symlinks.
- With no paths, read stdin and write formatted text to stdout.
- `--check`: do not write; exit 1 if any file differs.
- `--diff`: print unified diffs; do not write; exit 1 if any file differs.
- `--stdin-filepath PATH`: provide a filename for stdin diagnostics and configuration discovery.
- `--config PATH`: load an explicit config file.
- `--version` and `--help`.

Exit statuses: 0 for success/no changes, 1 for check or diff finding changes, and 2 for usage, configuration, parse, read, or write errors. Process all requested files where safe, report every failure, and return 2 if any file fails.

Configuration is a later v1 feature. The initial release uses the style defaults above and may expose a small number of documented CLI overrides. When configuration is added, use a project-level `zovfmt.toml`, define precedence as built-in defaults → config file → CLI options, and use the shared Zov TOML library only after its API and distribution model are stable. Do not introduce a second ad-hoc config syntax.

## 8. Safe file handling

For in-place writes:

1. Read and format the complete file in memory.
2. If lexing, parsing, or formatting fails, leave the original unchanged.
3. Write to a temporary file in the same directory.
4. Preserve the original file's permission bits where supported.
5. Flush and close the temporary file, then atomically replace the original.
6. Clean up temporary files on failure.

Never truncate the source before the formatted output is ready. A directory walk must skip symlinked directories. If an explicitly supplied path is a symlink, report that it is skipped rather than silently replacing its target. Check and diff modes must never modify files.

## 9. Implementation shape

Keep the first implementation small and auditable. Suggested separation:

- `src/main.c`: argument parsing, exit status, diagnostics.
- `src/lexer.c`: lossless tokens, comments, and source spans.
- `src/formatter.c`: grammar-aware layout and output buffer.
- `src/io.c`: directory traversal and safe file replacement.
- `include/`: public or internal interfaces.
- `tests/`: golden inputs/outputs and CLI integration fixtures.

The lexer and formatter should preserve raw token slices rather than decode and re-emit literals. The formatter should use a token/grammar structure that distinguishes contexts such as type unions, expression operators, match arms, blocks, and generic delimiters. A stream of tokens with spacing heuristics alone is insufficient for reliable line breaking and comment placement.

Build with a conventional C99 compiler and strict warnings. The formatter should be usable as a small library API as well as a CLI if that does not complicate the initial design. Keep APIs narrow until editor integration needs them.

## 10. Testing and acceptance

A release candidate is acceptable only when all of these hold:

- Golden tests cover every syntax category supported by the current compiler.
- Every valid formatter fixture formats idempotently.
- Significant token kinds and raw spellings match before and after formatting.
- Comment text and order are unchanged; fixtures cover leading, trailing, inline, and block comments.
- All valid Zov compiler fixtures used for compatibility format without loss. Use a pinned compiler revision or a clearly recorded corpus snapshot; preserve upstream attribution and license notices for any copied fixture.
- Malformed and truncated inputs produce diagnostics and leave source files byte-for-byte unchanged.
- `--check`, `--diff`, stdin/stdout, explicit files, directory traversal, permissions, symlinks, and multiple-file failure behavior have integration tests.
- A clean build passes strict compiler warnings on supported macOS and Linux toolchains.
- The formatter adds no required network access and no mandatory runtime dependency.
- Documentation states that formatting is not compilation or semantic validation.

## 11. Delivery stages

1. **Design lock:** confirm the formatting examples, lossless lexer/front-end boundary, supported syntax snapshot, and error behavior.
2. **Core formatter:** lexer/trivia model, grammar-aware layout, golden tests, idempotence and token-preservation checks.
3. **CLI and safe writes:** stdin/stdout, check/diff, directory traversal, atomic replacement, clear diagnostics.
4. **Compatibility pass:** run against the pinned Zov test corpus, fix grammar drift, document known unsupported syntax.
5. **Release readiness:** build matrix, usage docs, AI-assistance note, and versioned release checks.

Do not claim a completed implementation from passing a few hand-written examples. The language corpus and preservation properties are the actual gate.

## 12. Current implementation status

The initial C99 prototype now includes:

- A lossless lexical pass that retains raw token text, string/character literals, line comments, and block comments.
- Basic whitespace and delimiter-based layout, four-space indentation, and newline normalization.
- A CLI for in-place files, recursive directory traversal, stdin/stdout, `--check`, `--diff`, `--help`, and `--version`.
- Same-directory temporary-file replacement with permission-bit preservation for in-place writes.

The current layout pass is token-based. It checks lexical errors and basic delimiter balance, but it does **not** parse the complete Zov grammar, does not implement grammar-aware line wrapping, and does not load `zovfmt.toml`. Balanced but syntactically invalid input may still be reformatted. The complete syntax-corpus, comment-placement, semantic-preservation, and platform acceptance gates have not been completed. Treat this as an early prototype and review output before adopting it.

A strict C99 build with `-Wall -Wextra -Werror -pedantic` succeeded on the development host. This is build evidence only; it is not a test-suite or compatibility result.

## 13. AI assistance and authorship

AI assistance was used to draft this initial specification from maintainer-provided project direction and review of the public Zov language repository. No formatter implementation is represented as complete by this document. Future code and documentation contributions should describe AI assistance accurately in their relevant commits or pull requests and receive maintainer review.
