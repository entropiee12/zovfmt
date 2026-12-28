# zovfmt agent guide

## Shared Zov standards

- Keep scope focused. Check the owning repository and its current contract before changing a shared interface. Update affected consumers, fixtures, and docs together when behavior changes.
- Write first-party Zov tool logic in Zov. Preserve the compiler's C99 build path. Use existing host-language adapters where the platform requires them and keep the boundary narrow.
- Preserve documented behavior, exit codes, and public formats by default. Record compatibility changes and test the failing case when fixing a regression.
- Use the repository's documented validation commands. Report the exact checks run and any failures or platform gaps. Keep generated binaries, build output, caches, credentials, and machine-specific paths out of commits.
- Credit AI assistance accurately in the PR when it contributed. The maintainer owns language design and project direction.

- Before opening or updating a PR in any Zov repository, run the compiler’s shared `pr_ready.py` from a Zov compiler checkout. Run `python3 /path/to/zov/pr_ready.py` from any directory, or `python3 pr_ready.py` at the compiler root. Use the repository’s pinned compiler revision for its own checks. If that revision predates `pr_ready.py`, run the shared check on the current compiler checkout and record both revisions. Run the repository’s own checks as well.

## Repository guidance

- Read `SPEC.md` before editing lexer, parser, layout, or CLI behavior. Preserve tokens, comments, literal spelling, and assertion source text. Formatting must be idempotent.
- Keep check and diff read-only. Preserve permissions and the atomic replacement contract for in-place writes.
- Build with the supported Zov compiler and run `make test`. For syntax or formatting changes, run `python3 tests/corpus.py ../zov/zov` against the pinned compiler revision. Clone this repository beside the Zov compiler repository for that command.

## AI co-author trailers

When Claude Code, Codex, or ChatGPT Work materially contributes to a new commit, include that platform’s official `Co-authored-by` trailer exactly once. For Codex, including work through ChatGPT Work, use `Co-authored-by: Codex <noreply@openai.com>`. For Claude Code, use its built-in trailer. Use another platform’s trailer only when its official identity is verified; otherwise omit it. Never invent a trailer or backfill an earlier commit. This does not replace the required pull request disclosure of material AI assistance and human verification.
