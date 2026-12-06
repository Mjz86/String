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
// ( graph/ssa_destruct.hpp -- resolve_parallel_copies ) and its split
// plan ( calculate_edge_splits , folded in beside destroy_ssa ) . the
// resolver 's emission order is the SCC walk 's own ( the condensation
// in topological order , one temp per cyclic component , the pairs
// sorted by source ) -- the oracle is SEMANTIC ( the parallel
// assignment replay , every dst written once , the temps internal and
// minimal ) plus the COUNT contract ( the temp saves are one per
// cycle : the stats match the greedy reference walk ) ; the split
// plan rides the definitional brute force .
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
    // force : every ( pred , slot ) pair judged on its own terms , the
    // fresh ids sequential in the plan 's own order .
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
      const auto plan = calculate_edge_splits<pi_version_v>(rows, has_phi);
      // the brute force : the definition , pair by pair .
      std::vector<edge_split_t> want{};
      for (uintlen_t p = 0; p < nb; p++) {
        const auto &row = rows[p];
        uintlen_t valid = 0, distinct = 0;
        uintlen_t first = fuzz_none_v;
        for (const auto &t : row)
          if (t != fuzz_none_v) {
            ++valid;
            if (first == fuzz_none_v) {
              first = t;
              distinct = 1;
            } else if (t != first)
              distinct = 2;
          }
        if (valid < 2 || distinct < 2)
          continue;
        for (uintlen_t j = 0; j < row.size(); j++) {
          const uintlen_t t = row[j];
          if (t == fuzz_none_v || t >= nb)
            continue;
          if (!has_phi[t])
            continue;
          want.push_back(
              edge_split_t{.pred = p, .slot = j, .target = t, .fresh = 0});
        }
      }
      if (plan.size() != want.size())
        fail("splits-size", seed);
      for (uintlen_t i = 0; i < plan.size() && i < want.size(); i++) {
        if (plan[i].pred != want[i].pred || plan[i].slot != want[i].slot ||
            plan[i].target != want[i].target || plan[i].fresh != nb + i)
          fail("splits-plan", seed);
      }
      g_checks += uintlen_t(want.size() + 2);
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s57_parallel_copies_FILE_
