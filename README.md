# zovfmt

Early-stage source formatter, written in [Zov](https://github.com/entropiee12/zov) with C interoperability for system calls. See the [specification](SPEC.md).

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
./zovfmt
./zovfmt .
./zovfmt file.zov
./zovfmt --check file.zov
./zovfmt --diff file.zov
cat file.zov | ./zovfmt
cat file.zov | ./zovfmt --stdin-filepath file.zov
```

| Input or mode | Behavior |
| --- | --- |
| Explicit file | Format in place using atomic replacement and preserve permissions. |
| Directory | Recurse into directories and select `.zov` files. Skip symlinks. |
| No path or `.` | Format the configured root. With no path, piped or redirected input is formatted to stdout. |
| `--check` / `--diff` | Read-only. Diff goes to stdout, and diagnostics go to stderr. |

The formatter targets 100 columns and preserves token spelling, comments, C header paths, and assertion text. The compiler handles semantic validation.

## Project configuration

Put `zovfmt.toml` in the directory where you run zovfmt. This repository
sets `root = "src"` so project formatting leaves test fixtures intact.
The compiler repo can scope formatting to its standard library:

```toml
root = "lib/std"
indent_width = 4
line_width = 100
```

| Key | Default | Accepted values |
| --- | --- | --- |
| `root` | `"."` | A relative path from the config file, without `..` components. |
| `indent_width` | `4` | 1–16 spaces per indentation level. |
| `line_width` | `100` | A target of 20–240 columns. Some lines can exceed it. |

Use `zovfmt --check` to check the project, or `zovfmt --diff .` to preview
changes. Explicit paths other than `.` or `./` override the configured root.
Style settings also apply to stdin and explicit paths. Use `--stdin-filepath`
to label stdin diagnostics, and `--config PATH` to load a different file.

The config accepts these three top-level TOML keys, comments, plain decimal
integers, and single-line quoted paths without escapes. Unknown keys, duplicate
keys, and invalid values produce an error before formatting starts.

## Tests

| Check | Command |
| --- | --- |
| Smoke tests | `make test` |
| Compiler differential and idempotence | `python3 tests/corpus.py ../zov/zov` |

For the corpus check, clone this repository beside the Zov compiler repository.

CI uses a pinned compiler on macOS and Ubuntu. See the [grammar coverage audit](docs/grammar-coverage.md).

## AI usage

AI assisted with the initial design and implementation under maintainer direction.

See [CONTRIBUTING.md](CONTRIBUTING.md) for contribution and pull request standards.

## License

The formatter is licensed under [GPL-3.0-only](LICENSE). See [LICENSING.md](LICENSING.md) for component scope and third-party notices.
