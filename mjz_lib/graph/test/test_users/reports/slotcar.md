TASK ID: other-round-allocs (1/6) (slotcar, mjz_lib/allocs)

# slotcar — a slot-car club timing system over the `allocs` family

An honest first-person report. My earlier self (this same task, cut off mid-session)
had written a full draft of `/home/z/my-project/String/mjz_lib/test_users/usage_slotcar.hpp`
(derivation header, 7 scenario sections, check harness) but had never gotten it to
compile — the draft still contained raw C++ errors (`alignas` after `inline`,
`arena.raw.raw_buffer_` through a **private** union member, a `const` block passed
to an rvalue-ref API, a discarded ` MJZ_NODISCRAD ` result, and one derivation that
was plain wrong). This continuation session did the honest part: I re-read the
whole `allocs` family myself (so every friction below is mine, not inherited
hearsay), re-derived every pinned answer against the source, fixed the draft,
and ran the full matrix: **g++ and clang++ (zero warnings, both), ASan+UBSan,
45/45 checks PASS.** Three of my own paper derivations and one ASan finding were
wrong and are documented as ORACLE notes 1-4 below; **no lib bug was found this
session** — the two safety fixes the draft's header attributes to the earlier
session are present in the lib, and I verified both by pinned checks.

## the task

A slot-car club timing system: 4 named cars (Aria, Bolt, Comet, Duster), 3 timed
sessions, integer-millisecond lap times. The club's subsystems map onto the
allocator family:

| subsystem | library face |
|---|---|
| lap records (fixed 16-byte per-car records) | `pool_alloc_info_t<V,5>` over a 254-byte buffer (5 size classes {1,2,4,8,16}), upstream `null_alloc` |
| telemetry black box (reset each session) | `stack_alloc_t<V>` bump arena over 64 bytes (`bump_alloc.hpp`, via `generic_alloc_maker.on_stack`), upstream `null_alloc` |
| pit-lane scratch (insert/delete/reuse) | `stack_alloc_ns::areana_t<V,128>`'s `fn_alloca`/`fn_dealloca` LIFO cycle + the `alloca_bytes` ref faces |
| display subsystem (must NEVER allocate) | `null_alloc_t<V>`, incl. the `pmr_adaptor_t` facade (throws) |
| replay buffer | `page_alloc_ns::simple_page_alloc_t` (+ `page_alloc_t` generic face) for 16-byte pages; `bucket_alloc_info_t<V>` for 32-byte frames |
| the block bitmaps themselves | `blk_state_t<V>` first-fit/best-fit/deinit |

Concrete data: `laps[car][session] = {{4120,4090,3945},{3980,3960,3990},{4310,4275,4210},{4050,4060,4015}}`.
Hand-derived: car bests Aria 3945 (S3), Bolt 3960 (S2), Comet 4210 (S3), Duster
4015 (S3); session bests 3980/3960/3945 (Bolt, Bolt, Aria); overall best Aria
3945 S3. An independent min-sweep oracle re-derives these at checks 1-2.

## what was read (the discovery path)

This session, in order:

1. `mjz_lib/graph/test/graph_users/usage_registers.hpp` + `reports/registers.md` —
   the mandated shape/voice reference (guard naming, `check()` helper, section
   structure, "RESULT: name N/N" line, honest-friction report).
2. `mjz_lib/allocs/alllib.hpp` (19 lines) — the umbrella include (plus optional
   `unique_ptr.hpp`/`shared_ptr.hpp` probes).
3. `allocs/alloc_ref.hpp` (1539 lines) — the core: `alloc_info_t` (the strategy
   bitfield: `relaxed/monotonic/alloca` modes, `uses_best_fit`,
   `uses_upstream_forwarding`/`uses_default_upstream_forwarding`, `is_thread_safe`,
   `allocate_exactly_minsize`, `uses_munual_alignment`), `block_info_t`,
   `alloc_vtable_t`, `alloc_base_t` (carries a `fast_alloc_chache_t`),
   `alloc_base_ref_t` (the "ref"; unary `+` takes it; `empty_alloc<V>` is the
   null ref that falls through to `global_allocator_t` = new/delete),
   `std_alloc_ref_t` (std-container face), `global_allocator_class_t<256>` with
   its pmr pools and (off-by-default) page path.
4. `allocs/generic_alloc.hpp` (357 lines) — `generic_alloc_t` wraps any descriptor
   with an `obj_t` face into a vtabled allocator; `generic_alloc_maker<V>.on_stack`;
   the upstream-forwarding rules in `obj_allocate`/`obj_deallocate`;
   `lock_details_ns::lock_gaurd_maker` (byte-mutex vs not-threaded vs not_lock).
5. `allocs/null_alloc.hpp` (57 lines) — allocate → `{}`, deallocate → no-op,
   `is_owner` → `no`, vtable has **no** `ref_call`, **no** `is_equal`,
   **no** `refresh_call`.
6. `allocs/bump_alloc.hpp` (121 lines) — `stack_alloc_t<V,has_lock>`: the ctor
   builds a `fast_alloc_chache_t` over the buffer; `has_lock` reserves the LAST
   byte as the mutex (`capacity = size-1`) and disables both cache modes around
   each `allocate`; `has_lock=false` splits the buffer: first half = LIFO stack
   region, monotonic keeps `[mid,end)`.
7. `allocs/pool_alloc.hpp` (247 lines) — `pool_alloc_info_t<V,N,has_lock>`: N
   power-of-2 size classes, class data laid out low→high, 1 metadata byte per
   class packed from the buffer end, the mutex "gap" byte after the 1-byte
   class data; class choice via `get_best_index_es<N>` (score-ordered);
   `is_owner`/`deallocate` loop over classes with a temp bucket per class.
8. `allocs/blocks_alloc.hpp` (183 lines) — `bucket_alloc_info_t<V,has_lock>`:
   one fixed `blk_size`, `num_blocks = (length-has_lock)*8/(1+blk_size*8)`
   metadata at the buffer end, mutex byte just before it; best-fit bitmap
   allocate, `just_deallocate` maps offset/length back to a block range.
9. `allocs/block_states.hpp` (555 lines) — `blk_state_t`: **bit SET = free**;
   `init` (unqualified `memset` → the lib's `(ptr,len,val)`), `alloc_block_range`
   (min/max, first-fit FAST MODE stops at exactly min vs best-fit smallest
   whole run), `deinit` leak check (release-mode no-op),
   `calculate_block_count_for_each_container<N>`, `calculate_block_count_for_single_blk`,
   `score_of_allocation` + `get_best_index_es`; the branchless
   `ncx_get_first_avalible_block_range` is **dead code** (the `#if 0` at
   block_states.hpp:200-212 always falls back to the `cx_` version).
10. `allocs/page_alloc_base.hpp` (394 lines) — `pages_meta_t` (one `uintlen_t`
    word per 64 blocks, `val_page`), `data_meta_t`, `simple_page_alloc_t`;
    `stack_alloc_ns::stack_allocator_meta_t` (`fn_alloca` rounds to the 16-byte
    grain and bumps `sptr`; `fn_dealloca` rewinds — LIFO only), `areana_t<V,size>`
    (inline-buffer arena, `raw` union is **private**); `fast_alloc_chache_t`
    (`fn_alloca`/`monotonic_allocate`/`is_monotonic`/`is_stack`).
11. `allocs/page_alloc.hpp` (162 lines) — two MORE generic faces:
    `stack_alloc_ns::stack_alloc_t` (alloca-only, refuses threaded) and
    `page_alloc_ns::page_alloc_t` (over `simple_page_alloc_t`, also refuses
    threaded at page_alloc.hpp:134).
12. `allocs/pmr_adaptor.hpp` (244 lines) — `pmr_adaptor_t<V>` (a
    `std::pmr::memory_resource` over any ref; `do_allocate` falls back to
    `std::pmr::null_memory_resource()` → **throws**); `pmr_alloc_t` (the
    reverse direction: an allocator over `std::pmr::polymorphic_allocator`).
13. Context-only: `versions.hpp` (`version_t`, `MJZ_LIB_NEWEST_VERSION_` —
    `V{}` is version 3), `all_macors.hpp` (`MJZ_TEST_MODE_` 0 unless `_DEBUG`,
    so `MJZ_IN_DEBUG_MODE` = 0 → `check_the_alloc_info` off, `deinit` leak
    check off; `MJZ_PMR_GLOBAL_ALLOCATIONS_` false; `MJZ_CATCHES_EXCEPTIONS_`
    true), `memories.hpp` (`mjz::memset(ptr, len, val)` at :458,
    `memory_is_inside` at :109).

## API surface (faces + one-line semantics, as I used them)

| face | one-line semantics |
|---|---|
| `+alloc` (operator+ on any allocator) | take an `alloc_base_ref_t` (add-ref if the vtable has `ref_call`; a raw handle otherwise) |
| `ref.allocate_bytes(n)` / `(n, alloc_info)` | strategy-driven bytes; default = threaded + best-fit + relaxed mode |
| `ref.allocate<T>(count)` / `allocate_exact` / `allocate_obj<T>(threaded, args...)` | typed faces; `allocate_obj` constructs, answers nullptr on failure |
| `ref.deallocate_bytes({ptr,len})` / `deallocate<T>` | free through the same ref; wrong-allocator frees are silently swallowed by the upstream (see friction 4) |
| `ref.is_owner<T>({ptr,len}, info)` | may_bool yes/no/idk; **range check, not liveness** (an allocated-but-never-handed byte still answers yes) |
| `ref.alloca_bytes(n, align)` / `dealloca_bytes(blk, align)` | alloca-mode stack pops; LIFO misuse is CATION-UB |
| `ref.alloca_bytes(stack_meta, n, align)` | serve from the caller's arena first; the ref is only the fallback |
| `ref.refresh_cache(...)` / `release_all(...)` | both false everywhere — `refresh_call` is null in every vtable ("not implemented , cause im lazy") |
| `generic_alloc_maker<V>.on_stack(upstream, desc{buf,len,align,...})` | build any descriptor's allocator in place (upstream ref owns overflow policy) |
| `stack_alloc_t<V>{buf,len,align}` / `<V,false>` | bump arena; `has_lock` costs the last byte; `false` splits stack/monotonic halves |
| `pool_alloc_info_t<V,N>{buf,len,align}` | N power-of-2 classes, score-ordered choice, per-class bitmaps |
| `bucket_alloc_info_t<V>{buf,len,align,blk_size}` | fixed-size frames, one bitmap |
| `simple_page_alloc_t` + `data_meta_t{span,align}` + `pages_meta_t{span}` | 64-block pages of grain `align`, lowest-free-run allocate |
| `areana_t<V,N>::fn_alloca(n)` / `fn_dealloca(span)` | inline LIFO scratch arena, 16-byte grain |
| `null_alloc_t<V>` | the never-allocates allocator: `{}` from every allocate, success from every deallocate |
| `pmr_adaptor_t<V>{ref}` | pmr facade; failure → `null_memory_resource` → throws |
| `std_alloc_ref_t<T,V>{base*,true}` | std::allocator face over any allocator base |
| `blk_state_t<V>` | the raw bitmap: init/alloc_block_range(min,max,best_fit)/dealloc_block_range/deinit |

## hand-derivation table (fact | expected | got | verdict)

Every "expected" was derived on paper from the source BEFORE the run (the draft's
header carries the full derivations; I re-derived each one myself this session).

| # | fact | expected | got | verdict |
|---|---|---|---|---|
| 1 | car bests / session bests / overall best | {3945,3960,4210,4015} / {3980,3960,3945} / Aria 3945 S3 | same (independent min-sweep) | PASS |
| 2 | `calculate_block_count_for_each_container<5>(253)` | base 2024/253=8, remainder 0 → counts {8,8,8,8,8} | placement checks prove it | PASS |
| 3 | pool layout | c4 data [0,128), c3 [128,192), c2 [192,224), c1 [224,240), c0 [240,248), mutex [248], meta c4 [253] … c0 [249] | proven by checks 4/8/9 | PASS |
| 4 | 4 car records (16 B each) | +0, +16, +32, +48 (one block of class 4 each) | +0,+16,+32,+48 | PASS |
| 5 | retired-car free + re-register | same address +16 (bitmap block reused) | +16 | PASS |
| 6 | 4 loaners + 9th record | loaners +64..+112; 9th spills to class 3 as 2 blocks @+128 | +128 | PASS |
| 7 | raw bitmap bytes | [248]=0x00, [249..251]=0xFF, [252]=0xFC, [253]=0x00 | exactly that | PASS |
| 8 | `std::pmr::vector` 16 B from the pool | +144 (class 3 blocks 2,3) | +144 | PASS |
| 9 | `std::vector` 8 B via `std_alloc_ref_t` | +160 (class 3 block 4; **my first guess was +128 — ORACLE #2**) | +160 | PASS after fixing my derivation |
| 10 | 16-byte ask after both vectors die | +144 again (freed blocks reused) | +144 | PASS |
| 11 | bump session 1 plan | 10@+0; 3 B align-8 @+16 (distance 6); 6 B align-16 @+32 (distance 13); 20 B @+38; 58/63 used | same (printf trace + check) | PASS |
| 12 | 4th sample 6 B > 5 left, null_alloc upstream | refused `{nullptr,0}` (dropped, no heap escape) | refused | PASS |
| 13 | bump session 3 plan | 10@+0, 24 B align-16 @+16 (delta 30), 23@+40 → exactly 63 used, next byte refused | same | PASS |
| 14 | session reset | no `refresh_call` → false; reset = reconstruct → first write re-lands @+0 | same | PASS |
| 15 | `has_lock=false` arena | relaxed non-threaded ask bumps monotonic @+64; alloca ask pops stack @+0; re-ask reuses +0; length rounds 8→16 | same | PASS |
| 16 | arena ownership after the `is_stack` fix | own block yes; a stack-local foreign probe no (the old `stack_ptr - stack_left` length claimed nearly everything) | yes / no | PASS |
| 17 | escape trap: over-capacity ask with DEFAULT empty upstream | global-new block outside the arena, `is_owner` = idk, dealloc routes to global delete | same (0x5040… heap ptr) | PASS |
| 18 | pit-lane grain | 96@+0; 1→16 B@+96; 20(→32) refused with 16 left; 1→16 B@+112 (sptr==send); pop@+96 + re-ask → same +96 | same | PASS |
| 19 | `empty_alloc<V>.alloca_bytes(arena, 8, 16)` | `{+112, 16}` — the arena serves even from a NULL ref | same | PASS |
| 20 | NON-top pop through a bump ref (null_alloc upstream) | silent no-op, sptr unchanged, success answered | same | PASS |
| 21 | null_alloc faces | all allocate* → null; foreign deallocate → success; `+na==+na`; two distinct objects NOT equal | same | PASS |
| 22 | pmr facade over null | throws `std::bad_alloc` | same | PASS |
| 23 | `pages_meta_t::release()` | zeroes the dirty word (mjz::memset `(ptr,len,val)` — **I first read it as a transposed std::memset no-op: ORACLE #1, NOT a bug**) | word becomes 0 | PASS |
| 24 | page placement | 80 B = 5 blocks @+0 then @+80; free first → next @+0; align 32 → empty; 65 blocks → empty; exactly 64 → empty (was `1<<64` UB before the guard) | same | PASS |
| 25 | generic page face | threaded ask refused `{nullptr,0}` (page_alloc.hpp:134); non-threaded @+160 (blocks 10-14) | same | PASS |
| 26 | bucket 256 B / blk 32 | 255*8/257 = 7 frames @+0..+192; 8th refused; free #3 → reuse +96; `{+64,32}` owned, `{+240,32}` not | same | PASS |
| 27 | wrong-allocator deallocate | bucket `is_owner` no → null_alloc upstream swallows the free → SUCCESS, block LEAKED in the pool (**my draft also claimed the moved-from `blk` gets nulled — ORACLE #3: `alloc_ref.hpp:1033` clears it only in debug**) | same; +160 pinned first | PASS after fixing my derivation |
| 28 | bitmap basics | init → 0xFF; exact 3 → {0,3}, byte 0xF8; dealloc → 0xFF | same | PASS |
| 29 | first-fit vs best-fit, runs [0..6],[8..10], min2/max4 | first-fit {0,2} (FAST MODE stops at min) vs best-fit {8,3} | same | PASS |
| 30 | `deinit()` with a held block | true (release-mode no-op, `block_states.hpp:284`) | true | PASS |
| 31 | ASan over the whole walk | clean | 1st run: stack-use-after-scope (my own dangling `+ref`, ORACLE #4); after fix: clean | PASS after fixing my demo |

## frictions + bugs (file:line)

**Lib safety fixes — present in the lib, applied by this task's earlier (cut-off)
session per the usage header; both re-verified by me via pinned checks:**

1. `page_alloc_base.hpp:386` — `fast_alloc_chache_t::is_stack` used
   `stack_ptr - stack_left` (a pointer-minus-count) as the region **LENGTH**:
   unsigned wraparound → `is_stack` claimed ownership of nearly every address
   above the arena. A wrong "yes" from `is_owner_of_bytes_cache_`
   (alloc_ref.hpp:714-723) can let `deallocate_bytes_cache_` rewind `sptr` for a
   foreign block — memory-unsafe. Fixed to `uintlen_t(stack_ptr - stack_begin)`
   (mirrors `is_monotonic` at :375). Pinned by check 21.
2. `page_alloc_base.hpp:58-61` — `pages_meta_t::allocate` shifted
   `1 << blk_count` with `blk_count == val_page == 64` → UB shift (an
   exactly-64-block ask over a 64-block word). Fixed with the
   `if (val_page <= blk_count) return {};` guard. Pinned by check 36.

**No further lib changes were needed or made this session.**

**Frictions (all honest first-time-user experience, none fixed — the author's
names and comment-minimal style stand):**

1. **The default-upstream escape hatch** (alloc_ref.hpp:102-103
   `uses_default_upstream_forwarding` defaults 1; generic_alloc.hpp:140-142).
   A *bounded* arena built with the default `empty_alloc<V>` upstream silently
   forwards an over-capacity ask to **global new** — my telemetry black box
   quietly escaped its 32-byte arena to the heap. If you want a hard bounded
   allocator you must know to pass `+null_alloc` upstream. Pinned (check 22).
2. **Refs grant no lifetime for non-refcounted allocators.** `null_alloc`'s
   vtable has no `ref_call` (null_alloc.hpp:32); a ref is then a raw handle,
   and a ref that outlives its allocator dangles — its own destructor reads
   the dead object's vtable (`destroy_obj` → `get_vtbl`, alloc_ref.hpp:700).
   ASan caught my first draft doing exactly this (`+other` returned from a
   lambda). Design hazard, documented in the demo, not fixed.
3. **Two `memset` worlds.** The lib's `mjz::memset(ptr, len, val)`
   (memories.hpp:458) has the middle argument be the length; `std::memset` is
   `(ptr, val, len)`. `pages_meta_t::release()` (page_alloc_base.hpp:48) and
   `blk_state_t::init()` (block_states.hpp:272) call the unqualified lib
   version, which on paper reads *exactly* like a transposed-args std::memset
   bug. It is not a bug — but it is the single biggest paper-trap in the family
   (ORACLE #1).
4. **Wrong-allocator deallocate silently succeeds and leaks.**
   `generic_alloc_t::obj_deallocate` (generic_alloc.hpp:146-160) forwards a
   not-owned block to the upstream; with a `null_alloc` upstream the free is
   swallowed and `true` returned — the author's own assert
   "why is the wrong allocator being used! UB!!" (generic_alloc.hpp:157-158)
   is unreachable whenever an upstream exists. Pinned (check 42).
5. **`dealloca_bytes` of a NON-top stack block behaves wildly differently per
   upstream** (alloc_ref.hpp:1394-1404): null_alloc upstream → silent no-op;
   DEFAULT empty upstream → `global_dealloc` on the arena's own memory
   (catastrophic silent UB). The "CATION !!!" comments (alloc_ref.hpp:1313+
   and page_alloc_base.hpp:159+) warn "WILL LEAD TO UB IF THE STACK IS
   MISUSED" but nothing at the call site distinguishes the two. Pinned (check
   28) plus a printed warning for the un-executed half.
6. **Debug/release asymmetry in `deallocate_bytes`** (alloc_ref.hpp:1029-1039):
   the moved-from `block_info` is nulled only when
   `check_the_alloc_info`/`MJZ_IN_DEBUG_MODE` is on (:1033). A release-mode
   user cannot rely on "the block was consumed" — it wasn't. ORACLE #3.
7. **No reset face anywhere.** Every vtable's `refresh_call` is null
   (generic_alloc.hpp:212-219 — "not implemented , cause im lazy"); a session
   reset means reconstructing the allocator object over the same buffer. Check 17.
8. **Name traps.** TWO different `stack_alloc_t` types: bump_alloc.hpp:28 is a
   monotonic bump arena, page_alloc.hpp:29 is an alloca-stack generic face —
   same name, different subsystems. Plus the coinages: `areana_t` (arena),
   `blocks_alloc.hpp` vs `block_states.hpp`, `cow_threashold_v`,
   `uses_munual_alignment` (manual), `max_mum_blocks`, `Const_inequals`,
   `mjz_memset_lambda_createor`, `stroage`. All stand (rule: typos are
   coinages) but a first-timer must grep twice.
9. **The hidden `has_lock` byte.** Every `has_lock` allocator silently eats one
   byte of the caller's buffer for its mutex — the bump arena's capacity is
   size-1 (last byte), the pool's "gap" byte lands between the 1-byte-class
   data and the metadata, the bucket's mutex sits just before its metadata.
   Capacity math is invisible until you derive the layout (checks 9/13).
10. **`areana_t::raw` is private** (page_alloc_base.hpp:252) — there is no
    public "buffer base" accessor; the only way to relate handed-out spans to
    the arena is to capture the public `sptr` before the first `fn_alloca`
    (what my demo does now).

## style-alignment verdict

The demo follows the author's style faithfully, and the allocs family is a
textbook specimen of it:

- **`version_t` knobs everywhere**: every type is `template <version_t
  version_v, ...>`; `version_t{}` (v3) selects the newest API.
- **`// configurable` constants** (alloc_ref.hpp:33-72): `cow_threashold_v`,
  `uses_pmr_sync_v`, `page_alloc_page_count_v`, `check_the_alloc_info`,
  `force_deafult_alloc_v`, `thread_local_stack_size_v` — all overridable
  compile-time knobs, exactly the pattern the brief describes.
- **constexpr everything**: `MJZ_CX_FN` on the whole family — the allocators
  are consteval-capable (the `MJZ_IF_CONSTEVAL` branches in the code paths are
  real, not decorative).
- **comment-minimal**: license blocks plus terse inline comments; the only
  verbose comments are the ALL-CAPS "CATION !!!" warnings where misuse is UB —
  which is honest: the family's sharp edges ARE its comment budget.
- **callback faces**: the family is strategy-bits driven rather than callback
  driven — `alloc_info_t` is a bitfield "strategy" threaded through every
  call; the `vtable` function-pointer style keeps the faces uniform.
- **coinages stand** (see friction 8); I reproduced every one I needed
  (`areana_t`, `uses_munual_alignment`, `cow_threashold_v`, `max_mum_blocks`).

My usage file mirrors the registers reference: guard
`MJZ_USERS_USAGE_SLOT_CAR_FILE_`, namespace `slotcar_demo`, the identical
`check()` helper and counters, true-relative single include
(`../allocs/alllib.hpp` — no `-I` deps, no graph/, no allib_import.hpp),
`inline int run_slotcar() noexcept` returning the failure count, the
`RESULT: slotcar N/N checks passed, M failed` line, and no knobs (defaults
only — `MJZ_TEST_MODE_` stays 0).

## complexity notes

- `get_best_index_es<N>` (block_states.hpp:406-422) is an **O(N²) selection
  sort per pool allocate** — fine for N ≤ 61 (the static_assert cap), but it
  runs on every ask.
- Pool allocate is O(N) bucket attempts (worst case), each a bitmap scan over
  `num_blocks/8` bytes; each `is_owner`/`deallocate` ALSO rebuilds a temp
  `bucket_t` per class (pool_alloc.hpp:202-228) — state copies per query.
- The bitmap "cache" (`allocation_cache_t`, block_states.hpp:49-102) uses
  `cache_t = 1 char` — the line machinery degenerates to a per-byte refresh;
  the genuinely branchless `ncx_get_first_avalible_block_range`
  (block_states.hpp:482-552) is **dead code** — `get_first_avalible_block_range`'s
  `#if 0` (:200-212) always takes the `cx_` version.
- First-fit FAST MODE stops at exactly `min` blocks ("MORE FRAGMENTATION!!" —
  the author's own note at block_states.hpp:165-167) while best-fit returns
  the smallest whole free run clamped to max — the default strategy is
  `uses_best_fit = 1`.
- Page allocate is first-fit over words × `val_page` bits with early exit;
  the pool's class layout (`calculate_block_count_for_each_container`) is a
  greedy + bit-distribution solve — hand-derivable (I derived {8,8,8,8,8} for
  253 bytes) but nothing documents it.
- Bump/monotonic allocate is O(1) and charges alignment padding to the
  allocation (distance + size consumed).

## build + run matrix (final state)

- Driver TU: `#include ".../usage_slotcar.hpp"` + `int main(){return
  run_slotcar();}`.
- `g++ -std=c++2a -O1 -Wall -Wextra -Wshadow -Wsign-conversion -Wfloat-equal
  -Wformat=2`: **zero warnings, zero errors.**
- `clang++ (19) -std=c++2a -O1 -Wall -Wextra -Wshadow -Wsign-conversion
  -Wfloat-equal -Wformat=2 -Wcast-qual -Wrange-loop-construct`: **zero
  warnings, zero errors**; identical results (only the heap pointer in the
  escape-trap print differs, as expected).
- `g++ -fsanitize=address,undefined -O1 -g`: **clean — no ASan/UBSan reports,
  no leaks, exit 0.** (The first ASan run DID bite: stack-use-after-scope at
  alloc_ref.hpp:700 from my own dangling `+ref` to a lambda-local
  `null_alloc` — ORACLE #4, fixed by keeping the object alive next to its
  ref. This is precisely the class of hazard the report's friction 2
  describes.)
- **45/45 checks PASS, 0 FAIL, exit code 0** on all three configurations.

## final verdict

Yes, I would use this family again — for exactly the jobs the demo pins:
fixed-record pools (`pool_alloc`), session-reset bump arenas with a hard
`null_alloc` ceiling, LIFO scratch lanes (`areana_t`), never-allocate display
allocators (`null_alloc` + throwing pmr facade), and simple page/bucket replay
buffers. Every allocation *answer* was correct against my hand derivations and
my accounting oracle: 45/45, including exact addresses, raw bitmap bytes,
score orders, first-fit/best-fit splits, and refusal boundaries. The
reservation is the same as the family's own CATION comments: the sharp edges
are in what it does **not** tell you — a bounded arena silently escapes to
global new unless you know to pass `+null_alloc` upstream, a wrong-allocator
free silently leaks, a non-top stack pop can silently global-delete arena
memory, refs add no lifetime for non-refcounted allocators, and there is no
reset face at all. For a club timing box this is all fine — the escape hatch
is even useful once you know it exists. Before shipping anything
safety-critical I would pin the upstream of every single `generic_alloc`
construction and treat every deallocate answer as "maybe".
