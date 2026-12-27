#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
formatter=${ZOVFMT:-"$script_dir/zovfmt"}
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/zovfmt-smoke.XXXXXX")
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM
tmpdir=$(CDPATH= cd -- "$tmpdir" && pwd -P)

tree="$tmpdir/tree"
mkdir -p "$tree/nested" "$tmpdir/outside"

printf 'fn main()void={io::println("ok");};\n' > "$tree/nested/main.zov"
printf 'leave this file alone\n' > "$tree/notes.txt"
printf 'fn external()void={}\n' > "$tmpdir/outside/linked.zov"
ln -s "$tmpdir/outside/linked.zov" "$tree/nested/linked.zov"
ln -s "$tmpdir/outside" "$tree/linked-directory"
chmod 751 "$tree/nested/main.zov"
ln "$tree/nested/main.zov" "$tmpdir/original-inode.zov"

cp "$tree/nested/main.zov" "$tmpdir/original.zov"
if "$formatter" --check "$tree/nested/main.zov"; then
    echo "--check missed an unformatted file" >&2
    exit 1
else
    status=$?
    test "$status" -eq 1
fi
cmp "$tmpdir/original.zov" "$tree/nested/main.zov"
test "$tree/nested/main.zov" -ef "$tmpdir/original-inode.zov"

if "$formatter" --diff "$tree/nested/main.zov" > "$tmpdir/diff.out"; then
    echo "--diff returned success for changed output" >&2
    exit 1
else
    status=$?
    test "$status" -eq 1
fi
cmp "$tmpdir/original.zov" "$tree/nested/main.zov"
test "$tree/nested/main.zov" -ef "$tmpdir/original-inode.zov"
test -z "$(find "$tree" -name '*.zovfmt.*' -print)"

# Patch readers must resolve the exact original path, including whitespace.
(
    cd "$tmpdir"
    cp original.zov 'with space.zov'
    status=0
    "$formatter" --diff 'with space.zov' > spaced.diff || status=$?
    test "$status" -eq 1
    cmp original.zov 'with space.zov'
    git apply --no-index -p0 spaced.diff
    "$formatter" --check 'with space.zov'
)

# The final component may be regular even when its parent is a symlink.
cp "$tmpdir/outside/linked.zov" "$tmpdir/linked.original"
"$formatter" "$tree/linked-directory/linked.zov" 2> "$tmpdir/link.stderr"
grep -F 'skipping path through symbolic link' "$tmpdir/link.stderr" >/dev/null
cmp "$tmpdir/linked.original" "$tmpdir/outside/linked.zov"
printf 'root = "tree/linked-directory/."\n' > "$tmpdir/linked.toml"
"$formatter" --config "$tmpdir/linked.toml" . 2> "$tmpdir/link.stderr"
grep -F 'skipping path through symbolic link' "$tmpdir/link.stderr" >/dev/null
cmp "$tmpdir/linked.original" "$tmpdir/outside/linked.zov"

# Explicit generic arguments use brackets before the call, not indexing.
cat > "$tmpdir/generic.zov" <<'EOF'
type Pair[T, U] = struct { first: T, second: U };
type Point = struct { x: i32, y: i32 };
fn generic()void={let items=vec::new[Token]();let pair=Pair[i32,f64]{first=1,second=2.5};let point=Point{x=1,y=2};};
EOF
if "$formatter" --diff "$tmpdir/generic.zov" > "$tmpdir/generic.diff"; then
    echo "--diff missed generic-call formatting" >&2
    exit 1
else
    status=$?
    test "$status" -eq 1
fi
grep -F 'vec::new[Token]()' "$tmpdir/generic.diff" >/dev/null
grep -F 'Pair[i32, f64]{' "$tmpdir/generic.diff" >/dev/null
grep -F 'Point{' "$tmpdir/generic.diff" >/dev/null
"$formatter" "$tmpdir/generic.zov"
"$formatter" --check "$tmpdir/generic.zov"

cat > "$tmpdir/comments.zov" <<'EOF'
type Item = struct { value: i32, // field note
};
fn comments()void={let item=Item{value=1}; // initializer note
return; // statement note
};
EOF
if "$formatter" --diff "$tmpdir/comments.zov" > "$tmpdir/comments.diff"; then
    echo "--diff missed comment-layout changes" >&2
    exit 1
else
    status=$?
    test "$status" -eq 1
fi
grep -F 'value: i32, // field note' "$tmpdir/comments.diff" >/dev/null
grep -F '}; // initializer note' "$tmpdir/comments.diff" >/dev/null
grep -F 'return; // statement note' "$tmpdir/comments.diff" >/dev/null

"$formatter" "$tree"

cat > "$tmpdir/expected.zov" <<'EOF'
fn main() void = {
    io::println("ok");
};
EOF
cmp "$tmpdir/expected.zov" "$tree/nested/main.zov"
# An in-place overwrite would also change this hard link.
cmp "$tmpdir/original.zov" "$tmpdir/original-inode.zov"
test -z "$(find "$tree" -name '*.zovfmt.*' -print)"

# A valid destination basename can already use the full component length.
name_limit=$(getconf NAME_MAX "$tmpdir")
long_name=$(awk -v len="$name_limit" 'BEGIN {
    for (i = 0; i < len - 4; i++) printf "a"
    print ".zov"
}')
cp "$tmpdir/original.zov" "$tmpdir/$long_name"
(cd "$tmpdir" && "$formatter" "$long_name")
cmp "$tmpdir/expected.zov" "$tmpdir/$long_name"
test -z "$(find "$tmpdir" -name '*.zovfmt.*' -print)"
test "$(cat "$tree/notes.txt")" = "leave this file alone"
test "$(cat "$tmpdir/outside/linked.zov")" = 'fn external()void={}'

case $(uname -s) in
    Darwin) mode=$(stat -f '%Lp' "$tree/nested/main.zov") ;;
    *) mode=$(stat -c '%a' "$tree/nested/main.zov") ;;
esac
test "$mode" = 751

# Force the temporary file's write or flush to fail after mkstemp succeeds.
cp "$tmpdir/original.zov" "$tmpdir/write-failure.zov"
ln "$tmpdir/write-failure.zov" "$tmpdir/write-failure-original.zov"
if failure=$(
    trap '' XFSZ || exit 1
    ulimit -f 0 || exit 1
    "$formatter" "$tmpdir/write-failure.zov" 2>&1
); then
    echo "formatting succeeded despite the file-size limit" >&2
    exit 1
else
    test "$?" -eq 2
fi
printf '%s\n' "$failure" | grep -E '(zovfmt: (cannot replace|cannot write compiler input|cannot read compiler syntax report|compiler process failed)|zov syntax: failed while writing report)' >/dev/null
cmp "$tmpdir/original.zov" "$tmpdir/write-failure.zov"
test "$tmpdir/write-failure.zov" -ef "$tmpdir/write-failure-original.zov"
test -z "$(find "$tmpdir" -name '*.zovfmt.*' -print)"

"$formatter" --check "$tree"

printf 'fn stdin()void={};\n' | "$formatter" --stdin-filepath example.zov > "$tmpdir/stdin.out"
printf 'fn stdin() void = {};\n' > "$tmpdir/stdin.expected"
cmp "$tmpdir/stdin.expected" "$tmpdir/stdin.out"

printf '%s\n' 'fn assertion()void={assert(  (1+2) == 3 /* retain spacing */ );};' |
    "$formatter" > "$tmpdir/assertion.out"
cat > "$tmpdir/assertion.expected" <<'EOF'
fn assertion() void = {
    assert(  (1+2) == 3 /* retain spacing */ );
};
EOF
cmp "$tmpdir/assertion.expected" "$tmpdir/assertion.out"
"$formatter" --check < "$tmpdir/assertion.out"

printf 'fn broken()void={\n' > "$tmpdir/broken.zov"
if "$formatter" --check "$tmpdir/broken.zov"; then
    echo "malformed source was accepted" >&2
    exit 1
else
    status=$?
    test "$status" -eq 2
fi

for invalid in \
    'fn bad() void = { @; };' \
    'fn bad() void = { let item = "unclosed; };' \
    "fn bad() void = { let item = 'x; };" \
    'fn bad() void = { /* unclosed };' \
    'fn bad() void = { assert(true]; };' \
    'fn bad() void = { let item = ; };' \
    'type Choice = enum { First = 1.5 };' \
    'type Choice = enum { First = 1e2 };' \
    'fn bad() void = { let item = 1{field = 2}; };' \
    'fn bad() void = { let item = (1 + name){field = 2}; };'
do
    printf '%s\n' "$invalid" > "$tmpdir/invalid.zov"
    cp "$tmpdir/invalid.zov" "$tmpdir/invalid.original"
    ln "$tmpdir/invalid.zov" "$tmpdir/invalid-inode.zov"
    if "$formatter" "$tmpdir/invalid.zov"; then
        echo "malformed source was accepted: $invalid" >&2
        exit 1
    else
        test "$?" -eq 2
    fi
    cmp "$tmpdir/invalid.original" "$tmpdir/invalid.zov"
    test "$tmpdir/invalid.zov" -ef "$tmpdir/invalid-inode.zov"
    rm "$tmpdir/invalid-inode.zov"
done
test -z "$(find "$tmpdir" -name '*.zovfmt.*' -print)"

for input in "$script_dir"/tests/golden/*.in "$script_dir"/tests/differential/*.zov; do
    "$formatter" < "$input" > "$tmpdir/golden.out"
    cmp "${input%.*}.out" "$tmpdir/golden.out"
    "$formatter" --check < "$tmpdir/golden.out"
done

cp "$tmpdir/broken.zov" "$tmpdir/broken.original"
cp "$tmpdir/original.zov" "$tmpdir/later.zov"
if "$formatter" "$tmpdir/broken.zov" "$tmpdir/later.zov"; then
    exit 1
else
    test "$?" -eq 2
fi
cmp "$tmpdir/broken.original" "$tmpdir/broken.zov"
cmp "$tmpdir/expected.zov" "$tmpdir/later.zov"

project="$tmpdir/project"
mkdir -p "$project/lib/std"
printf 'fn example()i32={return 1;};\n' > "$project/lib/std/main.zov"
cp "$project/lib/std/main.zov" "$project/outside.zov"
cat > "$project/zovfmt.toml" <<'EOF'
root = "lib/std" # Limit whole-project formatting
indent_width = 2
line_width = 30
EOF
(
    cd "$project"
    "$formatter" </dev/null
    "$formatter" --check .
    printf 'fn example() i32 = {\n  return 1;\n};\n' > "$tmpdir/config.expected"
    cmp "$tmpdir/config.expected" lib/std/main.zov
    printf 'fn example()i32={return 1;};\n' > "$tmpdir/config.original"
    cmp "$tmpdir/config.original" outside.zov
    cat outside.zov | "$formatter" > "$tmpdir/config.stdin"
    cmp "$tmpdir/config.expected" "$tmpdir/config.stdin"
    printf 'fn wrapped() void = { call(1111111111, 2222222222, 3333333333); };\n' |
        "$formatter" > "$tmpdir/config.wrap"
    grep -E '^[[:space:]]+3333333333' "$tmpdir/config.wrap" >/dev/null
    printf 'indent_width = 8\nindent_width = 2\n' > bad.toml
    if "$formatter" --config bad.toml outside.zov; then
        exit 1
    else
        test "$?" -eq 2
    fi
    cmp "$tmpdir/config.original" outside.zov
    printf "root = 'lib/std'\nindent_width = 3\n" > alternate.toml
    "$formatter" --config alternate.toml .
    printf 'fn example() i32 = {\n   return 1;\n};\n' > "$tmpdir/config.expected"
    cmp "$tmpdir/config.expected" lib/std/main.zov
)

printf '%s\n' 'zovfmt smoke tests passed' 
