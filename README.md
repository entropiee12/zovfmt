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
| No path | Read stdin and write stdout. Use `--stdin-filepath` to name the input in diagnostics. |
| `--check` / `--diff` | Read-only. Diff goes to stdout, and diagnostics go to stderr. |

The formatter targets 100 columns and preserves token spelling, comments, C header paths, and assertion text. The compiler handles semantic validation.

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
