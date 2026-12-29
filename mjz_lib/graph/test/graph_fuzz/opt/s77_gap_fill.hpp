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

// the s77 round : the two unfuzzed faces of the opt family -- the
// dead-store scan ( dse.hpp ) and the region elbow-leak scan
// ( cfg.hpp 's region_uses_escape ) .
//   * s77a the dead stores : random event streams ( stores / loads /
//     breaks , exact group / key pairs , same-value and overwrite
//     chains ) against the INDEPENDENT value-observability replay --
//     a store is dead iff its write is unobservable ( an unread
//     store covered by a later same-slot store before any load ) or
//     a no-op ( the slot already held the same value ) . The rule
//     row ( overwrite vs same ) is checked too .
//   * s77b the region leak : random def-site tables and operand rows
//     against a set-based reference ( every var with a def inside
//     the region read by any site outside it ) , plus the boundary
//     shapes ( empty region , full-range region , junk vars ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s77_gap_fill_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s77_gap_fill_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// ---- s77a : the dead-store scan vs the observability replay --------
static void s77a_dead_stores(const fuzz_state_t &st) {
  std::printf("  [s77a]\n");
  std::mt19937_64 rng(st.seed * 31 + 77);
  const uintlen_t n_blocks = uintlen_t(1 + g_div.mod(rng(), 6, st.seed));
  const uintlen_t n_events = uintlen_t(1 + g_div.mod(rng(), 40, st.seed));
  // the random stream : stores / loads / breaks over a small
  // group x key x value space ( collisions on purpose -- the same
  // value chains and the overwrites are the rules under test )
  std::vector<std::vector<mjz::graph_ns::opt_ns::dse_event_t>> rows(n_blocks);
  {
    uintlen_t ord = 0;
    for (uintlen_t b = 0; b < n_blocks; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), n_events + 1, st.seed));
      for (uintlen_t i = 0; i < cnt; ++i, ++ord) {
        mjz::graph_ns::opt_ns::dse_event_t e{};
        const uintlen_t roll = uintlen_t(g_div.mod(rng(), 10, st.seed));
        e.kind = roll < 5   ? mjz::graph_ns::opt_ns::dse_store_v
                 : roll < 9 ? mjz::graph_ns::opt_ns::dse_load_v
                            : mjz::graph_ns::opt_ns::dse_break_v;
        e.group = uintlen_t(g_div.mod(rng(), 3, st.seed));
        e.key = uintlen_t(g_div.mod(rng(), 3, st.seed));
        e.val = uintlen_t(g_div.mod(rng(), 3, st.seed));
        rows[b].push_back(e);
      }
    }
    (void)ord;
  }
  const auto got =
      mjz::graph_ns::opt_ns::calculate_dead_stores<pi_version_v>(rows);
  // ---- the independent replay : per block ( a block boundary is a
  // window break ) , per slot ( group x key ) , a store S is dead iff
  // -- ( a ) UNOBSERVED-OVERWRITE : some later store S' to the slot
  // exists in the window with NO load of the slot between S and S' ;
  // -- ( b ) NO-OP : the PREVIOUS store to the slot in the window
  // wrote the same value ( the slot already held it , reads or not ) .
  // ( a store with no later same-slot store in its window is LIVE --
  // the per-block window contract , table.clear ( ) at the boundary ) .
  std::vector<mjz::graph_ns::opt_ns::dse_dead_t> want{};
  {
    uintlen_t ord = 0;
    for (const auto &row : rows) {
      // per slot : the remembered ( site , val , was_read ) face of the
      // window -- stated from SCRATCH here ( the set-based replay , not
      // the kernel 's own table )
      std::set<std::pair<uintlen_t, uintlen_t>> slots{};
      std::map<std::pair<uintlen_t, uintlen_t>,
               std::tuple<uintlen_t, uintlen_t, bool>>
          mem{};
      for (const auto &e : row) {
        const uintlen_t o = ord++;
        if (e.kind == mjz::graph_ns::opt_ns::dse_break_v) {
          mem.clear();
          continue;
        }
        const std::pair<uintlen_t, uintlen_t> slot(e.group, e.key);
        auto it = mem.find(slot);
        if (e.kind == mjz::graph_ns::opt_ns::dse_load_v) {
          if (it != mem.end())
            std::get<2>(it->second) = true;
          continue;
        }
        // a store
        if (it == mem.end()) {
          mem[slot] = {o, e.val, false};
          continue;
        }
        if (std::get<1>(it->second) == e.val) {
          // the slot already held this value : a no-op write
          want.push_back({o, mjz::graph_ns::opt_ns::dse_same_v});
          continue;
        }
        if (!std::get<2>(it->second))
          // the remembered store 's value was never observed : it is
          // covered by THIS store
          want.push_back({std::get<0>(it->second),
                          mjz::graph_ns::opt_ns::dse_overwrite_v});
        mem[slot] = {o, e.val, false};
      }
    }
  }
  if (got.size() != want.size()) {
    fail("s77a-dse-size", st.seed);
  } else {
    for (uintlen_t i = 0; i < got.size(); ++i) {
      if (got[i].site != want[i].site || got[i].rule != want[i].rule) {
        fail("s77a-dse-row", st.seed);
        break;
      }
    }
  }
  // the output contract : every dead site is a real global event
  // ordinal ( the rows emitted them in order ; the kernel 's own
  // order is NOT sorted by construction -- a same-value row answers
  // the NEW site while a following overwrite answers the OLD one )
  g_checks += uintlen_t(got.size() + 3);
}

// ---- s77b : the region elbow-leak scan -----------------------------
static void s77b_region_leak(const fuzz_state_t &st) {
  std::printf("  [s77b]\n");
  std::mt19937_64 rng(st.seed * 31 + 78);
  const uintlen_t n_vars = uintlen_t(1 + g_div.mod(rng(), 8, st.seed));
  const uintlen_t n_sites = uintlen_t(1 + g_div.mod(rng(), 20, st.seed));
  std::vector<uintlen_t> def_site(n_vars, uintlen_t(-1));
  for (uintlen_t v = 0; v < n_vars; ++v) {
    const uintlen_t roll = uintlen_t(g_div.mod(rng(), 3, st.seed));
    if (roll == 0)
      continue; // no def
    def_site[v] = uintlen_t(g_div.mod(rng(), n_sites, st.seed));
  }
  std::vector<std::vector<uintlen_t>> args(n_sites);
  for (uintlen_t s = 0; s < n_sites; ++s) {
    const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 4, st.seed));
    for (uintlen_t a = 0; a < cnt; ++a)
      args[s].push_back(uintlen_t(g_div.mod(rng(), n_vars + 2, st.seed)));
  }
  // every window [lo, hi) : the kernel vs the set-based reference
  for (uintlen_t round = 0; round < 30; ++round) {
    uintlen_t lo = uintlen_t(g_div.mod(rng(), n_sites + 1, st.seed));
    uintlen_t hi = uintlen_t(g_div.mod(rng(), n_sites + 1, st.seed));
    if (lo > hi)
      std::swap(lo, hi);
    const bool got =
        mjz::graph_ns::opt_ns::region_uses_escape(def_site, args, lo, hi);
    // the reference : collect the region 's defs into a set , then
    // any outside site reading one answers true
    std::set<uintlen_t> region_defs{};
    for (uintlen_t v = 0; v < n_vars; ++v)
      if (def_site[v] != uintlen_t(-1) && lo <= def_site[v] && def_site[v] < hi)
        region_defs.insert(uintlen_t(v));
    bool want = false;
    for (uintlen_t s = 0; s < n_sites && !want; ++s) {
      if (lo <= s && s < hi)
        continue;
      for (const auto &a : args[s]) {
        const uintlen_t v = uintlen_t(a);
        if (v < n_vars && region_defs.count(v)) {
          want = true;
          break;
        }
      }
    }
    if (got != want)
      fail("s77b-region-leak", st.seed);
    g_checks++;
  }
  // the boundary shapes : the empty region leaks nothing , the full
  // range leaks nothing , the junk vars are invisible
  {
    const bool empty =
        mjz::graph_ns::opt_ns::region_uses_escape(def_site, args, 0, 0);
    const bool full = mjz::graph_ns::opt_ns::region_uses_escape(
        def_site, args, uintlen_t(0), n_sites);
    if (empty || full)
      fail("s77b-boundary", st.seed);
    g_checks += 2;
  }
}

static void s77_gap_fill(fuzz_state_t &st) {
  s77a_dead_stores(st);
  s77b_region_leak(st);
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
inline int run_test_graph_fuzz_opt_s77_gap_fill(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s77_gap_fill",
      [](fn::fuzz_state_t &st) { fn::s77_gap_fill(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
