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

// s114_udeps_query_state.hpp -- THE UNI DEPS STATE SEAT : the
// unidirectional dependency graph family ( udeps_query.hpp -- the packed
// degree/mask word , the speculative copy-modify-commit defuse , the
// connection-arena node recycling , the resolution waves ) . all 48
// worklist faces are driven DIRECT -- every member of the three structs is
// public here , the impl-suffixed helpers included ; the public wrappers
// make_edge / query / defuse / make_nodes only add the is_inbounds guard ,
// ridden at the oob arms :
// ( s114a ) the node kernel stream -- a random op sequence over a
//   standalone uni_dependency_node_base_t vs the plain packed-word mirror
//   ( every op 's return + the 6 faces after each op , the degree wrap
//   included , the assert gates mirrored so nothing fires ) ;
// ( s114b ) the speculative twins -- speculative_error / _dec_degree /
//   _actively_trigger vs their plain twins error / dec_degree /
//   actively_trigger at the word level + the execute = false identities ;
// ( s114c ) the build face -- make_nodes_impl / make_nodes_get_first /
//   make_node_temp_impl / reserve_impl / edge_reserve_impl + the three-case
//   make_edge_impl + the raw make_edge_impl2 push storm over a mixed
//   ready+complete board , the rows checked against the mirror through
//   dependency / dependency_base + get_connections_view +
//   get_range_index_view + get_range_id_view ( the arena 's growth +
//   free-list recycling round trip ) ;
// ( s114d ) the chaos waves -- defuse_resolution with the drawn
//   { as_complete , query_me , query_deps } triples through
//   run_resolution_queries + run_all_callback , the plain mirror replaying
//   inside every wave 's callback ( the wave ids , the per-defuse returns ,
//   events_running mid-wave , the board after each phase ) ;
// ( s114e ) the DAG waves -- the canonical { true , false , true } driver
//   vs the independent Kahn-levels oracle ( the wave count == height + 1 ,
//   everything completes , the full drain , the re-run quiescent through
//   run_one_callback ) ;
// ( s114f ) the cycle taint -- the hand-built cycle vs the
//   reach-from-cycle taint oracle ( the taint set stays incomplete , no
//   unrecoverables , view_all_fail_ids both flags ) ;
// ( s114g ) the empty board -- zero nodes , the oob ids n+1..n+4 + the
//   sentinel id through the guarding faces , the empty wave , the self
//   loop refusal ;
// ( s114h ) the format faces ( skipped under ubsan like the s28 round ) --
//   the node + graph debug printers parsed back against a deterministic
//   board ( format_node_state_direct(_dot) / the pv hooks /
//   format_node_state(_dot) / format_graph_state / format_graph_dot in
//   both overloads ) .
// NB : the storm 's hint-borne pushes DO feed the arena 's in-place
// promote face ( a full explicit row with a pow2-1 count PREPENDS its
// value -- algo.json 's own contract : " rows are unordered sets , so the
// front-insert order change is legal " ) -- the mirror 's arena therefore
// re-derives the whole growth policy ( the geometric expand , the hint
// exchange+restore , the explicit capacity fields , the free-list recycle
// , the promote prepend ) so the row differentials stay exact .
// NB2 : the int_after parser scans from the marker 's END ( scanning from
// the marker 's head always answers -1 -- the fmt faces parse fine ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s114_udeps_query_state_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s114_udeps_query_state_FILE_

#include "../../../udeps_query.hpp"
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

static void s114_udeps_query_state(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s114]\n");

  using unode_t = uni_dependency_node_base_t<pi_version_v>;
  using nid_t = base_node_id_t<pi_version_v>;
  using ugr_t = basic_uni_dependency_graph_base_t<pi_version_v>;

  // ( s114a ) the node kernel stream : a random op sequence over a
  // standalone node vs the packed-word mirror -- the degree/mask encoding
  // differential ( the underflow wrap included , the assert gates mirrored )
  {
    unode_t nd{};
    uintlen_t mir = uintlen_t(unode_t::ready_v);
    const auto face_check = [&](const char *tag) noexcept {
      if (nd.in_degree() != (mir >> 2))
        fail(tag, seed);
      if (nd.is_sentinel() != ((mir & uintlen_t(3)) == 0))
        fail(tag, seed);
      if (nd.is_ready() != ((mir & uintlen_t(3)) == 1))
        fail(tag, seed);
      if (nd.is_actively_triggered() != ((mir & uintlen_t(3)) == 2))
        fail(tag, seed);
      if (nd.is_passively_triggered() != ((mir & uintlen_t(3)) == 3))
        fail(tag, seed);
      if (nd.can_trigger() != ((mir >> 2) == 0 && (mir & uintlen_t(3)) == 1))
        fail(tag, seed);
      g_checks++;
    };
    face_check("uni-node-kernel-initial");
    for (uintlen_t round = 0; round < 96; ++round) {
      const uintlen_t op = uintlen_t(g_div.mod(rng(), 10, seed));
      if (op == 0) { // set_state -- the raw mask writer ( no assert )
        const uintlen_t s_ = uintlen_t(g_div.mod(rng(), 4, seed));
        nd.set_state(unode_t::state_mask_e(s_));
        mir = (mir & ~uintlen_t(3)) | s_;
      } else if (op == 1) { // inc_degree ( the sentinel assert gated )
        if ((mir & uintlen_t(3)) == 0)
          continue;
        const uintlen_t got = nd.inc_degree();
        mir += 4; // the word 's degree half grows first -- compare after
        if (got != (mir >> 2))
          fail("uni-node-inc-degree", seed);
      } else if (op == 2) { // dec_degree -- the wrap face too
        if ((mir & uintlen_t(3)) == 0)
          continue;
        const uintlen_t got = nd.dec_degree();
        mir -= 4; // the word 's degree half shrinks first -- compare after
        if (got != (mir >> 2))
          fail("uni-node-dec-degree", seed);
      } else if (op == 3) { // actively_trigger ( can_trigger gated )
        if ((mir >> 2) != 0 || (mir & uintlen_t(3)) != 1)
          continue;
        nd.actively_trigger();
        mir = (mir & ~uintlen_t(3)) | 2;
      } else if (op == 4) { // passively_trigger ( the active gate )
        if ((mir & uintlen_t(3)) != 2)
          continue;
        nd.passively_trigger();
        mir = (mir & ~uintlen_t(3)) | 3;
      } else if (op == 5) { // as_sentinel ( the unrecoverable gate )
        if ((mir >> 2) != 0 && (mir & uintlen_t(3)) == 0)
          continue;
        nd.as_sentinel();
        mir &= ~uintlen_t(3);
      } else if (op == 6) { // error -- always false , always unrecoverable
        if (nd.error(0))
          fail("uni-node-error-ret", seed);
        if ((mir >> 2) == 0)
          mir += 4;
        mir &= ~uintlen_t(3);
      } else if (op == 7) { // speculative_dec_degree ( the out-flag too )
        bool e = g_div.mod(rng(), 2, seed) != 0;
        const uintlen_t got = nd.speculative_dec_degree(e);
        if (e) // e was gated by !is_sentinel inside
          mir -= 4;
        if (got != (mir >> 2))
          fail("uni-node-spec-dec", seed);
      } else if (op == 8) { // speculative_actively_trigger
        const bool e = g_div.mod(rng(), 2, seed) != 0;
        const bool got = nd.speculative_actively_trigger(e);
        const bool want = e && (mir >> 2) == 0 && (mir & uintlen_t(3)) == 1;
        if (got != want)
          fail("uni-node-spec-trig", seed);
        if (want)
          mir = (mir & ~uintlen_t(3)) | 2;
      } else { // speculative_error
        const bool e = g_div.mod(rng(), 2, seed) != 0;
        const bool got = nd.speculative_error(e, 0);
        if (got != !e)
          fail("uni-node-spec-error", seed);
        if (e) {
          if ((mir >> 2) == 0)
            mir += 4;
          mir &= ~uintlen_t(3);
        }
      }
      face_check("uni-node-kernel-stream");
    }
  }

  // ( s114b ) the speculative twins : the copy-modify-commit trio vs the
  // plain ops at the packed-word level + the execute = false identities
  {
    for (uintlen_t round = 0; round < 48; ++round) {
      const uintlen_t st_ = uintlen_t(g_div.mod(rng(), 4, seed));
      const uintlen_t dg_ = uintlen_t(g_div.mod(rng(), 4, seed));
      unode_t x{}, y{};
      for (uintlen_t k = 0; k < dg_; ++k) { // the craft : ready , then mask
        x.inc_degree();
        y.inc_degree();
      }
      x.set_state(unode_t::state_mask_e(st_));
      y.set_state(unode_t::state_mask_e(st_));
      const uintlen_t word0 = y.node_in_degree_and_mask;
      { // the error twin -- speculative_error ( true ) == error
        unode_t a = x, b = y;
        const bool ra = a.error(0);
        const bool rb = b.speculative_error(true, 0);
        if (ra || rb)
          fail("uni-twin-error-ret", seed);
        if (a.node_in_degree_and_mask != b.node_in_degree_and_mask)
          fail("uni-twin-error-word", seed);
      }
      if (st_ != 0) { // the dec twin ( the plain face 's assert gates it )
        unode_t a = x, b = y;
        (void)a.dec_degree();
        bool e = true;
        (void)b.speculative_dec_degree(e);
        if (!e || a.node_in_degree_and_mask != b.node_in_degree_and_mask)
          fail("uni-twin-dec-word", seed);
      }
      { // the trigger twin -- speculative ( true ) == gated actively_trigger
        unode_t a = x, b = y;
        const bool want = (st_ == 1 && dg_ == 0);
        if (want)
          a.actively_trigger();
        const bool got = b.speculative_actively_trigger(true);
        if (got != want ||
            a.node_in_degree_and_mask != b.node_in_degree_and_mask)
          fail("uni-twin-trig", seed);
      }
      { // the execute = false identities -- all three leave the word alone
        unode_t d = y;
        bool e = false;
        (void)d.speculative_dec_degree(e);
        if (e)
          fail("uni-twin-id-dec-flag", seed);
        if (d.speculative_actively_trigger(false))
          fail("uni-twin-id-trig", seed);
        if (!d.speculative_error(false, 0))
          fail("uni-twin-id-error", seed);
        if (d.node_in_degree_and_mask != word0)
          fail("uni-twin-id-word", seed);
      }
      g_checks++;
    }
  }

  // the mirror -- a plain-C++ twin of the packed board + the wave machine
  // ( every face re-derived from the header 's own semantics : the three
  // make_edge_impl cases , the defuse_resolution copy-modify-commit , the
  // speculative dep walk , the run_resolution_queries front half ) .
  // the connection rows ride the ARENA MIRROR -- the growth policy
  // re-derived from bdeps_query.hpp : the geometric expand , the heuristic
  // hint exchange+restore , the explicit - capacity fields , the free-list
  // recycle , and the documented in-place promote face ( a full explicit
  // row with a pow2-1 count PREPENDS its value -- algo.json : " rows are
  // unordered sets , so the front-insert order change is legal " )
  struct mir_graph_s {
    struct arena_t {
      std::vector<uintlen_t> ls{}; // the physical slot array
      uintlen_t mask{};            // the free-list bucket mask
      uintlen_t expected{};        // the growth heuristic ( exchange/restored )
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
      uintlen_t edge_list_expand(uintlen_t r, uintlen_t add) noexcept {
        const row_t &d = rows[r];
        const uintlen_t count_sz = icount(d.length);
        const uintlen_t cap = get_capacity(r);
        if (cap >= count_sz + add)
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
      void edge_list_push_back(uintlen_t r, uintlen_t val) noexcept {
        const uintlen_t count_sz = count(r);
        uintlen_t push_i{};
        if (!(rows[r].length <= 0) && get_capacity(r) == count_sz &&
            std::has_single_bit(count_sz + 1)) {
          // the in-place promote -- the field slot becomes data[0] , the
          // pushed value lands at the row 's FRONT ( the documented
          // front-insert face )
          rows[r].begin = ~rows[r].begin;
          (void)expand_valid(r, 1);
          rows[r].length = -rows[r].length;
          push_i = row_i(r);
        } else {
          push_i = edge_list_expand(r, 1);
        }
        ls[size_t(push_i)] = val;
      }
      void edge_list_push_back(uintlen_t r, uintlen_t val,
                               uintlen_t extra_later) noexcept {
        extra_later =
            std::exchange(expected, std::max(expected, count(r) + extra_later));
        edge_list_push_back(r, val);
        expected = extra_later;
      }
    };
    std::vector<uintlen_t> w{}; // the packed degree/mask words
    arena_t ar{};               // the connection arena ( the rows live inside )
    std::vector<uintlen_t> a{}; // the apply list
    std::vector<uintlen_t> ro(uintlen_t i) const noexcept {
      return ar.row_data(i); // the observable row ( slot order )
    }
    uintlen_t st(uintlen_t i) const noexcept { return w[i] & uintlen_t(3); }
    uintlen_t deg(uintlen_t i) const noexcept { return w[i] >> 2; }
    bool can(uintlen_t i) const noexcept { return deg(i) == 0 && st(i) == 1; }
    void make_nodes(uintlen_t k, bool complete) noexcept {
      w.insert(w.end(), k, complete ? uintlen_t(0) : uintlen_t(1));
      ar.rows.resize(w.size());
    }
    bool query(uintlen_t i) noexcept { // make_resolution_query
      if (!can(i))
        return false;
      w[i] = (w[i] & ~uintlen_t(3)) | 2;
      a.push_back(i);
      return true;
    }
    void raw_push(uintlen_t u, uintlen_t v, uintlen_t hint) noexcept {
      ar.edge_list_push_back(u, v, hint); // make_edge_impl2
    }
    bool edge(uintlen_t u, uintlen_t v, uintlen_t hint) noexcept {
      if (u == v)
        return false;
      if (st(u) == 0) { // the completed dependency -- no wait
        ar.edge_list_push_back(u, v, hint);
        return true;
      }
      if (st(v) != 0) { // the ready dependent grows its wait
        w[v] += 4;
        ar.edge_list_push_back(u, v, hint);
        return true;
      }
      // the premature completion -- the dependent errors , the edge lands
      if (deg(v) == 0)
        w[v] += 4;
      w[v] &= ~uintlen_t(3);
      ar.edge_list_push_back(u, v, hint);
      return false;
    }
    bool defuse(uintlen_t id, bool ac, bool qm, bool qd) noexcept {
      const uintlen_t b0 = w[id];
      if ((b0 & uintlen_t(3)) != 3) // the passive gate -- nothing commits
        return false;
      uintlen_t b = (b0 & ~uintlen_t(3)) | (ac ? uintlen_t(0) : uintlen_t(1));
      if ((b >> 2) != 0 && (b & uintlen_t(3)) == 0) { // the unrecoverable
        w[id] = b; // refusal -- the defused copy still commits
        return false;
      }
      if (qm && (b >> 2) == 0 && (b & uintlen_t(3)) == 1) { // the yield face
        b = (b & ~uintlen_t(3)) | 2;
        a.push_back(id);
      }
      w[id] = b;
      if (!ac)
        return true;
      const std::vector<uintlen_t> row = ar.row_data(id);
      for (uintlen_t v : row) { // the speculative dep walk
        uintlen_t d = w[v];
        const bool was_sent = (d & uintlen_t(3)) == 0;
        if (was_sent && (d >> 2) == 0) // speculative_error ( was_sentinel )
          d += 4;
        if (was_sent)
          d &= ~uintlen_t(3);
        bool ex = !was_sent;
        if (ex) { // the gated dec -- the wrap stays defined
          d -= 4;
          ex = (d >> 2) == 0;
        }
        if (qd && ex && (d >> 2) == 0 && (d & uintlen_t(3)) == 1) {
          d = (d & ~uintlen_t(3)) | 2; // speculative_actively_trigger
          a.push_back(v);
        }
        w[v] = d; // the dep commit -- unconditional
      }
      return true;
    }
    std::vector<uintlen_t> latch() noexcept { // the wave front half
      std::vector<uintlen_t> applied{};
      applied.swap(a);
      for (uintlen_t i : applied)
        w[i] = (w[i] & ~uintlen_t(3)) | 3; // the passive latch
      return applied;
    }
  };

  // the shared board / rows / fails differentials against the mirror
  const auto board_check = [&](const ugr_t &g, const mir_graph_s &mg,
                               const char *tag) noexcept {
    if (g.node_count() != mg.w.size())
      fail(tag, seed);
    for (uintlen_t u = 0; u < mg.w.size(); ++u) {
      const auto nd = g.get_node(nid_t(u));
      if (!nd.has_value()) {
        fail(tag, seed);
        continue;
      }
      if (nd->in_degree() != mg.deg(u) ||
          nd->is_sentinel() != (mg.st(u) == 0) ||
          nd->is_ready() != (mg.st(u) == 1) ||
          nd->is_actively_triggered() != (mg.st(u) == 2) ||
          nd->is_passively_triggered() != (mg.st(u) == 3) ||
          nd->can_trigger() != mg.can(u))
        fail(tag, seed);
      // the const ref faces + the prefetch pair
      if (g.dependency(nid_t(u)).in_degree() != mg.deg(u))
        fail(tag, seed);
      if (g.dependency_base(nid_t(u)).in_degree() != mg.deg(u))
        fail(tag, seed);
      g.prefetch_dependency(nid_t(u));
      g.prefetch_dependency_base(nid_t(u));
      const auto cr = g.get_node_cref(nid_t(u));
      if (!cr || (*cr).in_degree() != mg.deg(u))
        fail(tag, seed);
      g_checks++;
    }
  };
  const auto rows_check = [&](ugr_t &g, const mir_graph_s &mg,
                              const char *tag) noexcept {
    for (uintlen_t u = 0; u < mg.w.size(); ++u) {
      const auto row =
          g.dependency(nid_t(u)).get_connections(g.get_connections_view());
      const auto mr = mg.ro(u);
      if (row.size() != mr.size())
        fail(tag, seed);
      for (uintlen_t k = 0; k < row.size(); ++k)
        if (row[k] != mr[size_t(k)])
          fail(tag, seed);
      if (g.dependency_base(nid_t(u)).in_degree() != mg.deg(u))
        fail(tag, seed);
      g_checks++;
    }
    { // the index-view face
      uintlen_t vi = 0;
      for (const auto &row : g.get_range_index_view()) {
        const auto mr = vi < mg.w.size() ? mg.ro(vi) : std::vector<uintlen_t>{};
        if (vi >= mg.w.size() || row.size() != mr.size())
          fail(tag, seed);
        else
          for (uintlen_t k = 0; k < row.size(); ++k)
            if (row[k] != mr[size_t(k)])
              fail(tag, seed);
        vi++;
      }
      if (vi != mg.w.size())
        fail(tag, seed);
    }
    { // the id-view face
      uintlen_t vi = 0;
      for (const auto &idrow : g.get_range_id_view()) {
        const auto mr = vi < mg.w.size() ? mg.ro(vi) : std::vector<uintlen_t>{};
        uintlen_t k = 0;
        for (auto idv : idrow) {
          if (vi >= mg.w.size() || k >= mr.size() ||
              idv.index() != mr[size_t(k)])
            fail(tag, seed);
          k++;
        }
        if (vi < mg.w.size() && k != mr.size())
          fail(tag, seed);
        vi++;
      }
      if (vi != mg.w.size())
        fail(tag, seed);
    }
    g_checks++;
  };
  const auto fails_check = [&](const ugr_t &g, const mir_graph_s &mg,
                               bool unres, const char *tag) noexcept {
    std::vector<uintlen_t> got{}, want{};
    for (auto idv : g.view_all_fail_ids(unres))
      got.push_back(idv.index());
    for (uintlen_t u = 0; u < mg.w.size(); ++u) {
      const bool unrec = mg.deg(u) != 0 && mg.st(u) == 0;
      const bool unresolved = !(mg.deg(u) == 0 && mg.st(u) == 0);
      if (unrec || (unres && unresolved))
        want.push_back(u);
    }
    std::ranges::sort(got);
    std::ranges::sort(want);
    if (got != want)
      fail(tag, seed);
    g_checks++;
  };

  // ( s114c ) the build face : the mixed board + the edge storm + the
  // reserve pair + the row round trips through the arena 's recycling
  {
    const uintlen_t n_c = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    ugr_t gr{};
    mir_graph_s mg{};
    const nid_t first_c = gr.make_nodes_impl(n_c, false);
    mg.make_nodes(n_c, false);
    if (first_c.index() != 0 || gr.node_count() != n_c)
      fail("uni-build-first-id", seed);
    // the completed batch ( the sentinel temps ) through the get_first face
    const uintlen_t more_c = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    const nid_t first2_c = gr.make_nodes_get_first(more_c, true);
    mg.make_nodes(more_c, true);
    if (first2_c.index() != n_c)
      fail("uni-build-get-first", seed);
    // the temp factory , both flags
    if (!gr.make_node_temp_impl(true).is_sentinel() ||
        !gr.make_node_temp_impl(false).is_ready())
      fail("uni-build-temp-impl", seed);
    g_checks++;
    // the reserve pair -- the capacity observables
    gr.reserve_impl(n_c + more_c, uintlen_t(2 * n_c));
    if (gr.m.m_nodes.capacity() < 1 + n_c + more_c ||
        gr.m.m_applied_list.capacity() < 1 + n_c + more_c ||
        gr.m.m_apply_list.capacity() < 1 + n_c + more_c ||
        gr.m.m_connections_list.connections_list.capacity() <
            32 + n_c + more_c + uintlen_t(2 * n_c))
      fail("uni-build-reserve-impl", seed);
    const uintlen_t n_tot = n_c + more_c;
    // the storm : the three-case edges + the raw pushes + the duplicates
    const uintlen_t storm = uintlen_t(24 + g_div.mod(rng(), 24, seed));
    for (uintlen_t round = 0; round < storm; ++round) {
      const uintlen_t op = uintlen_t(g_div.mod(rng(), 8, seed));
      const uintlen_t u = uintlen_t(g_div.mod(rng(), n_tot, seed));
      const uintlen_t v = uintlen_t(g_div.mod(rng(), n_tot, seed));
      if (op <= 3) { // the guarded edge face
        gr.edge_reserve_impl(uintlen_t(1 + g_div.mod(rng(), 4, seed)));
        const uintlen_t hint = uintlen_t(g_div.mod(rng(), 4, seed));
        const bool got = bool(gr.make_edge_impl(nid_t(u), nid_t(v), hint));
        if (got != mg.edge(u, v, hint))
          fail("uni-storm-edge", seed);
      } else if (op <= 5) { // the raw push -- no degree accounting
        const bool ret = g_div.mod(rng(), 2, seed) != 0;
        const uintlen_t hint = uintlen_t(g_div.mod(rng(), 4, seed));
        if (bool(gr.make_edge_impl2(ret, nid_t(u), nid_t(v), hint)) != ret)
          fail("uni-storm-raw-push", seed);
        mg.raw_push(u, v, hint);
      } else if (op == 6) { // the duplicate edge face -- the same pair twice
        const bool g1 = bool(gr.make_edge_impl(nid_t(u), nid_t(v), 0));
        const bool m1 = mg.edge(u, v, 0);
        const bool g2 = bool(gr.make_edge_impl(nid_t(u), nid_t(v), 0));
        const bool m2 = mg.edge(u, v, 0);
        if (g1 != m1 || g2 != m2)
          fail("uni-storm-duplicate", seed);
      } else { // the query face
        if (gr.make_resolution_query(nid_t(u)) != mg.query(u))
          fail("uni-storm-query", seed);
      }
    }
    // the reserve face 's invariant after the growth -- cap >= size + 2k+2
    {
      const uintlen_t k = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      gr.edge_reserve_impl(k);
      if (gr.m.m_connections_list.connections_list.capacity() <
          gr.m.m_connections_list.connections_list.size() + 2 * k + 2)
        fail("uni-storm-edge-reserve", seed);
      g_checks++;
    }
    // the self-loop refusal -- the impl level ( no row , no degree )
    {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), n_tot, seed));
      if (gr.make_edge_impl(nid_t(u), nid_t(u), 0))
        fail("uni-self-loop-refused", seed);
      g_checks++;
    }
    board_check(gr, mg, "uni-build-board");
    rows_check(gr, mg, "uni-build-rows");
    fails_check(gr, mg, false, "uni-build-fails");
    fails_check(gr, mg, true, "uni-build-fails-unres");
    // the oob guards ride the public faces ( the impl level has none ) :
    // the ids n+1..n+4 + the sentinel id
    for (uintlen_t j = 1; j <= 4; ++j) {
      if (gr.is_inbounds(nid_t(n_tot + j)))
        fail("uni-oob-inbounds", seed);
      if (gr.make_edge(nid_t(n_tot + j), nid_t(0)) ||
          gr.make_edge(nid_t(0), nid_t(n_tot + j)))
        fail("uni-oob-edge", seed);
      if (gr.query(nid_t(n_tot + j)) || gr.defuse(nid_t(n_tot + j)))
        fail("uni-oob-query-defuse", seed);
    }
    const nid_t sentry{};
    if (gr.is_inbounds(sentry) || gr.make_edge(sentry, nid_t(0)) ||
        gr.make_edge(nid_t(0), sentry))
      fail("uni-sentry-edge", seed);
    if (gr.get_node(nid_t(n_tot + 1)).has_value() ||
        bool(gr.get_node_cref(nid_t(n_tot + 1))))
      fail("uni-oob-get-node", seed);
    if (!gr.is_inbounds(nid_t(0)))
      fail("uni-inbounds-hit", seed);
    g_checks++;
  }

  // ( s114d ) the chaos waves : the drawn flag triples through
  // run_resolution_queries + run_all_callback , the mirror replaying
  // inside every wave 's callback
  {
    const uintlen_t n_d = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    ugr_t gr{};
    mir_graph_s mg{};
    (void)gr.make_nodes_impl(n_d, false);
    mg.make_nodes(n_d, false);
    const uintlen_t done_d = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    (void)gr.make_nodes_impl(done_d, true);
    mg.make_nodes(done_d, true);
    const uintlen_t n_tot = n_d + done_d;
    // the warmup : a mixed edge + raw-push + query soup
    const uintlen_t soup = uintlen_t(10 + g_div.mod(rng(), 10, seed));
    for (uintlen_t round = 0; round < soup; ++round) {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), n_tot, seed));
      const uintlen_t v = uintlen_t(g_div.mod(rng(), n_tot, seed));
      const uintlen_t kind = uintlen_t(g_div.mod(rng(), 4, seed));
      if (kind == 0) { // the raw push -- the unbalanced row face
        if (!bool(gr.make_edge_impl2(true, nid_t(u), nid_t(v), 0)))
          fail("uni-chaos-raw", seed);
        mg.raw_push(u, v, 0);
      } else if (kind == 1) {
        if (gr.make_resolution_query(nid_t(u)) != mg.query(u))
          fail("uni-chaos-query", seed);
      } else {
        if (bool(gr.make_edge_impl(nid_t(u), nid_t(v), 0)) != mg.edge(u, v, 0))
          fail("uni-chaos-edge", seed);
      }
    }
    // the cold defuse face : a non-passive id refuses , nothing commits
    {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), n_tot, seed));
      if (gr.defuse_resolution(nid_t(u), tuple_t{true, false, true}) !=
          mg.defuse(u, true, false, true))
        fail("uni-chaos-cold-defuse", seed);
      g_checks++;
    }
    board_check(gr, mg, "uni-chaos-board-pre");
    // the wave driver : one direct run_resolution_queries wave , then
    // run_all_callback for the rest , the flags drawn per wave
    const auto chaos_cb = [&](auto &&id_range) noexcept {
      const bool ac = g_div.mod(rng(), 2, seed) != 0;
      const bool qm = g_div.mod(rng(), 2, seed) != 0;
      const bool qd = g_div.mod(rng(), 2, seed) != 0;
      std::vector<uintlen_t> seen{};
      for (auto idv : id_range)
        seen.push_back(idv.index());
      if (gr.events_running() != !seen.empty())
        fail("uni-chaos-events-running", seed);
      const auto applied = mg.latch();
      if (seen != applied)
        fail("uni-chaos-wave-ids", seed);
      for (uintlen_t id : seen) {
        const bool got = gr.defuse_resolution(nid_t(id), tuple_t{ac, qm, qd});
        const bool want = mg.defuse(id, ac, qm, qd);
        if (got != want)
          fail("uni-chaos-defuse", seed);
      }
      g_checks++;
    };
    (void)gr.run_resolution_queries(chaos_cb);
    board_check(gr, mg, "uni-chaos-board-mid");
    (void)gr.run_all_callback(n_tot + 8, chaos_cb);
    board_check(gr, mg, "uni-chaos-board-post");
    rows_check(gr, mg, "uni-chaos-rows");
    fails_check(gr, mg, true, "uni-chaos-fails");
  }

  // ( s114e ) the DAG waves : the canonical driver vs the independent
  // Kahn-levels oracle ( the wave count == height + 1 , the full drain ,
  // the re-run quiescent through run_one_callback )
  {
    const uintlen_t n_e = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    const auto succs_e = make_acyclic_graph(rng, seed, n_e, 3, 8);
    ugr_t gr{};
    mir_graph_s mg{};
    (void)gr.make_nodes_impl(n_e, false);
    mg.make_nodes(n_e, false);
    for (uintlen_t u = 0; u < n_e; ++u)
      for (uintlen_t v : succs_e[size_t(u)])
        if (bool(gr.make_edge_impl(nid_t(u), nid_t(v), 0)) != mg.edge(u, v, 0))
          fail("uni-dag-edge", seed);
    for (uintlen_t u = 0; u < n_e; ++u) // the seed-all face
      if (gr.make_resolution_query(nid_t(u)) != mg.query(u))
        fail("uni-dag-query", seed);
    // the independent oracle : the Kahn levels over the raw rows
    uintlen_t height = 0;
    {
      std::vector<uintlen_t> deg(n_e, 0), level(n_e, 0), stack{};
      for (uintlen_t u = 0; u < n_e; ++u)
        for (uintlen_t v : succs_e[size_t(u)])
          deg[size_t(v)]++;
      for (uintlen_t v = 0; v < n_e; ++v)
        if (!deg[size_t(v)])
          stack.push_back(v);
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        height = std::max(height, level[size_t(u)]);
        for (uintlen_t v : succs_e[size_t(u)]) {
          level[size_t(v)] = std::max(level[size_t(v)], level[size_t(u)] + 1);
          if (!--deg[size_t(v)])
            stack.push_back(v);
        }
      }
    }
    const auto dag_cb = [&](auto &&id_range) noexcept {
      std::vector<uintlen_t> seen{};
      for (auto idv : id_range)
        seen.push_back(idv.index());
      if (gr.events_running() != !seen.empty())
        fail("uni-dag-events-running", seed);
      const auto applied = mg.latch();
      if (seen != applied)
        fail("uni-dag-wave-ids", seed);
      for (uintlen_t id : seen)
        if (gr.defuse_resolution(nid_t(id), tuple_t{true, false, true}) !=
            mg.defuse(id, true, false, true))
          fail("uni-dag-defuse", seed);
      g_checks++;
    };
    const uintlen_t limit = n_e + 5;
    const uintlen_t rest = gr.run_all_callback(limit, dag_cb);
    if (limit - rest != height + 1)
      fail("uni-dag-wave-count", seed);
    g_checks++;
    // everything completes , the mirror agrees , the drain is full
    for (uintlen_t u = 0; u < n_e; ++u) {
      const auto nd = gr.get_node(nid_t(u));
      if (!nd.has_value() || !nd->is_sentinel() || nd->in_degree() != 0)
        fail("uni-dag-complete", seed);
      g_checks++;
    }
    board_check(gr, mg, "uni-dag-board");
    rows_check(gr, mg, "uni-dag-rows");
    if (gr.events_running() || !gr.m.m_apply_list.empty() ||
        !gr.m.m_applied_list.empty() || !mg.a.empty())
      fail("uni-dag-drained", seed);
    g_checks++;
    // the re-run is quiescent ( the run_one_callback face )
    if (gr.run_one_callback(dag_cb))
      fail("uni-dag-quiescent", seed);
    g_checks++;
  }

  // ( s114f ) the cycle taint : the hand-built cycle vs the
  // reach-from-cycle oracle ( the taint set stays incomplete , no
  // unrecoverables , view_all_fail_ids both flags )
  {
    const uintlen_t n_f = 7;
    ugr_t gr{};
    mir_graph_s mg{};
    (void)gr.make_nodes_impl(n_f, false);
    mg.make_nodes(n_f, false);
    std::vector<std::vector<uintlen_t>> succs_f(n_f);
    const uintlen_t clen = uintlen_t(2 + g_div.mod(rng(), 3, seed));
    for (uintlen_t k = 0; k + 1 < clen; ++k)
      succs_f[size_t(k)] = {k + 1};       // 0 -> 1 -> ... -> clen-1
    succs_f[size_t(clen - 1)] = {0};      // ... -> 0 ( the cycle )
    succs_f[size_t(1)].push_back(3);      // the cycle reaches 3
    succs_f[size_t(n_f - 2)] = {n_f - 1}; // the independent pair 5 -> 6
    for (uintlen_t u = 0; u < n_f; ++u)
      for (uintlen_t v : succs_f[size_t(u)])
        if (bool(gr.make_edge_impl(nid_t(u), nid_t(v), 0)) != mg.edge(u, v, 0))
          fail("uni-cycle-edge", seed);
    for (uintlen_t u = 0; u < n_f; ++u)
      if (gr.make_resolution_query(nid_t(u)) != mg.query(u))
        fail("uni-cycle-query", seed);
    const auto cyc_cb = [&](auto &&id_range) noexcept {
      std::vector<uintlen_t> seen{};
      for (auto idv : id_range)
        seen.push_back(idv.index());
      if (gr.events_running() != !seen.empty())
        fail("uni-cycle-events-running", seed);
      const auto applied = mg.latch();
      if (seen != applied)
        fail("uni-cycle-wave-ids", seed);
      for (uintlen_t id : seen)
        if (gr.defuse_resolution(nid_t(id), tuple_t{true, false, true}) !=
            mg.defuse(id, true, false, true))
          fail("uni-cycle-defuse", seed);
      g_checks++;
    };
    (void)gr.run_all_callback(n_f + 5, cyc_cb);
    // the taint oracle -- my own reachability over the succ rows
    std::vector<uint8_t> tainted(n_f, 0);
    {
      std::vector<uintlen_t> stack{};
      for (uintlen_t k = 0; k < clen; ++k)
        stack.push_back(k); // the cycle members
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        if (tainted[size_t(u)])
          continue;
        tainted[size_t(u)] = 1;
        for (uintlen_t v : succs_f[size_t(u)])
          stack.push_back(v);
      }
    }
    for (uintlen_t v = 0; v < n_f; ++v) {
      const auto nd = gr.get_node(nid_t(v));
      if (!nd.has_value() || nd->is_sentinel() == bool(tainted[size_t(v)]))
        fail("uni-cycle-taint-set", seed);
      if (nd->in_degree() != 0 && nd->is_sentinel())
        fail("uni-cycle-unrecoverable", seed);
      g_checks++;
    }
    board_check(gr, mg, "uni-cycle-board");
    fails_check(gr, mg, true, "uni-cycle-fails-unres");
    fails_check(gr, mg, false, "uni-cycle-fails");
  }

  // ( s114g ) the empty board : zero nodes , the oob guards , the empty
  // wave , the degenerate ids
  {
    ugr_t eg{};
    const nid_t z(0);
    if (eg.node_count() != 0 || eg.is_inbounds(z) || eg.events_running())
      fail("uni-empty-board", seed);
    if (eg.get_node(z).has_value() || bool(eg.get_node_cref(z)))
      fail("uni-empty-get-node", seed);
    {
      uintlen_t cnt = 0;
      for (auto idv : eg.view_all_fail_ids()) {
        (void)idv;
        cnt++;
      }
      if (cnt)
        fail("uni-empty-fail-view", seed);
    }
    {
      uintlen_t cnt = 0;
      for (const auto &row : eg.get_range_index_view()) {
        (void)row;
        cnt++;
      }
      if (cnt)
        fail("uni-empty-index-view", seed);
    }
    // make_nodes_impl ( 0 ) keeps the board empty
    if (eg.make_nodes_impl(0, false).index() != 0 || eg.node_count() != 0)
      fail("uni-empty-make-zero", seed);
    // the empty wave -- the callback fires with the empty view , the run
    // answers false
    bool fired = false;
    if (eg.run_one_callback([&](auto &&) noexcept { fired = true; }))
      fail("uni-empty-wave", seed);
    if (!fired)
      fail("uni-empty-wave-fired", seed);
    // the oob ids through the guarding faces ( the sentinel id included )
    const nid_t bad1(uintlen_t(1)), bad2(uintlen_t(2)), bad3(uintlen_t(3)),
        bad4(uintlen_t(4)), sentry{};
    if (eg.make_edge(bad1, bad2) || eg.make_edge(bad3, bad4) ||
        eg.make_edge(sentry, bad1) || eg.make_edge(bad1, sentry))
      fail("uni-empty-oob-edge", seed);
    if (eg.query(bad1) || eg.defuse(bad1))
      fail("uni-empty-oob-query", seed);
    g_checks++;
  }

  // ( s114h ) the format faces -- the debug printers parsed back against
  // a deterministic board ( skipped under ubsan like the s28 round )
#if MJZ_FUZZ_UBSAN_
  std::printf("    ( skipped under ubsan : the lib 's constexpr format\n"
              "      machinery does not compile under gcc 's ubsan )\n");
#else
  {
    // the string scan kit ( separator-agnostic parses )
    const auto find_marker = [](const auto &s,
                                const char *m) noexcept -> intlen_t {
      uintlen_t ml = 0;
      while (m[ml])
        ++ml;
      if (!ml)
        return -1;
      for (uintlen_t i = 0; i + ml <= s.size(); ++i) {
        uintlen_t k = 0;
        while (k < ml && s.data()[i + k] == m[k])
          ++k;
        if (k == ml)
          return intlen_t(i);
      }
      return -1;
    };
    const auto int_after = [&](const auto &s,
                               const char *m) noexcept -> uintlen_t {
      const intlen_t at = find_marker(s, m);
      if (at < 0)
        return uintlen_t(-1);
      uintlen_t ml = 0;
      while (m[ml])
        ++ml; // the scan starts AFTER the marker , not at its head
      uintlen_t j = uintlen_t(at) + ml, v = 0;
      bool any = false;
      while (j < s.size() && s.data()[j] >= '0' && s.data()[j] <= '9') {
        v = v * 10 + uintlen_t(s.data()[j] - '0');
        ++j;
        any = true;
      }
      return any ? v : uintlen_t(-1);
    };
    const auto ints_after =
        [&](const auto &s, const char *m) noexcept -> std::vector<uintlen_t> {
      std::vector<uintlen_t> out{};
      const intlen_t at = find_marker(s, m);
      if (at < 0)
        return out;
      uintlen_t j = uintlen_t(at);
      while (j < s.size() && s.data()[j] != ')') {
        if (s.data()[j] >= '0' && s.data()[j] <= '9') {
          uintlen_t v = 0;
          while (j < s.size() && s.data()[j] >= '0' && s.data()[j] <= '9') {
            v = v * 10 + uintlen_t(s.data()[j] - '0');
            ++j;
          }
          out.push_back(v);
        } else {
          ++j;
        }
      }
      return out;
    };
    const auto count_sub = [&](const auto &s,
                               const char *sub) noexcept -> uintlen_t {
      uintlen_t sl = 0;
      while (sub[sl])
        ++sl;
      uintlen_t cnt = 0;
      for (uintlen_t i = 0; i + sl <= s.size(); ++i) {
        uintlen_t k = 0;
        while (k < sl && s.data()[i + k] == sub[k])
          ++k;
        if (k == sl)
          ++cnt;
      }
      return cnt;
    };
    const auto starts_with = [&](const auto &s,
                                 const char *pre) noexcept -> bool {
      uintlen_t pl = 0;
      while (pre[pl])
        ++pl;
      if (s.size() < pl)
        return false;
      for (uintlen_t i = 0; i < pl; ++i)
        if (s.data()[i] != pre[i])
          return false;
      return true;
    };
    const auto eq_str = [](const auto &a, const auto &b) noexcept -> bool {
      if (a.size() != b.size())
        return false;
      for (uintlen_t i = 0; i < a.size(); ++i)
        if (a.data()[i] != b.data()[i])
          return false;
      return true;
    };
    // the deterministic board : 4 nodes , 0 -> 1 twice , 1 -> 2 , the
    // waves drained -- 0,1,2 complete , 3 ready , 3 edges total
    ugr_t gr{};
    (void)gr.make_nodes_impl(4, false);
    (void)gr.make_edge_impl(nid_t(0), nid_t(1), 0);
    (void)gr.make_edge_impl(nid_t(0), nid_t(1), 0); // the duplicate face
    (void)gr.make_edge_impl(nid_t(1), nid_t(2), 0);
    (void)gr.make_resolution_query(nid_t(0));
    (void)gr.run_all_callback(6, [&](auto &&id_range) noexcept {
      for (auto idv : id_range)
        (void)gr.defuse_resolution(idv, tuple_t{true, false, true});
    });
    // the node faces
    {
      const auto s1 = gr.dependency(nid_t(0)).format_node_state_direct(
          gr.get_connections_view());
      if (int_after(s1, "state(") != 0 || int_after(s1, "in_degree(") != 0)
        fail("uni-fmt-node-state", seed);
      const auto row = ints_after(s1, "connections(");
      if (row.size() != 2 || row[0] != 1 || row[1] != 1)
        fail("uni-fmt-node-connections", seed);
      const auto s2 = gr.dependency(nid_t(3)).format_node_state_direct_dot();
      if (int_after(s2, "state:") != 1 || int_after(s2, "in_degree:") != 0)
        fail("uni-fmt-node-dot", seed);
      const auto s3 =
          gr.dependency(nid_t(0)).basic_format_specs_formatted_pv_fn_(0);
      const auto s4 = gr.dependency(nid_t(0)).format_node_state_direct({});
      if (!eq_str(s3, s4) || !ints_after(s3, "connections(").empty())
        fail("uni-fmt-node-pv", seed);
      g_checks++;
    }
    // the graph faces
    {
      const auto t1 = gr.format_node_state(nid_t(1));
      if (int_after(t1, "id(") != 1 || int_after(t1, "state(") != 0 ||
          int_after(t1, "in_degree(") != 0)
        fail("uni-fmt-graph-node", seed);
      const auto row = ints_after(t1, "connections(");
      if (row.size() != 1 || row[0] != 2)
        fail("uni-fmt-graph-node-row", seed);
      const auto t2 = gr.format_node_state_dot(nid_t(1));
      if (int_after(t2, "id:") != 1 || int_after(t2, "state:") != 0 ||
          int_after(t2, "in_degree:") != 0)
        fail("uni-fmt-graph-node-dot", seed);
      const auto t3 = gr.format_graph_state();
      if (count_sub(t3, "[id(") != 4)
        fail("uni-fmt-graph-state", seed);
      const auto t4 = gr.format_graph_dot();
      if (!starts_with(t4, "digraph G {") || count_sub(t4, " -> ") != 3 ||
          count_sub(t4, "id:") < 4)
        fail("uni-fmt-graph-dot", seed);
      const auto t5 = gr.format_graph_dot(
          mjz::bstr_ns::static_string_view_t<pi_version_v>("Z"),
          mjz::bstr_ns::static_string_view_t<pi_version_v>("node [];"));
      if (!starts_with(t5, "digraph Z {") || count_sub(t5, " -> ") != 3)
        fail("uni-fmt-graph-dot-named", seed);
      const auto t6 = gr.basic_format_specs_formatted_pv_fn_(0);
      if (!eq_str(t6, t3))
        fail("uni-fmt-graph-pv", seed);
      g_checks++;
    }
    // the empty board 's format faces
    {
      ugr_t eg{};
      const auto e1 = eg.format_graph_state();
      if (count_sub(e1, "[id(") != 0)
        fail("uni-fmt-empty-state", seed);
      const auto e2 = eg.format_graph_dot();
      if (!starts_with(e2, "digraph G {") || count_sub(e2, " -> ") != 0)
        fail("uni-fmt-empty-dot", seed);
      g_checks++;
    }
  }
#endif // !MJZ_FUZZ_UBSAN_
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
inline int run_test_graph_fuzz_deps_s114_udeps_query_state(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s114_udeps_query_state",
      [](fn::fuzz_state_t &st) { fn::s114_udeps_query_state(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
