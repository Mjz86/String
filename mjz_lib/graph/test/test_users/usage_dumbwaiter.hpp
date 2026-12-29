/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
// usage_dumbwaiter.hpp -- "dumbwaiter": a heritage hotel's four-floor
// dumbwaiter (small food lift) controller over threads/alllib.hpp ( the
// author 's threads/coordination family ). first-time user; every expected
// answer below was hand-derived on paper BEFORE the library ran ( the few
// paper slips found while reconciling are marked "paper-slip" inline; the
// library was right every time ).
//
// domain mapping ( hotel "Old Oak", 4 floors, one car ):
//   * shaft reservation       -> bit_mutex_t (1 byte: the shaft IS one bit)
//   * floor door hold          -> lock_guard_t over each door's mutex
//   * floor position indicator -> atomic_ref_t over a PLAIN int
//   * master maintenance lock  -> big_mutex_t (40 bytes: a real std::mutex)
//   * kitchen<->pantry handoff -> mutex_ref_t over a PLAIN unsigned
//   * menu board (many guests read, one clerk writes)
//                             -> multiread_singlewrite_mutex_ref_t<unsigned>
//
// hand-derived table (paper; x86-64, g++ 14 / libstdc++ 14, -O1 -pthread):
//   fact                                          expected
//   --------------------------------------------------------------
//   sizeof(bit_mutex_t<>)                         1
//   sizeof(big_mutex_t<>) == sizeof(std::mutex)   40
//   sizeof(atomic_ref_t<int>) == sizeof(std::    8
//     atomic_ref<int>)
//   required_alignment(int)                       4
//   defult_timeout                                255
//   indicator story (consteval cx path)           230
//   indicator story (runtime std::atomic_ref)      230
//   indicator story (plain sequential oracle)     230
//   shaft story (consteval == runtime)            1100011
//   maintenance story (consteval == runtime)      101
//   handoff story (consteval == runtime)          11011
//   guard story (consteval)                        10011
//   rwlock masks (unsigned)                       0x7fffffff / 0x80000000
//   rwlock: 2 readers stack, writer refused        board 1, 2; false
//   rwlock: reader unlock path                    2 -> 1 (no notify) -> 0
//   rwlock: writer lock, reader refused, unlock   0x80000000, false, 0
//   rwlock: blocking locks (uncontended)          1 / 0x80000000 -> 0
//   rwlock RAII (T& ctor, reader): ctor no-lock,  0 alive -> 0xFFFFFFFF dead
//     dtor unconditional unlock (reader underflow)
//   rwlock ncx_ RAII (locks in ctor)              reader 1->0; mut
//                                                0x80000000->0
//   mutex_ref: zero-timeout try_lock(0) NEVER      false, variable stays 0
//     attempts (bit_mutex try_lock(0) = 1 attempt: true on free)
//   mutex_ref: referenced variable IS lock state   lock -> 1, unlock -> 0
//   3-thread fetch_add fan-in 3x1000              3000 (std::atomic 3000)
//   2-thread shaft try_lock(0) 4000 each          moves+missed == 8000;
//                                                position == moves
//   kitchen/pantry ping-pong handoff, 200 trays   sum 1..200 == 20100,
//                                                0 mismatches
//   2-thread maintenance try_lock 300 each        succ+fail == 600;
//                                                protected counter == succ
//
// indicator story trace (the 230; each line: op -> returns, state after):
//   x=5:  fetch_add(3) -> 5, x=8 | load() -> 8 | exchange(10) -> 8, x=10
//   e=10: compare_exchange_strong(e,20) -> true, e stays 10, x=20
//   e2=99: compare_exchange_weak(e2,1) -> false, e2 becomes 20
//   r++ -> 20, x=21 | ++r -> 22, x=22   (PAPER-SLIP: my first paper said
//   ++r returns 21; pre-increment returns the NEW value 22)
//   r += 10 -> 32, x=32 | r -= 2 -> 30, x=30 | fetch_sub(5) -> 30, x=25
//   store(0) | int(r) -> 0
//   u=12: fetch_or(3) -> 12, u=15 | fetch_xor(6) -> 15, u=9
//         fetch_and(14) -> 9, u=8 | int(ru) -> 8
//   sum 5+8+8+1+10+0+20+20+22+32+30+30+0+12+15+9+8 = 230
// shaft story trace (1100011): try_lock() free -> 1 | locked -> 10 |
//   try_lock() again -> +0 | try_lock(0) while locked -> +0 | unlock |
//   bool -> +0 | try_lock(0) free -> 100000 | unlock | lock() | bool ->
//   1000000 | unlock.  (1+10+100000+1000000 = 1100011)
// maintenance story (101): try_lock() -> 1 | try_lock() -> +0 | unlock |
//   try_lock() -> 100 | unlock | lock() | try_lock() -> +0 | unlock.
// handoff story (11011): try_lock() -> 1 | bool -> 10 | try_lock() -> +0
//   | unlock | try_lock(1) -> 1000 | unlock | lock() | bool -> 10000.
// guard story (10011): try-guard owns -> 1 | shaft locked -> 10 | second
//   try-guard empty -> +0 | scope end unlocks -> +0 | lock-guard owns ->
//   10000 | scope end unlocks -> +0.  (PAPER-SLIP: first paper sum was
//   11011; 1+10+10000 = 10011)
//
// known traps deliberately exercised and pinned (see the report):
//   * try_wait/try_notify_* are NOT non-blocking "try" faces in the
//     default config (MJZ_SLEEP_WITH_WAIT_ == 0): try_wait == wait.
//   * mutex_ref_t's referenced variable IS the mutex state (0/1): storing
//     a payload in it gets silently clobbered by lock/unlock.
//   * multiread_singlewrite_lock_ref_t(T&, bool) ctor does NOT lock but
//     the destructor ALWAYS unlocks (mutex_ref.hpp:205-224).
//   * lock_guard_t's try-form is not SFINAE-friendly: std::is_constructible
//     claims lock_guard_t<std::mutex>{m,false} is fine, but instantiating
//     it is a hard error at lock_guard.hpp:49 (std::mutex has no
//     two-arg try_lock). Kept out of the build; pinned via the face
//     concept instead.

#ifndef MJZ_USERS_USAGE_DUMBWAITER_FILE_
#define MJZ_USERS_USAGE_DUMBWAITER_FILE_

#include "../../../threads/alllib.hpp" // THE family under test (the aggregator;
// the optional recursive_mutex.hpp / jthread.hpp / counting_semaphore.hpp
// / worker.hpp are NOT present on this box -- alllib.hpp's __has_include
// guards fold them away silently)

namespace dumbwaiter_demo {
using namespace mjz;
using namespace mjz::threads_ns;
using ull = unsigned long long;

inline uintlen_t g_checks = 0;
inline uintlen_t g_failed = 0;
inline void check(const char *what, bool ok) noexcept {
  ++g_checks;
  std::printf("  [%s] check %2llu: %s\n", ok ? "PASS" : "FAIL", (ull)g_checks,
              what);
  if (!ok) {
    ++g_failed;
  }
}

// ---------- the independent sequential oracle ("plain indicator") -------
// NOT atomic at all: what a trivially-sequenced int must answer so the
// atomic family can be cross-checked line by line.
struct plain_indicator_ref_t {
  int &v;
  constexpr int
  load(std::memory_order = std::memory_order_seq_cst) const noexcept {
    return v;
  }
  constexpr void
  store(int o, std::memory_order = std::memory_order_seq_cst) const noexcept {
    v = o;
  }
  constexpr int
  exchange(int o,
           std::memory_order = std::memory_order_seq_cst) const noexcept {
    int old = v;
    v = o;
    return old;
  }
  constexpr bool compare_exchange_strong(
      int &e, int d,
      std::memory_order = std::memory_order_seq_cst) const noexcept {
    if (e != v) {
      e = v;
      return false;
    }
    e = v;
    v = d;
    return true;
  }
  constexpr bool compare_exchange_weak(
      int &e, int d,
      std::memory_order = std::memory_order_seq_cst) const noexcept {
    return compare_exchange_strong(e, d);
  }
  constexpr int
  fetch_add(int o,
            std::memory_order = std::memory_order_seq_cst) const noexcept {
    int old = v;
    v += o;
    return old;
  }
  constexpr int
  fetch_sub(int o,
            std::memory_order = std::memory_order_seq_cst) const noexcept {
    int old = v;
    v -= o;
    return old;
  }
  constexpr int
  fetch_or(int o,
           std::memory_order = std::memory_order_seq_cst) const noexcept {
    int old = v;
    v |= o;
    return old;
  }
  constexpr int
  fetch_xor(int o,
            std::memory_order = std::memory_order_seq_cst) const noexcept {
    int old = v;
    v ^= o;
    return old;
  }
  constexpr int
  fetch_and(int o,
            std::memory_order = std::memory_order_seq_cst) const noexcept {
    int old = v;
    v &= o;
    return old;
  }
  constexpr int operator++(int) const noexcept { return v++; }
  constexpr int operator++() const noexcept { return ++v; }
  constexpr int operator+=(int o) const noexcept { return v += o; }
  constexpr int operator-=(int o) const noexcept { return v -= o; }
  constexpr operator int() const noexcept { return v; }
};

// ---------- the indicator story: ONE derived table, FOUR evaluators ------
// consteval (cx shim), runtime atomic_ref_t (real std::atomic_ref), std
// itself, and the sequential oracle. All four must answer the same 230.
template <class RefT> constexpr int indicator_story() noexcept {
  int t = 0, x = 5;
  RefT r{x};
  t += r.fetch_add(3); // 5, x=8
  t += r.load();       // 8
  t += r.exchange(10); // 8, x=10
  int e = 10;
  t += r.compare_exchange_strong(e, 20) ? 1 : 0; // 1, e stays 10
  t += e;                                        // 10
  int e2 = 99;
  t += r.compare_exchange_weak(e2, 1) ? 1 : 0; // 0
  t += e2;                                     // 20
  t += r++;                                    // 20, x=21
  t += ++r;                                    // 22, x=22
  t += (r += 10);                              // 32
  t += (r -= 2);                               // 30
  t += r.fetch_sub(5);                         // 30, x=25
  r.store(0);
  t += int(r); // 0
  int u = 12;
  RefT ru{u};
  t += int(ru.fetch_or(3));   // 12, u=15
  t += int(ru.fetch_xor(6));  // 15, u=9
  t += int(ru.fetch_and(14)); // 9, u=8
  t += int(ru);               // 8
  return t;                   // 230
}
static_assert(indicator_story<atomic_ref_t<int>>() == 230,
              "hand 230 (consteval: the cx shim path)");

// ---------- the shaft story (bit_mutex, consteval + runtime) ------------
constexpr int shaft_story() noexcept {
  bit_mutex_t<> m;
  int t = 0;
  t += m.try_lock() ? 1 : 0;               // 1 (free)
  t += bool(m) ? 10 : 0;                   // 10 (locked)
  t += m.try_lock() ? 100 : 0;             // 0 (held; 256 bounded attempts)
  t += m.try_lock(uint64_t{0}) ? 1000 : 0; // 0 (held)
  m.unlock();
  t += bool(m) ? 10000 : 0;                  // 0 (free again)
  t += m.try_lock(uint64_t{0}) ? 100000 : 0; // 100000 (timeout 0 is exactly
                                             // one attempt)
  m.unlock();
  m.lock();
  t += bool(m) ? 1000000 : 0; // 1000000
  m.unlock();
  return t; // 1100011
}
static_assert(shaft_story() == 1100011, "hand 1100011");

// the same ops at runtime -> the ncx path over a real std::atomic_bool
constexpr int shaft_story_rt() noexcept {
  bit_mutex_t<> m;
  int t = 0;
  t += m.try_lock() ? 1 : 0;
  t += bool(m) ? 10 : 0;
  t += m.try_lock() ? 100 : 0;
  t += m.try_lock(uint64_t{0}) ? 1000 : 0;
  m.unlock();
  t += bool(m) ? 10000 : 0;
  t += m.try_lock(uint64_t{0}) ? 100000 : 0;
  m.unlock();
  m.lock();
  t += bool(m) ? 1000000 : 0;
  m.unlock();
  return t;
}

// ---------- the maintenance story (big_mutex, consteval + runtime) ------
constexpr int maint_story() noexcept {
  big_mutex_t<> m;
  int t = 0;
  t += m.try_lock() ? 1 : 0;  // 1 (free; ONE std::mutex::try_lock try)
  t += m.try_lock() ? 10 : 0; // 0
  m.unlock();
  t += m.try_lock() ? 100 : 0; // 100
  m.unlock();
  m.lock();
  t += m.try_lock() ? 1000 : 0; // 0 (lock() took it)
  m.unlock();
  return t; // 101
}
static_assert(maint_story() == 101, "hand 101");

constexpr int maint_story_rt() noexcept {
  big_mutex_t<> m;
  int t = 0;
  t += m.try_lock() ? 1 : 0;
  t += m.try_lock() ? 10 : 0;
  m.unlock();
  t += m.try_lock() ? 100 : 0;
  m.unlock();
  m.lock();
  t += m.try_lock() ? 1000 : 0;
  m.unlock();
  return t;
}

// ---------- the handoff story (mutex_ref, consteval + runtime) ----------
constexpr int handoff_story() noexcept {
  unsigned h = 0; // THE mutex state variable
  mutex_ref_t<unsigned> m{atomic_ref_t<unsigned>{h}};
  int t = 0;
  t += m.try_lock() ? 1 : 0;   // 1
  t += bool(m) ? 10 : 0;       // 10
  t += m.try_lock() ? 100 : 0; // 0
  m.unlock();
  t += m.try_lock(uint64_t{1}) ? 1000 : 0; // 1000 (exactly one attempt)
  m.unlock();
  m.lock();
  t += bool(m) ? 10000 : 0; // 10000
  m.unlock();
  return t; // 11011
}
static_assert(handoff_story() == 11011, "hand 11011");

constexpr int handoff_story_rt() noexcept {
  unsigned h = 0;
  mutex_ref_t<unsigned> m{atomic_ref_t<unsigned>{h}};
  int t = 0;
  t += m.try_lock() ? 1 : 0;
  t += bool(m) ? 10 : 0;
  t += m.try_lock() ? 100 : 0;
  m.unlock();
  t += m.try_lock(uint64_t{1}) ? 1000 : 0;
  m.unlock();
  m.lock();
  t += bool(m) ? 10000 : 0;
  m.unlock();
  return t;
}

// ---------- the door-hold guard story (consteval) -----------------------
constexpr int guard_story() noexcept {
  bit_mutex_t<> m;
  int t = 0;
  {
    lock_guard_t g{m, false};  // try-form, free -> owns the door
    t += bool(g) ? 1 : 0;      // 1
    t += bool(m) ? 10 : 0;     // 10
    lock_guard_t g2{m, false}; // try-form, held -> EMPTY guard
    t += bool(g2) ? 100 : 0;   // 0
  } // g2 dtor must NOT unlock; g dtor unlocks
  t += bool(m) ? 1000 : 0; // 0
  {
    lock_guard_t g{m};        // lock-form (blocking; free here)
    t += bool(g) ? 10000 : 0; // 10000
  }
  t += bool(m) ? 100000 : 0; // 0
  return t;                  // 10011
}
static_assert(guard_story() == 10011, "hand 10011");

// ---------- the try-face concept (what lock_guard's try-form needs) -----
template <class M>
concept mjz_try_face_c_ =
    requires(M &m, bool w, uint64_t t) { m.try_lock(w, t); };
static_assert(!mjz_try_face_c_<std::mutex>);
static_assert(mjz_try_face_c_<bit_mutex_t<>>);
static_assert(mjz_try_face_c_<big_mutex_t<>>);
static_assert(mjz_try_face_c_<mutex_ref_t<unsigned>>);

// ---------- the const-view face concepts (atomic_ref_t<const int>) -----
template <class R>
concept has_store_c_ = requires(R r, int v) { r.store(v); };
template <class R>
concept has_fetch_add_c_ = requires(R r, int v) { r.fetch_add(v); };
template <class R>
concept has_load_c_ = requires(R r) { r.load(); };
static_assert(!has_store_c_<atomic_ref_t<const int>>); // statically gone
static_assert(!has_fetch_add_c_<atomic_ref_t<const int>>);
static_assert(has_load_c_<atomic_ref_t<const int>>);
static_assert(has_store_c_<std::atomic_ref<const int>>); // std exposes it!

// -------------------------------------------------------------------------

inline int run_dumbwaiter() noexcept {
  std::printf("== dumbwaiter: Old Oak hotel, four floors, one car ==\n");

  // == 0. floor plan: the family's static shape ==========================
  std::printf("\n== 0. floor plan: static shape ==\n");
  {
    check("sizes: shaft is 1 byte, maintenance lock is sizeof(std::mutex)"
          " (40 here), neither copyable nor movable",
          sizeof(bit_mutex_t<>) == 1 &&
              sizeof(big_mutex_t<>) == sizeof(std::mutex) &&
              sizeof(std::mutex) == 40 &&
              !std::is_copy_constructible_v<bit_mutex_t<>> &&
              !std::is_move_constructible_v<bit_mutex_t<>> &&
              !std::is_copy_constructible_v<big_mutex_t<>> &&
              !std::is_move_constructible_v<big_mutex_t<>>);
    check("indicator ref parity with std::atomic_ref<int>: same size (8),"
          " same required_alignment (4), same lock-free answer, same"
          " difference_type",
          sizeof(atomic_ref_t<int>) == sizeof(std::atomic_ref<int>) &&
              sizeof(atomic_ref_t<int>) == 8 &&
              atomic_ref_t<int>::required_alignment ==
                  std::atomic_ref<int>::required_alignment &&
              atomic_ref_t<int>::required_alignment == 4 &&
              atomic_ref_t<int>::is_always_lock_free ==
                  std::atomic_ref<int>::is_always_lock_free &&
              atomic_ref_t<int>::is_always_lock_free &&
              std::is_same_v<atomic_ref_t<int>::difference_type,
                             std::atomic_ref<int>::difference_type>);
    check("defult_timeout == 255 both at family level and mirrored inside"
          " mutex_ref_t",
          defult_timeout == 255 &&
              mutex_ref_t<unsigned>::defult_timeout == 255);
    check("menu-board rwlock masks over unsigned: readers get the low 31"
          " bits (0x7fffffff), the writer gets the top bit (0x80000000)",
          multiread_singlewrite_mutex_ref_t<unsigned>::const_rc_mask ==
                  0x7fffffffu &&
              multiread_singlewrite_mutex_ref_t<unsigned>::mut_bit_mask ==
                  0x80000000u);
    check("const-view faces: atomic_ref_t<const int> has load/wait but its"
          " store/fetch_add are statically removed (BETTER than"
          " std::atomic_ref<const int>, which still exposes store)",
          has_load_c_<atomic_ref_t<const int>> &&
              !has_store_c_<atomic_ref_t<const int>> &&
              !has_fetch_add_c_<atomic_ref_t<const int>> &&
              has_store_c_<std::atomic_ref<const int>>);
    check("door-hold guard statics: movable not copyable; lock-form accepts"
          " std::mutex; is_constructible LIES about the try-form (claims"
          " std::mutex works) while the try-face concept correctly says"
          " no",
          std::is_move_constructible_v<lock_guard_t<bit_mutex_t<>>> &&
              !std::is_copy_constructible_v<lock_guard_t<bit_mutex_t<>>> &&
              std::is_constructible_v<lock_guard_t<std::mutex>, std::mutex &> &&
              std::is_constructible_v<lock_guard_t<std::mutex>, std::mutex &,
                                      bool> &&
              !mjz_try_face_c_<std::mutex> && mjz_try_face_c_<bit_mutex_t<>> &&
              mjz_try_face_c_<big_mutex_t<>> &&
              mjz_try_face_c_<mutex_ref_t<unsigned>>);
  }

  // == 1. the floor indicator (atomic_ref_t over a PLAIN int) ============
  std::printf("\n== 1. position indicator: atomic_ref_t + oracles ==\n");
  {
    int ind = 0;
    atomic_ref_t<int> r{ind};
    check("indicator story x4: consteval (cx shim) == runtime (ncx) =="
          " std::atomic_ref == sequential plain-int oracle == 230",
          indicator_story<atomic_ref_t<int>>() == 230 &&
              indicator_story<std::atomic_ref<int>>() == 230 &&
              indicator_story<plain_indicator_ref_t>() == 230);
    const int rv = (r = 42); // operator=(T) returns the stored value
    check("operator= stores and returns 42; operator int() loads it back;"
          " copy ctor allowed (aliased), copy assignment removed",
          rv == 42 && int(r) == 42 && ind == 42 &&
              std::is_copy_constructible_v<atomic_ref_t<int>> &&
              !std::is_copy_assignable_v<atomic_ref_t<int>>);
    // try_wait is NOT a try: default config makes it the full blocking
    // wait. With the value already DIFFERENT from the expected it must
    // return immediately (calling it with an equal value single-threaded
    // would wait forever -- never done below).
    int w = 5;
    atomic_ref_t<int> wr{w};
    wr.try_wait(4, std::memory_order_relaxed); // 5 != 4: returns
    check("try_wait(4) over value 5 returns immediately (the wait-until-"
          "DIFFERENT direction, like std::wait); value unchanged",
          w == 5 && int(wr) == 5);
    // the volatile arithmetic face exists (load/store/wait do NOT)
    int v_ind = 1;
    atomic_ref_t<int> volatile vr{v_ind};
    vr.fetch_add(1, std::memory_order_relaxed);
    atomic_ref_t<int> nv{v_ind};
    check("volatile overload set: fetch_add works on a volatile"
          " atomic_ref_t (note: load/store/wait have no volatile face)",
          nv.load() == 2);
    // the cx illusion used DIRECTLY at runtime is not atomic but claims
    // lock-free -- the shim is only an as-if-sequential constant-eval tool
    int cx_ind = 1;
    cx_atomic_ref_t<int> cr{cx_ind};
    const int cx_old = cr.fetch_add(4);
    const int cx_now = cr.load();
    check("cx_atomic_ref_t used directly at runtime: sequential (old 1 ->"
          " 5) while is_lock_free() still answers true (the 'illusion')",
          cx_old == 1 && cx_now == 5 && cr.is_lock_free());
    const int cpos = 7;
    atomic_ref_t<const int> crd{cpos};
    check("const indicator view over a const int: load() and operator int()"
          " read 7 (the mutating faces are compile-time removed)",
          crd.load() == 7 && int(crd) == 7);
  }

  // == 2. the shaft (bit_mutex) and the floor door holds (lock_guard) ===
  std::printf("\n== 2. shaft reservation + door holds ==\n");
  {
    check("shaft story: consteval == 1100011 and the same ops at runtime"
          " (ncx path) == 1100011 (cx/ncx equivalence)",
          shaft_story() == 1100011 && shaft_story_rt() == 1100011);
    bit_mutex_t<> shaft;
    check("fresh shaft: unlocked; try_lock() takes it; double try_lock()"
          " fails; try_lock(0) fails while held; unlock; try_lock(0)"
          " takes it in ONE attempt; lock(); bool true; unlock",
          [&]() noexcept {
            bool ok = !bool(shaft);
            ok = ok && shaft.try_lock();
            ok = ok && bool(shaft);
            ok = ok && !shaft.try_lock();
            ok = ok && !shaft.try_lock(uint64_t{0});
            shaft.unlock();
            ok = ok && !bool(shaft);
            ok = ok && shaft.try_lock(uint64_t{0});
            shaft.unlock();
            shaft.lock();
            ok = ok && bool(shaft);
            shaft.unlock();
            ok = ok && !bool(shaft);
            return ok;
          }());
    { // door hold, try-form, success path
      lock_guard_t door{shaft, false};
      check("door hold (try-form) owns the shaft; shaft stays locked while"
            " held; releases at scope end",
            bool(door) && bool(shaft));
    }
    check("...and the shaft is free again after the hold's scope",
          !bool(shaft));
    { // door hold, try-form, failure path must NOT unlock on destruction
      shaft.lock();
      {
        lock_guard_t door2{shaft, false};
        check("door hold (try-form) over a HELD shaft is EMPTY (operator"
              " bool false) and leaves the shaft locked",
              !bool(door2) && bool(shaft));
      }
      check("...and after the empty hold's destruction the shaft is STILL"
            " locked (no spurious unlock)",
            bool(shaft));
      shaft.unlock();
    }
    {                         // lock-form + move construction
      lock_guard_t d1{shaft}; // blocking form
      const bool was_owned = bool(d1);
      lock_guard_t d2{std::move(d1)};
      check("lock-form hold owns; move construction transfers: source"
            " empty, destination owns, shaft stays locked",
            was_owned && !bool(d1) && bool(d2) && bool(shaft));
    }
    check("...the moved-into hold released the shaft at its scope end",
          !bool(shaft));
    { // move assignment releases the old door first
      bit_mutex_t<> floor2_door;
      lock_guard_t a{shaft, false};
      lock_guard_t b{floor2_door, false};
      a = std::move(b);
      check("move assignment: releases the shaft, adopts floor-2's door"
            " (both door states tracked)",
            !bool(shaft) && bool(floor2_door) && bool(a) && !bool(b));
    }
    check("consteval guard story == 10011 (empty try-guard never unlocks;"
          " lock-form hold unlocks at scope end)",
          guard_story() == 10011);
  }

  // == 3. the maintenance lock (big_mutex) ================================
  std::printf("\n== 3. master maintenance lock (big_mutex) ==\n");
  {
    check("maintenance story: consteval == 101 and runtime == 101 (a real"
          " std::mutex lives in the big shell)",
          maint_story() == 101 && maint_story_rt() == 101);
    check("noexcept contrast: bit_mutex_t::lock() IS noexcept;"
          " big_mutex_t::lock() is NOT (it wraps std::mutex::lock, which"
          " may throw)",
          noexcept(std::declval<bit_mutex_t<> &>().lock()) &&
              !noexcept(std::declval<big_mutex_t<> &>().lock()));
    big_mutex_t<> master;
    { // door holds over the big lock: lock-form + try-form
      lock_guard_t hold{master};
      lock_guard_t try_hold{master, false};
      check("door holds over the maintenance lock: lock-form owns;"
            " try-form over a held big lock is empty",
            bool(hold) && !bool(try_hold));
    }
    const bool released_ok =
        master.try_lock() ? (master.unlock(), true) : false;
    check("...both holds released the maintenance lock at scope end (a"
          " fresh try_lock succeeds and is released)",
          released_ok);
  }

  // == 4. the kitchen<->pantry handoff (mutex_ref) =======================
  std::printf("\n== 4. kitchen<->pantry handoff (mutex_ref) ==\n");
  {
    check("handoff story: consteval == 11011 and runtime == 11011",
          handoff_story() == 11011 && handoff_story_rt() == 11011);
    unsigned h = 0; // THE mutex state variable
    mutex_ref_t<unsigned> hand{atomic_ref_t<unsigned>{h}};
    check("THE STORAGE TRAP: the referenced variable IS the lock state --"
          " locking writes 1 into it, unlocking writes 0 (a payload"
          " stored in the same variable would be silently clobbered)",
          [&]() noexcept {
            const bool was0 = (h == 0);
            hand.lock();
            const bool locked_val = (h == 1);
            hand.unlock();
            return was0 && locked_val && h == 0;
          }());
    { // the zero-timeout divergence (mutex_ref.hpp:46-55)
      unsigned h2 = 0;
      mutex_ref_t<unsigned> m2{atomic_ref_t<unsigned>{h2}};
      const bool mref_z = m2.try_lock(uint64_t{0}); // NEVER attempts
      const bool mref_still_free = (h2 == 0);
      bit_mutex_t<> bm{};
      const bool bit_z = bm.try_lock(uint64_t{0}); // exactly one attempt
      if (bit_z) {
        bm.unlock();
      }
      check("zero-timeout divergence: mutex_ref try_lock(0) on an UNLOCKED"
            " handoff returns FALSE without even attempting (variable"
            " untouched), while bit_mutex try_lock(0) attempts once and"
            " succeeds",
            !mref_z && mref_still_free && bit_z);
    }
    check("handoff faces: try_lock(1) is exactly one attempt (true when"
          " free, false when held); lock()/unlock() pair; door holds in"
          " both forms",
          [&]() noexcept {
            bool ok = hand.try_lock(uint64_t{1});
            ok = ok && bool(hand) && !hand.try_lock(uint64_t{1});
            hand.unlock();
            ok = ok && !bool(hand);
            {
              lock_guard_t hold{hand}; // lock-form
              ok = ok && bool(hold) && !hand.try_lock(uint64_t{1});
            }
            ok = ok && !bool(hand);
            {
              lock_guard_t try_hold{hand, false}; // try-form
              ok = ok && bool(try_hold);
            }
            ok = ok && !bool(hand);
            return ok;
          }());
  }

  // == 5. the menu board (multiread_singlewrite rwlock) =================
  std::printf("\n== 5. menu board (multiread_singlewrite) ==\n");
  {
    unsigned board = 0;
    multiread_singlewrite_mutex_ref_t<unsigned> menu{board};
    check("guests stack as readers: two readers hold the board (state 1"
          " then 2) while a writer try_lock is refused",
          [&]() noexcept {
            const bool r1 = menu.try_lock(false);
            const unsigned s1 = board;
            const bool r2 = menu.try_lock(false);
            const unsigned s2 = board;
            const bool w = menu.try_lock(true);
            menu.unlock(false);
            menu.unlock(false);
            return r1 && s1 == 1 && r2 && s2 == 2 && !w && board == 0;
          }());
    check("reader unlock path: from 2 readers, the first unlock leaves"
          " state 1 (no notify: a reader remains), the last unlock"
          " notifies and clears to 0",
          [&]() noexcept {
            const bool ok =
                menu.try_lock(false) && menu.try_lock(false) && board == 2;
            menu.unlock(false);
            const bool mid = board == 1;
            menu.unlock(false);
            return ok && mid && board == 0;
          }());
    check("writer side: try_lock(true) takes the top bit (0x80000000), a"
          " reader is then refused, unlock(true) clears to 0; the"
          " BLOCKING lock_const/lock_mut faces also work uncontended",
          [&]() noexcept {
            bool ok = menu.try_lock(true) && board == 0x80000000u &&
                      !menu.try_lock(false);
            menu.unlock(true);
            ok = ok && board == 0;
            menu.lock_const();
            ok = ok && board == 1;
            menu.unlock(false);
            ok = ok && board == 0;
            menu.lock_mut();
            ok = ok && board == 0x80000000u;
            menu.unlock(true);
            return ok && board == 0;
          }());
    { // THE ASYMMETRIC RAII: ctor does not lock, dtor unlocks anyway
      multiread_singlewrite_lock_ref_t<unsigned> hold{board, false};
      check("ASSEMBLY BUG DEMO: multiread_singlewrite_lock_ref_t(T&,false)"
            " ctor does NOT lock (board still 0 while alive) -- and its"
            " destructor unlocks anyway (mutex_ref.hpp:205-224)",
            board == 0);
    }
    check("...after that hold's destruction the board UNDERFLOWED to"
          " 0xFFFFFFFF (a reader unlock of a never-taken lock); reset by"
          " hand",
          board == 0xffffffffu);
    board = 0;
    {
      ncx_multiread_singlewrite_lock_ref_t<unsigned> guest{board, false};
      const unsigned alive_reader = board;
      check("the ncx_ variant is the honest RAII: its ctor LOCKS (reader"
            " holds the board at state 1)",
            alive_reader == 1);
    }
    check("...and the ncx_ reader released to 0 at scope end", board == 0);
    {
      ncx_multiread_singlewrite_lock_ref_t<unsigned> clerk{board, true};
      check("...an ncx_ writer ctor also locks (state 0x80000000)",
            board == 0x80000000u);
    }
    check("...and the ncx_ writer released to 0 at scope end", board == 0);
  }

  // == 6. live service: real std::threads, joined before return =========
  std::printf("\n== 6. live service (real threads) ==\n");
  {
    // (a) indicator fan-in: 3 floor sensors each bump the position 1000x
    int position = 0; // a PLAIN int made atomic by atomic_ref_t
    {
      auto sensor = [&position](int n) noexcept {
        atomic_ref_t<int> p{position};
        for (int i = 0; i < n; i++) {
          p.fetch_add(1, std::memory_order_relaxed);
        }
      };
      std::thread s1{sensor, 1000}, s2{sensor, 1000}, s3{sensor, 1000};
      s1.join();
      s2.join();
      s3.join();
    }
    int oracle_pos = 0; // independent std::atomic<int> oracle
    {
      std::atomic<int> a{0};
      auto atomic_sensor = [&a](int n) noexcept {
        for (int i = 0; i < n; i++) {
          a.fetch_add(1, std::memory_order_relaxed);
        }
      };
      std::thread o1{atomic_sensor, 1000}, o2{atomic_sensor, 1000},
          o3{atomic_sensor, 1000};
      o1.join();
      o2.join();
      o3.join();
      oracle_pos = a.load();
    }
    check("indicator fan-in: 3 sensors x 1000 relaxed fetch_add == 3000,"
          " matching the std::atomic<int> oracle (3000)",
          position == 3000 && oracle_pos == 3000);
    // (b) shaft contention: two porters, 4000 single-attempt try_lock(0)
    // each; a yield inside the critical section forces real contention;
    // the car's position is a PLAIN long, safe only under the mutex
    long shaft_pos = 0;
    long missed_a = 0, missed_b = 0;
    bit_mutex_t<> shaft;
    {
      auto porter = [&shaft, &shaft_pos](int n, long &missed) noexcept {
        missed = 0;
        for (int i = 0; i < n; i++) {
          if (shaft.try_lock(uint64_t{0})) {
            shaft_pos++;               // plain long: safe ONLY under the mutex
            std::this_thread::yield(); // hold the shaft a moment
            shaft.unlock();
          } else {
            missed++;
          }
        }
      };
      std::thread pa{porter, 4000, std::ref(missed_a)};
      std::thread pb{porter, 4000, std::ref(missed_b)};
      pa.join();
      pb.join();
    }
    const long moves = shaft_pos; // every successful hold moved the car
    check("shaft contention: moves + misses == 8000 (every attempt"
          " resolved exactly once), the car moved exactly `moves` times,"
          " and the shaft ended unlocked",
          moves + missed_a + missed_b == 8000 && moves >= 1 && !bool(shaft));
    // (c) kitchen<->pantry ping-pong handoff: 200 trays; mutex_ref
    // guards the tray slot, atomic_ref<int> + try_wait/try_notify_one is
    // the handshake (0 = acked, i = tray i published)
    unsigned hand_state = 0; // THE mutex (its storage!)
    int tray = 0;            // the payload (a SEPARATE variable!)
    int flag = 0;
    long sum = 0, mism = 0;
    std::atomic<long> trips{0}; // watchdog (both threads may bump it)
    {
      mutex_ref_t<unsigned> hand{atomic_ref_t<unsigned>{hand_state}};
      auto kitchen = [&hand, &tray, &flag, &trips](int n) noexcept {
        atomic_ref_t<int> f{flag};
        for (int i = 1; i <= n; i++) {
          long wd = 0;
          while (f.load(std::memory_order_acquire) != 0) { // wait ack
            if (++wd > 1000000L) {
              trips.fetch_add(1);
              break;
            }
            const int cur = f.load(std::memory_order_acquire);
            if (cur != 0) {
              f.try_wait(cur, std::memory_order_acquire);
            }
          }
          hand.lock();
          tray = i;
          hand.unlock();
          f.store(i, std::memory_order_release);
          f.try_notify_one();
        }
      };
      auto pantry = [&hand, &tray, &flag, &sum, &mism, &trips](int n) noexcept {
        atomic_ref_t<int> f{flag};
        for (int i = 1; i <= n; i++) {
          long wd = 0;
          while (f.load(std::memory_order_acquire) != i) { // wait tray i
            if (++wd > 1000000L) {
              trips.fetch_add(1);
              break;
            }
            const int cur = f.load(std::memory_order_acquire);
            if (cur != i) {
              f.try_wait(cur, std::memory_order_acquire);
            }
          }
          hand.lock();
          const long v = tray;
          hand.unlock();
          mism += (v != i) ? 1 : 0;
          sum += v;
          f.store(0, std::memory_order_release); // ack
          f.try_notify_one();
        }
      };
      std::thread k{kitchen, 200}, p{pantry, 200};
      k.join();
      p.join();
    }
    check("kitchen<->pantry handoff: 200 trays, every tray read matched"
          " its number, sum == 20100 (1+2+...+200), the mutex state"
          " variable ended unlocked, no watchdog trips",
          sum == 20100 && mism == 0 && hand_state == 0 && trips.load() == 0);
    // (d) maintenance-mode contention over the big lock: the protected
    // counter is read-modify-written across a yield INSIDE the lock, so
    // a broken mutex would lose updates
    long protected_count = 0;
    long succ_a = 0, succ_b = 0;
    big_mutex_t<> master;
    {
      auto engineer = [&master, &protected_count](int n, long &succ) noexcept {
        succ = 0;
        for (int i = 0; i < n; i++) {
          if (master.try_lock()) {
            const long cur = protected_count; // RMW under the big lock
            std::this_thread::yield();        // overlap window
            protected_count = cur + 1;
            master.unlock();
            succ++;
          }
        }
      };
      std::thread ea{engineer, 300, std::ref(succ_a)};
      std::thread eb{engineer, 300, std::ref(succ_b)};
      ea.join();
      eb.join();
    }
    const bool maint_ends_free =
        master.try_lock() ? (master.unlock(), true) : false;
    check("maintenance contention: 2 engineers x 300 single-attempt"
          " try_lock() -> succ_a+succ_b == protected_count (the"
          " yield-split RMW never lost an update: exclusion held),"
          " at least one entry succeeded, lock ends unlocked",
          succ_a + succ_b == protected_count && protected_count >= 1 &&
              succ_a <= 300 && succ_b <= 300 && maint_ends_free);
  }

  std::printf("\nRESULT: dumbwaiter %llu/%llu checks passed, %llu failed\n",
              (ull)(g_checks - g_failed), (ull)g_checks, (ull)g_failed);
  return int(g_failed);
}

} // namespace dumbwaiter_demo

using dumbwaiter_demo::run_dumbwaiter;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_usage_dumbwaiter(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_dumbwaiter();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_USERS_USAGE_DUMBWAITER_FILE_
