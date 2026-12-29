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
SOFTWARE.*/

// s115_bdeps_rdeps_state.hpp -- THE BDEPS/RDEPS STATE ROUND : the
// connection-list arena + slab recycling kernel of bdeps_query.hpp ( the
// node id value type , the base_edges_ids_t encoding faces -- capacity
// fields vs the implicit pow2 -- and the free-list bucket recycling of
// base_edge_connections_list_t ) plus the unsafe uni dependency graph of
// rdeps_query.hpp ( node recycling + state masks ) -- the 38 worklist
// faces are all public members , every one is called DIRECTLY :
// ( s115a ) the id value type -- the ctors ( 51 / 53 ) , operator bool ,
//   index + the format pv fn against the sentinel arithmetic ;
// ( s115b ) the edges encoding -- connection_index_ids / expand_valid /
//   emplace_back and the four capacity faces vs the hand mirror ,
//   get_connections over a backing list ( the junk faces : n+1..n+4 past
//   the end , the huge bit , the count overshoot , the empty span ) ;
// ( s115c ) the free-list push/pop faces direct -- round trips , the LIFO
//   bucket , the negative ( capacity-field ) encoding , the mask<->head
//   invariant ;
// ( s115d ) the kernel directed -- edge_list_expand 's grow + copy
//   preservation , edge_list_delete 's buckets , the same-size recycle
//   with no list growth , reserve_edge_list_impl 's implicit + field
//   faces , reserve_connections_list 's 32-floor , the per-node knob ;
// ( s115e ) the randomized arena vs the mirror -- pushes / expands /
//   deletes over random edge sequences , the live slabs order-exact ,
//   capacity >= count , disjoint live spans , the full drain ;
// ( s115f ) the unsafe graph vs the plain Kahn mirror -- reserve_impl +
//   make_nodes_impl + edge_reserve_impl + make_edge_impl direct , the
//   dependency / dependency_base ( mut + const ) in-degree mirror , the
//   prefetch faces ( no observable churn ) , get_node / get_node_cref /
//   node_size_limit / get_connections_view , seed_all_nodes +
//   run_all_callback with defuse_resolution(id,true) direct in the
//   callback , the waves order-exact , the full drain + the LIFO slot
//   recycling ;
// ( s115g ) the state masks + the wave faces -- ready / active / passive /
//   sentinel at the checkpoints , events_running idle vs live ,
//   run_resolution_queries direct + run_one_callback , the yield re-queue
//   micro chain ( defuse_resolution(id,false) ) , the strand + the manual
//   defuse + the fail view vs the mirror ;
// ( s115h ) the format faces -- format_node_state / _dot parsed ( id ,
//   state , in_degree ) against the mirror at the ready / active / freed
//   checkpoints ( skipped under ubsan -- the lib 's constexpr format
//   machinery does not compile there ) ;
// ( s115i ) the degenerate board -- the empty graph , the duplicate edges
//   micro ( degree 2 + the double slab entry ) , the self-loop face on
//   the safe variant ( the unsafe base asserts it away -- the 7f85367
//   ruling , an assert is never fed ) , the 2-cycle taint ( nothing
//   fires , the fail view is the whole board ) .
// NB : edge_list_push_back 's in-place promote face ( a full field block
// with a pow2-1 count ) PREPENDS its value -- algo.json 's contract :
// " rows are unordered sets , so the front-insert order change is legal "
// . no heuristic is needed to feed it : the free-list pops can hand the
// push arm EXPLICIT rows all by themselves ( the s115e storm hit it at
// seed 7 ) -- the s115e mirror therefore re-derives the whole growth
// policy ( the geometric expand , the explicit fields , the free-list
// recycle , the promote prepend ) so the row differentials stay
// order-exact .
// NB2 : the two always-true / always-false self-contradictory checks are
// now real differentials -- id-bool-index ( bool(none) || !bool(five) )
// and rdeps-events-running-live ( events_running iff the wave is
// non-empty -- the run 's final quiescent wave is the empty one ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s115_bdeps_rdeps_state_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s115_bdeps_rdeps_state_FILE_

#include "../../../bdeps_query.hpp"
#include "../../../rdeps_query.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s115_bdeps_rdeps_state(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s115]\n");
  using rid_t = base_node_id_t<pi_version_v>;
  using edge_ids_t = base_edges_ids_t<pi_version_v>;
  using arena_t = base_edge_connections_list_t<pi_version_v>;
  using rgraph_t = basic_unsafe_uni_dependency_graph_base_t<pi_version_v>;
  using dep_base_t = uni_dependency_node_base_t<pi_version_v>;

  // ( s115a ) the node id value type : the ctors , operator bool , index ,
  // the format pv fn -- the sentinel arithmetic
  {
    const rid_t none{};
    const rid_t five{uintlen_t(5)};
    if (none.index() != rid_t::sentinel_v || none.index() != uintlen_t(-1))
      fail("id-default-sentinel", seed);
    if (bool(none) || !bool(five) || five.index() != 5)
      fail("id-bool-index", seed);
    if (five.basic_format_specs_formatted_pv_fn_(0) != 5 ||
        none.basic_format_specs_formatted_pv_fn_(0) != rid_t::sentinel_v)
      fail("id-pv-fn", seed);
    g_checks += 3;
  }

  // ( s115b ) the base_edges_ids_t encoding faces vs the hand mirror
  {
    auto mk = [](intlen_t b, intlen_t l) noexcept {
      edge_ids_t e{};
      e.m_connections_begin_index = b;
      e.m_connections_length = l;
      return e;
    };
    // the span arithmetic : | begin | + | length |
    {
      const edge_ids_t e = mk(2, 3);
      if (e.connection_count() != 3)
        fail("count-positive", seed);
      const auto cir = e.connection_index_ids();
      if (cir.i != 2 || cir.n != 3)
        fail("cir-positive", seed);
      const edge_ids_t en = mk(-7, 2);
      if (en.connection_index_ids().i != 7 || en.connection_index_ids().n != 2)
        fail("cir-field-begin", seed);
      const edge_ids_t el = mk(5, -4);
      if (el.connection_count() != 4 || el.connection_index_ids().i != 5 ||
          el.connection_index_ids().n != 4)
        fail("cir-implicit-length", seed);
      g_checks += 3;
    }
    // the expand faces : the return is the old ending , the length keeps
    // its sign
    {
      edge_ids_t e = mk(5, 2);
      if (e.expand_valid_impl(3) != 7 || e.connection_count() != 5 ||
          e.m_connections_length != 5)
        fail("expand-positive", seed);
      edge_ids_t q = mk(5, -4);
      if (q.expand_valid_impl(2) != 9 || q.connection_count() != 6 ||
          q.m_connections_length != -6)
        fail("expand-implicit", seed);
      edge_ids_t r = mk(3, 4);
      if (r.emplace_back_valid_impl() != 7 || r.connection_count() != 5)
        fail("emplace-back", seed);
      g_checks += 3;
    }
    // the capacity faces : the field encoding vs the implicit pow2
    {
      const edge_ids_t g_ = mk(-7, 2);
      if (!g_.has_capacity_field() || g_.capacity_field_index() != 6 ||
          g_.has_implicit_capacity())
        fail("capacity-field-faces", seed);
      if (mk(7, 3).has_capacity_field())
        fail("no-field-positive-begin", seed);
      if (mk(0, 3).has_implicit_capacity())
        fail("no-implicit-positive-length", seed);
      if (!edge_ids_t{}.has_implicit_capacity() ||
          edge_ids_t{}.implicit_capacity() != 0)
        fail("implicit-empty", seed);
      if (mk(0, -5).implicit_capacity() != 8 ||
          mk(0, -4).implicit_capacity() != 4 ||
          mk(0, -1).implicit_capacity() != 1)
        fail("implicit-pow2", seed);
      g_checks += 4;
    }
    // get_connections over a backing list : the slice + the junk menu
    {
      std::vector<uintlen_t> backing{10, 11, 12, 13, 14, 15};
      const std::span<const uintlen_t> view(backing.data(), backing.size());
      const edge_ids_t in = mk(1, 2);
      auto got = in.get_connections(view);
      if (got.size() != 2 || got[0] != 11 || got[1] != 12)
        fail("slice-in-range", seed);
      const edge_ids_t fit = mk(intlen_t(backing.size() - 2), 2);
      auto got2 = fit.get_connections(view);
      if (got2.size() != 2 || got2[0] != 14 || got2[1] != 15)
        fail("slice-exact-fit", seed);
      // the junk menu : the past-the-end begins ( n+1 .. n+4 ) , the
      // huge bit , the count overshoot , the empty span -- all clip to
      // nothing ( the has_inside containment rule owns the junk )
      const edge_ids_t j1 = mk(intlen_t(backing.size() + 1), 2);
      const edge_ids_t j2 = mk(intlen_t(backing.size() + 4), 1);
      const edge_ids_t j3 = mk(intlen_t(uintlen_t(1) << 62), 1);
      const edge_ids_t j4 = mk(2, intlen_t(backing.size()));
      const edge_ids_t j5 = mk(3, 0);
      if (!j1.get_connections(view).empty() ||
          !j2.get_connections(view).empty() ||
          !j3.get_connections(view).empty() ||
          !j4.get_connections(view).empty() ||
          !j5.get_connections(view).empty())
        fail("slice-junk", seed);
      g_checks += 6;
    }
  }

  // ( s115c ) the free-list faces direct : round trips , the LIFO bucket ,
  // the negative ( capacity-field ) encoding , the head<->mask invariant
  {
    arena_t a{};
    a.connections_list.resize(16);
    // the positive face : push 5 at bucket 2 , pop hands 5 back , the
    // head + the mask bit restored
    a.connections_free_list_push_impl(2, intlen_t(5));
    if (a.connections_free_list_heads[2] != 6 ||
        !(a.connections_free_list_mask & (uintlen_t(1) << 2)) ||
        a.connections_list[5] != 0)
      fail("fl-push-positive", seed);
    if (a.connections_free_list_pop_impl(2) != 5 ||
        a.connections_free_list_heads[2] != 0 ||
        (a.connections_free_list_mask & (uintlen_t(1) << 2)))
      fail("fl-pop-positive", seed);
    g_checks += 2;
    // the LIFO face : two pushes one bucket , the pops come back reversed
    a.connections_free_list_push_impl(1, intlen_t(2));
    a.connections_free_list_push_impl(1, intlen_t(6));
    if (a.connections_free_list_pop_impl(1) != 6 ||
        a.connections_free_list_pop_impl(1) != 2 ||
        a.connections_free_list_heads[1] != 0 ||
        a.connections_free_list_mask != 0)
      fail("fl-lifo-bucket", seed);
    g_checks++;
    // the negative face : the link rides the slot AFTER the field slot ,
    // pop hands the negative index back
    a.connections_free_list_push_impl(3, intlen_t(-4));
    if (a.connections_free_list_heads[3] != -4 || a.connections_list[4] != 0 ||
        !(a.connections_free_list_mask & (uintlen_t(1) << 3)))
      fail("fl-push-negative", seed);
    if (a.connections_free_list_pop_impl(3) != -4 ||
        a.connections_free_list_heads[3] != 0 ||
        (a.connections_free_list_mask & (uintlen_t(1) << 3)))
      fail("fl-pop-negative", seed);
    g_checks += 2;
    // the invariant sweep : a set bit iff a nonzero head
    for (uintlen_t b = 0; b < a.connections_free_list_heads.size(); ++b)
      if (!!(a.connections_free_list_mask >> b & 1) !=
          (a.connections_free_list_heads[b] != 0))
        fail("fl-mask-head-invariant", seed);
    g_checks++;
  }

  // ( s115d ) the kernel directed : the reserves , the grow + copy , the
  // buckets , the same-size recycle
  {
    // the reserve faces : the 32-floor + the per-node knob
    {
      arena_t a{};
      a.reserve_connections_list(9);
      if (a.connections_list.capacity() < 32 + 9)
        fail("reserve-connections-floor", seed);
      a.edge_reserve_all(5);
      if (a.get_expected_edges_per_node() != 5)
        fail("expected-per-node-knob", seed);
      g_checks += 2;
    }
    // reserve_edge_list_impl 's faces : the implicit fresh block + the
    // field block ( the capacity rides the slot before the data )
    {
      arena_t a{};
      edge_ids_t node{};
      bool implicit_field = true;
      a.reserve_edge_list_impl(node, 3, implicit_field);
      if (!implicit_field || node.m_connections_begin_index != 0 ||
          node.m_connections_length != 0 || a.connections_list.size() != 3)
        fail("rer-implicit-fresh", seed);
      g_checks++;
      edge_ids_t node2{};
      bool imp2 = false;
      a.reserve_edge_list_impl(node2, 4, imp2);
      if (imp2 || !node2.has_capacity_field() ||
          node2.capacity_field_index() != 3 || a.connections_list[3] != 4 ||
          a.connections_list.size() != 8)
        fail("rer-field-block", seed);
      if (node2.expand_valid_impl(2) != 4 || node2.connection_count() != 2 ||
          node2
                  .get_connections(std::span<const uintlen_t>(
                      a.connections_list.data(), a.connections_list.size()))
                  .data() != a.connections_list.data() + 4 ||
          node2.get_capacity(std::span<const uintlen_t>(
              a.connections_list.data(), a.connections_list.size())) != 4)
        fail("rer-field-data", seed);
      g_checks += 2;
    }
    // edge_list_expand 's micro : 1 -> 2 with the copy preserved , then
    // edge_list_delete fills the buckets , then the same sizes recycle
    // with no list growth
    {
      arena_t a{};
      edge_ids_t node{};
      const uintlen_t r1 = a.edge_list_expand(node, 1);
      if (r1 != 0 || node.connection_count() != 1 ||
          node.get_capacity(std::span<const uintlen_t>(
              a.connections_list.data(), a.connections_list.size())) != 1)
        fail("expand-first", seed);
      a.connections_list[r1] = 7;
      const uintlen_t r2 = a.edge_list_expand(node, 1);
      a.connections_list[r2] = 9;
      const auto got = node.get_connections(std::span<const uintlen_t>(
          a.connections_list.data(), a.connections_list.size()));
      if (r2 != 2 || got.size() != 2 || got[0] != 7 || got[1] != 9)
        fail("expand-grow-copy", seed);
      g_checks += 2;
      // the delete : the node resets , the block lands in the buckets
      a.edge_list_delete(node);
      if (node.connection_count() != 0 || node.m_connections_begin_index != 0 ||
          node.m_connections_length != 0 || a.connections_list.size() != 3 ||
          !a.connections_free_list_mask)
        fail("delete-frees-buckets", seed);
      g_checks++;
      // the recycle : the same-size pops hand the very slots back , the
      // list never grows
      uintlen_t cap2 = 2;
      if (a.allocate_connections(cap2, true) != 1 ||
          a.connections_list.size() != 3)
        fail("recycle-same-size", seed);
      uintlen_t cap1 = 1;
      if (a.allocate_connections(cap1, true) != 0 ||
          a.connections_list.size() != 3 || a.connections_free_list_mask)
        fail("recycle-bucket0", seed);
      g_checks++;
    }
  }

  // ( s115e ) the randomized arena vs the mirror : pushes / expands /
  // deletes over random edge sequences -- the mirror re-derives the
  // whole growth policy in plain C++ ( the geometric expand , the
  // explicit capacity fields , the free-list recycle , and the documented
  // in-place promote face -- algo.json : " rows are unordered sets , so
  // the front-insert order change is legal " ) . the pops can hand the
  // push arm EXPLICIT rows without any heuristic -- the promote face IS
  // fed here ( the old banner NB was wrong about that ) , so the mirror
  // models the promote 's front-insert to keep the row differentials
  // order-exact
  {
    // the arena mirror ( re-derived from bdeps_query.hpp )
    struct mir_arena_t {
      std::vector<uintlen_t> ls{};      // the physical slot array
      uintlen_t mask{};                 // the free-list bucket mask
      uintlen_t expected{};             // the growth heuristic
      std::array<intlen_t, 64> heads{}; // the free-list bucket heads
      struct row_t {
        intlen_t begin{};
        intlen_t length{};
      };
      std::vector<row_t> rows{};
      static uintlen_t icount(intlen_t l) noexcept {
        return uintlen_t(std::max(l, -l));
      }
      static uintlen_t irow(intlen_t b) noexcept {
        return uintlen_t(std::max(b, -b));
      }
      uintlen_t count(uintlen_t r) const noexcept {
        return icount(rows[r].length);
      }
      uintlen_t row_i(uintlen_t r) const noexcept {
        return irow(rows[r].begin);
      }
      uintlen_t get_capacity(uintlen_t r) const noexcept {
        const row_t &d = rows[r];
        if (d.length <= 0)
          return d.length ? uintlen_t(std::bit_ceil(uintlen_t(-d.length)))
                          : uintlen_t();
        const uintlen_t fidx = uintlen_t(~d.begin);
        if (fidx < ls.size())
          return ls[size_t(fidx)];
        return icount(d.length);
      }
      std::vector<uintlen_t> row_data(uintlen_t r) const noexcept {
        const uintlen_t i = row_i(r), n = count(r);
        return {ls.begin() + intlen_t(i), ls.begin() + intlen_t(i + n)};
      }
      intlen_t pop_free(uintlen_t f) noexcept {
        intlen_t index = heads[f];
        if (0 < index)
          index--;
        intlen_t old = intlen_t(ls[size_t(uintlen_t(std::max(index, -index)))]);
        heads[f] = old;
        mask = old ? mask : (mask & ~(uintlen_t(1) << f));
        return index;
      }
      void push_free(uintlen_t f, intlen_t index) noexcept {
        intlen_t old = heads[f];
        ls[size_t(uintlen_t(std::max(index, -index)))] = uintlen_t(old);
        heads[f] = index < 0 ? index : index + 1;
        mask |= uintlen_t(1) << f;
      }
      void deallocate(intlen_t index, uintlen_t capacity) noexcept {
        if (index < 0) {
          index = ~index;
          capacity++;
        }
        if (!capacity)
          return;
        const uintlen_t cap_floor = std::bit_floor(capacity);
        const uintlen_t f = uintlen_t(std::bit_width(cap_floor) - 1);
        if (cap_floor != capacity) {
          ls[size_t(uintlen_t(index))] = --capacity;
          index = ~index;
        }
        push_free(f, index);
      }
      intlen_t allocate(uintlen_t &capacity, bool implicit_field) noexcept {
        const uintlen_t exact_cap =
            capacity + (implicit_field ? uintlen_t() : uintlen_t(1));
        const uintlen_t cap_ceil = uintlen_t(std::bit_ceil(exact_cap));
        intlen_t index{};
        if (mask < cap_ceil) { // the fresh append
          const uintlen_t uindex = ls.size();
          ls.resize(size_t(uindex + exact_cap));
          index = intlen_t(uindex);
          if (!implicit_field) {
            ls[size_t(uintlen_t(index))] = capacity;
            return ~index;
          }
        } else { // the free-list pop
          const uintlen_t f =
              uintlen_t(std::countr_zero(mask & ~(cap_ceil - 1)));
          index = pop_free(f);
          if (index < 0) {
            capacity = ls[size_t(uintlen_t(~index))];
            return index;
          }
          capacity = uintlen_t(1) << f;
        }
        if (implicit_field && exact_cap == capacity)
          return index;
        ls[size_t(uintlen_t(index))] = --capacity;
        return ~index;
      }
      uintlen_t expand_valid(uintlen_t r, uintlen_t c) noexcept {
        row_t &d = rows[r];
        const uintlen_t i = row_i(r) + count(r);
        d.length = intlen_t(bit_branchless_teranary<intlen_t>(
            d.length < 0, d.length - intlen_t(c), d.length + intlen_t(c)));
        return i;
      }
      void reserve_edge_list_impl(uintlen_t r, uintlen_t &new_capacity,
                                  bool &implicit_field) noexcept {
        const row_t old_d = rows[r];
        const uintlen_t old_capacity = get_capacity(r);
        if (new_capacity <= old_capacity) {
          implicit_field = false;
          return;
        }
        const uintlen_t prefer_cap = new_capacity;
        rows[r].begin = allocate(new_capacity, implicit_field);
        rows[r].length = 0;
        const uintlen_t oi = irow(old_d.begin), on = icount(old_d.length);
        for (uintlen_t k = 0; k < on; ++k)
          ls[size_t(expand_valid(r, 1))] = ls[size_t(oi + k)];
        implicit_field &= prefer_cap == new_capacity;
        deallocate(old_d.begin, old_capacity);
      }
      uintlen_t edge_list_expand(uintlen_t r, uintlen_t add,
                                 bool force = false) noexcept {
        const row_t &d = rows[r];
        const uintlen_t count_sz = icount(d.length);
        const uintlen_t cap = get_capacity(r);
        if (cap >= count_sz + add && !force)
          return expand_valid(r, add);
        uintlen_t geo_cap = uintlen_t(std::bit_ceil(count_sz + add));
        uintlen_t extra_later = std::max(expected, geo_cap);
        bool implicit_field = geo_cap == extra_later;
        reserve_edge_list_impl(r, extra_later, implicit_field);
        const uintlen_t rr = expand_valid(r, add);
        if (implicit_field)
          rows[r].length = -rows[r].length;
        return rr;
      }
      void edge_list_delete(uintlen_t r) noexcept {
        const uintlen_t old_cap = get_capacity(r);
        deallocate(rows[r].begin, old_cap);
        rows[r].begin = intlen_t{}; // the exchange-zero face
        rows[r].length = intlen_t{};
      }
      void edge_list_push_back(uintlen_t r, uintlen_t val,
                               bool force = false) noexcept {
        const uintlen_t count_sz = count(r);
        uintlen_t push_i{};
        if (!(rows[r].length <= 0) && get_capacity(r) == count_sz &&
            std::has_single_bit(count_sz + 1) && !force) {
          // the in-place promote : the field slot becomes data[0] , the
          // pushed value lands at the row 's FRONT ( documented )
          rows[r].begin = ~rows[r].begin;
          (void)expand_valid(r, 1);
          rows[r].length = -rows[r].length;
          push_i = row_i(r);
        } else {
          push_i = edge_list_expand(r, 1, force);
        }
        ls[size_t(push_i)] = val;
      }
    };
    arena_t a{};
    mir_arena_t ma{};
    std::vector<edge_ids_t> nodes{};
    std::vector<uint8_t> live{};
    uintlen_t marker = 0x100;
    const auto slab = [&a](const edge_ids_t &e) noexcept {
      return e.get_connections(std::span<const uintlen_t>(
          a.connections_list.data(), a.connections_list.size()));
    };
    const auto cap_of = [&a](const edge_ids_t &e) noexcept {
      return e.get_capacity(std::span<const uintlen_t>(
          a.connections_list.data(), a.connections_list.size()));
    };
    const uintlen_t T = uintlen_t(24 + g_div.mod(rng(), 40, seed));
    for (uintlen_t t = 0; t < T; ++t) {
      uintlen_t live_count = 0;
      for (uintlen_t i = 0; i < live.size(); ++i)
        live_count += live[i];
      const uintlen_t op =
          live_count ? uintlen_t(g_div.mod(rng(), 6, seed)) : uintlen_t(0);
      if (op == 0) { // a fresh node + its first push
        nodes.emplace_back(edge_ids_t{});
        live.push_back(1);
        ma.rows.resize(ma.rows.size() + 1);
        a.edge_list_push_back(nodes.back(), ++marker);
        ma.edge_list_push_back(uintlen_t(ma.rows.size() - 1), marker);
        continue;
      }
      uintlen_t pick = uintlen_t(g_div.mod(rng(), live_count, seed));
      uintlen_t j = 0, seen = 0;
      for (uintlen_t i = 0; i < live.size(); ++i)
        if (live[i] && seen++ == pick) {
          j = i;
          break;
        }
      if (op <= 2) { // a push , sometimes forced through the realloc path
        const bool force = g_div.mod(rng(), 2, seed) != 0;
        a.edge_list_push_back(nodes[j], ++marker, force);
        ma.edge_list_push_back(j, marker, force);
      } else if (op <= 4) { // an expand : the caller fills the fresh slots
        const uintlen_t k = uintlen_t(1 + g_div.mod(rng(), 4, seed));
        const uintlen_t r = a.edge_list_expand(nodes[j], k);
        const uintlen_t rm = ma.edge_list_expand(j, k);
        if (r != rm)
          fail("arena-expand-return", seed);
        for (uintlen_t u = 0; u < k; ++u) {
          a.connections_list[r + u] = ++marker;
          ma.ls[size_t(rm + u)] = marker;
        }
      } else { // a delete : the block goes back to the buckets
        a.edge_list_delete(nodes[j]);
        ma.edge_list_delete(j);
        live[j] = 0;
      }
      // the invariant sweep : the mirror 's rows order-exact vs the lib
      // slabs , the capacity differential , disjoint live spans , the
      // head-iff-mask + the free-state differential
      bool span_ok = true, cap_ok = true, mask_ok = true;
      for (uintlen_t i = 0; i < nodes.size(); ++i) {
        if (live[i]) {
          const auto got = slab(nodes[i]);
          const auto mr = ma.row_data(i);
          span_ok &= got.size() == mr.size();
          for (size_t u = 0; span_ok && u < got.size(); ++u)
            span_ok &= got[u] == mr[size_t(u)];
          cap_ok &= cap_of(nodes[i]) == ma.get_capacity(i) &&
                    cap_of(nodes[i]) >= mr.size();
        } else {
          span_ok &= slab(nodes[i]).empty() && ma.row_data(i).empty();
        }
      }
      std::vector<std::pair<uintlen_t, uintlen_t>> spans{};
      for (uintlen_t i = 0; i < nodes.size(); ++i)
        if (live[i]) {
          const auto cir = nodes[i].connection_index_ids();
          spans.emplace_back(cir.i, cir.i + cir.n);
        }
      std::ranges::sort(spans);
      for (size_t s = 1; s < spans.size(); ++s)
        if (spans[s - 1].second > spans[s].first)
          span_ok = false;
      for (uintlen_t b = 0; b < a.connections_free_list_heads.size(); ++b)
        mask_ok &= !!(a.connections_free_list_mask >> b & 1) ==
                   (a.connections_free_list_heads[b] != 0);
      mask_ok &= a.connections_free_list_mask == ma.mask &&
                 a.connections_list.size() == ma.ls.size();
      if (!span_ok)
        fail("arena-span-invariants", seed);
      if (!cap_ok)
        fail("arena-capacity-contract", seed);
      if (!mask_ok)
        fail("arena-mask-head-invariant", seed);
      g_checks += 3;
    }
    // the full drain : every live block deleted , every span empty -- the
    // mirror dies with the block ( the delete resets both )
    for (uintlen_t i = 0; i < nodes.size(); ++i)
      if (live[i]) {
        a.edge_list_delete(nodes[i]);
        ma.edge_list_delete(i);
        live[i] = 0;
      }
    bool drained = true;
    for (uintlen_t i = 0; i < nodes.size(); ++i)
      drained &= slab(nodes[i]).empty() && ma.row_data(i).empty();
    if (!drained)
      fail("arena-full-drain", seed);
    g_checks++;
  }

  // ( s115f ) the unsafe graph vs the plain Kahn mirror : the whole face
  {
    const uintlen_t n_r = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    const auto succs_r = make_acyclic_graph(rng, seed, n_r, 3, 6);
    rgraph_t gr{};
    gr.reserve_impl(n_r, 4 * n_r + 8);
    const rid_t first = gr.make_nodes_impl(n_r);
    if (first.index() != 0 || gr.node_size_limit() != n_r)
      fail("rdeps-make-nodes", seed);
    std::vector<rid_t> ids(n_r);
    for (uintlen_t v = 0; v < n_r; ++v)
      ids[v] = rid_t(first.index() + v);
    std::vector<std::vector<uintlen_t>> rows(n_r);
    std::vector<uintlen_t> deg(n_r, 0);
    for (uintlen_t u = 0; u < n_r; ++u)
      for (uintlen_t v : succs_r[u]) {
        gr.edge_reserve_impl(1);
        gr.make_edge_impl(ids[u], ids[v], 0);
        rows[u].push_back(v);
        deg[v]++;
      }
    // the in-degree mirror through six faces ( mut + const + node copies )
    {
      const rgraph_t &cgr = gr;
      bool ok = true;
      for (uintlen_t v = 0; v < n_r; ++v) {
        ok &= gr.dependency(ids[v]).in_degree() == deg[v];
        ok &= cgr.dependency(ids[v]).in_degree() == deg[v];
        ok &= gr.dependency_base(ids[v]).in_degree() == deg[v];
        ok &= cgr.dependency_base(ids[v]).in_degree() == deg[v];
        ok &= gr.get_node(ids[v]).in_degree() == deg[v];
        ok &= gr.get_node_cref(ids[v]).in_degree() == deg[v];
        ok &= gr.get_node(ids[v]).state() == dep_base_t::ready_v;
      }
      if (!ok)
        fail("rdeps-in-degree-mirror", seed);
      g_checks++;
    }
    // the prefetch faces : no observable churn
    {
      bool ok = true;
      for (uintlen_t v = 0; v < n_r; ++v) {
        gr.prefetch_dependency(ids[v]);
        gr.prefetch_dependency_base(ids[v]);
        ok &= gr.get_node_cref(ids[v]).in_degree() == deg[v] &&
              gr.get_node_cref(ids[v]).state() == dep_base_t::ready_v;
      }
      if (!ok)
        fail("rdeps-prefetch-churn", seed);
      g_checks++;
    }
    // the slab mirror through get_connections_view
    {
      const auto view = gr.get_connections_view();
      bool ok = true;
      for (uintlen_t u = 0; u < n_r; ++u) {
        const auto got = gr.get_node_cref(ids[u]).get_connections(view);
        ok &= got.size() == rows[u].size();
        for (size_t k = 0; ok && k < got.size(); ++k)
          ok &= got[k] == rows[u][k];
      }
      if (!ok)
        fail("rdeps-slab-mirror", seed);
      g_checks++;
    }
    // the plain Kahn mirror ( independent of the lib )
    std::vector<uintlen_t> queue{};
    for (uintlen_t v = 0; v < n_r; ++v)
      if (!deg[v])
        queue.push_back(v);
    std::vector<std::vector<uintlen_t>> waves{};
    {
      auto d = deg;
      auto q = queue;
      std::vector<uint8_t> done(n_r, 0);
      while (!q.empty()) {
        waves.push_back(q);
        std::vector<uintlen_t> next{};
        for (uintlen_t id : q) {
          done[id] = 1;
          for (uintlen_t dv : rows[id])
            if (!done[dv] && d[dv] && !--d[dv])
              next.push_back(dv);
        }
        q = next;
      }
    }
    // the run : the seeds + run_all_callback with defuse_resolution
    // direct in the callback
    if (gr.seed_all_nodes() != queue.size())
      fail("rdeps-seed-count", seed);
    g_checks++;
    std::vector<std::vector<uintlen_t>> got_waves{};
    const uintlen_t limit = n_r + 5;
    const uintlen_t rest = gr.run_all_callback(limit, [&](auto &&w) noexcept {
      got_waves.emplace_back();
      for (rid_t id : w) {
        got_waves.back().push_back(id.index());
        gr.defuse_resolution(id, true);
      }
      // the real differential : the wave is live iff it is non-empty
      // ( the run 's final quiescent wave is the empty one -- the
      // wave-mirror check below expects it )
      if (gr.events_running() != !got_waves.back().empty())
        fail("rdeps-events-running-live", seed);
    });
    if (rest != limit - uintlen_t(waves.size()))
      fail("rdeps-wave-count", seed);
    {
      bool ok =
          got_waves.size() == waves.size() + 1 && got_waves.back().empty();
      for (size_t w = 0; ok && w < waves.size(); ++w)
        ok &= got_waves[w] == waves[w];
      if (!ok)
        fail("rdeps-wave-mirror", seed);
    }
    g_checks += 2;
    // the full drain : node_count 0 , the fail view empty , quiescent
    if (gr.node_count() != 0 || gr.node_size_limit() != n_r ||
        gr.events_running() || gr.m.m_free_list.size() != n_r)
      fail("rdeps-full-drain", seed);
    {
      uintlen_t fails = 0;
      for (MJZ_MAYBE_UNUSED rid_t id : gr.view_all_fail_ids())
        fails++;
      if (fails)
        fail("rdeps-drain-fail-view", seed);
    }
    g_checks += 2;
    // the recycling : the freed slots come back LIFO -- the reverse of
    // the completion order
    {
      std::vector<uintlen_t> flat{};
      for (const auto &w : got_waves)
        for (uintlen_t v : w)
          flat.push_back(v);
      std::vector<uintlen_t> want_pop(flat.rbegin(), flat.rend());
      std::vector<uintlen_t> got_pop{};
      for (uintlen_t k = 0; k < flat.size(); ++k)
        got_pop.push_back(gr.make_node().index());
      if (got_pop != want_pop || gr.node_count() != n_r)
        fail("rdeps-recycle-lifo", seed);
      g_checks++;
    }
  }

  // ( s115g ) the state masks + the wave faces : run_resolution_queries
  // direct , run_one_callback , the yield re-queue , the strand
  {
    // the micro chain 0 -> 1 -> 2 : yield 0 twice , free it once
    rgraph_t gr{};
    const rid_t base = gr.make_nodes_impl(3);
    std::vector<rid_t> ch{rid_t(base.index()), rid_t(base.index() + 1),
                          rid_t(base.index() + 2)};
    gr.edge_reserve_impl(1);
    gr.make_edge_impl(ch[0], ch[1], 0);
    gr.edge_reserve_impl(1);
    gr.make_edge_impl(ch[1], ch[2], 0);
    if (!gr.query(ch[0]) || gr.query(ch[1]))
      fail("chain-query-faces", seed);
    if (gr.get_node(ch[0]).state() != dep_base_t::active_v ||
        gr.get_node_cref(ch[1]).state() != dep_base_t::ready_v ||
        gr.events_running())
      fail("chain-masks-pre-run", seed);
    g_checks += 2;
    std::vector<uintlen_t> visit{};
    // wave 1 : run_resolution_queries DIRECT -- the passive checkpoint +
    // events_running live + the yield ( defuse_resolution(id,false) )
    gr.run_resolution_queries([&](auto &&w) noexcept {
      for (rid_t id : w) {
        if (gr.get_node_cref(id).state() != dep_base_t::passive_v)
          fail("yield-passive-checkpoint", seed);
        if (!gr.events_running())
          fail("yield-events-live", seed);
        visit.push_back(id.index());
        gr.defuse_resolution(id, false);
      }
    });
    if (gr.get_node(ch[0]).state() != dep_base_t::active_v)
      fail("yield-requeue", seed);
    g_checks++;
    // wave 2 : the yield again
    gr.run_resolution_queries([&](auto &&w) noexcept {
      for (rid_t id : w) {
        visit.push_back(id.index());
        gr.defuse_resolution(id, false);
      }
    });
    // wave 3 : the free ( defuse_resolution(id,true) ) unblocks 1
    gr.run_resolution_queries([&](auto &&w) noexcept {
      for (rid_t id : w) {
        visit.push_back(id.index());
        gr.defuse_resolution(id, true);
      }
    });
    // the rest : run_all_callback to the drain
    gr.run_all_callback(9, [&](auto &&w) noexcept {
      for (rid_t id : w) {
        visit.push_back(id.index());
        gr.defuse_resolution(id, true);
      }
    });
    if (visit != std::vector<uintlen_t>{0, 0, 0, 1, 2} ||
        gr.node_count() != 0 || !gr.get_node_cref(ch[2]).is_complete())
      fail("yield-visit-order", seed);
    g_checks++;
    // the strand : the selective archive leaves the member passive and
    // the blocked one failed ; the manual defuse unblocks it
    {
      rgraph_t g2{};
      const rid_t s0 = g2.make_nodes_impl(4);
      std::vector<rid_t> s{rid_t(s0.index()), rid_t(s0.index() + 1),
                           rid_t(s0.index() + 2), rid_t(s0.index() + 3)};
      g2.edge_reserve_impl(1);
      g2.make_edge_impl(s[0], s[1], 0);
      g2.edge_reserve_impl(1);
      g2.make_edge_impl(s[0], s[2], 0);
      g2.edge_reserve_impl(1);
      g2.make_edge_impl(s[1], s[3], 0);
      g2.edge_reserve_impl(1);
      g2.make_edge_impl(s[2], s[3], 0);
      (void)g2.query(s[0]);
      g2.run_one_callback([&](auto &&w) noexcept {
        for (rid_t id : w)
          g2.defuse_resolution(id, true); // wave [0]
      });
      g2.run_one_callback([&](auto &&w) noexcept {
        for (rid_t id : w)
          if (id == s[2])
            g2.defuse_resolution(id, true); // wave [1,2] , strand 1
      });
      if (g2.get_node_cref(s[1]).state() != dep_base_t::passive_v ||
          g2.get_node_cref(s[3]).state() != dep_base_t::ready_v ||
          !g2.is_failed(s[1]) || !g2.is_failed(s[3]) ||
          g2.get_node_cref(s[3]).in_degree() != 1 || g2.node_count() != 2)
        fail("strand-masks", seed);
      std::vector<uintlen_t> fv{};
      for (rid_t id : g2.view_all_fail_ids())
        fv.push_back(id.index());
      if (fv != std::vector<uintlen_t>{1, 3})
        fail("strand-fail-view", seed);
      g_checks += 2;
      // the manual archive of the stranded member unblocks 3
      g2.defuse_and_free(s[1]);
      if (g2.get_node_cref(s[3]).state() != dep_base_t::active_v ||
          g2.node_count() != 1)
        fail("strand-unblock", seed);
      g2.run_one_callback([&](auto &&w) noexcept {
        for (rid_t id : w)
          g2.defuse_resolution(id, true); // wave [3]
      });
      if (g2.node_count() != 0)
        fail("strand-drain", seed);
      uintlen_t fails2 = 0;
      for (MJZ_MAYBE_UNUSED rid_t id : g2.view_all_fail_ids())
        fails2++;
      if (fails2)
        fail("strand-drain-fail-view", seed);
      g_checks += 2;
    }
  }

#if !MJZ_FUZZ_UBSAN_
  // ( s115h ) the format faces : parsed ( id , state , in_degree )
  // against the mirror at the ready / active / freed checkpoints
  {
    auto num_after = [](const auto &str, const char *marker) -> uintlen_t {
      const char *b = str.data();
      const char *const e = b + str.size();
      uintlen_t ml = 0;
      while (marker[ml])
        ml++;
      const char *p = b;
      for (;;) {
        const char *q = p;
        bool ok = true;
        for (uintlen_t k = 0; k < ml; ++k)
          ok &= (q + k < e) && (q[k] == marker[k]);
        if (ok) {
          p = q + ml;
          break;
        }
        if (q >= e)
          return uintlen_t(-1);
        ++p;
      }
      uintlen_t r = 0;
      bool any = false;
      while (p < e && *p >= '0' && *p <= '9') {
        r = r * 10 + uintlen_t(*p - '0');
        any = true;
        ++p;
      }
      return any ? r : uintlen_t(-1);
    };
    rgraph_t gr{};
    const rid_t b = gr.make_nodes_impl(3);
    std::vector<rid_t> fids{rid_t(b.index()), rid_t(b.index() + 1),
                            rid_t(b.index() + 2)};
    gr.edge_reserve_impl(1);
    gr.make_edge_impl(fids[0], fids[1], 0);
    gr.edge_reserve_impl(1);
    gr.make_edge_impl(fids[0], fids[2], 0);
    const auto s1 = gr.format_node_state(fids[0]);
    const auto d1 = gr.format_node_state_dot(fids[0]);
    if (num_after(s1, "id(") != 0 || num_after(s1, "state(") != 1 ||
        num_after(s1, "in_degree(") != 0)
      fail("fmt-ready-direct", seed);
    if (num_after(d1, "id:") != 0 || num_after(d1, "state:") != 1 ||
        num_after(d1, "in_degree:") != 0)
      fail("fmt-ready-dot", seed);
    g_checks += 2;
    const auto s2 = gr.format_node_state(fids[1]);
    const auto d2 = gr.format_node_state_dot(fids[1]);
    if (num_after(s2, "id(") != 1 || num_after(s2, "state(") != 1 ||
        num_after(s2, "in_degree(") != 1)
      fail("fmt-edge-direct", seed);
    if (num_after(d2, "id:") != 1 || num_after(d2, "state:") != 1 ||
        num_after(d2, "in_degree:") != 1)
      fail("fmt-edge-dot", seed);
    g_checks += 2;
    (void)gr.query(fids[0]);
    const auto s3 = gr.format_node_state(fids[0]);
    if (num_after(s3, "state(") != 2)
      fail("fmt-active-direct", seed);
    g_checks++;
    gr.run_all_callback(9, [&](auto &&w) noexcept {
      for (rid_t id : w)
        gr.defuse_resolution(id, true);
    });
    const auto s4 = gr.format_node_state(fids[0]);
    const auto d4 = gr.format_node_state_dot(fids[0]);
    if (num_after(s4, "state(") != 0 || num_after(s4, "in_degree(") != 0)
      fail("fmt-freed-direct", seed);
    if (num_after(d4, "state:") != 0)
      fail("fmt-freed-dot", seed);
    g_checks += 2;
  }
#else
  std::printf("    ( skipped under ubsan : the lib 's constexpr format\n"
              "      machinery does not compile under gcc 's ubsan )\n");
#endif

  // ( s115i ) the degenerate board : empty , duplicates , the self face ,
  // the 2-cycle taint
  {
    // the empty board
    {
      rgraph_t g0{};
      if (g0.node_size_limit() != 0 || g0.node_count() != 0 ||
          g0.events_running() || g0.get_connections_view().size() != 0)
        fail("empty-board-faces", seed);
      uintlen_t e_fails = 0;
      for (MJZ_MAYBE_UNUSED rid_t id : g0.view_all_fail_ids())
        e_fails++;
      if (e_fails)
        fail("empty-board-fail-view", seed);
      MJZ_MAYBE_UNUSED const rid_t z = g0.make_nodes_impl(0);
      if (g0.node_size_limit() != 0)
        fail("empty-board-grow-zero", seed);
      uintlen_t called = 0;
      if (g0.run_all_callback(4, [&](auto &&) noexcept { called++; }) != 4 ||
          called != 1)
        fail("empty-board-run", seed);
      g_checks += 3;
    }
    // the duplicate edges micro : the degree doubles , the slab holds both
    // entries , the completion still converges
    {
      rgraph_t gd{};
      const rid_t d0 = gd.make_nodes_impl(2);
      std::vector<rid_t> did{rid_t(d0.index()), rid_t(d0.index() + 1)};
      gd.edge_reserve_impl(1);
      gd.make_edge_impl(did[0], did[1], 0);
      gd.edge_reserve_impl(1);
      gd.make_edge_impl(did[0], did[1], 0);
      if (gd.get_node_cref(did[1]).in_degree() != 2)
        fail("dup-in-degree", seed);
      const auto got =
          gd.get_node_cref(did[0]).get_connections(gd.get_connections_view());
      if (got.size() != 2 || got[0] != did[1].index() ||
          got[1] != did[1].index())
        fail("dup-slab", seed);
      (void)gd.query(did[0]);
      uintlen_t dw = 0;
      gd.run_all_callback(9, [&](auto &&w) noexcept {
        dw++;
        for (rid_t id : w)
          gd.defuse_resolution(id, true);
      });
      if (gd.node_count() != 0 || dw != 3)
        fail("dup-drain", seed);
      g_checks += 3;
    }
    // the self-loop face : the safe variant rejects it ( the unsafe base
    // asserts it away -- the 7f85367 ruling , an assert is never fed ) ,
    // the graph still resolves
    {
      basic_uni_dependency_graph_base_t<pi_version_v> sg{};
      std::vector<rid_t> sid(2);
      sg.make_nodes(std::span(sid));
      if (sg.make_edge(sid[0], sid[0]))
        fail("self-edge-rejected", seed);
      if (sg.dependency(sid[0]).in_degree() != 0 ||
          !sg.dependency(sid[0])
               .get_connections(sg.get_connections_view())
               .empty())
        fail("self-edge-inert", seed);
      if (!sg.make_edge(sid[0], sid[1]))
        fail("self-edge-others-live", seed);
      (void)sg.query(sid[0]);
      sg.run_all_callback(9, [&](auto &&w) noexcept {
        for (rid_t id : w)
          sg.defuse(id, true, false, true);
      });
      if (!sg.is_complete(sid[0]) || !sg.is_complete(sid[1]))
        fail("self-drain", seed);
      g_checks += 4;
    }
    // the 2-cycle taint : nothing fires , the fail view is the whole board
    {
      rgraph_t gc{};
      const rid_t c0 = gc.make_nodes_impl(3);
      std::vector<rid_t> cid{rid_t(c0.index()), rid_t(c0.index() + 1),
                             rid_t(c0.index() + 2)};
      gc.edge_reserve_impl(1);
      gc.make_edge_impl(cid[0], cid[1], 0);
      gc.edge_reserve_impl(1);
      gc.make_edge_impl(cid[1], cid[0], 0);
      gc.edge_reserve_impl(1);
      gc.make_edge_impl(cid[1], cid[2], 0);
      if (gc.seed_all_nodes() != 0)
        fail("cycle-no-seeds", seed);
      std::vector<uintlen_t> cfv{};
      for (rid_t id : gc.view_all_fail_ids())
        cfv.push_back(id.index());
      if (cfv != std::vector<uintlen_t>{0, 1, 2} || gc.node_count() != 3)
        fail("cycle-taint-fail-view", seed);
      g_checks += 2;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_deps_s115_bdeps_rdeps_state(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s115_bdeps_rdeps_state",
      [](fn::fuzz_state_t &st) { fn::s115_bdeps_rdeps_state(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
