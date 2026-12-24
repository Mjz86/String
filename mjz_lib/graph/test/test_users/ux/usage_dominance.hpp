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
/* UX test (Task 1-c): first-time-user exercise of mjz_lib/graph/dom.hpp +
 * idf.hpp. Hand-computed graph: 0->1 ; 1->{2,3} ; 2->4 ; 3->4 ; 4->{5,1}(back
 * edge) ; 5->{6,7} ; 6->8 ; 7->8 . idoms(entry 0) = [0,0,1,1,1,4,5,5,5] ,
 * pdoms(exit 8) = [1,4,4,4,5,8,8,8,8] , DF rows: 1:[1],2:[4],3:[4],4:[1],
 * 6:[8],7:[8] , IDF(defs={2,3}) = [1,4] . */

#ifndef MJZ_UX_DOMINANCE_FILE_
#define MJZ_UX_DOMINANCE_FILE_

#include "../../../dom.hpp"
#include "../../../idf.hpp"

namespace mjz_ux_dominance_ns {

using uvec = std::vector<mjz::graph_ns::uintlen_t>;
using rows_t = std::vector<uvec>;

struct ux_state_t {
  unsigned passed = 0;
  unsigned failed = 0;
  unsigned next = 1;
};

inline void ux_check(ux_state_t &st, bool ok, const char *what) {
  printf("%s check %u: %s\n", ok ? "[PASS]" : "[FAIL]", st.next, what);
  if (ok) {
    st.passed++;
  } else {
    st.failed++;
  }
  st.next++;
}

template <class Forest>
inline bool ux_rows_eq(const Forest &forest, const rows_t &want) {
  if (forest.node_count() != mjz::graph_ns::uintlen_t(want.size()))
    return false;
  for (std::size_t i = 0; i < want.size(); ++i) {
    uvec got{};
    for (mjz::graph_ns::uintlen_t to :
         forest.get_toes_of(mjz::graph_ns::uintlen_t(i)))
      got.push_back(to);
    if (got != want[i])
      return false;
  }
  return true;
}

inline rows_t ux_main_rows() {
  return rows_t{{1}, {2, 3}, {4}, {4}, {5, 1}, {6, 7}, {8}, {8}, {}};
}

inline void ux_dom_faces(ux_state_t &st) {
  using namespace mjz::graph_ns;
  constexpr mjz::version_t V{};
  const rows_t rows = ux_main_rows();
  auto edges = make_basic_forest(rows);
  auto preds = edges.make_inv();
  const uvec want_idoms{0, 0, 1, 1, 1, 4, 5, 5, 5};

  auto idoms = calculate_dominators_from_entry<V>(uintlen_t(0), edges, preds);
  ux_check(st, idoms == want_idoms,
           "calculate_dominators_from_entry(entry,edges,preds) vector face: "
           "idoms on 9-node loop graph = [0,0,1,1,1,4,5,5,5]");

  uvec ret{42};
  calculate_dominators_from_entry<V>(ret, uintlen_t(0), edges, preds);
  ux_check(st, ret == uvec{42, 0, 0, 1, 1, 1, 4, 5, 5, 5},
           "void calculate_dominators_from_entry(ret,entry,edges,preds) "
           "APPENDS idoms after pre-existing ret contents");

  auto pdoms =
      calculate_post_dominators_from_exit<V>(uintlen_t(8), edges, preds);
  ux_check(st, pdoms == uvec{1, 4, 4, 4, 5, 8, 8, 8, 8},
           "calculate_post_dominators_from_exit(exit,edges,preds) = "
           "[1,4,4,4,5,8,8,8,8]");

  auto idoms1 = calculate_dominators_from_entries<V>(uvec{0}, edges);
  ux_check(st, idoms1 == want_idoms,
           "calculate_dominators_from_entries({0},edges) agrees with "
           "single-entry dominators");

  rows_t mrows{{2}, {2}, {}};
  auto medges = make_basic_forest(mrows);
  auto midoms = calculate_dominators_from_entries<V>(uvec{0, 1}, medges);
  ux_check(st, midoms == uvec{0, 1, 2},
           "calculate_dominators_from_entries({0,1}, 0->2<-1) maps "
           "root-dominated nodes to self: [0,1,2]");

  auto pdoms2 = calculate_post_dominators_from_exits<V>(uvec{8}, edges);
  ux_check(st, pdoms2 == pdoms,
           "calculate_post_dominators_from_exits({8},edges) agrees with "
           "single-exit post dominators");

  auto dom_forest = make_dominator_forest_given_dominators<V>(idoms);
  ux_check(
      st,
      ux_rows_eq(dom_forest,
                 rows_t{{1}, {2, 3, 4}, {}, {}, {5}, {6, 7, 8}, {}, {}, {}}),
      "make_dominator_forest_given_dominators(idoms) children rows "
      "(filled in ASCENDING child order)");

  auto sccs = calculate_strongly_connected_components_with_entry<V>(
      uintlen_t(0), edges);
  auto idoms_scc = calculate_dominators_given_sorted_sccs_from_entry<V>(
      uintlen_t(0), sccs, preds);
  ux_check(st, idoms_scc == want_idoms,
           "deprecated calculate_dominators_given_sorted_sccs_from_entry("
           "entry,SCC-forest,preds) matches Lengauer-Tarjan idoms");

  rows_t erows{};
  auto eedges = make_basic_forest(erows);
  auto epreds = eedges.make_inv();
  auto eidoms =
      calculate_dominators_from_entry<V>(uintlen_t(0), eedges, epreds);
  ux_check(st, eidoms.empty(),
           "calculate_dominators_from_entry on EMPTY graph returns empty "
           "vector");

  rows_t lrows{{}};
  auto ledges = make_basic_forest(lrows);
  auto lidoms = calculate_dominators_from_entry<V>(uintlen_t(0), ledges,
                                                   ledges.make_inv());
  ux_check(st, lidoms == uvec{0},
           "calculate_dominators_from_entry on LONE node returns [0]");

  rows_t urows{{1}, {}, {}};
  auto uedges = make_basic_forest(urows);
  auto uidoms = calculate_dominators_from_entry<V>(uintlen_t(0), uedges,
                                                   uedges.make_inv());
  ux_check(st, uidoms == uvec{0, 0, uintlen_t(-1)},
           "calculate_dominators_from_entry leaves UNREACHABLE node idom = "
           "uintlen_t(-1)");
}

inline void ux_idf_faces(ux_state_t &st) {
  using namespace mjz::graph_ns;
  constexpr mjz::version_t V{};
  const rows_t rows = ux_main_rows();
  auto edges = make_basic_forest(rows);
  auto preds = edges.make_inv();
  auto idoms = calculate_dominators_from_entry<V>(uintlen_t(0), edges, preds);
  auto pdoms =
      calculate_post_dominators_from_exit<V>(uintlen_t(8), edges, preds);

  auto inv =
      calculate_inverse_dominance_frontiers_given_dominators<V>(idoms, preds);
  ux_check(
      st,
      ux_rows_eq(inv, rows_t{{}, {1, 4}, {}, {}, {3, 2}, {}, {}, {}, {7, 6}}),
      "calculate_inverse_dominance_frontiers_given_dominators(idoms,"
      "preds): per-node rows of dominators whose DF hits the node");

  auto inv_f = calculate_inverse_dominance_frontiers_given_dominators<V>(
      idoms, preds,
      [](uintlen_t, uintlen_t, uintlen_t x, uintlen_t) noexcept -> bool {
        return x == 1;
      });
  ux_check(st, ux_rows_eq(inv_f, rows_t{{}, {1}, {}, {}, {}, {}, {}, {}, {}}),
           "inverse DF face with keep_idf(y,stop,x,offset) callback filtered "
           "x==1 keeps only row 1 = [1]");

  auto df = calculate_dominance_frontiers_given_dominators<V>(idoms, preds);
  ux_check(st, ux_rows_eq(df, rows_t{{}, {1}, {4}, {4}, {1}, {}, {8}, {8}, {}}),
           "calculate_dominance_frontiers_given_dominators(idoms,preds): "
           "DF(x) rows (1:[1], 2/3:[4], 4:[1], 6/7:[8])");

  auto df_f = calculate_dominance_frontiers_given_dominators<V>(
      idoms, preds,
      [](uintlen_t, uintlen_t y) noexcept -> bool { return y == 4; });
  ux_check(st, ux_rows_eq(df_f, rows_t{{}, {}, {4}, {4}, {}, {}, {}, {}, {}}),
           "DF face with keep_idf(dest,src) callback filtered src==4 keeps "
           "rows 2,3 = [4] only");

  auto pdf =
      calculate_post_dominance_frontiers_given_post_dominators<V>(pdoms, edges);
  ux_check(st,
           ux_rows_eq(pdf, rows_t{{}, {4}, {1}, {1}, {4}, {}, {5}, {5}, {}}),
           "calculate_post_dominance_frontiers_given_post_dominators(pdoms,"
           "edges): PDF rows (1:[4], 2/3:[1], 4:[4], 6/7:[5])");

  auto pdf_f = calculate_post_dominance_frontiers_given_post_dominators<V>(
      pdoms, edges,
      [](uintlen_t, uintlen_t y) noexcept -> bool { return y == 4; });
  ux_check(st, ux_rows_eq(pdf_f, rows_t{{}, {4}, {}, {}, {4}, {}, {}, {}, {}}),
           "PDF face with keep_pdf(dest,src) callback filtered src==4 keeps "
           "rows 1,4 = [4] only");

  auto idf =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<V>(
          df, uvec{2, 3});
  ux_check(st, idf == uvec{1, 4},
           "iterated DF vector face: IDF(defs={2,3}) = [1,4] (sorted)");

  auto idf_u =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<V>(
          df, uvec{2, 3}, uvec{6});
  ux_check(st, idf_u == uvec{1, 4, 6, 8},
           "iterated DF vector face with unpack={6}: IDF = [1,4,6,8]");

  uvec buf(df.node_count(), 0);
  auto cnt =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<V>(
          buf, df, uvec{2, 3});
  ux_check(st, cnt == 2 && buf[0] == 1 && buf[1] == 4,
           "iterated DF raw zero-init buffer face: returns count 2 and leaves "
           "[1,4] in buffer");

  uvec buf2(df.node_count(), 0);
  auto cnt2 =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<V>(
          buf2, df, uvec{2, 3}, uvec{6});
  ux_check(st,
           cnt2 == 4 && buf2[0] == 1 && buf2[1] == 4 && buf2[2] == 6 &&
               buf2[3] == 8,
           "raw buffer face with explicit unpack range: count 4 and buffer "
           "[1,4,6,8]");

  uvec cbuf(df.node_count(), 0);
  uvec found_n, found_o;
  auto ccnt =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
          V>(cbuf, df, uvec{2, 3}, uvec{6},
             [&](uintlen_t n, uintlen_t o) noexcept {
               found_n.push_back(n);
               found_o.push_back(o);
             });
  ux_check(st,
           ccnt == 4 && found_n == uvec{6, 4, 8, 1} &&
               found_o == uvec{0, 1, 2, 3},
           "iterated DF callbacked(defs,unpack,found): discovery order calls "
           "(6,0),(4,1),(8,2),(1,3), count 4");

  uvec cbuf2(df.node_count(), 0);
  uvec found_n2, found_o2;
  auto ccnt2 =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
          V>(cbuf2, df, uvec{2, 3}, [&](uintlen_t n, uintlen_t o) noexcept {
        found_n2.push_back(n);
        found_o2.push_back(o);
      });
  ux_check(
      st, ccnt2 == 2 && found_n2 == uvec{4, 1} && found_o2 == uvec{0, 1},
      "iterated DF callbacked 4-arg wrapper(defs,found): calls (4,0),(1,1), "
      "count 2");

  auto df_scc = make_condensation_dag<V>(df);
  uvec sbuf(df_scc.dag_of_sccs.node_count(), 0);
  uvec s_found;
  auto scnt =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
          V>(sbuf, df_scc, uvec{2, 3}, uvec{},
             [&](uintlen_t n, uintlen_t) noexcept { s_found.push_back(n); });
  const uintlen_t A = df_scc.scc_indices_of_node[4];
  const uintlen_t B = df_scc.scc_indices_of_node[1];
  ux_check(st,
           scnt == 2 && s_found.size() == 2 &&
               ((s_found[0] == A && s_found[1] == B) ||
                (s_found[0] == B && s_found[1] == A)) &&
               df_scc.scc_has_cycle[B],
           "iterated DF scc_condensed callbacked(defs,unpack,found): finds "
           "SCCs of nodes 4 and 1; SCC(1) flagged cyclic");

  uvec sbuf2(df_scc.dag_of_sccs.node_count(), 0);
  uvec s_found2;
  auto scnt2 =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
          V>(sbuf2, df_scc, uvec{2, 3},
             [&](uintlen_t n, uintlen_t) noexcept { s_found2.push_back(n); });
  ux_check(st,
           scnt2 == 2 && s_found2.size() == 2 &&
               ((s_found2[0] == A && s_found2[1] == B) ||
                (s_found2[0] == B && s_found2[1] == A)),
           "iterated DF scc_condensed 4-arg wrapper(defs,found): finds SCCs of "
           "nodes 4 and 1");
}

inline void ux_degenerate_faces(ux_state_t &st) {
  using namespace mjz::graph_ns;
  constexpr mjz::version_t V{};

  rows_t lrows{{}};
  auto ledges = make_basic_forest(lrows);
  auto lpreds = ledges.make_inv();
  auto lidoms =
      calculate_dominators_from_entry<V>(uintlen_t(0), ledges, lpreds);
  auto ldf = calculate_dominance_frontiers_given_dominators<V>(lidoms, lpreds);
  auto lidf =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<V>(
          ldf, uvec{0});
  ux_check(st, ldf.node_count() == 1 && lidf.empty(),
           "lone node: DF has one empty row; IDF(defs={0}) is empty");

  rows_t erows{};
  auto eedges = make_basic_forest(erows);
  auto epreds = eedges.make_inv();
  auto eidoms =
      calculate_dominators_from_entry<V>(uintlen_t(0), eedges, epreds);
  auto edf = calculate_dominance_frontiers_given_dominators<V>(eidoms, epreds);
  auto eidf =
      calculate_iterated_dominance_frontiers_given_dominance_frontiers<V>(
          edf, uvec{});
  ux_check(st, edf.node_count() == 0 && eidf.empty(),
           "empty graph: DF has 0 nodes; IDF(defs={}) is empty");
}

} // namespace mjz_ux_dominance_ns

inline int ux_dominance() {
  mjz_ux_dominance_ns::ux_state_t st{};
  mjz_ux_dominance_ns::ux_dom_faces(st);
  mjz_ux_dominance_ns::ux_idf_faces(st);
  mjz_ux_dominance_ns::ux_degenerate_faces(st);
  printf("ux_dominance: %u/%u checks passed, %u failed\n", st.passed,
         st.passed + st.failed, st.failed);
  return int(st.failed);
}

#endif // MJZ_UX_DOMINANCE_FILE_
