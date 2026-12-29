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

// the s21 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_pressure_s21_live_range_splits_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_pressure_s21_live_range_splits_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s21_live_range_splits(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s21]\n");
  {
    // 21. the live range splitting : replay the emitted cuts and check the
    // final profile fits , the uses stay covered .
    {
      const uintlen_t point_count = uintlen_t(4 + g_div.mod(rng(), 16, seed));
      // the zero range count case rides the same section now : a small
      // slice of the instances ( the kernel 's trivial answer path ) .
      const uintlen_t range_count = uintlen_t(
          g_div.mod(rng(), 100, seed) < 5 ? 0 : 2 + g_div.mod(rng(), 5, seed));
      const uintlen_t reg_count = uintlen_t(1 + g_div.mod(rng(), 3, seed));
      std::vector<uintlen_t> begins(range_count), ends(range_count);
      std::vector<std::vector<uintlen_t>> uses(range_count);
      for (uintlen_t r = 0; r < range_count; ++r) {
        begins[r] = uintlen_t(g_div.mod(rng(), point_count, seed));
        // the degenerate domain the kernel contract carries ( the 42 000
        // instance differential drove it ) : the window may invert (
        // end < begin ) , sit empty ( end == begin ) or overshoot
        // point_count ( the kernel clips ) — the plain window is the rest .
        ends[r] = uintlen_t(
            g_div.mod(rng(), 100, seed) < 25
                ? g_div.mod(rng(), point_count + 3, seed)
                : begins[r] + 1 +
                      g_div.mod(rng(), point_count - begins[r], seed));
        const uintlen_t eff_end = std::min<uintlen_t>(ends[r], point_count);
        const bool live = begins[r] < eff_end;
        const uintlen_t use_count = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t i = 0; i < use_count; ++i)
          // a live range 's uses sit inside its effective window ; a
          // degenerate range 's uses sit anywhere ( outside the contract
          // , the range never joins the sweep ) .
          uses[r].push_back(
              live ? uintlen_t(begins[r] +
                               g_div.mod(rng(), eff_end - begins[r], seed))
                   : uintlen_t(g_div.mod(rng(), point_count, seed)));
        std::ranges::sort(uses[r]);
      }
      auto uses_f = make_basic_forest<pi_version_v>(uses);
      std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> splits{};
      const bool fits = calculate_live_range_splits<pi_version_v>(
          point_count, begins, ends, uses_f, reg_count,
          [&](uintlen_t r, uintlen_t cut, uintlen_t resume) noexcept {
            splits.push_back({r, cut, resume});
          });
      // replay : pieces per range , resident coverage only .
      std::vector<std::pair<uintlen_t, uintlen_t>> open(range_count);
      std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> pieces(
          range_count);
      for (uintlen_t r = 0; r < range_count; ++r) {
        // the replay mirrors the kernel 's clip : the effective window is
        // [ begin , min ( end , point_count ) ) .
        open[r] = {begins[r], std::min<uintlen_t>(ends[r], point_count)};
        pieces[r].push_back(open[r]);
      }
      for (auto &[r, cut, resume] : splits) {
        pieces[r].back().second = cut;
        if (resume != uintlen_t(-1)) {
          open[r] = {resume, open[r].second};
          pieces[r].push_back(open[r]);
        } else {
          open[r] = {1, 0}; // dead
        }
      }
      std::vector<uintlen_t> profile(point_count, 0);
      for (uintlen_t r = 0; r < range_count; ++r)
        for (auto [lo, hi] : pieces[r])
          for (uintlen_t p = lo; p < hi; ++p)
            profile[p]++;
      if (fits) {
        for (uintlen_t p = 0; p < point_count; ++p)
          if (profile[p] > reg_count)
            fail("pressure-over-budget", seed);
        for (uintlen_t r = 0; r < range_count; ++r) {
          if (begins[r] >= std::min<uintlen_t>(ends[r], point_count))
            continue; // the degenerate window : no piece can cover its uses
          for (uintlen_t u : uses[r]) {
            bool covered = false;
            for (auto [lo, hi] : pieces[r])
              if (lo <= u && u < hi)
                covered = true;
            if (!covered)
              fail("pressure-use-uncovered", seed);
          }
        }
      } else {
        bool over = false;
        for (uintlen_t p = 0; p < point_count; ++p)
          if (profile[p] > reg_count)
            over = true;
        if (!over)
          fail("pressure-false-negative", seed);
      }
      // the pressure profile itself : the difference array form vs the
      // brute per point count over the same windows ( the degenerate ones
      // included — the profile function had no oracle before ) .
      {
        const auto prof = calculate_pressure_profile<pi_version_v>(
            point_count, range_count, begins, ends);
        std::vector<uintlen_t> want_prof(point_count, 0);
        for (uintlen_t r = 0; r < range_count; ++r)
          for (uintlen_t p = begins[r];
               p < std::min<uintlen_t>(ends[r], point_count); ++p)
            want_prof[p]++;
        if (prof != want_prof)
          fail("pressure-profile", seed);
        g_checks++;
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
inline int run_test_graph_fuzz_pressure_s21_live_range_splits(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s21_live_range_splits",
      [](fn::fuzz_state_t &st) { fn::s21_live_range_splits(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
