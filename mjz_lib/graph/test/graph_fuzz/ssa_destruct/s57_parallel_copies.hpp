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

// the s57 round : the SSA destruction family 's own resolver face
// ( graph/ssa_destruct.hpp -- resolve_parallel_copies ) , its split
// plan ( calculate_edge_splits , folded in beside destroy_ssa ) and
// the plan 's APPLY face ( calculate_edge_split_graph -- the split
// graph rebuilt row by row and walked ) . the
// resolver 's emission order is the SCC walk 's own ( the condensation
// in topological order , one temp per cyclic component , the pairs
// sorted by source ) -- the oracle is SEMANTIC ( the parallel
// assignment replay , every dst written once , the temps internal and
// minimal ) plus the COUNT contract ( the temp saves are one per
// cycle : the stats match the greedy reference walk ) ; the split
// plan and the split graph ride the definitional brute force .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s57_parallel_copies_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s57_parallel_copies_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ranges>
#include <tuple>
#include <utility>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static constexpr uintlen_t fuzz_none_v = uintlen_t(-1);

static void s57_parallel_copies(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s57]\n");
  {
    // 57a. the sequentialization vs the greedy oracle : the ops stream
    // , the stats and the temp mint points match the reference walk
    // exactly ; the replay proves the parallel semantics .
    for (uintlen_t round = 0; round < 40; round++) {
      const uintlen_t universe = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      // the dsts are UNIQUE ( the kernel 's contract : a parallel set
      // assigns every destination once ) -- draw without replacement ,
      // the count caps at the universe . the SOURCES draw freely (
      // many copies may read one location ) .
      std::vector<uintlen_t> used(universe, 0);
      uintlen_t count = uintlen_t(g_div.mod(rng(), 14, seed));
      count = std::min<uintlen_t>(count, universe);
      std::vector<pair_t<uintlen_t, uintlen_t>> pcs{};
      for (uintlen_t i = 0; i < count; i++) {
        uintlen_t d = uintlen_t(g_div.mod(rng(), universe, seed));
        while (used[d])
          d = uintlen_t((d + 1) % universe);
        used[d] = 1;
        // a fifth of the sources ride the none ( the undef face ) ; the
        // rest draw the plain universe ( self copies included -- the
        // drop path ) .
        const uintlen_t s = g_div.mod(rng(), 100, seed) < 20
                                ? fuzz_none_v
                                : uintlen_t(g_div.mod(rng(), universe, seed));
        pcs.push_back(pair_t<uintlen_t, uintlen_t>{d, s});
      }
      // the reference : the greedy walk , verbatim , as a COUNTER (
      // the emission order is the SCC walk 's own now -- the greedy
      // only owes the tallies : one temp per cycle , one zero per
      // undef , the self copies drop ) .
      struct ref_counts_t {
        uintlen_t temps{}, zeros{}, self_copies{};
      };
      const auto greedy = [&](ref_counts_t &gst) noexcept {
        std::vector<pair_t<uintlen_t, uintlen_t>> work = pcs;
        for (uintlen_t i = 0; i < work.size();) {
          if (work[i].first == work[i].second &&
              work[i].second != fuzz_none_v) {
            work.erase(work.begin() + std::ptrdiff_t(i));
            ++gst.self_copies;
          } else {
            ++i;
          }
        }
        while (!work.empty()) {
          bool progress = false;
          for (uintlen_t i = 0; i < work.size(); ++i) {
            const uintlen_t d = work[i].first;
            bool d_needed = false;
            for (const auto &pr : work)
              if (pr.second == d) {
                d_needed = true;
                break;
              }
            if (d_needed)
              continue;
            if (work[i].second == fuzz_none_v)
              ++gst.zeros;
            work.erase(work.begin() + std::ptrdiff_t(i));
            progress = true;
            break;
          }
          if (!progress && !work.empty()) {
            work[0].second = 10000 + gst.temps++; // the break 's temp
          }
        }
      };
      ref_counts_t want_st{};
      greedy(want_st);
      uintlen_t got_temps = 0;
      uintlen_t got_zeros = 0, got_self = 0;
      std::vector<pair_t<uintlen_t, uintlen_t>> got_moves{};
      resolve_parallel_copies<pi_version_v>(
          uintlen_t(pcs.size()),
          [&](uintlen_t i) noexcept { return pcs[i].first; },
          [&](uintlen_t i) noexcept { return pcs[i].second; },
          [&](auto &&cycle_locations) noexcept {
            // the source info face : every location of the broken cycle
            // is a real source of the set ( the cycle members all hold
            // out-edges at the assignment graph ) .
            for (uintlen_t v : cycle_locations) {
              bool is_src = false;
              for (const auto &pc : pcs)
                is_src = is_src || (pc.second == v && pc.second != pc.first);
              if (!is_src)
                fail("pcopy-cycle-info", seed);
            }
            return 10000 + got_temps++;
          },
          [&](uintlen_t dst, uintlen_t src, uintlen_t, uintlen_t) noexcept {
            got_moves.push_back(pair_t<uintlen_t, uintlen_t>{dst, src});
            if (src == fuzz_none_v)
              ++got_zeros;
          });
      for (const auto &pc : pcs)
        got_self +=
            uintlen_t(pc.first == pc.second && pc.second != fuzz_none_v);
      // THE COUNT CONTRACT : one temp per cycle , one zero per undef ,
      // the self copies drop -- the greedy reference walk agrees .
      if (got_temps != want_st.temps || got_zeros != want_st.zeros ||
          got_self != want_st.self_copies)
        fail("pcopy-counts", seed);
      // the op count : every kept pair emits once , plus one save per
      // broken cycle .
      if (got_moves.size() != pcs.size() - got_self + got_temps)
        fail("pcopy-size", seed);

      // the semantic replay : every location the stream can touch is
      // collected up front , every location starts at its own identity
      // value , the moves apply in order , and every dst must end
      // holding its parallel source 's PRE-SEQUENCE value ( the temps
      // are internal -- they exist only inside the sequence ) .
      {
        std::vector<uintlen_t> locations{};
        for (const auto &pc : pcs) {
          locations.push_back(pc.first);
          if (pc.second != fuzz_none_v)
            locations.push_back(pc.second);
        }
        for (const auto &mv : got_moves) {
          locations.push_back(mv.first);
          if (mv.second != fuzz_none_v)
            locations.push_back(mv.second);
        }
        std::ranges::sort(locations);
        locations.erase(std::unique(locations.begin(), locations.end()),
                        locations.end());
        const auto dense = [&locations](uintlen_t id) noexcept {
          return uintlen_t(std::ranges::lower_bound(locations, id) -
                           locations.begin());
        };
        std::vector<uintlen_t> initial(locations.size(), 0);
        for (uintlen_t i = 0; i < locations.size(); i++)
          initial[i] = 1 + i; // the identity start values
        std::vector<uintlen_t> vals = initial;
        std::vector<uintlen_t> writes(locations.size(), 0);
        for (const auto &mv : got_moves) {
          vals[dense(mv.first)] =
              mv.second == fuzz_none_v ? uintlen_t(0) : vals[dense(mv.second)];
          ++writes[dense(mv.first)];
        }
        for (const auto &pc : pcs)
          if (vals[dense(pc.first)] != (pc.second == fuzz_none_v
                                            ? uintlen_t(0)
                                            : initial[dense(pc.second)]))
            fail("pcopy-semantics", seed);
        // every real dst written exactly once , every temp exactly once .
        for (const auto &pc : pcs)
          if (!(pc.first == pc.second && pc.second != fuzz_none_v) &&
              writes[dense(pc.first)] != 1)
            fail("pcopy-single-write", seed);
        for (uintlen_t t = 0; t < got_temps; t++)
          if (writes[dense(10000 + t)] != 1)
            fail("pcopy-temp-write", seed);
        g_checks += uintlen_t(pcs.size() + got_temps + 4);
      }
      g_checks += uintlen_t(pcs.size() + 8);
    }

    // 57b. the critical edge split plan vs the definitional brute
    // force : the two callback faces over the forest -- every SPLIT
    // edge reports through edge_split_node_mapping ( from , to ,
    // edge_i , fresh ) , every other edge through edge_node_mapping
    // ( from , to , edge_i ) , the return the next fresh node id .
    // the fan-out gate itself ( has_many_valid_indexies ) rides the
    // same rounds against its own definitional count ( two or more
    // DISTINCT valid targets ) .
    for (uintlen_t round = 0; round < 40; round++) {
      const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      std::vector<std::vector<uintlen_t>> rows(nb);
      std::vector<uint8_t> has_phi(nb, 0);
      for (uintlen_t p = 0; p < nb; p++) {
        const uintlen_t fan =
            uintlen_t(g_div.mod(rng(), 4, seed)); // 0 .. 3 slots
        for (uintlen_t j = 0; j < fan; j++)
          rows[p].push_back(g_div.mod(rng(), 100, seed) < 15
                                ? fuzz_none_v
                                : uintlen_t(g_div.mod(rng(), nb + 2, seed)));
        has_phi[p] = uint8_t(g_div.mod(rng(), 100, seed) < 40);
      }
      const auto forest = make_basic_forest<pi_version_v>(rows);
      struct split_rec_t {
        uintlen_t from{}, to{}, edge_i{}, fresh{};
      };
      struct plain_rec_t {
        uintlen_t from{}, to{}, edge_i{};
      };
      std::vector<split_rec_t> got{};
      std::vector<plain_rec_t> got_plain{};
      const uintlen_t next = calculate_edge_splits<pi_version_v>(
          forest, has_phi,
          [&](uintlen_t from, uintlen_t to, uintlen_t edge_i,
              uintlen_t fresh) noexcept {
            got.push_back(split_rec_t{from, to, edge_i, fresh});
          },
          [&](uintlen_t from, uintlen_t to, uintlen_t edge_i) noexcept {
            got_plain.push_back(plain_rec_t{from, to, edge_i});
          });
      // the brute force : the definition , edge by edge ( the edge
      // ids are the forest 's own -- the row start plus the slot ) ;
      // every edge lands on exactly one of the two faces .
      std::vector<split_rec_t> want{};
      std::vector<plain_rec_t> want_plain{};
      uintlen_t edge_base = 0;
      for (uintlen_t p = 0; p < nb; p++) {
        const auto &row = rows[p];
        // the fan-out gate , definitional : count the DISTINCT valid
        // targets of the row ( the none never rides a target slot ) .
        std::vector<uintlen_t> seen{};
        for (const auto &t : row)
          if (t != fuzz_none_v && !std::ranges::count(seen, t))
            seen.push_back(t);
        // the kernel 's own gate face , on the forest 's row itself .
        if (has_many_valid_indexies<pi_version_v>(forest.range()[p]) !=
            (seen.size() >= 2))
          fail("many-valid-indexies", seed);
        const bool needs_split = seen.size() >= 2;
        for (uintlen_t j = 0; j < row.size(); j++) {
          const uintlen_t t = row[j];
          if (needs_split && t != fuzz_none_v && t < nb && has_phi[t])
            want.push_back(split_rec_t{p, t, edge_base + j, 0});
          else
            want_plain.push_back(plain_rec_t{p, t, edge_base + j});
        }
        edge_base += uintlen_t(row.size());
      }
      if (got.size() != want.size() || got_plain.size() != want_plain.size() ||
          next != nb + uintlen_t(want.size()) ||
          got.size() + got_plain.size() != edge_base)
        fail("splits-size", seed);
      for (uintlen_t i = 0; i < got.size() && i < want.size(); i++) {
        if (got[i].from != want[i].from || got[i].to != want[i].to ||
            got[i].edge_i != want[i].edge_i || got[i].fresh != nb + i)
          fail("splits-plan", seed);
      }
      for (uintlen_t i = 0; i < got_plain.size() && i < want_plain.size();
           i++) {
        if (got_plain[i].from != want_plain[i].from ||
            got_plain[i].to != want_plain[i].to ||
            got_plain[i].edge_i != want_plain[i].edge_i)
          fail("splits-plain", seed);
      }
      g_checks += uintlen_t(want.size() + want_plain.size() + 5);
    }

    // 57c. the split graph ( calculate_edge_split_graph ) : the same
    // random shapes , the plan APPLIED -- the definitional rebuild (
    // the split edges retargeted to their fresh blocks , the fresh
    // blocks single-edge rows appended in the plan 's own order ,
    // everything else verbatim , the none and the out-of-range
    // targets included ) against the kernel 's forest row by row ,
    // then the semantic walk : every original edge with a valid
    // target still reaches it ( the plain edges in one hop , the
    // split ones in two through a dedicated fresh block ) , and the
    // fresh blocks feed phi-bearing joins only .
    for (uintlen_t round = 0; round < 40; round++) {
      const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      std::vector<std::vector<uintlen_t>> rows(nb);
      std::vector<uint8_t> has_phi(nb, 0);
      for (uintlen_t p = 0; p < nb; p++) {
        const uintlen_t fan =
            uintlen_t(g_div.mod(rng(), 4, seed)); // 0 .. 3 slots
        for (uintlen_t j = 0; j < fan; j++)
          rows[p].push_back(g_div.mod(rng(), 100, seed) < 15
                                ? fuzz_none_v
                                : uintlen_t(g_div.mod(rng(), nb + 2, seed)));
        has_phi[p] = uint8_t(g_div.mod(rng(), 100, seed) < 40);
      }
      const auto forest = make_basic_forest<pi_version_v>(rows);
      const uintlen_t E = forest.edge_count();
      struct split_rec_t {
        uintlen_t from{}, to{}, edge_i{}, fresh{}, new_edge{};
      };
      std::vector<split_rec_t> got{};
      uintlen_t plain_count = 0;
      const auto new_g = calculate_edge_split_graph<pi_version_v>(
          forest, has_phi,
          [&](uintlen_t from, uintlen_t to, uintlen_t edge_i, uintlen_t fresh,
              uintlen_t new_edge) noexcept {
            got.push_back(split_rec_t{from, to, edge_i, fresh, new_edge});
          },
          [&](uintlen_t, uintlen_t, uintlen_t) noexcept { ++plain_count; });
      // the definitional splits ( the 57b walk ) : p ascending , slot
      // ascending , the fan-out gate , the phi gate .
      std::vector<split_rec_t> want{};
      {
        uintlen_t edge_base = 0;
        for (uintlen_t p = 0; p < nb; p++) {
          const auto &row = rows[p];
          std::vector<uintlen_t> seen{};
          for (const auto &t : row)
            if (t != fuzz_none_v && !std::ranges::count(seen, t))
              seen.push_back(t);
          const bool needs_split = seen.size() >= 2;
          for (uintlen_t j = 0; j < row.size(); j++) {
            const uintlen_t t = row[j];
            if (needs_split && t != fuzz_none_v && t < nb && has_phi[t])
              want.push_back(split_rec_t{p, t, edge_base + j,
                                         nb + uintlen_t(want.size()),
                                         E + uintlen_t(want.size())});
          }
          edge_base += uintlen_t(row.size());
        }
      }
      // THE COUNTS : every edge on exactly one face , the fresh ids
      // and the new edge ids sequential in the plan 's order .
      if (got.size() != want.size() || plain_count != E - want.size())
        fail("split-graph-counts", seed);
      for (uintlen_t k = 0; k < got.size() && k < want.size(); k++)
        if (got[k].from != want[k].from || got[k].to != want[k].to ||
            got[k].edge_i != want[k].edge_i || got[k].fresh != want[k].fresh ||
            got[k].new_edge != want[k].new_edge)
          fail("split-graph-recs", seed);
      if (new_g.node_count() != nb + want.size() ||
          new_g.edge_count() != E + want.size())
        fail("split-graph-shape", seed);
      // THE ROWS : the definitional rebuild , row by row -- the split
      // slots retargeted to their fresh ids , the fresh rows appended
      // as single-edge tails .
      std::vector<std::vector<uintlen_t>> want_rows = rows;
      {
        uintlen_t ord = 0;
        for (uintlen_t p = 0; p < nb; p++) {
          std::vector<uintlen_t> seen{};
          for (const auto &t : rows[p])
            if (t != fuzz_none_v && !std::ranges::count(seen, t))
              seen.push_back(t);
          const bool needs_split = seen.size() >= 2;
          for (uintlen_t j = 0; j < rows[p].size(); j++) {
            const uintlen_t t = rows[p][j];
            if (needs_split && t != fuzz_none_v && t < nb && has_phi[t])
              want_rows[p][j] = nb + ord++;
          }
        }
        for (const auto &w : want)
          want_rows.push_back(std::vector<uintlen_t>{w.to});
      }
      const auto new_rows = new_g.range();
      for (uintlen_t u = 0; u < want_rows.size(); u++) {
        if (std::ranges::distance(new_rows[u]) != intlen_t(want_rows[u].size()))
          fail("split-graph-row-size", seed);
        uintlen_t j = 0;
        for (uintlen_t t : new_rows[u]) {
          if (j >= want_rows[u].size() || t != want_rows[u][j])
            fail("split-graph-row", seed);
          j++;
        }
      }
      // THE SEMANTIC WALK : every original edge with a valid target
      // still reaches it -- the plain edges in one hop , the split
      // ones in two through the fresh block ( its only succ , and the
      // in-degrees match the definitional rebuild : the stale
      // out-of-range edges may land on fresh ids , both sides count
      // them the same ) .
      std::vector<uintlen_t> in_deg(new_g.node_count(), 0);
      std::vector<uintlen_t> want_in_deg(new_g.node_count(), 0);
      for (uintlen_t u = 0; u < new_g.node_count(); u++)
        for (uintlen_t t : new_rows[u])
          if (t < in_deg.size())
            in_deg[t]++;
      for (uintlen_t u = 0; u < want_rows.size(); u++)
        for (uintlen_t t : want_rows[u])
          if (t < want_in_deg.size())
            want_in_deg[t]++;
      if (in_deg != want_in_deg)
        fail("split-graph-in-deg", seed);
      for (uintlen_t p = 0; p < nb; p++)
        for (uintlen_t j = 0; j < rows[p].size(); j++) {
          const uintlen_t t = rows[p][j];
          if (t == fuzz_none_v || t >= nb)
            continue; // the none and the out-of-range ride verbatim
          const uintlen_t via = want_rows[p][j];
          if (via == t) {
            if (!std::ranges::count(new_rows[p], t))
              fail("split-graph-direct", seed);
          } else {
            if (!std::ranges::count(new_rows[p], via))
              fail("split-graph-hop", seed);
            if (std::ranges::distance(new_rows[via]) != 1 ||
                !std::ranges::count(new_rows[via], t))
              fail("split-graph-fresh-row", seed);
            if (!has_phi[t] || in_deg[via] == 0)
              fail("split-graph-fresh-shape", seed);
          }
        }
      g_checks += uintlen_t(E + want.size() + 8);
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s57_parallel_copies_FILE_
