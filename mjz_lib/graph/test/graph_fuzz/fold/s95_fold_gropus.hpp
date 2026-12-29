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

// the s95 round : the author 's new fold ( his f8accb3 ask -- " compare
// my new calculate_equal_expression_gropus with refine_by_keys , also fix
// the fold and make it an actual included header , fuzz tested and
// documented " ) . s95a : THE COMPARISON AS A DIFFERENTIAL -- the same
// key draw through both faces , the fold 's group CSR checked against
// refine_by_keys 's rep map ( the identity-seeded all-candidates round
// IS the one-shot grouping : rep [ m ] = the lowest id with an equal key
// = the group 's first member -- the two faces are each other 's
// transpose ) plus the CSR row invariants ( the BEGINs canon , the
// ascending members , the comparator-ordered rows ) . s95b : the
// independent comparator oracle -- a random total preorder ( the class
// table ) through the fold against the brute stable-sort + run-walk
// reference , plus the degenerate shapes ( the empty domain , the lone
// expression , the all-equal fold , the all-distinct fold ) . appended ,
// the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_fold_s95_fold_gropus_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_fold_s95_fold_gropus_FILE_

#include "../../../fold.hpp"
#include "../../../opt/equi.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// ---------------------------------------------------------------------------
// s95a : calculate_equal_expression_gropus vs refine_by_keys -- the two
// faces of the same grouping . the comparator rides the keys ( the fold
// 's face ) ; refine_by_keys rides the identity-seeded all-candidates
// round ( the rep map it answers is the fold 's transpose : member ->
// class head ) . the CSR row invariants + the bridge pins both .
// ---------------------------------------------------------------------------
static void s95a_gropus_vs_refine(const fuzz_state_t &st) {
  std::printf("  [s95a]\n");
  std::mt19937_64 rng(st.seed * 31 + 127);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 10, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t n = 1 + uintlen_t(g_div.mod(rng(), 12, st.seed));
    // the tiny key space : collisions are the round 's face
    std::vector<uint64_t> keys(n);
    for (auto &&k : keys)
      k = g_div.mod(rng(), 5, st.seed);
    const auto cmp = [&keys](uintlen_t a,
                             uintlen_t b) noexcept -> std::strong_ordering {
      return keys[a] <=> keys[b];
    };
    const auto groups = calculate_equal_expression_gropus<pi_version_v>(n, cmp);
    // refine_by_keys : the identity-seeded all-candidates round -- the
    // one-shot grouping mode , the rep map = the fold 's transpose
    std::vector<char> cand(n, 1);
    std::vector<uintlen_t> rep(n);
    for (uintlen_t i = 0; i < n; ++i)
      rep[i] = i;
    const bool changed = mjz::graph_ns::opt_ns::refine_by_keys<pi_version_v>(
        std::span<const uint64_t>(keys), cand, rep);
    // the CSR row invariants : the BEGINs canon ( nodes_index holds one
    // row begin per group , the last row 's end IS the edge count )
    if (groups.edges.size() != n)
      fail("s95a-edge-count", st.seed);
    if (groups.nodes_index.empty() || groups.nodes_index[0] != 0)
      fail("s95a-first-begin", st.seed);
    for (uintlen_t g = 0; g + 1 < groups.nodes_index.size(); ++g)
      if (groups.nodes_index[g] >= groups.nodes_index[g + 1])
        fail("s95a-begins-not-ascending", st.seed);
    if (!groups.nodes_index.empty() &&
        groups.nodes_index.back() >= groups.edges.size())
      fail("s95a-last-row-empty", st.seed);
    // edges is a permutation of [ 0 , n ) : every id lands exactly once
    {
      std::vector<char> seen(n, 0);
      bool perm_ok = true;
      for (uintlen_t e : groups.edges)
        perm_ok = perm_ok && (e < n) && !std::exchange(seen[e], 1);
      if (!perm_ok)
        fail("s95a-not-a-permutation", st.seed);
    }
    // the row content contract : members ascending inside a row , one
    // key per row , the rows themselves in comparator ( key ) order
    for (uintlen_t g = 0; g < groups.nodes_index.size(); ++g) {
      const uintlen_t begin = groups.nodes_index[g];
      const uintlen_t end = (g + 1 < groups.nodes_index.size())
                                ? groups.nodes_index[g + 1]
                                : uintlen_t(groups.edges.size());
      const uintlen_t head = groups.edges[begin];
      if (keys[head] != keys[groups.edges[end - 1]])
        fail("s95a-row-not-one-key", st.seed);
      for (uintlen_t k = begin; k + 1 < end; ++k)
        if (groups.edges[k] >= groups.edges[k + 1])
          fail("s95a-members-not-ascending", st.seed);
      // THE BRIDGE : refine 's rep of EVERY member answers the row 's
      // first member ( the lowest id with the equal key )
      for (uintlen_t k = begin; k < end; ++k) {
        if (rep[groups.edges[k]] != head)
          fail("s95a-refine-bridge", st.seed);
        if (keys[rep[groups.edges[k]]] != keys[groups.edges[k]])
          fail("s95a-rep-not-equal-key", st.seed);
      }
      if (g + 1 < groups.nodes_index.size())
        if (keys[head] >= keys[groups.edges[groups.nodes_index[g + 1]]])
          fail("s95a-rows-not-key-ordered", st.seed);
    }
    // the group count IS the distinct key count
    {
      std::vector<uint64_t> distinct = keys;
      std::ranges::sort(distinct);
      distinct.erase(std::unique(distinct.begin(), distinct.end()),
                     distinct.end());
      if (groups.nodes_index.size() != distinct.size())
        fail("s95a-group-count", st.seed);
    }
    // the changed flag : refine answers change exactly when some key
    // repeats ( the identity seed starts every id in its own class )
    bool repeats = false;
    for (uintlen_t i = 0; i < n && !repeats; ++i)
      for (uintlen_t j = 0; j < i; ++j)
        repeats = repeats || (keys[i] == keys[j]);
    if (changed != repeats)
      fail("s95a-changed-flag", st.seed);
    g_checks++;
  }
}

// ---------------------------------------------------------------------------
// s95b : the independent comparator oracle -- a random total preorder
// ( the class table , the honest strong_ordering domain ) through the
// fold against the brute stable-sort + run-walk reference , plus the
// degenerate shapes on the same comparator shape : the empty domain ,
// the lone expression , the all-equal fold , the all-distinct fold .
// ---------------------------------------------------------------------------
static void s95b_gropus_oracle(const fuzz_state_t &st) {
  std::printf("  [s95b]\n");
  std::mt19937_64 rng(st.seed * 31 + 131);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 10, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t n = 1 + uintlen_t(g_div.mod(rng(), 14, st.seed));
    std::vector<uint64_t> class_of(n);
    for (auto &&c : class_of)
      c = g_div.mod(rng(), 1 + g_div.mod(rng(), 6, st.seed), st.seed);
    const auto cmp = [&class_of](uintlen_t a,
                                 uintlen_t b) noexcept -> std::strong_ordering {
      return class_of[a] <=> class_of[b];
    };
    const auto groups = calculate_equal_expression_gropus<pi_version_v>(n, cmp);
    // the brute reference : the stable sort by ( class , id ) then the
    // run walk -- written from the banner , no shared machinery
    std::vector<uintlen_t> want_edges(n);
    for (uintlen_t i = 0; i < n; ++i)
      want_edges[i] = i;
    std::stable_sort(want_edges.begin(), want_edges.end(),
                     [&](uintlen_t a, uintlen_t b) noexcept {
                       return class_of[a] < class_of[b];
                     });
    std::vector<uintlen_t> want_nodes{};
    for (uintlen_t k = 0; k < n; ++k)
      if (k == 0 || class_of[want_edges[k]] != class_of[want_edges[k - 1]])
        want_nodes.push_back(k);
    if (groups.edges != want_edges || groups.nodes_index != want_nodes)
      fail("s95b-oracle", st.seed);
    g_checks++;
  }
  // the degenerate shapes ( the s59 discipline , the fold 's own edges )
  {
    // the empty domain : the empty fold , no row , no member
    const auto empty = calculate_equal_expression_gropus<pi_version_v>(
        uintlen_t(0), [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    if (!empty.edges.empty() || !empty.nodes_index.empty())
      fail("s95b-empty", st.seed);
    g_checks++;
    // the lone expression : one row , itself
    const auto lone = calculate_equal_expression_gropus<pi_version_v>(
        uintlen_t(1), [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    if (lone.edges != std::vector<uintlen_t>{0} ||
        lone.nodes_index != std::vector<uintlen_t>{0})
      fail("s95b-lone", st.seed);
    g_checks++;
    // the all-equal fold : one row , every member ascending
    const uintlen_t n = 7;
    const auto flat = calculate_equal_expression_gropus<pi_version_v>(
        n, [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    if (flat.edges != std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6} ||
        flat.nodes_index != std::vector<uintlen_t>{0})
      fail("s95b-all-equal", st.seed);
    g_checks++;
    // the all-distinct fold : a row per member , the identity order
    const auto solo = calculate_equal_expression_gropus<pi_version_v>(
        n, [](uintlen_t a, uintlen_t b) noexcept { return a <=> b; });
    if (solo.edges != std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6} ||
        solo.nodes_index != std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6})
      fail("s95b-all-distinct", st.seed);
    g_checks++;
  }
}

static void s95_fold_gropus(const fuzz_state_t &st) {
  s95a_gropus_vs_refine(st);
  s95b_gropus_oracle(st);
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
inline int run_test_graph_fuzz_fold_s95_fold_gropus(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s95_fold_gropus",
      [](fn::fuzz_state_t &st) { fn::s95_fold_gropus(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
