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

// the s18 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_schedule_s18_critical_path_mii_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_schedule_s18_critical_path_mii_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s18_critical_path_mii(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s18]\n");
  {
    // 18. the critical path list schedule + the recurrence mii .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 2);
      const uintlen_t resource_classes =
          uintlen_t(1 + g_div.mod(rng(), 2, seed));
      std::vector<uintlen_t> lat(g.n), cap(resource_classes);
      std::vector<std::vector<uintlen_t>> use(g.n);
      for (uintlen_t b = 0; b < g.n; ++b) {
        lat[b] = uintlen_t(1 + g_div.mod(rng(), 4, seed));
        use[b].resize(resource_classes);
        for (uintlen_t r = 0; r < resource_classes; ++r)
          use[b][r] = uintlen_t(g_div.mod(rng(), 3, seed));
      }
      for (uintlen_t r = 0; r < resource_classes; ++r)
        cap[r] = uintlen_t(1 + g_div.mod(rng(), 3, seed));
      for (uintlen_t b = 0; b < g.n; ++b)
        for (uintlen_t r = 0; r < resource_classes; ++r)
          use[b][r] = uintlen_t(g_div.mod(rng(), cap[r] + 1, seed));
      // the dependence rows : every node waits for random others ( cycles
      // included ) .
      std::vector<std::vector<uintlen_t>> rows(g.n);
      for (uintlen_t b = 0; b < g.n; ++b) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t i = 0; i < cnt; ++i)
          rows[b].push_back(uintlen_t(g_div.mod(rng(), g.n, seed)));
      }
      auto depf = make_basic_forest<pi_version_v>(rows);
      std::vector<uintlen_t> order{}, starts{}, unsched{};
      auto [ord, strt, makespan] =
          calculate_critical_path_list_schedule<pi_version_v>(
              depf, [&](uintlen_t b) noexcept { return lat[b]; },
              resource_classes,
              [&](uintlen_t b, uintlen_t r) noexcept { return use[b][r]; },
              [&](uintlen_t r) noexcept { return cap[r]; },
              [&](uintlen_t b, uintlen_t s) noexcept {
                order.push_back(b);
                starts.push_back(s);
              },
              [&](uintlen_t b) noexcept { unsched.push_back(b); });
      // the brute scc filter : nontrivial or self depending nodes only .
      std::vector<uint8_t> want_sched(g.n, 1);
      for (uintlen_t u = 0; u < g.n; ++u)
        for (uintlen_t v = 0; v < g.n; ++v) {
          bool uv = false, vu = false;
          std::vector<uint8_t> seen(g.n, 0);
          std::vector<uintlen_t> stack{u};
          seen[u] = 1;
          while (!stack.empty()) {
            const uintlen_t x = stack.back();
            stack.pop_back();
            for (uintlen_t s : rows[x]) {
              if (s == v)
                uv = true;
              if (!seen[s]) {
                seen[s] = 1;
                stack.push_back(s);
              }
            }
          }
          std::ranges::fill(seen, uint8_t());
          stack = {v};
          seen[v] = 1;
          while (!stack.empty()) {
            const uintlen_t x = stack.back();
            stack.pop_back();
            for (uintlen_t s : rows[x]) {
              if (s == u)
                vu = true;
              if (!seen[s]) {
                seen[s] = 1;
                stack.push_back(s);
              }
            }
          }
          if (u != v && uv && vu)
            want_sched[u] = want_sched[v] = 0;
        }
      for (uintlen_t b = 0; b < g.n; ++b)
        for (uintlen_t d : rows[b])
          if (d == b)
            want_sched[b] = 0;
      std::vector<uintlen_t> want_unsched{};
      for (uintlen_t b = 0; b < g.n; ++b)
        if (!want_sched[b])
          want_unsched.push_back(b);
      if (unsched != want_unsched)
        fail("schedule-unschedulable", seed);
      if (order.size() + unsched.size() != g.n)
        fail("schedule-count", seed);
      std::vector<uintlen_t> start_of(g.n, uintlen_t(-1));
      for (size_t i = 0; i < order.size(); ++i)
        start_of[order[i]] = starts[i];
      for (uintlen_t b = 0; b < g.n; ++b)
        for (uintlen_t d : rows[b])
          if (start_of[b] != uintlen_t(-1) && start_of[d] != uintlen_t(-1))
            if (start_of[b] < start_of[d] + lat[d])
              fail("schedule-dep-order", seed);
      for (uintlen_t r = 0; r < resource_classes; ++r)
        for (uintlen_t t = 0; t < makespan; ++t) {
          uintlen_t load{};
          for (size_t i = 0; i < order.size(); ++i)
            if (starts[i] <= t && t < starts[i] + lat[order[i]])
              load += use[order[i]][r];
          if (load > cap[r])
            fail("schedule-resource", seed);
        }
      g_checks++;
      // the recurrence mii : the exact max over simple cycles , by brute
      // enumeration on the small digraph .
      {
        const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 4, seed));
        std::vector<std::vector<uintlen_t>> mrows(m);
        for (uintlen_t b = 0; b < m; ++b) {
          const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
          for (uintlen_t i = 0; i < cnt; ++i)
            mrows[b].push_back(uintlen_t(g_div.mod(rng(), m, seed)));
        }
        auto mf = make_basic_forest<pi_version_v>(mrows);
        std::vector<uintlen_t> elat(mf.edge_count()), edist(mf.edge_count());
        // the distances may be 0 now : the unbounded sentinel ( the zero
        // distance positive latency cycle ) and the 0 / 0 cycles ride the
        // same generator as the bounded ones — the deterministic pins in
        // opt_kernels_test are no longer the sentinel 's only exercise .
        uintlen_t max_latency{};
        for (uintlen_t i = 0; i < mf.edge_count(); ++i) {
          elat[i] = uintlen_t(g_div.mod(rng(), 6, seed));
          edist[i] = uintlen_t(g_div.mod(rng(), 3, seed));
          max_latency = std::max(max_latency, elat[i]);
        }
        const uintlen_t unbounded_cap = max_latency * m;
        const uintlen_t got = calculate_recurrence_mii<pi_version_v>(
            mf, [&](uintlen_t e) noexcept { return elat[e]; },
            [&](uintlen_t e) noexcept { return edist[e]; });
        uintlen_t want{};
        // enumerate cycles the plain way : walk every simple path once .
        for (uintlen_t start = 0; start < m; ++start) {
          std::vector<uintlen_t> stack_nodes{start};
          std::vector<uint64_t> lat_stack{}, dist_stack{};
          std::vector<uintlen_t> edge_stack{};
          auto walk = [&](auto &&self, uintlen_t node) noexcept -> void {
            for (uintlen_t e = mf.basic_index_range()[node].i;
                 e < uintlen_t(mf.basic_index_range()[node].i) +
                         mf.index_range()[node].size();
                 ++e) {
              const uintlen_t s = mf.edges[e];
              if (s == start) {
                uint64_t ls = uint64_t(elat[e]), ds = uint64_t(edist[e]);
                for (size_t i = 0; i < edge_stack.size(); ++i) {
                  ls += elat[edge_stack[i]];
                  ds += edist[edge_stack[i]];
                }
                // the zero distance cases : a positive latency cycle with
                // zero distance is unbounded ( the kernel 's latency cap )
                // , a 0 / 0 cycle carries no ratio at all .
                if (!ds) {
                  if (ls)
                    want = std::max<uintlen_t>(want, unbounded_cap);
                  continue;
                }
                want = std::max<uintlen_t>(want, uintlen_t((ls + ds - 1) / ds));
                continue;
              }
              if (std::ranges::find(stack_nodes, s) != stack_nodes.end())
                continue;
              stack_nodes.push_back(s);
              edge_stack.push_back(e);
              self(self, s);
              edge_stack.pop_back();
              stack_nodes.pop_back();
            }
          };
          walk(walk, start);
        }
        if (got != want)
          fail("recurrence-mii", seed);
        g_checks++;
      }
      // the degenerate domain : the zero node count answers of both
      // schedule faces ( the empty graph ) . the callbacks ride one
      // named set per kernel and answer BOTH faces -- the empty graph
      // AND a live two-node chain -- so the same closure instantiation
      // covers its own early return AND its body ( the empty-only
      // instantiation keeps its whole body dark , gcov counts every
      // closure separately ) .
      {
        std::vector<std::vector<uintlen_t>> no_rows{};
        uintlen_t sched_events = 0, sched_nodes = 0;
        auto nf = make_basic_forest<pi_version_v>(no_rows);
        auto lat1 = [](uintlen_t) noexcept { return uintlen_t(1); };
        auto use0 = [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); };
        auto cap1 = [](uintlen_t) noexcept { return uintlen_t(1); };
        auto on_sched = [&](uintlen_t, uintlen_t) noexcept { sched_events++; };
        auto on_unsched = [&](uintlen_t) noexcept { sched_nodes++; };
        auto [o2, s2, mk2] =
            calculate_critical_path_list_schedule<pi_version_v>(
                nf, lat1, 1, use0, cap1, on_sched, on_unsched);
        // the empty schedule streams nothing back
        if (!(o2.empty() && mk2 == 0) || sched_events || sched_nodes)
          fail("schedule-zero-nodes", seed);
        // the same closures over a live chain : the empty face 's own
        // instantiation walks its full body ( two nodes , one dep ,
        // both scheduled in latency order ) .
        {
          std::vector<std::vector<uintlen_t>> rows2{{}, {0}};
          auto chain = make_basic_forest<pi_version_v>(rows2);
          auto [o3, s3, mk3] =
              calculate_critical_path_list_schedule<pi_version_v>(
                  chain, lat1, 1, use0, cap1, on_sched, on_unsched);
          if (o3.size() != 2 || mk3 != 2 || s3.size() != 2 ||
              sched_events != 2 || sched_nodes)
            fail("schedule-live-chain", seed);
          if (s3[o3[0]] + 1 > s3[o3[1]] || s3[o3[1]] + 1 < mk3)
            fail("schedule-live-chain-times", seed);
          g_checks++;
        }
        const auto mii_empty =
            calculate_recurrence_mii<pi_version_v>(nf, lat1, lat1);
        if (mii_empty)
          fail("mii-zero-nodes", seed);
        // the same closures over a live self loop : RecMII = the
        // latency ( one edge , distance one ) .
        {
          std::vector<std::vector<uintlen_t>> rows3{{0}};
          auto loop = make_basic_forest<pi_version_v>(rows3);
          const auto mii_loop =
              calculate_recurrence_mii<pi_version_v>(loop, lat1, lat1);
          if (mii_loop != 1)
            fail("mii-live-self-loop", seed);
          g_checks++;
        }
        g_checks++;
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
inline int run_test_graph_fuzz_schedule_s18_critical_path_mii(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s18_critical_path_mii",
      [](fn::fuzz_state_t &st) { fn::s18_critical_path_mii(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
