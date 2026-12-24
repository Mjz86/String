TASK ID: other-round-tuples

# patchbay — a modular-synth patch manager over the mjz tuple + utility family

An honest first-time-user report. Every expected answer was hand-derived on paper
before the first run (the derivations live in the usage file's header comment and
in the check names). Deliverable: `mjz_lib/test_users/usage_patchbay.hpp`
("PLUCK" patch: OSC1/OSC2/FLT/ENV, a cv/gate/note chain, a packed save blob, a
cable jack, reverse-order teardown) — **43/43 checks PASS, 0 FAIL, zero warnings
on both g++ 14.2 and clang 19.1.7, clean under `-fsanitize=address,undefined`.**
One of my own hand derivations was wrong and is documented below (rotr slip);
one compile-breaking lib bug was fixed (missing include); the aggregate_tuple
knob story turned out to be the headline finding.

## 1. what I read (fully)

- `mjz_lib/aggregate_tuple.hpp` (1781 lines — ~1600 of them the auto-generated
  `get_sized` / `get_sized_helper_c` n = 1..32 structured-binding ladders, with
  the author's generator scripts preserved as `MJZ_COMMENT` strings at :43-60
  and :1335-1349)
- `mjz_lib/tuple.hpp` (333) — `tuple_t`, `pair_t`, the `std::` protocol injection
- `mjz_lib/packings.hpp` (209) — `unaligned_holder_t`,
  `unaligned_optional_holder_t`, `bit_rotate_t`, the layout self-tests
- `mjz_lib/optional_ref.hpp` (398) — `optional_ref_t`,
  `char_storage_as_temp_t`, `multilambda_t`, `optional_of_t`,
  `scope_switcher_t`, the `no_type_ns` type-erased function machinery
- `mjz_lib/releasers.hpp` (359) — `releaser_t`, `conditional_releaser_t`,
  `void_struct_cast_t`, the `uintlen_t`/`branchless_teranary`/`uint_sizeof_t`
  utility belt
- `mjz_lib/traits.hpp` (463) — `is_totaly_trivial*`, `callable_c`/
  `callable_anyret_c`, `get_invalid_T_obj`, `get_XE_bitcast`/`from_XE_bitcast`,
  `bit_reverse_bitcast`, `funcptr_of_t`
- read-only context: `versions.hpp`, `all_macors.hpp` (macro definitions,
  `MJZ_PACKING_START_/END_` = pragma pack(1), the knob default at :139-141),
  `asserts.hpp`
- shape references: `graph/test/graph_users/usage_registers.hpp` (usage shape)
  and its `reports/registers.md`; `graph/test/graph_fuzz/sequence/
  s91_sequenced_tuple.hpp` (noted: that is the graph family's toposort TUPLE
  wrapper — a different "tuple" concept; not used or duplicated here)

## 2. the API surface (faces + one-line semantics)

| face | one-line semantics |
|---|---|
| `tuple_t<Ts...>` | linear-storage tuple; member `get<I>()`/`get_type<T>()`/`exact_get_type<T>()`, static `index<T>()`/`exact_index<T>()`, CTAD that decays, defaulted `==`, short-circuit lexicographic `<=>` |
| `pair_t<F,S>` | two-member pair with `first`/`second`, `get<I>()`, defaulted-ish `==`, lexicographic `<=>`; `MJZ_no_unique_address` members |
| `std::get`/`std::tuple_size`/`std::tuple_element` for both (tuple.hpp:311-331) | the deliberate std-namespace injection that lights up structured bindings and the tuple protocol for the mjz types |
| `is_mjz_tuple_c_` | detects the `is_mjz_tuple_c_uuid_...` marker member |
| `MJZ_aggregate_tuple_workaround` + `aggregate_ns_` | the knob (default **false**): when true, aggregates get `mjz::get<I>`/`mjz::tuple_size`/`mjz::tuple_element` via a structured-binding size ladder — **dead on arrival, see §5** |
| `get_sized<i, n>(obj)` (internal) | the arity-explicit binding ladder: decompose an n-member aggregate, return the i-th member by reference — the ONE working aggregate face |
| `mjz::get<I>` / `mjz::tuple_size` / `mjz::tuple_element_t` (aggregate_tuple.hpp:1749-1764) | pass-through to `std::get`/`std::tuple_size`/`std::tuple_element` for anything std-tuple-like (works for std::tuple AND mjz::tuple_t) |
| `unaligned_holder_t<T>` | `#pragma pack(1)` holder: alignment 1, `sizeof == sizeof(T)`; read safely via `create_aligned()` (bit_cast copy); `assume_aligned()`/`AA()` only if you can PROVE the address is aligned |
| `unaligned_optional_holder_t<T, minsize_>` | union with a `char[minsize_]` dummy: alignment 1, `sizeof == max(sizeof(T), minsize_)` — a fixed-width slot that can hold a T |
| `bit_rotate_t` | rotl/rotr as a value (also `x << r`, `x <<= r` operators); modular in the type's bit width |
| `optional_ref_t<T>` | non-owning nullable reference (the cable jack): `*`/`->`/`value()` (asserted), `value_or(T&)`, `perform`/`else_do`/`perform_else`, `optval()`/`operator+` → std::optional copy, move steals, `==` = pointer-identity then pointee-equality |
| `optional_of_t<T&>` | alias that maps references to `optional_ref_t` and values to `std::optional` |
| `releaser_t<Lambda, Resources...>` | RAII: dtor calls `lambda(get<0>, ..., get<n-1>)` — resources in FORWARD index order; resources live in the public `data` member (a `tuple_t`) |
| `conditional_releaser_t<Lambda>` | armable/disarmable scope exit: `run_now()` fires+disarms, `dont_run()` disarms, `noexcept_v` static flag, move transfers the armed bit |
| `is_totaly_trivial<T>` | the family's strictest triviality concept (trivial + noexcept everything) |
| `get_XE_bitcast<T, to_BE, do_reverse_if_NE>` / `from_XE_bitcast` | endian-aware byte serialization (the wire format) |
| `callable_c<Lambda, Sig>` / `callable_anyret_c` | signature-exact callability concepts (const/noexcept aware) |
| `mjz_integral_constant_t<lambda>` / `..._constants_t` | NTTP-lambda integral constants; the constants type indexes through a `tuple_t` |

## 3. the hand-derivation table (fact | expected | got | verdict)

all expected values were on paper before the first run. Representative rows
(the usage file pins 43 checks + 51 static_asserts):

| fact | expected (paper) | got | verdict |
|---|---|---|---|
| 2200.0f bits | 1.00010011000₂×2¹¹, exp 138 → 0x45098000 | 0x45098000 | PASS |
| 0.75f / 0.5f bits | 0x3F400000 / 0x3F000000 | same | PASS |
| 0.8f / 0.6f bits (repeating 1100/1001, rounded) | 0x3F4CCCCD / 0x3F19999A | same | PASS |
| 2.5f / 240.0f / 120.0f bits | 0x40200000 / 0x43700000 / 0x42F00000 | same | PASS |
| 4.7f bits | 0x40966666 | 0x40966666 | PASS |
| packed blob layout | 40 bytes, align 1, cutoff at offset 2; unpacked twin 44 bytes | 40/1/2 and 44 | PASS |
| all 40 blob bytes | `50 4c 00 80 09 45 00 00 40 3f f9 ff 07 00 cd cc 4c 3f 9a 99 19 3f 02 00 00 00 20 40 00 00 70 43 00 00 00 3f 00 00 f0 42` | byte-identical (memcmp vs memcpy oracle too) | PASS |
| BE wire bytes of 2200.0f / 0.75f | `45 09 80 00` / `3f 40 00 00`, and `from_XE_bitcast` round-trips | same | PASS |
| `unaligned_optional_holder_t<uint8_t,4>` | sizeof 4, align 1 | 4/1 | PASS |
| chain sort (tuple `<=>`, cv first) | F4,F3,F2,F1,F0 → notes 0 69 60 69 69, gates 0 0 1 1 1 | identical; std::tuple oracle identical | PASS |
| pair ordering | first decides; equal firsts fall to second; `== 0` on identical | same; std::pair oracle agrees | PASS |
| `get_sized` reads/writes knobs | returns `int16_t&`; retune -12 + mix 0.75f visible via native bindings | same | PASS |
| tuple `index<bool>()`/`exact_index<bool>()` | 1 / 1 | 1 / 1 | PASS |
| single 4-resource releaser | lambda receives OSC1, OSC2, FLT, ENV (forward index order — read off the recursive `call()` at releasers.hpp:253-261) | exactly that | PASS |
| nested 4-releaser chain | unwinds ENV, FLT, OSC2, OSC1 (reverse construction) | exactly that | PASS |
| conditional releaser | armed fires once; `dont_run()` suppresses; `run_now()` fires + disarms (no double fire) | exactly that | PASS |
| `releaser_t::data` | public `tuple_t`; `std::get<0>` == "OSC1" pre-fire | yes | PASS |
| jack reference semantics | `jack->channel = 5` visible on the cable; `optval()` is a copy (mutation isolated) | yes | PASS |
| jack `==` | same-cable ==; distinct-but-equal cables == (pointee compare); empty==empty; empty!=engaged | all four | PASS |
| jack move | source empty, destination engaged; `reset()` empties | yes | PASS |
| **`bit_rotate_t::rotate_right(0x97,3)`** | **0xE2 (my paper)** | **0xF2** | **my derivation was WRONG** — the low 3 bits `111` wrap to the TOP: `111|10010 → 1111 0010 = 0xF2`; `(x>>3)|(x<<5) = 0x12|0xE0 = 0xF2`. Fixed the derivation (usage file + header comment), not the lib; the lib matches `std::rotr`. rotl(0x97,3)=0xBC and `<<=` by 4 → 0x79 were correct. |
| knob ON + public aggregate faces | (compiles, `is_small_aggregate_c<osc_t>` true) | **hard compile error on BOTH compilers** | lib defect, see §5 |

## 4. frictions + bugs (file:line each)

**Lib fix applied (the one allowed class — compile-breaking):**

1. **`aggregate_tuple.hpp:24` (fix)** — the shipped header used `get_invalid_T_obj`
   (defined in `traits.hpp:192`) but only included `memories.hpp`; nothing in the
   `memories → packings → releasers → tuple → all_macors` chain reaches
   `traits.hpp`. With the knob ON, gcc hard-errors ("no arguments to
   `get_invalid_T_obj` that depend on a template parameter", first hit
   aggregate_tuple.hpp:1358) and clang SFINAE-swallows the missing name, silently
   evaluating every aggregate face to false. Fix: added
   `#include "traits.hpp"` next to the existing `#include "memories.hpp"`.
   Style-faithful (mirrors the include-before-guard pattern of packings.hpp:24,
   traits.hpp:24, optional_ref.hpp:24). With the knob OFF (the default) the fix is
   inert.

**Lib defects found (documented, not fixed — not on the demo's critical path
and not memory-unsafe):**

2. **`aggregate_tuple.hpp:1358-1359` (`get_sized_helper_c`)** — the size probe
   binds wrong-arity structured bindings inside a **lambda body** inside
   `requires`. Lambda bodies are not in the immediate context, so arity mismatch
   is a **hard error, not a substitution failure**, on g++ 14.2 ("only 1 name
   provided for structured binding ... decomposes into 3 elements", required
   from :1695/:1704) AND clang 19.1.7 ("type 'osc_t' decomposes into 3 elements,
   but only 1 name was provided", :1359). Consequence: with the knob ON, *every*
   public aggregate face (`mjz::get<I>(agg)`, `mjz::tuple_size<agg>`,
   `is_small_aggregate_c<agg>`, `mjz::tuple_element`) is unusable — see §5.
   The author's own comment admits it: all_macors.hpp:134-138 "dosent work in
   gcc :(", waiting for C++26 `auto [...args] = E{}`.
3. **`tuple.hpp:199-200`** — `tuple_t<>` (the empty tuple) cannot be
   instantiated: the empty pack falls back to the primary `tuple_strorage_t`
   (line 32), which has no `get`/`type_get`, so `using base_t_::get;` is a hard
   error on both compilers (`'get' has not been declared in ...`). Empty tuples
   are legal for `std::tuple`; here even `tuple_t<> e{};` breaks.
4. **`tuple.hpp:150-152`** — the converting ctor forwards `Us&&...` verbatim
   into brace-init, so passing e.g. an `int` literal where a `uint8_t` element
   is expected triggers `-Wnarrowing` from INSIDE the lib (diagnostic points at
   the lib, not the caller). The demo always passes exact-typed values.
5. **`tuple.hpp:72` + `:161`** — comparing float-element tuples with `==` fires
   `-Wfloat-equal` from inside the lib under clang (the defaulted element
   `operator==`). Un-suppressible from user code; the demo compares via
   `(a <=> b) == 0`, which is both warning-free and exact.
6. **`aggregate_tuple.hpp:1741-1743`** — latent off-by-one:
   `is_small_aggregate_c` validates `get<0..size-2>` only
   (`make_index_sequence<size()-1>`), never the LAST member. Unreachable today
   (the concept hard-errors upstream, see #2), but if the ladder ever works, an
   aggregate with an unbindable last member would still qualify, and
   `mjz::get<size-1>` would return `void`.
7. **`packings.hpp:41-56`** — `assume_aligned()`/`AA()` return a `T&` through
   `std::assume_aligned`: on a holder that is genuinely unaligned (the whole
   point of the type — my blob's cutoff sits at offset 2) that is UB. The safe
   read is `create_aligned()` (bit_cast copy); `assume_aligned` is an expert
   escape hatch for when the outer storage happens to be aligned. The demo never
   calls it.
8. **`releasers.hpp:232`** — `releaser_t` takes the lambda AND every resource
   as `reasorces_t&&...` with **no deduction guide**, so lvalue resources fail
   to bind — including string literals, with a confusing CTAD error
   ("cannot bind rvalue reference of type `const char (&&)[4]`"). The demo moves
   everything in (`std::move`), which is the intended ownership story anyway
   (it OWNS the resources), but the error message teaches nothing.
9. **`optional_ref.hpp:40`** — `value_or(T&&)` is `= delete`, so there is no
   rvalue fallback: you must keep a named fallback object alive. Contrast with
   `std::optional::value_or` which takes anything.
10. **`optional_ref.hpp:32-39`** — `operator*`/`value()` on an empty handle
    only assert through `asserts.assume_rn` (trust level 0 — compiled out
    unless the lib is built in debug); unlike `std::optional::value()` it cannot
    throw. Documented in the usage file; the demo never dereferences an empty
    jack.
11. **`tuple.hpp:323-326` vs `:315-318`** — `std::tuple_element<I, pair_t>`
    is constrained (`requires(I < 2)`) but `std::tuple_element<I, tuple_t>` is
    not — an out-of-range `I` on `tuple_t` is a hard error instead of a
    substitution failure. Minor asymmetry.

**Frictions (usage-level, not defects):**

12. **the get<> story**: FOUR get mechanisms coexist — the member `get<I>()`
    (with four ref-qualifier overloads), `get_type<T>()`/`exact_get_type<T>()`,
    the injected `std::get<I>` (namespace std!, tuple.hpp:327-330), and
    `mjz::get<I>` (aggregate_tuple.hpp:1760+). Which one you reach for depends
    on the type: `std::get` works on `tuple_t`/`pair_t` (via injection),
    `mjz::get` works on std-tuple-likes and mjz tuples (two hops:
    `std_tuple_like_c` → `std::get` → member), and on aggregates it is dead.
    The member `get<I>() &` returns `(data)` (a `T&`) while `get<I>() &&` returns
    `static_cast<T&&>` — fine, but you have to read the code to know.
13. `MJZ_EXPORT namespace std { ... }` (tuple.hpp:311) — the lib injects
    overloads into namespace std to light up structured bindings. Practically
    works, formally the classic gray zone; a first-time user should know their
    `auto [a, b] = mjz_pair;` depends on it.
14. aggregate support, when it works at all, is arity-limited to 32 members and
    capped by the ladder's `n == 1..0x20` chain — fine for knob aggregates,
    surprising for big ones.
15. The knob must be defined before the FIRST mjz include (all_macors.hpp
    defaults it) — order-sensitivity that costs a debug cycle if you get it
    wrong (the define silently no-ops if all_macors came first through another
    header).

## 5. the aggregate_tuple story

**What the file actually is:** NOT a tuple type. `aggregate_tuple.hpp` makes
PLAIN AGGREGATES satisfy a tuple protocol (`get<I>`, `tuple_size`,
`tuple_element`) by (a) counting members with `aggregate_size_t<T, 32>` (a
recursive "can I bind exactly n members?" probe), and (b) reading the i-th
member with `get_sized<i, n>` (structured bindings, auto-generated for n = 1
.. 32). The public faces are `mjz::get<I>(agg)`, `mjz::tuple_size<agg>`,
`mjz::tuple_element<I, agg>`, and the concept `is_small_aggregate_c<agg>`.

**When to prefer it over tuple.hpp:** in the intended design, you would prefer
it when your data is already aggregates (my per-knob settings structs: osc
{int16,float,uint8}, filter {float,float}, env {float×4}) and you want generic
tuple code (`mjz::get`, protocol pass-through) over them without changing the
types. In practice — as shipped, on these compilers — you cannot: the public
faces hard-error (§4 #2) and the knob defaults OFF, so today the file's real
value is (a) the pass-through `mjz::get`/`mjz::tuple_size`/`mjz::tuple_element`
for std-tuple-likes (works for both `std::tuple` and `mjz::tuple_t`), and
(b) the internal `get_sized<i, n>` ladder, which works perfectly when you name
the arity yourself (the demo reads AND writes every knob through it, 14
constexpr pins + runtime cross-check against native structured bindings).

**What the knob toggles:** `MJZ_aggregate_tuple_workaround` (default false,
all_macors.hpp:139-141) compiles in/out the entire `aggregate_ns_` plus the
aggregate specializations of `mjz::get`/`mjz::tuple_size`/`mjz::tuple_element`
plus `is_small_aggregate_c`. OFF (default): `is_small_aggregate_c` is
unconditionally false (aggregate_tuple.hpp:1745-1747, the
`concept ... = false;` itself at :1747) — the namesake feature
does not exist. ON: the code compiles (after my traits.hpp include fix) but
every public aggregate face is a hard error on both compilers — wrong-arity
structured bindings inside a lambda body in `get_sized_helper_c`
(aggregate_tuple.hpp:1358-59) are not SFINAE-able in C++20. The author's
comment at all_macors.hpp:134-138 says exactly this ("dosent work in gcc :(")
and points at C++26 `auto [...args] = E{}` as the real fix.

**Verdict:** the knob is a tombstone for a feature that cannot work in
C++20; the file's honest current value is the pass-through + the internal
ladder + the concept vocabulary. My demo ships with the knob ON (that is the
documented purpose of the knob), reads/writes knobs via `get_sized`, and pins
`!std_tuple_like_c<aggregate>` (the safe, true fact) while documenting that
`is_small_aggregate_c` cannot even be evaluated.

## 6. style-alignment verdict

The usage file follows the reference shape exactly (usage_registers.hpp):
`#ifndef MJZ_USERS_USAGE_PATCHBAY_FILE_` guard; `namespace patchbay_demo`;
`using namespace mjz;`; the `check()` helper with `[PASS]/[FAIL]`, `%2llu`
numbering and global `g_checks`/`g_failed`; hand tables as `inline constexpr`
data up top; independent oracles (std::tuple ordering, std::pair, a manual
memcpy packer); no interactive input; final
`RESULT: patchbay 43/43 checks passed, 0 failed` and `return int(g_failed)`;
`using patchbay_demo::run_patchbay;` at the end; only TRUE relative
`../`-includes of my six family headers; 51 static_asserts pinning the
constexpr story. The author's coinages all stand (`tuple_strorage_t`,
`reasorces_t`, `teranary`, `macors`, `strorage`, `trivially_relocatable`
spelling games, the `MJZ_aggregate_tuple_workaround` name). Style verdict:
**aligned** — the family is macro-heavy and constexpr-first, and the demo
matches the local idioms (e.g. never spelling float `==`, using `mjz::ignore`,
`uintlen_t`, `(ull)` printf casts).

## 7. complexity notes

- Compile time, full 800-line usage TU at -O1: **g++ 14.2 ≈ 1.9 s**, **clang
  19.1.7 ≈ 1.9 s**; the bare six-header include (knob off) is ≈ 1.5 s on g++ —
  the cost is dominated by the `all_macors → include_externals → import_std_`
  chain (it pulls `<regex>`/`stdc++.h`-scale content), not by the family code
  itself. Cross-family note: any single mjz header drags that whole external
  prelude.
- `aggregate_tuple.hpp` is 1781 lines of which ~1600 are generated ladders
  (`get_sized`, `get_sized_helper_c`, the `get` dispatch at :1621-1692). With
  the knob OFF they compile to nothing; with it ON, an unfixable hard error
  lurks in them. The recursion `aggregate_size_t<T, 32→1>` would be O(32)
  concept evaluations per size query even if it worked.
- `tuple_t` is EBO-friendly (per-element base classes,
  `MJZ_maybe_trivially_relocatable`), all-zero-overhead on -O1; the chain sort
  and blob memcmp are trivially cheap at these sizes.
- `releaser_t`'s `call()` recursion is linear in resource count, at dtor time,
  with perfect forwarding; the resources sit in a `tuple_t` (public `data`)
  — one header feeding another, which the demo pins.
- `optional_ref_t` is pointer-sized; moves are `std::exchange` (no allocation).
- ASan+UBSan (g++ -O1): **clean run, 43/43, exit 0, no reports** — including
  the packed-blob reads/writes through `#pragma pack(1)` holders and the
  unaligned float at offset 2.

## 8. the final run verdict

- g++ 14.2, `-std=c++2a -O1 -Wall -Wextra -Wshadow -Wsign-conversion
  -Wfloat-equal -Wformat=2`: **zero warnings, 43/43 PASS, exit 0**.
- clang 19.1.7 (the author's compiler), same flags plus `-Wcast-qual
  -Wrange-loop-construct`: **zero warnings, 43/43 PASS, exit 0**.
- g++ + `-fsanitize=address,undefined`: clean.
- One hand derivation of mine was wrong (rotate_right), fixed on my side and
  flagged in-file; every other pinned expectation held on the first run.
- One compile-breaking lib bug fixed (missing `traits.hpp` include,
  aggregate_tuple.hpp:24); the headline lib finding is that the file's
  namesake feature (the aggregate tuple protocol, with or without the knob)
  is dead code on both current compilers, which the author's own comment
  already concedes.

Would I use it again: yes, for `tuple_t`/`pair_t` (the protocol injection just
works and compares sort exactly as hand-derived), for `packings.hpp` (the blob
story is exactly what it advertises — dense, byte-exact, self-checked), for
`optional_ref_t` and the releasers (small, sharp, correct). For
`aggregate_tuple.hpp` I would keep the knob at its default OFF, use the
pass-through, and wait for C++26 with the author.
