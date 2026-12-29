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

// s125_search_toposort_family.hpp -- THE SEARCH / ORDERING LEFTOVER ROUND
// ( the s125 worklist ) : the faces the earlier rounds left on the table --
// the breadth-first levels ( with and without the parent board ) , the
// unreachable sweep , the depth-first intervals ( both the callback and the
// dummy overload ) and the given-both-dominance flavor , the reducible trio
// ( for_each / count / union ) , the five acyclic kahn faces , the six
// sequenced-scc faces and the stated-query engine -- every worklist symbol
// driven against plain-c++ mirrors :
// ( s125a ) the breadth-first family over the harness cfg draw ( the raw
//   rows + the built csr forest , the entries-first shuffled visit order )
//   -- the levels / parents / order / the { max_level , visited } return
//   pair and the entry / tree / visited edge streams vs the manual queue
//   walk , the no-parent variant vs the projected entry stream ,
//   for_each_unreachable_block vs the brute closure ( the empty-entries
//   draw , the empty / lone / self-looped boards ) ;
// ( s125b ) the depth-first intervals vs my own recursive reference walk (
//   the same visit order ) -- the begin / end / parent boards , the timer ,
//   the six callback streams , the interval nesting law and the
//   dummy-callback overload ( the empty / lone / self-looped / chain
//   boards ) ;
// ( s125c ) calculate_depth_first_intervals_given_both_dominance_intervals
//   -- the dominance / post-dominance interval boards from euler walks over
//   the harness dominator oracle + my own reversed-graph chk oracle ( the
//   drawn exits ) , every interval predicate cross checked against the
//   chain walks BEFORE the kernel runs , the structured / dominated flag on
//   every edge event recomputed by the chain walks alone ;
// ( s125d ) the reducible trio -- the for_each streams + the count , the
//   count-only wrapper and the dsu union vs the brute closure , the
//   classification from my dfs-parent chain + the dominator chain , the
//   visit-range faces ( the full board + a drawn subset ) , the empty and
//   self-looped degenerates ;
// ( s125e ) the acyclic kahn family -- sequenced_components , the
//   topological twin , the components pair , the waves forest and the
//   events kernel ( the full seven-callback stream vs the manual walk ) on
//   dag + cyclic + chain + empty + lone + self-looped boards , the
//   dequeued-vs-blocked class split vs the closure-from-cycles , the
//   early-exit bound sweep ;
// ( s125f ) the sequenced-scc battery -- calculate_graph_sequenced_
//   components_events ' whole sixteen-callback stream + the packed return
//   regions vs my own transcription of the two-phase kahn-over-the-scc
//   contract , then the pair / tuple / topo-seq / topo-scc-order /
//   node-to-scc-map faces against the same mirror + the independent
//   dedup-condensation wave count , on a drawn graph over my brute
//   pairwise-mutual-reach partition , the partial forest ( the null-node /
//   null-edge faces ) and the empty / lone / self-looped / full-cycle
//   boards ;
// ( s125g ) ignite_join_defuse_all_impl CALLED DIRECT over three local
//   event flavors -- the per-event fallback ( ignite forward , join + defuse
//   reverse , the protocol order pinned ) , the static ignite_all /
//   join_all / defuse_all batch and the single static
//   ignite_join_defuse_all -- plus the empty span ;
// ( s125h ) basic_dependency_graph_t::execute_resolution_wave VIA FACE --
//   the public run_all ( each wave through the protected member ) over a
//   drawn dag with the counted_event_t accounting : every event ignites /
//   joins / defuses exactly once , every node completes , the empty-graph
//   quiescent face ;
// ( s125i ) signal_dependency_graph_t::execute_resolution_wave VIA FACE --
//   the public run_one / run_all : the first wave == the
//   no-parent-or-no-child seed set , the convergence , nothing
//   unrecoverable , the empty-graph face ;
// ( s125j ) basic_uni_dependency_graph_of_t::execute_resolution_wave VIA
//   FACE -- the public run_all with my own event type ( the param pack
//   threads the log through the ctor + the callbacks , the defuse drives
//   the uni graph ) : the wave count == the dag height + 1 , every node
//   defuses exactly once ( the fired permutation ) , the quiescent re-run ;
// ( s125k ) signal_uni_dependency_graph_of_t::execute_resolution_wave VIA
//   FACE -- the public run_all over a drawn cycle shape : the taint set
//   stays incomplete , the independent pair completes , nothing
//   unrecoverable ;
// ( s125l ) state_to_str -- both overloads CALLED DIRECT : the five
//   enumerator names , the garbage + the cap both land on "unknown" , the
//   inf flavor 's underlying value .
// NOTE the garbage-edge faces stay out of this seat : the search kernels
// index the level / interval boards directly ( an out-of-range target is a
// bounds abort , not a skip ) and the toposort kernels assert their targets
// in-bounds -- the junk arms live in the dom rounds whose kernels own the
// skip rule . the cfg rows here are the clean generator draw ( in-range
// targets only ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s125_search_toposort_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s125_search_toposort_family_FILE_

#include "../../../search_breadth_first.hpp"
#include "../../../search_depth_first.hpp"
#include "../../../search_unreducibles.hpp"
#include "../../../stated_query.hpp"
#include "../../../toposort_acyclic.hpp"
#include "../../../toposort_scc.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// the local event flavors hoisted to namespace scope ( a local class
// may not carry member templates -- the auto-param faces need the scope )
struct pev_t {
  uintlen_t id{};
  void ignite(std::vector<uintlen_t> &lg) noexcept { lg.push_back(id * 3 + 0); }
  void join(std::vector<uintlen_t> &lg) noexcept { lg.push_back(id * 3 + 1); }
  void defuse(auto &, std::vector<uintlen_t> &lg) noexcept {
    lg.push_back(id * 3 + 2);
  }
};
struct bev_t {
  uintlen_t ph{};
  static void ignite_all(auto &&ev) noexcept {
    for (auto &e : ev)
      e.ph |= 1;
  }
  static void join_all(auto &&ev) noexcept {
    for (auto &e : ev)
      e.ph |= 2;
  }
  static void defuse_all(auto &&, auto &&ev) noexcept {
    for (auto &e : ev)
      e.ph |= 4;
  }
};
struct aev_t {
  uintlen_t ph{};
  static void ignite_join_defuse_all(auto &&, auto &&ev) noexcept {
    for (auto &e : ev)
      e.ph = 7;
  }
};
struct s125j_ev_t {
  base_node_id_t<pi_version_v> id{};
  s125j_ev_t(base_node_id_t<pi_version_v> i) noexcept : id(i) {}
  void ignite(std::vector<uintlen_t> &) noexcept {}
  void join(std::vector<uintlen_t> &) noexcept {}
  void defuse(auto &self_, std::vector<uintlen_t> &lg) noexcept {
    lg.push_back(id.index());
    self_.defuse(id, true, false, true);
  }
};

static void s125_search_toposort_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s125]\n");

  // ===== the shared cfg board ( the s125a-d arms ride the harness draw ) =====
  // the entries-first shuffled visit order , the reference dfs walk ( my own
  // recursion , the children in row order ) , the dominance /
  // post-dominance interval boards ( euler walks over the harness dominator
  // oracle + my own reversed-graph chk oracle from the drawn exits ) , and
  // the chain walks every interval predicate is cross checked against
  std::vector<uintlen_t> visit_order{};
  {
    std::vector<uint8_t> vseen(n, 0);
    for (uintlen_t e : c.entries) {
      visit_order.push_back(e);
      vseen[size_t(e)] = 1;
    }
    std::vector<uintlen_t> rest{};
    for (uintlen_t b = 0; b < n; ++b)
      if (!vseen[size_t(b)])
        rest.push_back(b);
    for (uintlen_t i = 0; i + 1 < rest.size(); ++i) {
      const uintlen_t j =
          uintlen_t(i + g_div.mod(rng(), uint64_t(rest.size() - i), seed));
      std::swap(rest[i], rest[j]);
    }
    for (uintlen_t b : rest)
      visit_order.push_back(b);
  }
  // the reference dfs -- the encoding is ( tag , ... ) : 0 entry ( parent ,
  // node , time ) , 1 tree / 2 back / 3 cross / 4 forward ( from , edge ,
  // to ) -- the edge the flat csr id ( the row begin + the slot ) -- 5 exit
  // ( parent , node , time )
  std::vector<uintlen_t> mbegin(n, 0), mend(n, 0), mparent(n, uintlen_t(-1));
  std::vector<uintlen_t> mstream{};
  uintlen_t mtimer{};
  {
    auto dfs_walk = [&](auto &&self, uintlen_t u) noexcept -> void {
      mbegin[u] = ++mtimer;
      mstream.push_back(0);
      mstream.push_back(mparent[size_t(u)]);
      mstream.push_back(u);
      mstream.push_back(mbegin[size_t(u)]);
      const uintlen_t row_begin = uintlen_t(f.succs_f.nodes_index[size_t(u)]);
      for (uintlen_t k = 0; k < c.raw_succs[size_t(u)].size(); ++k) {
        const uintlen_t v = c.raw_succs[size_t(u)][size_t(k)];
        const uintlen_t e = row_begin + k;
        if (!mbegin[size_t(v)]) {
          mparent[size_t(v)] = u;
          mstream.push_back(1);
          mstream.push_back(u);
          mstream.push_back(e);
          mstream.push_back(v);
          self(self, v);
          continue;
        }
        if (!mend[size_t(v)]) {
          mstream.push_back(2);
          mstream.push_back(u);
          mstream.push_back(e);
          mstream.push_back(v);
          continue;
        }
        if (mbegin[size_t(u)] < mbegin[size_t(v)]) {
          mstream.push_back(4);
          mstream.push_back(u);
          mstream.push_back(e);
          mstream.push_back(v);
          continue;
        }
        mstream.push_back(3);
        mstream.push_back(u);
        mstream.push_back(e);
        mstream.push_back(v);
      }
      mend[u] = ++mtimer;
      mstream.push_back(5);
      mstream.push_back(mparent[size_t(u)]);
      mstream.push_back(u);
      mstream.push_back(mend[size_t(u)]);
    };
    for (uintlen_t root : visit_order)
      if (!mbegin[size_t(root)]) {
        mparent[size_t(root)] = uintlen_t(-1);
        dfs_walk(dfs_walk, root);
      }
  }
  // the dominance / post-dominance interval boards ( the euler walks over
  // the dominator forests , the virtual roots dropped , the unreachable /
  // unexitable left unnumbered )
  std::vector<std::vector<uintlen_t>> pred_rows(n);
  std::vector<uintlen_t> exits{};
  for (uintlen_t b = 0; b < n; ++b) {
    for (uintlen_t v : c.raw_succs[size_t(b)])
      if (v < n)
        pred_rows[size_t(v)].push_back(b);
    if (c.raw_succs[size_t(b)].empty())
      exits.push_back(b);
  }
  ref_dominators_t post_ref(pred_rows, exits);
  std::vector<uintlen_t> dbegin(n, 0), dend(n, 0), pbegin(n, 0), pend(n, 0);
  {
    std::vector<std::vector<uintlen_t>> dom_kids(n), pdom_kids(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t d = ref.idom[size_t(b)];
      if (d != uintlen_t(-1) && d != ref.root)
        dom_kids[size_t(d)].push_back(b);
      const uintlen_t p = post_ref.idom[size_t(b)];
      if (p != uintlen_t(-1) && p != post_ref.root)
        pdom_kids[size_t(p)].push_back(b);
    }
    uintlen_t dt{}, pt{};
    auto dom_euler = [&](auto &&self, uintlen_t u) noexcept -> void {
      dbegin[size_t(u)] = ++dt;
      for (uintlen_t v : dom_kids[size_t(u)])
        self(self, v);
      dend[size_t(u)] = ++dt;
    };
    auto pdom_euler = [&](auto &&self, uintlen_t u) noexcept -> void {
      pbegin[size_t(u)] = ++pt;
      for (uintlen_t v : pdom_kids[size_t(u)])
        self(self, v);
      pend[size_t(u)] = ++pt;
    };
    for (uintlen_t r = 0; r < n; ++r)
      if (ref.idom[size_t(r)] == ref.root)
        dom_euler(dom_euler, r);
    for (uintlen_t r = 0; r < n; ++r)
      if (post_ref.idom[size_t(r)] == post_ref.root)
        pdom_euler(pdom_euler, r);
  }
  // the chain walks ( the harness idoms , my own postdom idoms , my dfs
  // parents ) -- the independent oracle every interval predicate must equal
  auto dom_chain = [&](uintlen_t dom, uintlen_t sub) noexcept -> bool {
    // the unvisited boards : the interval face claims nothing ( not even
    // the trivial self containment ) -- the chain walk agrees
    if (!dbegin[size_t(sub)] || !dbegin[size_t(dom)])
      return false;
    uintlen_t runner = sub;
    while (runner != uintlen_t(-1)) {
      if (runner == dom)
        return true;
      const uintlen_t up = ref.idom[size_t(runner)];
      if (up == runner)
        break; // the virtual root 's self idom
      runner = up;
    }
    return false;
  };
  auto pdom_chain = [&](uintlen_t dom, uintlen_t sub) noexcept -> bool {
    if (!pbegin[size_t(sub)] || !pbegin[size_t(dom)])
      return false;
    uintlen_t runner = sub;
    while (runner != uintlen_t(-1)) {
      if (runner == dom)
        return true;
      const uintlen_t up = post_ref.idom[size_t(runner)];
      if (up == runner)
        break;
      runner = up;
    }
    return false;
  };
  auto dfs_chain = [&](uintlen_t anc, uintlen_t sub) noexcept -> bool {
    uintlen_t runner = sub;
    while (runner != uintlen_t(-1)) {
      if (runner == anc)
        return true;
      runner = mparent[size_t(runner)];
    }
    return false;
  };
  {
    auto dom_of = [&](uintlen_t a, uintlen_t b) noexcept -> bool {
      if (!dbegin[size_t(a)] || !dbegin[size_t(b)])
        return false;
      return dbegin[size_t(a)] <= dbegin[size_t(b)] &&
             dend[size_t(b)] <= dend[size_t(a)];
    };
    auto pdom_of = [&](uintlen_t a, uintlen_t b) noexcept -> bool {
      if (!pbegin[size_t(a)] || !pbegin[size_t(b)])
        return false;
      return pbegin[size_t(a)] <= pbegin[size_t(b)] &&
             pend[size_t(b)] <= pend[size_t(a)];
    };
    auto dfs_anc = [&](uintlen_t a, uintlen_t b) noexcept -> bool {
      if (!mbegin[size_t(a)] || !mbegin[size_t(b)])
        return false;
      return mbegin[size_t(a)] <= mbegin[size_t(b)] &&
             mend[size_t(b)] <= mend[size_t(a)];
    };
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b = 0; b < n; ++b) {
        if (dom_of(a, b) != dom_chain(a, b))
          fail("board-dom-interval", seed);
        if (pdom_of(a, b) != pdom_chain(a, b))
          fail("board-pdom-interval", seed);
        if (dfs_anc(a, b) != dfs_chain(a, b))
          fail("board-dfs-interval", seed);
      }
    g_checks++;
  }

  // ( s125a ) the breadth-first family -- the two kernels vs the manual
  // queue walk ( the levels / parents / order / the return pair and the
  // entry / tree / visited edge streams ) , the unreachable sweep vs the
  // brute closure , the degenerate boards
  {
    std::vector<uintlen_t> olevel(n, 0), oparent(n, uintlen_t(-1)), oorder{};
    std::vector<uintlen_t> oentry{}, otree{}, ovisited{};
    uintlen_t omax_level{};
    {
      uintlen_t qi = 0;
      for (uintlen_t root : visit_order) {
        if (olevel[size_t(root)])
          continue;
        oparent[size_t(root)] = uintlen_t(-1);
        olevel[size_t(root)] = 1;
        omax_level = std::max(omax_level, uintlen_t(1));
        oorder.push_back(root);
        // one continuous queue walk ( the kernel 's fifo spans the seeds )
        for (; qi < oorder.size(); ++qi) {
          const uintlen_t u = oorder[size_t(qi)];
          const uintlen_t lvl = olevel[size_t(u)];
          oentry.push_back(oparent[size_t(u)]);
          oentry.push_back(u);
          oentry.push_back(lvl);
          const uintlen_t row_begin =
              uintlen_t(f.succs_f.nodes_index[size_t(u)]);
          for (uintlen_t k = 0; k < c.raw_succs[size_t(u)].size(); ++k) {
            const uintlen_t v = c.raw_succs[size_t(u)][size_t(k)];
            if (olevel[size_t(v)]) {
              ovisited.push_back(u);
              ovisited.push_back(row_begin + k);
              ovisited.push_back(v);
              continue;
            }
            oparent[size_t(v)] = u;
            olevel[size_t(v)] = lvl + 1;
            omax_level = std::max(omax_level, lvl + 1);
            oorder.push_back(v);
            otree.push_back(u);
            otree.push_back(row_begin + k);
            otree.push_back(v);
          }
        }
      }
    }
    {
      std::vector<uintlen_t> level(n, 0), order(n, 0), parent(n, uintlen_t(-1));
      std::vector<uintlen_t> centry{}, ctree{}, cvisited{};
      const auto [mx, cnt] =
          calculate_breadth_first_levels_and_parent<pi_version_v>(
              level, order, parent, f.succs_f, visit_order,
              [&](uintlen_t p, uintlen_t nd, uintlen_t lv) noexcept {
                centry.push_back(p);
                centry.push_back(nd);
                centry.push_back(lv);
              },
              [&](edge_id_t<pi_version_v> edge_id) noexcept {
                ctree.push_back(edge_id.from);
                ctree.push_back(edge_id.index);
                ctree.push_back(edge_id.to);
              },
              [&](edge_id_t<pi_version_v> edge_id) noexcept {
                cvisited.push_back(edge_id.from);
                cvisited.push_back(edge_id.index);
                cvisited.push_back(edge_id.to);
              });
      if (mx != omax_level || cnt != uintlen_t(oorder.size()))
        fail("bfs-parent-return", seed);
      for (uintlen_t b = 0; b < n; ++b)
        if (level[size_t(b)] != olevel[size_t(b)] ||
            parent[size_t(b)] != oparent[size_t(b)])
          fail("bfs-parent-arrays", seed);
      for (uintlen_t i = 0; i < oorder.size(); ++i)
        if (order[size_t(i)] != oorder[size_t(i)])
          fail("bfs-parent-order", seed);
      if (centry != oentry || ctree != otree || cvisited != ovisited)
        fail("bfs-parent-streams", seed);
      g_checks++;
    }
    {
      // the no-parent variant vs the projected entry stream
      std::vector<uintlen_t> level(n, 0), order(n, 0);
      std::vector<uintlen_t> centry2{}, ctree2{}, cvisited2{};
      const auto [mx2, cnt2] =
          calculate_breadth_first_levels_no_parent<pi_version_v>(
              level, order, f.succs_f, visit_order,
              [&](uintlen_t nd, uintlen_t lv) noexcept {
                centry2.push_back(nd);
                centry2.push_back(lv);
              },
              [&](edge_id_t<pi_version_v> edge_id) noexcept {
                ctree2.push_back(edge_id.from);
                ctree2.push_back(edge_id.index);
                ctree2.push_back(edge_id.to);
              },
              [&](edge_id_t<pi_version_v> edge_id) noexcept {
                cvisited2.push_back(edge_id.from);
                cvisited2.push_back(edge_id.index);
                cvisited2.push_back(edge_id.to);
              });
      if (mx2 != omax_level || cnt2 != uintlen_t(oorder.size()))
        fail("bfs-noparent-return", seed);
      for (uintlen_t b = 0; b < n; ++b)
        if (level[size_t(b)] != olevel[size_t(b)])
          fail("bfs-noparent-levels", seed);
      const uintlen_t bevents = uintlen_t(oentry.size() / 3);
      if (centry2.size() != size_t(2 * bevents))
        fail("bfs-noparent-entry-size", seed);
      for (uintlen_t e = 0; e < bevents; ++e)
        if (centry2[size_t(2 * e)] != oentry[size_t(3 * e + 1)] ||
            centry2[size_t(2 * e + 1)] != oentry[size_t(3 * e + 2)])
          fail("bfs-noparent-entry", seed);
      if (ctree2 != otree || cvisited2 != ovisited)
        fail("bfs-noparent-streams", seed);
      g_checks++;
    }
    {
      // for_each_unreachable_block vs the brute closure ( the
      // empty-entries draw : the whole board goes dark )
      std::vector<uintlen_t> entries = c.entries;
      if (g_div.mod(rng(), 5, seed) == 0)
        entries.clear();
      std::vector<uintlen_t> rlevel(n, 0);
      for (uintlen_t root : entries) {
        if (rlevel[size_t(root)])
          continue;
        rlevel[size_t(root)] = 1;
        std::vector<uintlen_t> work{root};
        while (!work.empty()) {
          const uintlen_t u = work.back();
          work.pop_back();
          for (uintlen_t v : c.raw_succs[size_t(u)])
            if (!rlevel[size_t(v)]) {
              rlevel[size_t(v)] = 1;
              work.push_back(v);
            }
        }
      }
      std::vector<uintlen_t> cunreach{};
      const uintlen_t ucount = for_each_unreachable_block<pi_version_v>(
          f.succs_f, entries,
          [&](uintlen_t nd) noexcept { cunreach.push_back(nd); });
      uintlen_t want_unreachable{};
      for (uintlen_t b = 0; b < n; ++b)
        if (!rlevel[size_t(b)])
          ++want_unreachable;
      if (ucount != want_unreachable ||
          cunreach.size() != size_t(want_unreachable))
        fail("unreachable-count", seed);
      for (uintlen_t i = 0; i < cunreach.size(); ++i) {
        if (cunreach[size_t(i)] >= n || rlevel[size_t(cunreach[size_t(i)])])
          fail("unreachable-member", seed);
        if (i && cunreach[size_t(i - 1)] >= cunreach[size_t(i)])
          fail("unreachable-order", seed);
      }
      g_checks++;
    }
    {
      // the degenerate boards : the empty , the lone , the self-looped
      const auto zrows = std::vector<std::vector<uintlen_t>>{};
      const auto zforest = make_basic_forest<pi_version_v>(zrows);
      std::vector<uintlen_t> zl{}, zo{}, zp{};
      const auto [zmx, zcnt] =
          calculate_breadth_first_levels_and_parent<pi_version_v>(
              zl, zo, zp, zforest, std::vector<uintlen_t>{},
              [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
              [](edge_id_t<pi_version_v>) noexcept {},
              [](edge_id_t<pi_version_v>) noexcept {});
      if (zmx || zcnt)
        fail("bfs-empty", seed);
      const auto lrows =
          std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{}};
      const auto lforest = make_basic_forest<pi_version_v>(lrows);
      std::vector<uintlen_t> ll(1, 0), lo(1, 0), lp(1, uintlen_t(-1));
      const auto [lmx, lcnt] =
          calculate_breadth_first_levels_and_parent<pi_version_v>(
              ll, lo, lp, lforest, std::vector<uintlen_t>{0},
              [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
              [](edge_id_t<pi_version_v>) noexcept {},
              [](edge_id_t<pi_version_v>) noexcept {});
      if (lmx != 1 || lcnt != 1 || ll[0] != 1 || lo[0] != 0 ||
          lp[0] != uintlen_t(-1))
        fail("bfs-lone", seed);
      const auto srows =
          std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}};
      const auto sforest = make_basic_forest<pi_version_v>(srows);
      std::vector<uintlen_t> sl(1, 0), so(1, 0), sp(1, uintlen_t(-1));
      std::vector<uintlen_t> svis{};
      const auto [smx, scnt] =
          calculate_breadth_first_levels_and_parent<pi_version_v>(
              sl, so, sp, sforest, std::vector<uintlen_t>{0},
              [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
              [](edge_id_t<pi_version_v>) noexcept {},
              [&](edge_id_t<pi_version_v> edge_id) noexcept {
                svis.push_back(edge_id.from);
                svis.push_back(edge_id.index);
                svis.push_back(edge_id.to);
              });
      if (smx != 1 || scnt != 1 || sl[0] != 1 || so[0] != 0 ||
          sp[0] != uintlen_t(-1))
        fail("bfs-self", seed);
      if (svis != std::vector<uintlen_t>{0, 0, 0})
        fail("bfs-self-visited", seed);
      g_checks++;
    }
  }

  // ( s125b ) the depth-first intervals -- the callback overload vs my
  // recursive reference walk ( the boards , the timer , the six streams ) ,
  // the nesting law , the dummy overload , the degenerate boards
  {
    std::vector<uintlen_t> lbegin(n, 0), lend(n, 0), lparent(n, uintlen_t(-1));
    std::vector<uintlen_t> lstream{};
    const uintlen_t ltimer = calculate_depth_first_intervals<pi_version_v>(
        lbegin, lend, lparent, f.succs_f, visit_order,
        [&](uintlen_t p, uintlen_t nd, uintlen_t tm) noexcept {
          lstream.push_back(0);
          lstream.push_back(p);
          lstream.push_back(nd);
          lstream.push_back(tm);
        },
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          lstream.push_back(1);
          lstream.push_back(edge_id.from);
          lstream.push_back(edge_id.index);
          lstream.push_back(edge_id.to);
        },
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          lstream.push_back(2);
          lstream.push_back(edge_id.from);
          lstream.push_back(edge_id.index);
          lstream.push_back(edge_id.to);
        },
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          lstream.push_back(3);
          lstream.push_back(edge_id.from);
          lstream.push_back(edge_id.index);
          lstream.push_back(edge_id.to);
        },
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          lstream.push_back(4);
          lstream.push_back(edge_id.from);
          lstream.push_back(edge_id.index);
          lstream.push_back(edge_id.to);
        },
        [&](uintlen_t p, uintlen_t nd, uintlen_t tm) noexcept {
          lstream.push_back(5);
          lstream.push_back(p);
          lstream.push_back(nd);
          lstream.push_back(tm);
        });
    if (ltimer != mtimer)
      fail("dfs-timer", seed);
    for (uintlen_t b = 0; b < n; ++b)
      if (lbegin[size_t(b)] != mbegin[size_t(b)] ||
          lend[size_t(b)] != mend[size_t(b)] ||
          lparent[size_t(b)] != mparent[size_t(b)])
        fail("dfs-intervals", seed);
    if (lstream != mstream)
      fail("dfs-streams", seed);
    g_checks++;
    // the nesting law : the interval containment answers the parent chain
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b = 0; b < n; ++b) {
        const bool ivl = lbegin[size_t(a)] <= lbegin[size_t(b)] &&
                         lend[size_t(b)] <= lend[size_t(a)];
        if (ivl != dfs_chain(a, b))
          fail("dfs-nesting", seed);
      }
    g_checks++;
    // the dummy-callback overload answers the same boards
    std::vector<uintlen_t> lbegin2(n, 0), lend2(n, 0),
        lparent2(n, uintlen_t(-1));
    const uintlen_t ltimer2 = calculate_depth_first_intervals<pi_version_v>(
        lbegin2, lend2, lparent2, f.succs_f, visit_order);
    if (ltimer2 != mtimer)
      fail("dfs-dummy-timer", seed);
    for (uintlen_t b = 0; b < n; ++b)
      if (lbegin2[size_t(b)] != mbegin[size_t(b)] ||
          lend2[size_t(b)] != mend[size_t(b)] ||
          lparent2[size_t(b)] != mparent[size_t(b)])
        fail("dfs-dummy-intervals", seed);
    g_checks++;
    {
      // the degenerate boards : the empty , the lone , the self-loop , the
      // chain
      const auto zrows = std::vector<std::vector<uintlen_t>>{};
      const auto zforest = make_basic_forest<pi_version_v>(zrows);
      std::vector<uintlen_t> zb{}, ze{}, zp{};
      const uintlen_t zt = calculate_depth_first_intervals<pi_version_v>(
          zb, ze, zp, zforest, std::vector<uintlen_t>{});
      if (zt)
        fail("dfs-empty", seed);
      const auto lrows =
          std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{}};
      const auto lforest = make_basic_forest<pi_version_v>(lrows);
      std::vector<uintlen_t> lb(1, 0), le(1, 0), lpar(1, uintlen_t(-1));
      const uintlen_t lt = calculate_depth_first_intervals<pi_version_v>(
          lb, le, lpar, lforest, std::vector<uintlen_t>{0});
      if (lt != 2 || lb[0] != 1 || le[0] != 2 || lpar[0] != uintlen_t(-1))
        fail("dfs-lone", seed);
      const auto srows =
          std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}};
      const auto sforest = make_basic_forest<pi_version_v>(srows);
      std::vector<uintlen_t> sb(1, 0), se(1, 0), spar(1, uintlen_t(-1));
      uintlen_t backs = 0;
      const uintlen_t stimer = calculate_depth_first_intervals<pi_version_v>(
          sb, se, spar, sforest, std::vector<uintlen_t>{0},
          [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
          [](edge_id_t<pi_version_v>) noexcept {},
          [&](edge_id_t<pi_version_v>) noexcept { ++backs; },
          [](edge_id_t<pi_version_v>) noexcept {},
          [](edge_id_t<pi_version_v>) noexcept {},
          [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
      if (stimer != 2 || backs != 1 || sb[0] != 1 || se[0] != 2)
        fail("dfs-self", seed);
      const uintlen_t cn = uintlen_t(3 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uintlen_t>> chain(cn);
      for (uintlen_t i = 0; i + 1 < cn; ++i)
        chain[size_t(i)].push_back(i + 1);
      const auto cforest = make_basic_forest<pi_version_v>(chain);
      std::vector<uintlen_t> cb(cn, 0), ce(cn, 0), cp(cn, uintlen_t(-1));
      std::vector<uintlen_t> cvisit{};
      for (uintlen_t i = 0; i < cn; ++i)
        cvisit.push_back(i);
      const uintlen_t ct = calculate_depth_first_intervals<pi_version_v>(
          cb, ce, cp, cforest, cvisit);
      if (ct != 2 * cn)
        fail("dfs-chain-timer", seed);
      for (uintlen_t i = 0; i < cn; ++i) {
        if (cb[size_t(i)] != i + 1 || ce[size_t(i)] != 2 * cn - i)
          fail("dfs-chain-intervals", seed);
        if (i && cp[size_t(i)] != i - 1)
          fail("dfs-chain-parent", seed);
      }
      g_checks++;
    }
  }

  // ( s125c ) calculate_depth_first_intervals_given_both_dominance_intervals
  // -- the dominance / post-dominance interval boards are the inputs ( cross
  // checked above ) , the structured / dominated flag on every edge event
  // is recomputed by the chain walks alone
  {
    std::vector<uintlen_t> gbegin(n, 0), gend(n, 0), gparent(n, uintlen_t(-1));
    std::vector<uintlen_t> gstream{};
    const uintlen_t gtimer =
        calculate_depth_first_intervals_given_both_dominance_intervals<
            pi_version_v>(
            dbegin, dend, pbegin, pend, gbegin, gend, gparent, f.succs_f,
            visit_order,
            [&](uintlen_t p, uintlen_t nd, uintlen_t tm) noexcept {
              gstream.push_back(0);
              gstream.push_back(p);
              gstream.push_back(nd);
              gstream.push_back(tm);
            },
            [&](edge_id_t<pi_version_v> edge_id, bool structured) noexcept {
              gstream.push_back(1);
              gstream.push_back(edge_id.from);
              gstream.push_back(edge_id.index);
              gstream.push_back(edge_id.to);
              gstream.push_back(structured ? uintlen_t(1) : 0);
            },
            [&](edge_id_t<pi_version_v> edge_id, bool dominated) noexcept {
              gstream.push_back(2);
              gstream.push_back(edge_id.from);
              gstream.push_back(edge_id.index);
              gstream.push_back(edge_id.to);
              gstream.push_back(dominated ? uintlen_t(1) : 0);
            },
            [&](edge_id_t<pi_version_v> edge_id, bool structured) noexcept {
              gstream.push_back(3);
              gstream.push_back(edge_id.from);
              gstream.push_back(edge_id.index);
              gstream.push_back(edge_id.to);
              gstream.push_back(structured ? uintlen_t(1) : 0);
            },
            [&](edge_id_t<pi_version_v> edge_id, bool structured) noexcept {
              gstream.push_back(4);
              gstream.push_back(edge_id.from);
              gstream.push_back(edge_id.index);
              gstream.push_back(edge_id.to);
              gstream.push_back(structured ? uintlen_t(1) : 0);
            },
            [&](uintlen_t p, uintlen_t nd, uintlen_t tm) noexcept {
              gstream.push_back(5);
              gstream.push_back(p);
              gstream.push_back(nd);
              gstream.push_back(tm);
            });
    // the walk itself must answer the plain dfs ( my mirror 's boards )
    if (gtimer != mtimer)
      fail("given-both-timer", seed);
    for (uintlen_t b = 0; b < n; ++b)
      if (gbegin[size_t(b)] != mbegin[size_t(b)] ||
          gend[size_t(b)] != mend[size_t(b)] ||
          gparent[size_t(b)] != mparent[size_t(b)])
        fail("given-both-intervals", seed);
    // the flag stream : the replay walk re-discovers the same tree ( its
    // own seen board , the entry / exit values read off my mirror 's final
    // boards ) , every flag from the chains -- back iff the target is a
    // dfs-ancestor-or-self of the source ( the interval containment )
    std::vector<uintlen_t> wstream{};
    {
      auto structured_m = [&](uintlen_t u, uintlen_t v) noexcept -> bool {
        return dom_chain(u, v) || dom_chain(v, u) || pdom_chain(v, u);
      };
      std::vector<uint8_t> seen(n, 0);
      auto replay = [&](auto &&self, uintlen_t u) noexcept -> void {
        seen[size_t(u)] = 1;
        wstream.push_back(0);
        wstream.push_back(mparent[size_t(u)]);
        wstream.push_back(u);
        wstream.push_back(mbegin[size_t(u)]);
        const uintlen_t row_begin = uintlen_t(f.succs_f.nodes_index[size_t(u)]);
        for (uintlen_t k = 0; k < c.raw_succs[size_t(u)].size(); ++k) {
          const uintlen_t v = c.raw_succs[size_t(u)][size_t(k)];
          const uintlen_t e = row_begin + k;
          if (!seen[size_t(v)]) {
            wstream.push_back(1);
            wstream.push_back(u);
            wstream.push_back(e);
            wstream.push_back(v);
            wstream.push_back(structured_m(u, v) ? uintlen_t(1) : 0);
            self(self, v);
            continue;
          }
          const bool v_anc = mbegin[size_t(v)] <= mbegin[size_t(u)] &&
                             mend[size_t(u)] <= mend[size_t(v)];
          const uintlen_t tag =
              v_anc ? 2 : ((mbegin[size_t(u)] < mbegin[size_t(v)]) ? 4 : 3);
          wstream.push_back(tag);
          wstream.push_back(u);
          wstream.push_back(e);
          wstream.push_back(v);
          wstream.push_back((tag == 2)
                                ? (dom_chain(v, u) ? uintlen_t(1) : 0)
                                : (structured_m(u, v) ? uintlen_t(1) : 0));
        }
        wstream.push_back(5);
        wstream.push_back(mparent[size_t(u)]);
        wstream.push_back(u);
        wstream.push_back(mend[size_t(u)]);
      };
      for (uintlen_t root : visit_order)
        if (!seen[size_t(root)])
          replay(replay, root);
    }
    if (gstream != wstream)
      fail("given-both-stream", seed);
    g_checks++;
  }

  // ( s125d ) the reducible trio -- the classification from my dfs-parent
  // chain + the dominator chain , the for_each streams / the count , the
  // count-only wrapper , the dsu union vs the brute closure ; the
  // visit-range faces : the full board + a drawn subset
  {
    auto dfs_anc = [&](uintlen_t a, uintlen_t b) noexcept -> bool {
      if (!mbegin[size_t(a)] || !mbegin[size_t(b)])
        return false;
      return mbegin[size_t(a)] <= mbegin[size_t(b)] &&
             mend[size_t(b)] <= mend[size_t(a)];
    };
    const auto unred_round = [&](const auto &vr) noexcept {
      std::vector<uintlen_t> cunred{}, cred{};
      const uintlen_t kcount =
          for_each_unreducibles_given_depth_first_and_dominance_intervals<
              pi_version_v>(
              dbegin, dend, mbegin, mend, f.succs_f, vr,
              [&](edge_id_t<pi_version_v> edge_id) noexcept {
                cunred.push_back(edge_id.from);
                cunred.push_back(edge_id.index);
                cunred.push_back(edge_id.to);
              },
              [&](edge_id_t<pi_version_v> edge_id, bool is_anc,
                  bool is_dom) noexcept {
                cred.push_back(edge_id.from);
                cred.push_back(edge_id.index);
                cred.push_back(edge_id.to);
                cred.push_back(is_anc ? uintlen_t(1) : 0);
                cred.push_back(is_dom ? uintlen_t(1) : 0);
              });
      uintlen_t want_count{};
      std::vector<uintlen_t> wunred{}, wred{};
      for (uintlen_t u : vr) {
        const uintlen_t row_begin = uintlen_t(f.succs_f.nodes_index[size_t(u)]);
        for (uintlen_t k = 0; k < c.raw_succs[size_t(u)].size(); ++k) {
          const uintlen_t v = c.raw_succs[size_t(u)][size_t(k)];
          const uintlen_t e = row_begin + k;
          const bool is_anc = dfs_anc(v, u);
          const bool is_dom = dom_chain(v, u);
          if (!is_anc || is_dom) {
            wred.push_back(u);
            wred.push_back(e);
            wred.push_back(v);
            wred.push_back(is_anc ? uintlen_t(1) : 0);
            wred.push_back(is_dom ? uintlen_t(1) : 0);
            continue;
          }
          ++want_count;
          wunred.push_back(u);
          wunred.push_back(e);
          wunred.push_back(v);
        }
      }
      if (kcount != want_count)
        fail("unreducible-count", seed);
      if (cunred != wunred || cred != wred)
        fail("unreducible-streams", seed);
      g_checks++;
      // the count-only wrapper
      const uintlen_t ccount =
          count_unreducibles_given_dfs_and_dominance_intervals<pi_version_v>(
              dbegin, dend, mbegin, mend, f.succs_f, vr);
      if (ccount != want_count)
        fail("unreducible-count-only", seed);
      g_checks++;
      // the dsu union == the brute closure of the unreducible edges
      std::vector<uintlen_t> store((size_t)(n) * 2, 0);
      disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      union_unreducibles_given_depth_first_and_dominance_intervals<
          pi_version_v>(dsu, dbegin, dend, mbegin, mend, f.succs_f, vr);
      std::vector<uintlen_t> brute((size_t)(n));
      for (uintlen_t i = 0; i < n; ++i)
        brute[size_t(i)] = i;
      auto bfind = [&](uintlen_t x) noexcept {
        while (brute[size_t(x)] != x)
          x = brute[size_t(x)];
        return x;
      };
      for (uintlen_t i = 0; i + 2 < wunred.size(); i += 3)
        brute[size_t(bfind(wunred[size_t(i)]))] = bfind(wunred[size_t(i + 2)]);
      for (uintlen_t a = 0; a < n; ++a)
        for (uintlen_t b = 0; b < n; ++b)
          if (dsu.is_united(a, b) != (bfind(a) == bfind(b)))
            fail("unreducible-union", seed);
      g_checks++;
    };
    // the full board
    unred_round(std::views::iota(uintlen_t(0), n));
    // the drawn subset board ( the visit range is whatever the caller
    // feeds -- the classification only sees those rows )
    {
      std::vector<uintlen_t> vr{};
      for (uintlen_t b = 0; b < n; ++b)
        if (g_div.mod(rng(), 2, seed) == 0)
          vr.push_back(b);
      for (uintlen_t i = 0; i + 1 < vr.size(); ++i) {
        const uintlen_t j =
            uintlen_t(i + g_div.mod(rng(), uint64_t(vr.size() - i), seed));
        std::swap(vr[i], vr[j]);
      }
      unred_round(vr);
    }
    {
      // the degenerate boards : the empty graph , the self-looped singleton
      const auto zrows = std::vector<std::vector<uintlen_t>>{};
      const auto zforest = make_basic_forest<pi_version_v>(zrows);
      std::vector<uintlen_t> zb{}, ze{}, cb{}, ce{};
      const uintlen_t zc =
          count_unreducibles_given_dfs_and_dominance_intervals<pi_version_v>(
              zb, ze, cb, ce, zforest,
              std::views::iota(uintlen_t(0), uintlen_t(0)));
      if (zc)
        fail("unreducible-empty", seed);
      // the self-looped singleton : the self edge is dfs-ancestral AND
      // self-dominating -- reducible , nothing unreducible
      const auto srows =
          std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}};
      const auto sforest = make_basic_forest<pi_version_v>(srows);
      ref_dominators_t sref(srows, std::vector<uintlen_t>{0});
      if (sref.idom[0] != sref.root)
        fail("unreducible-self-root", seed);
      std::vector<uintlen_t> sdb(1, 1), sde(1, 2), smb(1, 1), sme(1, 2);
      const uintlen_t scount =
          count_unreducibles_given_dfs_and_dominance_intervals<pi_version_v>(
              sdb, sde, smb, sme, sforest,
              std::views::iota(uintlen_t(0), uintlen_t(1)));
      if (scount)
        fail("unreducible-self-count", seed);
      std::vector<uintlen_t> sred{};
      const uintlen_t sc2 =
          for_each_unreducibles_given_depth_first_and_dominance_intervals<
              pi_version_v>(
              sdb, sde, smb, sme, sforest,
              std::views::iota(uintlen_t(0), uintlen_t(1)),
              [](edge_id_t<pi_version_v>) noexcept {},
              [&](edge_id_t<pi_version_v>, bool is_anc, bool is_dom) noexcept {
                sred.push_back(is_anc ? uintlen_t(1) : 0);
                sred.push_back(is_dom ? uintlen_t(1) : 0);
              });
      if (sc2)
        fail("unreducible-self-count2", seed);
      if (sred != std::vector<uintlen_t>{1, 1})
        fail("unreducible-self-flags", seed);
      g_checks++;
    }
  }

  // ( s125e ) the acyclic kahn family -- the whole battery per board : the
  // brute kahn schedule , the five faces , the events stream mirror , the
  // leftover class split and the early-exit bound sweep
  {
    const auto acyclic_face = [&](const std::vector<std::vector<uintlen_t>>
                                      &ssuccs) noexcept {
      const uintlen_t sn = uintlen_t(ssuccs.size());
      const auto sf = make_basic_forest<pi_version_v>(ssuccs);
      std::vector<uintlen_t> prefix(sn + 1, 0);
      for (uintlen_t u = 0; u < sn; ++u)
        prefix[size_t(u) + 1] =
            prefix[size_t(u)] + uintlen_t(ssuccs[size_t(u)].size());
      // the brute kahn schedule ( the seeds in ascending id order )
      std::vector<uintlen_t> in_deg(sn, 0);
      for (uintlen_t u = 0; u < sn; ++u)
        for (uintlen_t v : ssuccs[size_t(u)])
          in_deg[size_t(v)]++;
      std::vector<uintlen_t> bque(sn, 0);
      uintlen_t bhead{}, btail{};
      for (uintlen_t i = 0; i < sn; ++i) {
        bque[size_t(bhead)] = i;
        bhead += !in_deg[size_t(i)];
      }
      std::vector<uintlen_t> wave_of(sn, 0);
      std::vector<uintlen_t> bstarts{};
      uintlen_t bwaves{};
      while (bhead != btail) {
        ++bwaves;
        bstarts.push_back(btail);
        const uintlen_t stop = bhead;
        for (uintlen_t qi = btail; qi < stop; ++qi) {
          const uintlen_t u = bque[size_t(qi)];
          wave_of[size_t(u)] = bwaves;
          for (uintlen_t v : ssuccs[size_t(u)])
            if (!--in_deg[size_t(v)])
              bque[size_t(bhead++)] = v;
        }
        btail = stop;
      }
      // the leftover class : the dequeued prefix == the complement of
      // the closure from the on-cycle nodes ( the brute self-reach )
      {
        std::vector<uint8_t> oncyc(sn, 0);
        for (uintlen_t u = 0; u < sn; ++u) {
          std::vector<uint8_t> seen(sn, 0);
          std::vector<uintlen_t> stack{u};
          while (!stack.empty()) {
            const uintlen_t x = stack.back();
            stack.pop_back();
            for (uintlen_t v : ssuccs[size_t(x)]) {
              if (v == u)
                oncyc[size_t(u)] = 1;
              if (!seen[size_t(v)]) {
                seen[size_t(v)] = 1;
                stack.push_back(v);
              }
            }
          }
        }
        std::vector<uint8_t> tainted(sn, 0);
        std::vector<uintlen_t> stack{};
        for (uintlen_t u = 0; u < sn; ++u)
          if (oncyc[size_t(u)])
            stack.push_back(u);
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          if (tainted[size_t(u)])
            continue;
          tainted[size_t(u)] = 1;
          for (uintlen_t v : ssuccs[size_t(u)])
            stack.push_back(v);
        }
        for (uintlen_t i = 0; i < sn; ++i)
          if ((wave_of[size_t(i)] != 0) == bool(tainted[size_t(i)]))
            fail("acyclic-leftover-class", seed);
        g_checks++;
      }
      // sequenced_components : [ wave_of ( n ) , order + -1 pad ]
      {
        const auto [sq, wc] =
            calculate_acyclic_graph_sequenced_components<pi_version_v>(sf);
        if (wc != intlen_t(bwaves))
          fail("acyclic-seq-waves", seed);
        for (uintlen_t i = 0; i < sn; ++i) {
          if (sq[size_t(i)] != intlen_t(wave_of[size_t(i)]))
            fail("acyclic-seq-numbers", seed);
          const uintlen_t want = (i < btail) ? bque[size_t(i)] : uintlen_t(-1);
          if (sq[size_t(sn + i)] != intlen_t(want))
            fail("acyclic-seq-order", seed);
        }
        g_checks++;
      }
      // the topological twin ( the uintlen_t flavor )
      {
        const auto [sq, wc] =
            calculate_acyclic_graph_topological_sort_sequenced_components<
                pi_version_v>(sf);
        if (wc != bwaves)
          fail("acyclic-topo-seq-waves", seed);
        for (uintlen_t i = 0; i < sn; ++i) {
          if (sq[size_t(i)] != wave_of[size_t(i)])
            fail("acyclic-topo-seq-numbers", seed);
          const uintlen_t want = (i < btail) ? bque[size_t(i)] : uintlen_t(-1);
          if (sq[size_t(sn + i)] != want)
            fail("acyclic-topo-seq-order", seed);
        }
        g_checks++;
      }
      // the components pair : ( order + -1 pad , waves )
      {
        const auto [tq, wc] =
            calculate_acyclic_graph_topological_sort_components<pi_version_v>(
                sf);
        if (wc != bwaves)
          fail("acyclic-topo-waves", seed);
        for (uintlen_t i = 0; i < sn; ++i) {
          const uintlen_t want = (i < btail) ? bque[size_t(i)] : uintlen_t(-1);
          if (tq[size_t(i)] != want)
            fail("acyclic-topo-order", seed);
        }
        g_checks++;
      }
      // the waves forest : edges = the order , the row starts = the wave
      // boundaries , the rows partition the order
      {
        const auto wf =
            calculate_acyclic_graph_topological_sort_waves<pi_version_v>(sf);
        if (wf.edge_count() != btail)
          fail("acyclic-waves-edge-count", seed);
        for (uintlen_t i = 0; i < btail; ++i)
          if (wf.edges[size_t(i)] != bque[size_t(i)])
            fail("acyclic-waves-order", seed);
        if (wf.nodes_index.size() != bstarts.size())
          fail("acyclic-waves-count", seed);
        for (uintlen_t k = 0; k < bstarts.size(); ++k)
          if (wf.nodes_index[size_t(k)] != bstarts[size_t(k)])
            fail("acyclic-waves-starts", seed);
        for (uintlen_t k = 0; k < bstarts.size(); ++k) {
          const uintlen_t beg = bstarts[size_t(k)];
          const uintlen_t end =
              (k + 1 < bstarts.size()) ? bstarts[size_t(k + 1)] : btail;
          for (uintlen_t qi = beg; qi < end; ++qi)
            if (wave_of[size_t(bque[size_t(qi)])] != k + 1)
              fail("acyclic-waves-row", seed);
        }
        g_checks++;
      }
      // the events kernel : the manual walk mirror ( the same kahn
      // discipline , the degrees pre-increment on found / post- decrement
      // on remove ) -- the encoding is ( tag , a , b , c , d ) : 0
      // edge_found ( e , from , to , degree ) , 1 node_found ( node ,
      // degree ) , 2 node_entry ( node ) , 3 node_exit ( node ) , 4
      // edge_remove ( e , from , to , degree ) , 5 wave_entry ( w ,
      // size , first , last ) , 6 wave_exit ( w , size , first , last )
      {
        std::vector<uintlen_t> wstream{};
        {
          std::vector<uintlen_t> ideg(sn, 0);
          auto wrec = [&](uintlen_t tag, uintlen_t a, uintlen_t b, uintlen_t cc,
                          uintlen_t d) noexcept {
            wstream.push_back(tag);
            wstream.push_back(a);
            wstream.push_back(b);
            wstream.push_back(cc);
            wstream.push_back(d);
          };
          for (uintlen_t u = 0; u < sn; ++u)
            for (uintlen_t k = 0; k < ssuccs[size_t(u)].size(); ++k) {
              const uintlen_t v = ssuccs[size_t(u)][size_t(k)];
              wrec(0, prefix[size_t(u)] + k, u, v, ideg[size_t(v)]++);
            }
          std::vector<uintlen_t> que(sn, 0);
          uintlen_t head{}, tail{};
          for (uintlen_t i = 0; i < sn; ++i) {
            que[size_t(head)] = i;
            head += !ideg[size_t(i)];
            wrec(1, i, ideg[size_t(i)], 0, 0);
          }
          uintlen_t rwaves{};
          while (head != tail) {
            ++rwaves;
            const uintlen_t beg = tail, stop = head;
            wrec(5, rwaves, stop - beg, que[size_t(beg)],
                 que[size_t(stop - 1)]);
            tail = stop;
            for (uintlen_t qi = beg; qi < stop; ++qi) {
              const uintlen_t u = que[size_t(qi)];
              wrec(2, u, 0, 0, 0);
              for (uintlen_t k = 0; k < ssuccs[size_t(u)].size(); ++k) {
                const uintlen_t v = ssuccs[size_t(u)][size_t(k)];
                que[size_t(head)] = v;
                head += !--ideg[size_t(v)];
                wrec(4, prefix[size_t(u)] + k, u, v, ideg[size_t(v)]);
              }
              wrec(3, u, 0, 0, 0);
            }
            wrec(6, rwaves, stop - beg, que[size_t(beg)],
                 que[size_t(stop - 1)]);
          }
        }
        std::vector<uintlen_t> estream{};
        auto erec = [&](uintlen_t tag, uintlen_t a, uintlen_t b, uintlen_t cc,
                        uintlen_t d) noexcept {
          estream.push_back(tag);
          estream.push_back(a);
          estream.push_back(b);
          estream.push_back(cc);
          estream.push_back(d);
        };
        const auto [eq, ewc] =
            calculate_acyclic_graph_topological_sort_events<pi_version_v>(
                sf,
                [&](edge_id_t<pi_version_v> e, uintlen_t dg) noexcept {
                  erec(0, e.index, e.from, e.to, dg);
                  return false;
                },
                [&](uintlen_t nd, uintlen_t dg) noexcept {
                  erec(1, nd, dg, 0, 0);
                  return false;
                },
                [&](uintlen_t nd) noexcept {
                  erec(2, nd, 0, 0, 0);
                  return false;
                },
                [&](uintlen_t nd, bool) noexcept {
                  erec(3, nd, 0, 0, 0);
                  return false;
                },
                [&](edge_id_t<pi_version_v> e, uintlen_t dg) noexcept {
                  erec(4, e.index, e.from, e.to, dg);
                  return false;
                },
                [&](uintlen_t w, std::span<const uintlen_t> q) noexcept {
                  erec(5, w, uintlen_t(q.size()), q.front(), q.back());
                  return false;
                },
                [&](uintlen_t w, std::span<const uintlen_t> q, bool) noexcept {
                  erec(6, w, uintlen_t(q.size()), q.front(), q.back());
                  return false;
                });
        if (estream != wstream)
          fail("acyclic-events-stream", seed);
        for (uintlen_t i = 0; i < sn; ++i) {
          const uintlen_t want = (i < btail) ? bque[size_t(i)] : uintlen_t(-1);
          if (eq[size_t(i)] != want)
            fail("acyclic-events-order", seed);
        }
        if (ewc != bwaves)
          fail("acyclic-events-waves", seed);
        g_checks++;
        // the early-exit bound sweep : every kind shares one counter ,
        // the stream freezes between the k-th event and the full length
        {
          const uintlen_t total = uintlen_t(wstream.size() / 5);
          for (uint32_t kk = 1; kk <= 12 && kk <= total; ++kk) {
            uint32_t count = 0;
            auto evb = [&](auto &&...) noexcept -> bool {
              return ++count == kk;
            };
            (void)calculate_acyclic_graph_topological_sort_events<pi_version_v>(
                sf, evb, evb, evb, evb, evb, evb, evb);
            if (uint32_t(count) < kk || count > total)
              fail("acyclic-early-exit-bounds", seed);
            g_checks++;
          }
        }
      }
    };
    // the dag / cyclic coin boards
    {
      const bool is_dag = g_div.mod(rng(), 2, seed) == 0;
      const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      std::vector<std::vector<uintlen_t>> ssuccs(sn);
      if (is_dag) {
        for (uintlen_t u = 0; u + 1 < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k) {
            const uintlen_t span = sn - u - 1;
            const uintlen_t v =
                uintlen_t(u + 1 + g_div.mod(rng(), uint64_t(span), seed));
            ssuccs[size_t(u)].push_back(v);
            if (g_div.mod(rng(), 5, seed) == 0)
              ssuccs[size_t(u)].push_back(v); // a duplicate edge
          }
        }
      } else {
        for (uintlen_t u = 0; u < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k)
            ssuccs[size_t(u)].push_back(
                uintlen_t(g_div.mod(rng(), uint64_t(sn), seed)));
        }
        if (g_div.mod(rng(), 3, seed) == 0)
          ssuccs[size_t(g_div.mod(rng(), uint64_t(sn), seed))].push_back(
              uintlen_t(g_div.mod(rng(), uint64_t(sn), seed)));
      }
      acyclic_face(ssuccs);
    }
    // the degenerate boards : the empty , the lone , the self-looped , the
    // chain
    acyclic_face(std::vector<std::vector<uintlen_t>>{});
    acyclic_face(std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{}});
    acyclic_face(
        std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}});
    {
      const uintlen_t cn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
      std::vector<std::vector<uintlen_t>> chain(cn);
      for (uintlen_t i = 0; i + 1 < cn; ++i)
        chain[size_t(i)].push_back(i + 1);
      acyclic_face(chain);
    }
  }

  // ( s125f ) the sequenced-scc battery -- the events kernel 's whole
  // sixteen-callback stream + the packed return regions vs my own
  // transcription of the two-phase kahn-over-the-scc contract , then the
  // pair / tuple / topo-seq / topo-scc-order / node-to-scc-map faces against
  // the same mirror , plus the independent dedup-condensation wave count
  {
    const auto scc_face =
        [&](const std::vector<std::vector<uintlen_t>> &rows,
            const std::vector<std::vector<uintlen_t>> &succs) noexcept {
          const uintlen_t nn = uintlen_t(succs.size());
          const uintlen_t s = uintlen_t(rows.size());
          std::vector<uintlen_t> prefix(nn + 1, 0);
          for (uintlen_t u = 0; u < nn; ++u)
            prefix[size_t(u) + 1] =
                prefix[size_t(u)] + uintlen_t(succs[size_t(u)].size());
          // the covered map ( node -> row id , -1 the nulls )
          std::vector<uintlen_t> covered(nn, uintlen_t(-1));
          for (uintlen_t r = 0; r < s; ++r)
            for (uintlen_t m : rows[size_t(r)])
              covered[size_t(m)] = r;
          // ---- the mirror walk ---- the encoding : 0 wave_exit ( w ,
          // size , first , last ) , 1 wave_entry , 2 scc_found ( i , deg ) ,
          // 3 node_exit ( node , i , self ) , 4 node_entry ( node , i ) ,
          // 5 scc_entry ( i ) , 6 scc_exit ( i ) , 7 edge_remove ( e , u ,
          // v , i , dst , deg ) , 8 same-scc-remove ( e , u , v , i ) , 9
          // null-scc-remove ( e , u , v , i ) , 10 edge_found ( e , u , v ,
          // src , dst , deg ) , 11 same-scc-found , 12 null-scc-found , 13
          // null-node ( node ) , 14 scc-node-found-entry ( node , i ) , 15
          // scc-node-found-exit ( node , i )
          std::vector<uintlen_t> mstream{};
          std::vector<intlen_t> mseq(nn, 0), mcompl(nn, 0), mwq(s, 0);
          uintlen_t mwaves{};
          {
            auto rec = [&](auto &&...xs) noexcept {
              (mstream.push_back(uintlen_t(xs)), ...);
            };
            uintlen_t mid = 0;
            for (const auto &row : rows) {
              for (uintlen_t node : row)
                mcompl[size_t(node)] = intlen_t(~mid);
              ++mid;
            }
            std::vector<intlen_t> indeg(s, 0);
            for (uintlen_t nd = 0; nd < nn; ++nd) {
              const uintlen_t src = ~uintlen_t(mcompl[size_t(nd)]);
              if (src == uintlen_t(-1)) {
                rec(13, nd);
                continue;
              }
              rec(14, nd, src);
              for (uintlen_t k = 0; k < succs[size_t(nd)].size(); ++k) {
                const uintlen_t v = succs[size_t(nd)][size_t(k)];
                const uintlen_t e = prefix[size_t(nd)] + k;
                const uintlen_t dst = ~uintlen_t(mcompl[size_t(v)]);
                if (dst == uintlen_t(-1)) {
                  rec(12, e, nd, v, src);
                  continue;
                }
                if (src == dst) {
                  rec(11, e, nd, v, src);
                  continue;
                }
                rec(10, e, nd, v, src, dst, uintlen_t(indeg[size_t(dst)]++));
              }
              rec(15, nd, src);
            }
            uintlen_t head{}, tail{};
            for (uintlen_t i = 0; i < s; ++i) {
              if (!indeg[size_t(i)])
                mwq[size_t(head++)] = intlen_t(i);
              rec(2, i, uintlen_t(indeg[size_t(i)]));
            }
            while (head != tail) {
              ++mwaves;
              const uintlen_t beg = tail, stop = head;
              rec(1, mwaves, stop - beg, uintlen_t(mwq[size_t(beg)]),
                  uintlen_t(mwq[size_t(stop - 1)]));
              tail = stop;
              for (uintlen_t qi = beg; qi < stop; ++qi) {
                const uintlen_t i = uintlen_t(mwq[size_t(qi)]);
                rec(5, i);
                bool was_self = rows[size_t(i)].size() > 1;
                for (uintlen_t node : rows[size_t(i)]) {
                  rec(4, node, i);
                  for (uintlen_t k = 0; k < succs[size_t(node)].size(); ++k) {
                    const uintlen_t v = succs[size_t(node)][size_t(k)];
                    const uintlen_t e = prefix[size_t(node)] + k;
                    const uintlen_t dst = ~uintlen_t(mcompl[size_t(v)]);
                    if (dst == uintlen_t(-1)) {
                      rec(9, e, node, v, i);
                      continue;
                    }
                    if (i == dst) {
                      was_self = true;
                      rec(8, e, node, v, i);
                      continue;
                    }
                    const intlen_t deg = --indeg[size_t(dst)];
                    if (!deg)
                      mwq[size_t(head++)] = intlen_t(dst);
                    rec(7, e, node, v, i, dst, uintlen_t(deg));
                  }
                  mseq[size_t(node)] =
                      was_self ? -intlen_t(mwaves) : intlen_t(mwaves);
                  rec(3, node, i, was_self ? uintlen_t(1) : 0);
                }
                rec(6, i);
              }
              rec(0, mwaves, stop - beg, uintlen_t(mwq[size_t(beg)]),
                  uintlen_t(mwq[size_t(stop - 1)]));
            }
            // the leftover fill ( unreachable on well-formed forests -- the
            // condensation is a dag -- kept for the contract )
            for (uintlen_t i = tail; i < s; ++i)
              mwq[size_t(i)] = intlen_t(-1);
          }
          // ---- the events kernel ---- the full stream + the packed
          // return regions vs the mirror
          const auto sccf = make_basic_forest<pi_version_v>(rows);
          const auto succsf = make_basic_forest<pi_version_v>(succs);
          std::vector<uintlen_t> estream{};
          auto erec = [&](auto &&...xs) noexcept {
            (estream.push_back(uintlen_t(xs)), ...);
          };
          const auto [lvec, lwc] =
              calculate_graph_sequenced_components_events<pi_version_v>(
                  sccf, succsf,
                  [&](uintlen_t w, std::span<const intlen_t> q, bool) noexcept {
                    erec(0, w, uintlen_t(q.size()), uintlen_t(q.front()),
                         uintlen_t(q.back()));
                    return false;
                  },
                  [&](uintlen_t w, std::span<const intlen_t> q) noexcept {
                    erec(1, w, uintlen_t(q.size()), uintlen_t(q.front()),
                         uintlen_t(q.back()));
                    return false;
                  },
                  [&](uintlen_t i, uintlen_t dg) noexcept {
                    erec(2, i, dg);
                    return false;
                  },
                  [&](uintlen_t nd, uintlen_t i, bool, bool self) noexcept {
                    erec(3, nd, i, self ? uintlen_t(1) : 0);
                    return false;
                  },
                  [&](uintlen_t nd, uintlen_t i) noexcept {
                    erec(4, nd, i);
                    return false;
                  },
                  [&](uintlen_t i) noexcept {
                    erec(5, i);
                    return false;
                  },
                  [&](uintlen_t i, bool) noexcept {
                    erec(6, i);
                    return false;
                  },
                  [&](edge_id_t<pi_version_v> ed, uintlen_t a, uintlen_t b,
                      uintlen_t dg) noexcept {
                    erec(7, ed.index, ed.from, ed.to, a, b, dg);
                    return false;
                  },
                  [&](edge_id_t<pi_version_v> ed, uintlen_t a) noexcept {
                    erec(8, ed.index, ed.from, ed.to, a);
                    return false;
                  },
                  [&](edge_id_t<pi_version_v> ed, uintlen_t a) noexcept {
                    erec(9, ed.index, ed.from, ed.to, a);
                    return false;
                  },
                  [&](edge_id_t<pi_version_v> ed, uintlen_t a, uintlen_t b,
                      uintlen_t dg) noexcept {
                    erec(10, ed.index, ed.from, ed.to, a, b, dg);
                    return false;
                  },
                  [&](edge_id_t<pi_version_v> ed, uintlen_t a) noexcept {
                    erec(11, ed.index, ed.from, ed.to, a);
                    return false;
                  },
                  [&](edge_id_t<pi_version_v> ed, uintlen_t a) noexcept {
                    erec(12, ed.index, ed.from, ed.to, a);
                    return false;
                  },
                  [&](uintlen_t nd) noexcept {
                    erec(13, nd);
                    return false;
                  },
                  [&](uintlen_t nd, uintlen_t i) noexcept {
                    erec(14, nd, i);
                    return false;
                  },
                  [&](uintlen_t nd, uintlen_t i, bool) noexcept {
                    erec(15, nd, i);
                    return false;
                  });
          if (estream != mstream)
            fail("scc-events-stream", seed);
          if (uintlen_t(lvec.size()) != 2 * nn + s)
            fail("scc-events-size", seed);
          for (uintlen_t i = 0; i < nn; ++i) {
            if (lvec[size_t(i)] != mseq[size_t(i)])
              fail("scc-events-numbers", seed);
            if (lvec[size_t(nn + i)] != mcompl[size_t(i)])
              fail("scc-events-compl", seed);
          }
          for (uintlen_t i = 0; i < s; ++i)
            if (lvec[size_t(2 * nn + i)] != mwq[size_t(i)])
              fail("scc-events-order", seed);
          if (lwc != intlen_t(mwaves))
            fail("scc-events-waves", seed);
          g_checks++;
          // ---- the pair face ( vs the events ' packed arena + the
          // mirror 's regions ) ----
          const auto [pvec, pwc] =
              calculate_graph_sequenced_components<pi_version_v>(sccf, succsf);
          if (pvec != lvec || pwc != lwc)
            fail("scc-pair-vs-events", seed);
          g_checks++;
          // ---- the tuple face ( the four named regions vs the pair 's
          // packed arena ) ----
          const auto tup =
              calculate_graph_sequenced_components_tuple<pi_version_v>(sccf,
                                                                       succsf);
          if (std::get<3>(tup) != pwc)
            fail("scc-tuple-waves", seed);
          if (uintlen_t(std::get<0>(tup).size()) != nn ||
              uintlen_t(std::get<1>(tup).size()) != nn ||
              uintlen_t(std::get<2>(tup).size()) != s)
            fail("scc-tuple-sizes", seed);
          for (uintlen_t i = 0; i < nn; ++i) {
            if (std::get<0>(tup)[size_t(i)] != pvec[size_t(i)])
              fail("scc-tuple-numbers", seed);
            if (std::get<1>(tup)[size_t(i)] != pvec[size_t(nn + i)])
              fail("scc-tuple-map", seed);
          }
          for (uintlen_t i = 0; i < s; ++i)
            if (std::get<2>(tup)[size_t(i)] != pvec[size_t(2 * nn + i)])
              fail("scc-tuple-order", seed);
          g_checks++;
          // ---- the ordered-forest faces -- the scc rows in the dequeued
          // order ( no -1 leftovers on a well-formed forest : the
          // condensation is a dag )
          std::vector<uintlen_t> want_edges{}, want_starts{};
          for (uintlen_t k = 0; k < s; ++k) {
            if (mwq[size_t(k)] < 0)
              continue;
            want_starts.push_back(uintlen_t(want_edges.size()));
            for (uintlen_t m : rows[size_t(uintlen_t(mwq[size_t(k)]))])
              want_edges.push_back(m);
          }
          const auto top3 =
              calculate_graph_topo_sequenced_components<pi_version_v>(sccf,
                                                                      succsf);
          const auto &ordered = std::get<0>(top3);
          if (ordered.edge_count() != uintlen_t(want_edges.size()) ||
              ordered.node_count() != s)
            fail("topo-seq-shape", seed);
          for (uintlen_t i = 0; i < want_edges.size(); ++i)
            if (ordered.edges[size_t(i)] != want_edges[size_t(i)])
              fail("topo-seq-edges", seed);
          for (uintlen_t k = 0; k < want_starts.size(); ++k)
            if (ordered.nodes_index[size_t(k)] != want_starts[size_t(k)])
              fail("topo-seq-starts", seed);
          for (uintlen_t i = 0; i < nn; ++i)
            if (std::get<1>(top3)[size_t(i)] != pvec[size_t(i)])
              fail("topo-seq-numbers", seed);
          if (std::get<2>(top3) != pwc)
            fail("topo-seq-waves", seed);
          g_checks++;
          const auto tso =
              calculate_graph_topo_scc_order<pi_version_v>(sccf, succsf);
          if (tso.edge_count() != uintlen_t(want_edges.size()) ||
              tso.node_count() != s)
            fail("topo-scc-shape", seed);
          for (uintlen_t i = 0; i < want_edges.size(); ++i)
            if (tso.edges[size_t(i)] != want_edges[size_t(i)])
              fail("topo-scc-edges", seed);
          for (uintlen_t k = 0; k < want_starts.size(); ++k)
            if (tso.nodes_index[size_t(k)] != want_starts[size_t(k)])
              fail("topo-scc-starts", seed);
          g_checks++;
          // ---- node_to_scc_map ( the uninit board : the nulls untouched )
          std::vector<uintlen_t> smap(nn, uintlen_t(0xab));
          node_to_scc_map<pi_version_v>(smap, sccf);
          for (uintlen_t v = 0; v < nn; ++v) {
            const uintlen_t want = (covered[size_t(v)] == uintlen_t(-1))
                                       ? uintlen_t(0xab)
                                       : covered[size_t(v)];
            if (smap[size_t(v)] != want)
              fail("scc-node-map", seed);
          }
          g_checks++;
          // ---- the independent dedup-condensation kahn ( the wave count )
          {
            std::vector<std::vector<uintlen_t>> unit(s);
            for (uintlen_t m = 0; m < nn; ++m) {
              if (covered[size_t(m)] == uintlen_t(-1))
                continue;
              for (uintlen_t v : succs[size_t(m)]) {
                if (v >= nn || covered[size_t(v)] == uintlen_t(-1))
                  continue;
                if (covered[size_t(m)] != covered[size_t(v)])
                  unit[size_t(covered[size_t(m)])].push_back(
                      covered[size_t(v)]);
              }
            }
            for (auto &row : unit) {
              std::ranges::sort(row);
              row.erase(std::unique(row.begin(), row.end()), row.end());
            }
            std::vector<uintlen_t> deg(s, 0), que(s, 0);
            uintlen_t hh{}, tt{};
            for (uintlen_t a = 0; a < s; ++a)
              for (uintlen_t b : unit[size_t(a)])
                deg[size_t(b)]++;
            for (uintlen_t i = 0; i < s; ++i) {
              que[size_t(hh)] = i;
              hh += !deg[size_t(i)];
            }
            uintlen_t bwaves{};
            while (hh != tt) {
              ++bwaves;
              const uintlen_t stop = hh;
              for (uintlen_t qi = tt; qi < stop; ++qi)
                for (uintlen_t b : unit[size_t(que[size_t(qi)])])
                  if (!--deg[size_t(b)])
                    que[size_t(hh++)] = b;
              tt = stop;
            }
            if (pwc != intlen_t(bwaves))
              fail("scc-brute-waves", seed);
            g_checks++;
          }
        };
    // the main draw : the common generator 's plain graph + my brute
    // pairwise-mutual-reach partition ( no lib calls )
    {
      fuzz_graph_t sg = make_fuzz_graph(rng, seed, 2, 12, 3);
      std::vector<std::vector<uintlen_t>> srows{};
      {
        const uintlen_t nn = sg.n;
        std::vector<std::vector<uint8_t>> reach(nn,
                                                std::vector<uint8_t>(nn, 0));
        for (uintlen_t s = 0; s < nn; ++s) {
          reach[size_t(s)][size_t(s)] = 1;
          std::vector<uintlen_t> stack{s};
          while (!stack.empty()) {
            const uintlen_t u = stack.back();
            stack.pop_back();
            for (uintlen_t v : sg.succs[size_t(u)])
              if (!reach[size_t(s)][size_t(v)]) {
                reach[size_t(s)][size_t(v)] = 1;
                stack.push_back(v);
              }
          }
        }
        std::vector<uintlen_t> comp(nn, uintlen_t(-1));
        for (uintlen_t u = 0; u < nn; ++u) {
          if (comp[size_t(u)] != uintlen_t(-1))
            continue;
          std::vector<uintlen_t> row{};
          for (uintlen_t v = u; v < nn; ++v)
            if (comp[size_t(v)] == uintlen_t(-1) &&
                reach[size_t(u)][size_t(v)] && reach[size_t(v)][size_t(u)])
              row.push_back(v);
          for (uintlen_t v : row)
            comp[size_t(v)] = uintlen_t(srows.size());
          srows.push_back(row);
        }
      }
      scc_face(srows, sg.succs);
      // the partial forest ( the null-node / null-edge faces ) : drop the
      // tail rows
      {
        const uintlen_t drop =
            uintlen_t(g_div.mod(rng(), uint64_t(srows.size() + 1), seed));
        const uintlen_t kept = uintlen_t(srows.size()) - drop;
        std::vector<std::vector<uintlen_t>> prows(
            srows.begin(), srows.begin() + intlen_t(kept));
        scc_face(prows, sg.succs);
      }
    }
    // the degenerate boards : the empty , the lone , the self-looped , the
    // full cycle
    scc_face(std::vector<std::vector<uintlen_t>>{},
             std::vector<std::vector<uintlen_t>>{});
    scc_face(std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}},
             std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{}});
    scc_face(std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}},
             std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}});
    scc_face(
        std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0, 1, 2, 3}},
        std::vector<std::vector<uintlen_t>>{
            std::vector<uintlen_t>{1}, std::vector<uintlen_t>{2},
            std::vector<uintlen_t>{3}, std::vector<uintlen_t>{0}});
  }

  // ( s125g ) ignite_join_defuse_all_impl -- CALLED DIRECT over three
  // local event flavors ( the param pack threads the log ) : the per-event
  // fallback ( ignite forward , join + defuse reverse -- the protocol order
  // pinned ) , the static ignite_all / join_all / defuse_all batch and the
  // single static ignite_join_defuse_all , plus the empty span
  {
    uintlen_t dummy_self = 7;
    const uintlen_t kk = uintlen_t(g_div.mod(rng(), 5, seed));
    {
      // flavor 1 : the per-event fallback -- the recorded order is ignite
      // 0..k-1 forward , then join k-1..0 , then defuse k-1..0
      std::vector<uintlen_t> log{};

      std::vector<pev_t> evs(kk);
      for (uintlen_t i = 0; i < kk; ++i)
        evs[size_t(i)].id = i;
      ignite_join_defuse_all_impl<pi_version_v, pev_t>(
          dummy_self, std::span<pev_t>(evs), log);
      std::vector<uintlen_t> want{};
      for (uintlen_t i = 0; i < kk; ++i)
        want.push_back(i * 3 + 0);
      for (uintlen_t i = kk; i-- > 0;)
        want.push_back(i * 3 + 1);
      for (uintlen_t i = kk; i-- > 0;)
        want.push_back(i * 3 + 2);
      if (log != want)
        fail("ignite-per-event-order", seed);
      g_checks++;
    }
    {
      // flavor 2 : the static ignite_all / join_all / defuse_all batch

      std::vector<bev_t> evs(kk);
      ignite_join_defuse_all_impl<pi_version_v, bev_t>(dummy_self,
                                                       std::span<bev_t>(evs));
      for (uintlen_t i = 0; i < kk; ++i)
        if (evs[size_t(i)].ph != 7)
          fail("ignite-static-batch", seed);
      g_checks++;
    }
    {
      // flavor 3 : the single static ignite_join_defuse_all

      std::vector<aev_t> evs(kk);
      ignite_join_defuse_all_impl<pi_version_v, aev_t>(dummy_self,
                                                       std::span<aev_t>(evs));
      for (uintlen_t i = 0; i < kk; ++i)
        if (evs[size_t(i)].ph != 7)
          fail("ignite-single-static", seed);
      g_checks++;
    }
  }

  // ( s125h ) basic_dependency_graph_t::execute_resolution_wave VIA FACE --
  // the public run_all ( every wave through the protected member ) over a
  // drawn dag with the counted_event_t accounting
  {
    const uintlen_t n_h = uintlen_t(2 + g_div.mod(rng(), 8, seed));
    const auto succs_h = make_acyclic_graph(rng, seed, n_h, 3);
    states_ns::stated_dependency_graph_t<pi_version_v, counted_event_t> gr{};
    using bidir_id_t = base_node_id_t<pi_version_v>;
    using bidir_space_t =
        base_state_space_t<pi_version_v, states_ns::states_e::max_invalid_v>;
    std::vector<bidir_id_t> ids(n_h);
    for (uintlen_t v = 0; v < n_h; ++v) {
      const auto trig =
          states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
      ids[size_t(v)] =
          gr.make_node(bidir_space_t{states_ns::states_e::none, trig},
                       bidir_space_t{states_ns::states_e::none, trig});
    }
    for (uintlen_t u = 0; u < n_h; ++u)
      for (uintlen_t v : succs_h[size_t(u)])
        if (!gr.make_edge(ids[size_t(u)], ids[size_t(v)]))
          fail("basic-ev-make-edge", seed);
    for (uintlen_t v = 0; v < n_h; ++v)
      (void)gr.query(ids[size_t(v)],
                     basic_dependency_graph_flags_e::bidirectional);
    counted_event_t::created = counted_event_t::ignites =
        counted_event_t::joins = counted_event_t::defuses = 0;
    const uintlen_t limit = n_h + 5;
    (void)gr.run_all(limit, uintlen_t(7));
    if (counted_event_t::created != counted_event_t::ignites ||
        counted_event_t::created != counted_event_t::joins ||
        counted_event_t::created != counted_event_t::defuses)
      fail("basic-ev-counting", seed);
    if (counted_event_t::created < n_h)
      fail("basic-ev-not-every-node", seed);
    for (uintlen_t v = 0; v < n_h; ++v) {
      if (gr.is_unrecoverable(ids[size_t(v)]))
        fail("basic-ev-unrecoverable", seed);
      if (gr.is_unresolved(ids[size_t(v)],
                           basic_dependency_graph_flags_e::bidirectional))
        fail("basic-ev-not-complete", seed);
    }
    g_checks++;
    // the empty-graph face : nothing fires , the machine is quiescent
    {
      states_ns::stated_dependency_graph_t<pi_version_v, counted_event_t> zg{};
      counted_event_t::created = counted_event_t::ignites =
          counted_event_t::joins = counted_event_t::defuses = 0;
      if (zg.run_all(4, uintlen_t(7)) != 4)
        fail("basic-ev-empty-quiescent", seed);
      if (counted_event_t::created)
        fail("basic-ev-empty-events", seed);
      g_checks++;
    }
  }

  // ( s125i ) signal_dependency_graph_t::execute_resolution_wave VIA FACE
  // -- the public run_one / run_all : the first wave == the
  // no-parent-or-no-child seed set , the convergence , nothing
  // unrecoverable
  {
    const uintlen_t n_i = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    const auto succs_i = make_acyclic_graph(rng, seed, n_i, 3);
    signal_dependency_graph_t<pi_version_v, states_ns::states_e::max_invalid_v>
        gr{};
    using bidir_id_t = base_node_id_t<pi_version_v>;
    using bidir_space_t =
        base_state_space_t<pi_version_v, states_ns::states_e::max_invalid_v>;
    std::vector<bidir_id_t> ids(n_i);
    for (uintlen_t v = 0; v < n_i; ++v) {
      const auto trig =
          states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
      ids[size_t(v)] =
          gr.make_node(bidir_space_t{states_ns::states_e::none, trig},
                       bidir_space_t{states_ns::states_e::none, trig});
    }
    for (uintlen_t u = 0; u < n_i; ++u)
      for (uintlen_t v : succs_i[size_t(u)])
        if (!gr.make_edge(ids[size_t(u)], ids[size_t(v)]))
          fail("sig-ev-make-edge", seed);
    for (uintlen_t v = 0; v < n_i; ++v)
      (void)gr.query(ids[size_t(v)],
                     basic_dependency_graph_flags_e::bidirectional);
    std::vector<bidir_id_t> first_wave{};
    (void)gr.run_one(
        [&](auto &&, const previous_states_t<pi_version_v,
                                             states_ns::states_e::max_invalid_v>
                         &sig) noexcept {
          first_wave.push_back(sig.id);
          gr.defuse(sig.id, gr.resolved_state_v,
                    basic_dependency_graph_flags_e::bidirectional);
        });
    std::vector<uint8_t> is_seed(n_i, 0);
    for (uintlen_t v = 0; v < n_i; ++v) {
      bool has_parent = false;
      for (uintlen_t u = 0; u < n_i; ++u)
        for (uintlen_t w : succs_i[size_t(u)])
          if (w == v)
            has_parent = true;
      const bool has_child = !succs_i[size_t(v)].empty();
      is_seed[size_t(v)] = uint8_t(!has_parent || !has_child);
    }
    std::vector<uint8_t> fired(n_i, 0);
    for (auto id : first_wave)
      fired[size_t(id.index())] = 1;
    for (uintlen_t v = 0; v < n_i; ++v)
      if (fired[size_t(v)] != is_seed[size_t(v)])
        fail("sig-ev-seed-set", seed);
    g_checks++;
    (void)gr.run_all(
        n_i + 5,
        [&gr](auto &&,
              const previous_states_t<pi_version_v,
                                      states_ns::states_e::max_invalid_v>
                  &sig) noexcept {
          gr.defuse(sig.id, gr.resolved_state_v,
                    basic_dependency_graph_flags_e::bidirectional);
        });
    for (uintlen_t v = 0; v < n_i; ++v) {
      if (gr.is_unrecoverable(ids[size_t(v)]))
        fail("sig-ev-unrecoverable", seed);
      if (gr.is_unresolved(ids[size_t(v)],
                           basic_dependency_graph_flags_e::bidirectional))
        fail("sig-ev-not-complete", seed);
    }
    g_checks++;
    // the empty-graph face : run_one has nothing to run
    {
      signal_dependency_graph_t<pi_version_v,
                                states_ns::states_e::max_invalid_v>
          zg{};
      if (zg.run_one(
              [&zg](auto &&,
                    const previous_states_t<pi_version_v,
                                            states_ns::states_e::max_invalid_v>
                        &sig) noexcept {
                zg.defuse(sig.id, zg.resolved_state_v,
                          basic_dependency_graph_flags_e::bidirectional);
              }))
        fail("sig-ev-empty-wave", seed);
      g_checks++;
    }
  }

  // ( s125j ) basic_uni_dependency_graph_of_t::execute_resolution_wave VIA
  // FACE -- the public run_all with my own event type ( the param pack
  // threads the fired log through the ctor + the callbacks , the defuse
  // drives the uni graph )
  {
    const uintlen_t n_j = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    const auto succs_j = make_acyclic_graph(rng, seed, n_j, 3);
    uintlen_t height_j = 0;
    {
      std::vector<uintlen_t> deg(n_j, 0), level(n_j, 0), stack{};
      for (uintlen_t u = 0; u < n_j; ++u)
        for (uintlen_t v : succs_j[size_t(u)])
          deg[size_t(v)]++;
      for (uintlen_t v = 0; v < n_j; ++v)
        if (!deg[size_t(v)])
          stack.push_back(v);
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        height_j = std::max(height_j, level[size_t(u)]);
        for (uintlen_t v : succs_j[size_t(u)]) {
          level[size_t(v)] = std::max(level[size_t(v)], level[size_t(u)] + 1);
          if (!--deg[size_t(v)])
            stack.push_back(v);
        }
      }
    }
    std::vector<uintlen_t> fired{};

    basic_uni_dependency_graph_t<pi_version_v, s125j_ev_t> gr{};
    std::vector<base_node_id_t<pi_version_v>> ids(n_j);
    gr.make_nodes(std::span(ids));
    for (uintlen_t u = 0; u < n_j; ++u)
      for (uintlen_t v : succs_j[size_t(u)])
        if (!gr.make_edge(ids[size_t(u)], ids[size_t(v)]))
          fail("uni-ev-make-edge", seed);
    gr.seed_all_nodes();
    const uintlen_t limit = n_j + 5;
    const uintlen_t rest = gr.run_all(limit, fired);
    if (limit - rest != height_j + 1)
      fail("uni-ev-wave-count", seed);
    // every node defuses exactly once ( the fired permutation )
    std::vector<uint8_t> fired_count(n_j, 0);
    for (uintlen_t id_ : fired) {
      if (id_ >= n_j)
        fail("uni-ev-fired-range", seed);
      ++fired_count[size_t(id_)];
    }
    for (uintlen_t v = 0; v < n_j; ++v)
      if (fired_count[size_t(v)] != 1)
        fail("uni-ev-fired-once", seed);
    for (uintlen_t v = 0; v < n_j; ++v)
      if (!gr.is_complete(ids[size_t(v)]))
        fail("uni-ev-not-complete", seed);
    // the quiescent re-run
    if (gr.run_all(limit, fired) != limit)
      fail("uni-ev-rerun", seed);
    g_checks++;
  }

  // ( s125k ) signal_uni_dependency_graph_of_t::execute_resolution_wave VIA
  // FACE -- the public run_all over a drawn cycle shape : the taint set
  // stays incomplete , the independent pair completes , nothing
  // unrecoverable
  {
    const uintlen_t n_k = 7;
    std::vector<std::vector<uintlen_t>> succs_k(n_k);
    const uintlen_t clen = uintlen_t(2 + g_div.mod(rng(), 3, seed));
    for (uintlen_t k = 0; k + 1 < clen; ++k)
      succs_k[size_t(k)] = {k + 1};       // 0 -> 1 -> ... -> clen-1
    succs_k[size_t(clen - 1)] = {0};      // ... -> 0 ( the cycle )
    succs_k[size_t(1)].push_back(3);      // the cycle reaches 3
    succs_k[size_t(n_k - 2)] = {n_k - 1}; // an independent pair
    signal_uni_dependency_graph_t<pi_version_v> gr{};
    std::vector<base_node_id_t<pi_version_v>> ids(n_k);
    gr.make_nodes(std::span(ids));
    for (uintlen_t u = 0; u < n_k; ++u)
      for (uintlen_t v : succs_k[size_t(u)])
        (void)gr.make_edge(ids[size_t(u)], ids[size_t(v)]);
    gr.seed_all_nodes();
    gr.run_all(n_k + 5, [&gr](auto &&, auto id) noexcept {
      gr.defuse(id, true, false, true);
    });
    // the taint closure from the cycle members
    std::vector<uint8_t> tainted(n_k, 0);
    std::vector<uintlen_t> stack{0, 1};
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      if (tainted[size_t(u)])
        continue;
      tainted[size_t(u)] = 1;
      for (uintlen_t v : succs_k[size_t(u)])
        stack.push_back(v);
    }
    for (uintlen_t v = 0; v < n_k; ++v) {
      if (gr.is_complete(ids[size_t(v)]) == bool(tainted[size_t(v)]))
        fail("uni-sig-taint", seed);
      if (gr.is_unrecoverable(ids[size_t(v)]))
        fail("uni-sig-unrecoverable", seed);
    }
    g_checks++;
  }

  // ( s125l ) state_to_str -- both overloads CALLED DIRECT : the five
  // enumerator names , the garbage + the cap on "unknown" , the inf
  // flavor 's underlying value
  {
    const states_ns::states_e named[5] = {
        states_ns::states_e::none, states_ns::states_e::AST_v,
        states_ns::states_e::type_check_v, states_ns::states_e::codegen_v,
        states_ns::states_e::eval_v};
    const char *names[5] = {"none", "AST_v", "type_check_v", "codegen_v",
                            "eval_v"};
    for (uintlen_t k = 0; k < 5; ++k) {
      auto got = states_ns::state_to_str<pi_version_v>(named[k]);
      const std::string_view sv(got.data(), got.size());
      if (sv != names[k])
        fail("state-str-named", seed);
      g_checks++;
    }
    {
      auto g99 = states_ns::state_to_str<pi_version_v>(
          states_ns::states_e(uint8_t(99)));
      const std::string_view sv99(g99.data(), g99.size());
      if (sv99 != "unknown")
        fail("state-str-garbage", seed);
      auto gcap = states_ns::state_to_str<pi_version_v>(
          states_ns::states_e::max_invalid_v);
      const std::string_view svcap(gcap.data(), gcap.size());
      if (svcap != "unknown")
        fail("state-str-cap", seed);
      g_checks += 2;
    }
    if (states_ns::state_to_str(states_ns::inf_states_e::invalid) != -1)
      fail("state-str-inf-invalid", seed);
    if (states_ns::state_to_str(states_ns::inf_states_e(7)) != 7)
      fail("state-str-inf-value", seed);
    g_checks += 2;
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
inline int run_test_graph_fuzz_search_s125_search_toposort_family(int argc,
                                                                  char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s125_search_toposort_family", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s125_search_toposort_family(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
