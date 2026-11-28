# zovfmt

**Status:** Early C99 prototype. The formatter is not production-ready.

zovfmt is a source formatter for the [Zov programming language](https://github.com/entropiee12/zov). It preserves token spelling and comments while normalizing basic whitespace and block layout.

See [SPEC.md](SPEC.md) for the design and acceptance requirements. The first implementation is intentionally a prototype: full grammar validation, line wrapping, configuration files, and broad syntax-corpus coverage remain to be done.

## Build

Requires a C99 compiler and Make.

```sh
make
```

## Use

```sh
./zovfmt file.zov       # format in place
./zovfmt --check file.zov
./zovfmt --diff file.zov
cat file.zov | ./zovfmt --stdin-filepath file.zov
```

With no path, zovfmt reads standard input and writes to standard output. Directory arguments are traversed recursively for `.zov` files.

The prototype does not yet implement every item in SPEC.md. In particular, its layout pass is token-based and does not validate the full Zov grammar. Review changes before using it on important source files.

AI assistance was used to draft the specification and implementation under maintainer direction. The code is an early prototype and has not completed the specification's compatibility or safety gates.
