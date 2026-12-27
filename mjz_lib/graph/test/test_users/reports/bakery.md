TASK ID: other-round-strings

# bakery — a small bakery's label + order-tag printer over `mjz_lib/byte_str` + the formatting family

An honest first-time-user report. This is a continuation of an earlier draft
session of the same task that wrote `mjz_lib/test_users/usage_bakery.hpp` but
was cut off before verification/reporting. This session re-read the entire
component family from the sources, re-derived every pinned expectation on
paper **before** its first run (all derivations below were re-checked against
the code: ABI math, tag offsets, money sums, menu lengths, alignment/fill
arithmetic, the COW capacity math), rebuilt, ran, mutated, and probe-tested
the compile-time claims. **57/57 checks PASS, 0 FAIL, zero warnings on both
g++ 14.2.0 and clang 19.1.7; clean under `-fsanitize=address` (g++; see §7 for
why `-fsanitize=undefined` cannot even compile this library — a gcc constexpr
× UBSan interaction, not a runtime finding).**

## 1. what I read (fully, before touching the demo)

- `mjz_lib/byte_str/`: `base.hpp` (494 — `base_string_view_t` bitfields,
  `base_lazy_view_t` and its 6 state types, `lazy_reader_fn_t`), `base_abi.hpp`
  (44 — `cheap_base_str_info_t`), `string.hpp` (2521 — `basic_str_t` in full:
  the when_t-dispatched init/move/share/copy lattice, replace/erase/push
  machinery, the `litteral_ns` `_str`/`_cxstr` operators, `std::hash`),
  `string_abi.hpp` (1180 — the bit-packed ABI: control-layout builder,
  `str_abi_t_`, headless uintlen len/cap access), `traits.hpp` (3723 — byte
  search, `to_integral`/`to_real_floating` parse, `from_integral_fill`,
  `from_float_format_fill`, the `from_dec_float_fill` bignum printer with the
  trailing-zero strip), `views.hpp` (737 — `basic_string_view_t`,
  `static/dynamic_string_view_t`, `str_litteral_t`, `_view`/`_cs`/`_c`,
  `status_view_t`, the `enable_borrowed_range`/`enable_view` opt-ins),
  `iterator.hpp` (1143 — `continuos_iterator_of_t`, `base_out_it_t` with the
  buffered/entangled output path, `out_buf_t`, `count_out_buf_t`,
  `file_output_it_t`, `stream_output_it_t`, `it_output_stream_t`),
  `implace_string.hpp` (317), `hash_bytes.hpp` (307 — murmur64 `hash_bytes_t`,
  `hash64_phi_engine_t` + `claculate_hash64xN_of`), `heaps.hpp` (443 — the COW
  `str_heap_manager_t`), `basic_lazy_str.hpp` (438 — the vtable'd
  `basic_lazy_str_t` + `lazy_generator_str_t`).
- `mjz_lib/byte_str/formatting/`: `alllib.hpp`, `base.hpp` (1227 — the
  parse/format walkers, `formatting_object_t`, `cx_parser_t`, the `_fmt`
  literals), `base_abi.hpp` (1858 — context/arg-marshalling core; read in
  full, deepest layer I went), `basic_formatters.hpp` (916 — spec parse,
  `check_specs`, `format_specs_finish` fill/align), `formatters_abi.hpp` (254),
  `common_formatters.hpp` (105), `easy_formatters.hpp` (170),
  `error_formatters.hpp` (97), `format.hpp` (132 — the `format`/`vformat`
  family), `formated_stream.hpp` (78), `named_args.hpp` (118),
  `opt_formatters.hpp` (118), `print.hpp` (455 — `print_t`,
  `standard_output_it_t` spinlock, the free `*_to`/`print` faces),
  `range_formatters.hpp` (457 — range/tuple formatters, `n`/`m`/`s` specs),
  `std_formatters.hpp` (128 — behind `MJZ_CAN_USE_LIB_STD_FORMAT_`, off),
  `std_view_formatters.hpp` (98), `stream_formatters.hpp` (101 — the ostream
  `<<` bridge, priority 100).
- `tests/main.hpp` (166) — the author's playground: the knob preamble
  (`MJZ_WITH_iostream true`, `MJZ_TEST_MODE_ 0`, `MJZ_LOG_NEW_ALLOCATIONS_ 0`,
  `MJZ_aggregate_tuple_workaround false`), the namespace stack
  (`bstr_ns ⊃ litteral_ns`, `format_ns ⊃ fmt_litteral_ns + print_ns`),
  `MJZ_FCONSTANT(version_t) version_v{}`, `scoped_timer_t`, and the honest
  in-source comment *"this formatting library is not the most optimal"*.
- Read-only context: `all_macors.hpp` (all knob defaults),
  `allocs/alloc_ref.hpp` (`cow_threashold_v`, `alloc_base_ref_t`),
  `versions.hpp` (`concatabe_hash_t`), `optional_ref.hpp` (`no_type_ns`),
  `restricted_arguments.hpp` (`make_static_data`).
- Shape references: `graph/test/graph_users/usage_registers.hpp` +
  `reports/registers.md`; sibling `test_users/reports/patchbay.md` for the
  report shape.

## 2. API surface → bakery mapping

| bakery need | library face | what I pinned |
|---|---|---|
| product label line | `format("{} {:>18} {:>5} {:>8}"_fmt, ...)` (format.hpp) | exact 38-char CRO1 line; all 8 labels vs a `%s %18s %5s %8s` snprintf oracle |
| price in cents, spelling #1 | `format("{}.{:02}"_fmt, 3, 50)` — compile-checked literal | `"3.50"` |
| price in cents, spelling #2 | `vformat<version_v>(view_t{"{}.{:02}", 8}, 3, 50)` — runtime view | byte-identical; `'{:02}'` on a *view* arg is a checked error whose text becomes the content |
| 4-char product codes, no allocation | `implace_str_t<version_v>`, `implace_str_t<version_v, 64>`; `format_to(tiny, "{}"_fmt, ...)` | bytes inside the object (SSO / the embedded stack buffer, 224 default) |
| dedup recurring order tags | `hash_bytes_t`, `str_t::hash()`, `std::hash<basic_str_t>` (string.hpp:2513-2519), `concatable_hash()`, `claculate_hash64xN_of<,2>` | 8 print jobs → 5 unique; concatenation algebra `'Cro'+'issant'` |
| slice the day's order string | `view_t::operator()(b,e)`, `str_t::operator()(b,e)`, `make_subview`, `find/rfind`, range-for over `iterator_t`, `to_integral` on a slice | 302 bytes; tags at 0/43/79/122/158/201/235/280; 19 'x', 15 '\|'; "MAC9 x4" → 4 |
| streamed menu | `lazy_generator_str_t{gen, length[, offset]}` + `iterate(reader)`; `base_out_it_t::append` | 229 bytes streamed in 8 reader calls; window [27,50) = line 2 |
| till roll | `stream_output_it_t`, `file_output_it_t` (iterator.hpp), `print_t::format_to`, free `format_to`/`formatln_to`/`println` (print.hpp) | full 10-line roll vs snprintf oracle; tmpfile round trip; `println` successes |
| the heap/COW story | `capacity()`, `as_ownerized()`, `push_back`, long `_str` literals | 302-byte string: cap 504 (512 minus rc word), shared copy, unshare, 64-byte string: no rc, deep copy |

## 3. hand-derivation table (all verified on paper first)

| fact | paper derivation |
|---|---|
| `sso_cap == 30`, `sizeof(basic_str_t) == 32` | string_abi.hpp:65-87: `min_sso_sicap = 4·8-2 = 30`; `buffer_size = 8·⌈(30+1+1)/8⌉-1 = 31`; sso buffer 31 with last byte doubling as cap-minus-len; `raw_data_t` = 32 bytes; 12 control bits → 2-byte control (u16 branch) with `raw_lencap[15]` |
| `{:02}` cents | basic_formatters.hpp:350-357 `leading_zero` + width 2; finish: right/none align → prefix, then `'0'` fill |
| CRO1 label | widths 18/5/8 right-aligned: `"CRO1" + " " + 9sp + "Croissant" + " " + "$3.50" + " " + 3sp + "GL,DA"` |
| orders string | segment lengths 43/36/43/36/43/34/45/22 → tags at 0,43,79,122,158,201,235,280; total 302; 7·2+1 pipes; 3+2+3+2+3+2+3+1 = 19 `x` markers |
| order sums | 2220/1660/1860/1190/3240/2640/1885/590 → 15285 cents = $152.85; items 7 3 4 4 9 6 5 1 |
| menu lines | 27+23+29+23+34+37+31+25 = 229 bytes |
| cap 504 for a 302-byte string | heaps.hpp:211-229: 302→round8 304; 304>256 (cow threshold `4·64`, alloc_ref.hpp:35-37) → +8 rc block → 312; round_up → 512; minus 8-byte rc word → 504 |
| 64-byte string unsharable | 64 ≤ 256 → no rc block → `is_sharable()` false → copy is deep |
| `{:*^9}"CRO1"` | finish: `right_delta = 5>>1 = 2` emitted *before* content (left visually), rest 3 after → `**CRO1***` |
| `{:.2f} 3.5 → "3.5"` | traits.hpp:3688-3697: the no-rounding path strips trailing '0's (and a trailing '.') even for the fixed type — diverges from printf's `"3.50"` (pinned, not fixed) |
| `{:.0f} 3.5 → "4"` | needs_rounding: dropped 5, last digit 3 odd → round up (half-even, same as glibc) |

Two of the draft session's original paper derivations were wrong and were
re-derived after ITS first run (kept honestly in the file's header): the menu
line lengths (first count 234, correct 229 — 'Rye Loaf' is 8, 'Cinnamon Roll'
13, 'Cheesecake Slice' 16) and the two banner lengths (43 and 87). This
session re-derived all of them first and they held.

## 4. frictions + bugs (file:line)

**Lib bugs pinned (not fixed — none are compile-breaking or memory-unsafe):**

1. `byte_str/implace_string.hpp:257-267` — `make_implace_substring` (and thus
   `implace_str_t::operator()(b,e)`) copies the substring into `m_str()` and
   then calls `ret.init_stack(str)` (:264), which zeroes the buffer's first
   byte (`my_stack_buffer`, :105) and re-constructs the string as an *empty*
   view of the stack buffer. Every implace substring comes back **silently
   EMPTY** (length 0, `is_error()` false). Workaround in the demo:
   `roster.get()(5,9)` (the plain `basic_str_t` slice) works fine.
2. `byte_str/formatting/print.hpp:391-395` — free `vformatln_to` forwarded to
   `print_t::vformat_to` instead of `print_t::vformatln_to`, so the promised
   newline was **lost** in the runtime spelling (`vformatln_to` → `"x1"`,
   `formatln_to` → `"x1\n"`). Same family: `vformatlna_to` (:416-422) forwarded
   to `vformata_to` (:420). **FIXED** (the 12-19 session: both free v faces
   now forward to their ln members; the two checks flipped from BUG PINNED to
   FIXED and pin `"x1\n"` on all four faces).
3. Divergence, not bug-graded: `byte_str/traits.hpp:3688-3697` strips trailing
   zeros (and a dangling '.') in the fixed float path, so `"{:.2f}"` of 3.5 is
   `"3.5"`, not `"3.50"` (std::format/printf say `"3.50"`). Pinned as the
   library's actual behavior.

**Lib fix made (one, minimal, compile-breaking):**

- `byte_str/base.hpp:24` — added `#include "../optional_ref.hpp"` (comment:
   "fix: missing include (no_type_ns) , found by usage_bakery"). Without it,
   including `byte_str/alllib.hpp` **standalone** fails: `base.hpp:304: 'no_type_ns'
   does not name a type` (this session verified by deleting the line in a
   copied tree and rebuilding). `base.hpp` uses `optional_ref_t` and
   `no_type_ns::typeless_function_t` (:305-313, :387) but relied on include
   order from the author's `alllib_import.hpp`. Matches the two sibling
   includes directly above it.

**Friction notes (honest, top 5):**

1. **The literal/namespace jungle.** Four namespaces are needed before
   anything works: `mjz`, `bstr_ns`, `litteral_ns`, `format_ns`,
   `fmt_litteral_ns`, `print_ns` (mirrored from tests/main.hpp). And the
   search faces take `str_t`/`view_t` only — **no `const char*` overload**
   (string.hpp:1946-1952), so every `find`/`rfind` needs `"ORD03"_str` or
   `view_t{...}`. Easy to forget; nothing reminds you but a compile error.
2. **The two formatting spellings are not equivalent.** `_fmt` is compile-
   checked (see §6) and uses a constexpr formatter cache; `vformat` is
   neither. Named args only resolve in the runtime spelling (`{who}` in a
   `_fmt` string is a hard compile error — verified by probe, and the
   diagnostic is an ugly constexpr cascade, not the friendly
   "use indexies instead" message the runtime path prints). And the
   `vformatln_to` newline bug (#2 above) means the runtime spelling can't do
   `println`-with-newline at all today.
3. **The COW story lives in three files.** The 256-byte threshold is not a
   string knob — it comes from the *allocator vtable* (`cow_threashold` in
   `allocs/alloc_ref.hpp:35-37`), read through `heaps.hpp:279-284`. Copies of
   ≤256-byte heap strings are silent deep copies; >256 get a hidden 8-byte
   refcount word *before* the data. `capacity()`'s default argument means
   "raw buffer capacity" (string.hpp:1360-1364) — a *shared* copy still
   answers 504. Ownership is opt-in through `as_ownerized()` /
   `as_always_ownerized()`. And a long `"..._str"` literal silently becomes a
   **non-owning static view** (capacity 0) because `init_view_` refuses to
   allocate for literals — a genuine trap when you expect an owning string.
4. **Errors are content, not exceptions, and `is_error()` won't tell you.**
   `vformat` failure materializes the `"[Error]..."` message as the result
   string, encoding stays `ascii`, `is_error()` false (format.hpp:44-52 +
   vformat_err_handle_pv_). `status_view_t`'s `operator!` is defined as
   "valid AND non-empty" (views.hpp:697-699), so `bool(status)` means
   *success* — correct once you read it twice, inverted from optional-ish
   intuition at first.
5. **Coinages you must reproduce exactly** (the author's names stand):
   `implace_string`, `litteral_ns`, `claculate_hash64xN_of`, `nops`,
   `uppser_case`, "faound", "masaage", "raidex", "canidate". IDE autocomplete
   is the only way through; grep-by-guess fails. Also: argument types must
   match the formatter registry **exactly** (base_abi.hpp:1408-1409: "note
   that BOTH type and version must EXACTLY match , even to cv and ref").

## 5. the formatting-literal story (how `_fmt` and friends resolve)

A first-timer depends on this, so here is the precise resolution path:

- `"...{}..."_fmt` → `fmt_litteral_ns::operator""_fmt`
  (formatting/base.hpp:1200-1203) → `operator_fmt_t<version_t{}, L, 1>` — a
  `static_string_view_t` subclass that carries one extra constant:
  `format_optimization_lvl_v = 1`. Its siblings `_fmto0/_fmto1/_fmto2/_fmto3`
  (:1204-1223) select levels 0..3 (check-only / +parse-text / +formatter
  objects / no lookup).
- The user-facing `format(fmt, args...)` (formatting/format.hpp:53-63) calls
  `print_t::format_to(ret, fmt, ...)` → `formatting_object_t::format_to_pv`
  (base.hpp:1007-1181). If the format-string type has
  `format_optimization_lvl_v`, the function instantiates a **constexpr
  checker** `cx_parser_t<version, Ts...>` inside a lambda, runs it once at
  compile time via `make_static_data`, and:
  - on success and level ≥ 1, ALSO precomputes a constexpr formatter table
    (the `generate_table`/`link_tables` chain, base.hpp:1043-1121) so the
    runtime walk uses `parse_formating_string_cache` (field indexes and
    formatter objects already resolved) instead of re-parsing;
  - on failure, with `MJZ_VERBOSE_FORMAT_ERROR` **true** — the default on
    g++/clang (all_macors.hpp:806-808; the `false` at :381-383 is inside the
    `#if 1 < _MSC_VER` branch) — it fires `static_assert(failed, "error
    masaage-> ")` plus the exact error text, the failing index, and the
    before/after fragments of the format string, via a deliberately-deleted
    `err_vst<>::print` overload trick (base.hpp:1163-1173). Verified this
    session with a probe TU: `format("{:02}"_fmt, view_t{"3",1})` fails with
    the static_assert *and* the exact message
    `"[Error]basic_format_specs_t::check():type must be an integral, floating
    point or pointer"`. A **named** field in a `_fmt` string also fails to
    compile (probe-verified) — the runtime-only `find_name_index` message
    ("...use indexies instead, or turn off the format checking",
    base.hpp:171-180) never gets printed because the checker's failure
    cascades first.
- The runtime spelling: `vformat<version_v>(basic_string_view_t, args...)`
  (format.hpp:44-52) → `vformat_to_pv` → no checker, no cache
  (`parse_formating_string_nocache`). A bad spec becomes result **content**
  starting with `"[Error]"` (see friction 4). Named args work here:
  `"who"_arg = value` (named_args.hpp:80-83) resolves by
  hash-then-string-compare at format time.
- Sibling literals for context: `"..."_str` (string.hpp:2505-2509) builds a
  `basic_str_t` **by value** — SSO-copied when it fits (≤30), otherwise a
  non-owning static view of the literal (capacity 0, but `is_stable()` — see
  friction 3); `"..."_cxstr` gives the static const object; `"..."_view`
  (views.hpp:673-675) is the plain `static_string_view_t`; `"c"_c`,
  `"..."_cs` are char/char-array; `"..."_arg` is the named-arg binder.
- Formatter resolution is a **priority ladder** over
  `default_formatter_t<version, T, N>`: 10 easy, 15 common (`operator<<`),
  19 `const char*`, 20 basic-specs/str/opt/named, 30 std::string_view /
  exception / error_code, 40 span, 55 formatter-of-formatter, 60 tuple, 90
  std::format (off), 100 ostream-`<<` (stream_formatters.hpp:39). That last
  rung is why any `<<`-printable type formats for free.

**Verdict on the literals:** once you know the shape, `_fmt` + `format()` is
genuinely the better default — compile-checked with outstanding diagnostics
and a constexpr-parsed runtime — and `vformat` is the escape hatch for
runtime-built format strings, with the (currently buggy, pinned) `ln`
variants and named args as its only extras.

## 6. build + run matrix (this session)

- g++ 14.2.0 `-std=c++2a -O1 -Wall -Wextra -Wshadow -Wsign-conversion
  -Wfloat-equal -Wformat=2`: **zero warnings, ~10.1 s wall**, 57/57 PASS.
- clang 19.1.7, same flags **plus `-Wcast-qual -Wrange-loop-construct`**:
  **zero warnings, ~8.7 s wall**, 57/57 PASS, byte-identical output to g++.
- g++ 14.2.0 `-O1 -g -fsanitize=address` (LeakSanitizer on): **57/57 PASS,
  zero findings** — the COW share/unshare/push_back paths, the format cache,
  the lazy stream and the implace buffers all run clean.
- **`-fsanitize=address,undefined` does not compile this library on gcc** —
  ~550 errors, none in the demo TU, all rooted in the constexpr static-data
  machinery: `string_abi.hpp:618: '(&str_litteral_t<47>.s) != 0' is not a
  constant expression`, cascading into `make_static_data`'s
  `callable_anyret_c` constraint (traits.hpp:288) and the `_fmt` checker
  instantiations (base.hpp:1053+). gcc under `-fsanitize=undefined` stops
  constant-folding pointer-null comparisons inside constexpr lambdas — a
  compiler × library interaction, *not* a runtime UB report (there is no
  runtime at all; it fails at compile time). `-fsanitize=undefined` alone
  reproduces it; `-fsanitize=address` alone is clean. clang's ASan/UBSan
  runtimes are not installed in this sandbox (`libclang_rt.asan*` missing),
  so the required sanitizer copy is the g++ `-fsanitize=address` build above.
  Reported here because the task asked for an `address,undefined` copy; the
  `undefined` half is not achievable with this compiler pair.
- Mutation check (harness sensitivity): in a copied tree, flipping
  `MJZ_cow_threashold_CACHE_LINE_N_` 4 → 0 (threshold 256 → 0, every heap
  block gets a refcount) makes **exactly check 56 fail** (the deep-copy
  expectation) — 55/57, exit 1. The pinned expectations do catch regressions.

## 7. style-alignment verdict

Same voice as the rest of mjz_lib and I adapted without pain: lowercase
everything, `MJZ_CX_FN`/`MJZ_MCONSTANT` macros as-is, `snake_case` types with
`_t` suffixes, `ns`-suffixed namespaces, `noexcept` everywhere (the whole
string family is noexcept — allocation failure is a *string error state*,
never an exception), `success_t` + `status_view_t` returns, `str_t` alias
pattern from the playground, `std::ignore = ` for deliberately unused
results, check()/counter harness copied from usage_registers.hpp. I kept the
author's coinage spellings everywhere I had to name them. The one place I
could not align: the library headers are comment-minimal by policy, so my
usage file carries the derivations instead (this file + header comment).

## 8. complexity notes (what a first-timer walks into)

- `basic_str_t` is ~2500 lines for one string, because the ABI is a
  hand-rolled bit-packing: 12 control bits across 1-2 bytes, an SSO buffer
  whose last byte doubles as the cap-minus-length byte, `u_headless_uintlen`
  accessors for len/cap, and a `when_t` (relax/own_relax/no_heap/as_sso)
  dispatch that decides destroy/copy/share per operation. Impressive, but
  every answer to "what does this do to my string" is 4 files deep.
- The formatting engine mirrors the whole runtime parser at compile time
  (`cx_parser_t`, `static_data_t` tables, 4 optimization levels) — that is
  where the ~10 s TU compile comes from. Per `print` call, `print_t` places
  a `formatting_object_t` plus cache in a 1 KiB stack block
  (`format_stack_size_v = 128·sizeof(uintlen_t)`) before writing a byte.
- Float printing is a from-scratch `big_float_t` engine (traits.hpp, several
  hundred lines) — correct on my round-half-even probe, but the author of the
  trailing-zero strip (traits.hpp:3688-3697) clearly wanted `{:g}`-style
  trimming and applied it to `fixed` too (pinned divergence).
- COW: refcount word inline before the data (8 bytes), atomic under the
  default `is_threaded`, threshold 256 from the allocator vtable; the
  whole heap story is ~450 lines (heaps.hpp) on top of a ~1500-line
  allocator-ref layer.
- The lazy face is a hand-rolled vtable + small-buffer/heap storage with
  refcounting (`basic_lazy_str_t`) — the one part with dynamic dispatch, and
  it composes cleanly with the output-iterator machinery.

## 9. final verdict

Yes, I would use this string family again — with three caveats pinned. Every
*answer* it gave me was right: 57/57 against hand derivations and a snprintf
oracle, on two compilers, clean under ASan. The compile-checked `"_fmt"` path
is better than std::format's (constexpr-parsed, cached, and the error
diagnostics name the index and both fragments), `basic_str_t`'s
SSO/COW/lazy/view lattice is coherent once you've read heaps.hpp, and the
implace/lazy/print faces compose through one output-iterator protocol. The
caveats: (1) `vformatln_to`/`vformatlna_to` silently drop the newline — use
the `_fmt` spellings until fixed; (2) `implace_str_t::operator()(b,e)`
silently returns empty — slice the inner `basic_str_t` instead; (3) fixed-float
formatting strips trailing zeros, so money formatting like `"{:.2f}"` is not
printf-compatible — this demo formats cents as two integers precisely to
avoid it. None of those were memory-unsafe or compile-breaking, so I pinned
them rather than fixed them; the one compile-breaking bug found
(base.hpp include) was fixed minimally and verified both ways.
