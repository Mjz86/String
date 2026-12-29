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

// s119_flow_family.hpp -- THE FLOW FAMILY ROUND ( the s119 worklist ) :
// the max-flow family of opt/flow.hpp driven face by face -- the
// residual skeleton itself ( residual_graph_t::make + the arc-pair
// members arc_tail / arc_cap / arc_push / arc_row_begin / arc_row_end +
// reachable_side : public members of the detail struct , driven
// directly ) , the detail kernels dinic_run_ / edge_flows_of_ /
// flow_value_of_ ( detail-namespace free functions , driven directly --
// the public events faces ALSO ride them under the hood ) , and the
// six public faces ( calculate_maximum_flow_events + range twin ,
// calculate_st_min_cut_events + range twin , calculate_min_cost_flow_
// events + range twin ) . the oracle : a plain-C++ Edmonds-Karp mirror
// over my own arc board ( repeated BFS augmentation ) :
// ( s119a ) the residual skeleton -- make 's arc pairs + row bounds +
//   the push bookkeeping vs my own board ;
// ( s119b ) the dinic differential -- dinic_run_ on a fresh residual
//   vs the mirror : the value , the augmentation stream sum , the
//   decode ( edge i rides arcs 2i / 2i^1 ) , the conservation
//   ( in-flow == out-flow per node , the source/sink nets ) , the
//   residual side vs my own residual reach , the min-cut certificate
//   over the mirror 's side ( crossing saturated , entering dry , the
//   weight == the value ) , the self loops never carrying ;
// ( s119c ) the events faces vs the mirror -- the max flow ( value +
//   stream + conservation + side ) , the st min cut ( weight + the
//   ascending crossing id list ) ;
// ( s119d ) the min-cost events face -- the value , the conservation ,
//   the cost identity , the no-negative-cycle optimality certificate ,
//   the flow_limit knob ( half budget + the zero limit ) , the range
//   twins ( the s83 discipline : the plain face == the events face ) ;
// ( s119e ) the degenerate shapes -- the empty board ( only the guarded
//   detail faces : the reachable_side entry contract keeps an
//   out-of-range end off the public pair ) , the lone node ( source ==
//   sink answers the empty flow -- the s59 recorded contract , the
//   junk SINK rides the dinic guard ; a junk SOURCE would burn
//   side[entry] , never fed ) , the single edge + its self loop , the
//   disconnected source/sink ( the zero flow , the source reach as the
//   side , the empty cut ) , the parallel edges ( every max flow
//   saturates them all : the per-edge mirror equality ) , the chain
//   ( every edge an s-t bridge : the per-edge mirror equality , the
//   self loops riding ) . the flow pair holds the clean-rows contract
//   ( make 's own asserts -- junk targets never ride this family ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_flow_s119_flow_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_flow_s119_flow_family_FILE_

#include "../../../opt/flow.hpp"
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
using namespace mjz::graph_ns::opt_ns;

static void s119_flow_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s119]\n");
  {
    // the draw : a tiny digraph , n 2..7 , parallel edges + self loops
    // legal input ( the flow model 's own ) , s = 0 , t = n-1
    const uintlen_t nb = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    const uintlen_t s = 0, t = nb - 1;
    std::vector<std::vector<uintlen_t>> rows(nb);
    for (uintlen_t u = 0; u < nb; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        const uintlen_t v = uintlen_t(g_div.mod(rng(), nb, seed));
        rows[u].push_back(v);
      }
    }
    if (g_div.mod(rng(), 2, seed) == 0) // the direct s-t arc , half the time
      rows[s].push_back(t);
    if (rows[s].empty()) // the source never goes dry : one live arc at least
      rows[s].push_back(t);
    // the arc list rides the rows EXACTLY : row-major , the edge-id order
    // make_basic_forest assigns -- an arc appended to row s seats INSIDE
    // row s 's span , never at the global tail ( the caps / costs below
    // index by the lib 's own edge ids , so the alignment is the load-
    // bearing one )
    std::vector<pair_t<uintlen_t, uintlen_t>> arcs{};
    for (uintlen_t u = 0; u < nb; ++u)
      for (uintlen_t v : rows[u])
        arcs.push_back({u, v});
    const uintlen_t m = uintlen_t(arcs.size());
    std::vector<uint32_t> caps(m);
    for (uintlen_t e = 0; e < m; ++e)
      caps[e] = uint32_t(1 + g_div.mod(rng(), 6, seed));
    const auto g = make_basic_forest<pi_version_v>(rows);
    if (g.node_count() != nb || g.edge_count() != m)
      fail("flow-draw-shape",
           seed); // the row-major edge-id contract my arcs ride
    auto cap_cb = [&](uintlen_t e) noexcept { return caps[e]; };

    // the costs for the min-cost faces : signed draws sanitized by the
    // floyd-warshall cheapest-per-pair sweep ( the s48 discipline -- a
    // negative cycle is out of the SSP contract , a negative self loop
    // included )
    std::vector<int64_t> costs(m);
    for (uintlen_t e = 0; e < m; ++e)
      costs[e] = int64_t(g_div.mod(rng(), 19, seed)) - 9;
    {
      bool negative_cycle = false;
      std::vector<int64_t> d((size_t)(nb)*size_t(nb), 0x7fffffffffffffff);
      for (uintlen_t u = 0; u < nb; ++u)
        d[size_t(u) * nb + size_t(u)] = 0;
      for (uintlen_t e = 0; e < m; ++e) {
        const uintlen_t u = arcs[e].first, v = arcs[e].second;
        if (costs[e] < d[size_t(u) * nb + size_t(v)])
          d[size_t(u) * nb + size_t(v)] = costs[e];
      }
      for (uintlen_t k = 0; k < nb; ++k)
        for (uintlen_t i = 0; i < nb; ++i)
          for (uintlen_t j = 0; j < nb; ++j)
            if (d[size_t(i) * nb + size_t(k)] < 0x7fffffffffffffff &&
                d[size_t(k) * nb + size_t(j)] < 0x7fffffffffffffff &&
                d[size_t(i) * nb + size_t(k)] + d[size_t(k) * nb + size_t(j)] <
                    d[size_t(i) * nb + size_t(j)])
              d[size_t(i) * nb + size_t(j)] =
                  d[size_t(i) * nb + size_t(k)] + d[size_t(k) * nb + size_t(j)];
      for (uintlen_t u = 0; u < nb; ++u)
        if (d[size_t(u) * nb + size_t(u)] < 0)
          negative_cycle = true;
      if (negative_cycle)
        for (auto &x : costs)
          x = x < 0 ? -x : x;
    }
    auto cost_cb = [&](uintlen_t e) noexcept { return costs[e]; };

    // ---- the plain-C++ Edmonds-Karp mirror : one generic lambda over
    // any tiny arc board -- repeated BFS augmentation , bottleneck ,
    // apply , until no path is left ( the brute oracle )
    auto ek_value_flows =
        [&](uintlen_t nn, uintlen_t ss, uintlen_t tt,
            const std::vector<pair_t<uintlen_t, uintlen_t>> &aa,
            const std::vector<uint32_t> &cc) noexcept {
          const uintlen_t mm = uintlen_t(aa.size());
          std::vector<uint32_t> fl(mm, 0);
          std::vector<std::vector<uintlen_t>> out_adj(nn), in_adj(nn);
          for (uintlen_t e = 0; e < mm; ++e) {
            out_adj[aa[e].first].push_back(e);
            in_adj[aa[e].second].push_back(e);
          }
          uint32_t val = 0;
          for (;;) {
            std::vector<uintlen_t> par(nn, uintlen_t(-1));
            std::vector<uint8_t> pdir(nn, 0);
            std::vector<uint8_t> seen(nn, 0);
            std::vector<uintlen_t> bfs{ss};
            seen[ss] = 1;
            for (uintlen_t qh = 0; qh < bfs.size(); ++qh) {
              const uintlen_t u = bfs[qh];
              for (uintlen_t e : out_adj[u]) { // the forward residual
                const uintlen_t v = aa[e].second;
                if (v != u && cc[e] - fl[e] > 0 && !seen[v]) {
                  seen[v] = 1;
                  par[v] = e;
                  pdir[v] = 0;
                  bfs.push_back(v);
                }
              }
              for (uintlen_t e : in_adj[u]) { // the backward residual
                const uintlen_t v = aa[e].first;
                if (v != u && fl[e] > 0 && !seen[v]) {
                  seen[v] = 1;
                  par[v] = e;
                  pdir[v] = 1;
                  bfs.push_back(v);
                }
              }
            }
            if (!seen[tt])
              break;
            uint32_t d = ~uint32_t(0);
            for (uintlen_t v = tt; v != ss;) {
              const uintlen_t e = par[v];
              const uint32_t r = pdir[v] ? fl[e] : cc[e] - fl[e];
              d = r < d ? r : d;
              v = pdir[v] ? aa[e].second : aa[e].first;
            }
            for (uintlen_t v = tt; v != ss;) {
              const uintlen_t e = par[v];
              if (pdir[v])
                fl[e] -= d;
              else
                fl[e] += d;
              v = pdir[v] ? aa[e].second : aa[e].first;
            }
            val += d;
          }
          return std::pair<uint32_t, std::vector<uint32_t>>{val, fl};
        };

    // the residual-side mirror : my own arc board at the mirror 's final
    // flows ( the forward headroom + the backward cancellation )
    auto side_of = [&](uintlen_t nn, uintlen_t ss,
                       const std::vector<pair_t<uintlen_t, uintlen_t>> &aa,
                       const std::vector<uint32_t> &cc,
                       const std::vector<uint32_t> &fl) noexcept {
      std::vector<uint8_t> sd(nn, 0);
      std::vector<uintlen_t> stk{ss};
      sd[ss] = 1;
      while (!stk.empty()) {
        const uintlen_t u = stk.back();
        stk.pop_back();
        for (uintlen_t e = 0; e < aa.size(); ++e) {
          if (aa[e].first == u && cc[e] - fl[e] > 0 && !sd[aa[e].second]) {
            sd[aa[e].second] = 1;
            stk.push_back(aa[e].second);
          }
          if (aa[e].second == u && fl[e] > 0 && !sd[aa[e].first]) {
            sd[aa[e].first] = 1;
            stk.push_back(aa[e].first);
          }
        }
      }
      return sd;
    };

    // the conservation oracle : in-flow == out-flow per node ( the self
    // loop nets zero , skipped ) , the bounds , the source/sink nets
    auto consv = [&](uintlen_t nn, uintlen_t ss, uintlen_t tt,
                     const std::vector<pair_t<uintlen_t, uintlen_t>> &aa,
                     const std::vector<uint32_t> &cc,
                     const std::vector<uint32_t> &fl, uint32_t val) noexcept {
      const uintlen_t mm = uintlen_t(aa.size());
      if (fl.size() != size_t(mm))
        return false;
      for (uintlen_t e = 0; e < mm; ++e)
        if (fl[e] > cc[e])
          return false;
      int64_t snet = 0, tnet = 0;
      for (uintlen_t v = 0; v < nn; ++v) {
        int64_t net = 0;
        for (uintlen_t e = 0; e < mm; ++e) {
          if (aa[e].first == aa[e].second)
            continue; // the self loop : both ends one node , nets zero
          if (aa[e].second == v)
            net += int64_t(fl[e]);
          if (aa[e].first == v)
            net -= int64_t(fl[e]);
        }
        if (v == ss)
          snet = net;
        else if (v == tt)
          tnet = net;
        else if (net != 0)
          return false;
      }
      // the source 's net is inflow MINUS outflow : -val ( the value is
      // the OUT-side of the source ) , the sink 's its +val mirror
      return snet == -int64_t(val) && tnet == int64_t(val);
    };

    // the min-cut certificate over the mirror 's side : every crossing
    // edge saturated by the lib 's own per-edge flow , every entering
    // edge dry , the crossing weight == the value
    auto cut_cert =
        [&](const std::vector<pair_t<uintlen_t, uintlen_t>> &aa,
            const std::vector<uint32_t> &cc, const std::vector<uint8_t> &sd,
            const std::vector<uint32_t> &fl, uint32_t val) noexcept {
          uint32_t cross = 0;
          for (uintlen_t e = 0; e < aa.size(); ++e) {
            if (sd[aa[e].first] && !sd[aa[e].second]) {
              if (fl[e] != cc[e])
                return false;
              cross += cc[e];
            }
            if (!sd[aa[e].first] && sd[aa[e].second] && fl[e])
              return false;
          }
          return cross == val;
        };

    // the min-cost optimality certificate : the residual of the reported
    // flow carries no negative cycle ( Bellman-Ford off a virtual source )
    auto no_neg_cycle =
        [&](uintlen_t nn, const std::vector<pair_t<uintlen_t, uintlen_t>> &aa,
            const std::vector<uint32_t> &cc, const std::vector<int64_t> &w,
            const std::vector<uint32_t> &fl) noexcept {
          struct rc_t {
            uintlen_t a{}, b{};
            int64_t w{};
          };
          std::vector<rc_t> r{};
          for (uintlen_t e = 0; e < aa.size(); ++e) {
            if (fl[e] < cc[e])
              r.push_back({aa[e].first, aa[e].second, w[e]});
            if (fl[e] > 0)
              r.push_back({aa[e].second, aa[e].first, -w[e]});
          }
          std::vector<int64_t> dist((size_t)(nn) + 1, 0);
          for (uintlen_t round = 0; round <= nn; ++round) {
            bool changed = false;
            for (const rc_t &a : r)
              if (dist[a.a] + a.w < dist[a.b]) {
                dist[a.b] = dist[a.a] + a.w;
                changed = true;
              }
            if (!changed)
              return true;
            if (round == nn)
              return false;
          }
          return true;
        };

    const auto [mir_val, mir_f] = ek_value_flows(nb, s, t, arcs, caps);
    const auto mir_side = side_of(nb, s, arcs, caps, mir_f);

    // ( s119a ) the residual skeleton : make + the arc-pair identity +
    // the row bounds + the push bookkeeping -- the detail struct 's own
    // public members , called directly
    using res_t = opt_ns::detail::residual_graph_t<pi_version_v, uint32_t>;
    {
      auto res = res_t::make(g, cap_cb);
      if (res.node_count != nb || res.arc_ids.size() != size_t(2 * m) ||
          res.arc_headroom.size() != size_t(2 * m))
        fail("res-skeleton-shape", seed);
      g_checks++;
      for (uintlen_t u = 0; u < nb; ++u) {
        uintlen_t want = 0;
        for (uintlen_t e = 0; e < m; ++e) {
          if (arcs[e].first == u)
            ++want;
          if (arcs[e].second == u)
            ++want; // the self loop owns two slots on its one node
        }
        if (res.arc_row_end(u) - res.arc_row_begin(u) != want)
          fail("res-row-size", seed);
        for (uintlen_t k = res.arc_row_begin(u); k < res.arc_row_end(u); ++k) {
          if (res.arc_tail(res.arc_ids[k]) != u)
            fail("res-row-tail", seed);
          g_checks++;
        }
        g_checks++;
      }
      for (uintlen_t e = 0; e < m; ++e) {
        // the pair identity : arc 2i is u->v at cap , its twin v->u at zero
        if (res.arc_tail(e * 2) != arcs[e].first ||
            res.arc_to[e * 2] != arcs[e].second ||
            res.arc_tail(e * 2 + 1) != arcs[e].second ||
            res.arc_to[e * 2 + 1] != arcs[e].first)
          fail("res-pair-identity", seed);
        if (res.arc_cap(e * 2) != caps[e] || res.arc_cap(e * 2 + 1) != 0)
          fail("res-pair-caps", seed);
        g_checks += 2;
      }
      // the push bookkeeping : one unit leaves the forward arc , the twin
      // earns it , pushing it back along the twin restores the pair
      res.arc_push(0, 1);
      if (res.arc_cap(0) != caps[0] - 1 || res.arc_cap(1) != 1)
        fail("res-push-pair", seed);
      if (res.arc_tail(0) != arcs[0].first || res.arc_tail(1) != arcs[0].second)
        fail("res-push-tails", seed);
      res.arc_push(1, 1);
      if (res.arc_cap(0) != caps[0] || res.arc_cap(1) != 0)
        fail("res-push-restore", seed);
      g_checks += 3;
    }

    // ( s119b ) the dinic differential : dinic_run_ driven directly on a
    // fresh residual vs the Edmonds-Karp mirror -- the value , the
    // augmentation stream , the decode , the conservation , the side
    {
      auto res = res_t::make(g, cap_cb);
      uint32_t aug = 0;
      opt_ns::detail::dinic_run_<pi_version_v>(
          res, s, t, [&](uint32_t d) noexcept { aug += d; });
      const uint32_t val =
          opt_ns::detail::flow_value_of_<pi_version_v>(res, cap_cb, t);
      const auto ef = opt_ns::detail::edge_flows_of_<pi_version_v>(res, cap_cb);
      const auto side = res.reachable_side(s);
      if (val != mir_val)
        fail("dinic-value-vs-ek", seed);
      if (aug != val)
        fail("dinic-aug-sum", seed);
      g_checks += 2;
      if (ef.size() != size_t(m))
        fail("dinic-flows-size", seed);
      // the decode contract : edge i rides the pair ( 2i , 2i^1 ) , the
      // net flow the headroom difference ; a self loop never carries
      for (uintlen_t e = 0; e < m; ++e) {
        if (ef[e] != caps[e] - res.arc_headroom[e * 2])
          fail("dinic-decode", seed);
        if (arcs[e].first == arcs[e].second && ef[e])
          fail("dinic-self-loop-flow", seed);
        g_checks++;
      }
      if (!consv(nb, s, t, arcs, caps, ef, val))
        fail("dinic-conservation", seed);
      g_checks++;
      // the residual side : the mirror 's own reach ( the side is every
      // max flow 's residual reach -- the min-cut lattice 's floor ) ,
      // the sink shut out
      if (!side[s] || side[t])
        fail("dinic-side-ends", seed);
      for (uintlen_t v = 0; v < nb; ++v) {
        if (side[v] != mir_side[v])
          fail("dinic-side-vs-mirror", seed);
        g_checks++;
      }
      if (!cut_cert(arcs, caps, mir_side, ef, mir_val))
        fail("dinic-cut-certificate", seed);
      g_checks++;
    }

    // ( s119c ) the events faces vs the mirror : the max flow ( value +
    // stream + conservation + side ) , the st min cut ( weight + the
    // ascending crossing ids of its own side )
    {
      uint32_t aug = 0;
      const auto fe = calculate_maximum_flow_events<pi_version_v>(
          s, t, g, cap_cb, [&](uint32_t d) noexcept { aug += d; });
      if (fe.flow != mir_val || aug != fe.flow)
        fail("events-value-stream", seed);
      if (!consv(nb, s, t, arcs, caps, fe.edge_flow, fe.flow))
        fail("events-conservation", seed);
      g_checks += 2;
      for (uintlen_t v = 0; v < nb; ++v) {
        if (fe.cut_side[v] != mir_side[v])
          fail("events-side", seed);
        g_checks++;
      }
      if (!cut_cert(arcs, caps, mir_side, fe.edge_flow, mir_val))
        fail("events-cut-certificate", seed);
      g_checks++;

      // the st cut : the weight is the value , the crossing ids of ITS
      // OWN side , ascending
      const auto sc = calculate_st_min_cut_events<pi_version_v>(
          s, t, g, cap_cb, [](uint32_t) noexcept {});
      if (sc.weight != mir_val)
        fail("stcut-weight", seed);
      if (!sc.source_side[s] || sc.source_side[t])
        fail("stcut-ends", seed);
      g_checks += 2;
      std::vector<uintlen_t> want{};
      uint32_t cw = 0;
      for (uintlen_t e = 0; e < m; ++e) {
        if (sc.source_side[arcs[e].first] && !sc.source_side[arcs[e].second]) {
          want.push_back(e);
          cw += caps[e];
        }
      }
      if (cw != sc.weight || sc.cut_edges != want)
        fail("stcut-crossing-edges", seed);
      g_checks++;

      // the range twins : the plain faces == the events faces ( the s83
      // discipline )
      const auto fp = calculate_maximum_flow<pi_version_v>(s, t, g, caps);
      const auto sp = calculate_st_min_cut<pi_version_v>(s, t, g, caps);
      if (fp.flow != fe.flow || fp.edge_flow != fe.edge_flow ||
          fp.cut_side != fe.cut_side)
        fail("range-twin-max", seed);
      if (sp.weight != sc.weight || sp.source_side != sc.source_side ||
          sp.cut_edges != sc.cut_edges)
        fail("range-twin-stcut", seed);
      g_checks += 2;
    }

    // ( s119d ) the min-cost events face + its range twin : the value ,
    // the conservation , the cost identity , the optimality certificate ,
    // the flow_limit knob
    {
      uint32_t aug = 0;
      const auto mc = calculate_min_cost_flow_events<pi_version_v>(
          s, t, g, cap_cb, cost_cb, uintlen_t(-1),
          [&](uint32_t d) noexcept { aug += d; });
      if (mc.flow != mir_val || aug != mc.flow)
        fail("mcf-value-stream", seed);
      if (!consv(nb, s, t, arcs, caps, mc.edge_flow, mc.flow))
        fail("mcf-conservation", seed);
      int64_t csum = 0;
      for (uintlen_t e = 0; e < m; ++e)
        csum += int64_t(mc.edge_flow[e]) * costs[e];
      if (csum != mc.cost)
        fail("mcf-cost-identity", seed);
      g_checks += 3;
      if (!no_neg_cycle(nb, arcs, caps, costs, mc.edge_flow))
        fail("mcf-negative-cycle", seed);
      g_checks++;
      // the flow_limit knob : half the budget is itself an optimal flow
      // of that value -- then the zero limit dies before any push
      if (mir_val > 1) {
        const uintlen_t lim = mir_val / 2;
        const auto ml = calculate_min_cost_flow_events<pi_version_v>(
            s, t, g, cap_cb, cost_cb, lim, [](uint32_t) noexcept {});
        if (ml.flow != lim ||
            !consv(nb, s, t, arcs, caps, ml.edge_flow, uint32_t(lim)))
          fail("mcf-limit-value", seed);
        int64_t lsum = 0;
        for (uintlen_t e = 0; e < m; ++e)
          lsum += int64_t(ml.edge_flow[e]) * costs[e];
        if (lsum != ml.cost)
          fail("mcf-limit-cost", seed);
        if (!no_neg_cycle(nb, arcs, caps, costs, ml.edge_flow))
          fail("mcf-limit-certificate", seed);
        g_checks += 3;
        // the range twin carries the limit too
        const auto lp =
            calculate_min_cost_flow<pi_version_v>(s, t, g, caps, costs, lim);
        if (lp.flow != ml.flow || lp.cost != ml.cost ||
            lp.edge_flow != ml.edge_flow)
          fail("range-twin-mcf-limit", seed);
        g_checks++;
      }
      const auto mz = calculate_min_cost_flow_events<pi_version_v>(
          s, t, g, cap_cb, cost_cb, uintlen_t(0), [](uint32_t) noexcept {});
      if (mz.flow != 0 || mz.cost != 0)
        fail("mcf-zero-limit", seed);
      g_checks++;
      // the range twin on the full run
      const auto cp =
          calculate_min_cost_flow<pi_version_v>(s, t, g, caps, costs);
      if (cp.flow != mc.flow || cp.cost != mc.cost ||
          cp.edge_flow != mc.edge_flow)
        fail("range-twin-mcf", seed);
      g_checks++;
    }

    // ( s119e ) the degenerate shapes
    {
      const std::vector<std::vector<uintlen_t>> no_rows{};
      const std::vector<uint32_t> no_c{};
      auto zcb = [&](uintlen_t) noexcept { return uint32_t(0); };
      // the empty board : only the guarded detail faces ( make + the
      // dinic / flow_value / edge_flows guards ) -- reachable_side 's
      // entry contract keeps an out-of-range end off the empty pair
      {
        const auto eg = make_basic_forest<pi_version_v>(no_rows);
        auto res0 = res_t::make(eg, zcb);
        if (res0.node_count != 0 || !res0.arc_ids.empty() ||
            !res0.arc_headroom.empty())
          fail("flow-empty-skeleton", seed);
        opt_ns::detail::dinic_run_<pi_version_v>(res0, 0, 0,
                                                 [](uint32_t) noexcept {});
        if (opt_ns::detail::flow_value_of_<pi_version_v>(res0, zcb, 0) != 0)
          fail("flow-empty-value", seed);
        if (!opt_ns::detail::edge_flows_of_<pi_version_v>(res0, zcb).empty())
          fail("flow-empty-flows", seed);
        g_checks += 3;
      }
      // the lone node : the source==sink contract ( the empty flow , the
      // source-reachable side , zero edge flows ) + the junk SINK riding
      // the dinic guard -- a junk SOURCE would burn side[entry] , never fed
      {
        const std::vector<std::vector<uintlen_t>> lone_rows{{}};
        const auto lg = make_basic_forest<pi_version_v>(lone_rows);
        const auto l0 = calculate_maximum_flow_events<pi_version_v>(
            0, 0, lg, zcb, [](uint32_t) noexcept {});
        if (l0.flow != 0 || !l0.edge_flow.empty() || l0.cut_side.size() != 1 ||
            !l0.cut_side[0])
          fail("lone-self-flow", seed);
        const auto l1 = calculate_maximum_flow_events<pi_version_v>(
            0, 5, lg, zcb, [](uint32_t) noexcept {});
        if (l1.flow != 0 || l1.cut_side.size() != 1 || !l1.cut_side[0])
          fail("lone-junk-sink", seed);
        if (calculate_maximum_flow<pi_version_v>(0, 5, lg, no_c).flow != 0)
          fail("lone-range-twin", seed);
        const auto l3 = calculate_st_min_cut_events<pi_version_v>(
            0, 5, lg, zcb, [](uint32_t) noexcept {});
        if (l3.weight != 0 || l3.source_side.size() != 1 ||
            !l3.cut_edges.empty())
          fail("lone-stcut", seed);
        const auto l4 = calculate_st_min_cut<pi_version_v>(0, 0, lg, no_c);
        if (l4.weight != 0 || l4.source_side.size() != 1)
          fail("lone-stcut-twin", seed);
        g_checks += 5;
      }
      // the single edge + its self loop : the flow IS the edge 's cap ,
      // the side is the source alone , the per-edge mirror equality
      {
        std::vector<std::vector<uintlen_t>> se_rows(2);
        se_rows[0] = {1, 0}; // the live arc + the self loop on the source
        const auto sg = make_basic_forest<pi_version_v>(se_rows);
        const std::vector<uint32_t> scaps{
            uint32_t(1 + g_div.mod(rng(), 9, seed)),
            uint32_t(1 + g_div.mod(rng(), 9, seed))};
        auto scap_cb = [&](uintlen_t e) noexcept { return scaps[e]; };
        const std::vector<pair_t<uintlen_t, uintlen_t>> sarcs{{0, 1}, {0, 0}};
        const auto [sv, sf] = ek_value_flows(2, 0, 1, sarcs, scaps);
        if (sv != scaps[0])
          fail("single-edge-mirror", seed);
        const auto r1 = calculate_maximum_flow_events<pi_version_v>(
            0, 1, sg, scap_cb, [](uint32_t) noexcept {});
        if (r1.flow != sv || r1.edge_flow != sf ||
            r1.edge_flow[0] != scaps[0] || r1.edge_flow[1])
          fail("single-edge-flows", seed);
        if (!r1.cut_side[0] || r1.cut_side[1])
          fail("single-edge-side", seed);
        const auto r2 = calculate_st_min_cut_events<pi_version_v>(
            0, 1, sg, scap_cb, [](uint32_t) noexcept {});
        if (r2.weight != scaps[0] || r2.cut_edges != std::vector<uintlen_t>{0})
          fail("single-edge-cut", seed);
        g_checks += 4;
        // the min-cost pair : non-negative costs keep the SSP in
        // contract , the flow saturates , the cost is the product
        const std::vector<int64_t> scost{int64_t(g_div.mod(rng(), 7, seed)),
                                         int64_t(g_div.mod(rng(), 7, seed))};
        auto scost_cb = [&](uintlen_t e) noexcept { return scost[e]; };
        const auto r3 = calculate_min_cost_flow_events<pi_version_v>(
            0, 1, sg, scap_cb, scost_cb, uintlen_t(-1),
            [](uint32_t) noexcept {});
        if (r3.flow != scaps[0] || r3.edge_flow != sf ||
            r3.cost != int64_t(scaps[0]) * scost[0])
          fail("single-edge-min-cost", seed);
        if (calculate_min_cost_flow<pi_version_v>(0, 1, sg, scaps, scost)
                .cost != r3.cost)
          fail("single-edge-mcf-twin", seed);
        g_checks += 2;
      }
      // the disconnected source/sink : the flow dies at zero , the side
      // is the source 's own reach , the cut crosses nothing
      {
        const uintlen_t dn = uintlen_t(2 + g_div.mod(rng(), 3, seed));
        std::vector<std::vector<uintlen_t>> d_rows(dn);
        std::vector<pair_t<uintlen_t, uintlen_t>> d_arcs{};
        for (uintlen_t u = 0; u + 1 < dn;
             ++u) { // only 0..dn-2 wired , t isolated
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
          for (uintlen_t k = 0; k < out; ++k) {
            const uintlen_t v = uintlen_t(g_div.mod(rng(), dn - 1, seed));
            d_rows[u].push_back(v);
            d_arcs.push_back({u, v});
          }
        }
        const auto dg = make_basic_forest<pi_version_v>(d_rows);
        std::vector<uint32_t> dcaps(d_arcs.size());
        for (auto &x : dcaps)
          x = uint32_t(1 + g_div.mod(rng(), 6, seed));
        auto dcap_cb = [&](uintlen_t e) noexcept { return dcaps[e]; };
        const auto [dv, df] = ek_value_flows(dn, 0, dn - 1, d_arcs, dcaps);
        if (dv != 0) // the oracle agrees : no path exists
          fail("disconnect-mirror", seed);
        const auto dside = side_of(dn, 0, d_arcs, dcaps, df);
        const auto d1 = calculate_maximum_flow_events<pi_version_v>(
            0, dn - 1, dg, dcap_cb, [](uint32_t) noexcept {});
        if (d1.flow != 0 || d1.edge_flow != df)
          fail("disconnect-value", seed);
        if (!consv(dn, 0, dn - 1, d_arcs, dcaps, d1.edge_flow, 0))
          fail("disconnect-conservation", seed);
        g_checks += 3;
        for (uintlen_t v = 0; v < dn; ++v) {
          if (d1.cut_side[v] != dside[v])
            fail("disconnect-side", seed);
          g_checks++;
        }
        const auto d2 = calculate_st_min_cut_events<pi_version_v>(
            0, dn - 1, dg, dcap_cb, [](uint32_t) noexcept {});
        if (d2.weight != 0 || !d2.cut_edges.empty())
          fail("disconnect-cut", seed);
        g_checks++;
        // the min-cost faces : no augmenting path at once
        std::vector<int64_t> dcost(d_arcs.size());
        for (auto &x : dcost)
          x = int64_t(g_div.mod(rng(), 5, seed)); // non-negative : in contract
        auto dcost_cb = [&](uintlen_t e) noexcept { return dcost[e]; };
        const auto d3 = calculate_min_cost_flow_events<pi_version_v>(
            0, dn - 1, dg, dcap_cb, dcost_cb, uintlen_t(-1),
            [](uint32_t) noexcept {});
        if (d3.flow != 0 || d3.cost != 0)
          fail("disconnect-min-cost", seed);
        g_checks++;
      }
      // the parallel edges : every max flow saturates them all -- the
      // per-edge mirror equality + the crossing list ascending
      {
        const uintlen_t pk = uintlen_t(2 + g_div.mod(rng(), 4, seed));
        std::vector<std::vector<uintlen_t>> p_rows(2);
        std::vector<pair_t<uintlen_t, uintlen_t>> p_arcs{};
        std::vector<uint32_t> pcaps{};
        uint32_t psum = 0;
        for (uintlen_t k = 0; k < pk; ++k) {
          p_rows[0].push_back(1);
          p_arcs.push_back({0, 1});
          const uint32_t cp = uint32_t(1 + g_div.mod(rng(), 6, seed));
          pcaps.push_back(cp);
          psum += cp;
        }
        const auto pg = make_basic_forest<pi_version_v>(p_rows);
        auto pcap_cb = [&](uintlen_t e) noexcept { return pcaps[e]; };
        const auto [pv, pf] = ek_value_flows(2, 0, 1, p_arcs, pcaps);
        if (pv != psum || pf != pcaps)
          fail("parallel-mirror", seed);
        const auto p1 = calculate_maximum_flow_events<pi_version_v>(
            0, 1, pg, pcap_cb, [](uint32_t) noexcept {});
        if (p1.flow != psum || p1.edge_flow != pcaps)
          fail("parallel-value-flows", seed);
        if (!p1.cut_side[0] || p1.cut_side[1])
          fail("parallel-side", seed);
        g_checks += 3;
        const auto p2 = calculate_st_min_cut_events<pi_version_v>(
            0, 1, pg, pcap_cb, [](uint32_t) noexcept {});
        std::vector<uintlen_t> all_ids(pk);
        for (uintlen_t k = 0; k < pk; ++k)
          all_ids[k] = k;
        if (p2.weight != psum || p2.cut_edges != all_ids)
          fail("parallel-cut-edges", seed);
        if (calculate_maximum_flow<pi_version_v>(0, 1, pg, pcaps).flow != psum)
          fail("parallel-range-twin", seed);
        g_checks += 2;
      }
      // the chain : every edge an s-t bridge -- every max flow carries
      // exactly the bottleneck on each , the per-edge mirror equality ,
      // the self loops riding ( never carrying )
      {
        const uintlen_t cn = uintlen_t(2 + g_div.mod(rng(), 4, seed));
        std::vector<std::vector<uintlen_t>> c_rows(cn);
        std::vector<pair_t<uintlen_t, uintlen_t>> c_arcs{};
        std::vector<uint32_t> ccaps{};
        uint32_t bn = ~uint32_t(0);
        for (uintlen_t u = 0; u + 1 < cn; ++u) {
          const uint32_t cp = uint32_t(1 + g_div.mod(rng(), 6, seed));
          c_rows[u].push_back(u + 1);
          c_arcs.push_back({u, u + 1});
          ccaps.push_back(cp);
          if (cp < bn)
            bn = cp;
          if (g_div.mod(rng(), 3, seed) == 0) { // the self loop on the rung
            c_rows[u].push_back(u);
            c_arcs.push_back({u, u});
            ccaps.push_back(uint32_t(1 + g_div.mod(rng(), 6, seed)));
          }
        }
        const auto cg = make_basic_forest<pi_version_v>(c_rows);
        auto ccap_cb = [&](uintlen_t e) noexcept { return ccaps[e]; };
        const auto [cv, cf] = ek_value_flows(cn, 0, cn - 1, c_arcs, ccaps);
        if (cv != bn)
          fail("chain-mirror", seed);
        const auto c1 = calculate_maximum_flow_events<pi_version_v>(
            0, cn - 1, cg, ccap_cb, [](uint32_t) noexcept {});
        if (c1.flow != bn || c1.edge_flow != cf)
          fail("chain-value-flows", seed);
        if (!c1.cut_side[0] || c1.cut_side[cn - 1])
          fail("chain-side-ends", seed);
        for (uintlen_t e = 0; e < c_arcs.size(); ++e) {
          const bool is_self = c_arcs[e].first == c_arcs[e].second;
          if (c1.edge_flow[e] != (is_self ? 0 : bn))
            fail("chain-per-edge", seed);
          g_checks++;
        }
        g_checks += 4;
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
inline int run_test_graph_fuzz_flow_s119_flow_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s119_flow_family",
      [](fn::fuzz_state_t &st) { fn::s119_flow_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
