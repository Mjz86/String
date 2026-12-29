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

// the s39 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s39_breadth_first_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s39_breadth_first_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s39_breadth_first(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s39]\n");
  {
    // 39. the search BFS round : the two breadth-first kernels ( with and
    //     without the parent array ) against the brute BFS — the levels ,
    //     the parents , the visit order , the entry / tree / visited edge
    //     streams , the { max_level , visited } return pair — and
    //     for_each_unreachable_block against the brute reachability set .
    {
      const uintlen_t bn = uintlen_t(2 + g_div.mod(rng(), 12, seed));
      std::vector<std::vector<uintlen_t>> bsuccs(bn);
      const uintlen_t bout = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      for (uintlen_t from = 0; from < bn; ++from) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), bout + 1, seed));
        for (uintlen_t k = 0; k < out; ++k)
          bsuccs[from].push_back(uintlen_t(g_div.mod(rng(), bn, seed)));
      }
      const auto bf = make_basic_forest<pi_version_v>(bsuccs);
      std::vector<uintlen_t> visit_order(bn);
      for (uintlen_t i = 0; i < bn; ++i)
        visit_order[i] = i;
      for (uintlen_t i = 0; i + 1 < bn; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), bn - i, seed));
        std::swap(visit_order[i], visit_order[j]);
      }
      // the brute BFS ( the same seed order , the neighbors in row order )
      // -- every reported edge carries its OWN flat csr id ( the row
      // begin of u + the slot index , the commit face )
      std::vector<uintlen_t> olevel(bn, 0);
      std::vector<uintlen_t> oparent(bn, uintlen_t(-1));
      std::vector<uintlen_t> oorder{};
      std::vector<uintlen_t> oentry{};
      std::vector<uintlen_t> otree{};
      std::vector<uintlen_t> ovisited{};
      uintlen_t omax_level{};
      uintlen_t qi = 0;
      for (uintlen_t root : visit_order) {
        if (olevel[root])
          continue;
        oparent[root] = uintlen_t(-1);
        olevel[root] = 1;
        omax_level = std::max(omax_level, uintlen_t(1));
        oorder.push_back(root);
        // one continuous queue walk ( the kernel 's FIFO spans the seeds )
        for (; qi < oorder.size(); ++qi) {
          const uintlen_t u = oorder[qi];
          const uintlen_t lvl = olevel[u];
          oentry.push_back(oparent[u]);
          oentry.push_back(u);
          oentry.push_back(lvl);
          const uintlen_t row_begin = uintlen_t(bf.nodes_index[u]);
          for (uintlen_t k = 0; k < bsuccs[u].size(); ++k) {
            const uintlen_t v = bsuccs[u][k];
            if (olevel[v]) {
              ovisited.push_back(u);
              ovisited.push_back(row_begin + k);
              ovisited.push_back(v);
              continue;
            }
            oparent[v] = u;
            olevel[v] = lvl + 1;
            omax_level = std::max(omax_level, lvl + 1);
            oorder.push_back(v);
            otree.push_back(u);
            otree.push_back(row_begin + k);
            otree.push_back(v);
          }
        }
      }
      std::vector<uintlen_t> level(bn, 0);
      std::vector<uintlen_t> order(bn, 0);
      std::vector<uintlen_t> parent(bn, uintlen_t(-1));
      std::vector<uintlen_t> centry{};
      std::vector<uintlen_t> ctree{};
      std::vector<uintlen_t> cvisited{};
      const auto [mx, cnt] =
          calculate_breadth_first_levels_and_parent<pi_version_v>(
              level, order, parent, bf, visit_order,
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
      for (uintlen_t i = 0; i < bn; ++i)
        if (level[i] != olevel[i] || parent[i] != oparent[i])
          fail("bfs-parent-arrays", seed);
      for (uintlen_t i = 0; i < oorder.size(); ++i)
        if (order[i] != oorder[i])
          fail("bfs-parent-order", seed);
      if (centry != oentry || ctree != otree || cvisited != ovisited) {
        fail("bfs-parent-streams", seed);
      }
      g_checks++;
      // the no-parent variant
      std::fill(level.begin(), level.end(), 0);
      std::vector<uintlen_t> centry2{};
      std::vector<uintlen_t> ctree2{};
      std::vector<uintlen_t> cvisited2{};
      const auto [mx2, cnt2] =
          calculate_breadth_first_levels_no_parent<pi_version_v>(
              level, order, bf, visit_order,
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
      for (uintlen_t i = 0; i < bn; ++i)
        if (level[i] != olevel[i])
          fail("bfs-noparent-levels", seed);
      const uintlen_t bevents = uintlen_t(oentry.size() / 3);
      if (centry2.size() != size_t(2 * bevents))
        fail("bfs-noparent-entry-size", seed);
      for (uintlen_t e = 0; e < bevents; ++e)
        if (centry2[2 * e] != oentry[3 * e + 1] ||
            centry2[2 * e + 1] != oentry[3 * e + 2])
          fail("bfs-noparent-entry", seed);
      if (ctree2 != otree || cvisited2 != ovisited)
        fail("bfs-noparent-streams", seed);
      g_checks++;
      // for_each_unreachable_block vs the brute reachability set
      std::vector<uintlen_t> entries{};
      const uintlen_t ecount = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < ecount; ++k)
        entries.push_back(uintlen_t(g_div.mod(rng(), bn, seed)));
      std::vector<uintlen_t> rlevel(bn, 0);
      for (uintlen_t root : entries) {
        if (rlevel[root])
          continue;
        rlevel[root] = 1;
        std::vector<uintlen_t> work{root};
        while (!work.empty()) {
          const uintlen_t u = work.back();
          work.pop_back();
          for (uintlen_t v : bsuccs[u])
            if (!rlevel[v]) {
              rlevel[v] = 1;
              work.push_back(v);
            }
        }
      }
      std::vector<uintlen_t> cunreach{};
      const uintlen_t ucount = for_each_unreachable_block<pi_version_v>(
          bf, entries, [&](uintlen_t nd) noexcept { cunreach.push_back(nd); });
      uintlen_t want_unreachable{};
      for (uintlen_t i = 0; i < bn; ++i)
        if (!rlevel[i])
          want_unreachable++;
      if (ucount != want_unreachable ||
          cunreach.size() != size_t(want_unreachable))
        fail("unreachable-count", seed);
      for (uintlen_t i = 0; i < cunreach.size(); ++i) {
        if (cunreach[i] >= bn || rlevel[cunreach[i]])
          fail("unreachable-member", seed);
        if (i && cunreach[i - 1] >= cunreach[i])
          fail("unreachable-order", seed);
      }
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
inline int run_test_graph_fuzz_search_s39_breadth_first(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s39_breadth_first",
      [](fn::fuzz_state_t &st) { fn::s39_breadth_first(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
