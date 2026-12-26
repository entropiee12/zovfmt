# zovfmt Specification

**Status:** Early implementation prototype; specification remains the target contract  
**Repository:** [entropiee12/zovfmt](https://github.com/entropiee12/zovfmt)  
**Scope:** A deterministic source formatter for the Zov programming language

## 1. Purpose

zovfmt formats Zov source into a consistent, readable style. It is a source-layout tool: it may change whitespace and line breaks, but must not change program meaning, token spelling, declaration order, comments, or literal contents.

Zov is an experimental systems language with C-like syntax, ownership and borrow checking, a supported ISO C99 backend, and an experimental, incomplete native backend. zovfmt must follow the language accepted by the Zov compiler; it must not define a competing dialect or depend on generated backend output.

The formatter executable is built from Zov source with the Zov compiler. The formatter's application logic must remain in Zov; Zov's compiler may lower that source through its C99 backend. Zov source may use the language's C interoperability for operating-system interfaces where the standard library does not yet provide an API.

## 2. Goals

- Format valid Zov files consistently and reproducibly.
- Preserve every comment and the exact spelling of tokens and literals.
- Make formatting safe to run automatically: parse or I/O failures must never leave a partially rewritten file.
- Support editor and CI use through stdin/stdout, check mode, and diff output.
- Cover the language features present in the Zov compiler and its test corpus.
- Implement the formatter itself in Zov. Do not add application logic in C, Rust, Python, shell, or another implementation language. Build scripts may invoke the Zov compiler.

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
- With no paths or with `.`, use the configured root. With no paths and piped or redirected stdin, format the stream to stdout.
- `--check`: do not write; exit 1 if any file differs.
- `--diff`: print unified diffs; do not write; exit 1 if any file differs.
- `--stdin-filepath PATH`: provide a filename for stdin diagnostics and explicitly select stdin.
- `--config PATH`: load an explicit config file.
- `--compiler PATH`: select the Zov compiler used for syntax validation. If omitted, use `ZOV`, then `zov` on `PATH`.
- `--version` and `--help`.

The compiler validates each input and its token spans are compared with the formatter lexer before formatting. A compiler with `zov syntax --view-v2` is required at runtime.

Exit statuses: 0 for success/no changes, 1 for check or diff finding changes, and 2 for usage, configuration, parse, read, compiler, or write errors. Process all requested files where safe, report every failure, and return 2 if any file fails.

Load `zovfmt.toml` from the current directory, or use `--config PATH`.
The supported top-level keys are `root` (a relative quoted path without
`..` components, resolved from the config file), `indent_width` (1–16),
and `line_width` (20–240). Defaults are `"."`, 4, and 100. Other explicit
paths override the root. Apply the configured style to both file and stdin
formatting. Reject invalid values, unknown keys, and duplicate keys before
processing any source. See the README for the supported TOML subset.

## 8. Safe file handling

For in-place writes:

1. Read and format the complete file in memory.
2. If lexing, parsing, or formatting fails, leave the original unchanged.
3. Write to a temporary file in the same directory.
4. Preserve the original file's permission bits where supported.
5. Flush and close the temporary file, then atomically replace the original.
6. Clean up temporary files on failure.

Never truncate the source before the formatted output is ready. A directory walk must skip symlinked directories. If a supplied source path or configured source root is a symlink or traverses a symlinked directory, report that it is skipped. Check and diff modes must never modify files.

## 9. Implementation shape

Keep the first implementation small and auditable. All formatter logic belongs in Zov source files. Suggested separation as the implementation grows:

- `src/main.zov`: argument parsing, exit status, diagnostics, and orchestration.
- `src/lexer.zov`: lossless tokens, comments, and source spans.
- `src/formatter.zov`: grammar-aware layout and output buffer.
- `src/io.zov`: directory traversal and safe file replacement.
- `tests/`: golden inputs/outputs and CLI integration fixtures.

The lexer and formatter should preserve raw token slices rather than decode and re-emit literals. The formatter should use a token/grammar structure that distinguishes contexts such as type unions, expression operators, match arms, blocks, and generic delimiters. A stream of tokens with spacing heuristics alone is insufficient for reliable line breaking and comment placement. Use C interoperability only at explicit system or foreign-library boundaries; it must not become a second implementation of formatter behavior.

Build with the Zov compiler. Keep internal modules narrow until editor integration needs them.

## 10. Testing and acceptance

A release candidate is acceptable only when all of these hold:

- Golden tests cover every syntax category supported by the current compiler.
- Every valid formatter fixture formats idempotently.
- Significant token kinds and raw spellings match before and after formatting.
- Comment text and order are unchanged; fixtures cover leading, trailing, inline, and block comments.
- All valid Zov compiler fixtures used for compatibility format without loss. Use a pinned compiler revision or a clearly recorded corpus snapshot; preserve upstream attribution and license notices for any copied fixture.
- Malformed and truncated inputs produce diagnostics and leave source files byte-for-byte unchanged.
- `--check`, `--diff`, stdin/stdout, explicit files, directory traversal, permissions, symlinks, and multiple-file failure behavior have integration tests.
- A clean build succeeds with the supported Zov compiler on supported macOS and Linux hosts.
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

The current implementation is an early Zov-source prototype. It includes:

- A lossless lexer that retains raw token text, string and character literals, line comments, and block comments.
- A syntax-validation pass for current Zov imports, type declarations and aliases, generic and receiver functions, tests, types, statements, match arms, and expressions.
- A post-format re-lex and token-stream comparison that aborts if any token kind or spelling changes.
- A CLI for explicit files, recursive directory traversal of `.zov` files, stdin/stdout, `--stdin-filepath`, `--config`, `--check`, `--diff`, `--help`, and `--version`; `--diff` emits one unified hunk with up to three context lines, and diagnostics are written to stderr.
- Exclusive same-directory temporary creation with `mkstemp`, flushed writes, and atomic rename. In-place replacement preserves POSIX permission bits and rejects writes to Windows read-only files.

The parser is a syntax gate, not a semantic analyzer or AST printer. It rejects syntax errors before any output or in-place replacement. The layout pass remains token-based and conservative: it applies configurable indentation, validates delimiter kinds and nesting order, preserves C-header import interiors and literal spelling, verifies the complete token stream is unchanged, keeps same-line comments attached, skips explicitly supplied symbolic links, emits a single-hunk unified diff, and wraps parenthesized or bracketed lists after commas at the configured line-width target. It preserves permission bits during replacement. The syntax-corpus, idempotence, comment-placement, token-preservation, semantic-preservation, and platform acceptance gates have not been completed. Treat this as an early prototype and review output before adopting it.

The Zov compiler successfully compiled `src/main.zov` on the development host. It emitted warnings in generated C. This is build evidence only; it is not a corpus or behavior verification result.

## 13. AI assistance and authorship

AI assistance was used to draft this initial specification and Zov-source prototype under maintainer direction and review of the public Zov language repository. The implementation is not complete. Future code and documentation contributions should describe AI assistance accurately in their relevant commits or pull requests and receive maintainer review.
