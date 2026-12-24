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
// usage_version_v_plain.hpp
//
// The version_v-default round's verification driver: EVERY face here is
// one the UX reports had to spell `mjz::graph_ns::version_t{}` (or a local
// `ux_v`) on -- the round gave `version_v` the `= version_t{}` default on
// every defaultable seat ( function faces + single-param result structs +
// 1-param aliases ; the honest residues : multi-param class templates whose
// trailing payload param carries no default , the concepts , the
// out-of-line member restatements , and opt/apply.hpp 's versioned twin ,
// which needs its explicit arg to stay distinguishable from the
// unversioned twin ) . So every call below is a PLAIN call : no local
// `ux_v` , no `version_t{}` spelling , no `<...>` at all on the function
// faces , bare `<>` on the defaulted class templates . If any face here
// fails to compile , the default is missing again.
//
// Includes are TRUE RELATIVE paths from this file ( the no-I contract ).

#ifndef MJZ_UX_VERSION_V_PLAIN_FILE_
#define MJZ_UX_VERSION_V_PLAIN_FILE_

#include "../../../cd.hpp"
#include "../../../color.hpp"
#include "../../../csr.hpp"
#include "../../../dom.hpp"
#include "../../../idf.hpp"
#include "../../../reach.hpp"
#include "../../../scc.hpp"

#include "../../../opt/bits.hpp"
#include "../../../opt/liveness.hpp"
#include "../../../opt/route.hpp"
#include "../../../opt/semicolor.hpp"
#include "../../../opt/use_lists.hpp"
#include "../../../opt/vn.hpp"

namespace mjz_ux_version_v_ns {

namespace g = mjz::graph_ns;
namespace on = mjz::graph_ns::opt_ns;
using uvec = std::vector<g::uintlen_t>;
using rows_t = std::vector<uvec>;

struct ux_state_t {
  unsigned passed = 0;
  unsigned failed = 0;
  unsigned next = 1;
};

inline void ux_check(ux_state_t &st, bool ok, const char *what) {
  printf("%s check %u: %s\n", ok ? "[PASS]" : "[FAIL]", st.next, what);
  ok ? st.passed++ : st.failed++;
  st.next++;
}

inline rows_t rows_of(const g::traversal_result_t<> &f) {
  rows_t out{};
  for (g::uintlen_t i = 0; i < f.node_count(); ++i) {
    uvec row{f.get_toes_of(i).begin(), f.get_toes_of(i).end()};
    std::sort(row.begin(), row.end());
    out.push_back(std::move(row));
  }
  return out;
}

inline int ux_version_v_plain() {
  ux_state_t st{};

  /* csr : make_forest_given_parents + _includes ( the leading
     non-defaulted non-deducible `version_v` the substrate report
     called "mandatory <ver_t{}>" ) */
  {
    const uvec parents{1, 0, 0, 1}; // parent ids < N ( the kernel 's own
    // contract , cf . the s45a oracle ) : row0={1,2} , row1={0,3}
    auto forest = g::make_forest_given_parents(parents);
    ux_check(st, rows_of(forest) == rows_t{{1, 2}, {0, 3}, {}, {}},
             "csr make_forest_given_parents(parents) PLAIN : "
             "children rows ASCENDING");
    auto only = g::make_forest_given_parents_includes(
        parents, [](auto &&, auto &&) noexcept { return true; });
    ux_check(st, only.edge_count() == forest.edge_count(),
             "csr make_forest_given_parents_includes(parents,fn) PLAIN : "
             "same edge count as the keep-all twin");
  }

  /* dom : calculate_dominators_from_entry on the 9-node loop graph
     ( dominance.md P1 : "version_v NTTP with no default on every
     dom/idf face" ) */
  {
    rows_t rows{{1}, {2, 3}, {4}, {4}, {5, 1}, {6, 7}, {8}, {8}, {}};
    auto edges = g::make_basic_forest(rows);
    auto preds = edges.make_inv();
    auto idoms =
        g::calculate_dominators_from_entry(g::uintlen_t(0), edges, preds);
    ux_check(st, idoms == uvec{0, 0, 1, 1, 1, 4, 5, 5, 5},
             "dom calculate_dominators_from_entry(entry,edges,preds) PLAIN : "
             "idoms on 9-node loop graph");
  }

  /* idf : dominance frontiers on the diamond ( idf.hpp faces carried
     the same non-defaulted first param ) */
  {
    rows_t rows{{1, 2}, {3}, {3}, {}};
    auto edges = g::make_basic_forest(rows);
    auto preds = edges.make_inv();
    auto idoms =
        g::calculate_dominators_from_entry(g::uintlen_t(0), edges, preds);
    auto df = g::calculate_dominance_frontiers_given_dominators(idoms, preds);
    ux_check(st, rows_of(df) == rows_t{{}, {3}, {3}, {}},
             "idf calculate_dominance_frontiers_given_dominators "
             "(idoms,preds) PLAIN : diamond DF(1)=DF(2)={3}");
  }

  /* cd : make_control_dependence_forest ( loops.md P1 named cd.hpp:32 )
     -- the diamond : blocks 1 and 2 are control-dependent on 0 */
  {
    rows_t rows{{1, 2}, {3}, {3}, {}};
    auto succs = g::make_basic_forest(rows);
    const uvec ipdoms{3, 3, 3, 3};
    auto cdf = g::make_control_dependence_forest(ipdoms, succs);
    ux_check(st, rows_of(cdf) == rows_t{{}, {0}, {0}, {}},
             "cd make_control_dependence_forest(ipdoms,succs) PLAIN : "
             "1 and 2 control-dependent on the branch block 0");
  }

  /* scc : calculate_strongly_connected_components ( ordering.md : "P1
     every algorithm template takes version_t version_v ... with NO
     default" ) */
  {
    rows_t rows{{1}, {0}, {}}; // 0 <-> 1 cycle ; 2 sink
    auto g2 = g::make_basic_forest(rows);
    auto sccs = g::calculate_strongly_connected_components(g2);
    ux_check(st, rows_of(sccs) == rows_t{{0, 1}, {2}},
             "scc calculate_strongly_connected_components(edges) PLAIN : "
             "{0,1} and {2}");
  }

  /* reach : the checker struct itself ( traversal.md : "version_v must
     be spelled explicitly on nearly every call" ) */
  {
    rows_t rows{{1}, {2}, {3}, {4}, {}}; // chain 0..4
    g::reachability_checker_t<> r{rows};
    ux_check(st, r.can_reach(0, 4) && !r.can_reach(4, 0),
             "reach reachability_checker_t<> r{rows} PLAIN : "
             "chain reach 0->4 yes, 4->0 no");
  }

  /* color : color_graph_greedy ( color_misc.md : color.hpp:69 named )
     -- K3 needs 3 greedy colors */
  {
    rows_t rows{{1, 2}, {0, 2}, {0, 1}};
    auto k3 = g::make_basic_forest(rows);
    auto [colors, count] = g::color_graph_greedy(k3);
    ux_check(st, count == 3 && colors == uvec{0, 1, 2},
             "color color_graph_greedy(undirected) PLAIN : K3 -> 3 colors");
  }

  /* opt/liveness : calculate_block_liveness ( opt_analysis.md :
     "template <version_t version_v> has NO default and nothing in the
     signature can deduce it" ) -- chain b0->b1 , one var */
  {
    const rows_t succs{{1}, {}};
    const std::vector<std::pair<g::uintlen_t, g::uintlen_t>> block_sites{
        {0, 1}, {1, 2}};
    const std::vector<std::vector<g::uintlen_t>> args_of_site{{}, {0}};
    const std::vector<g::uintlen_t> def_of_site{0, on::none_v};
    const std::vector<char> skip{0, 0};
    const auto liv = on::calculate_block_liveness(
        succs, block_sites, args_of_site, def_of_site, skip, 1, 8);
    ux_check(st,
             liv.live_in.size() == 2 && liv.live_out.size() == 2 &&
                 liv.live_in[0] == std::vector<char>{0} &&
                 liv.live_in[1] == std::vector<char>{1} &&
                 liv.live_out[0] == std::vector<char>{1} &&
                 liv.live_out[1] == std::vector<char>{0},
             "opt/liveness calculate_block_liveness PLAIN : "
             "chain b0->b1 live table");
  }

  /* opt/vn : the result structs ( opt_control.md P7 : "vn_site_t /
     vn_result_t / route_plan_t carry no default version_v" ) */
  {
    on::vn_site_t<> s{};
    on::vn_result_t<> r{};
    ux_check(st,
             s.tag == on::vn_skip_v && s.dst == on::none_v && s.flags == 0 &&
                 r.ren.empty() && r.keep.empty() && r.hits == 0,
             "opt/vn vn_site_t<> / vn_result_t<> PLAIN : "
             "default members");
  }

  /* opt/use_lists : dedup_worklist_t ( opt_memory.md : "version_v has
     no default here, unlike alias/mem/cse/dse" ) */
  {
    on::dedup_worklist_t w{8};
    const bool first = w.push(3);
    const bool again = w.push(3);
    ux_check(st,
             first && !again && w.size() == 1 && !w.is_empty() &&
                 w.pop_next() == 3 && w.is_empty(),
             "opt/use_lists dedup_worklist_t w{8} PLAIN : "
             "push dedups, pop drains");
  }

  /* opt/route : route_plan_t ( the same P7 family ) */
  {
    on::route_plan_t<> p{};
    ux_check(st, p.route.empty() && p.site_block.empty(),
             "opt/route route_plan_t<> p{} PLAIN : empty plan default");
  }

  /* opt/bits : run_known_bits_analysis ( opt_layout.md : "version_v has
     NO default here (must pass <ux_v>)" ) -- the empty system degenerate
     from the layout driver , now spelled plain ( n_bits_v rides its own
     default 64 ) */
  {
    g::traversal_result_t<> e_preds{};
    g::traversal_result_t<> e_phis{};
    unsigned fired = 0;
    on::run_known_bits_analysis(
        e_preds, e_phis, rows_t{}, 0,
        [](g::uintlen_t, g::uintlen_t) noexcept -> g::uintlen_t {
          return g::uintlen_t(-1);
        },
        [](g::uintlen_t, g::uintlen_t) noexcept -> g::uintlen_t {
          return g::uintlen_t(-1);
        },
        [](g::uintlen_t, g::edge_id_t<>) noexcept -> g::uintlen_t {
          return g::uintlen_t(-1);
        },
        [](g::uintlen_t, g::uintlen_t, on::basic_known_bits_t<> r) noexcept
            -> on::basic_known_bits_t<> { return r; },
        [&fired](g::uintlen_t, on::basic_known_bits_t<>) noexcept -> void {
          ++fired;
        });
    ux_check(st, fired == 0,
             "opt/bits run_known_bits_analysis PLAIN : "
             "empty system fires nothing");
  }

  /* opt/semicolor : color_graph_sdp ( the layout driver spelled
     color_graph_sdp<ux_v>(k3) ) */
  {
    rows_t rows{{1, 2}, {0, 2}, {0, 1}};
    auto k3 = g::make_basic_forest(rows);
    auto p = on::color_graph_sdp(k3);
    ux_check(st, p.second == 3,
             "opt/semicolor color_graph_sdp(graph) PLAIN : "
             "K3 -> 3 colors");
    auto e = on::color_graph_sdp(g::traversal_result_t<>{});
    ux_check(st, e.second == 0,
             "opt/semicolor color_graph_sdp(empty) PLAIN : "
             "0 colors");
  }

  printf("ux_version_v_plain: %u/%u checks passed, %u failed\n", st.passed,
         st.passed + st.failed, st.failed);
  return int(st.failed);
}

} // namespace mjz_ux_version_v_ns

#endif // MJZ_UX_VERSION_V_PLAIN_FILE_
