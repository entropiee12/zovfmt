# Formatter grammar coverage

Audited for [ENT-5](https://linear.app/entropiee/issue/ENT-5/finish-zovfmt-compatibility-and-safety-gates)
against Zov `a9965c5beb405bd4e371639c642a05964ca2fd71`, the compiler
revision in the formatter's CI workflow. The compiler's lexer and parser
define the syntax. The table maps grammar families to representative
fixtures, without treating one fixture as coverage of every production.

| Grammar family | Existing fixture coverage |
| --- | --- |
| Imports and exports | Compiler `03_ffi.zov` (angle-bracket C headers), `60_private_module_types.zov` (qualified modules, aliases, exports) |
| Functions, methods, generic declarations and calls | Compiler `07_generics.zov`, `09_std_vec_and_methods.zov`, `29_generic_loops.zov`; formatter smoke test for brackets followed by calls or initializers |
| Aliases, structs, resource structs, enums and initializers | Compiler `06_borrow_and_moves.zov`, `12_enums_and_slices.zov`, `37_type_order.zov`; formatter `syntax.in` |
| Borrow and pointer types, nullable values, try and unwrap | Compiler `04_union_try.zov`, `05_c_nullable_file.zov`, `26_nullable_wildcard.zov`, `41_unwrap_null_panic.zov`, `42_recursive_pointers.zov` |
| Arrays, indexing, slices and ranges | Compiler `12_enums_and_slices.zov`, `22_strict_c99_constructs.zov`, `29_generic_loops.zov`, `30_slice_index_once.zov`, `57_array_index_ownership.zov` |
| Bindings, assignments, operators, casts and literals | Compiler `01_arith.zov`, `14_bitwise_and_map.zov`, `19_std_math_and_separators.zov`, `22_strict_c99_constructs.zov` |
| Blocks, branches, loops, jumps, defer and match arms | Compiler `02_defer.zov`, `04_union_try.zov`, `15_capstone_interpreter.zov`, `28_return_paths.zov`, `35_union_payload.zov`; formatter `syntax.in` |
| Test blocks, comments and assertion text | Compiler `11_test_blocks.zov`, `40_assert_panic.zov`; formatter `comments.in` and the assertion text smoke check |

## Confirmed gaps

| Input | Pinned compiler | Formatter |
| --- | --- | --- |
| `assert /* diagnostic */ ( 1+2==3 );` inside a function | Emits assertion text containing `1+2==3 ` | Reformats the expression and changes the embedded panic message. Add a differential case that normalizes coordinates while comparing the message. |
| `type Choice = enum { First = 1.5 };` | Rejects the floating-point discriminant with E0213 | Accepts it. Require an integer token and test rejection in file mode. |
| `let x = 1{field=2};` inside a function | Rejects the initializer base with E0206 | Accepts it. Test malformed initializer bases while retaining valid named and generic initializers. |

## Focused fixture additions

- Add positive fixtures for an omitted slice start (`a[..1]`), a dotted
  initializer with trailing zero-fill (`Point{.x=3,..}`), and an explicit
  negative enum discriminant (`First = -2`). The pinned compiler and
  formatter accepted these probes. Drive them through the differential
  harness so they stay covered.
- Add byte-preservation coverage for escaped literals and comments within
  delimiters, with an idempotence check.
- Grow the malformed-input suite beyond the existing unclosed block.
  Include the balanced cases above, invalid tokens, unclosed literals or
  comments, and mismatched delimiters. Check status 2 and unchanged input.
