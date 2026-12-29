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

// the s25 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_scc_s25_scc_order_contract_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_scc_s25_scc_order_contract_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s25_scc_order_contract(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s25]\n");
  {
    // 25. the scc ORDER contract + its consumers . the tarjan row emission
    //     sequence is a REVERSE topological order of the condensation and
    //     the partition is invariant under the entry order ; the reversed
    //     row sequence is a topological order ; in the unique destination
    //     copy graph every multi node row is one simple cycle walked in
    //     discovery order ; resolve_parallel_copies serializes the parallel
    //     semantics whatever the input pair order ; the topo scc kernel
    //     rows are topological ; calculate_too_much_t 's immediate
    //     dominators match the multi entry kernel over the condensation 's
    //     source components and its wave numbers strictly increase along
    //     the condensation ; the reachability checker answers can_reach
    //     exactly as the brute condensation reachability .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 1, 32, 5);
      const uintlen_t nc = g.n;
      auto canon = [&](const traversal_result_t<pi_version_v> &sccs) noexcept {
        std::vector<std::vector<uintlen_t>> rows{};
        for (auto &&row : sccs.range()) {
          if (std::ranges::empty(row))
            continue;
          std::vector<uintlen_t> members(std::ranges::begin(row),
                                         std::ranges::end(row));
          std::ranges::sort(members);
          rows.push_back(std::move(members));
        }
        std::ranges::sort(rows);
        return rows;
      };
      auto rows_of =
          [&](const traversal_result_t<pi_version_v> &sccs) noexcept {
            std::vector<std::vector<uintlen_t>> rows{};
            for (auto &&row : sccs.range())
              rows.emplace_back(std::ranges::begin(row), std::ranges::end(row));
            return rows;
          };
      auto index_of =
          [&](const std::vector<std::vector<uintlen_t>> &rows) noexcept {
            std::vector<uintlen_t> row_of(nc, uintlen_t(-1));
            for (uintlen_t k = 0; k < rows.size(); ++k)
              for (uintlen_t node : rows[k])
                row_of[node] = k;
            return row_of;
          };
      // three entry orders : the identity , the reversed , a permutation
      std::vector<uintlen_t> ident(nc), rev(nc), shuf(nc);
      for (uintlen_t i = 0; i < nc; ++i) {
        ident[i] = i;
        rev[i] = nc - 1 - i;
      }
      shuf = ident;
      for (uintlen_t i = nc; i-- > 1;) {
        const uintlen_t j = uintlen_t(g_div.mod(rng(), i + 1, seed));
        std::swap(shuf[i], shuf[j]);
      }
      auto order_of = [&](const std::vector<uintlen_t> &entry) noexcept {
        return calculate_strongly_connected_components_with_order<pi_version_v>(
            g.succs_f, entry);
      };
      // the partition is invariant under the entry order
      const auto part_ident = canon(order_of(ident));
      if (canon(order_of(rev)) != part_ident ||
          canon(order_of(shuf)) != part_ident)
        fail("scc-entry-order-partition", seed);
      g_checks++;
      // the emission order is reverse topological ( every edge crosses
      // backward ) and the reversed row sequence is a topological processing
      // order ( walking the rows backward every cross row edge points
      // forward , at a not yet walked row )
      const std::vector<uintlen_t> *entries[] = {&ident, &rev, &shuf};
      for (const auto *entry : entries) {
        const auto rows = rows_of(order_of(*entry));
        const auto row_of = index_of(rows);
        for (uintlen_t u = 0; u < nc; ++u)
          for (uintlen_t v : g.succs[u])
            if (row_of[v] > row_of[u])
              fail("scc-emission-not-reverse-topological", seed);
        std::vector<uint8_t> seen(nc, 0);
        bool topo = true;
        for (uintlen_t k = uintlen_t(rows.size()); k-- > 0;) {
          for (uintlen_t u : rows[k])
            for (uintlen_t v : g.succs[u]) {
              bool same_row = false;
              for (uintlen_t m : rows[k])
                same_row = same_row || m == v;
              if (!same_row && seen[v])
                topo = false;
            }
          for (uintlen_t u : rows[k])
            seen[u] = 1;
        }
        if (!topo)
          fail("scc-reversed-not-topological", seed);
        g_checks++;
      }
      // the unique destination copy graph : every multi node row is one
      // simple cycle walked in discovery order ( member[i] -> member[i+1] ,
      // the last -> the first ) , and every member has exactly one in scc
      // out edge — the shape resolve_parallel_copies 's cycle walk relies on
      {
        std::vector<std::vector<uintlen_t>> copy_succs(nc);
        std::vector<uintlen_t> src_of(nc, uintlen_t(-1));
        for (uintlen_t dst = 0; dst < nc; ++dst) {
          if (g_div.mod(rng(), 4, seed) == 0)
            continue; // never written
          const uintlen_t src = uintlen_t(g_div.mod(rng(), nc, seed));
          if (src != dst)
            src_of[dst] = src; // the identity pairs are dropped
        }
        for (uintlen_t dst = 0; dst < nc; ++dst)
          if (src_of[dst] != uintlen_t(-1))
            copy_succs[src_of[dst]].push_back(dst);
        const auto rows =
            rows_of(calculate_strongly_connected_components<pi_version_v>(
                make_basic_forest<pi_version_v>(copy_succs)));
        for (auto &&row : rows) {
          const uintlen_t k = uintlen_t(row.size());
          if (k < 2)
            continue;
          for (uintlen_t i = 0; i < k; ++i) {
            const uintlen_t next = row[(i + 1) % k];
            bool found = false;
            uintlen_t in_scc_out = 0;
            for (uintlen_t v : copy_succs[row[i]]) {
              found = found || v == next;
              bool in_scc = false;
              for (uintlen_t m : row)
                in_scc = in_scc || m == v;
              in_scc_out += in_scc;
            }
            if (!found || in_scc_out != 1)
              fail("scc-copy-row-not-a-cycle-walk", seed);
            g_checks++;
          }
        }
        // resolve_parallel_copies over the same program : the emitted
        // moves serialize the parallel semantics — every var read is still
        // fresh ( or a saved temp ) and the final state equals the parallel
        // reference — under the original and the shuffled input pair order
        {
          std::vector<std::pair<uintlen_t, uintlen_t>> pairs{};
          for (uintlen_t dst = 0; dst < nc; ++dst)
            if (src_of[dst] != uintlen_t(-1))
              pairs.emplace_back(src_of[dst], dst);
          std::vector<std::pair<uintlen_t, uintlen_t>> shuffled = pairs;
          for (uintlen_t i = uintlen_t(shuffled.size()); i-- > 1;) {
            const uintlen_t j = uintlen_t(g_div.mod(rng(), i + 1, seed));
            std::swap(shuffled[i], shuffled[j]);
          }
          for (uintlen_t variant = 0; variant < 2 && !pairs.empty();
               ++variant) {
            const auto &prog = variant ? shuffled : pairs;
            std::vector<uint64_t> orig(nc), mem(nc);
            std::vector<uint8_t> fresh(nc, 1);
            std::vector<uint64_t> temp_mem{};
            std::vector<uintlen_t> elision_slots{};
            for (uintlen_t v = 0; v < nc; ++v) {
              orig[v] = rng();
              mem[v] = orig[v];
            }
            resolve_parallel_copies<pi_version_v>(
                uintlen_t(prog.size()),
                [&](uintlen_t i) noexcept { return prog[i].second; },
                [&](uintlen_t i) noexcept { return prog[i].first; },
                [&](auto &&) noexcept {
                  temp_mem.push_back(0);
                  return uintlen_t(nc + temp_mem.size() - 1);
                },
                [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
                  const uintlen_t dst = arc.to;
                  const uintlen_t src = arc.from;
                  // the elision slot is INTENTIONALLY written-then-read
                  // ( the escape pair as the save , the restores read )
                  bool is_elision_slot = false;
                  for (uintlen_t el : elision_slots)
                    is_elision_slot = is_elision_slot || el == src;
                  if (src < nc && !fresh[src] && !is_elision_slot)
                    fail("par-copy-read-stale", seed);
                  g_checks++;
                  const uint64_t value =
                      src < nc ? mem[src] : temp_mem[src - nc];
                  if (dst < nc) {
                    mem[dst] = value;
                    fresh[dst] = 0;
                  } else {
                    temp_mem[dst - nc] = value;
                  }
                },
                [&](auto &&cycle_locations) noexcept {
                  // the -1 tell : derive the elision slot ( the escape
                  // pair 's dst -- reads the head , writes outside ) .
                  // NOTE the prog pair orientation here : ( src , dst )
                  // -- the escape READS the head ( pr.first ) and
                  // writes outside ( pr.second ) .
                  std::vector<uintlen_t> members{};
                  for (uintlen_t v : cycle_locations)
                    members.push_back(v);
                  for (const auto &pr : prog) {
                    bool reads_head = pr.first == members[size_t(0)];
                    bool dst_member = false;
                    for (uintlen_t m : members)
                      dst_member = dst_member || pr.second == m;
                    if (reads_head && !dst_member)
                      elision_slots.push_back(pr.second);
                  }
                });
            for (uintlen_t dst = 0; dst < nc; ++dst) {
              const uintlen_t src = src_of[dst];
              const uint64_t want =
                  (src == uintlen_t(-1) || src == dst) ? orig[dst] : orig[src];
              if (mem[dst] != want)
                fail("par-copy-final-state", seed);
              g_checks++;
            }
          }
        }
      }
      // the topo scc kernel : topological rows , the same partition
      {
        const auto sccs =
            calculate_strongly_connected_components<pi_version_v>(g.succs_f);
        const auto topo_rows = rows_of(
            calculate_graph_topo_scc_order<pi_version_v>(sccs, g.succs_f));
        const auto topo_of = index_of(topo_rows);
        bool is_topo = true;
        for (uintlen_t u = 0; u < nc; ++u)
          for (uintlen_t v : g.succs[u])
            if (topo_of[v] < topo_of[u])
              is_topo = false;
        if (!is_topo)
          fail("topo-scc-order-not-topological", seed);
        g_checks++;
        if (canon(calculate_strongly_connected_components<pi_version_v>(
                g.succs_f)) != canon(sccs))
          fail("topo-scc-partition", seed);
        g_checks++;
      }
      // calculate_too_much_t : the wave numbers strictly increase along
      // every condensation path , and the immediate dominators match the
      // multi entry kernel over the condensation 's source components
      {
        auto too_much = calculate_too_much_t<pi_version_v>::make(g.succs);
        const auto rows = rows_of(
            calculate_strongly_connected_components<pi_version_v>(g.succs_f));
        const auto row_of = index_of(rows);
        const auto &waves = too_much.sequenced_components.first;
        for (uintlen_t s = 0; s < nc; ++s) {
          std::vector<uint8_t> done(nc, 0);
          std::vector<uintlen_t> stack(g.succs[s].begin(), g.succs[s].end());
          while (!stack.empty()) {
            const uintlen_t v = stack.back();
            stack.pop_back();
            if (done[v])
              continue;
            done[v] = 1;
            if (row_of[v] != row_of[s]) {
              const intlen_t wu = waves[s];
              const intlen_t wv = waves[v];
              if ((wu < 0 ? -wu : wu) >= (wv < 0 ? -wv : wv))
                fail("wave-not-monotone", seed);
              g_checks++;
            }
            for (uintlen_t t : g.succs[v])
              if (!done[t])
                stack.push_back(t);
          }
        }
        std::vector<uintlen_t> structural_roots{};
        for (auto &&row : rows)
          if (!row.empty() && (waves[row[0]] == 1 || waves[row[0]] == -1))
            for (uintlen_t node : row)
              structural_roots.push_back(node);
        auto ref_idoms = calculate_dominators_from_entries<pi_version_v>(
            structural_roots, g.succs_f);
        if (ref_idoms.size() != nc)
          fail("too-much-idom-size", seed);
        for (uintlen_t v = 0; v < nc; ++v) {
          if (too_much.immediate_dominators[v] != ref_idoms[v])
            fail("too-much-idoms", seed);
          g_checks++;
        }
      }
      // the reachability checker : can_reach exactly as the brute
      // condensation reachability ( its two hll sweeps — forward over the
      // emission , backward over the reversed emission — are the order
      // consumers under test )
      {
        fuzz_graph_t small = make_fuzz_graph(rng, seed, 1, 12, 4);
        std::vector<std::vector<uint8_t>> reach(
            small.n, std::vector<uint8_t>(small.n, 0));
        for (uintlen_t s = 0; s < small.n; ++s) {
          reach[s][s] = 1;
          std::vector<uintlen_t> stack{s};
          while (!stack.empty()) {
            const uintlen_t u = stack.back();
            stack.pop_back();
            for (uintlen_t v : small.succs[u])
              if (!reach[s][v]) {
                reach[s][v] = 1;
                stack.push_back(v);
              }
          }
        }
        reachability_checker_t<pi_version_v> checker(small.succs);
        for (uintlen_t u = 0; u < small.n; ++u)
          for (uintlen_t v = 0; v < small.n; ++v)
            if (checker.can_reach(u, v) != bool(reach[u][v]))
              fail("reach-can-reach", seed);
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
inline int run_test_graph_fuzz_scc_s25_scc_order_contract(int argc,
                                                          char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s25_scc_order_contract",
      [](fn::fuzz_state_t &st) { fn::s25_scc_order_contract(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
