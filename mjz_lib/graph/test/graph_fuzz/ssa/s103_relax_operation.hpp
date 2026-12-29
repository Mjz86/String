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

// the s103 round of the graph fuzz campaign : THE RELAX OPERATION PASS (
// def_linear_analysis_result_t :: relax_operation_pass -- the adf4f60 ask :
// " the relax op pass has no documentaion entry , no fuzz " ) . THE MODEL :
// the compiler 's own two-phase discipline drawn raw -- ( 1 ) the compile-time
// probe cut : the eager words over the drawn DAG answer each def 's base (
// the mul-like kind re-cut by the args ' constness -- BOTH-NONCONST ? poly
// else mult , the author 's own probe rule ) ; ( 2 ) the mid-flight fold :
// some seeds re-cut to const ( the constants that EMERGE after the probe )
// -- the sweep 's own-label then PINS the stale-high words ( join ( seed ,
// args ) with the seed the phase-1 class : the mul seeded poly keeps saying
// poly even after an arg turned constlike ) . THE PASS under test runs its
// own slot -- the re-deriving callback ( the def 's base joined with the
// args ' CURRENT words ) , the spin to quiet ( the cascade : a user 's
// re-derivation reads the relaxed arg ) . THE ORACLE : the same
// re-derivation iterated independently ( the Jacobi batch sweep to the
// fixpoint ) -- the pass 's sequential in-place order must land the identical
// words . THE CONTRACT ( the 5529d91 rider : the options lattice EXCLUDES the
// impure bit -- the pass may never relax INTO the unreducible class , the
// mask now structural in the kernel ) : the per-def checks -- the targets
// unchanged ( the relax touches the op alone ) , the full-lattice monotone
// shrink ( full ( post ) subset-of full ( pre ) ) , the idempotence valve (
// the quiet draft answers 0 ) , the unreducible barrier ( a relaxed word
// never lands impure / constlike / alias -- the options mask holds it ) ,
// the no-op at the fixpoint + THE SWEEP 's own criterion ( make == make_oracle
// on the same seeds , the standing s101 discipline ) . THE MOTIVATING SHAPE
// pinned : the mul-like def with a const arg emerging post-probe relaxes
// poly -> mult ( z = x * y with y constlike is only multiplicative ) -- the
// compiler 's affine license reads exactly that demotion .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s103_relax_operation_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s103_relax_operation_FILE_

#include "../../../ssa_linear_analysis.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using draft_t = def_linear_analysis_result_t<version_t{}>;
using la_def_t = draft_t::def_t;

// the 5529d91 rider verbatim : the options lattice never offers the
// impure/constlike class ( the closure of { IMP } -- the alias bit rides the
// same closure ) -- a relaxation into the unreducible family is structurally
// refused , not just asserted-away
static constexpr uint8_t s103_relax_allows_ = uint8_t(~la_def_t::full_lattice(
    la_def_t::make_lattice(la_def_t::impure_or_constlike_op)));

// the base kinds : the per-op seed classes of the minijz front-end drawn raw
// ( add / sub -> SUM , neg -> MULT ( the -1 scale , the author 's own
// comment ) , mul -> the constness cut , phi -> SEL , div / mod / bool ->
// PURE ) -- the relax re-derivation mirrors them exactly
static uintlen_t s103_draw_kind_(std::mt19937_64 &rng) {
  switch (rng() % 5) {
  case 0:
    return 0; // add-like
  case 1:
    return 1; // mul-like ( the constness cut )
  case 2:
    return 2; // neg-like
  case 3:
    return 3; // select-like
  default:
    return 4; // pure-like
  }
}

static void s103_relax_operation(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  uint64_t seat_fires{};
  std::printf("  [s103]\n");
  for (uintlen_t round = 0; round < 12; ++round) {
    const uintlen_t n = 1 + uintlen_t(rng() % 16);
    // the DAG-ish rows : the args mostly earlier ( the topological cascade )
    // , a fifth sprinkled anywhere ( the cyclic stress -- the spin 's food )
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t d = 0; d < n; ++d) {
      const bool leaf = 0 == d || 0 == (rng() % 5);
      if (leaf)
        continue;
      const uintlen_t argc = 1 + uintlen_t(rng() % 3);
      for (uintlen_t a = 0; a < argc; ++a)
        rows[size_t(d)].push_back((rng() % 100) < 80 ? uintlen_t(rng() % d)
                                                     : uintlen_t(rng() % n));
    }
    std::vector<uintlen_t> kind(n);
    for (uintlen_t d{}; d < n; ++d)
      kind[size_t(d)] =
          rows[size_t(d)].empty() ? uintlen_t(-1) : s103_draw_kind_(rng);
    // the base class of a def given the words it reads ( the mul re-cut by
    // the args ' constness -- the probe 's BOTH-NONCONST rule )
    const auto base_of =
        [&](uintlen_t d,
            const std::vector<la_def_t> &ws) noexcept -> la_def_t::op_flag_e {
      switch (kind[size_t(d)]) {
      case 0:
        return la_def_t::args_only_added_op;
      case 1: {
        bool const_side = false;
        for (uintlen_t a : rows[size_t(d)])
          const_side = const_side || ws[size_t(a)].is_constlike() ||
                       ws[size_t(a)].is_uninitialized();
        return const_side ? la_def_t::args_mult_by_consts_op
                          : la_def_t::polynomial_op;
      }
      case 2:
        return la_def_t::args_mult_by_consts_op;
      case 3:
        return la_def_t::select_merge_op;
      default:
        return la_def_t::general_pure_function_op;
      }
    };
    // ( 1 ) the compile-time probe : the eager phase-1 words ( the def 's
    // base joined with the args ' phase-1 words , iterated -- the cyclic
    // sprinkles need the fixpoint )
    std::vector<la_def_t> phase1(n);
    for (uintlen_t d{}; d < n; ++d) {
      if (kind[size_t(d)] == uintlen_t(-1)) {
        switch (rng() % 5) {
        case 0:
          phase1[size_t(d)] = la_def_t::make_const(1 + rng() % 8);
          break;
        case 1:
        case 2:
        case 3:
          phase1[size_t(d)] = la_def_t::make_impure();
          break;
        default:
          phase1[size_t(d)] = la_def_t::make_uninitialized();
          break;
        }
      }
    }
    for (uintlen_t it{}; it < 8 * n + 8; ++it) {
      bool changed = false;
      const std::vector<la_def_t> cur = phase1;
      for (uintlen_t d{}; d < n; ++d) {
        if (kind[size_t(d)] == uintlen_t(-1))
          continue;
        la_def_t::op_flag_e t = base_of(d, cur);
        for (uintlen_t a : rows[size_t(d)])
          t = la_def_t::join_op(t, cur[size_t(a)].op());
        if (t != cur[size_t(d)].op()) {
          phase1[size_t(d)].set_op(t);
          changed = true;
        }
      }
      if (!changed)
        break;
    }
    // the seeds : the phase-1 eager words ( the compile-time cut -- the
    // stale-high source ) , a third INFLATED pure ( the conservative
    // over-approximation the sweep can never lower ) , the leaves kept
    std::vector<la_def_t> seeds(n);
    for (uintlen_t d{}; d < n; ++d) {
      if (kind[size_t(d)] == uintlen_t(-1)) {
        seeds[size_t(d)] = phase1[size_t(d)];
        continue;
      }
      seeds[size_t(d)] =
          la_def_t::make_def(la_def_t::invalid_target, phase1[size_t(d)].op());
      if ((rng() % 3) == 0)
        seeds[size_t(d)] = la_def_t::make_general_pure_function();
    }
    // ( 2 ) the mid-flight fold : a third of the defs re-seeded const ( the
    // constants that emerged after the probe -- the compiler 's own
    // rounds )
    for (uintlen_t d{}; d < n; ++d)
      if ((rng() % 3) == 0)
        seeds[size_t(d)] = la_def_t::make_const(1 + rng() % 8);
    // the sweep : the words over the folded seeds ( the stale-high ones
    // pinned by their own phase-1 labels )
    const auto args = make_basic_forest<version_t{}>(rows);
    const draft_t sweep = draft_t::make(args, seeds);
    // THE STANDING CRITERION : the sweep faces agree on the same seeds
    if (draft_t::make_oracle(args, seeds).analysis_of_def !=
        sweep.analysis_of_def)
      fail("s103-sweep-eager-fixpoint-same", seed);
    // THE PASS : the re-deriving callback , the spin to quiet
    draft_t draft = sweep;
    const std::vector<la_def_t> pre = draft.analysis_of_def;
    uintlen_t fires{};
    for (uintlen_t spin{};; ++spin) {
      const uintlen_t got = draft.relax_operation_pass(
          [&](uintlen_t d, la_def_t &w, uint8_t options) noexcept {
            la_def_t::op_flag_e t = base_of(d, draft.analysis_of_def);
            for (uintlen_t a : rows[size_t(d)])
              t = la_def_t::join_op(t, draft.analysis_of_def[size_t(a)].op());
            if (uint8_t(uint8_t(1) << uintlen_t(t)) & options)
              w.set_op(t);
          });
      fires += got;
      seat_fires += got;
      if (!got || spin >= 8 * n + 8)
        break;
    }
    // THE ORACLE : the same re-derivation , the Jacobi batch to the
    // fixpoint -- the sequential in-place pass must land the identical
    // words ( the cascade order never matters on the monotone descent )
    std::vector<la_def_t> oracle = pre;
    for (uintlen_t it{}; it < 8 * n + 8; ++it) {
      bool changed = false;
      const std::vector<la_def_t> cur = oracle;
      for (uintlen_t d{}; d < n; ++d) {
        if (cur[size_t(d)].is_unreducible_or_alias())
          continue; // the pass 's own skip
        la_def_t::op_flag_e t = base_of(d, cur);
        for (uintlen_t a : rows[size_t(d)])
          t = la_def_t::join_op(t, cur[size_t(a)].op());
        const uint8_t options =
            uint8_t(cur[size_t(d)].get_full_lattice() &
                    ~cur[size_t(d)].get_lattice() & s103_relax_allows_);
        if ((uint8_t(uint8_t(1) << uintlen_t(t)) & options) &&
            t != cur[size_t(d)].op()) {
          oracle[size_t(d)].set_op(t);
          changed = true;
        }
      }
      if (!changed)
        break;
    }
    if (oracle != draft.analysis_of_def)
      fail("s103-relax-vs-oracle", seed);
    // the per-def contract checks
    uintlen_t changed_defs{};
    for (uintlen_t d{}; d < n; ++d) {
      const la_def_t &w = draft.analysis_of_def[size_t(d)];
      changed_defs += uintlen_t(pre[size_t(d)] != w);
      if (pre[size_t(d)].target() != w.target())
        fail("s103-target-unchanged", seed);
      if ((pre[size_t(d)].get_full_lattice() | w.get_full_lattice()) !=
          pre[size_t(d)].get_full_lattice())
        fail("s103-lattice-monotone-shrink", seed);
      if (pre[size_t(d)].is_unreducible_or_alias() !=
          w.is_unreducible_or_alias())
        fail("s103-unreducible-barrier", seed);
    }
    if (changed_defs > fires)
      fail("s103-count", seed);
    // the idempotence valve : the quiet draft answers 0
    if (draft.relax_operation_pass(
            [&](uintlen_t, la_def_t &, uint8_t) noexcept {}))
      fail("s103-idempotence", seed);
    // THE MOTIVATING SHAPE , pinned : a mul-like def whose args were all
    // nonconst at the probe , one turned constlike by the fold , the rest
    // constlike / affine now -- the word must sit INSIDE the affine family
    // ( the poly demoted -- " only multiplicitive " ) . a poly / pure
    // sibling keeps the word high LEGITIMATELY ( x * ( y * z ) IS poly )
    // -- the pin skips those draws . THE 424243272738 FIND ( the f0e7958
    // coverage run 's own catch ) : the TERMINAL words ( the uninit / the
    // impure / the constlike -- the honest conservative class , the author 's
    // own b3d4068 ruling ) r ALSO exempt -- the aggregate drew the motivating
    // shape whose word legitimately answers the UNINIT ( the
    // const-with-impure-dependence terminal , the Jacobi oracle agreeing ) :
    // the pin once fired on any non-affine word , it now fires only on LIVE
    // non-affine words .
    for (uintlen_t d{}; d < n; ++d) {
      if (1 != kind[size_t(d)])
        continue;
      bool nonconst_probe = true;
      bool const_now = false;
      bool others_ok = true;
      for (uintlen_t a : rows[size_t(d)]) {
        nonconst_probe = nonconst_probe && !phase1[size_t(a)].is_constlike() &&
                         !phase1[size_t(a)].is_uninitialized();
        const_now =
            const_now || draft.analysis_of_def[size_t(a)].is_constlike();
        others_ok =
            others_ok && (draft.analysis_of_def[size_t(a)].is_constlike() ||
                          draft.analysis_of_def[size_t(a)].is_uninitialized() ||
                          draft.analysis_of_def[size_t(a)].is_affine());
      }
      // the terminal words ( uninit / impure / constlike ) r the honest
      // conservative class , never a demotion miss -- the 424243272738 find
      if (nonconst_probe && const_now && others_ok &&
          !draft.analysis_of_def[size_t(d)].is_affine() &&
          !draft.analysis_of_def[size_t(d)].is_unreducible())
        fail("s103-motivating-mul-demoted", seed);
    }
    // the check accounting ( the harness 's own ledger ) : the oracle
    // differential + the per-def contract checks + the criterion valve
    g_checks += 1 + 4 * uint64_t(n) + uint64_t(n);
  }
  g_checks += seat_fires;
  std::printf("    the relax pass fired %llu times\n",
              (unsigned long long)seat_fires);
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
inline int run_test_graph_fuzz_ssa_s103_relax_operation(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s103_relax_operation",
      [](fn::fuzz_state_t &st) { fn::s103_relax_operation(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s103_relax_operation_FILE_
