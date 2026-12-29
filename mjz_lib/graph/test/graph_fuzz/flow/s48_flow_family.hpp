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

// the s48 round of the graph fuzz campaign : the flow family --
// Dinic 's maximum flow vs the brute-force minimum cut ( every S/T
// split of a tiny graph ) , the min-cut certificate ( the crossing
// arcs ' capacity sum equals the flow ) , the st cut 's side , and
// the successive-shortest-path min-cost flow : value , capacity ,
// conservation , the cost identity , the flow_limit knob , and the
// optimality CERTIFICATE -- no negative-cost cycle in the residual
// ( Bellman-Ford from a virtual source ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_flow_s48_flow_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_flow_s48_flow_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s48_flow_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s48]\n");
  {
    // a tiny digraph : n <= 7 so the brute cut enumerates 2^(n-2)
    // splits , caps small , s = 0 , t = n-1
    const uintlen_t n = uintlen_t(3 + g_div.mod(rng(), 5, seed));
    const uintlen_t s = 0, t = n - 1;
    std::vector<std::vector<uintlen_t>> succs(n);
    std::vector<pair_t<uintlen_t, uintlen_t>> arcs{};
    for (uintlen_t u = 0; u < n; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        uintlen_t v = uintlen_t(g_div.mod(rng(), n, seed));
        if (v == u)
          v = (v + 1) % n; // no self loops : they never carry s-t flow
        succs[u].push_back(v);
        arcs.push_back({u, v});
      }
    }
    const uintlen_t m = uintlen_t(arcs.size());
    std::vector<uint32_t> caps(m);
    for (uintlen_t e = 0; e < m; ++e)
      caps[e] = uint32_t(1 + g_div.mod(rng(), 6, seed));
    // the sanitizing costs : no negative cycle ANYWHERE ( the SSP
    // contract ) -- the cheapest arc per pair is the best a simple
    // cycle can do ( a negative closed walk exists iff some choice
    // of parallel arcs sums negative ) ; dirty instances get |cost|
    std::vector<int64_t> cost(m);
    for (uintlen_t e = 0; e < m; ++e)
      cost[e] = int64_t(g_div.mod(rng(), 19, seed)) - 9;
    {
      bool negative_cycle = false;
      // Floyd-Warshall over the cheapest per-pair cost ( tiny n )
      std::vector<int64_t> d(n * n, 0x7fffffffffffffff);
      for (uintlen_t u = 0; u < n; ++u)
        d[u * n + u] = 0;
      for (uintlen_t e = 0; e < m; ++e) {
        const uintlen_t u = arcs[e].first, v = arcs[e].second;
        if (cost[e] < d[u * n + v])
          d[u * n + v] = cost[e];
      }
      for (uintlen_t k = 0; k < n; ++k)
        for (uintlen_t i = 0; i < n; ++i)
          for (uintlen_t j = 0; j < n; ++j)
            if (d[i * n + k] < 0x7fffffffffffffff &&
                d[k * n + j] < 0x7fffffffffffffff &&
                d[i * n + k] + d[k * n + j] < d[i * n + j])
              d[i * n + j] = d[i * n + k] + d[k * n + j];
      for (uintlen_t u = 0; u < n; ++u)
        if (d[u * n + u] < 0)
          negative_cycle = true;
      if (negative_cycle)
        for (auto &c : cost)
          c = c < 0 ? -c : c;
    }
    auto g = make_basic_forest<pi_version_v>(succs);
    // ---- the brute-force minimum cut over every S/T split
    uint32_t min_cut = ~uint32_t(0);
    for (uintlen_t bits = 0; bits < (uintlen_t(1) << (n - 2)); ++bits) {
      std::vector<char> in_s(n, 0);
      in_s[s] = 1;
      for (uintlen_t u = 1; u + 1 < n; ++u)
        in_s[u] = char((bits >> (u - 1)) & 1);
      uint32_t cut = 0;
      for (uintlen_t e = 0; e < m; ++e)
        if (in_s[arcs[e].first] && !in_s[arcs[e].second])
          cut += caps[e];
      min_cut = cut < min_cut ? cut : min_cut;
    }
    // ---- Dinic vs the brute cut
    const auto fl = calculate_maximum_flow<pi_version_v>(s, t, g, caps);
    if (fl.flow != min_cut)
      fail("flow-value-vs-brute-cut", seed);
    // the certificate : the crossing arcs of the reported side sum to
    // the flow , and every arc INTO the side carries nothing
    {
      uint32_t crossing = 0;
      bool ok = true;
      for (uintlen_t e = 0; e < m; ++e) {
        const auto [u, v] = arcs[e];
        if (fl.cut_side[u] && !fl.cut_side[v])
          crossing += caps[e];
        if (!fl.cut_side[u] && fl.cut_side[v] && fl.edge_flow[e])
          ok = false; // flow entering the source side : impossible
      }
      if (crossing != fl.flow || !ok || !fl.cut_side[s] || fl.cut_side[t])
        fail("flow-cut-certificate", seed);
    }
    // conservation + capacity of the max flow
    {
      bool ok = fl.edge_flow.size() == m;
      for (uintlen_t e = 0; e < m && ok; ++e)
        ok = fl.edge_flow[e] <= caps[e];
      for (uintlen_t v = 0; v < n && ok; ++v) {
        if (v == s || v == t)
          continue;
        int64_t net = 0;
        for (uintlen_t e = 0; e < m; ++e) {
          if (arcs[e].second == v)
            net += fl.edge_flow[e];
          if (arcs[e].first == v && arcs[e].second != v)
            net -= fl.edge_flow[e];
        }
        ok = net == 0;
      }
      if (!ok)
        fail("flow-conservation", seed);
    }
    g_checks++;
    // ---- the st cut : the crossing input arcs and the side
    {
      const auto cut = calculate_st_min_cut<pi_version_v>(s, t, g, caps);
      uint32_t cross = 0;
      for (uintlen_t e = 0; e < m; ++e)
        if (cut.source_side[arcs[e].first] && !cut.source_side[arcs[e].second])
          cross += caps[e];
      if (cut.weight != min_cut || cross != cut.weight)
        fail("stcut-crossing-weight", seed);
      // the cut edges are exactly the crossing input ids , ascending
      std::vector<uintlen_t> want{};
      for (uintlen_t e = 0; e < m; ++e)
        if (cut.source_side[arcs[e].first] && !cut.source_side[arcs[e].second])
          want.push_back(e);
      if (cut.cut_edges != want)
        fail("stcut-edge-list", seed);
    }
    g_checks++;
    // ---- the min-cost flow : the full run
    const auto mc = calculate_min_cost_flow<pi_version_v>(s, t, g, caps, cost);
    if (mc.flow != min_cut)
      fail("mcf-carries-max-flow", seed);
    {
      bool ok = mc.edge_flow.size() == m;
      for (uintlen_t e = 0; e < m && ok; ++e)
        ok = mc.edge_flow[e] <= caps[e];
      for (uintlen_t v = 0; v < n && ok; ++v) {
        if (v == s || v == t)
          continue;
        int64_t net = 0;
        for (uintlen_t e = 0; e < m; ++e) {
          if (arcs[e].second == v)
            net += mc.edge_flow[e];
          if (arcs[e].first == v && arcs[e].second != v)
            net -= mc.edge_flow[e];
        }
        ok = net == 0;
      }
      if (!ok)
        fail("mcf-conservation", seed);
      int64_t csum = 0;
      for (uintlen_t e = 0; e < m; ++e)
        csum += int64_t(mc.edge_flow[e]) * cost[e];
      if (csum != mc.cost)
        fail("mcf-cost-identity", seed);
    }
    // THE OPTIMALITY CERTIFICATE : rebuild the residual from
    // edge_flow ( nothing internal ) and Bellman-Ford a virtual
    // source feeding everything -- any negative cycle is an
    // improving rerouting , so there must be none
    {
      struct rarc_t {
        uintlen_t from{}, to{};
        int64_t w{};
      };
      std::vector<rarc_t> res{};
      for (uintlen_t e = 0; e < m; ++e) {
        const auto [a, b] = arcs[e];
        if (mc.edge_flow[e] < caps[e])
          res.push_back({a, b, cost[e]});
        if (mc.edge_flow[e] > 0)
          res.push_back({b, a, -cost[e]});
      }
      std::vector<int64_t> dist(n + 1, 0); // the virtual node : n
      for (uintlen_t round = 0; round <= n; ++round) {
        bool changed = false;
        for (const rarc_t &a : res)
          if (dist[a.from] + a.w < dist[a.to]) {
            dist[a.to] = dist[a.from] + a.w;
            changed = true;
          }
        if (!changed)
          break;
        if (round == n)
          fail("mcf-residual-negative-cycle", seed);
      }
    }
    g_checks++;
    // ---- the flow_limit knob : a half-capacity budget run is a
    // min-cost flow of that value too ( the same certificate )
    if (min_cut > 1) {
      const uintlen_t limit = min_cut / 2;
      const auto ml =
          calculate_min_cost_flow<pi_version_v>(s, t, g, caps, cost, limit);
      if (ml.flow != limit)
        fail("mcf-limit-value", seed);
      struct rarc_t {
        uintlen_t from{}, to{};
        int64_t w{};
      };
      std::vector<rarc_t> res{};
      for (uintlen_t e = 0; e < m; ++e) {
        const auto [a, b] = arcs[e];
        if (ml.edge_flow[e] < caps[e])
          res.push_back({a, b, cost[e]});
        if (ml.edge_flow[e] > 0)
          res.push_back({b, a, -cost[e]});
      }
      std::vector<int64_t> dist(n + 1, 0);
      for (uintlen_t round = 0; round <= n; ++round) {
        bool changed = false;
        for (const rarc_t &a : res)
          if (dist[a.from] + a.w < dist[a.to]) {
            dist[a.to] = dist[a.from] + a.w;
            changed = true;
          }
        if (!changed)
          break;
        if (round == n)
          fail("mcf-limit-certificate", seed);
      }
      int64_t csum = 0;
      for (uintlen_t e = 0; e < m; ++e)
        csum += int64_t(ml.edge_flow[e]) * cost[e];
      if (csum != ml.cost)
        fail("mcf-limit-cost-identity", seed);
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
inline int run_test_graph_fuzz_flow_s48_flow_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s48_flow_family",
      [](fn::fuzz_state_t &st) { fn::s48_flow_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
