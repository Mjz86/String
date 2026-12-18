TASK ID: other-round-containers

# aquarium — a public aquarium's daily-operations log over the containers + lifetime + id family

An honest first-time-user report. An earlier session of this same task wrote
`mjz_lib/test_users/usage_aquarium.hpp` (a 12-fish / 5-tank census on
`unordered_vector.hpp`, the last-8 water-quality window on `ring.hpp`, the
morning feeding rounds as a `ccoro.hpp` sequence, tank ids from `id.hpp`,
scrubber-cage borrows traced by `lifetimes.hpp`, a quarantine scratchpad on
`memories.hpp`, the keeper's report through `outputs.hpp`) but was cut off
before the verification/report leg. This session did the honest part: I
re-read all seven components from the sources myself, re-derived every pinned
expectation against the code **before** the first run, rebuilt, ran, mutated,
and standalone-probed. **45/45 checks PASS, 0 FAIL, zero warnings on g++ 14.2.0
and clang 19.1.7; clean under `-fsanitize=address,undefined` (which — unlike
the strings family, where gcc cannot even compile it — builds and runs fine
here). No lib bug survived the oracle, so no lib file was touched.**

## 1. what I read (fully, before touching the demo)

- `mjz_lib/graph/test/uvec_test.hpp` (193) — FIRST, as the ledger input: the
  only existing test that EXERCISES this family beyond an instantiation
  smoke. It is a **benchmark**, not a correctness gate (its own banner:
  "always returns 0 -- a benchmark, not a pass / fail gate",
  uvec_test.hpp:11-13). Details in §5.
- `mjz_lib/unordered_vector.hpp` (1666) — `unordered_vector_t` in full (the 5
  parallel vectors — flat digital tree, values, keys, hash caches, two
  reverse-index vectors — plus `hasher_t`'s depth-seeded hashing,
  `place_find`, `insert`, `erase`, `find`, the spans and the
  `MJZ_random_access_interface_of` face), `unordered_vector_str_t`, and
  `interning_vector_t`; the last three variants (`leveled_`,
  `two_leveled_`, `inline_two_leveled_interning_vector_t`, lines 380-1666)
  skimmed for the surface map only — the demo does not ride them.
- `mjz_lib/ring.hpp` (113) — all of it: `capacity/head/tail` are public, so
  every derivation below is literally readable off the fields.
- `mjz_lib/ccoro.hpp` (295) — all of it: the frame ABI
  (`program_counter`/`state_machine_fnp`), the state predicates, the handle's
  forwarding faces, `execute`/`execute_stack`'s "brucratic loop", the
  suspend/transfer/retry/fatal vocabulary, `set_handle`, and
  `base_coroutine_stack_frame_t`.
- `mjz_lib/outputs.hpp` (94) — all of it: `MY_cout_t` with its
  `if constexpr (log)` compile-out, the `mjz_cout_t_<Cout_get>` NTTP-lambda
  template, `print`/`println`/`println_FE`/`do_FE`, `mjz_debug_cout`.
- `mjz_lib/id.hpp` (107) — all of it: `type_id_t::fullname_intern`/
  `name`/`name_storage_t`, `actual_name`, `hash_of_t_nzero_v`.
- `mjz_lib/lifetimes.hpp` (74) — all of it (six printed special members behind
  `#if MJZ_DO_DEBUG_COUT && MJZ_WITH_iostream`).
- `mjz_lib/memories.hpp` (810) — the memory predicate and raw-copy family
  (`memory_has_overlap`, `memory_is_inside`), `memcpy`/`memmove` (and that
  `memcpy` counts ELEMENTS), `memcpy_swap`, `mem_byteswap`/`mem_bitswap`,
  `mjz_memset`, `mjz_binary_search` with its 8-element linear tail,
  `cpy_bitcast`/`make_bitcast`, `byteswap`/`bitswap`,
  `is_trivially_relocatable_v`, `unbounded_stack_t`.
- Verification reads (contract lookups, not walks): `byte_str/hash_bytes.hpp`
  (`hash_bytes<ret_t>(ptr, len, seed = 0xc70f6907)`, the murmur64 core),
  `byte_str/iterator.hpp:194-330` (`random_access_iterator_of_t` —
  `reference = decltype(range[i])`, which is how structured bindings ride),
  `all_macors.hpp:999-1040` (`MJZ_random_access_interface_of`) and `:166-172`
  (the knob defaults: `MJZ_WITH_iostream true`, `MJZ_DO_DEBUG_COUT`),
  `tuple.hpp:216-320` (`pair_t` + its `tuple_element` specialization),
  `byte_str/views.hpp` (`static_string_view_t`'s `data`/`length`/`hash`),
  and the include chain `unordered_vector.hpp → tuple.hpp → all_macors.hpp`
  (why the demo's pre-include knob works).
- Shape references: `graph/test/graph_users/usage_registers.hpp` +
  `reports/registers.md` (the brief's named shape), and sibling
  `test_users/reports/bakery.md` for this folder's house report shape.

## 2. API surface → aquarium mapping

| aquarium need | library face | what I pinned |
|---|---|---|
| fish census, stable tags | `unordered_vector_str_t<version_v, array<char,12>, fish_rec_t>` | insert returns the NEW back slot; duplicate insert = insert-or-find (no upsert); `find`/`erase`/`values()`/`keys()`/`operator[]`/range-for |
| illness + recovery churn | `erase(key)` swap-and-pop | exact moved-in rows and slots after each erase; back-erase quiet case; full drain + identity re-scan |
| independent oracle | plain `std::vector` + my own swap-and-pop + `std::deque` | row-for-row mirror of `values()`/`keys()`; keep-last-8 window equality |
| tank ids that cannot move | `any_ns::type_id_t<T>::name()`, `actual_name`, `hash_of_t_nzero_v` | 5 pairwise-distinct names, byte-identical twin faces, nzero contract, re-read after churn == snapshot |
| tank-name interning | `interning_vector_t<version_v, uintlen_t>` + `hash_bytes_t::hash_bytes` | 12 inserts → ids {0,0,0,1,1,1,2,2,3,3,2,4}, size 5, re-insert answers 1, foreign miss |
| last-8 water-quality window | `basic_index_ring_t` (index ring over caller-owned slots) | enqueue/dequeue slot arithmetic, full refusal sentinel, drop-oldest, wrap, drain order, clear() origin quirk, cap-0 degenerate, `has_invariant` every step |
| morning feeding rounds | `base_coroutine_stack_frame_t` + my `step` machine + `base_coroutine_handle_t` | pc trace 2,3,4,5,0; retry inside one `execute_stack`; cancel pc 3→-3; destroy→cleanup→none; noop/null degenerates |
| scrubber-cage borrows | `lifetimes_indicator_t` as a base of the census value type | intake trace counts; erase traces (1 move-assign + 1 dtor vs 0 + 1); the slot-alias borrow hazard |
| quarantine scratchpad | `memset`/`memcpy`/`memcpy_swap`, `memory_is_inside`/`memory_has_overlap`, `unbounded_stack_t<8>`, `byteswap`/`bitswap`, `mjz_binary_search`, `is_trivially_relocatable_v` | byte-exact blobs, half-open overlap, base-16/24/40 stack arithmetic, 0x04030201 / 0x20C04080, the six bounds |
| keeper's report | `mjz_cout_t_<[]() -> keeper_cout_t>` (my always-on sink) + `mjz_debug_cout` | report content + newline; print/println/println_FE discipline; the knob this file turned on |

## 3. hand-derivation table (derived before the first run; got == expected on every row)

| fact | expected (paper) | got | verdict |
|---|---|---|---|
| 12 inserts F01..F12 | slots 0..11 (insert pushes, answers new back slot) | 0..11 | PASS |
| duplicate insert of F05 | answers existing slot 4, size stays 12, value NOT overwritten | 4 / 12 / not | PASS |
| find all tags / "F99" | insert-time slots; miss = nullopt | as derived | PASS |
| range-for over census | 12 rows in insertion order (keys + species) | as derived | PASS |
| erase F04 (slot 3) then F07 (slot 6) | size 10; F12 11→3, F11 10→6 with records intact | as derived | PASS |
| re-insert F04, F07 | size 12; final map {0:F01 1:F02 2:F03 3:F12 4:F05 5:F06 6:F11 7:F08 8:F09 9:F10 10:F04 11:F07} | as derived | PASS |
| oracle mirror | my std::vector swap-and-pop == lib `values()`/`keys()` row for row | equal | PASS |
| THE ID STORY | F12's saved slot id 11 stale (find says 3) while key lookup intact; id.hpp hashes re-read == snapshot | as derived | PASS |
| erase current back (F07@11) | size 11, every other slot unchanged | as derived | PASS |
| rolling drain → 0 → re-scan | sizes equal to 0, all finds miss, re-insert = identity map | as derived | PASS |
| interning 12 tank-name hashes | {0,0,0,1,1,1,2,2,3,3,2,4}, size 5, re-insert→1, 5 finds hit, foreign misses | as derived | PASS |
| fresh cap-8 ring | empty, not full, size 0, invariant, front/back = uintlen_t(-1) | as derived | PASS |
| 8 enqueues h0..h7 | slots 0..7, full, front 0 back 7, 9th enqueue REFUSED (-1), size stays 8 | as derived | PASS |
| drop-oldest for h8 | dequeue→0 (head=1 tail=8), in_range: only slot 0 free, enqueue→0 (head=1 tail=9, front=1 back=0) | as derived | PASS |
| h9 wraps | dequeue→1, enqueue→1, head=2 tail=10, front=2 (h2) back=1 (h9) | as derived | PASS |
| deque oracle | window h2..h9 at slots (2+k)%8 = 2,3,4,5,6,7,0,1, row-for-row equal | equal | PASS |
| drain a copy | dequeues exactly 2,3,4,5,6,7,0,1 then -1; head==tail==2; next write slot 2 (origin never rewinds); original intact | as derived | PASS |
| clear() quirk | cap-4 ring, 2 pushes, clear → head=tail=2, next enqueue answers slot 2, not 0 | 2 | PASS |
| cap-0 ring | is_empty AND is_full both true; enqueue/dequeue both -1 | as derived | PASS |
| ccoro stepping | execute()→pc 2 (fed 1), resume()→pc 3 (fed 2), execute_stack() with Ray-Lagoon retry looping INSIDE one call →pc 4 (fed 3, ray_attempts 1) | as derived | PASS |
| feeding results | {(T0,120),(T1,850),(T2,400),(T3,35),(T4,12,done)}, total 1417 g, done (pc=0) | as derived | PASS |
| done-frame protocol | resume() false, request_cancel() false (pc not positive) | as derived | PASS |
| cancellation | request_cancel flips 3→-3 true, second refused; canceled step skips 3 tanks (fed=2, skipped=3), finishes done | as derived | PASS |
| destroy() | re-enters pc==0 cleanup state (cleanup_done), end_final_suspend kills fnp → none (is_done() false), second destroy() false | as derived | PASS |
| handle degenerates | noop: is_noop, !can_exe, execute() false, !is_done, !is_none; null: is_none, falsy, all ops false | as derived | PASS |
| borrow intake trace | exactly 4 default ctors, ≥4 move-ctors (vector growth may add), size 4 | 4 / ≥4 | PASS |
| middle-erase trace | EXACTLY 1 `[move]=` + 1 dtor + 0 move-ctors (the popped back row) | 1/1/0 | PASS |
| back-erase trace | 0 move-assigns + 1 dtor | 0/1 | PASS |
| borrow hazard | slot-0 alias keeps its address, silently shows CAGE-4's data; find(CAGE-4)==0; minutes 30 | as derived | PASS |
| scratchpad bytes | 'Q'-fill; "ECHO:appetite OK"@8 (16B), "MED 250mg"@32 (9B), gap untouched | as derived | PASS |
| memcpy_swap 9B | @8 "MED 250mg", @32 "ECHO:appe" | as derived | PASS |
| overlap predicates | blob inside pad; foreign not; disjoint no; self yes; touching-disjoint no (half-open) | as derived | PASS |
| unbounded_stack_t<8> | push(13)→base-16, push(4)→base-24, pop(4), push(20)→base-40 (all 8-aligned); normalize(13)=16, (20)=24; unwind → base | as derived | PASS |
| swaps | byteswap(0x01020304)=0x04030201; bitswap=0x20C04080; cpy_bitcast round-trips 0xDEADBEEF | as derived | PASS |
| mjz_binary_search {2,5,8,12,20} | lower(8)=2, upper(8)=3, lower(13)=4, lower(21)=5, lower(1)=0, lower(5)=1 | as derived | PASS |
| relocatability | uint32_t trivially relocatable; lifetimes-traced cage_borrow_t NOT (tracing members force real moves) | as derived | PASS |
| keeper's report | prints census 12, 1417 g, window 8:00-15:00, ends with newline | as derived | PASS |
| newline discipline | print none, println exactly one, println_FE per-arg (3 args → 3) | as derived | PASS |
| debug knob | MY_cout_t::log true → mjz_debug_cout prints (release would compile it out) | as derived | PASS |

## 4. frictions + bugs (file:line)

**Lib bugs found: NONE.** Every lib answer matched the hand derivation and the
std::vector/std::deque oracles on the first run; nothing was compile-breaking
or memory-unsafe, so **no lib file was modified** (the seven headers are
byte-for-byte as I found them).

**Demo-file fixes made this session (both in my own file, not the lib):**
`alignas(8)` on the scratchpad behind the `unbounded_stack_t<8>` check (the
alignment claim was riding on ABI stack layout; now standard-guaranteed), and
one prose correction ("window 08:00-15:00" → "8:00-15:00" — the report prints
hour 8 with no leading zero, exactly what the assertion pins).

**Friction notes (honest):**

1. **The id story is two different stories and the header never says so.**
   `insert()` answers a slot id that swap-and-pop silently invalidates
   (unordered_vector.hpp:176-191: `m_values[node-1] =
   std::move(m_values.back())` — the KEY lookup survives via the tree relink
   at :183-184, the SLOT id does not), while `id.hpp`'s type ids are
   compile-time constants that cannot move. "Stable ids across removals" is a
   property you build (key + find, or an outside id mint), not one the
   container gives. Related trap: the non-const `keys()` overload is commented
   out (unordered_vector.hpp:229-230) — deliberate ("dont modify the key!.."),
   but it means a mutable-key refactoring hits a wall with no alternative in
   the header.
2. **`insert` is insert-or-find, NOT upsert** (unordered_vector.hpp:143-145:
   duplicate key → `return uintlen_t(node - 1)` before any value write). A
   duplicate insert silently drops the value you passed — no error, no
   overwrite. If you treat it as std::map::insert_or_assign you lose updates
   without a single warning. Same shape in `interning_vector_t::insert`
   (:337-339). Both pinned as checks.
3. **ring.hpp's full/empty disambiguation and the un-rewinding origin.**
   head/tail are monotone counters; `normalize()` only fires when
   `head >= capacity` (ring.hpp:68-75), so the physical origin never rewinds:
   after a full drain OR after `clear()` (:106-110, which just sets
   `head = tail`) the next write lands at the OLD head slot, not 0 — a quirk
   that will surprise anyone expecting clear() to reset the ring. And the
   SAME sentinel `uintlen_t(-1)` means "empty" for `front()`/`back()` (:77-87)
   and "refused" for `enqueue()`/`dequeue()` (:89-104) — one value, two
   meanings, disambiguated only by which call you made. A cap-0 ring is empty
   AND full at once (size 0 == capacity 0) — cute, but worth pinning.
4. **The ccoro stepping protocol is a convention, not a type.** The frame ABI
   is two raw fields (ccoro.hpp:71-72); everything else is your discipline:
   pc==1 on_start, pc==0 done, pc<0 canceled and STICKY (`request_cancel`
   negates a positive pc, ccoro.hpp:117-122 — and `reached_nth_suspend` keeps
   the sign, :200-202); `destroy()` re-enters the machine at pc==0, so your
   state machine MUST have a cleanup state or `end_final_suspend()`'s assert
   fires (:174-178); `reached_retry()` returns `coro_handle()`
   (:212-214), i.e. the same frame re-enters INSIDE one `execute_stack` loop
   (:142-151) — the retry must make progress or the "brucratic loop" (the
   author's own word, :138-141) spins forever. The driver faces differ
   subtly: `execute()` chases tail transfers across frames, `resume()` is
   `can_resume() && execute()`, `destroy()` is `is_done() && execute()`. None
   of this is documented outside the code.
5. **lifetimes.hpp changes your type's semantics by build mode.** The trace
   members exist only under `#if MJZ_DO_DEBUG_COUT && MJZ_WITH_iostream`
   (lifetimes.hpp:30) — so a type deriving `lifetimes_indicator_t` has
   user-defined (tracing, but correct) moves in a debug build and implicit
   trivial ones in release; `is_trivially_relocatable_v` flips between the
   two builds (pinned as a check). To count swap-and-pop's exact member calls
   you must (a) pre-define the knob BEFORE the lib is included (the demo
   `#error`s if it arrived too late, usage_aquarium.hpp:86-88,113-116), and
   (b) know that the dtor print "~lifetimes_indicator_t()->" CONTAINS the
   ctor print's text, so counting ctors means subtracting dtors — and that
   `[move]=` (assignment, what erase does) differs from `[move]`
   (construction, what push_back/growth does) by one character.
6. Smaller bites: `mjz::memcpy<T*>` counts ELEMENTS not bytes
   (memories.hpp:330-344) — it is byte-correct only because the demo passes
   `char*`; `erase` of a missing key is a silent no-op
   (unordered_vector.hpp:174-175); `mjz_debug_cout` compiles to nothing in a
   plain release build (`if constexpr (log)`, outputs.hpp:39-42) so a
   forgotten knob prints nothing with no warning; `back()`'s double-index
   arithmetic (ring.hpp:83-87) is the least readable 3 lines in the family.

## 5. what uvec_test.hpp ALREADY covers vs what I walked (the ledger)

**Already covered by `graph/test/uvec_test.hpp` (read first, not duplicated):**
it is the author's unordered_vector BENCHMARK — 1M reverse-order inserts into
`unordered_vector_str_t`, find over hit/miss mixes, erase of the first half in
iota order, and a structured-bindings iterate, each timed against a
`std::unordered_map` baseline, with every result discarded via `just_do(...)`.
It has **no expected values and no pass/fail checks** (it "always returns 0"),
it never touches erase ORDER-OF-POSITION semantics, and it reaches the lib
only through `alllib_import.hpp` (the whole-library include). The only other
place these faces appear in a test is `graph/test/instantiate_check.hpp`
(:333-344 one insert/find/erase + one ring enqueue/front/dequeue, :467-470 the
noop ccoro handle) — but that file is a compile/instantiation gate by its own
admission ("the compile check, not the semantics"): every result is discarded
into a sink. No ring, ccoro, id, lifetimes, memories or outputs SEMANTICS are
pinned anywhere in the tree.

**What this walk added (none of it previously tested):** insert's exact
return-slot contract; insert-or-find (not upsert) duplicate semantics; the
exact swap-and-pop landing slots (middle erase, back erase, double erase +
re-insert), the slot-id-staleness vs key-stability vs compile-time-id
triangle; a row-for-row std::vector oracle; full drain + identity re-scan;
`interning_vector_t`'s first-seen id assignment, duplicate re-insert and
foreign miss; the whole `basic_index_ring_t` slot arithmetic (fill, refusal
sentinel, drop-oldest, wrap, drain order, clear() origin quirk, cap-0
degenerate, `has_invariant` after every mutation) against a std::deque oracle;
the ccoro protocol end-to-end (both driver faces + `execute_stack`, retry
inside one call, final suspend, sticky cancellation, destroy/cleanup/none,
noop and null handles); the lifetimes trace counting of all three erase
shapes and the borrow-slot-alias hazard; memories' memset/memcpy/memcpy_swap
byte-exactness, the half-open overlap predicates, `unbounded_stack_t`
arithmetic, byteswap/bitswap, all six `mjz_binary_search` bounds, and
`is_trivially_relocatable_v`'s debug/release flip; and the outputs
print/println/println_FE discipline through a user-supplied always-on sink.

## 6. build + run matrix (this session)

- g++ 14.2.0 `-std=c++2a -O1 -Wall -Wextra -Wshadow -Wsign-conversion
  -Wfloat-equal -Wformat=2`: **zero warnings, ~3.3 s wall, 45/45 PASS**, exit 0.
- clang 19.1.7, same flags **plus `-Wcast-qual -Wrange-loop-construct`**:
  **zero warnings, ~2.9 s wall, 45/45 PASS**, exit 0; output byte-identical
  to g++.
- g++ `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`: **compiles
  AND runs — 45/45 PASS, zero findings** (no ASan errors, no UBSan runtime
  errors, no leaks). Noteworthy because the strings-family round could not
  even compile that flag pair (a gcc constexpr × UBSan interaction in the
  formatting static-data machinery); this family has none of that — the
  swap-and-pop moves, the ring index math and the ccoro frame re-entry are
  exactly the places ASan would bite, and all three are clean.
- Standalone-include probe: each of the seven headers alone (`#include <it>` +
  empty `main`), `-Wall -Wextra -Wshadow`: **7/7 compile clean** — no missing
  include of the class the bakery round found in `byte_str/base.hpp`.
- Mutation check (harness sensitivity): in a copied tree, inverting the
  swap-and-pop condition in `erase()` (unordered_vector.hpp:178,
  `back_i_r != node_i_r` → `==`) makes **exactly the 10 erase-dependent
  checks fail** (9-14: the census churn + oracle + drain; 33-35: the
  lifetimes erase traces; 43: the end-of-day census count) — 35/45, exit 10.
  Insert-only, interning, ring, ccoro, memories and outputs checks stay
  green, exactly the partition you want. The original tree was verified
  untouched afterwards.

## 7. style-alignment verdict

Comfortable alignment, same voice as the rest of mjz_lib and the sibling
usage files: lowercase-everything prose, `MJZ_CX_FN`/`MJZ_FCONSTANT` macros
taken as-is, `snake_case_t` types, `noexcept` on everything callable (the
whole family is noexcept — even insert/erase, which the std::unordered_map
baseline can't say), `uintlen_t`/`intlen_t` arithmetic, `success_t` returns
on the ccoro handles, the `version_v` NTTP threaded through every template,
the check()/counter harness copied from usage_registers.hpp, and the author's
coinage spellings reproduced exactly where I had to name them
(`defualt_mjz_cout_namespace_stuff`, `brucratic`, `memomve_overlap`,
`childern_node_t`, `litteral`-family — all stand). My usage file carries the
derivations in comments because the lib headers are comment-minimal by
policy; the demo is include-relative only (`../unordered_vector.hpp` etc., no
`graph/`, no `allib_import.hpp`), as the brief required. The one habit I had
to adopt: pre-defining `MJZ_DO_DEBUG_COUT` before ANY lib include — knob
order is a real part of this library's API.

## 8. complexity notes (what a first-timer walks into)

- `unordered_vector_t` keeps FIVE parallel vectors and a digital tree: each
  tree level consumes `shift_index_node = 1 << branching_power_v` = 4 hash
  bits (16-way `childern_node_t` nodes), the hash is murmur64 re-seeded by
  depth (`0xc70f6907 ^ seed`, unordered_vector.hpp:258-260), and the ctor
  reserves 256 tree nodes up front. find/insert are O(hash-bits/4) tree
  walks + amortized O(1) pushes; erase is O(1) data movement plus a
  parent-pruning loop that collapses empty tree nodes (the `while
  (parent_node)` at :195-225 — correct, but the densest code in the file, and
  the part where a bug would hide; the mutation check confirms my checks do
  reach into it). Cache behavior is the win: iteration is a plain vector walk.
- `interning_vector_t` is the same idea with no value vector and no reverse
  map — append-only, so ids are stable first-seen integers by construction.
  The `leveled`/`two_leveled`/`inline` variants trade the node-per-level
  vector for population-bit blocks with free lists (~1200 more lines); the
  demo deliberately stays on the simple one.
- `basic_index_ring_t` is 40 lines of O(1) index arithmetic and zero
  storage — the caller owns the slots (my `std::array<reading_t, 8>`). Cheap,
  copyable, auditable; the cost is that every semantic (full vs empty vs
  refused) is a convention you must pin yourself.
- `ccoro.hpp` is a stackless protocol, not a coroutine engine: frames are
  plain structs (no heap, no stack switch), `execute_stack` is a driver loop
  with per-step handle indirection, and "transfer" is just returning another
  handle from your state machine. You write the state machine; the lib
  contributes the pc/fnp ABI, the predicates, and the bureaucratic loop.
- `memories.hpp` raw layer: the fixed-size `memcpy_fixed_impl_` ladder splits
  any size into power-of-two chunk copies (compile-time recursion,
  `MJZ_CALL_LIB_MEMCPY_ON_CPYBITCAST` falls back to ::memcpy);
  `mjz_binary_search` halves until ≤8 elements then linear-scans the tail —
  a deliberate cache-friendly compromise, same shape as the author's other
  "last 8 linear" loops.
- Whole demo TU: ~3.3 s g++ / ~2.9 s clang — the lightest compile of any
  round in this family (no formatting engine, no constexpr static data).

## 9. final verdict

Yes, I would use this family again — it is the friendliest slice of mjz_lib I
have walked. Every *answer* was right on the first run: 45/45 against paper
derivations and two independent std oracles, on two compilers with zero
warnings, clean under address+undefined sanitizers, and the mutation check
proves the pins bite exactly where they should. The sharp edges are all of
the *convention* kind, not the correctness kind: insert is not upsert, slot
ids are not stable ids (the id story is yours to build), the ring never
rewinds its origin and overloads one sentinel with two meanings, the ccoro
protocol is an unwritten pc/fnp contract with sticky cancellation and a
mandatory pc==0 cleanup state, and the lifetimes tracer changes your type's
move semantics between build modes. All of it is pinnable — this file pins
every one of those edges as a check, which is exactly what a first-time user
needs from a usage demo.
