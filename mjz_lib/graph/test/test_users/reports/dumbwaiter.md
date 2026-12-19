TASK ID: other-round-threads (2/6)

# dumbwaiter — a heritage hotel's four-floor food-lift controller over `threads/`

An honest first-time-user report. My earlier session of this same task (cut off
mid-run) wrote the usage file `mjz_lib/test_users/usage_dumbwaiter.hpp` — 880
lines, 43 checks, 13 static_asserts, every expected answer hand-derived on
paper before the first library call (the derivations live in its header comment
and the check names; its two paper slips are marked `PAPER-SLIP` inline). This
session did the honest part: I re-read the whole family myself (so every
friction below is mine, not inherited hearsay), re-derived every expected
answer independently on paper, probed the sharp edges the demo deliberately does
NOT instantiate, rebuilt on both compilers, ran everything 3x, and ran ThreadSanitizer.
**43/43 checks PASS on both g++ 14.2 and clang 19.1.7 with zero warnings; TSAN
clean; exactly one lib fix was needed (and had already been applied by the
earlier session) — `lock_guard.hpp`'s value-instantiating noexcept-spec, see §4
#1. No pinned expectation turned out wrong.**

## 1. what I read (fully)

- `mjz_lib/threads/alllib.hpp` (24) — the aggregator: the 7 real headers,
  plus `__has_include` guards for `recursive_mutex.hpp`, `jthread.hpp`,
  `counting_semaphore.hpp`, `worker.hpp` (alllib.hpp:10-24).
  **None of the four optional files exists in `mjz_lib/threads/`** — the
  directory holds exactly the 8 real headers (1297 lines total). The guards
  fold them away SILENTLY, so "the threads family" on this box is 7 headers;
  `base.hpp:27-41` even defines the `mjz_jthread_can_create_c_` concept — a
  dead socket waiting for the optional `jthread.hpp`. A first-timer greps for
  `jthread` and finds a concept with no jthread.
- `threads/base.hpp` (43) — the jthread concept, and
  `defult_timeout = uint64_t(uint8_t(-1))` = 255 (base.hpp:42; the name stands,
  it is the author's coinage).
- `threads/cx_atomic_ref.hpp` (262) — "the illusion of atomic_ref in compile
  time" (its own comment, :27). A `T&` plus sequential ops; `wait` asserts
  "i'm waiting forever at compile time! :(" (:63-66); `compare_exchange_strong`
  ASSERTS success instead of returning failure (:96-106); `is_always_lock_free`
  and `is_lock_free()` unconditionally true (:44-48) — a lie outside
  constant evaluation, by design.
- `threads/atomic_ref.hpp` (357) — `atomic_ref_t<T>`: a union
  `{ std::atomic_ref<T>* a_ref; cx_atomic_ref_t<T> cx_ref; }` (:33-68) with
  `MJZ_IF_CONSTEVAL` dispatch in ctor/dtor and a `perform()` lambda hop for
  every operation. Full C++20 `std::atomic_ref` face list, plus
  `try_wait`/`try_notify_one`/`try_notify_all` (:110-138), plus volatile
  arithmetic overloads (:246-354), mutating faces removed on `const T` via
  `requires(mutable_v)`.
- `threads/bit_mutex.hpp` (197) — `bit_mutex_t`: a 1-byte shell
  (`alignas(flag_t) char buffer[sizeof(flag_t)]`, :37) over `atomic_bool` or
  `atomic_flag`; `try_lock(need_to_wait, timeout_count)` = one pre-check
  attempt + `timeout_count` bounded spins + an optional wait-forever loop
  (:100-120); `lock()` panics if the un-fail-able fails (:175-179).
- `threads/big_mutext.hpp` (109) — `big_mutex_t`: a union of `char
  r_mutex_[sizeof(std::mutex)]` and `bit_mutex_t` (:34-47) — a real
  `std::mutex` at runtime, the 1-byte bit-mutex at consteval; `lock()` via
  `std::unique_lock{}.release()` (:92-99), `unlock()` via `adopt_lock`
  (:100-107); NOT noexcept (it wraps `std::mutex::lock`).
- `threads/lock_guard.hpp` (73) — `lock_guard_t<M>`: movable, empty-able RAII;
  try-form `(m, need_to_wait, timeout_count=255)` becomes an EMPTY guard on
  failure (:46-52); lock-form `(m)` blocking (:58-63, the fixed noexcept-spec);
  `MJZ_NODISCRAD_FOR` on the class (:28-29).
- `threads/mutex_ref.hpp` (232) — `mutex_ref_t<T: integral>` privately derived
  from `atomic_ref_t<T>` (:27): **the referenced plain integer IS the mutex
  state** (lock writes 1, unlock writes 0, :33-43). Then the rwlock trio:
  `multiread_singlewrite_mutex_ref_t` (:134-187, readers in the low bits,
  writer in the top bit), the honest RAII `ncx_...` (:189-203), and the
  ASYMMETRIC RAII `multiread_singlewrite_lock_ref_t` (:205-231).
- Read-only context: `versions.hpp` (247 — untouched), `all_macors.hpp`
  (1395 — `MJZ_SLEEP_WITH_WAIT_` default `0ull` at :57-59; `typedef bool
  success_t` at :811; the `MJZ_IF_CONSTEVAL` machinery at :305-334), plus
  `optional_ref.hpp`/`asserts.hpp` (the include chain every thread header
  rides on) and `import_std_.hpp` (the stdc++.h-style prelude that provides
  `<atomic>`/`<thread>`/`<mutex>`/`<cstdio>` transitively — the usage file's
  single `#include "../threads/alllib.hpp"` is self-sufficient).
- Shape references: `graph/test/graph_users/usage_registers.hpp` +
  `reports/registers.md` (the voice), and the sibling
  `test_users/reports/patchbay.md` (the round family).

## 2. the API surface (faces + one-line semantics)

| face | one-line semantics |
|---|---|
| `atomic_ref_t<T>` (trivially-copyable T) | `std::atomic_ref<T>`'s whole face, constexpr: consteval → `cx_atomic_ref_t` illusion, runtime → real `std::atomic_ref`; copy ctor aliases, assignment deleted; `operator=(T)` returns T; `difference_type = T`; + `try_wait`/`try_notify_*`, + volatile arithmetic, − mutating faces on `const T` |
| `cx_atomic_ref_t<T>` | the consteval illusion, usable standalone at runtime (but then sequential, while still claiming lock-free) |
| `bit_mutex_t<>` | a 1-byte mutex (same footprint as a raw `atomic_bool`); `try_lock(bool need_to_wait, uint64_t timeout_count)`, `try_lock()`, `try_lock(n)`, `lock()`, `unlock()`, `operator bool` (= is locked); consteval state lives in `buffer[0]` |
| `big_mutex_t<>` | a `std::mutex` (40 bytes, lockable/blocking, NOT noexcept) that becomes a `bit_mutex_t` at consteval; `lock()` is a blocking wait |
| `lock_guard_t<M>` | movable RAII door-hold: empty state (try-form failure never unlocks in the dtor), move ctor/assign transfer + release the old, `operator bool` = owns; works over anything with `lock`/`unlock` (+ the family's 2-arg `try_lock` for the try-form) |
| `mutex_ref_t<T: integral>` | a mutex living IN a plain integer you own: 0 = free, 1 = held; lock/unlock write the state; `operator bool` reads it |
| `multiread_singlewrite_mutex_ref_t<T: unsigned>` | rwlock over one plain unsigned: readers count in `const_rc_mask` (`T(-1)>>1`), the writer holds `mut_bit_mask` (the top bit); `try_lock(is_mut)`, `lock/lock_mut/lock_const`, `unlock(is_mut)` |
| `ncx_multiread_singlewrite_lock_ref_t<T>` | honest RAII: ctor locks, dtor unlocks |
| `multiread_singlewrite_lock_ref_t<T>` | asymmetric RAII: ctor does NOT lock, dtor ALWAYS unlocks (trap, §4 #5); also a `char*` consteval-storage variant |
| `defult_timeout` | 255 — the family-wide default spin budget |
| `success_t` | `bool`, re-spelled (all_macors.hpp:811) |
| `mjz_jthread_can_create_c_` | a concept for the not-shipped `jthread.hpp` (dead socket) |

## 3. the hand-derivation table (fact | expected | got | verdict)

All expected values were on paper before the first run; "got" is from the
clean build of both compilers (identical answers; the demo pins them at
runtime, 43 checks + 13 static_asserts).

| fact | expected (paper) | got | verdict |
|---|---|---|---|
| `sizeof(bit_mutex_t<>)` | 1 (`atomic_bool` is 1 byte and lock-free on x86-64 → `flag_t` = `atomic_bool`) | 1 | PASS |
| `sizeof(big_mutex_t<>)` | `sizeof(std::mutex)` = 40 | 40 | PASS |
| `sizeof(atomic_ref_t<int>)` | `sizeof(std::atomic_ref<int>)` = 8 (a pointer-sized union) | 8 | PASS |
| `required_alignment<int>` (both lib and std) | 4 | 4 | PASS |
| `defult_timeout`, mirrored in `mutex_ref_t` | 255 / 255 | 255 / 255 | PASS |
| indicator story: 18-step table (fetch_add 3 from 5, exchange 10, CAS strong e=10→20, CAS weak e2=99 fails→20, r++, ++r, +=10, −=2, fetch_sub 5, store 0, then a second ref: fetch_or/xor/and) | 230, identically from consteval (cx path), runtime, `std::atomic_ref`, and my sequential plain-int oracle | 230 ×4 | PASS (2 paper slips found while reconciling, both mine: `++r` returns the NEW value 22; guard story sums 1+10+10000=10011, not 11011) |
| `operator=` returns / `operator int()` | 42 / 42 | 42 / 42 | PASS |
| shaft story: `try_lock()` free→1, held→+0 (256 bounded attempts), `try_lock(0)` held→+0, free→100000 (exactly one attempt), `lock()`+bool→1000000 | 1100011, consteval == runtime | 1100011 = 1100011 | PASS |
| maintenance story: `try_lock()` 1, held +0, free 100, `lock()` then `try_lock()` +0 | 101, consteval == runtime | 101 = 101 | PASS |
| handoff story: `try_lock()` 1, bool 10, held +0, `try_lock(1)` 1000, `lock()`+bool 10000 | 11011, consteval == runtime | 11011 = 11011 | PASS |
| guard story: try-guard owns 1, shaft locked 10, empty try-guard +0, scope-end unlock +0, lock-guard 10000, scope-end +0 | 10011 | 10011 | PASS |
| empty try-guard never unlocks in its dtor | shaft still locked after the empty guard dies | held | PASS |
| guard move: ctor owns, move transfers (source empty), move-assign releases old first | all three | all three | PASS |
| `bit_mutex_t::lock()` noexcept vs `big_mutex_t::lock()` NOT | true / false | true / false | PASS |
| rwlock masks over `unsigned` | 0x7fffffff / 0x80000000 | same | PASS |
| 2 readers stack (state 1 then 2); writer refused; reader unlock 2→1 (no notify) then 1→0 (notify) | 1, 2, false, 1→0 | same | PASS |
| writer: `try_lock(true)` = 0x80000000, reader refused, `unlock(true)` = 0; `lock_const`/`lock_mut` uncontended | 0x80000000 / false / 0 / 1 / 0x80000000 | same | PASS |
| asymmetric RAII `multiread_singlewrite_lock_ref_t{board,false}` | alive: board still 0; dtor: underflow 0xFFFFFFFF | 0 / 0xFFFFFFFF | PASS (trap pinned) |
| `ncx_` variant | ctor locks (reader 1, writer 0x80000000), dtor unlocks to 0 | same | PASS |
| `mutex_ref_t` storage trap | `lock()` writes 1 into the variable, `unlock()` writes 0 | same | PASS |
| zero-timeout divergence: `mutex_ref` `try_lock(0)` never attempts (variable untouched) vs `bit_mutex` `try_lock(0)` attempts once | false + 0 / true | same | PASS |
| `try_wait(4)` over value 5 | returns immediately (the wait-until-DIFFERENT fast path), value unchanged | same | PASS |
| `cx_atomic_ref_t` at runtime | sequential (1→5), `is_lock_free()` still true (the illusion) | same | PASS |
| const view `atomic_ref_t<const int>` | load/operator-int work; store/fetch_add statically gone; `std::atomic_ref<const int>` STILL lists store | same on BOTH compilers | PASS |
| 3 threads × 1000 relaxed `fetch_add` over a plain int | 3000, == `std::atomic<int>` oracle | 3000 / 3000 | PASS |
| 2 porters × 4000 `try_lock(0)` on the shaft | moves + misses == 8000, car moved exactly `moves` times, ends unlocked | same | PASS |
| 200-tray kitchen→pantry ping-pong (mutex_ref guards the tray, atomic_ref+wait/notify is the handshake) | sum 1..200 == 20100, 0 mismatches, state var 0, 0 watchdog trips | same | PASS |
| 2 engineers × 300 `try_lock()` over the big lock, RMW across a yield inside | succ_a+succ_b == protected_count (no lost update), ends unlocked | same | PASS |

## 4. frictions + bugs (file:line each)

**Lib fix applied (the one allowed class — compile-breaking):**

1. **`lock_guard.hpp:58-60` (fix)** — the shipped lock-form ctor had
   `noexcept(noexcept(my_mutex_t{}.lock()))`, which value-instantiates the
   mutex type inside the noexcept-spec; `mutex_ref_t` has no default
   constructor, so `lock_guard_t<mutex_ref_t<unsigned>> g{hand};` — the
   lock-form door hold over the handoff mutex, check 30 of the demo — was a
   HARD compile error. Fix (applied by the earlier session, verified by me):
   `noexcept(noexcept(std::declval<my_mutex_t &>().lock()))` keeps the exact
   "noexcept iff `lock()` is noexcept" meaning with no constructibility
   requirement. Minimal, documented in-file (:53-57), style-faithful (the
   declval spell is used throughout the family). Inert for every default-
   constructible mutex.

**Lib defects / semantic traps found (documented; the demo pins most of them):**

2. **`lock_guard.hpp:46-52` — the try-form is unconstrained.**
   `std::is_constructible_v<lock_guard_t<std::mutex>, std::mutex &, bool>` is
   TRUE (verified), but instantiating the body is a hard error at
   `lock_guard.hpp:49` — `std::mutex` has no two-arg `try_lock`. I confirmed
   with a standalone probe: g++ reports `no matching function for call to
   'std::mutex::try_lock(const bool&, uint64_t&)'` pointing INSIDE the lib.
   The family ships no concept for its own try-face, so the demo builds one
   (`mjz_try_face_c_`, static_asserted for/against all four mutex types) and
   never instantiates the poisoned combination.
3. **Three loop shapes behind ONE signature `try_lock(bool, uint64_t)`.**
   - `bit_mutex.hpp:100-120`: one pre-check attempt + a do-while →
     `timeout_count`+1 attempts (so `try_lock(0)` = exactly one attempt);
   - `big_mutext.hpp:71-82`: do-while → `timeout_count`+1 attempts, always
     ≥1, then the blocking `m.lock()` if `need_to_wait`;
   - `mutex_ref.hpp:49-55`: a while-loop → at most `timeout_count` attempts,
     so `try_lock(0)` NEVER attempts and returns false on a FREE mutex.
   The demo pins the two extremes (check 29: `mutex_ref` free+0 = false and
   untouched vs `bit_mutex` free+0 = true). The no-arg `try_lock()` also
   differs: `big_mutex` delegates straight to one `std::mutex::try_lock`
   (`big_mutext.hpp:86-91`), `bit_mutex` spins 256 times, `mutex_ref` 255.
4. **`bit_mutex.hpp:106-107` vs the other two: `try_lock(true, 0)` answers
   differently across the family.** In `bit_mutex`, `if (!timeout_count)
   return false;` fires BEFORE the `need_to_wait` loop, so (wait, zero
   attempts) on a HELD mutex returns false immediately; `big_mutex` and
   `mutex_ref` honor `need_to_wait` and block until free. Verified with a
   standalone probe (unlocker thread): `bit → false (immediate)`,
   `big → TRUE (blocked)`, `mref → TRUE (blocked)`. Not pinned in the demo
   (found after the runs, while re-reading for this report); documented here.
5. **`mutex_ref.hpp:205-231` — the asymmetric RAII.**
   `multiread_singlewrite_lock_ref_t{board, false}` does NOT lock in its ctor
   (only :207-208 binds the ref) but its dtor ALWAYS unlocks (:218-224) —
   on a never-locked reader count that is an unconditional underflow to
   0xFFFFFFFF. Pinned by checks 34-35; the honest RAII is the `ncx_` variant
   (:189-203), which locks in the ctor. The `char*` ctor variant
   (:210-217) does lock in its ctor — the same struct, two different ctor
   disciplines, plus a consteval `cpy_bitcast` writeback dance in the dtor.
6. **`atomic_ref.hpp:110-138` — `try_wait`/`try_notify_*` are not "try" in the
   default config.** With `MJZ_SLEEP_WITH_WAIT_ == 0` (all_macors.hpp:57-59),
   `try_wait` IS `wait` (the full blocking wait) and `try_notify_*` ARE
   `notify_*`. The names describe the OTHER knob setting: set the knob to a
   nonzero ns count and they degrade to a sleep-poll and no-ops. A first-timer
   reading "try_" expects a non-blocking peek; the demo pins the direction
   that is safe (value already ≠ expected returns immediately) and never
   calls the blocking direction single-threaded.
7. **`mutex_ref.hpp:33-43` — the referenced variable IS the mutex state.**
   Lock writes 1, unlock writes 0. Any payload kept in the same integer is
   silently clobbered by the lock protocol (the demo's domain exists to keep
   the tray payload in a SEPARATE variable; check 28 pins the clobbering).
8. **`cx_atomic_ref.hpp:44-48, :60-67, :96-106` — the illusion is load-bearing
   but sharp.** `is_lock_free()` always answers true (it is not atomic at
   runtime if you use the cx type directly); `wait` with `Expected == ref`
   is an assert ("i'm waiting forever at compile time"), not a block;
   `compare_exchange_strong` ASSERTS success rather than returning failure
   (its message asks whether you should use `_weak`). All fine inside
   consteval where the author intends it; all traps if used at runtime.
   Pinned (checks 7, 11).
9. **`atomic_ref.hpp` — the volatile overload set is asymmetric**: the
   arithmetic/compound-assignment faces have `const volatile` overloads
   (:246-354) but `load`/`store`/`wait`/`notify` have none. Pinned as a note
   by check 10 (which exercises the volatile `fetch_add`).
10. **`alllib.hpp:10-24` — the optional sockets are empty.**
    `recursive_mutex.hpp`, `jthread.hpp`, `counting_semaphore.hpp`,
    `worker.hpp` do not exist in `mjz_lib/threads/`; the `__has_include`
    guards fold them away silently, and `base.hpp:27-41`'s
    `mjz_jthread_can_create_c_` concept is dead code waiting for
    `jthread.hpp`. No error, no warning — you just don't have a recursive
    mutex on this box.
11. **`lock_guard.hpp:28-29`** — `MJZ_NODISCRAD_FOR` warns when you forget to
    name a guard; the escape hatch it teaches is `std::ignore =`. Good
    friction (it caught me once in the earlier session's draft), listed here
    because the message text names the fix.

## 5. the std::atomic_ref story (the question a first-timer actually asks)

**What is `atomic_ref_t` vs `std::atomic_ref`?** Same size (8), same
`required_alignment` (4), same `is_always_lock_free`, same `difference_type`,
same face list (store/load/exchange/CAS weak+strong/fetch_add-sub-and-or-xor/
++--/+=/…, `operator T`, `operator=(T)` returning T, `wait`/`notify_one`/
`notify_all`), copy ctor allowed (aliases the object), assignment deleted.
Four real deltas: (a) it is **constexpr-first** — every member is
`MJZ_CX_FN` and consteval works (std's atomic_ref is not constexpr until
C++26's P3309, and `wait`/`notify` even later); (b) it ADDS
`try_wait`/`try_notify_one`/`try_notify_all` (the portable-degradation faces,
§4 #6); (c) it ADDS volatile arithmetic overloads (std has none); (d) on
`atomic_ref_t<const int>` the mutating faces are statically REMOVED
(`requires(mutable_v)`), while `std::atomic_ref<const int>` — accepted by
both compilers on this box — still lists `store` (calling it would write
through a const view; the lib's removal is simply better).

**What is the cx_ variant?** `cx_atomic_ref_t<T>` is "the illusion of
atomic_ref in compile time" (cx_atomic_ref.hpp:27): a `T&` plus sequential
ops with consteval-shaped asserts. `atomic_ref_t` privately holds a union of
`std::atomic_ref<T>*` and `cx_atomic_ref_t<T>` (atomic_ref.hpp:33-68) and
dispatches EVERY operation through a `perform()` lambda with
`MJZ_IF_CONSTEVAL`: consteval → the illusion, runtime → the real
`std::atomic_ref`. One type, two worlds. The demo pins the equivalence by
evaluating the same 18-step story function all four ways (consteval cx,
runtime, `std::atomic_ref`, plain sequential oracle) — all answer 230. The cx
type is also usable standalone at runtime, where it is sequential while
`is_lock_free()` claims true — pinned as the "illusion" trap (check 11).

**The libc++ shim story.** There is no libc++ on this box (no
`/usr/include/c++/v1`; `-stdlib=libc++` finds nothing — verified), so I
reconstructed the story from the code plus the author's own build line:
`tests/what_i_use_on_wsl.txt:8` builds this library with clang-19
`-stdlib=libc++ -fexperimental-library`. The family's portability answer to
"the stdlib's atomics may not do what you need" is a two-layer shim:
(1) consteval can't touch ANY std atomic (no constexpr atomics in C++20, on
any stdlib) → the cx union-dispatch layer; (2) platforms whose atomics lack
`wait`/`notify` (futex-less or non-hosted, and the wait/notify family is the
youngest and least portable part of C++20 atomics) → the
`MJZ_SLEEP_WITH_WAIT_` knob (all_macors.hpp:57-59, default `0`): when nonzero,
every `wait` becomes a `sleep_for(<knob> ns)` poll loop and every `notify`
becomes a no-op — that is why the `try_wait`/`try_notify_*` names exist: they
are the WAIT-FREE-API names, whose default-config behavior is the full
blocking wait (§4 #6). So the same `mutex_ref_t` ping-pong runs either on
real libstdc++ futexes (this box, knob 0, TSAN-clean) or degrades to a
sleep-poll on a libc++/embedded target — with the same source. That is the
whole story a first-timer needs: `atomic_ref_t` is a constexpr-capable,
const-correct, degrade-able re-skin of `std::atomic_ref`, and everything
"try_" is the escape hatch.

**And the mutex side vs std:** `bit_mutex_t` is a mutex the size of a raw
`atomic_bool` (1 byte — pinned) where `std::mutex` is 40; `big_mutex_t` IS a
`std::mutex` (40 bytes, pinned) that becomes a 1-byte `bit_mutex_t` at
consteval — so lock-based code can be constant-evaluated;
`lock_guard_t` is a movable, empty-able `std::lock_guard` with a try-form and
a nodiscard warning; `mutex_ref_t` has no std equivalent at all (the mutex
lives in YOUR integer); the `multiread_singlewrite_*` trio is a
`std::shared_mutex`-shaped feature packed into one plain unsigned.

## 6. style-alignment verdict

Aligned. The usage file follows the reference shape exactly
(usage_registers.hpp): guard `MJZ_USERS_USAGE_DUMBWAITER_FILE_`; `namespace
dumbwaiter_demo` with the `using dumbwaiter_demo::run_dumbwaiter;` hoist at
the end; `using namespace mjz;`/`mjz::threads_ns;`; the `check()` helper with
`[PASS]/[FAIL]`, `%2llu` numbering, and `g_checks`/`g_failed`; the hand
tables and full traces in the header comment BEFORE any run; printf output;
no interactive input; the final `RESULT: dumbwaiter 43/43 checks passed, 0
failed` line and `return int(g_failed)`; ONE true-relative include only
(`../threads/alllib.hpp` — no graph/, no allib_import.hpp, and the demo adds
no other include because the family's own chain already imports
`<atomic>`/`<thread>`/`<cstdio>`); 13 static_asserts pinning the consteval
story; honest friction notes inline. The author's names all stand and are
quoted, never corrected: `defult_timeout`, `big_mutext.hpp` (the FILE name),
`multiread_singlewrite_*`, `ncx_*`, `cx_*`, `success_t`, `dummmy` —
documented, not fixed. The demo also matches the local idioms: noexcept
callbacks, `(ull)` printf casts, watchdog counters in every loop, all threads
joined before return.

## 7. complexity notes

- TU compile at -O1: **g++ 14.2 ≈ 2.2 s, clang 19.1.7 ≈ 2.4 s**. A bare
  `#include "../threads/alllib.hpp"` + empty main is ≈ 1.8 s on g++ — the
  cost is the `user_include_context_ → all_macors → import_std_` prelude
  (a stdc++.h-style mega-include), not the family's own 1297 lines.
- `try_lock()` on `bit_mutex_t` is a bounded HOT SPIN (up to 256
  `test_and_set` attempts, no yield); the try-form guard default inherits the
  same 256. The contention demos use `try_lock(0)` (one attempt) precisely to
  keep spins bounded and deterministic.
- `bit_mutex_t`'s consteval storage is `buffer[0]` used AS the bool flag
  (bit_mutex.hpp:125-144) — same 1 byte, two different meanings (char flag vs
  `atomic_bool`), which is how one object can be both a constexpr-checked
  lock and a real futex-backed lock.
- The real-thread sections are tiny by design (3+3 threads, 2+2, 2, 2+2) and
  finish in milliseconds; the ping-pong's 200 trays × wait/notify round-trips
  under TSAN stayed well under the 1M-iteration watchdog.
- ThreadSanitizer (g++ -fsanitize=thread, this box): works — 3 runs, exit 0,
  zero reports, including the yield-split RMW under `big_mutex_t` and the
  plain-long counter under `bit_mutex_t` (the two places a broken mutex would
  show up as a race or a lost update).

## 8. the final run verdict

- g++ 14.2, `-std=c++2a -O1 -Wall -Wextra -Wshadow -Wsign-conversion
  -Wfloat-equal -Wformat=2 -pthread`: **zero warnings, 43/43 PASS, exit 0**,
  3 consecutive runs identical.
- clang 19.1.7 (the author's compiler), same flags plus `-Wcast-qual
  -Wrange-loop-construct`: **zero warnings, 43/43 PASS, exit 0**, 3 runs.
- g++ + `-fsanitize=thread`: **clean, 43/43, zero reports**, 3 runs.
- One lib fix was required by the demo itself and was already in place from
  the earlier session (lock_guard.hpp declval noexcept-spec, §4 #1); I
  verified both that it is needed (the old spelling hard-errors for
  `mutex_ref_t`) and that it changes nothing for default-constructible
  mutexes. No other lib file was touched.
- Every pinned expectation held on the first run of this session after my own
  independent re-derivation; the two arithmetic slips in the earlier paper
  work are marked in-file (`PAPER-SLIP`), and the library was right both
  times.

Would I use it again: yes — for `atomic_ref_t` (nothing in std can do what it
does at consteval, and the const-view face removal is genuinely better than
std's) and for `bit_mutex_t` (a mutex for a byte-sized budget is exactly what
it says). I would use the family with a checklist taped to the monitor: the
referenced integer IS the lock state; three different loop shapes behind one
`try_lock(bool, uint64_t)` signature; `try_wait` blocks by default; the
asymmetric RAII variant underflows if you trust its ctor; and the optional
jthread/semaphore/recursive-mutex sockets are empty until the author fills
them.
