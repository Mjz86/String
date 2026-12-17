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
// A SIMPLE USER of the graph lib ( the author 's asks : the 8a08e8f
// line " make a simple user of the graph lib , using the things in
// their context , and saying how the expirience went " + the 0ac0632
// re-seat : " put it in graph test as a header instead of next to
// main.cpp , tho like fuzz headers it can have main-like funcs " ) .
// the experience report rides beside this header (
// graph_user_report.md ) .
//
// THE USER : a tiny compiler backend over ONE hardcoded function --
// the middle-end a real consumer runs , spelled ONLY with the lib 's
// own kernels :
//   the CFG rows -> CSR ( make_basic_forest ) + preds ( make_inv )
//   -> immediate dominators ( Lengauer-Tarjan , from_entry )
//   -> dominator forest -> dominance intervals
//   -> natural loops
//   -> the cacon scc analisis ( the partition , the node->scc map ,
//      the condensation DAG ) -> the condensation 's topological
//      waves ( the emission plan )
//   -> block liveness + the interference rows ( opt_ns ) -> the
//      greedy coloring = the register homes ( the register budget
//      rides the color count ) .
// the whole pipeline is constexpr -- the compiler runs it TOO ( the
// static_assert twin , the " run both in compiler and runtime to
// check UB " discipline ) , then the runtime prints the compile
// report .
//
// the entry points ( the fuzz-header pattern : plain-call face +
// main-like funcs ) :
//   run_graph_user ( bool quiet_ = false )   -- the plain-call face
//   graph_user_main ( main_args_t )          -- the main-like face ,
//     the type-safe ( argc , argv ) twin ; a real main rides the
//     cmdline glue :   MJZ_MAIN ( graph_user_main )
// the battery rides the quiet plain face as the " graph_user " suite
// ( the user doubles as a smoke gate -- 0 when the pipeline holds ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_user_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_user_FILE_
#include "../alllib.hpp"
#include "cmdline.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns {

namespace graph_user_detail_ns {
using namespace mjz;

// the one instance the whole user rides ( every lib call spells it -- a
// version_t instance is the lib 's own ABI knob , see the report ) .
inline constexpr version_t pv{};

// ---- the hardcoded function ( the " ir " ) ------------------------------
//
//   block 0 ( entry )     t0 = a + b
//   block 1 ( loop head ) c  = phi ( c0 , t4 ) ; br c ? 2 : 5
//   block 2               t1 = t0 - c        ; br t1 ? 3 : 4
//   block 3               t2 = t1 * 3
//   block 4 ( latch )     t4 = t2 + c
//   block 5 ( exit )      return t0
//
//   a while loop with an if inside : reducible , one natural loop ,
//   the sccs { 0 } , { 1 2 3 4 } , { 5 } .
constexpr uintlen_t n_blocks = 6;
constexpr uintlen_t n_vars = 8;
// vars : 0=a 1=b 2=c0 3=t0 4=c 5=t1 6=t2 7=t4
constexpr uintlen_t v_a = 0, v_b = 1, v_c0 = 2, v_t0 = 3, v_c = 4;
constexpr uintlen_t v_t1 = 5, v_t2 = 6, v_t4 = 7;

constexpr std::initializer_list<uintlen_t> cfg_rows[n_blocks] = {
    {1},    // 0 entry
    {2, 5}, // 1 head : body or exit
    {3, 4}, // 2 the if
    {4},    // 3 the then arm falls to the latch
    {1},    // 4 latch : the back edge
    {},     // 5 exit
};

// the sites ( one row per block , in program order ) :
constexpr uintlen_t n_sites = 8;
// block b owns sites [ block_sites [ b ] . first , block_sites [ b ] . second )
constexpr std::pair<uintlen_t, uintlen_t> block_sites[n_blocks] = {
    {0, 1}, {1, 3}, {3, 5}, {5, 6}, {6, 7}, {7, 8}};
// what every site defines ( none_v when nothing )
constexpr uintlen_t none = mjz::graph_ns::opt_ns::none_v;
constexpr uintlen_t def_of_site[n_sites] = {v_t0, v_c,  none, v_t1,
                                            none, v_t2, v_t4, none};
// what every site reads
constexpr uintlen_t args_of_site[n_sites][3] = {
    {v_a, v_b, none},   // t0 = a + b
    {v_c0, v_t4, none}, // c = phi ( c0 , t4 )
    {v_c, none, none},  // br c
    {v_t0, v_c, none},  // t1 = t0 - c
    {v_t1, none, none}, // br t1
    {v_t1, none, none}, // t2 = t1 * 3
    {v_t2, v_c, none},  // t4 = t2 + c
    {v_t0, none, none}, // return t0
};
// the entry 's already-defined vars ( the parameters ) -- a sized
// range ( the kernel calls .size on it too ) .
constexpr uintlen_t entry_defs_arr[3] = {v_a, v_b, v_c0};

// ---- the pipeline ( constexpr -- the compiler runs it too ) -------------
struct backend_report_t {
  uintlen_t scc_count{};
  uintlen_t loop_count{};
  uintlen_t regs_needed{};
  uintlen_t n_spills{};
  bool ok{};
};

constexpr backend_report_t run_backend() {
  backend_report_t rep{};

  // the CSR + its inverse ( one call each -- no hand-rolled adjacency ) .
  const mjz::graph_ns::treversal_result_t<pv> cfg =
      mjz::graph_ns::make_basic_forest<pv>(cfg_rows);
  const auto preds = cfg.make_inv();

  // the immediate dominators ( the unreachable answer is -1 ) .
  const std::vector<uintlen_t> idoms =
      mjz::graph_ns::calculate_dominators_from_entry<pv>(0, cfg, preds);

  // the dominator forest + the dominance intervals ( dominates ( d , s )
  // as an integer containment test ) .
  const auto dom_forest =
      mjz::graph_ns::make_dominator_forest_given_dominators<pv>(idoms);
  const auto [dom_begin, dom_end] =
      mjz::graph_ns::calculate_dominance_intervals_given_dominators_and_forest<
          pv>(dom_forest, idoms);

  // the natural loops ( one row per header WITH a back edge -- the
  // count_zero_sized_headers = true face adds an empty placeholder row
  // per node so row index == node id ; the misnomer the catalog notes ) .
  const auto loops = mjz::graph_ns::
      calculate_natural_loops_with_header_given_dominance_intervals<pv>(
          dom_begin, dom_end, preds, false);

  // the scc analisis ( one call : the partition , the node -> scc map ,
  // the condensation DAG + the cyclic flags ) , then the condensation 's
  // waves = the emission plan ( the acyclic face over the DAG of
  // components ) . NOTE the first draft sorted the PARTITION forest --
  // the lib 's own assert tripped in the constexpr twin ( the rows are
  // member ids , not scc ids ; the cacon face owns the condensation ) .
  const auto scc_an =
      mjz::graph_ns::calculate_strongly_connected_components_cacon_analisis<pv>(
          cfg);
  const auto emission_waves =
      mjz::graph_ns::calculate_acyclic_graph_topological_sort_waves<pv>(
          scc_an.dag_of_sccs);

  // the liveness + the interference rows ( the opt family ) . the
  // liveness face wants a SIZED range-of-range ( succs_rows.size ) --
  // the C array of initializer lists above is not enough ( see the
  // report ) , so the rows go over as vectors .
  std::vector<std::vector<uintlen_t>> succs(cfg_rows, cfg_rows + n_blocks);
  std::vector<std::vector<uintlen_t>> site_args(n_sites);
  for (uintlen_t i = 0; i < n_sites; ++i)
    for (uintlen_t a : args_of_site[i])
      if (a != none)
        site_args[i].push_back(a);
  std::vector<uintlen_t> defs(def_of_site, def_of_site + n_sites);
  std::vector<char> skip(n_sites, 0);
  const auto liv = mjz::graph_ns::opt_ns::calculate_block_liveness<pv>(
      succs, block_sites, site_args, defs, skip, n_vars, 64);
  std::vector<uintlen_t> entry_defs(entry_defs_arr, entry_defs_arr + 3);
  const auto interference =
      mjz::graph_ns::opt_ns::calculate_interference_rows<pv>(
          block_sites, site_args, defs, skip, liv, n_vars, 0, entry_defs);

  // the greedy coloring over the interference rows = the register homes .
  const auto [homes, color_count] =
      mjz::graph_ns::color_graph_greedy<pv>(interference);

  rep.scc_count = scc_an.dag_of_sccs.node_count();
  rep.loop_count = loops.node_count();
  rep.regs_needed = color_count;
  constexpr uintlen_t register_budget = 4;
  rep.n_spills =
      color_count > register_budget ? color_count - register_budget : 0;

  // the user 's own verdict : the shape checks ( hand-verified on the
  // ir above -- the compiler re-runs them every build ) .
  rep.ok = idoms.size() == n_blocks && idoms[0] == 0 && idoms[1] == 0 &&
           idoms[2] == 1 && idoms[3] == 2 && idoms[4] == 2 && idoms[5] == 1 &&
           rep.scc_count == 3 && rep.loop_count == 1 &&
           liv.live_in[5].size() == n_vars && liv.live_in[5][v_t0] == 1 &&
           liv.live_in[5][v_b] == 0 && liv.live_in[1][v_t0] == 1 &&
           liv.live_in[1][v_c0] == 1 && liv.live_in[1][v_t4] == 1 &&
           liv.live_in[1][v_c] == 0 && homes.size() == n_vars &&
           color_count >= 2 && color_count <= n_vars;
  return rep;
}

static_assert(run_backend().ok, " the graph-lib user pipeline must hold ");
static_assert(run_backend().scc_count == 3, " { 0 } { 1 2 3 4 } { 5 } ");
static_assert(run_backend().loop_count == 1, " the while loop 's header row ");

} // namespace graph_user_detail_ns

// the plain-call face : runs the backend ( the compiler already ran it
// -- the static_assert twin inside the detail namespace ) and prints
// the compile report ; 0 when the pipeline holds .
inline int run_graph_user(bool quiet_ = false) {
  const graph_user_detail_ns::backend_report_t rep =
      graph_user_detail_ns::run_backend();
  if (!quiet_) {
    std::printf("graph_user : the tiny backend over one hardcoded function\n");
    std::printf("  sccs            : %llu\n",
                (unsigned long long)rep.scc_count);
    std::printf("  natural loops   : %llu\n",
                (unsigned long long)rep.loop_count);
    std::printf("  registers needed : %llu ( budget 4 )\n",
                (unsigned long long)rep.regs_needed);
    std::printf("  spills          : %llu\n", (unsigned long long)rep.n_spills);
    std::printf("  pipeline verdict: %s\n", rep.ok ? "ok" : "FAILED");
  }
  return rep.ok ? 0 : 1;
}

// the main-like face ( the type-safe ( argc , argv ) twin the cmdline
// glue rides :   MJZ_MAIN ( graph_user_main )   generates the real
// main ) . the only knob is --quiet ; everything else is the demo 's
// own .
inline int graph_user_main(const ::mjz::cmdline_ns::main_args_t &args) {
  bool quiet = false;
  for (std::string_view tok : args)
    if (tok == "--quiet")
      quiet = true;
  return run_graph_user(quiet);
}

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_user_FILE_
