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
// the s70 round : the census family 's campaign ( census.hpp -- the
// D-audit 's new kernels ) : the census tables , the defs-in-region
// mask and the innermost-first header order , differentially against
// plain reference loops ( a different engine over the same definition )
// -- the family 's own pattern , the stream stays appended-only .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_census_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_census_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// calculate_census_tables : the reference is the naive rebuild --
// walk the stream FRONT to BACK ( the kernel 's own block/site
// order ) and write on every def : the LAST write wins , exactly
// what a fresh table would show . the const discipline rides the
// same site rows .
static void s70a_census(const fuzz_state_t &st) {
  std::printf("  [s70a]\n");
  std::mt19937_64 rng(st.seed * 31 + 97);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 6, st.seed));
    // the site stream : blocks with spans ( contiguous , the CSR
    // discipline ) , sites sized so the tables see gaps ( none_v
    // defs ) , const sites , values
    std::vector<std::pair<uintlen_t, uintlen_t>> block_sites(nb);
    uintlen_t at = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t len = uintlen_t(g_div.mod(rng(), 5, st.seed));
      block_sites[b] = {at, at + len};
      at += len;
    }
    const uintlen_t ns = at;
    const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 7, st.seed));
    std::vector<uintlen_t> def_of_site(ns, mjz::graph_ns::opt_ns::none_v);
    std::vector<char> const_of_site(ns, 0);
    std::vector<uintlen_t> value_of_site(ns, 0);
    for (uintlen_t i = 0; i < ns; ++i) {
      if (g_div.mod(rng(), 3, st.seed) == 0) { // a def site
        def_of_site[i] = uintlen_t(g_div.mod(rng(), uint64_t(nv), st.seed));
        const_of_site[i] = (g_div.mod(rng(), 4, st.seed) == 0) ? 1 : 0;
        value_of_site[i] = uintlen_t(g_div.mod(rng(), 99, st.seed));
      }
    }
    const auto C = mjz::graph_ns::opt_ns::calculate_census_tables<pi_version_v>(
        block_sites, def_of_site, const_of_site, value_of_site, nv);
    // the reference : the naive rebuild ( every def writes ; the
    // last one wins ) -- a different engine , the same definition
    std::vector<uintlen_t> r_def_site(nv, mjz::graph_ns::opt_ns::none_v),
        r_def_block(nv, mjz::graph_ns::opt_ns::none_v);
    std::vector<char> r_const(nv, 0);
    std::vector<uintlen_t> r_val(nv, 0);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t i = block_sites[b].first; i < block_sites[b].second; ++i)
        if (def_of_site[i] < nv) {
          r_def_site[def_of_site[i]] = i;
          r_def_block[def_of_site[i]] = b;
          r_const[def_of_site[i]] = const_of_site[i];
          r_val[def_of_site[i]] = value_of_site[i];
        }
    if (C.def_site != r_def_site)
      fail("s70a-def-site", st.seed);
    if (C.def_block != r_def_block)
      fail("s70a-def-block", st.seed);
    if (C.const_mask != r_const)
      fail("s70a-const-mask", st.seed);
    if (C.const_value != r_val)
      fail("s70a-const-value", st.seed);
    g_checks++;
  }
}

// calculate_defs_in_region_mask : the reference is the direct loop
// over the census ( def_block in the region mask ) -- the mask 's
// own definition , restated
static void s70b_region_mask(const fuzz_state_t &st) {
  std::printf("  [s70b]\n");
  std::mt19937_64 rng(st.seed * 31 + 101);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 6, st.seed));
    const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
    // a random census ( def blocks + none_v holes )
    mjz::graph_ns::opt_ns::census_t C{};
    C.def_block.assign(nv, mjz::graph_ns::opt_ns::none_v);
    for (uintlen_t v = 0; v < nv; ++v)
      if (g_div.mod(rng(), 3, st.seed) != 0)
        C.def_block[v] = uintlen_t(g_div.mod(rng(), uint64_t(nb), st.seed));
    std::vector<char> in_region(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b)
      in_region[b] = (g_div.mod(rng(), 2, st.seed) == 0) ? 1 : 0;
    const auto out =
        mjz::graph_ns::opt_ns::calculate_defs_in_region_mask<pi_version_v>(
            C, in_region);
    // the reference : the direct loop
    std::vector<char> want(nv, 0);
    for (uintlen_t v = 0; v < nv; ++v)
      want[v] = (C.def_block[v] != mjz::graph_ns::opt_ns::none_v &&
                 C.def_block[v] < nb && in_region[C.def_block[v]])
                    ? 1
                    : 0;
    if (out != want)
      fail("s70b-region-mask", st.seed);
    g_checks++;
  }
}

// calculate_innermost_first_headers : the reference is the spec
// sort ( deepest first , ids ascend within a depth -- the std sort
// with the depth-then-id key , a different engine for the same
// order ) ; the inner discipline rides random inner/nest tables
// shaped like the An tables ( inner[h] == h marks a header )
static void s70c_innermost_first(const fuzz_state_t &st) {
  std::printf("  [s70c]\n");
  std::mt19937_64 rng(st.seed * 31 + 103);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t n = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
    std::vector<uintlen_t> inner(n), nest(n);
    for (uintlen_t h = 0; h < n; ++h) {
      // headers at random ids ; inner[h] == h only there ( else a
      // representative BELOW h , the An discipline )
      const bool is_header = (g_div.mod(rng(), 3, st.seed) == 0) || h == 0;
      inner[h] =
          is_header ? h
                    : uintlen_t(g_div.mod(rng(), uint64_t(h ? h : 1), st.seed));
      nest[h] = uintlen_t(g_div.mod(rng(), 4, st.seed));
    }
    const auto out =
        mjz::graph_ns::opt_ns::calculate_innermost_first_headers<pi_version_v>(
            inner, nest);
    // the reference : the CONTRACT order itself -- deepest first ,
    // ids ascending within a depth ( the STABLE sort the kernel now
    // rides ) . the first draft demanded stable ties and the retired
    // EXCHANGE sort said no ( non-adjacent swaps lost the tie order )
    // -- the stable sort says yes , and the oracle is back to the
    // full spec .
    std::vector<uintlen_t> want{};
    for (uintlen_t h = 0; h < n; ++h)
      if (inner[h] == h)
        want.push_back(h);
    std::stable_sort(want.begin(), want.end(), [&](uintlen_t a, uintlen_t b) {
      const uintlen_t da = a < nest.size() ? uintlen_t(nest[a]) : uintlen_t(0);
      const uintlen_t db = b < nest.size() ? uintlen_t(nest[b]) : uintlen_t(0);
      return da > db;
    });
    if (out != want)
      fail("s70c-innermost-order", st.seed);
    g_checks++;
  }
}

// THE COUNTEREXAMPLE CLASS : the retired exchange sort 's
// non-adjacent swap -- nest = [1,2,1,9] answered [3,1,2,0] ( id 2
// before same-depth id 0 ) . the stable sort answers the contract .
static void s70c_counterexample(const fuzz_state_t &st) {
  const std::vector<uintlen_t> inner4{0, 1, 2, 3};
  const std::vector<uintlen_t> nest4{1, 2, 1, 9};
  const auto out =
      mjz::graph_ns::opt_ns::calculate_innermost_first_headers<pi_version_v>(
          inner4, nest4);
  const std::vector<uintlen_t> want4{3, 1, 0, 2};
  if (out != want4)
    fail("s70c-innermost-counterexample", st.seed);
  g_checks++;
}

static void s70_census_kernels(fuzz_state_t &st) {
  s70a_census(st);
  s70b_region_mask(st);
  s70c_innermost_first(st);
  s70c_counterexample(st);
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
inline int run_test_graph_fuzz_opt_s70_census_kernels(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s70_census_kernels",
      [](fn::fuzz_state_t &st) { fn::s70_census_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_census_FILE_
