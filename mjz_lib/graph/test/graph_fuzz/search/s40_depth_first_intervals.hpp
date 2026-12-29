/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// the s40 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s40_depth_first_intervals_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s40_depth_first_intervals_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s40_depth_first_intervals(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s40]\n");
  {
    // 40. the search depth-first interval round :
    //     calculate_depth_first_intervals against a recursive reference
    //     DFS — the begin / end arrays , the parent array , the timer ,
    //     the interval nesting ( the ancestor test ) and the six callback
    //     streams ( entry / tree / back / cross / forward / exit ) , plus
    //     the dummy-callback overload over the same walk .
    {
      const uintlen_t dn = uintlen_t(2 + g_div.mod(rng(), 12, seed));
      std::vector<std::vector<uintlen_t>> dsuccs(dn);
      const uintlen_t dout = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      for (uintlen_t from = 0; from < dn; ++from) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), dout + 1, seed));
        for (uintlen_t k = 0; k < out; ++k)
          dsuccs[from].push_back(uintlen_t(g_div.mod(rng(), dn, seed)));
      }
      const auto dforest = make_basic_forest<pi_version_v>(dsuccs);
      std::vector<uintlen_t> dvisit(dn);
      for (uintlen_t i = 0; i < dn; ++i)
        dvisit[i] = i;
      for (uintlen_t i = 0; i + 1 < dn; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), dn - i, seed));
        std::swap(dvisit[i], dvisit[j]);
      }
      // the reference DFS ( recursive , the children in row order ) : the
      // event encoding is ( tag , ... ) — 0 entry ( parent , node , time ) ,
      // 1 tree / 2 back / 3 cross / 4 forward ( from , edge , to ) -- the
      // edge the flat csr id ( the row begin + the slot , the commit face )
      // -- 5 exit ( parent , node , time ) .
      std::vector<uintlen_t> obegin(dn, 0);
      std::vector<uintlen_t> oend(dn, 0);
      std::vector<uintlen_t> oparent(dn, uintlen_t(-1));
      std::vector<uintlen_t> ostream_{};
      uintlen_t otimer{};
      auto dfs_walk = [&](auto &&self, uintlen_t u) noexcept -> void {
        obegin[u] = ++otimer;
        ostream_.push_back(0);
        ostream_.push_back(oparent[u]);
        ostream_.push_back(u);
        ostream_.push_back(obegin[u]);
        const uintlen_t row_begin = uintlen_t(dforest.nodes_index[u]);
        for (uintlen_t k = 0; k < dsuccs[u].size(); ++k) {
          const uintlen_t v = dsuccs[u][k];
          const uintlen_t edge = row_begin + k;
          if (!obegin[v]) {
            oparent[v] = u;
            ostream_.push_back(1);
            ostream_.push_back(u);
            ostream_.push_back(edge);
            ostream_.push_back(v);
            self(self, v);
            continue;
          }
          if (!oend[v]) {
            ostream_.push_back(2);
            ostream_.push_back(u);
            ostream_.push_back(edge);
            ostream_.push_back(v);
            continue;
          }
          if (obegin[u] < obegin[v]) {
            ostream_.push_back(4);
            ostream_.push_back(u);
            ostream_.push_back(edge);
            ostream_.push_back(v);
            continue;
          }
          ostream_.push_back(3);
          ostream_.push_back(u);
          ostream_.push_back(edge);
          ostream_.push_back(v);
        }
        oend[u] = ++otimer;
        ostream_.push_back(5);
        ostream_.push_back(oparent[u]);
        ostream_.push_back(u);
        ostream_.push_back(oend[u]);
      };
      for (uintlen_t root : dvisit)
        if (!obegin[root]) {
          oparent[root] = uintlen_t(-1);
          dfs_walk(dfs_walk, root);
        }
      std::vector<uintlen_t> lbegin(dn, 0);
      std::vector<uintlen_t> lend(dn, 0);
      std::vector<uintlen_t> lparent(dn, uintlen_t(-1));
      std::vector<uintlen_t> lstream{};
      const uintlen_t ltimer = calculate_depth_first_intervals<pi_version_v>(
          lbegin, lend, lparent, dforest, dvisit,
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
      if (ltimer != otimer)
        fail("dfs-timer", seed);
      for (uintlen_t i = 0; i < dn; ++i)
        if (lbegin[i] != obegin[i] || lend[i] != oend[i] ||
            lparent[i] != oparent[i])
          fail("dfs-intervals", seed);
      if (lstream != ostream_)
        fail("dfs-streams", seed);
      // the nesting property : the interval containment answers the
      // parent-chain ancestor walk
      for (uintlen_t a = 0; a < dn; ++a) {
        if (!obegin[a])
          continue;
        for (uintlen_t b = 0; b < dn; ++b) {
          if (!obegin[b])
            continue;
          bool chain = false;
          uintlen_t runner = b;
          while (runner != uintlen_t(-1)) {
            if (runner == a) {
              chain = true;
              break;
            }
            if (oparent[runner] == runner)
              break;
            runner = oparent[runner];
          }
          const bool ivl = lbegin[a] <= lbegin[b] && lend[b] <= lend[a];
          if (chain != ivl)
            fail("dfs-nesting", seed);
        }
      }
      g_checks++;
      // the dummy-callback overload answers the same intervals
      std::vector<uintlen_t> lbegin2(dn, 0);
      std::vector<uintlen_t> lend2(dn, 0);
      std::vector<uintlen_t> lparent2(dn, uintlen_t(-1));
      const uintlen_t ltimer2 = calculate_depth_first_intervals<pi_version_v>(
          lbegin2, lend2, lparent2, dforest, dvisit);
      if (ltimer2 != otimer)
        fail("dfs-dummy-timer", seed);
      for (uintlen_t i = 0; i < dn; ++i)
        if (lbegin2[i] != obegin[i] || lend2[i] != oend[i] ||
            lparent2[i] != oparent[i])
          fail("dfs-dummy-intervals", seed);
      g_checks++;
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
inline int run_test_graph_fuzz_search_s40_depth_first_intervals(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s40_depth_first_intervals",
      [](fn::fuzz_state_t &st) { fn::s40_depth_first_intervals(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
