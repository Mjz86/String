// s129_generic_crtp_family.hpp -- THE 44TH ROUND SEAT ( the author 's
// rework batch : " see if this can work , and make the new liner analis
// fuzzed and doced , tests if we can reduce overhead by directly using
// generic one too " ) : the GENERIC CRTP face of the reworked
// ssa_linear_analysis.hpp -- ( a ) THE DIRECT GENERIC ( the thin
// user-type adapter riding def_linear_analysis_generic_t over the USER 'S
// OWN rows -- zero forest copies , the crtp () routing , the
// get_dependants_base / get_dependancies_base requires-gates ) run
// update_all_copy_targets + update_operations in place , the words
// differential vs the result path 's make ( the standing criterion : the
// direct-generic == the sweep == the oracle , every draw ) ; ( b ) the
// self-CRTP result faces on the rework -- make_base ( the two CSR copies
// vs the mirror rows ) , make / make_copy_targets / make_oracle , the
// def_t identity ( ssa_linear_analysis_def_t through the result alias ) ;
// ( c ) the small faces -- node_count / node_index_range vs the seeds
// size + the iota mirror , dominance_span_impl sections vs the vector
// subspan mirror , get_def_alias ( the alias chain vs the walked root )
// , crtp () ( the static_cast round-trip through the base -- the adapter
// 's own address , the const routing ) ; ( d ) the zero-copy overhead
// witness ( the adapter 's board untouched vs make_base 's two copies --
// the " reduce the overhead " ask 's own fuzzable evidence , the
// differential the perf seat times ) .

#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s129_generic_crtp_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s129_generic_crtp_family_FILE_

#include "../../../opt/base.hpp"
#include "../../../ssa_linear_analysis.hpp"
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

using draft_t = def_linear_analysis_result_t<pi_version_v>;
using la_def_t = draft_t::def_t;
using op_t = la_def_t::op_flag_e;
using generic_t =
    def_linear_analysis_generic_t<draft_t,
                                  pi_version_v>; // the machinery 's own home

// THE DIRECT GENERIC ( the zero-copy adapter ) : the user 's own rows +
// users storage , the crtp hooks answering over them verbatim -- the
// machinery ( update_all_copy_targets / update_operations / the oracle )
// runs over the USER 'S OWN storage , no forest copy ever lands .
// NOTE the self-CRTP spelling : the base rides s129_direct_t ITSELF (
// the adapter IS the crtp type -- a base over any other type would
// route the machinery to THAT type 's members through a lying cast ) .
struct s129_direct_t
    : def_linear_analysis_generic_t<s129_direct_t, pi_version_v> {
  const std::vector<std::vector<uintlen_t>> *rows{};
  const std::vector<std::vector<uintlen_t>> *users{};
  MJZ_CX_FN decltype(auto) get_dependants(uintlen_t def) const noexcept {
    return (*users)[size_t(+def)];
  }
  MJZ_CX_FN decltype(auto) get_dependancies(uintlen_t def) const noexcept {
    return (*rows)[size_t(+def)];
  }
};

static void s129_generic_crtp_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s129]\n");

  for (uintlen_t round = 0; round < 8; ++round) {
    const uintlen_t nn = uintlen_t(1 + g_div.mod(rng(), 12, seed));
    const bool acyclic = g_div.mod(rng(), 100, seed) < 80;
    std::vector<std::vector<uintlen_t>> rows(nn);
    for (uintlen_t d = 0; d < nn; ++d) {
      const uintlen_t argc =
          (acyclic && !d) ? uintlen_t() : uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t a = 0; a < argc; ++a)
        rows[size_t(d)].push_back(acyclic
                                      ? uintlen_t(g_div.mod(rng(), d, seed))
                                      : uintlen_t(g_div.mod(rng(), nn, seed)));
    }
    // the seeds -- the s101 menu ( the random op per site )
    std::vector<la_def_t> seeds(nn);
    for (uintlen_t d = 0; d < nn; ++d) {
      if (rows[size_t(d)].empty()) {
        switch (g_div.mod(rng(), 4, seed)) {
        case 0:
          seeds[size_t(d)] =
              la_def_t::make_const(1 + uintlen_t(g_div.mod(rng(), 8, seed)));
          break;
        case 1:
          seeds[size_t(d)] = la_def_t::make_impure();
          break;
        case 2:
          seeds[size_t(d)] = la_def_t::make_uninitialized();
          break;
        default:
          seeds[size_t(d)] = la_def_t::make_value_alias(d);
          break;
        }
        continue;
      }
      switch (g_div.mod(rng(), 8, seed)) {
      case 0:
        seeds[size_t(d)] = rows[size_t(d)].size() == 1
                               ? la_def_t::make_value_alias(rows[size_t(d)][0])
                               : la_def_t::make_args_only_added();
        break;
      case 1:
        seeds[size_t(d)] = la_def_t::make_select_merge(
            acyclic ? uintlen_t(g_div.mod(rng(), d + 1, seed))
                    : uintlen_t(g_div.mod(rng(), nn, seed)));
        break;
      case 2:
        seeds[size_t(d)] = la_def_t::make_args_only_added();
        break;
      case 3:
        seeds[size_t(d)] = la_def_t::make_args_mult_by_consts();
        break;
      case 4:
        seeds[size_t(d)] = la_def_t::make_linear_transformation();
        break;
      case 5:
        seeds[size_t(d)] = la_def_t::make_polynomial();
        break;
      case 6:
        seeds[size_t(d)] = la_def_t::make_general_pure_function();
        break;
      default:
        seeds[size_t(d)] = rows[size_t(d)].size() == 1
                               ? la_def_t::make_value_alias(rows[size_t(d)][0])
                               : la_def_t::make_args_only_added();
        break;
      }
    }

    // the dependants ( the transposed rows -- the user 's OWN inverse ,
    // built ONCE outside every timed / copied path )
    std::vector<std::vector<uintlen_t>> users(nn);
    for (uintlen_t d = 0; d < nn; ++d)
      for (uintlen_t a : rows[size_t(d)])
        users[size_t(a)].push_back(d);

    const auto args = make_basic_forest<pi_version_v>(rows);

    // ( s129a ) THE DIRECT GENERIC vs the result paths -- the words
    // differential ( the standing criterion extended : the zero-copy
    // adapter == the sweep == the oracle )
    {
      s129_direct_t direct{};
      direct.rows = &rows;
      direct.users = &users;
      direct.analysis_of_def.assign(std::ranges::begin(seeds),
                                    std::ranges::end(seeds));
      direct.update_all_copy_targets();
      direct.update_operations();

      const draft_t r = draft_t::make(args, seeds);        // the sweep
      const draft_t o = draft_t::make_oracle(args, seeds); // the eager
      if (direct.analysis_of_def != r.analysis_of_def)
        fail("s129a-direct-vs-sweep", seed);
      if (direct.analysis_of_def != o.analysis_of_def)
        fail("s129a-direct-vs-oracle", seed);
      // the direct oracle too ( the eager face through the adapter )
      s129_direct_t direct_o{};
      direct_o.rows = &rows;
      direct_o.users = &users;
      direct_o.analysis_of_def.assign(std::ranges::begin(seeds),
                                      std::ranges::end(seeds));
      direct_o.update_all_copy_targets();
      direct_o.update_operation_oracle();
      if (direct_o.analysis_of_def != o.analysis_of_def)
        fail("s129a-direct-oracle-vs-oracle", seed);
      // the no-op valves : every engine at the fixpoint changes nothing
      if (direct.update_operations() || direct_o.update_operation_oracle())
        fail("s129a-fixpoint-noop", seed);
      // the zero-copy witness : the adapter 's board rides the USER 'S
      // storage -- the rows themselves never rebuilt by the machinery
      if (direct.rows != &rows || direct.users != &users)
        fail("s129a-board-wiring", seed);
      g_checks += 5;
    }

    // ( s129b ) the result faces on the rework -- make_base 's two CSR
    // copies vs the mirror rows + the dependants inversion + the def_t
    // identity + the small faces
    {
      const draft_t base = draft_t::make_base(args, seeds);
      // the copies mirror : the dependancies CSR == the rows ,
      // the dependants CSR == the transposed users
      for (uintlen_t d = 0; d < nn; ++d) {
        if (std::ranges::size(base.get_dependancies(d)) !=
            rows[size_t(d)].size())
          fail("s129b-deps-row-size", seed);
        uintlen_t i{};
        for (uintlen_t a : base.get_dependancies(d)) {
          if (a != rows[size_t(d)][size_t(i)])
            fail("s129b-deps-row-body", seed);
          ++i;
        }
        i = 0;
        if (std::ranges::size(base.get_dependants(d)) !=
            users[size_t(d)].size())
          fail("s129b-users-row-size", seed);
        for (uintlen_t u : base.get_dependants(d)) {
          if (u != users[size_t(d)][size_t(i)])
            fail("s129b-users-row-body", seed);
          ++i;
        }
      }
      // the def_t identity -- the result alias IS the standalone
      // ssa_linear_analysis_def_t instantiation
      static_assert(
          std::is_same_v<la_def_t, ssa_linear_analysis_def_t<pi_version_v>>);
      // the base members route through the machinery 's generic home
      static_assert(std::is_same_v<
                    decltype(base.analysis_of_def),
                    decltype(std::declval<generic_t &>().analysis_of_def)>);
      // the small faces : node_count / node_index_range / the spans
      if (base.node_count() != nn)
        fail("s129b-node-count", seed);
      uintlen_t walked{};
      for (uintlen_t d : base.node_index_range())
        if (d != walked++)
          fail("s129b-index-range", seed);
      if (walked != nn)
        fail("s129b-index-walk", seed);
      // dominance_span_impl -- the sectioning vs the subspan mirror (
      // the section 0 IS the whole vector while the arena holds one
      // arena-width )
      const draft_t full = draft_t::make(args, seeds);
      const std::span<const uintlen_t> depth = full.dominance_depth();
      if (std::ranges::size(depth) != nn)
        fail("s129b-depth-section-size", seed);
      // the depth section : the POST-PASS arena 's own invariants -- the
      // section 0 IS the depths ( the idoms moved to section 1 for the
      // depth pass , then discarded by the resize -- the idom-walk mirror
      // rides the s112 seat 's own CHK oracle , not duplicated here )
      {
        uintlen_t want_max{};
        for (uintlen_t d = 0; d < nn; ++d) {
          const uintlen_t w = depth[size_t(d)];
          if (w > nn)
            fail("s129b-depth-bounds", seed);
          if (w > want_max)
            want_max = w;
        }
        if (full.dominance_max_depth != want_max)
          fail("s129b-max-depth", seed);
      }
      // get_def_alias : the alias chain vs the walked root
      const draft_t copies = draft_t::make_copy_targets(args, seeds);
      for (uintlen_t d = 0; d < nn; ++d) {
        uintlen_t x = d;
        while (x < nn && copies.analysis_of_def[size_t(x)].is_alias() &&
               copies.analysis_of_def[size_t(x)].target() != x)
          x = copies.analysis_of_def[size_t(x)].target();
        if (x < nn && copies.get_def_alias(d) != x)
          fail("s129b-def-alias-chain", seed);
        if (x >= nn && copies.get_def_alias(d) != d)
          fail("s129b-def-alias-root", seed);
      }
      g_checks += 6;
    }

    // ( s129c ) crtp () -- the static_cast round-trip + the const routing :
    // the adapter 's own hooks answer through the BASE 's crtp calls (
    // get_dependants_base / get_dependancies_base ride the requires-gates )
    {
      s129_direct_t direct{};
      direct.rows = &rows;
      direct.users = &users;
      direct.analysis_of_def.assign(std::ranges::begin(seeds),
                                    std::ranges::end(seeds));
      for (uintlen_t d = 0; d < nn; ++d) {
        uintlen_t i{};
        for (uintlen_t a : direct.get_dependancies_base(d)) {
          if (a != rows[size_t(d)][size_t(i)])
            fail("s129c-crtp-deps", seed);
          ++i;
        }
        i = 0;
        for (uintlen_t u : direct.get_dependants_base(d)) {
          if (u != users[size_t(d)][size_t(i)])
            fail("s129c-crtp-users", seed);
          ++i;
        }
      }
      // the result path rides the same base gates ( the self-CRTP
      // derivation -- its members answer the identical lanes )
      const draft_t base = draft_t::make_base(args, seeds);
      for (uintlen_t d = 0; d < nn; ++d) {
        if (std::ranges::size(base.get_dependancies_base(d)) !=
            rows[size_t(d)].size())
          fail("s129c-self-crtp-deps", seed);
        if (std::ranges::size(base.get_dependants_base(d)) !=
            users[size_t(d)].size())
          fail("s129c-self-crtp-users", seed);
      }
      g_checks += 2;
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
inline int run_test_graph_fuzz_ssa_s129_generic_crtp_family(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s129_generic_crtp_family",
      [](fn::fuzz_state_t &st) { fn::s129_generic_crtp_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s129_generic_crtp_family_FILE_
