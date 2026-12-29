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
// lca_test.hpp -- the known-answer seats of the opt/lca family ( the
// LCA query structure over ANY tree , the least common dominator as
// an O ( 1 ) query ) : the full all-pairs
// matrix of a hand tree , the multi-root + unreachable none seats , the
// junk-parents decode , the parents cycle , the single node , the empty
// parents , the euler tour length law , and the real-cfg dominator
// integration ( idoms from calculate_dominators_from_entries ) . the
// random differential rides the s100 fuzz round .
#ifndef MJZ_SRC_GRAPH_TEST_lca_test_FILE_
#define MJZ_SRC_GRAPH_TEST_lca_test_FILE_

#include "../../alllib_import.hpp"

namespace mjz::graph_ns::test_ns {
namespace lca_test_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;
using parents_t = std::vector<uintlen_t>;
constexpr uintlen_t none_v = uintlen_t(-1);

struct lca_seat_t {
  const char *name;
  parents_t parents;
  std::vector<uintlen_t> want_pairs; // the n*n flattened answers
  uintlen_t want_tour_length;
};

static bool lca_run_seat(const lca_seat_t &s) {
  const uintlen_t n = uintlen_t(s.parents.size());
  const auto query = make_lca_query<version_t{}>(s.parents);
  if (query.node_count() != n)
    return false;
  const uintlen_t tour_length = for_each_lca_euler_tour_seat<version_t{}>(
      s.parents, [](uintlen_t, uintlen_t) noexcept {});
  if (tour_length != s.want_tour_length)
    return false;
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v = 0; v < n; ++v)
      if (query.common_ancestor(u, v) != s.want_pairs[size_t(u * n + v)])
        return false;
  return true;
}

static const lca_seat_t lca_seats[] = {
    {"tree-all-pairs",
     {0, 0, 1, 1, 2, 3, 5, 5},
     {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 2, 1, 2, 1,
      1, 1, 0, 1, 1, 3, 1, 3, 3, 3, 0, 1, 2, 1, 4, 1, 1, 1, 0, 1, 1, 3,
      1, 5, 5, 5, 0, 1, 1, 3, 1, 5, 6, 5, 0, 1, 1, 3, 1, 5, 5, 7},
     17},
    {"multi-root-and-unreachable",
     {0, 1, 0, 1, none_v, none_v},
     {0,      none_v, 0,      none_v, none_v, none_v, none_v, 1,      none_v,
      1,      none_v, none_v, 0,      none_v, 2,      none_v, none_v, none_v,
      none_v, 1,      none_v, 3,      none_v, none_v, none_v, none_v, none_v,
      none_v, none_v, none_v, none_v, none_v, none_v, none_v, none_v, none_v},
     9},
    {"junk-parents-decode",
     {0, 7, 0, 2},
     {0, none_v, 0, 0, none_v, none_v, none_v, none_v, 0, none_v, 2, 2, 0,
      none_v, 2, 3},
     7},
    {"parents-cycle",
     {1, 2, 0},
     {none_v, none_v, none_v, none_v, none_v, none_v, none_v, none_v, none_v},
     1},
    {"single-node", {0}, {0}, 3},
    {"empty-parents", {}, {}, 1},
};

static bool lca_run_cfg_seat() {
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3}, {3}, {}};
  const auto succs = make_basic_forest<version_t{}>(rows);
  const std::vector<uintlen_t> entries{0};
  auto idoms = calculate_dominators_from_entries<version_t{}>(entries, succs);
  const auto query = make_lca_query_given_dominators<version_t{}>(idoms);
  return query.common_ancestor(1, 2) == 0 && query.common_ancestor(1, 3) == 0 &&
         query.common_ancestor(2, 3) == 0 && query.common_ancestor(1, 1) == 1 &&
         query.common_ancestor(0, 3) == 0 && query.common_ancestor(3, 3) == 3;
}

inline int run_lca_test_impl() {
  bool ok = true;
  for (const lca_seat_t &seat : lca_seats) {
    const bool seat_ok = lca_run_seat(seat);
    std::printf("lca seat %-32s : %s\n", seat.name,
                seat_ok ? "PASSED" : "FAILED");
    ok = ok && seat_ok;
  }
  const bool cfg_ok = lca_run_cfg_seat();
  std::printf("lca seat %-32s : %s\n", "dominators-integration",
              cfg_ok ? "PASSED" : "FAILED");
  ok = ok && cfg_ok;
  return ok ? 0 : 1;
}

} // namespace lca_test_detail_ns

inline int run_lca_test() { return lca_test_detail_ns::run_lca_test_impl(); }

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_lca_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_lca_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_lca_test_FILE_
