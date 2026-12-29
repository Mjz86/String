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

// s130_bijective_inv_family.hpp -- the 6080d24 round : the NEW faces of
// range_bijective_inv ( the two-arg overload with the explicit result
// size + the reworked one-arg wrapper ) against an independent
// plain-c++ mirror --
// ( a ) the two-arg face : the sz-vs-len boards ( sz < len , sz == len ,
//     sz > len , the degenerate zeros -- one fully random draw + one
//     relation-forced draw per iteration ) , the values over the WHOLE
//     domain ( the in-range ids , the past-the-end junk ( >= sz ) , the
//     -1 sentinel , the duplicates ) , every draw word-for-word vs the
//     mirror 's BACKWARDS walk ( the first claim from the right == the
//     impl 's last write ) -- the bounds rule : the junk ids r SKIPPED
//     now ( the pre-6080d24 face wrote them out of bounds -- the debug
//     + bounds lanes would have caught it ) ;
// ( b ) the pinned boards : the late-position claim ( [ 5 , 0 , 0 ] @
//     sz 2 -> [ 2 , -1 ] -- the stored position is the INPUT position ,
//     never clamped ) , the tail junk ( [ 0 , 1 , 2 ] @ sz 2 -> [ 0 , 1
//     ] ) , the last-writer pin ( [ 0 , 0 , 0 ] @ sz 1 -> [ 2 ] ) ,
//     the in-range duplicate pin ( [ 3 , 3 ] @ sz 4 -> [ -1 , -1 , -1 ,
//     1 ] ) , the empty row @ sz 3 , the singleton @ sz 0 ;
// ( c ) the wrapper : the one-arg form == the two-arg form at
//     sz == distance ( row ) == the mirror , over the junk boards (
//     the NEW bounds rule rides the wrapper too -- the old caller
//     contract forbade the past-the-end ids ) + the partial-injective
//     board ( the s32a consumer shape : k shuffled injective images ,
//     the rest -1 holes , both forms agree with the mirror ) ;
// ( d ) the generalized input domain : the NON-sized NON-random-access
//     faces ( the filter pipeline + the take_while pipeline -- no
//     operator [ ] , no size , forward-only ) through BOTH forms vs
//     the mirror over the materialized keep ( the old face 's
//     usable_index_range_c rejected these , the new index_range_of_c
//     takes any input range -- the wrapper 's distance WALKS it ) ;
// ( e ) the compile-time pins : the constexpr face ( MJZ_CX_FN ) -- the
//     identity board + the junk board round-trip INSIDE the constexpr
//     evaluation ( the vector never escapes it ) , both forms .
// ( the bijective round trips + the -1 hole boards of the ONE-ARG form
// r s58 's + s111 's + s32a 's -- this seat owns the faces 6080d24
// added . )
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s130_bijective_inv_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s130_bijective_inv_family_FILE_

#include "../../../base.hpp"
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

// the mirror : the INDEPENDENT spelling -- walk the row BACKWARDS ,
// the first claim from the right wins ( == the impl 's forward last
// write ) , the junk ids ( >= sz , the -1 sentinel among them ) claim
// nothing .
static std::vector<uintlen_t>
s130_inv_mirror_(const std::vector<uintlen_t> &row, uintlen_t sz) noexcept {
  std::vector<uintlen_t> want(sz, uintlen_t(-1));
  for (uintlen_t i = uintlen_t(row.size()); 0 < i; i--) {
    const uintlen_t v = row[i - 1];
    if (v < sz && want[v] == uintlen_t(-1))
      want[v] = i - 1;
  }
  return want;
}

// ( e ) the compile-time pins : both forms round-trip inside the
// constexpr evaluation -- the junk rule , the late-position claim +
// the wrapper 's distance face ride the static_asserts .
constexpr bool s130_inv_pins_() {
  const std::vector<uintlen_t> junk_board{5, 0, 0};
  const auto inv2 = range_bijective_inv<pi_version_v>(junk_board, 2);
  const auto inv1 = range_bijective_inv<pi_version_v>(junk_board);
  const std::vector<uintlen_t> iota_board{0, 1, 2, 3};
  const auto invi2 = range_bijective_inv<pi_version_v>(iota_board, 4);
  const auto invi1 = range_bijective_inv<pi_version_v>(iota_board);
  return inv2.size() == 2 && inv2[0] == 2 && inv2[1] == uintlen_t(-1) &&
         inv1.size() == 3 && inv1[0] == 2 && inv1[1] == uintlen_t(-1) &&
         inv1[2] == uintlen_t(-1) && invi2.size() == 4 && invi2[2] == 2 &&
         invi1.size() == 4 && invi1[3] == 3;
}
static_assert(s130_inv_pins_());

static void s130_bijective_inv_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s130]\n");
  { // ( a ) the two-arg face : the explicit-sz boards over the whole
    //      value domain , the relation forced around len every other
    //      draw ( the fully random draw misses the sz > len corner on
    //      the short rows ) .
    for (uintlen_t board = 0; board < 2; board++) {
      const uintlen_t len = uintlen_t(g_div.mod(rng(), 14, seed));
      uintlen_t sz = uintlen_t(g_div.mod(rng(), 18, seed));
      if (board) {
        // the relation-forced twin : sz within 2 of len either side (
        // all three relations dense , the len < 2 rows saturate at 0 )
        // .
        const uintlen_t off = uintlen_t(g_div.mod(rng(), 5, seed));
        if (off < 2) {
          const uintlen_t down = uintlen_t(2 - off);
          sz = down > len ? uintlen_t{} : uintlen_t(len - down);
        } else {
          sz = uintlen_t(len + (off - 2));
        }
      }
      std::vector<uintlen_t> row(len);
      for (uintlen_t i = 0; i < len; ++i) {
        const uintlen_t draw = uintlen_t(g_div.mod(rng(), sz + 6, seed));
        row[i] = draw == sz + 5 ? uintlen_t(-1) : draw;
      }
      const auto inv = range_bijective_inv<pi_version_v>(row, sz);
      const auto want = s130_inv_mirror_(row, sz);
      if (inv.size() != want.size())
        fail("inv2-size", seed);
      for (uintlen_t j = 0; j < want.size(); ++j)
        if (inv[j] != want[j])
          fail("inv2-values", seed);
      g_checks++;
    }
  }
  { // ( b ) the pinned boards : the late-position claim , the tail
    //      junk , the last-writer + duplicate pins , the degenerates .
    {
      const std::vector<uintlen_t> pinned{5, 0, 0};
      const auto inv = range_bijective_inv<pi_version_v>(pinned, 2);
      if (inv.size() != 2 || inv[0] != 2 || inv[1] != uintlen_t(-1))
        fail("inv2-pinned-late-claim", seed);
    }
    {
      const std::vector<uintlen_t> pinned{0, 1, 2};
      const auto inv = range_bijective_inv<pi_version_v>(pinned, 2);
      if (inv.size() != 2 || inv[0] != 0 || inv[1] != 1)
        fail("inv2-pinned-tail-junk", seed);
    }
    {
      const std::vector<uintlen_t> pinned{0, 0, 0};
      const auto inv = range_bijective_inv<pi_version_v>(pinned, 1);
      if (inv.size() != 1 || inv[0] != 2)
        fail("inv2-pinned-last-writer", seed);
    }
    {
      const std::vector<uintlen_t> pinned{3, 3};
      const auto inv = range_bijective_inv<pi_version_v>(pinned, 4);
      if (inv.size() != 4 || inv[0] != uintlen_t(-1) ||
          inv[1] != uintlen_t(-1) || inv[2] != uintlen_t(-1) || inv[3] != 1)
        fail("inv2-pinned-duplicate", seed);
    }
    {
      const std::vector<uintlen_t> pinned{};
      const auto inv = range_bijective_inv<pi_version_v>(pinned, 3);
      if (inv.size() != 3 || inv[0] != uintlen_t(-1) ||
          inv[1] != uintlen_t(-1) || inv[2] != uintlen_t(-1))
        fail("inv2-pinned-empty-row", seed);
    }
    {
      const std::vector<uintlen_t> pinned{7};
      const auto inv = range_bijective_inv<pi_version_v>(pinned, 0);
      if (!inv.empty())
        fail("inv2-pinned-zero-sz", seed);
    }
    g_checks++;
  }
  { // ( c ) the wrapper : the one-arg form == the two-arg form at
    //      sz == len == the mirror , over the junk boards + the
    //      partial-injective board ( the s32a consumer shape ) .
    {
      const uintlen_t n = uintlen_t(1 + g_div.mod(rng(), 12, seed));
      std::vector<uintlen_t> row(n);
      for (uintlen_t i = 0; i < n; ++i) {
        const uintlen_t draw = uintlen_t(g_div.mod(rng(), n + 4, seed));
        row[i] = draw == n + 3 ? uintlen_t(-1) : draw;
      }
      const auto inv1 = range_bijective_inv<pi_version_v>(row);
      const auto inv2 = range_bijective_inv<pi_version_v>(row, n);
      const auto want = s130_inv_mirror_(row, n);
      if (inv1.size() != n || inv2.size() != n)
        fail("inv2-wrap-size", seed);
      for (uintlen_t j = 0; j < n; ++j)
        if (inv1[j] != want[j] || inv2[j] != want[j])
          fail("inv2-wrap-values", seed);
      g_checks++;
    }
    {
      const uintlen_t n = uintlen_t(1 + g_div.mod(rng(), 12, seed));
      const uintlen_t k = uintlen_t(g_div.mod(rng(), n + 1, seed));
      std::vector<uintlen_t> domain(n);
      for (uintlen_t i = 0; i < n; ++i)
        domain[i] = i;
      for (uintlen_t i = 0; i + 1 < n; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), n - i, seed));
        std::swap(domain[i], domain[j]);
      }
      std::vector<uintlen_t> targets(n);
      for (uintlen_t i = 0; i < n; ++i)
        targets[i] = i;
      for (uintlen_t i = 0; i + 1 < n; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), n - i, seed));
        std::swap(targets[i], targets[j]);
      }
      std::vector<uintlen_t> map(n, uintlen_t(-1));
      for (uintlen_t j = 0; j < k; ++j)
        map[domain[j]] = targets[j];
      const auto inv1 = range_bijective_inv<pi_version_v>(map);
      const auto inv2 = range_bijective_inv<pi_version_v>(map, n);
      const auto want = s130_inv_mirror_(map, n);
      if (inv1.size() != n || inv2.size() != n)
        fail("inv2-partial-size", seed);
      for (uintlen_t j = 0; j < n; ++j) {
        if (inv1[j] != want[j] || inv2[j] != want[j])
          fail("inv2-partial-values", seed);
        if (map[j] != uintlen_t(-1) && inv1[map[j]] != j)
          fail("inv2-partial-claim", seed);
      }
      g_checks++;
    }
  }
  { // ( d ) the generalized input domain : the non-sized
    //      non-random-access faces -- the filter pipeline + the
    //      take_while pipeline through BOTH forms vs the mirror over
    //      the materialized keep .
    const uintlen_t n = uintlen_t(g_div.mod(rng(), 12, seed));
    const uintlen_t sz = uintlen_t(g_div.mod(rng(), 14, seed));
    const uintlen_t dropped = uintlen_t(g_div.mod(rng(), n + 4, seed));
    std::vector<uintlen_t> row(n);
    for (uintlen_t i = 0; i < n; ++i) {
      const uintlen_t draw = uintlen_t(g_div.mod(rng(), sz + 6, seed));
      row[i] = draw == sz + 5 ? uintlen_t(-1) : draw;
    }
    // the filter face : the dropped id never claims a slot ( forward
    // only , NOT sized , no operator [ ] -- the static_asserts pin
    // the face the old concept rejected ) .
    auto filtered = row | std::views::filter([dropped](uintlen_t v) noexcept {
                      return v != dropped;
                    });
    static_assert(!std::ranges::sized_range<decltype(filtered)>);
    static_assert(!std::ranges::random_access_range<decltype(filtered)>);
    std::vector<uintlen_t> kept{};
    for (uintlen_t v : row)
      if (v != dropped)
        kept.push_back(v);
    {
      const auto inv2 = range_bijective_inv<pi_version_v>(filtered, sz);
      const auto want = s130_inv_mirror_(kept, sz);
      if (inv2.size() != want.size())
        fail("inv2-filter-size", seed);
      for (uintlen_t j = 0; j < want.size(); ++j)
        if (inv2[j] != want[j])
          fail("inv2-filter-values", seed);
    }
    {
      // the wrapper on the same pipeline : sz == the WALKED distance .
      const auto inv1 = range_bijective_inv<pi_version_v>(filtered);
      const auto want = s130_inv_mirror_(kept, uintlen_t(kept.size()));
      if (inv1.size() != want.size())
        fail("inv2-filter-wrap-size", seed);
      for (uintlen_t j = 0; j < want.size(); ++j)
        if (inv1[j] != want[j])
          fail("inv2-filter-wrap-values", seed);
    }
    g_checks++;
    // the take_while face : the prefix before the first stop id .
    const uintlen_t stop_id =
        row.empty() ? uintlen_t(-1) : row[uintlen_t(g_div.mod(rng(), n, seed))];
    auto taken = row | std::views::take_while([stop_id](uintlen_t v) noexcept {
                   return v != stop_id;
                 });
    static_assert(!std::ranges::sized_range<decltype(taken)>);
    std::vector<uintlen_t> prefix{};
    for (uintlen_t v : row) {
      if (v == stop_id)
        break;
      prefix.push_back(v);
    }
    {
      const auto invt = range_bijective_inv<pi_version_v>(taken, sz);
      const auto want = s130_inv_mirror_(prefix, sz);
      if (invt.size() != want.size())
        fail("inv2-take-size", seed);
      for (uintlen_t j = 0; j < want.size(); ++j)
        if (invt[j] != want[j])
          fail("inv2-take-values", seed);
    }
    {
      const auto invt = range_bijective_inv<pi_version_v>(taken);
      const auto want = s130_inv_mirror_(prefix, uintlen_t(prefix.size()));
      if (invt.size() != want.size())
        fail("inv2-take-wrap-size", seed);
      for (uintlen_t j = 0; j < want.size(); ++j)
        if (invt[j] != want[j])
          fail("inv2-take-wrap-values", seed);
    }
    g_checks++;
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
inline int run_test_graph_fuzz_base_s130_bijective_inv_family(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s130_bijective_inv_family",
      [](fn::fuzz_state_t &st) { fn::s130_bijective_inv_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s130_bijective_inv_family_FILE_
