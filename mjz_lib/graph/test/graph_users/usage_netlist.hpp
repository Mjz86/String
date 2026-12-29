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
// usage_netlist.hpp -- the "netlist" round: deps_query.hpp + bdeps_query.hpp,
// the LOW-LEVEL dependency-query BASES, driven DIRECTLY (no engines -- the
// udeps/rdeps/stated layers are deliberately out of scope).
//
// scenario : an electronics assembly revision tracker for a PCB.
//   * 5 parts, ids by add order:
//       0 PWR (power jack)   1 REG (voltage regulator)   2 MCU
//       3 SENS (sensor)      4 RF  (radio)
//   * "a feeds b" edges: PWR->REG, REG->MCU, REG->SENS, MCU->RF, SENS->RF.
//     forward slot  = the part's NEEDS  (the providers it waits for);
//     backward slot = the part's FEEDS  (the consumers waiting for it).
//   * assembly lattice (my enum, max_invalid = failed):
//       unresolved(0) prepped(1) placed(2) verified(3) | failed(4) = M
//     every part is born asleep {current=unresolved, trigger=placed}:
//     "the part's placement event fires once all its needs are placed".
//   * revision round: a late part is added after REG already resolved -- the
//     late edge must FAIL and latch REG failed (the regression contract).
//   * EDGE CHURN: the backing edge arena must reuse its storage honestly
//     (delete a slab, re-add edges, verify the arena did not grow).
//
// HAND-DERIVED EXPECTATIONS (all pinned below, oracle = plain loops + hand
// tables; every value was written here BEFORE any driver ran):
//
//   the state lattice (M = 4), {current,trigger} -> [incomplete, unrecoverable,
//   triggered, asleep] (is_asleep = incomplete && !triggered &&
//   !unrecoverable):
//     {0,0} -> [1,0,1,0]  fresh default is ALREADY latched-triggered
//     {0,2} -> [1,0,0,1]  the born-asleep netlist state
//     {2,2} -> [1,0,1,0]  gate reached, latched-triggered
//     {2,4} -> [1,0,0,1]  gate at M: asleep forever (can never fire)
//     {4,3} -> [1,1,0,0]  error(): {M-1, M} latched unrecoverable
//     {4,4} -> [0,0,0,0]  done: answers NO to all four predicates
//     error() returns false; refresh() adopts fresh only if
//     fresh.current >= me.current (regression -> {4,3} latch);
//     canonicalize({5,0}) = {4,0} (unrecoverable), canonicalize({0,5}) =
//     {0,4} (asleep -- a junk-trigger unrecoverable is REPAIRED),
//     canonicalize({3,0}) = {3,3} (trigger raised to current).
//
//   the directed counter: active_connections counts UP (dec_zero_in_degree
//     INCREMENTS it) until it equals connection_count; tags uintlen_t(-1)
//     = actively triggered, uintlen_t(-2) = passively triggered; a
//     triggered node refuses the count (dec returns false, no change).
//
//   the raw arena churn cycle (values 10..40 then 100..400, all pushes via
//     edge_list_push_back(direct, v, false), expected_edges_per_node = 0):
//     A push1: slab {0,-1}, count 1 cap 1(implicit), arena 1, data [10]
//     A push2: slab {1,-2}, count 2 cap 2(implicit), arena 3, data [10,20]
//              (old 1-slot block freed -> free-list bucket 0)
//     A push3: slab {3,-3}, count 3 cap 4(implicit bit_ceil), arena 7,
//              data [10,20,30] (2-slot block freed -> bucket 1; mask 3)
//     A push4: slab {3,-4}, count 4 cap 4, arena STILL 7, data [10,20,30,40]
//     delete A: arena still 7; free mask 7 (buckets 0,1,2 each hold one)
//     B push1: arena STILL 7, mask 6, slab {0,-1} data [100]  (slot 0 reused)
//     B push2: arena STILL 7, mask 5, slab {1,-2} data [100,200]
//     B push3: arena STILL 7, mask 3, slab {3,-3} data [100,200,300]
//              -- part B landed in EX-part A's capacity-4 block, begin==3
//     B push4: arena STILL 7, slab {3,-4} data [100,200,300,400]
//     => 8 pushes across two "part revisions" never grew the arena past 7
//        slots; final free mask 3 (the two superseded small blocks).
//     the whole cycle is constexpr (static_assert below: 1000*1000+7).
//     edge_list_delete resets the caller's descriptor ( begin = 0 ,
//     length = 0 -- no stale-slab aliasing ; the fix landed this round )
//
//   the netlist wave machine (seed forward, defuse_forward each wave to the
//     default resolved {4,4}; hand-simulated Kahn both directions):
//     seed_all_nodes(forward) == {forward_seeds=1, backward_seeds=0,
//     invalid=0}; wave 1 view [PWR]   -> REG  ignited (forward {0,0} ac=-1)
//     wave 2 view [REG]   -> MCU, SENS ignited
//     wave 3 view [MCU,SENS] (REG's backward slab order) -> RF ignited
//     wave 4 view [RF]
//     wave 5 view []      -> the terminal EMPTY callback, returns false
//     final forward states: all {4,4} (done); ac ladder {PWR 0, REG 1,
//     MCU 1, SENS 1, RF 2} (defuse rebuilds the satisfied count);
//     backward slots UNTOUCHED -> is_unresolved(bidirectional) stays true.
//     run_all_callback(10) eats 4 waves -> returns 6, callback invoked 5
//     times (the last one with an empty id view).
//
// FINDING #1 (include gap, the dot.hpp disease, still present in the deps
// family): deps_query.hpp's format faces (format_node_state,
// format_node_state_direct(_dot), format_graph_state, format_graph_dot) DO
// NOT COMPILE from its own include set -- they pass std::span / pipe-range
// rows to the format engine, but the range formatters live in
// byte_str/formatting/range_formatters.hpp, which the bdeps chain never
// includes (the lib's own fuzz harness works because it rides
// alllib_import.hpp first). I may not modify lib files, so the one missing
// include rides this usage header (my only non-graph/* lib include).
//
// FINDING #2 (callback contract mismatch): run_one_callback/run_all_callback
// requires-clauses ask for a `std::span<const node_id_t>` callback, but the
// kernel's internal static_assert demands invocability with the actual
// transform_view it passes. A span-typed callback compiles against the
// requires-clause and then fails ~15 lines deeper in the static_assert; the
// callback parameter must be `auto&&`.

#ifndef MJZ_GRAPH_USERS_USAGE_NETLIST_FILE_
#define MJZ_GRAPH_USERS_USAGE_NETLIST_FILE_

#include "../../../byte_str/formatting/range_formatters.hpp" // FINDING #1
#include "../../bdeps_query.hpp" // the edge arena + the node-id handle (base)
#include "../../deps_query.hpp" // the state lattice + the bidirectional base graph

namespace netlist_demo {

using namespace mjz;           // the scalars
using namespace mjz::graph_ns; // the graph family

// ---------------------------------------------------------------------------
// the assembly-state lattice (my enum; failed = max_invalid = M)
// ---------------------------------------------------------------------------
enum class assembly_state_e : uint8_t {
  unresolved = 0,
  prepped = 1,
  placed = 2,
  verified = 3,
  failed = 4 // == max_invalid: the fatal / resolved boundary
};

/* the documented ADL formatting hook (picked up by state_to_str_impl_) */
constexpr bstr_ns::static_string_view_t<version_t{}>
    state_to_str(assembly_state_e s) noexcept {
  switch (s) {
  case assembly_state_e::unresolved:
    return "unresolved";
  case assembly_state_e::prepped:
    return "prepped";
  case assembly_state_e::placed:
    return "placed";
  case assembly_state_e::verified:
    return "verified";
  case assembly_state_e::failed:
    return "failed";
  }
  return "unknown";
}

using space_t = base_state_space_t<version_t{}, assembly_state_e::failed>;
using dspace_t = directed_state_space_t<version_t{}, assembly_state_e::failed>;
using graph_t =
    basic_dependency_graph_base_t<version_t{}, assembly_state_e::failed>;
using flags_e = basic_dependency_graph_flags_e;
using id_t = graph_t::node_id_t;
using arena_t = base_edge_connections_list_t<version_t{}>;
using edges_t = base_edges_ids_t<version_t{}>;

inline constexpr space_t k_asleep{assembly_state_e::unresolved,
                                  assembly_state_e::placed};

// ---------------------------------------------------------------------------
// the constexpr replay (static_asserts) -- the lattice table, the handle, the
// tags, the pure arena decodes, and the FULL churn cycle, all re-derived at
// compile time. every line was hand-derived from the two headers.
// ---------------------------------------------------------------------------
namespace replay {
// -- the node-id handle: default = sentinel = uintlen_t(-1) ---------------
constexpr id_t k_default_id{};
static_assert(!k_default_id && k_default_id.index() == id_t::sentinel_v &&
              id_t::sentinel_v == uintlen_t(-1));
static_assert(bool(id_t(uintlen_t(7))) && id_t(uintlen_t(7)).index() == 7);
static_assert(bool(id_t(uintlen_t(0))) && !id_t(uintlen_t(0)) == false &&
              "id 0 is a REAL seat, only uintlen_t(-1) is the sentinel");
static_assert(id_t(uintlen_t(2)) < id_t(uintlen_t(3)) &&
              id_t(uintlen_t(5)) == id_t(uintlen_t(5)));
static_assert((id_t(uintlen_t(0)) <=> k_default_id) ==
              std::strong_ordering::less); // sentinel sorts LAST
static_assert(k_default_id == id_t{} && !(k_default_id == id_t(uintlen_t(0))));

// -- the state lattice table (see the header derivation) -------------------
static_assert(space_t{}.is_incomplete() && space_t{}.is_triggered() &&
              !space_t{}.is_unrecoverable() && !space_t{}.is_asleep());
static_assert(k_asleep.is_incomplete() && !k_asleep.is_triggered() &&
              !k_asleep.is_unrecoverable() && k_asleep.is_asleep());
static_assert(space_t{assembly_state_e::placed, assembly_state_e::placed}
                  .is_triggered() // gate reached latches triggered
);
static_assert(space_t{assembly_state_e::placed, assembly_state_e::failed}
                  .is_asleep() // gate at M: asleep forever
);
static_assert(
    space_t{assembly_state_e::failed, assembly_state_e::failed}
            .is_incomplete() == false &&
    space_t{assembly_state_e::failed, assembly_state_e::failed}.is_asleep() ==
        false // done answers no to all four
);
// error() latches {M-1, M} and returns false:
constexpr space_t k_err{[] {
  space_t s{assembly_state_e::prepped, assembly_state_e::placed};
  (void)s.error("msg");
  return s;
}()};
static_assert(k_err == space_t{assembly_state_e::failed,      // current = M
                               assembly_state_e::verified} && // trigger M-1
              k_err.is_unrecoverable() &&
              k_err.is_incomplete() && !k_err.is_triggered() &&
              !k_err.is_asleep());
// the latch survives refresh:
static_assert([] {
  space_t s{k_err};
  return s.refresh(space_t{assembly_state_e::placed,
                           assembly_state_e::placed}) == false &&
         s.is_unrecoverable();
}());
// refresh adopts monotone fresh wholesale, rejects regression:
static_assert([] {
  space_t s{assembly_state_e::prepped, assembly_state_e::verified};
  return s.refresh(
             space_t{assembly_state_e::placed, assembly_state_e::placed}) &&
         s == space_t{assembly_state_e::placed, assembly_state_e::placed};
}());
static_assert([] {
  space_t s{assembly_state_e::placed, assembly_state_e::placed};
  return s.refresh(space_t{assembly_state_e::prepped,
                           assembly_state_e::placed}) == false &&
         s.is_unrecoverable();
}());
// canonicalize repairs junk in three different ways:
static_assert([] {
  space_t s{assembly_state_e(5), assembly_state_e::unresolved};
  s.canonicalize();
  return s == space_t{assembly_state_e::failed, assembly_state_e::unresolved} &&
         s.is_unrecoverable();
}());
static_assert([] {
  space_t s{assembly_state_e::unresolved, assembly_state_e(5)};
  s.canonicalize();
  return !s.is_unrecoverable() && s.is_asleep() &&
         s.trigger == assembly_state_e::failed;
}());
static_assert([] {
  space_t s{assembly_state_e::verified, assembly_state_e::unresolved};
  s.canonicalize();
  return s.is_triggered() && s.trigger == s.current;
}());
// the graph's default defuse target is the terminal pair:
static_assert(graph_t::resolved_state_v ==
              space_t{assembly_state_e::failed, assembly_state_e::failed});

// -- the directed counter + the trigger tags --------------------------------
static_assert(dspace_t::active_trigger_tag_v == uintlen_t(-1) &&
              dspace_t::passive_trigger_tag_v == uintlen_t(-2));
static_assert([] {
  dspace_t d{};
  d.current = assembly_state_e::unresolved;
  d.trigger = assembly_state_e::placed;
  return d.can_trigger(); // a need-less asleep node CAN trigger
}());
static_assert([] {
  dspace_t d{};
  d.current = assembly_state_e::unresolved;
  d.trigger = assembly_state_e::placed;
  d.actively_trigger(); // ac = -1 tag, trigger latched to current
  return d.is_actively_triggered() && !d.is_passively_triggered() &&
         d.active_connections == uintlen_t(-1) && d.trigger == d.current;
}());
// NOTE (consteval wall, reported): dec_zero_in_degree, passively_trigger,
// get_passive_trigger, defuse, and refresh_dependency_defuse/_triggers all
// route through bit_branchless_teranary over the padded 32-byte self_t --
// the member-wise copies inside those faces leave the padding uninitialized
// and GCC 14 rejects the constant evaluation ("accessing uninitialized byte
// at offset 2", also through std::bit_cast construction). Those faces are
// pinned at RUNTIME in part C; they are the only part of the family the
// constexpr replay cannot reach.

// -- pure arena decodes (hand-made signed-magnitude descriptors) ------------
static_assert(edges_t{}.connection_count() == 0 &&
              edges_t{}.has_capacity_field() == false &&
              edges_t{}.has_implicit_capacity() == true &&
              edges_t{}.implicit_capacity() == 0);
static_assert(edges_t{5, 3}.connection_count() == 3 &&
              edges_t{5, 3}.connection_index_ids().i == 5 &&
              edges_t{5, 3}.connection_index_ids().n == 3 &&
              edges_t{5, 3}.has_implicit_capacity() == false);
static_assert(edges_t{0, -1}.implicit_capacity() == 1 && // the pow2 ladder
              edges_t{0, -2}.implicit_capacity() == 2 &&
              edges_t{0, -3}.implicit_capacity() == 4 &&
              edges_t{0, -5}.implicit_capacity() == 8);
static_assert(
    edges_t{-6, 3}.has_capacity_field() && // begin<0: field at [~begin]
    edges_t{-6, 3}.capacity_field_index() == 5 &&
    edges_t{-6, 3}.connection_index_ids().i == 6 &&
    "data begins one past the capacity field");
static_assert([] {
  edges_t d{5, -3};
  const uintlen_t old_end = d.expand_valid_impl(2); // keeps the sign
  return old_end == 8 && d.m_connections_length == -5;
}());
static_assert(edges_t{5, 3}.expand_valid_impl(0) == 8 &&
              "expand_valid_impl returns the old ending index (5+3)");
static_assert(edges_t{5, 1}.emplace_back_valid_impl() == 6);

// -- the FULL churn cycle, constexpr (the compile-time replay showpiece) ---
constexpr uintlen_t churn_cycle() noexcept {
  arena_t arena{};
  edges_t part_a{};
  arena.edge_list_push_back(part_a, 10, false);
  arena.edge_list_push_back(part_a, 20, false);
  arena.edge_list_push_back(part_a, 30, false);
  arena.edge_list_push_back(part_a, 40, false);
  arena.edge_list_delete(part_a);
  edges_t part_b{};
  arena.edge_list_push_back(part_b, 100, false);
  arena.edge_list_push_back(part_b, 200, false);
  arena.edge_list_push_back(part_b, 300, false);
  arena.edge_list_push_back(part_b, 400, false);
  uintlen_t sum = 0;
  for (uintlen_t v : part_b.get_connections(arena))
    sum += v;
  return sum * 1000 + uintlen_t(arena.connections_list.size());
}
static_assert(churn_cycle() == 1000 * 1000 + 7,
              "8 pushes across a delete never grow the arena past 7 slots");

// -- the ADL string hook + the numeric fallback ------------------------------
static_assert(std::is_same_v<decltype(state_to_str_impl_<version_t{}>(
                                 assembly_state_e::placed)),
                             bstr_ns::static_string_view_t<version_t{}>>);
enum class no_hook_e : uint8_t { x = 3 };
static_assert(state_to_str_impl_<version_t{}>(no_hook_e::x) == 3 &&
              "no ADL hook -> the raw underlying value");

// -- the flag enum math (MJZ_ENUM_MATH_FOR) ----------------------------------
static_assert(+flags_e::forward == 29 && +flags_e::backward == 30 &&
              +flags_e::bidirectional == 31); // 0b111 | 0b1 / 0b10
static_assert(!!(flags_e::forward & flags_e::forward_bit) &&
              !(flags_e::forward & flags_e::backward_bit) && !flags_e::none);
} // namespace replay

// ---------------------------------------------------------------------------
// tiny test helpers (all noexcept, printf only)
// ---------------------------------------------------------------------------
inline int &check_fails() noexcept {
  static int fails = 0;
  return fails;
}
inline int &check_total() noexcept {
  static int total = 0;
  return total;
}
inline void check(const bool ok, const std::string_view label) noexcept {
  ++check_total();
  std::printf("[%s] check %2d: %.*s\n", ok ? "PASS" : "FAIL", check_total(),
              (int)label.size(), label.data());
  if (!ok)
    ++check_fails();
}
template <uintlen_t n_v>
MJZ_NODISCRAD inline bool
vals_eq(const std::span<const uintlen_t> got,
        const std::array<uintlen_t, n_v> &want) noexcept {
  if (got.size() != n_v)
    return false;
  for (uintlen_t i = 0; i < n_v; ++i)
    if (got[i] != want[i])
      return false;
  return true;
}
MJZ_NODISCRAD inline std::string_view
to_sv(const bstr_ns::basic_str_t<version_t{}> &s) noexcept {
  return std::string_view(s.data(), s.size());
}
/* the format faces return basic_str_t BY VALUE -- taking a string_view of the
 * temporary dangles; copy the bytes out instead */
MJZ_NODISCRAD inline std::string
to_std_string(const bstr_ns::basic_str_t<version_t{}> &s) noexcept {
  return std::string(s.data(), s.size());
}
MJZ_NODISCRAD inline uintlen_t count_sub(const std::string_view s,
                                         const std::string_view sub) noexcept {
  uintlen_t n = 0, p = 0;
  while (p + sub.size() <= s.size()) {
    if (s.compare(p, sub.size(), sub) == 0) {
      ++n;
      p += sub.size();
    } else {
      ++p;
    }
  }
  return n;
}

// ---------------------------------------------------------------------------
// the scenario
// ---------------------------------------------------------------------------
inline int run_netlist() noexcept {
  std::printf("== netlist: deps_query.hpp + bdeps_query.hpp (the bases) ==\n");

  // -- part A : the node-id handle (bdeps_query.hpp) ----------------------
  {
    const id_t sent{};
    const id_t seven{uintlen_t(7)};
    const id_t zero{uintlen_t(0)};
    check(!sent && !bool(sent) && sent.index() == id_t::sentinel_v &&
              sent.index() == uintlen_t(-1),
          "A1 default id = sentinel: !id, !bool(id), index()==uintlen_t(-1)");
    check(bool(seven) && !seven == false && seven.index() == 7,
          "A2 explicit id(7): bool(id), index()==7");
    check(bool(zero) && !zero == false,
          "A3 id(0) is a REAL seat (only -1 is the sentinel)");
    check((id_t(uintlen_t(2)) <=> id_t(uintlen_t(3))) ==
                  std::strong_ordering::less &&
              id_t(uintlen_t(5)) == id_t(uintlen_t(5)),
          "A4 ordering: id(2)<id(3), id(5)==id(5) (defaulted <=>/==)");
    check((zero <=> sent) == std::strong_ordering::less && sent == id_t{},
          "A5 the sentinel sorts AFTER every real id");
  }

  // -- part B : the state lattice (deps_query.hpp) -------------------------
  {
    space_t s{};
    check(s.is_incomplete() && s.is_triggered() && !s.is_unrecoverable() &&
              !s.is_asleep(),
          "B1 default {unresolved,unresolved} is ALREADY latched-triggered");
    check(k_asleep.is_incomplete() && !k_asleep.is_triggered() &&
              k_asleep.is_asleep(),
          "B2 born-asleep {unresolved,placed}: incomplete && !triggered && "
          "asleep");
    space_t e{assembly_state_e::placed, assembly_state_e::verified};
    const bool e_ret = e.error("msg");
    check(!e_ret &&
              e == space_t{assembly_state_e::failed,
                           assembly_state_e::verified} &&
              e.is_unrecoverable() && e.is_incomplete() && !e.is_triggered(),
          "B3 error() returns false and latches "
          "{current=failed,trigger=verified} "
          "(M, M-1): unrecoverable but still incomplete");
    space_t latched{e};
    const bool l_ret = latched.refresh(
        space_t{assembly_state_e::placed, assembly_state_e::placed});
    check(!l_ret && latched.is_unrecoverable(),
          "B4 the unrecoverable latch survives refresh()");
    space_t up{assembly_state_e::prepped, assembly_state_e::verified};
    const bool up_ret =
        up.refresh(space_t{assembly_state_e::placed, assembly_state_e::placed});
    check(up_ret &&
              up == space_t{assembly_state_e::placed, assembly_state_e::placed},
          "B5 refresh() adopts a monotone fresh state wholesale");
    space_t down{assembly_state_e::placed, assembly_state_e::placed};
    const bool down_ret = down.refresh(
        space_t{assembly_state_e::prepped, assembly_state_e::placed});
    check(!down_ret && down.is_unrecoverable(),
          "B6 refresh() with a REGRESSED fresh current latches unrecoverable");
    space_t jc{assembly_state_e(5), assembly_state_e::unresolved};
    jc.canonicalize();
    check(
        jc == space_t{assembly_state_e::failed, assembly_state_e::unresolved} &&
            jc.is_unrecoverable(),
        "B7 canonicalize clamps junk current (5) to the failed boundary");
    space_t jt{assembly_state_e::unresolved, assembly_state_e(5)};
    jt.canonicalize();
    check(!jt.is_unrecoverable() && jt.is_asleep() &&
              jt.trigger == assembly_state_e::failed,
          "B8 canonicalize REPAIRS a junk trigger (5) into the asleep {0,4}");
    space_t raise{assembly_state_e::verified, assembly_state_e::unresolved};
    raise.canonicalize();
    check(raise.is_triggered() && raise.trigger == raise.current,
          "B9 canonicalize raises trigger to current (now latched-triggered)");
    const space_t done{assembly_state_e::failed, assembly_state_e::failed};
    check(!done.is_incomplete() && !done.is_unrecoverable() &&
              !done.is_triggered() && !done.is_asleep(),
          "B10 done {failed,failed} answers NO to all four predicates");
  }

  // -- part C : the directed state space (the counter + the tags) -----------
  {
    // a plain `dspace_t x{k_asleep}` is aggregate-init with a missing field
    // (-Wmissing-field-initializers), so build via member assignment:
    const auto mk = [](space_t s) noexcept {
      dspace_t d{};
      d.current = s.current;
      d.trigger = s.trigger;
      return d;
    };
    dspace_t fresh = mk(k_asleep);
    check(fresh.can_trigger(),
          "C1 a fresh need-less asleep directed node CAN trigger");
    dspace_t once = mk(k_asleep);
    const bool r1 = once.dec_zero_in_degree();
    check(!r1 && once.active_connections == 1 && !once.can_trigger(),
          "C2 dec_zero_in_degree INCREMENTS (name says dec): 1 != 0 needed");
    dspace_t trig = mk(k_asleep);
    trig.actively_trigger();
    const bool r2 = trig.dec_zero_in_degree();
    check(!r2 && trig.active_connections == uintlen_t(-1),
          "C3 a triggered node refuses the count (no change)");
    dspace_t act = mk(k_asleep);
    act.actively_trigger();
    check(act.is_actively_triggered() && !act.is_passively_triggered() &&
              act.active_connections == dspace_t::active_trigger_tag_v &&
              act.trigger == act.current &&
              act.get_passive_trigger() == std::nullopt,
          "C4 actively_trigger: tag -1, trigger latched to current");
    const bool p1 = act.passively_trigger();
    check(p1 && act.is_passively_triggered() &&
              act.active_connections == dspace_t::passive_trigger_tag_v &&
              act.get_passive_trigger().has_value() &&
              *act.get_passive_trigger() == assembly_state_e::unresolved,
          "C5 passively_trigger latches -2 and answers the ignite-time gate");
    check(act.passively_trigger() == false,
          "C6 a second passively_trigger is a no-op (already passive)");
    dspace_t consume = mk(k_asleep);
    consume.m_connections_begin_index = 0;
    consume.m_connections_length = 1; // one need edge
    const bool cr = consume.refresh_dependency_defuse(
        space_t{assembly_state_e::failed, assembly_state_e::failed});
    check(cr && consume.active_connections == 1 && consume.can_trigger(),
          "C7 refresh_dependency_defuse with a DONE provider counts it: the "
          "consumer becomes triggerable");
    dspace_t notify = mk(k_asleep);
    notify.m_connections_begin_index = 0;
    notify.m_connections_length = 1;
    const bool nr = notify.refresh_dependency_triggers(
        space_t{assembly_state_e::unresolved, assembly_state_e::unresolved},
        space_t{assembly_state_e::failed, assembly_state_e::failed});
    check(nr && notify.active_connections == 1 && notify.can_trigger(),
          "C8 refresh_dependency_triggers old={0,0}->fresh={4,4} counts the "
          "provider crossing the gate");
    dspace_t defused = mk(k_asleep);
    defused.actively_trigger();
    (void)defused.passively_trigger();
    const bool dr = defused.defuse(
        space_t{assembly_state_e::failed, assembly_state_e::failed});
    check(dr && defused.active_connections == 0 &&
              defused.current == assembly_state_e::failed &&
              defused.trigger == assembly_state_e::failed,
          "C9 defuse(resolved) on an ignited node: counter reset, state "
          "adopted");
    dspace_t bad = mk(k_asleep);
    bad.actively_trigger();
    (void)bad.passively_trigger();
    const bool br =
        bad.defuse(space_t{assembly_state_e::placed, assembly_state_e::placed});
    check(!br && bad.is_unrecoverable(),
          "C10 defuse into a SELF-TRIGGERED fresh state latches the error");
    dspace_t cold = mk(k_asleep);
    const bool cr2 = cold.defuse(
        space_t{assembly_state_e::failed, assembly_state_e::failed});
    check(
        cr2 && cold.active_connections == 0 &&
            cold.current == assembly_state_e::failed &&
            cold.trigger == assembly_state_e::failed,
        "C11 TRAP (the passive gate is NOT here): node-level defuse ACCEPTS a "
        "never-ignited node and adopts the state -- the is_passively_triggered"
        " gate lives only in the graph kernel (see G13)");
  }

  // -- part D : pure arena decodes (bdeps_query.hpp) -----------------------
  {
    check(edges_t{}.connection_count() == 0 &&
              edges_t{}.has_capacity_field() == false &&
              edges_t{}.has_implicit_capacity() &&
              edges_t{}.implicit_capacity() == 0,
          "D1 default edges: no field, implicit capacity 0");
    const edges_t plain{5, 3};
    check(plain.connection_count() == 3 &&
              plain.has_capacity_field() == false &&
              plain.has_implicit_capacity() == false &&
              plain.connection_index_ids().i == 5 &&
              plain.connection_index_ids().n == 3,
          "D2 plain {begin=5,len=3}: count 3, ids {|5|, 3}, no encoding bits");
    std::vector<uintlen_t> fake{0, 0, 0, 0, 0, 7, 70, 71, 72};
    const edges_t fielded{-6, 3};
    check(fielded.has_capacity_field() && fielded.capacity_field_index() == 5 &&
              fielded.get_capacity(std::span(fake)) == 7 &&
              vals_eq(fielded.get_connections(std::span(fake)),
                      std::array<uintlen_t, 3>{70, 71, 72}),
          "D3 begin=-6: capacity field lives at [5], data starts at [6]");
    const edges_t fielded_empty{-6, 0};
    check(fielded_empty.get_capacity(std::span(fake)) == 0,
          "D4 len==0: the IMPLICIT branch (0) wins even when a capacity "
          "field exists");
    check(edges_t{0, -1}.implicit_capacity() == 1 &&
              edges_t{0, -3}.implicit_capacity() == 4 &&
              edges_t{0, -5}.implicit_capacity() == 8,
          "D5 implicit capacity ladder: |len| -1/-3/-5 -> bit_ceil 1/4/8");
    const edges_t wide{5, 3};
    std::vector<uintlen_t> too_small{1, 2, 3, 4};
    check(wide.get_connections(std::span(too_small)).size() == 0,
          "D6 get_connections is bounds-checked: slab {5,3} vs arena of 4 -> "
          "EMPTY span");
    check(vals_eq(wide.get_connections(std::span(fake)),
                  std::array<uintlen_t, 3>{fake[5], fake[6], fake[7]}),
          "D7 same slab vs a big enough arena -> subspan(5,3) verbatim");
    edges_t grow{5, -3};
    const uintlen_t old_end = grow.expand_valid_impl(2);
    check(old_end == 8 && grow.m_connections_length == -5,
          "D8 expand_valid_impl(2) returns the OLD end (8) and keeps the "
          "negative (implicit) sign");
  }

  // -- part E : the EDGE CHURN -- delete, re-add, honest reuse --------------
  {
    arena_t arena{};
    edges_t part_a{};
    arena.edge_list_push_back(part_a, 10, false);
    check(part_a.connection_count() == 1 && part_a.implicit_capacity() == 1 &&
              arena.connections_list.size() == 1 &&
              vals_eq(part_a.get_connections(arena),
                      std::array<uintlen_t, 1>{10}),
          "E1 push1: implicit pow2 slab of capacity 1, arena grows to 1");
    arena.edge_list_push_back(part_a, 20, false);
    check(part_a.connection_count() == 2 && part_a.implicit_capacity() == 2 &&
              arena.connections_list.size() == 3 &&
              vals_eq(part_a.get_connections(arena),
                      std::array<uintlen_t, 2>{10, 20}),
          "E2 push2: grown to capacity 2 (old 1-slot block freed), arena 3");
    arena.edge_list_push_back(part_a, 30, false);
    check(part_a.connection_count() == 3 && part_a.implicit_capacity() == 4 &&
              arena.connections_list.size() == 7 &&
              vals_eq(part_a.get_connections(arena),
                      std::array<uintlen_t, 3>{10, 20, 30}),
          "E3 push3: grown to capacity 4 (bit_ceil(3)), arena 7, the old "
          "2-slot block freed (mask 3)");
    arena.edge_list_push_back(part_a, 40, false);
    check(part_a.connection_count() == 4 && part_a.implicit_capacity() == 4 &&
              arena.connections_list.size() == 7 &&
              part_a.m_connections_begin_index == 3 &&
              part_a.m_connections_length == -4 &&
              vals_eq(part_a.get_connections(arena),
                      std::array<uintlen_t, 4>{10, 20, 30, 40}),
          "E4 push4 fits the capacity-4 slab: arena STILL 7 (no growth)");
    arena.edge_list_delete(part_a);
    check(arena.connections_list.size() == 7 &&
              arena.connections_free_list_mask == 7,
          "E5 edge_list_delete returns the 4-slot block to the free list; "
          "the arena does NOT shrink (size 7, mask 7)");
    edges_t part_b{};
    arena.edge_list_push_back(part_b, 100, false);
    check(arena.connections_list.size() == 7 &&
              arena.connections_free_list_mask == 6 &&
              part_b.connection_count() == 1 &&
              vals_eq(part_b.get_connections(arena),
                      std::array<uintlen_t, 1>{100}),
          "E6 re-add push1: the freed 1-slot block is RECYCLED (mask 7->6), "
          "arena still 7");
    arena.edge_list_push_back(part_b, 200, false);
    check(arena.connections_list.size() == 7 &&
              arena.connections_free_list_mask == 5 &&
              vals_eq(part_b.get_connections(arena),
                      std::array<uintlen_t, 2>{100, 200}),
          "E7 re-add push2: the freed 2-slot block recycled (mask -> 5)");
    arena.edge_list_push_back(part_b, 300, false);
    check(arena.connections_list.size() == 7 &&
              arena.connections_free_list_mask == 3 &&
              part_b.m_connections_begin_index == 3 &&
              vals_eq(part_b.get_connections(arena),
                      std::array<uintlen_t, 3>{100, 200, 300}),
          "E8 re-add push3: lands in the DELETED part's capacity-4 block "
          "(begin==3, exactly part A's slots)");
    arena.edge_list_push_back(part_b, 400, false);
    check(arena.connections_list.size() == 7 &&
              part_b.connection_count() == 4 &&
              vals_eq(part_b.get_connections(arena),
                      std::array<uintlen_t, 4>{100, 200, 300, 400}),
          "E9 the full re-add NEVER grew the arena: 8 pushes, still 7 slots");
    check(arena.connections_free_list_mask == 3,
          "E10 final free mask 3: the two superseded small blocks are the "
          "only free storage left");
    check(part_a.connection_count() == 0 &&
              part_a.m_connections_begin_index == 0 &&
              part_a.get_connections(arena).empty(),
          "E11 RESET pinned: edge_list_delete nulls the caller's "
          "descriptor -- no stale-slab aliasing after delete");
    check(replay::churn_cycle() == 1000007,
          "E12 the whole churn cycle replays at COMPILE TIME (static_assert "
          "twin)");
  }

  // -- part F : the arena's reserve / heuristic / clear faces ---------------
  {
    arena_t arena{};
    arena.edge_reserve_all(3);
    check(arena.get_expected_edges_per_node() == 3,
          "F1 edge_reserve_all / get_expected_edges_per_node roundtrip");
    arena.reserve_connections_list(20);
    check(arena.connections_list.capacity() >= 32 + 20,
          "F2 reserve_connections_list adds the +32 pad (>= 52)");
    edges_t null_edges{};
    arena.edge_list_delete(null_edges); // capacity-0 delete: must be a no-op
    arena.clear();
    check(std::span<const uintlen_t>(arena).size() == 0 &&
              arena.connections_free_list_mask == 0 &&
              arena.get_expected_edges_per_node() == 0,
          "F3 clear(): empty span, zero mask, heuristic reset");
  }

  // -- part G : the netlist build -------------------------------------------
  graph_t g{};
  std::array<id_t, 5> ids{};
  {
    g.make_nodes(std::span(ids), k_asleep, k_asleep);
    bool seq = g.node_count() == 5;
    for (uintlen_t i = 0; i < 5; ++i)
      seq = seq && ids[i].index() == i && bool(ids[i]);
    check(seq, "G1 make_nodes(span): 5 nodes, sequential ids 0..4");
    const bool e1 = g.make_edge(ids[0], ids[1]); // PWR feeds REG
    const bool e2 = g.make_edge(ids[1], ids[2]); // REG feeds MCU
    const bool e3 = g.make_edge(ids[1], ids[3]); // REG feeds SENS
    const bool e4 = g.make_edges(std::span(ids).subspan(2, 2),
                                 ids[4]); // MCU+SENS feed RF (fan-in)
    check(e1 && e2 && e3 && e4,
          "G2 make_edge x3 + the fan-in make_edges all succeed");
    const auto view = g.get_connections_view();
    bool needs_ok = true;
    needs_ok =
        needs_ok && vals_eq(g.dependency(ids[0], true).get_connections(view),
                            std::array<uintlen_t, 0>{});
    needs_ok =
        needs_ok && vals_eq(g.dependency(ids[1], true).get_connections(view),
                            std::array<uintlen_t, 1>{0});
    needs_ok =
        needs_ok && vals_eq(g.dependency(ids[2], true).get_connections(view),
                            std::array<uintlen_t, 1>{1});
    needs_ok =
        needs_ok && vals_eq(g.dependency(ids[3], true).get_connections(view),
                            std::array<uintlen_t, 1>{1});
    needs_ok =
        needs_ok && vals_eq(g.dependency(ids[4], true).get_connections(view),
                            std::array<uintlen_t, 2>{2, 3});
    check(needs_ok,
          "G3 forward slabs (NEEDS): PWR{} REG{PWR} MCU{REG} SENS{REG} "
          "RF{MCU,SENS}");
    bool feeds_ok = true;
    feeds_ok =
        feeds_ok && vals_eq(g.dependency(ids[0], false).get_connections(view),
                            std::array<uintlen_t, 1>{1});
    feeds_ok =
        feeds_ok && vals_eq(g.dependency(ids[1], false).get_connections(view),
                            std::array<uintlen_t, 2>{2, 3});
    feeds_ok =
        feeds_ok && vals_eq(g.dependency(ids[2], false).get_connections(view),
                            std::array<uintlen_t, 1>{4});
    feeds_ok =
        feeds_ok && vals_eq(g.dependency(ids[3], false).get_connections(view),
                            std::array<uintlen_t, 1>{4});
    feeds_ok =
        feeds_ok && vals_eq(g.dependency(ids[4], false).get_connections(view),
                            std::array<uintlen_t, 0>{});
    check(feeds_ok,
          "G4 backward slabs (FEEDS): PWR{REG} REG{MCU,SENS} MCU{RF} SENS{RF} "
          "RF{}");
    check(g.make_edge(ids[0], ids[0]) == false &&
              g.make_edge(ids[0], id_t(uintlen_t(9))) == false,
          "G5 self edges and out-of-bounds edges are rejected");
    const std::array<id_t, 1> oob{id_t(uintlen_t(5))};
    check(g.make_edges(std::span(oob), ids[0]) == false,
          "G6 the fan-in make_edges bounds-checks every id");
    check(g.is_inbounds(ids[4]) && !g.is_inbounds(id_t(uintlen_t(5))) &&
              !g.is_inbounds(id_t{}),
          "G7 is_inbounds: real id yes, oob id and the sentinel no");
    const auto seed = g.seed_all_nodes(flags_e::forward);
    check(seed.get<0>() == 1 && seed.get<1>() == 0 && seed.get<2>() == 0,
          "G8 seed_all_nodes(forward) == {1 forward seed, 0 backward, 0 "
          "invalid}");
    const std::string ignited_txt =
        to_std_string(g.dependency(ids[0], true)
                          .format_node_state_direct(g.get_connections_view()));
    check(ignited_txt == "current(unresolved),trigger(unresolved),active(-1),"
                         "needed(0),connections([])",
          "G12 the seeded node's debug string LEAKS the ACTIVE tag -1 (the "
          "gate latched to current: trigger==unresolved)");
    const bool cold_defuse = g.defuse_forward(ids[1]);
    const auto &reg_cold = g.dependency(ids[1], true);
    check(cold_defuse == false && reg_cold.active_connections == 0 &&
              reg_cold.current == assembly_state_e::unresolved &&
              reg_cold.trigger == assembly_state_e::placed,
          "G13 the GRAPH-level defuse_forward on a never-ignited node is "
          "rejected with the state untouched (the passive gate is in the "
          "kernel, not in the node-level defuse)");
    check(g.events_running() == false,
          "G9 events_running()==false right after seeding -- the queued "
          "event sits in the APPLY list; 'running' means mid-wave");
    const bool q = g.query_forward(ids[1]);
    const auto &reg_f = g.dependency(ids[1], true);
    check(q == false && reg_f.active_connections == 0 &&
              reg_f.current == assembly_state_e::unresolved &&
              reg_f.trigger == assembly_state_e::placed,
          "G10 query_forward on a blocked node: false, state untouched");
    check(g.get_connections_view().size() ==
              std::span<const uintlen_t>(g.m.m_connections_list).size(),
          "G11 get_connections_view() IS the whole backing arena (not per-node "
          "rows)");
  }

  // -- part H : the placement waves (the hand-simulated machine) ------------
  {
    std::vector<uintlen_t> wave_ids{};
    std::optional<graph_t::previous_states_t> sig{};
    std::string direct_txt{};
    uintlen_t midrun_fails = 0;
    // wave 1: PWR
    bool more = g.run_one_callback([&](auto &&rng) noexcept {
      for (auto id : rng)
        wave_ids.push_back(id.index());
      sig = g.passive_trigger(rng.size() ? rng[0] : id_t{});
      direct_txt = rng.size() ? to_std_string(g.dependency(rng[0], true)
                                                  .format_node_state_direct(
                                                      g.get_connections_view()))
                              : std::string{};
      for (auto id : rng)
        g.defuse_forward(id); // fresh defaults to resolved {4,4}
    });
    const auto &pwr_f = g.dependency(ids[0], true);
    const auto &reg_f2 = g.dependency(ids[1], true);
    check(more && vals_eq(std::span(wave_ids), std::array<uintlen_t, 1>{0}) &&
              pwr_f.current == assembly_state_e::failed &&
              pwr_f.trigger == assembly_state_e::failed &&
              pwr_f.active_connections == 0 && reg_f2.is_actively_triggered() &&
              reg_f2.active_connections == uintlen_t(-1) &&
              reg_f2.trigger == reg_f2.current,
          "H1 wave1 = [PWR]; after: PWR resolved {failed,failed} ac 0, REG "
          "ignited (tag -1, gate latched to current)");
    check(sig.has_value() && sig->id == ids[0] && sig->forward.has_value() &&
              *sig->forward == assembly_state_e::unresolved &&
              !sig->backward.has_value(),
          "H2 the wave signal: forward optional(unresolved) (the ignite-time "
          "gate), backward nullopt");
    check(direct_txt == "current(unresolved),trigger(unresolved),active(-2),"
                        "needed(0),connections([])",
          "H3 inside the wave callback the tag has ALREADY flipped to the "
          "PASSIVE -2 (run_resolution_queries passively-latches every applied "
          "id BEFORE the callback sees them; the active -1 was pinned in G12)");
    for (auto id : g.view_all_fail_ids(flags_e::forward)) {
      (void)id;
      ++midrun_fails;
    }
    check(midrun_fails == 4,
          "H4 mid-run fail view (forward preset): REG+MCU+SENS+RF = 4 "
          "(ignited-but-not-defused still counts as failed)");
    // wave 2: REG
    wave_ids.clear();
    more = g.run_one_callback([&](auto &&rng) noexcept {
      for (auto id : rng)
        wave_ids.push_back(id.index());
      for (auto id : rng)
        g.defuse_forward(id);
    });
    check(more && vals_eq(std::span(wave_ids), std::array<uintlen_t, 1>{1}),
          "H5 wave2 = [REG] (its only need was placed)");
    // wave 3: MCU + SENS (REG's backward slab order)
    wave_ids.clear();
    more = g.run_one_callback([&](auto &&rng) noexcept {
      for (auto id : rng)
        wave_ids.push_back(id.index());
      for (auto id : rng)
        g.defuse_forward(id);
    });
    check(more && vals_eq(std::span(wave_ids), std::array<uintlen_t, 2>{2, 3}),
          "H6 wave3 = [MCU,SENS] in edge-creation order (not [SENS,MCU])");
    // wave 4: RF
    wave_ids.clear();
    more = g.run_one_callback([&](auto &&rng) noexcept {
      for (auto id : rng)
        wave_ids.push_back(id.index());
      for (auto id : rng)
        g.defuse_forward(id);
    });
    check(more && vals_eq(std::span(wave_ids), std::array<uintlen_t, 1>{4}),
          "H7 wave4 = [RF] (both its needs were placed in wave 3)");
    // wave 5: the terminal EMPTY callback
    wave_ids.clear();
    more = g.run_one_callback([&](auto &&rng) noexcept {
      for (auto id : rng)
        wave_ids.push_back(id.index());
    });
    check(!more && wave_ids.empty(),
          "H8 wave5: the callback fires ONE more time with an EMPTY id view "
          "and the run returns false");
    const std::array<uintlen_t, 5> ac_ladder{0, 1, 1, 1, 2};
    bool final_ok = true;
    for (uintlen_t i = 0; i < 5; ++i) {
      const auto &f = g.dependency(ids[i], true);
      final_ok = final_ok && f.current == assembly_state_e::failed &&
                 f.trigger == assembly_state_e::failed &&
                 f.active_connections == ac_ladder[i];
    }
    check(final_ok,
          "H9 final forward states all resolved; the satisfied-count ladder "
          "is {PWR 0, REG 1, MCU 1, SENS 1, RF 2} (defuse rebuilds it)");
    bool unres_fwd = false, unres_both = true;
    for (uintlen_t i = 0; i < 5; ++i) {
      unres_fwd = unres_fwd || g.is_unresolved(ids[i], flags_e::forward);
      unres_both =
          unres_both && g.is_unresolved(ids[i], flags_e::bidirectional);
    }
    check(!unres_fwd && unres_both,
          "H10 forward resolution complete (no unresolved), but BIDIRECTIONAL "
          "still unresolved: the backward slots never ran");
    bool any_bad = false;
    for (uintlen_t i = 0; i < 5; ++i)
      any_bad = any_bad || g.is_unrecoverable(ids[i], flags_e::bidirectional) ||
                g.is_failed(ids[i], flags_e::forward);
    check(!any_bad, "H11 no unrecoverable and no failed node anywhere");
    uintlen_t final_fails = 0;
    for (auto id : g.view_all_fail_ids(flags_e::forward)) {
      (void)id;
      ++final_fails;
    }
    check(final_fails == 0, "H12 the final fail view is empty");
  }

  // -- part I : the revision round (churn protocol + the failure traps) -----
  {
    graph_t g2{};
    std::array<id_t, 5> ids2{};
    g2.make_nodes(std::span(ids2), k_asleep, k_asleep);
    (void)g2.make_edge(ids2[0], ids2[1]);
    (void)g2.make_edge(ids2[1], ids2[2]);
    (void)g2.make_edge(ids2[1], ids2[3]);
    (void)g2.make_edges(std::span(ids2).subspan(2, 2), ids2[4]);
    (void)g2.seed_all_nodes(flags_e::forward);
    uintlen_t calls = 0;
    const uintlen_t rest = g2.run_all_callback(10, [&](auto &&rng) noexcept {
      ++calls;
      for (auto id : rng)
        g2.defuse_forward(id);
    });
    check(rest == 6 && calls == 5,
          "I1 run_all_callback(10) eats the 4 waves, answers the REMAINING "
          "limit 6, and invoked the callback 5 times (the empty terminal "
          "wave included)");
  }
  {
    // the born-failed trap: make_node with a self-triggered space
    graph_t g3{};
    const id_t bad = g3.make_node(
        space_t{assembly_state_e::placed, assembly_state_e::placed}, k_asleep);
    const auto &bf = g3.dependency(bad, true);
    check(bf.current == assembly_state_e::failed &&
              bf.trigger == assembly_state_e::verified &&
              g3.is_unrecoverable(bad, flags_e::forward),
          "I2 TRAP: make_node({placed,placed}) births the forward slot "
          "FAILED {verified,failed} (make_node defuses, and defuse rejects a "
          "triggered fresh state)");
  }
  {
    // the late-revision trap: a fresh unresolved part feeding a RESOLVED one
    graph_t g4{};
    std::array<id_t, 2> ids4{};
    g4.make_nodes(std::span(ids4), k_asleep, k_asleep);
    (void)g4.make_edge(ids4[0], ids4[1]); // PWR feeds REG
    (void)g4.query_forward(ids4[0]);
    (void)g4.run_one_callback([&](auto &&rng) noexcept {
      for (auto id : rng)
        g4.defuse_forward(id);
    }); // wave: PWR resolved, REG ignited
    (void)g4.run_one_callback([&](auto &&rng) noexcept {
      for (auto id : rng)
        g4.defuse_forward(id);
    }); // wave: REG resolved
    check(!g4.is_unresolved(ids4[1], flags_e::forward),
          "I3 REG resolved forward before the revision");
    const id_t late = g4.make_node(k_asleep, k_asleep);
    const bool edge_ok = g4.make_edge(late, ids4[1]);
    const auto &rf = g4.dependency(ids4[1], true);
    check(!edge_ok && rf.current == assembly_state_e::failed &&
              rf.trigger == assembly_state_e::verified &&
              g4.is_unrecoverable(ids4[1], flags_e::bidirectional) &&
              g4.is_failed(ids4[1], flags_e::forward),
          "I4 the late edge FAILS and latches REG {verified,failed}: adding a "
          "dependency to a resolved part is the regression contract");
    check(!g4.is_unrecoverable(late, flags_e::bidirectional) &&
              g4.is_unresolved(late, flags_e::forward),
          "I5 the late part itself stays clean (unresolved, not unrecoverable) "
          "-- only the consumer latches");
    uintlen_t n_preset = 0, n_bare = 0;
    for (auto id : g4.view_all_fail_ids(flags_e::forward)) {
      (void)id;
      ++n_preset;
    }
    for (auto id : g4.view_all_fail_ids(flags_e::forward_bit)) {
      (void)id;
      ++n_bare;
    }
    check(n_preset == 2 && n_bare == 1,
          "I6 the fail view depends on the FLAG preset: forward (with "
          "unresolved_fail_bit) -> {REG, LATE} = 2; the bare forward_bit -> "
          "{REG} = 1");
  }
  {
    // duplicate edges are accepted and consistently counted
    graph_t g5{};
    std::array<id_t, 2> ids5{};
    g5.make_nodes(std::span(ids5), k_asleep, k_asleep);
    const bool d1 = g5.make_edge(ids5[0], ids5[1]);
    const bool d2 = g5.make_edge(ids5[0], ids5[1]);
    check(d1 && d2 && g5.dependency(ids5[1], true).connection_count() == 2 &&
              g5.dependency(ids5[0], false).connection_count() == 2,
          "I7 a duplicate edge is ACCEPTED: both slabs hold it twice (the "
          "needed count grows to 2 with it)");
  }

  // -- part J : accessors, views, reserve, clear -----------------------------
  {
    const auto oob = g.get_node(id_t(uintlen_t(9)));
    const auto cref_oob = g.get_node_cref(id_t(uintlen_t(9)));
    const auto n0 = g.get_node(ids[0]);
    check(!oob.has_value() && !cref_oob.has_value() && n0.has_value() &&
              n0->directions[0].current == assembly_state_e::failed &&
              n0->directions[1].trigger == assembly_state_e::placed,
          "J1 get_node/get_node_cref are bounds-checked (empty for oob, the "
          "full both-direction node for a real id)");
    const id_t sent{};
    check(g.query_forward(sent) == false && g.defuse_forward(sent) == false &&
              g.is_unrecoverable(sent) && g.is_failed(sent) &&
              g.is_unresolved(sent),
          "J2 the sentinel id: query/defuse answer false, the failure "
          "predicates answer TRUE (out-of-bounds = failed)");
    bool rows_ok = true;
    uintlen_t ri = 0;
    for (const auto row : g.get_range_index_view()) {
      if (ri == 1)
        rows_ok = rows_ok && vals_eq(row, std::array<uintlen_t, 2>{2, 3});
      if (ri == 4)
        rows_ok = rows_ok && row.empty();
      ++ri;
    }
    check(ri == 5 && rows_ok,
          "J3 get_range_index_view rows are the BACKWARD (feeds) slabs: row "
          "REG == [MCU,SENS], row RF == []");
    g.reserve(5, 5);
    check(g.m.m_nodes.capacity() >= 6 &&
              g.m.m_connections_list.connections_list.capacity() >=
                  32 + 2 * (5 + 5),
          "J4 reserve(5,5): nodes 1+n, the edge arena 32 + 2*(n+e) (edges are "
          "stored TWICE, bidirectionally)");
    g.clear();
    check(g.node_count() == 0 && g.get_connections_view().size() == 0 &&
              g.m.m_connections_list.connections_free_list_mask == 0,
          "J5 clear(): no nodes, empty arena span, zero free mask");
  }

  // -- part K : the string faces (ADL hook + the debug printers) ------------
  {
    graph_t g6{};
    std::array<id_t, 2> ids6{};
    g6.make_nodes(std::span(ids6), k_asleep, k_asleep);
    (void)g6.make_edge(ids6[0], ids6[1]);
    const auto txt_str = g6.format_node_state(ids6[1]);
    const auto txt = to_sv(txt_str);
    check(txt == "[id(1),forward:(current(unresolved),trigger(placed),"
                 "active(0),needed(1),connections([0])),backward:"
                 "(current(unresolved),trigger(placed),active(0),needed(0),"
                 "connections([]))]\n",
          "K1 format_node_state: the exact both-directions block, state "
          "NAMES via the ADL hook, the needs slab rendered [0]");
    const auto gs_str = g6.format_graph_state();
    const auto gs = to_sv(gs_str);
    check(count_sub(gs, "[id(") == 2 && count_sub(gs, "current(") == 4 &&
              gs.find("[id(1)") < gs.size(),
          "K2 format_graph_state: one block per node, two directions each");
    const auto dot_str = g6.format_graph_dot();
    const auto dot = to_sv(dot_str);
    check(dot.starts_with("digraph G {") && count_sub(dot, " -> ") == 1 &&
              count_sub(dot, "id:1") >= 1,
          "K3 format_graph_dot: the digraph head, the PWR->REG edge "
          "declaration, named id labels");
    const auto dd_str =
        g6.dependency(ids6[0], true).format_node_state_direct_dot();
    const auto dd = to_sv(dd_str);
    check(dd == "current:unresolved\ntrigger:placed\nactive:0\nneeded:0",
          "K4 format_node_state_direct_dot: the exact four-line label");
    enum class plain_e : uint8_t { z = 3 };
    check(state_to_str_impl_<version_t{}>(plain_e::z) == 3,
          "K5 the fallback face: an enum with no ADL hook formats as its raw "
          "underlying 3");
  }

  std::printf("RESULT: netlist %d/%d checks passed, %d failed\n",
              check_total() - check_fails(), check_total(), check_fails());
  return check_fails();
}

} // namespace netlist_demo

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_netlist(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return netlist_demo::run_netlist();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_NETLIST_FILE_
