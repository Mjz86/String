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

// the s63 round of the graph fuzz campaign : the resolved faces -- the
// lines the removal pass proved LIVE and the hunts for the ones it
// could not prove either way --
//   - euler : the TWO-ENDS bail . two DISJOINT eulerian paths on one
//     row set with both END nodes at the LOW indices ( the end scan
//     meets the second end before the second start -- the degree-sum
//     keeps the odd count legal but no single path covers the pair ) .
//     the walked-arc stream is checksummed ( the callback face ) .
//   - optimize : the DUPLICATE order entry was PROVED a hang -- the
//     stale self-loop head pops the placed node forever ( the skip
//     only fires inside a non terminating walk ) : the guard left
//     with this round 's removal pass , the face is gone too .
//   - reach : the cache-evolution hunt . the deep deduction rules
//     fire on COLD pairs against a WARM cache state -- s60 shuffles
//     the pair order on a FRESH checker every time ; this round runs
//     MANY query rounds on the SAME checker ( every can_reach
//     traversal mutates the cache / the traversed roots / the df
//     intervals ) so the later rounds ' cold pairs meet the evolved
//     partial states the fresh-checker rounds never saw . every
//     answer stays pinned to the brute transitive closure .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s63_resolved_faces_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s63_resolved_faces_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s63_resolved_faces(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s63]\n");
  {
    // ---- euler : the two disjoint paths , both ENDS at the low
    // indices . path A : 2 -> 4 -> 1 ( the end at node 1 ) , path B :
    // 3 -> 5 -> 0 ( the end at node 0 ) . the odd scan meets the
    // ends first : node 0 is the second END -- the two-ends bail
    // fires before any start is ever seen
    {
      // the ONE walked-stream closure : every shape below rides it (
      // the walk 's instantiation is per-closure -- separate inline
      // lambdas would keep their own dark copies ) .
      uintlen_t walked_count = 0;
      uint64_t walked_sum = 0;
      auto on_walk = [&](uintlen_t e) noexcept {
        ++walked_count;
        walked_sum += e;
      };
      std::vector<std::vector<uintlen_t>> t_rows(6);
      t_rows[2] = {4};
      t_rows[4] = {1};
      t_rows[3] = {5};
      t_rows[5] = {0};
      const auto t_g = make_basic_forest<pi_version_v>(t_rows);
      const auto bail =
          calculate_eulerian_path_directed_events<pi_version_v>(t_g, on_walk);
      if (bail.ok || !bail.edges.empty() || walked_count)
        fail("euler-two-ends-bail", seed);
      g_checks++;
      // the control : the plain path 0 -> 1 -> 2 answers ok with the
      // full walked stream ( the callback must mirror ret.edges )
      std::vector<std::vector<uintlen_t>> c_rows(3);
      c_rows[0] = {1};
      c_rows[1] = {2};
      const auto c_g = make_basic_forest<pi_version_v>(c_rows);
      walked_count = 0;
      walked_sum = 0;
      const auto ok =
          calculate_eulerian_path_directed_events<pi_version_v>(c_g, on_walk);
      if (!ok.ok || ok.edges.size() != 2 || walked_count != 2 ||
          walked_sum != 0 + 1 || ok.first_node != 0)
        fail("euler-path-control", seed);
      g_checks++;
      // the balanced control : a directed triangle degenerates to the
      // circuit ( the path face 's own fallback rides the SAME
      // closure -- without a balanced shape the fallback 's circuit
      // call stays dark ) and the walked stream mirrors the tour .
      std::vector<std::vector<uintlen_t>> b_rows(3);
      b_rows[0] = {1};
      b_rows[1] = {2};
      b_rows[2] = {0};
      const auto b_g = make_basic_forest<pi_version_v>(b_rows);
      walked_count = 0;
      walked_sum = 0;
      const auto bal =
          calculate_eulerian_path_directed_events<pi_version_v>(b_g, on_walk);
      if (!bal.ok || bal.edges.size() != 3 || walked_count != 3 ||
          walked_sum != 0 + 1 + 2 || bal.first_node != 0)
        fail("euler-balanced-fallback", seed);
      g_checks++;
      // the two-STARTS bail : two disjoint paths , both STARTS at
      // the low indices ( the odd scan meets the second start before
      // any end -- the start != -1 guard fires ) .
      std::vector<std::vector<uintlen_t>> s_rows(6);
      s_rows[0] = {4};
      s_rows[1] = {5};
      s_rows[4] = {2};
      s_rows[5] = {3};
      const auto s_g = make_basic_forest<pi_version_v>(s_rows);
      walked_count = 0;
      const auto two_starts =
          calculate_eulerian_path_directed_events<pi_version_v>(s_g, on_walk);
      if (two_starts.ok || !two_starts.edges.empty() || walked_count)
        fail("euler-two-starts-bail", seed);
      g_checks++;
    }

    // ---- reach : the cache-evolution hunt . the scc-lattice shapes
    // ( the multi-route condensations the deep rules want ) with MANY
    // query rounds on ONE checker : every can_reach traversal moves
    // the cache / traversed / interval state , the later rounds '
    // cold pairs meet the evolved states . every answer pinned to
    // the brute closure
    for (uintlen_t hunt = 0; hunt < 3; ++hunt) {
      // the shape : comps of 1 - 3 nodes , the intra arcs close the
      // cycles , the inter arcs form a layered lattice ( chains ,
      // diamonds , skips ) , a self loop and a duplicate arc now and
      // then
      const uintlen_t comps = uintlen_t(3 + g_div.mod(rng(), 4, seed));
      std::vector<uintlen_t> comp_begin{};
      uintlen_t n = 0;
      for (uintlen_t c = 0; c < comps; ++c) {
        comp_begin.push_back(n);
        n += uintlen_t(1 + g_div.mod(rng(), 3, seed));
      }
      comp_begin.push_back(n);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t c = 0; c < comps; ++c) {
        const uintlen_t b = comp_begin[c], e = comp_begin[c + 1];
        for (uintlen_t u = b; u < e; ++u) {
          if (e - b > 1)
            rows[u].push_back(u + 1 == e ? b : u + 1);
          if (g_div.mod(rng(), 4, seed) == 0)
            rows[u].push_back(u); // the self loop
        }
        if (e - b > 1 && g_div.mod(rng(), 2, seed) == 0)
          rows[b].push_back(b + 1); // the duplicate arc
      }
      for (uintlen_t c = 0; c + 1 < comps; ++c)
        for (uintlen_t d = c + 1; d < comps; ++d)
          if (d == c + 1 || g_div.mod(rng(), 3, seed) == 0) {
            const uintlen_t u =
                comp_begin[c] +
                g_div.mod(rng(), comp_begin[c + 1] - comp_begin[c], seed);
            const uintlen_t v =
                comp_begin[d] +
                g_div.mod(rng(), comp_begin[d + 1] - comp_begin[d], seed);
            rows[u].push_back(v);
          }
      const auto forest = make_basic_forest<pi_version_v>(rows);
      const auto closure = brute_reach_closure(forest);
      reachability_checker_t<pi_version_v> ck{rows};
      // the pair list , fisher-yates'd per round
      std::vector<pair_t<uintlen_t, uintlen_t>> pairs{};
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = 0; v < n; ++v)
          pairs.push_back({u, v});
      for (uintlen_t round = 0; round < 3; ++round) {
        for (uintlen_t k = pairs.size(); k > 1; --k) {
          const uintlen_t j = g_div.mod(rng(), k, seed);
          std::swap(pairs[k - 1], pairs[j]);
        }
        for (const auto &p : pairs) {
          const bool got = ck.can_reach(p.first, p.second);
          if (got != !!closure[p.first][p.second])
            fail("reach-evolution-hunt", seed);
          g_checks++;
        }
      }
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
inline int run_test_graph_fuzz_gaps_s63_resolved_faces(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s63_resolved_faces",
      [](fn::fuzz_state_t &st) { fn::s63_resolved_faces(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
