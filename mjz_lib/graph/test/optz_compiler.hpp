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
// optz_compiler.hpp -- THE SIMPLE OPTIMIZATION COMPILER ( the author 's ask :
// " make a simple optimization compiler to use this in , combine it with DCE
// algebra simplification ( it already does copytprop ) and const fold " , the
// header-in-tests rider ; THE adf4f60 ROUND : the relax ask -- " the relax op
// pass has no documentaion entry , no fuzz , and u dint use it at all " + "
// i think b did well , tho , i would kinda like more of the optimizations
// being used too " ) . ssa_linear_analysis IS the engine : the copyprop rides
// the analysis 's own update_all_copy_targets ( the alias words ' collapsed
// targets ) , THE RELAX OPERATION PASS now rides its own slot ( between the
// operation update and the copy-target adoption ) -- the stale-high words
// ( the compile-time probe cut the mul seeds BOTH-NONCONST ? poly , an arg
// folded to constlike since ) re-derive their exact class , the motivating
// z = x * y relaxes poly -> mult when y turns constlike , THE AFFINE LICENSE
// WIDENS ( the reassociation stack + the offset comparisons read it -- a
// word the relax demoted is a word the algebra may now look through ) , the
// report 's histogram tightens . the agent_b catalog ( the opt_comp silver ,
// the round 's highest elimination rate ) IS the algebraic peephole now :
// the base identities + the deep idioms ( x%1 , 0/x , 0%x , x/-1 , x%-1 ,
// 0-x , x*-1 , x/-1 the neg rewrites , x&&0 , x||1 , the bool-origin
// double-not , the offset comparisons over the linear forms , the trivial-phi
// joins ) + THE LINEAR-FORM REASSOCIATION ( the affine stack : (x+1)+1 ->
// x+2 , (x*2)*3 -> x*6 , (x+1)-1 -> x the collapse , the const residue
// (x-x)*3 -> 0 -- the saturation-guarded __int128 coeffs , the strict
// cost-decrease rule the termination proof ) -- the synthesized words
// ( mk_add / mk_mul / mk_neg / mk_const ) append to the def graph , the next
// sweep re-classifies them . the pipeline : the minijz front-end ( the
// include ) builds the CFG + the SSA def graph , then THE ROUNDS : ( 1 ) the
// analysis sweep ; ( 1.5 ) THE RELAX PASS ( its own spin to quiet ) ; ( 2 )
// the copyprop adoption ( the alias words ) ; ( 3 ) the const fold ( the
// gray/black value walk , the interpreter 's own semantics -- div-by-zero
// folds to the guard 's 0 ) ; ( 4 ) the algebraic peephole FIRST ( the cheap
// idioms keep their own ledger credit ) ; ( 5 ) the linear-form
// reassociation ( the affine license ) ; the folded + redirected defs
// re-seed + the sweep repeats until quiet ( the last round fired nothing ,
// the 12-round cap ) ; then DCE -- the mark-sweep with the roots = the print
// sites + the cond sites + EVERY input def ( the input ( ) consumption order
// is observable -- a dead input is still consumed , as its temp ) ; then THE
// OPTIMIZED PROGRAM : the rebuilt CFG ( the dead assigns dropped , the live
// inputs as temp assigns at their home block 's head , the phis read back
// as the source vars , everything else inlined ) + THE DIFFERENTIAL ( the
// interpreted original == the interpreted optimized , every print site ,
// every sample ) + the report ( the stats + the per-pass ledgers + the relax
// ledger + the live words ' histogram -- the " how useful each functionality
// is " answer , measured ) . the driver : any TU includes this header +
// calls run_optz_compiler_test ( ) ( 0 on pass ) ; run_optz_compiler_fuzz (
// draws , seed ) the fuzz face ; run_optz_main ( argc , argv ) the CLI face .
#ifndef MJZ_SRC_GRAPH_TEST_optz_compiler_FILE_
#define MJZ_SRC_GRAPH_TEST_optz_compiler_FILE_
#include "minijz_compiler.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns {

// ------------------------------------------------------------- the ledgers

struct optz_stats_t {
  // the program shape
  uintlen_t defs{}; // the entry defs ( before the engine 's own mks )
  uintlen_t live{}; // the survivors ( the engine 's mks included )
  uintlen_t dead_defs{};
  uintlen_t dead_assigns{};
  uintlen_t rounds{};
  uintlen_t sweeps{}; // the make ( ) calls ( the analysis 's own work )
  uintlen_t mks{};    // the reassociation 's synthesized words
  uintlen_t ops_before{};
  uintlen_t ops_after{};
  uintlen_t last_round_fires{}; // the fixpoint witness ( 0 at quiet )
  // the pass ledgers
  uintlen_t folds{};        // the value-fold hits ( non-literal defs )
  uintlen_t copies{};       // the alias adoptions ( the analysis 's copyprop )
  uintlen_t algebraic{};    // the peephole redirects + folds ( the blanket )
  uintlen_t trivial_phis{}; // the phi joins collapsed
  uintlen_t relaxed{};      // THE RELAX PASS 's demoted words ( unique defs )
  uintlen_t const_cond_phis{}; // the constant-predicate phi joins ( 0eae758 )
  // the identity breakdown
  uintlen_t add_zero{}, mul_one{}, mul_zero{}, sub_zero{}, sub_self{},
      div_one{}, mod_one{}, neg_neg{}, cmp_self{};
  // the theme idioms ( the agent_b catalog )
  uintlen_t zero_sub{}, mul_neg_one{}, div_neg_one{}, mod_neg_one{},
      div_zero_lhs{}, mod_zero_lhs{}, land_zero{}, lor_one{}, double_not{},
      cmp_offset{};
  // the affine reassociation stack ( the linear forms )
  uintlen_t affine_collapse{}, affine_const{}, reassoc_add{}, reassoc_mul{},
      reassoc_lin{};
  // the analysis-use ledger ( the " how useful " answer )
  uintlen_t constlike_candidates{}; // the sweep 's own constlike discoveries
  uintlen_t alias_words{};          // the sweep 's own alias words
  uintlen_t word_histogram[8]{};    // the final words over the live defs
  uintlen_t sum() const noexcept {
    return add_zero + sub_zero + sub_self + mul_one + mul_zero + div_one +
           mod_one + neg_neg + cmp_self + zero_sub + mul_neg_one + div_neg_one +
           mod_neg_one + div_zero_lhs + mod_zero_lhs + land_zero + lor_one +
           double_not + cmp_offset + affine_collapse + affine_const +
           reassoc_add + reassoc_mul + reassoc_lin + trivial_phis + copies +
           const_cond_phis;
  }
};

// ------------------------------------------------------------- the optimizer

struct optz_t {
  const compiled_t *c{};
  def_graph_t *dg{};
  std::vector<la_def_t> words{};       // the last sweep 's words ( post-relax )
  std::vector<uintlen_t> repl{};       // def -> the redirect ( self = none )
  std::vector<uint8_t> has_const{};    // def -> folded ?
  std::vector<int64_t> const_of{};     // def -> the folded value
  std::vector<uint8_t> live{};         // the DCE verdict
  std::vector<uint8_t> phi_carrier{};  // the surviving phis ' runtime vars
  std::vector<uint8_t> relaxed_seen{}; // the relax ledger 's uniqueness mask
  std::vector<std::string> temp_of{};  // def -> the input temp 's name
  std::vector<std::string>
      phi_temp_of{}; // a surviving phi -> its materialization temp
  std::vector<std::string>
      assign_temp_of{}; // an emitted assign -> its own SSA temp
  // the linear-form machinery ( per round )
  std::vector<uint8_t> lstate{}; // 0 unknown , 1 visiting , 2 done
  struct lin_t {
    std::vector<std::pair<uintlen_t, int64_t>> terms{}; // sorted by base
    int64_t c{};
    bool same_terms(const lin_t &o) const noexcept {
      if (terms.size() != o.terms.size())
        return false;
      for (uintlen_t i{}; i < terms.size(); ++i)
        if (terms[i].first != o.terms[i].first ||
            terms[i].second != o.terms[i].second)
          return false;
      return true;
    }
  };
  std::vector<lin_t> lins{};
  std::vector<uint8_t> lhas{}; // the round 's lin validity
  optz_stats_t st{};

  uintlen_t resolve(uintlen_t d) const noexcept {
    for (uintlen_t hops{}; repl[d] != d; d = repl[d])
      asserts(++hops < repl.size() + 1);
    return d;
  }

  bool kconst(uintlen_t d, int64_t &out) const noexcept {
    d = resolve(d);
    if (!has_const[d])
      return false;
    out = const_of[d];
    return true;
  }

  // the value walk : gray/black ( the gray hit = the loop-carried cycle ,
  // unfoldable ) . the semantics ARE interp_t 's own ( the differential 's
  // oracle ) : the guarded div/mod fold to the guard 's 0 , the boolean
  // family never short-circuits .
  bool fold(uintlen_t d_raw) noexcept {
    const uintlen_t d = resolve(d_raw);
    if (has_const[d])
      return true;
    if (2 == color[d])
      return fold_memo[d];
    if (1 == color[d])
      return false;
    color[d] = 1;
    bool out = fold_impl(d);
    color[d] = 2;
    fold_memo[d] = out;
    return out;
  }

  bool fold_impl(uintlen_t d) noexcept {
    const def_rec_t &r = dg->defs[d];
    const auto set = [&](int64_t v) noexcept {
      has_const[d] = 1;
      const_of[d] = v;
      return true;
    };
    int64_t a{}, b{};
    switch (r.eval) {
    case def_rec_t::ev_const:
      return set(r.num);
    case def_rec_t::ev_input:
      return false;
    case def_rec_t::ev_copy:
      return fold(r.args[0]) && set(const_of[resolve(r.args[0])]);
    case def_rec_t::ev_add:
      return fold(r.args[0]) && fold(r.args[1]) &&
             set(const_of[resolve(r.args[0])] + const_of[resolve(r.args[1])]);
    case def_rec_t::ev_sub:
      return fold(r.args[0]) && fold(r.args[1]) &&
             set(const_of[resolve(r.args[0])] - const_of[resolve(r.args[1])]);
    case def_rec_t::ev_mul:
      return fold(r.args[0]) && fold(r.args[1]) &&
             set(const_of[resolve(r.args[0])] * const_of[resolve(r.args[1])]);
    case def_rec_t::ev_div:
      if (!fold(r.args[0]) || !fold(r.args[1]))
        return false;
      b = const_of[resolve(r.args[1])];
      return set(b ? const_of[resolve(r.args[0])] / b : 0);
    case def_rec_t::ev_mod:
      if (!fold(r.args[0]) || !fold(r.args[1]))
        return false;
      b = const_of[resolve(r.args[1])];
      return set(b ? const_of[resolve(r.args[0])] % b : 0);
    case def_rec_t::ev_neg:
      return fold(r.args[0]) && set(-const_of[resolve(r.args[0])]);
    case def_rec_t::ev_phi: {
      bool any = false;
      int64_t agree{};
      for (uintlen_t a_i : r.args) {
        if (a_i == d)
          continue;
        if (!fold(a_i))
          return false;
        const int64_t v = const_of[resolve(a_i)];
        if (!any) {
          agree = v;
          any = true;
        } else if (agree != v)
          return false;
      }
      return any ? set(agree) : false;
    }
    default: { // ev_bool : the recorded sub-kind , both operands always fold
      if (!fold(r.args[0]) || (r.args.size() > 1 && !fold(r.args[1])))
        return false;
      a = const_of[resolve(r.args[0])];
      if (r.args.size() > 1)
        b = const_of[resolve(r.args[1])];
      switch (r.boole) {
      case ex_not:
        return set(!a);
      case ex_land:
        return set(!!a && !!b);
      case ex_lor:
        return set(!!a || !!b);
      case ex_lt:
        return set(a < b);
      case ex_le:
        return set(a <= b);
      case ex_gt:
        return set(a > b);
      case ex_ge:
        return set(a >= b);
      case ex_eq:
        return set(a == b);
      case ex_ne:
        return set(a != b);
      default:
        return false;
      }
    }
    }
    return false;
  }

  // ------------------------------------------- the mk primitives ( the
  // reassociation 's synthesized words -- the seeds r the lattice 's own ,
  // the next sweep re-classifies them ; the words vector grows its own
  // matching word so the affine license reads the mks in-bounds ) .
  uintlen_t mk_const(int64_t v) noexcept {
    def_rec_t r{};
    r.eval = def_rec_t::ev_const;
    r.num = v;
    r.block = 0;
    const uintlen_t d = push_def(r, {});
    dg->seeds[d] = v < 0 ? la_def_t::make_const(uintlen_t(-v) + 1)
                         : la_def_t::make_const(uintlen_t(v) + 1);
    // the literal word folds at birth -- a mid-round synthesized const is
    // kconst ( ) -visible to the linear forms the very same round
    has_const[d] = 1;
    const_of[d] = v;
    return d;
  }
  uintlen_t mk_add(uintlen_t a, uintlen_t b) noexcept {
    def_rec_t r{};
    r.eval = def_rec_t::ev_add;
    r.args = {a, b};
    const uintlen_t d = push_def(r, {a, b});
    dg->seeds[d] = la_def_t::make_args_only_added();
    return d;
  }
  uintlen_t mk_mul(uintlen_t a, uintlen_t b) noexcept {
    def_rec_t r{};
    r.eval = def_rec_t::ev_mul;
    r.args = {a, b};
    const uintlen_t d = push_def(r, {a, b});
    dg->seeds[d] = la_def_t::make_args_mult_by_consts();
    return d;
  }
  uintlen_t mk_neg(uintlen_t a) noexcept {
    def_rec_t r{};
    r.eval = def_rec_t::ev_neg;
    r.args = {a};
    const uintlen_t d = push_def(r, {a});
    dg->seeds[d] = la_def_t::make_args_mult_by_consts();
    return d;
  }
  uintlen_t push_def(const def_rec_t &r,
                     const std::vector<uintlen_t> &row) noexcept {
    dg->defs.push_back(r);
    dg->rows.push_back(row);
    dg->seeds.emplace_back();
    const uintlen_t d = uintlen_t(dg->defs.size() - 1);
    grow(d + 1);
    st.mks++;
    return d;
  }
  void grow(uintlen_t n) noexcept {
    // the resize keeps the new words at their defaults ( self-redirected ,
    // unfolded , dead , un-memoized ) ; the words vector carries the seed 's
    // own class so the license never reads out of bounds .
    const uintlen_t old = uintlen_t(repl.size());
    repl.resize(n);
    has_const.resize(n);
    const_of.resize(n);
    color.resize(n);
    fold_memo.resize(n);
    live.resize(n);
    phi_carrier.resize(n);
    relaxed_seen.resize(n);
    lstate.resize(n);
    lins.resize(n);
    lhas.resize(n);
    words.resize(n);
    for (uintlen_t d = old; d < n; ++d)
      repl[d] = d;
  }

  // ------------------------------------------- THE RELAX PASS 's callback
  // the def 's base class for the re-derivation : the seed 's own class per
  // the op kind ( the minijz front-end 's own seed table ) , the mul re-cut
  // by the args ' constness ( the compile-time probe 's BOTH-NONCONST rule ,
  // the neg keeps the -1 scale ) .
  la_def_t::op_flag_e relax_base_of(uintlen_t d,
                                    const la_draft_t &draft) const noexcept {
    switch (dg->defs[d].eval) {
    case def_rec_t::ev_add:
    case def_rec_t::ev_sub:
      return la_def_t::args_only_added_op;
    case def_rec_t::ev_neg:
      return la_def_t::args_mult_by_consts_op;
    case def_rec_t::ev_mul: {
      bool const_side = false;
      for (uintlen_t a : dg->defs[d].args)
        const_side = const_side || draft.analysis_of_def[a].is_constlike() ||
                     draft.analysis_of_def[a].is_uninitialized();
      return const_side ? la_def_t::args_mult_by_consts_op
                        : la_def_t::polynomial_op;
    }
    case def_rec_t::ev_phi:
      return la_def_t::select_merge_op;
    default:
      return la_def_t::general_pure_function_op;
    }
  }

  // ------------------------------------------------------- the linear form
  // value = sum ( coeff_i * base_i ) + c over the opaque bases ( the inputs ,
  // the phis , the divs , the mods , the bools ) . the arithmetic is the
  // machine 's own wrapping ring ( Z / 2^64 ) -- the reassociation of + - *
  // neg over it is exact , the coeffs saturate-guard ( a __int128 bound )
  // so the pathological programs simply refuse the rewrite instead of lying .
  static constexpr int64_t optz_sat_v = (int64_t(1) << 58);
  static bool optz_ok_i128(__int128 v) noexcept {
    return v > -__int128(optz_sat_v) && v < __int128(optz_sat_v);
  }

  bool lin_of(uintlen_t d_raw, lin_t &out) noexcept {
    const uintlen_t d = resolve(d_raw);
    if (2 == lstate[d])
      return lhas[d] ? (out = lins[d], true) : false;
    if (1 == lstate[d])
      return false; // ( the phi bases keep the walk acyclic anyway )
    lstate[d] = 1;
    lin_t got{};
    bool has = lin_impl(d, got);
    lstate[d] = 2;
    lhas[d] = uint8_t(has);
    lins[d] = got;
    if (has)
      out = got;
    return has;
  }

  bool lin_impl(uintlen_t d, lin_t &out) noexcept {
    const def_rec_t &r = dg->defs[d];
    const auto base = [&]() noexcept {
      out.terms = {{d, 1}};
      out.c = 0;
      return true;
    };
    int64_t k{};
    if (has_const[d]) {
      out.terms.clear();
      out.c = const_of[d];
      return true;
    }
    switch (r.eval) {
    case def_rec_t::ev_const:
      out.terms.clear();
      out.c = r.num;
      return true;
    case def_rec_t::ev_input:
    case def_rec_t::ev_phi:
    case def_rec_t::ev_div:
    case def_rec_t::ev_mod:
    case def_rec_t::ev_bool:
      return base();
    case def_rec_t::ev_copy:
      return lin_of(r.args[0], out);
    case def_rec_t::ev_neg: {
      lin_t a{};
      if (!lin_of(r.args[0], a))
        return false;
      return scale(a, -1, out);
    }
    case def_rec_t::ev_add: {
      lin_t a{}, b{};
      if (!lin_of(r.args[0], a) || !lin_of(r.args[1], b))
        return false;
      return combine(a, b, +1, out);
    }
    case def_rec_t::ev_sub: {
      lin_t a{}, b{};
      if (!lin_of(r.args[0], a) || !lin_of(r.args[1], b))
        return false;
      return combine(a, b, -1, out);
    }
    case def_rec_t::ev_mul: {
      lin_t a{}, b{};
      if (kconst(r.args[0], k))
        return lin_of(r.args[1], a) ? scale(a, k, out) : false;
      if (kconst(r.args[1], k))
        return lin_of(r.args[0], a) ? scale(a, k, out) : false;
      return base();
    }
    }
    return base();
  }

  static bool scale(const lin_t &a, int64_t k, lin_t &out) noexcept {
    out.terms.clear();
    for (const auto &t : a.terms) {
      const __int128 c = __int128(t.second) * k;
      if (!optz_ok_i128(c))
        return false;
      out.terms.emplace_back(t.first, int64_t(c));
    }
    const __int128 cc = __int128(a.c) * k;
    if (!optz_ok_i128(cc))
      return false;
    out.c = int64_t(cc);
    return true;
  }
  static bool combine(const lin_t &a, const lin_t &b, int sign,
                      lin_t &out) noexcept {
    out.terms.clear();
    uintlen_t i{}, j{};
    while (i < a.terms.size() || j < b.terms.size()) {
      if (j >= b.terms.size() ||
          (i < a.terms.size() && a.terms[i].first < b.terms[j].first)) {
        out.terms.push_back(a.terms[i]);
        ++i;
      } else if (i >= a.terms.size() || b.terms[j].first < a.terms[i].first) {
        const __int128 c = __int128(b.terms[j].second) * sign;
        if (!optz_ok_i128(c))
          return false;
        out.terms.emplace_back(b.terms[j].first, int64_t(c));
        ++j;
      } else {
        const __int128 c =
            __int128(a.terms[i].second) + __int128(b.terms[j].second) * sign;
        if (!optz_ok_i128(c))
          return false;
        if (0 != c)
          out.terms.emplace_back(a.terms[i].first, int64_t(c));
        ++i;
        ++j;
      }
    }
    const __int128 cc = __int128(a.c) + __int128(b.c) * sign;
    if (!optz_ok_i128(cc))
      return false;
    out.c = int64_t(cc);
    return true;
  }

  // the op cost of a subtree as the rebuilt program pays it ( the consts
  // render as literals , the copies render inline , the phis render vars )
  uintlen_t ops_of(uintlen_t d_raw) noexcept {
    const uintlen_t d = resolve(d_raw);
    if (has_const[d])
      return 0;
    const def_rec_t &r = dg->defs[d];
    switch (r.eval) {
    case def_rec_t::ev_const:
    case def_rec_t::ev_input:
    case def_rec_t::ev_phi:
      return 0;
    case def_rec_t::ev_copy:
      return ops_of(r.args[0]);
    default:
      break;
    }
    uintlen_t n = 1;
    for (uintlen_t a : r.args)
      n += ops_of(a);
    return n;
  }

  // -------------------------------------------------- the pass trio per round

  void adopt_copyprop() noexcept {
    for (uintlen_t d{}; d < words.size(); ++d) {
      if (repl[d] != d || has_const[d])
        continue;
      const la_def_t &w = words[d];
      if (!w.is_alias())
        continue;
      const uintlen_t t = w.target();
      asserts(d != t);
      repl[d] = t;
      st.copies++;
    }
  }

  // THE REASSOCIATION : only the defs whose ( relaxed ) lattice word
  // is_affine ( ) -- the analysis 's own license ( the impure / the select /
  // the poly words refuse ) . the single-base normal form ( base , coeff k ,
  // const c ) :
  //   k == 1 , c == 0 -> the base itself ( the collapse )
  //   k == 1         -> base + c          ( the (x+1)+1 -> x+2 seat )
  //   k != 1 , c == 0 -> base * k         ( the (x*2)*3 -> x*6 seat )
  //   k != 1         -> ( base * k ) + c  ( the linear form )
  // a rewrite fires only when it is STRICTLY cheaper ( the strict '>' is
  // the termination proof : the synthesized word is smaller than the tree
  // it replaces , the rounds can only descend ) .
  void affine_pass() noexcept {
    const uintlen_t n = uintlen_t(words.size());
    for (uintlen_t d{}; d < n; ++d) {
      if (repl[d] != d || has_const[d])
        continue;
      const def_rec_t &r = dg->defs[d];
      switch (r.eval) {
      case def_rec_t::ev_add:
      case def_rec_t::ev_sub:
      case def_rec_t::ev_mul:
      case def_rec_t::ev_neg:
        break;
      default:
        continue;
      }
      if (!words[d].is_affine())
        continue; // the license
      lin_t L{};
      if (!lin_of(d, L))
        continue;
      if (L.terms.empty()) { // the pure-const residue : (x-x)*3 -> 0
        if (0 < ops_of(d)) {
          has_const[d] = 1;
          const_of[d] = L.c;
          st.affine_const++;
        }
        continue;
      }
      if (L.terms.size() > 1)
        continue; // the multi-base words keep their shape
      const uintlen_t b = L.terms[0].first;
      const int64_t k = L.terms[0].second;
      const int64_t cst = L.c;
      const uintlen_t cost = ops_of(d);
      if (1 == k && 0 == cst) {
        if (0 < cost) {
          repl[d] = b;
          st.affine_collapse++;
        }
      } else if (1 == k) {
        if (1 < cost) {
          repl[d] = mk_add(b, mk_const(cst));
          st.reassoc_add++;
        }
      } else if (0 == cst) {
        if (1 < cost) {
          repl[d] = mk_mul(b, mk_const(k));
          st.reassoc_mul++;
        }
      } else {
        if (2 < cost) {
          repl[d] = mk_add(mk_mul(b, mk_const(k)), mk_const(cst));
          st.reassoc_lin++;
        }
      }
    }
  }

  // ------------------------------------------------- the algebraic peephole
  // the catalog : the base trio 's identities + the agent_b idioms . the
  // div/mod family never folds a zero divisor ( the interpreter 's own
  // guard : b ? a / b : 0 -- the 0-lhs identities hold under the guard too )
  // ; the offset comparisons ride the linear forms -- the same-terms pair
  // answers the delta 's sign ( delta 0 = the identical-expression self
  // compare , exact always ; delta != 0 rides the no-overflow domain , the
  // machine 's own UB corner the recorded caveat ) .
  void algebraic_pass() noexcept {
    const uintlen_t n = uintlen_t(dg->defs.size());
    for (uintlen_t d{}; d < n; ++d) {
      if (repl[d] != d || has_const[d])
        continue;
      const def_rec_t &r = dg->defs[d];
      const auto arg_is = [&](uintlen_t i, int64_t v) noexcept {
        int64_t x{};
        return kconst(r.args[i], x) && x == v;
      };
      const auto same_two = [&]() noexcept {
        return r.args.size() > 1 && resolve(r.args[0]) == resolve(r.args[1]);
      };
      const auto redirect = [&](uintlen_t to) noexcept {
        repl[d] = to;
        st.algebraic++;
      };
      const auto fold_to = [&](int64_t v) noexcept {
        has_const[d] = 1;
        const_of[d] = v;
        st.algebraic++;
      };
      switch (r.eval) {
      case def_rec_t::ev_add:
        if (arg_is(1, 0))
          redirect(r.args[0]), st.add_zero++;
        else if (arg_is(0, 0))
          redirect(r.args[1]), st.add_zero++;
        break;
      case def_rec_t::ev_sub:
        if (arg_is(1, 0))
          redirect(r.args[0]), st.sub_zero++;
        else if (same_two())
          fold_to(0), st.sub_self++;
        else if (arg_is(0, 0))
          redirect(mk_neg(r.args[1])), st.zero_sub++;
        break;
      case def_rec_t::ev_mul:
        if (arg_is(1, 1))
          redirect(r.args[0]), st.mul_one++;
        else if (arg_is(0, 1))
          redirect(r.args[1]), st.mul_one++;
        else if (arg_is(1, 0) || arg_is(0, 0))
          fold_to(0), st.mul_zero++;
        else if (arg_is(0, -1))
          redirect(mk_neg(r.args[1])), st.mul_neg_one++;
        else if (arg_is(1, -1))
          redirect(mk_neg(r.args[0])), st.mul_neg_one++;
        break;
      case def_rec_t::ev_div:
        if (arg_is(1, 1))
          redirect(r.args[0]), st.div_one++;
        else if (arg_is(1, -1))
          redirect(mk_neg(r.args[0])), st.div_neg_one++;
        else if (arg_is(0, 0))
          fold_to(0), st.div_zero_lhs++;
        break;
      case def_rec_t::ev_mod:
        if (arg_is(1, 1))
          fold_to(0), st.mod_one++;
        else if (arg_is(1, -1))
          fold_to(0), st.mod_neg_one++;
        else if (arg_is(0, 0))
          fold_to(0), st.mod_zero_lhs++;
        break;
      case def_rec_t::ev_neg: {
        const uintlen_t inner = resolve(r.args[0]);
        if (def_rec_t::ev_neg == dg->defs[inner].eval && !has_const[inner] &&
            repl[inner] == inner) {
          redirect(dg->defs[inner].args[0]);
          st.neg_neg++;
        }
        break;
      }
      case def_rec_t::ev_bool: {
        if (ex_not == r.boole && 1 == r.args.size()) {
          // !!x -> x , but ONLY over a boolean-origin word ( the def is an
          // ev_bool : the interpreter 's own 0/1 domain -- !!x != x for the
          // ints , the guard is the proof )
          const uintlen_t inner = resolve(r.args[0]);
          if (def_rec_t::ev_bool == dg->defs[inner].eval &&
              ex_not == dg->defs[inner].boole && repl[inner] == inner &&
              !has_const[inner]) {
            const uintlen_t x = resolve(dg->defs[inner].args[0]);
            if (def_rec_t::ev_bool == dg->defs[x].eval) {
              redirect(x);
              st.double_not++;
            }
          }
          break;
        }
        if (r.args.size() > 1) {
          if (ex_land == r.boole && (arg_is(0, 0) || arg_is(1, 0))) {
            fold_to(0);
            st.land_zero++;
            break;
          }
          if (ex_lor == r.boole && (arg_is(0, 1) || arg_is(1, 1))) {
            fold_to(1);
            st.lor_one++;
            break;
          }
          if (same_two()) {
            // x<x=0 , x<=x=1 , x==x=1 ... the same-arg comparisons
            fold_to(ex_lt == r.boole || ex_gt == r.boole || ex_ne == r.boole
                        ? 0
                        : 1);
            st.cmp_self++;
            break;
          }
          // the offset comparisons : the linear forms differ only in the
          // const ( same terms , lhs == rhs + delta ) -> the truth is the
          // same comparison applied to ( delta vs 0 ) : delta 0 = the
          // identical-expression compare ( exact always -- eq -> 1 , ne ->
          // 0 , the self semantics ) ; delta != 0 = the no-overflow domain
          // ( the machine 's own UB corner at the wrap , the recorded
          // caveat ) .
          lin_t A{}, B{};
          int64_t delta{};
          if (lin_of(r.args[0], A) && lin_of(r.args[1], B) && A.same_terms(B) &&
              optz_ok_i128(__int128(A.c) - B.c)) {
            delta = A.c - B.c;
            int64_t v{};
            switch (r.boole) {
            case ex_lt:
              v = delta < 0 ? 1 : 0;
              break;
            case ex_le:
              v = delta <= 0 ? 1 : 0;
              break;
            case ex_gt:
              v = delta > 0 ? 1 : 0;
              break;
            case ex_ge:
              v = delta >= 0 ? 1 : 0;
              break;
            case ex_eq:
              v = 0 == delta ? 1 : 0;
              break;
            case ex_ne:
              v = 0 != delta ? 1 : 0;
              break;
            default:
              v = 0;
              break;
            }
            fold_to(v);
            st.cmp_offset++;
          }
        }
        break;
      }
      case def_rec_t::ev_phi: {
        // the trivial-phi join : all the non-self args resolving to ONE def
        // ( the copies already collapsed ) -- phi ( a , a ) -> a .
        uintlen_t first = uintlen_t(-1);
        bool joins = true;
        for (uintlen_t a_i : r.args) {
          if (a_i == d)
            continue;
          const uintlen_t t = resolve(a_i);
          if (uintlen_t(-1) == first)
            first = t;
          else if (first != t)
            joins = false;
        }
        if (joins && uintlen_t(-1) != first && first != d) {
          repl[d] = first;
          st.trivial_phis++;
        }
        break;
      }
      default:
        break;
      }
    }
  }

  // ------------------------------------------------ THE CONSTANT-PREDICATE
  // PHI JOIN ( the author 's 0eae758 sketch : " if u have a constant
  // predicate for the phi then the loop can be teoretucly unroled and
  // the defs can be the thing the analisis says , BUT , if u dont want to
  // unrol a loop , make it depend on an impure dummy input to the phi " ) --
  // the phi 's pred-edge guards ( the imidiate_dependancies comment 's
  // ( args , pred ) conditions ) : a CONSTANT guard means the never-taken
  // arm 's arg slot is dead at runtime -- the phi joins to the live arm 's
  // def ( the unroll paid at the def level , the ( args , pred ) set
  // narrowed to the taken edge ) . an IMPURE guard ( the input-dependent
  // cond , the author 's dummy-input anchor ) never joins -- the phi keeps
  // the select_merge word , the honest conservative class . two shapes :
  // ( a ) the loop guard AT the phi 's home ( while ( 0 ) -- the dead succ 's
  // region holds the latch , its slot dies ) ; ( b ) the diamond guard whose
  // succ IS the phi 's pred pair ( if ( 0 ) / if ( 1 ) -- the dead arm 's
  // slot dies ) . the arg slots ride the preds ' ASCENDING row order ( the
  // make_inv contract the phi placement itself uses ) .
  void const_cond_phi_pass() noexcept {
    const uintlen_t nb = uintlen_t(c->pg.blocks.size());
    // the guard 's value : the fold 's kconst OR the literal itself ( the
    // pass runs BEFORE the round 's fold -- a literal guard is not
    // kconst ( ) -visible yet , + the quiet round would exit before the
    // fold ever marks it )
    const auto cond_const = [&](uintlen_t sd, int64_t &out) noexcept {
      if (kconst(sd, out))
        return true;
      const def_rec_t &cr = dg->defs[resolve(sd)];
      if (def_rec_t::ev_const == cr.eval) {
        out = cr.num;
        return true;
      }
      return false;
    };
    std::vector<std::vector<uintlen_t>> preds(nb);
    for (uintlen_t b{}; b < nb; ++b)
      for (uintlen_t s : c->pg.blocks[b].succ)
        preds[size_t(s)].push_back(b);
    for (uintlen_t d{}; d < dg->defs.size(); ++d) {
      if (def_rec_t::ev_phi != dg->defs[d].eval || repl[d] != d ||
          has_const[d] || 2 != dg->defs[d].args.size())
        continue;
      const def_rec_t &r = dg->defs[d];
      const uintlen_t home = r.block;
      if (home >= nb || 2 != preds[size_t(home)].size())
        continue;
      uint8_t live_slots[2]{1, 1};
      // ( a ) the home 's own guard ( the loop header 's cond ) : the dead
      // succ 's reachable region holds the never-executed pred
      int64_t cv{};
      for (const def_graph_t::site_t &s : dg->cond_sites)
        if (s.block == home && cond_const(s.def, cv)) {
          const auto &succ = c->pg.blocks[size_t(home)].succ;
          if (2 == succ.size()) {
            const uintlen_t dead_succ = cv ? succ[1] : succ[0];
            std::vector<uint8_t> seen(nb, 0);
            const auto walk = [&](auto &&self, uintlen_t b) noexcept {
              if (seen[size_t(b)])
                return;
              seen[size_t(b)] = 1;
              for (uintlen_t s2 : c->pg.blocks[size_t(b)].succ)
                self(self, s2);
            };
            walk(walk, dead_succ);
            for (uintlen_t i{}; i < 2; ++i)
              if (seen[size_t(preds[size_t(home)][i])])
                live_slots[i] = 0;
          }
        }
      // ( b ) the diamond : the guard block whose succ IS the pred pair
      // + a const cond -- the dead arm 's slot dies
      for (uintlen_t q{}; q < nb; ++q) {
        if (q == home)
          continue;
        const auto &qs = c->pg.blocks[size_t(q)].succ;
        if (2 != qs.size() || qs[0] != preds[size_t(home)][0] ||
            qs[1] != preds[size_t(home)][1])
          continue;
        int64_t qv{};
        for (const def_graph_t::site_t &s : dg->cond_sites)
          if (s.block == q && cond_const(s.def, qv)) {
            live_slots[qv ? 1 : 0] = 0; // the dead arm ( the interp 's
                                        // succ [ 0 ] on true )
            break;
          }
      }
      // the join : exactly ONE live slot + a distinct arg -> the redirect
      const uintlen_t live_count =
          uintlen_t(live_slots[0]) + uintlen_t(live_slots[1]);
      const uintlen_t live_i = live_slots[0] ? 0u : 1u;
      if (1 == live_count && r.args[live_i] != d) {
        repl[d] = r.args[live_i];
        st.const_cond_phis++;
      }
    }
  }

  // ------------------------------------------------------------- the pipeline

  void run() noexcept {
    uintlen_t n = uintlen_t(dg->defs.size());
    st.defs = n;
    grow(n);
    for (uintlen_t d{}; d < n; ++d)
      repl[d] = d;
    for (uintlen_t b{}; b < c->pg.blocks.size(); ++b)
      st.ops_before += uintlen_t(c->pg.blocks[b].ops.size());
    for (st.rounds = 1;; ++st.rounds) {
      // ( 1 ) the analysis sweep over the refined seeds
      std::vector<la_def_t> seeds = dg->seeds;
      const uintlen_t nn = uintlen_t(dg->defs.size());
      for (uintlen_t d{}; d < nn; ++d) {
        if (has_const[d])
          seeds[d] = const_of[d] < 0
                         ? la_def_t::make_const(uintlen_t(-const_of[d]) + 1)
                         : la_def_t::make_const(uintlen_t(const_of[d]) + 1);
        else if (repl[d] != d)
          seeds[d] = la_def_t::make_value_alias(resolve(d));
      }
      const auto forest = make_basic_forest<version_v>(dg->rows);
      la_draft_t draft = la_draft_t::make(forest, seeds);
      st.sweeps++;
      // ( 1.5 ) THE RELAX OPERATION PASS ( the author 's adf4f60 ask -- the
      // analysis 's own slot , between the operation update and the
      // copy-target adoption ) : the stale-high words re-derive their exact
      // class -- the compile-time probe cut the mul seeds poly ( both args
      // nonconst ) , an arg folded to constlike since -- the word relaxes
      // poly -> mult , the affine license widens ( the reassociation + the
      // offset comparisons read it ) , the histogram tightens . the callback
      // joins the def 's own base ( the mul re-cut by the args '
      // constness ) with the args ' CURRENT words ; the pass enforces the
      // monotone shrink ( its own built-in asserts ) + counts ; the spin
      // cascades the demotions ( a user 's re-derivation reads the relaxed
      // arg ) until quiet .
      {
        const std::vector<la_def_t> pre = draft.analysis_of_def;
        for (uintlen_t spin{};; ++spin) {
          const uintlen_t got = draft.relax_operation_pass(
              [this, &draft](uintlen_t d, la_def_t &w,
                             uint8_t options) noexcept {
                la_def_t::op_flag_e t = relax_base_of(d, draft);
                for (uintlen_t a : dg->defs[d].args)
                  t = la_def_t::join_op(t, draft.analysis_of_def[a].op());
                if (uint8_t(uint8_t(1) << uintlen_t(t)) & options)
                  w.set_op(t);
              });
          if (!got || spin >= 8)
            break;
        }
        for (uintlen_t d{}; d < pre.size(); ++d)
          if (!relaxed_seen[d] && pre[d] != draft.analysis_of_def[d]) {
            relaxed_seen[d] = 1;
            st.relaxed++;
          }
      }
      words = draft.analysis_of_def;
      st.constlike_candidates = 0;
      st.alias_words = 0;
      for (uintlen_t d{}; d < words.size(); ++d) {
        st.constlike_candidates += uintlen_t(words[d].is_constlike());
        st.alias_words += uintlen_t(words[d].is_alias());
      }
      const uintlen_t before = st.sum();
      // ( 2 ) the copyprop adoption ( the sweep 's own collapsed targets )
      adopt_copyprop();
      // ( 2.5 ) THE CONSTANT-PREDICATE PHI JOIN ( the 0eae758 sketch -- the
      // never-taken arm 's arg slot is dead , the phi joins to the live arm
      // ; the impure guard never joins -- the honest select word stays )
      const_cond_phi_pass();
      // ( 3 ) the const fold ( the cascade over the redirected graph )
      color.assign(dg->defs.size(), 0);
      fold_memo.assign(dg->defs.size(), 0);
      for (uintlen_t d{}; d < dg->defs.size(); ++d)
        (void)fold(d);
      // ( 4 ) the algebraic peephole FIRST ( the identity catalog takes its
      // own credit -- x+0 fires as add0 , not as an affine collapse )
      lstate.assign(dg->defs.size(), 0);
      lhas.assign(dg->defs.size(), 0);
      lins.assign(dg->defs.size(), lin_t{});
      algebraic_pass();
      // ( 5 ) the linear-form reassociation ( the affine license -- the
      // RELAXED words ) : what the cheap idioms left , the deep stack
      // normalizes
      affine_pass();
      // the redirected defs never keep a stale const
      for (uintlen_t d{}; d < dg->defs.size(); ++d)
        if (repl[d] != d)
          has_const[d] = 0;
      st.last_round_fires = st.sum() - before;
      uintlen_t new_folds{};
      for (uintlen_t d{}; d < dg->defs.size(); ++d)
        new_folds += uintlen_t(d < st.defs && has_const[d] &&
                               def_rec_t::ev_const != dg->defs[d].eval);
      const bool folded = new_folds != st.folds;
      st.folds = new_folds;
      if (0 == st.last_round_fires && !folded)
        break;
      if (st.rounds >= 12)
        break;
    }
    dce();
  }

  // ------------------------------------------------------------------- the DCE
  // the roots : every print site , every cond site , EVERY input def ( the
  // consumption order is observable -- a dead input is still consumed ) .
  // the sweep rides the redirect : the use lands on the eventual def , the
  // redirected + the folded defs ' own args die with them .
  void dce() noexcept {
    live.assign(dg->defs.size(), 0);
    const auto mark = [&](auto &&self, uintlen_t d) noexcept {
      d = resolve(d);
      if (live[d])
        return;
      live[d] = 1;
      if (has_const[d])
        return; // the folded def : a literal now , its args died with it
      for (uintlen_t a : dg->rows[d])
        self(self, a);
    };
    for (const def_graph_t::site_t &s : dg->sites)
      mark(mark, s.def);
    for (const def_graph_t::site_t &s : dg->cond_sites)
      mark(mark, s.def);
    for (uintlen_t d{}; d < dg->defs.size(); ++d)
      if (def_rec_t::ev_input == dg->defs[d].eval) {
        live[d] = 1; // the root : the consumption itself
        for (uintlen_t a : dg->rows[d])
          mark(mark, a);
      }
    live[0] = 1; // the uninit word ( the reads-before-defs ' 0 )
    st.live = 0;
    for (uintlen_t d{}; d < dg->defs.size(); ++d)
      st.live += uintlen_t(!!live[d]);
    st.dead_defs = 0;
    for (uintlen_t d{}; d < dg->defs.size(); ++d)
      st.dead_defs += uintlen_t(d < st.defs && !live[d]);
    // the final words ' histogram over the live defs ( the taxonomy face )
    for (uintlen_t d{}; d < dg->defs.size(); ++d)
      if (live[d] && d < words.size())
        st.word_histogram[uintlen_t(words[d].op())]++;
    mark_phi_carriers();
  }

  // ------------------------------------------------- the optimized program
  // the rebuilt CFG : the same blocks + succ , the dead assigns dropped ,
  // the live input defs as temp assigns at their home block 's head ( the
  // consumption order preserved -- the def-id order IS the creation order )
  // , the phis read back as the source vars , every other def inlined (
  // the pure bodies duplicate freely -- only the inputs r never inlined ) .

  // ------------------------------------------------- the phi carriers
  // a SURVIVING phi reads its VAR at runtime -- the var 's value rides the
  // source assigns along the incoming paths , so every assign-def that
  // feeds a surviving phi ( directly or through phi chains ) must EMIT even
  // when the def-level passes would drop it ( the input / const / redirect
  // drops r all bypassed by the carrier rule ) . the walk : an arg that is
  // a phi recurses into ITS args , an arg with an assign site carries , the
  // uninit word carries nothing .
  void mark_phi_carriers() noexcept {
    phi_carrier.assign(dg->defs.size(), 0);
    std::vector<uint8_t> seen(dg->defs.size(), 0);
    const auto carrier = [&](auto &&self, uintlen_t a) noexcept {
      if (seen[a])
        return;
      seen[a] = 1;
      if (def_rec_t::ev_phi == dg->defs[a].eval) {
        for (uintlen_t arg : dg->defs[a].args)
          if (arg != a)
            self(self, arg);
        return;
      }
      for (const def_graph_t::site_t &s : dg->assign_sites)
        if (s.def == a) {
          phi_carrier[a] = 1;
          return;
        }
    };
    for (uintlen_t p{}; p < dg->defs.size(); ++p) {
      if (def_rec_t::ev_phi != dg->defs[p].eval || repl[p] != p)
        continue; // only the SURVIVING phis read their vars
      for (uintlen_t a : dg->defs[p].args)
        if (a != p)
          carrier(carrier, a);
    }
  }

  uintlen_t temp_var_id(program_t &opt, uintlen_t d) noexcept {
    if (!temp_of[d].empty())
      return opt.find_var(temp_of[d]);
    const std::string name =
        std::to_string(d); // digits never start a source ident
    temp_of[d] = name;
    return opt.var_of(name);
  }

  expr_t expr_of(uintlen_t d_raw, bool inline_self) noexcept;

  program_t build_optimized() noexcept {
    const program_t &pg = c->pg;
    program_t opt{};
    opt.src = pg.src;
    opt.var_names = pg.var_names;
    temp_of.assign(dg->defs.size(), {});
    phi_temp_of.assign(dg->defs.size(), {});
    assign_temp_of.assign(dg->defs.size(), {});
    st.dead_assigns = 0;
    opt.blocks.resize(pg.blocks.size());
    for (uintlen_t b{}; b < pg.blocks.size(); ++b) {
      block_t &blk = opt.blocks[b];
      blk.succ = pg.blocks[b].succ;
      // the input temps : the home block 's head , the def-id order
      for (uintlen_t d{}; d < dg->defs.size(); ++d)
        if (def_rec_t::ev_input == dg->defs[d].eval && live[d] &&
            dg->defs[d].block == b) {
          op_t op{op_assign, temp_var_id(opt, d), {}};
          op.rhs.kind = ex_input;
          blk.ops.push_back(std::move(op));
        }
      // THE PHI TEMPS : every surviving phi materializes at ITS home
      // block 's head -- the assign reads the var BEFORE the block 's own
      // ops rebind it ( the incoming value IS the phi 's semantics ) , so
      // every later leaf reads the captured value , never the rebound var
      // ( the def-id order keeps the phis ' interdependence stable ) .
      for (uintlen_t d{}; d < dg->defs.size(); ++d) {
        if (def_rec_t::ev_phi != dg->defs[d].eval || repl[d] != d || !live[d] ||
            has_const[d] || dg->defs[d].block != b)
          continue;
        const std::string name = std::to_string(d);
        phi_temp_of[d] = name;
        op_t o{op_assign, opt.var_of(name), {}};
        o.rhs.kind = ex_var;
        o.rhs.name = pg.var_names[dg->defs[d].var];
        blk.ops.push_back(std::move(o));
      }
      // the ops : the zip over the per-block site runs
      uintlen_t a_i = 0, p_i = 0, k_i = 0;
      for (const op_t &op : pg.blocks[b].ops) {
        if (op_assign == op.kind) {
          while (a_i < dg->assign_sites.size() &&
                 dg->assign_sites[a_i].block != b)
            ++a_i;
          const uintlen_t d =
              a_i < dg->assign_sites.size() ? dg->assign_sites[a_i].def : 0;
          ++a_i;
          // the emission : the assign stays iff its def is read BACK as the
          // var 's name ( the leaf routes : the var 's own assigns + the
          // surviving phis ) -- the folded / the redirected / the input
          // defs r all bypassed by their own leaf forms . THE CARRIER
          // EXCEPTION : a def feeding a surviving phi keeps its assign ( the
          // phi reads the VAR at runtime , the var 's value rides it ) .
          const bool reads_as_name = repl[d] == d && live[d] && !has_const[d] &&
                                     def_rec_t::ev_input != dg->defs[d].eval;
          if (!reads_as_name && !phi_carrier[d]) {
            st.dead_assigns++;
            continue;
          }
          // THE ASSIGN TEMPS ( the assign-leaf read-back cure , the
          // phi-temps twin -- the % - of - defs seat 's big-program corpus
          // caught it here too ) : the assign writes the DEF 's OWN TEMP (
          // the digits , written exactly once -- the SSA-faithful rename ,
          // a later leaf that reads this def through a redirect can never
          // follow a rebinding ) + the phi carriers keep the VAR write ( the
          // phi 's runtime carrier -- the phi temps read the var at their
          // home heads ) . the names ride the STABLE member ( the expr_t
          // leaf is a string_view -- a to_string temporary dangles ) .
          const std::string &dtemp = assign_temp_of[size_t(d)] =
              std::to_string(d);
          op_t o{op_assign, opt.var_of(dtemp), {}};
          o.rhs = expr_of(d, true);
          blk.ops.push_back(std::move(o));
          if (phi_carrier[d]) {
            op_t copt{op_assign, op.var, {}};
            copt.rhs.kind = ex_var;
            copt.rhs.name = dtemp;
            blk.ops.push_back(std::move(copt));
          }
        } else if (op_print == op.kind) {
          while (p_i < dg->sites.size() && dg->sites[p_i].block != b)
            ++p_i;
          const uintlen_t d = p_i < dg->sites.size() ? dg->sites[p_i].def : 0;
          ++p_i;
          op_t o{op_print, uintlen_t(-1), {}};
          o.rhs = expr_of(d, false);
          blk.ops.push_back(std::move(o));
        } else {
          while (k_i < dg->cond_sites.size() && dg->cond_sites[k_i].block != b)
            ++k_i;
          const uintlen_t d =
              k_i < dg->cond_sites.size() ? dg->cond_sites[k_i].def : 0;
          ++k_i;
          op_t o{op_cond, uintlen_t(-1), {}};
          o.rhs = expr_of(d, false);
          blk.ops.push_back(std::move(o));
        }
      }
    }
    st.ops_after = 0;
    for (uintlen_t b{}; b < opt.blocks.size(); ++b)
      st.ops_after += uintlen_t(opt.blocks[b].ops.size());
    return opt;
  }

  std::vector<uint8_t> color{};
  std::vector<uint8_t> fold_memo{};
};

// the expression rebuild : the leaves r the folded literals , the input
// temps , the phi vars , the assign-live vars ; the inline bodies recurse .
inline expr_t optz_t::expr_of(uintlen_t d_raw, bool inline_self) noexcept {
  expr_t e{};
  const uintlen_t d = resolve(d_raw);
  const def_rec_t &r = dg->defs[d];
  if (has_const[d]) {
    e.kind = ex_num;
    e.num = const_of[d];
    return e;
  }
  if (0 == d) { // the uninit word : the reads-before-defs read the zero
    e.kind = ex_num;
    e.num = 0;
    return e;
  }
  if (def_rec_t::ev_input == r.eval) {
    e.kind = ex_var;
    e.name = temp_of[d];
    return e;
  }
  if (def_rec_t::ev_phi == r.eval) {
    // the phi reads ride THE MATERIALIZED TEMP ( its home block 's head
    // captured the var 's incoming value -- the phi 's own semantics ) :
    // the var may be REBOUND after the phi 's home , a leaf that reads the
    // var at the print point would follow the rebinding -- the fuzz 's
    // loop + reassign draws caught exactly that .
    e.kind = ex_var;
    e.name = phi_temp_of[d];
    return e;
  }
  if (!inline_self) {
    // the assign-live leaf : the DEF 's OWN TEMP ( the assign-leaf
    // read-back cure -- the var may be rebound between the def 's home
    // and this read , the temp is written exactly once at the def 's
    // assign site ; the name rides the stable member , the leaf IS a
    // string_view )
    for (const def_graph_t::site_t &s : dg->assign_sites)
      if (s.def == d && live[d] && !assign_temp_of[size_t(d)].empty()) {
        e.kind = ex_var;
        e.name = assign_temp_of[size_t(d)];
        return e;
      }
  }
  const auto kind_of = [&]() noexcept {
    switch (r.eval) {
    case def_rec_t::ev_copy:
      return ex_var;
    case def_rec_t::ev_add:
      return ex_add;
    case def_rec_t::ev_sub:
      return ex_sub;
    case def_rec_t::ev_mul:
      return ex_mul;
    case def_rec_t::ev_div:
      return ex_div;
    case def_rec_t::ev_mod:
      return ex_mod;
    case def_rec_t::ev_neg:
      return ex_neg;
    default:
      return r.boole;
    }
  };
  e.kind = kind_of();
  if (def_rec_t::ev_copy == r.eval)
    return expr_of(r.args[0], false);
  for (uintlen_t a : r.args)
    e.kids.push_back(expr_of(a, false));
  return e;
}

// --------------------------------------------------------- the differential

inline bool optz_differential(const compiled_t &c, const program_t &opt,
                              const std::vector<std::vector<int64_t>> &samples,
                              std::string &why) noexcept {
  for (const std::vector<int64_t> &in : samples) {
    interp_t it{&c.pg, {}, &in, {}, {}, {}};
    it.run();
    interp_t jt{&opt, {}, &in, {}, {}, {}};
    jt.run();
    if (it.prints.size() != jt.prints.size()) {
      why = "the print-site count mismatch";
      return false;
    }
    for (uintlen_t s{}; s < it.prints.size(); ++s)
      if (it.prints[s].second != jt.prints[s].second) {
        why = "the site " + std::to_string(s) +
              " : the optimized != the interpreted original";
        return false;
      }
  }
  return true;
}

// NOTE : optz_t takes a NON-const compiled_t -- the reassociation 's mk
// words append to the def graph ( the rounds ' sweeps re-forest the rows ) .
inline optz_t optimize(compiled_t &c) noexcept {
  optz_t o{};
  o.c = &c;
  o.dg = &c.dg;
  o.run();
  return o;
}

// ------------------------------------------------------------- the report

inline void optz_expr_to_text(const expr_t &e, std::string &out) noexcept {
  switch (e.kind) {
  case ex_num:
    out += std::to_string(e.num);
    return;
  case ex_input:
    out += "input()";
    return;
  case ex_var:
    out += e.name;
    return;
  default:
    break;
  }
  static constexpr auto sym = [](expr_k_e k) noexcept -> const char * {
    switch (k) {
    case ex_add:
      return " + ";
    case ex_sub:
      return " - ";
    case ex_mul:
      return " * ";
    case ex_div:
      return " / ";
    case ex_mod:
      return " % ";
    case ex_land:
      return " && ";
    case ex_lor:
      return " || ";
    case ex_lt:
      return " < ";
    case ex_le:
      return " <= ";
    case ex_gt:
      return " > ";
    case ex_ge:
      return " >= ";
    case ex_eq:
      return " == ";
    case ex_ne:
      return " != ";
    default:
      return " ? ";
    }
  };
  if (ex_neg == e.kind) {
    out += "(-";
    optz_expr_to_text(e.kids[0], out);
    out += ")";
    return;
  }
  if (ex_not == e.kind) {
    out += "(!";
    optz_expr_to_text(e.kids[0], out);
    out += ")";
    return;
  }
  out += "(";
  optz_expr_to_text(e.kids[0], out);
  out += sym(e.kind);
  optz_expr_to_text(e.kids[1], out);
  out += ")";
}

inline void print_optz_listing(const program_t &opt) noexcept {
  for (uintlen_t b{}; b < opt.blocks.size(); ++b) {
    printf("b%u:", (unsigned)b);
    for (const op_t &op : opt.blocks[b].ops) {
      std::string s{};
      optz_expr_to_text(op.rhs, s);
      if (op_assign == op.kind)
        printf("  %s = %s;", opt.var_names[op.var].c_str(), s.c_str());
      else if (op_print == op.kind)
        printf("  print(%s);", s.c_str());
      else
        printf("  cond %s", s.c_str());
    }
    if (!opt.blocks[b].succ.empty()) {
      printf("  ->");
      for (uintlen_t s : opt.blocks[b].succ)
        printf(" b%u", (unsigned)s);
    }
    printf("\n");
  }
}

inline void print_optz_report(const optz_t &o) noexcept {
  const optz_stats_t &s = o.st;
  printf("== the optimizer : %u rounds , %u analysis sweeps , the last "
         "round fired %u ==\n",
         (unsigned)s.rounds, (unsigned)s.sweeps, (unsigned)s.last_round_fires);
  printf("== the defs : %u entry ( %u engine mks ) , %u live , %u dead ; %u "
         "dead assigns ; the ops %u -> %u ==\n",
         (unsigned)s.defs, (unsigned)s.mks, (unsigned)s.live,
         (unsigned)s.dead_defs, (unsigned)s.dead_assigns,
         (unsigned)s.ops_before, (unsigned)s.ops_after);
  printf("== the passes : %u folds , %u copies ( the analysis 's own ) , %u "
         "algebraic , %u trivial-phi joins , %u RELAXED words , %u "
         "const-cond phi joins ==\n",
         (unsigned)s.folds, (unsigned)s.copies, (unsigned)s.algebraic,
         (unsigned)s.trivial_phis, (unsigned)s.relaxed,
         (unsigned)s.const_cond_phis);
  printf("== the identities : add0 x%u , sub0 x%u , subself x%u , mul1 x%u , "
         "mul0 x%u , div1 x%u , mod1 x%u , negneg x%u , cmpself x%u ==\n",
         (unsigned)s.add_zero, (unsigned)s.sub_zero, (unsigned)s.sub_self,
         (unsigned)s.mul_one, (unsigned)s.mul_zero, (unsigned)s.div_one,
         (unsigned)s.mod_one, (unsigned)s.neg_neg, (unsigned)s.cmp_self);
  printf("== the agent_b idioms : zero-sub x%u , mul-neg1 x%u , div-neg1 "
         "x%u , mod-neg1 x%u , 0/x x%u , 0%%x x%u , land0 x%u , lor1 x%u , "
         "double-not x%u , cmp-offset x%u ==\n",
         (unsigned)s.zero_sub, (unsigned)s.mul_neg_one, (unsigned)s.div_neg_one,
         (unsigned)s.mod_neg_one, (unsigned)s.div_zero_lhs,
         (unsigned)s.mod_zero_lhs, (unsigned)s.land_zero, (unsigned)s.lor_one,
         (unsigned)s.double_not, (unsigned)s.cmp_offset);
  printf("== the affine stack : collapse x%u , const x%u , reassoc-add x%u , "
         "reassoc-mul x%u , reassoc-lin x%u ==\n",
         (unsigned)s.affine_collapse, (unsigned)s.affine_const,
         (unsigned)s.reassoc_add, (unsigned)s.reassoc_mul,
         (unsigned)s.reassoc_lin);
  printf("== the analysis-use : %u constlike candidates , %u alias words ==\n",
         (unsigned)s.constlike_candidates, (unsigned)s.alias_words);
  printf("== the live words : impure/const %u , add %u , mult %u , lin %u , "
         "alias %u , select %u , poly %u , pure %u ==\n",
         (unsigned)s.word_histogram[0], (unsigned)s.word_histogram[1],
         (unsigned)s.word_histogram[2], (unsigned)s.word_histogram[3],
         (unsigned)s.word_histogram[4], (unsigned)s.word_histogram[5],
         (unsigned)s.word_histogram[6], (unsigned)s.word_histogram[7]);
}

// ------------------------------------------------------------- the test face

inline int run_optz_compiler_test() noexcept {
  const std::string_view demo1 = "y = 3;\n"
                                 "z = y*2;\n"
                                 "w = z+1;\n"
                                 "print(w);\n";
  const std::string_view demo2 = "x = input();\n"
                                 "print(x + 0);\n"
                                 "print(0 * x);\n"
                                 "print(x - x);\n"
                                 "print(1 * x);\n"
                                 "print(x / 1);\n";
  const std::string_view demo3 = "x = input();\n"
                                 "y = x;\n"
                                 "z = y;\n"
                                 "print(z);\n";
  const std::string_view demo4 = "x = input();\n"
                                 "c = input();\n"
                                 "if (c) { y = x; } else { y = x; }\n"
                                 "print(y);\n";
  const std::string_view demo5 = "x = input();\n"
                                 "y = input();\n"
                                 "z = x + y;\n"
                                 "print(x);\n";
  const std::string_view demo6 = "x = input();\n"
                                 "s = 0;\n"
                                 "i = 0;\n"
                                 "while (i < x) { s = s + i; i = i + 1; }\n"
                                 "print(s);\n";
  const std::string_view demo7 = "x = input();\n"
                                 "y = x*x;\n"
                                 "print(y - y);\n";
  // THE adf4f60 SEATS : the relax license unlock ( the stale word itself
  // gates the reassociation ) + the offset compare + the double-not + the
  // neg/guard family + the reassociation stack
  const std::string_view demo8 = "x = input();\n"
                                 "c = (x - x) + 5;\n"
                                 "y = c * (x * 2);\n"
                                 "print(y);\n";
  const std::string_view demo9 = "x = input();\n"
                                 "print((x + 1) < (x + 1));\n"
                                 "print((x + 1) < x);\n"
                                 "print(!(!(x < 3)));\n";
  const std::string_view demo10 = "x = input();\n"
                                  "print(0 / x);\n"
                                  "print(0 % x);\n"
                                  "print(x % 1);\n"
                                  "print(x % -1);\n"
                                  "print(0 - x);\n"
                                  "print(x * -1);\n"
                                  "print(x / -1);\n";
  const std::string_view demo11 = "x = input();\n"
                                  "print((x + 1) + 1);\n"
                                  "print((x * 2) * 3);\n"
                                  "print((x + 1) - 1);\n";
  // THE 0eae758 SEATS : the constant-predicate phi joins ( the unroll paid
  // at the def level ) + the impure guard 's honest refusal
  const std::string_view demo12 = "x = input();\n"
                                  "if (0) { y = x; } else { y = 9; }\n"
                                  "print(y);\n";
  const std::string_view demo13 = "while (0) { y = 9; }\n"
                                  "print(y);\n";
  const std::string_view demo14 = "c = input();\n"
                                  "x = input();\n"
                                  "if (c) { y = x; } else { y = 9; }\n"
                                  "print(y);\n";
  struct demo_t {
    std::string_view src;
    const char *name;
  };
  const demo_t demos[]{{demo1, "the const cascade seat"},
                       {demo2, "the algebraic identities seat"},
                       {demo3, "the copy chain seat"},
                       {demo4, "the trivial-phi join seat"},
                       {demo5, "the dead input seat"},
                       {demo6, "the loop seat"},
                       {demo7, "the poly fold seat"},
                       {demo8, "the relax license seat"},
                       {demo9, "the offset-compare + double-not seat"},
                       {demo10, "the neg + guard family seat"},
                       {demo11, "the reassociation stack seat"},
                       {demo12, "the const-cond phi join seat"},
                       {demo13, "the dead-loop phi join seat"},
                       {demo14, "the impure guard seat"}};
  const std::vector<int64_t> sample_pool{0, 1, -1, 3, 7, -5};
  std::vector<std::vector<int64_t>> samples{};
  for (int64_t v : sample_pool)
    samples.push_back({v, -v});

  uintlen_t failures = 0;
  for (const demo_t &demo : demos) {
    compiled_t c = compile(demo.src);
    if (!c.ok) {
      printf("FAIL %s : the compile\n", demo.name);
      ++failures;
      continue;
    }
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    std::string why{};
    if (!optz_differential(c, opt, samples, why)) {
      printf("FAIL %s : %s\n", demo.name, why.c_str());
      ++failures;
    } else {
      printf("PASS %s ( %u defs -> %u live , %u folds , %u copies , %u "
             "algebraic , %u phi joins , %u relaxed , %u dead assigns )\n",
             demo.name, (unsigned)o.st.defs, (unsigned)o.st.live,
             (unsigned)o.st.folds, (unsigned)o.st.copies,
             (unsigned)o.st.algebraic, (unsigned)o.st.trivial_phis,
             (unsigned)o.st.relaxed, (unsigned)o.st.dead_assigns);
    }
  }
  // the pinned seats : the exact optimized forms .
  {
    compiled_t c = compile(demo1);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const bool pass = 1 == opt.blocks[0].ops.size() &&
                      op_print == opt.blocks[0].ops[0].kind &&
                      ex_num == opt.blocks[0].ops[0].rhs.kind &&
                      7 == opt.blocks[0].ops[0].rhs.num;
    printf("%s the const cascade : the whole program is print ( 7 )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demo2);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const op_t &ops = opt.blocks[0].ops[0]; // t = input ( )
    uintlen_t bad = 0;
    bad += uintlen_t(op_assign != ops.kind);
    // +0 -> the temp itself ; 0*x -> the literal 0 ; x-x -> the literal 0 ;
    // 1*x + x/1 -> the temp itself ( the add / mul / div all redirected )
    bad += uintlen_t(ex_var != opt.blocks[0].ops[1].rhs.kind ||
                     ex_num != opt.blocks[0].ops[2].rhs.kind ||
                     0 != opt.blocks[0].ops[2].rhs.num ||
                     ex_num != opt.blocks[0].ops[3].rhs.kind ||
                     0 != opt.blocks[0].ops[3].rhs.num ||
                     ex_var != opt.blocks[0].ops[4].rhs.kind ||
                     ex_var != opt.blocks[0].ops[5].rhs.kind);
    const bool pass = !bad && o.st.algebraic == 5 && o.st.mul_zero == 1;
    printf("%s the identities : +0 / *0 / -self / *1 / /1 all collapsed\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demo3);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    // the whole program : t = input ( ) ; print ( t ) -- the chain + the
    // three assigns all collapsed onto the temp
    const bool pass = o.st.copies >= 2 && o.st.dead_assigns == 3 &&
                      2 == opt.blocks[0].ops.size() &&
                      ex_var == opt.blocks[0].ops[1].rhs.kind;
    printf("%s the copy chain : y + z + the assigns collapsed onto the temp\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demo4);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    // the join block 's print reads x 's temp straight ( the phi joined )
    const bool pass =
        o.st.trivial_phis >= 1 && ex_var == opt.blocks[2].ops[0].rhs.kind;
    printf("%s the trivial-phi join : y == x , the phi gone\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demo5);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    uintlen_t assigns = 0;
    for (const op_t &op : opt.blocks[0].ops)
      assigns += uintlen_t(op_assign == op.kind);
    // the two input temps stay ( the consumption order ) , x / y / z 's
    // assigns all die ( the input + the dead-value rules )
    const bool pass = o.st.dead_assigns == 3 && assigns == 2 &&
                      ex_var == opt.blocks[0].ops.back().rhs.kind;
    printf("%s the dead input : the assigns die , the consumption stays\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demo7);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const op_t &last = opt.blocks[0].ops.back();
    const bool pass =
        op_print == last.kind && ex_num == last.rhs.kind && 0 == last.rhs.num;
    printf("%s the poly fold : y - y ( y = x*x ) is print ( 0 )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // THE RELAX LICENSE SEAT : c folds to 5 mid-flight , the mul y = c * (
    // x * 2 ) keeps its compile-time poly seed ( both args were nonconst at
    // the probe ) -- the sweep 's own-label pins the stale word at poly ,
    // the affine license REFUSES it . THE RELAX PASS demotes the word poly
    // -> mult ( the motivating z = x * y with y constlike ) , the license
    // opens , the reassociation fires : c * ( x * 2 ) -> x * 10 . without
    // the relax the seat fails ( the license never widens ) .
    compiled_t c = compile(demo8);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const op_t &last = opt.blocks[0].ops.back();
    const bool shape =
        op_print == last.kind && ex_mul == last.rhs.kind &&
        2 == last.rhs.kids.size() && ex_var == last.rhs.kids[0].kind &&
        ex_num == last.rhs.kids[1].kind && 10 == last.rhs.kids[1].num;
    std::string why{};
    const bool pass = shape && o.st.relaxed == 1 && o.st.reassoc_mul >= 1 &&
                      optz_differential(c, opt, samples, why);
    printf("%s the relax license : the stale poly word demoted ( %u relaxed )"
           " , c * ( x * 2 ) -> x * 10 through the widened affine license\n",
           pass ? "PASS" : "FAIL", (unsigned)o.st.relaxed);
    failures += uintlen_t(!pass);
  }
  {
    // the offset comparisons : the identical-form compare ( delta 0 ,
    // exact always -- two DISTINCT defs , the same linear form ) + the
    // delta != 0 form ( the no-overflow domain , the recorded caveat ) +
    // the bool-origin double-not reading the boolean word itself .
    compiled_t c = compile(demo9);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    uintlen_t bad = 0;
    bad += uintlen_t(ex_num != opt.blocks[0].ops[1].rhs.kind ||
                     0 != opt.blocks[0].ops[1].rhs.num); // (x+1)<(x+1) : 0
    bad += uintlen_t(ex_num != opt.blocks[0].ops[2].rhs.kind ||
                     0 != opt.blocks[0].ops[2].rhs.num); // (x+1)<x : 0
    const op_t &third = opt.blocks[0].ops[3];
    // the double-not reads the boolean word : the ( x < 3 ) comparison
    bad += uintlen_t(op_print != third.kind || ex_lt != third.rhs.kind ||
                     2 != third.rhs.kids.size());
    const bool pass = !bad && o.st.cmp_offset >= 2 && o.st.double_not == 1;
    printf("%s the offset compares : the identical form -> 0 , the delta "
           "form -> the sign , the double-not reads the bool word\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // the neg + guard family : 0/x + 0%x + x%%1 + x%%-1 -> the literal 0 ,
    // 0-x + x*-1 + x/-1 -> the synthesized neg , the guarded div/mod
    // semantics carry the folds ( 0/x is 0 for EVERY x incl. x = 0 ) .
    compiled_t c = compile(demo10);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    uintlen_t bad = 0;
    for (uintlen_t p{1}; p <= 4; ++p)
      bad += uintlen_t(ex_num != opt.blocks[0].ops[p].rhs.kind ||
                       0 != opt.blocks[0].ops[p].rhs.num);
    for (uintlen_t p{5}; p <= 7; ++p)
      bad += uintlen_t(ex_neg != opt.blocks[0].ops[p].rhs.kind);
    const bool pass = !bad && o.st.div_zero_lhs == 1 &&
                      o.st.mod_zero_lhs == 1 && o.st.mod_one == 1 &&
                      o.st.mod_neg_one == 1 && o.st.zero_sub == 1 &&
                      o.st.mul_neg_one == 1 && o.st.div_neg_one == 1;
    printf("%s the neg + guard family : 0/x , 0%%x , x%%1 , x%%-1 -> 0 ; "
           "0-x , x*-1 , x/-1 -> the neg word\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // the reassociation stack : (x+1)+1 -> x+2 , (x*2)*3 -> x*6 , the
    // residue (x+1)-1 collapses to x itself .
    compiled_t c = compile(demo11);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const op_t &a = opt.blocks[0].ops[1];
    const op_t &m = opt.blocks[0].ops[2];
    const op_t &r = opt.blocks[0].ops[3];
    uintlen_t bad = 0;
    bad += uintlen_t(ex_add != a.rhs.kind || 2 != a.rhs.kids.size() ||
                     ex_num != a.rhs.kids[1].kind || 2 != a.rhs.kids[1].num);
    bad += uintlen_t(ex_mul != m.rhs.kind || 2 != m.rhs.kids.size() ||
                     ex_num != m.rhs.kids[1].kind || 6 != m.rhs.kids[1].num);
    bad += uintlen_t(ex_var != r.rhs.kind);
    const bool pass = !bad && o.st.reassoc_add >= 1 && o.st.reassoc_mul >= 1 &&
                      o.st.affine_collapse >= 1;
    printf("%s the reassociation : (x+1)+1 -> x+2 , (x*2)*3 -> x*6 , "
           "(x+1)-1 -> x\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // THE CONST-COND PHI JOIN ( the 0eae758 sketch ) : if ( 0 ) -- the
    // then arm 's arg slot is dead at runtime , the phi joins to the else
    // arm 's 9 -- the print is the literal 9 . the theoretical unroll paid
    // at the def level ( the ( args , pred ) set narrowed to the taken edge )
    compiled_t c = compile(demo12);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const op_t *last = nullptr;
    for (const block_t &blk : opt.blocks)
      for (const op_t &op : blk.ops)
        if (op_print == op.kind)
          last = &op;
    std::string why{};
    const bool pass = nullptr != last && ex_num == last->rhs.kind &&
                      9 == last->rhs.num && o.st.const_cond_phis >= 1 &&
                      optz_differential(c, opt, samples, why);
    printf("%s the const-cond phi join : if ( 0 ) joins to the else arm , "
           "print ( 9 )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // THE DEAD LOOP : while ( 0 ) -- the header phi 's latch slot dies ( the
    // backedge never runs ) , the join lands the ENTRY value ( the zero
    // read ) , the body dies with the differential green
    compiled_t c = compile(demo13);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const op_t *last = nullptr;
    for (const block_t &blk : opt.blocks)
      for (const op_t &op : blk.ops)
        if (op_print == op.kind)
          last = &op;
    std::string why{};
    const bool pass = nullptr != last && ex_num == last->rhs.kind &&
                      0 == last->rhs.num && o.st.const_cond_phis >= 1 &&
                      optz_differential(c, opt, samples, why);
    printf("%s the dead-loop phi join : while ( 0 ) joins to the entry "
           "value , print ( 0 )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // THE IMPURE GUARD NEVER JOINS ( the author 's dummy-input anchor , the
    // 0eae758 sketch 's conservative arm ) : the input-dependent cond keeps
    // the phi a select word -- no false join , the print reads the phi
    // temp , the differential green
    compiled_t c = compile(demo14);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const op_t *last = nullptr;
    for (const block_t &blk : opt.blocks)
      for (const op_t &op : blk.ops)
        if (op_print == op.kind)
          last = &op;
    std::string why{};
    const bool pass = nullptr != last && ex_var == last->rhs.kind &&
                      0 == o.st.const_cond_phis &&
                      optz_differential(c, opt, samples, why);
    printf("%s the impure guard : the input-dep cond never joins , the phi "
           "stays the select word\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  return int(failures);
}

// ------------------------------------------------------------- the fuzz face

// THE FUZZ : the random programs ( the assigns / the identity rhs patterns /
// the dead vars / the prints / the if / else / the counter-guarded whiles +
// THE adf4f60 IDIOMS : the reassoc chains , the offset comparisons , the
// neg + guard family , the double-nots , the same-arm branches ) -- the
// gate : the optimized program INTERPRETS to the original 's own output ,
// every print site , every sample ( the differential IS the criterion ) .
// deterministic ( the fixed seed , the bounded consts -- the machine stays
// in the no-overflow domain the offset identities are proven over ) .
inline int run_optz_compiler_fuzz(uintlen_t draws, uint64_t seed) noexcept {
  uint64_t lcg = seed;
  auto next_u = [&]() noexcept {
    lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
    return lcg >> 33;
  };
  auto pick = [&](uint64_t n) noexcept { return uintlen_t(next_u() % n); };
  const std::vector<std::string> names{"x", "y", "z", "w", "q"};
  const auto nm = [&]() noexcept -> const std::string & {
    return names[pick(names.size())];
  };
  const auto k = [&]() noexcept -> int64_t { // the bounded consts
    const int64_t v = int64_t(pick(51));
    return pick(2) ? v : -v;
  };
  uintlen_t failures = 0;
  optz_stats_t agg{};
  for (uintlen_t draw{}; draw < draws; ++draw) {
    std::string src{};
    uintlen_t stmts = 4 + pick(7);
    uintlen_t inputs_total = 0;
    for (uintlen_t s{}; s < stmts; ++s) {
      const std::string &v = nm();
      switch (pick(15)) {
      case 0: // the identity rhs
        src += v + " = " + nm() + (pick(2) ? " + 0;" : " * 1;") + "\n";
        break;
      case 1: // the sub pair ( sometimes the same var -- the dead rhs )
        src += v + " = " + nm() + " - " + (pick(3) ? v : std::string(nm())) +
               ";\n";
        break;
      case 2: { // the const soup
        const int64_t k1 = k(), k2 = k(), k3 = k();
        src += v + " = " + std::to_string(k1) + " * " + std::to_string(k2) +
               " + " + std::to_string(k3) + ";\n";
        break;
      }
      case 3: // the input
        src += v + " = input();\n";
        ++inputs_total;
        break;
      case 4: // the mixed rhs
        src += v + " = " + nm() + " * " + std::to_string(k()) + " + " + nm() +
               ";\n";
        break;
      case 5: // the print
        src += "print(" + nm() + ");\n";
        break;
      case 6: { // the reassoc chains ( the affine stack 's food )
        const int64_t k1 = k(), k2 = k();
        switch (pick(3)) {
        case 0:
          src += v + " = (" + nm() + " + " + std::to_string(k1) + ") + " +
                 std::to_string(k2) + ";\n";
          break;
        case 1:
          src += v + " = (" + nm() + " * " + std::to_string(k1) + ") * " +
                 std::to_string(k2) + ";\n";
          break;
        default:
          src += v + " = (" + nm() + " + " + std::to_string(k1) + ") - " +
                 std::to_string(k2) + ";\n";
          break;
        }
        break;
      }
      case 7: { // the offset comparison prints ( the delta + the identical
        // form -- the relax demoted words feed the license )
        const std::string &a = nm();
        const int64_t kk = k();
        if (0 == kk)
          break;
        const char *ops[] = {"<", "<=", ">", ">=", "==", "!="};
        if (pick(2))
          src += "print((" + a + " + " + std::to_string(kk) + ") " +
                 std::string(ops[pick(6)]) + " " + a + ");\n";
        else
          src += "print((" + a + " + " + std::to_string(kk) + ") " +
                 std::string(ops[pick(6)]) + " (" + a + " + " +
                 std::to_string(kk) + "));\n";
        break;
      }
      case 8: { // the neg + the guard family
        const std::string &a = nm();
        switch (pick(8)) {
        case 0:
          src += v + " = -(-" + a + ");\n";
          break;
        case 1:
          src += v + " = 0 - " + a + ";\n";
          break;
        case 2:
          src += v + " = " + a + " * -1;\n";
          break;
        case 3:
          src += v + " = " + a + " / -1;\n";
          break;
        case 4:
          src += v + " = " + a + " % 1;\n";
          break;
        case 5:
          src += v + " = 0 / " + a + ";\n";
          break;
        case 6:
          src += v + " = 0 % " + a + ";\n";
          break;
        default: {
          const int64_t div_k[3]{3, 5, 7};
          src += v + " = " + a + " / " + std::to_string(div_k[pick(3)]) + ";\n";
          break;
        }
        }
        break;
      }
      case 9: { // the double-not over a boolean word
        const std::string &a = nm();
        const std::string b = "_b" + std::string(1, char('a' + s));
        const std::string d = "_d" + std::string(1, char('a' + s));
        src += b + " = " + a + " < " + std::to_string(k()) + ";\n";
        src += d + " = !" + b + ";\n";
        src += v + " = !" + d + ";\n";
        break;
      }
      case 10: { // the same-arm branch ( the trivial-phi join )
        const std::string cc = "_c" + std::string(1, char('a' + s));
        src += cc + " = input();\n";
        ++inputs_total;
        const std::string &a = nm();
        src += "if (" + cc + ") { " + v + " = " + a + "; } else { " + v +
               " = " + a + "; }\n";
        break;
      }
      case 12: { // THE RELAX FOOD : the sub folds to a nonzero const
        // mid-flight , the outer mul 's compile-time seed said poly ( both
        // args nonconst at the probe ) -- the sweep 's own-label pins the
        // stale word , the relax pass demotes it , the license opens
        src += v + " = ((" + nm() + " - " + nm() + ") + 7) * " + nm() + ";\n";
        break;
      }
      case 13: { // THE CONSTANT-PREDICATE PHI ( the 0eae758 sketch ) : the
        // const guard 's never-taken arm dies at the def level -- the impure
        // guard ( the input-dep cond ) never joins
        switch (pick(3)) {
        case 0:
          src += "if (0) { " + v + " = " + nm() + "; } else { " + v + " = " +
                 nm() + "; }\n";
          break;
        case 1:
          src += "if (1) { " + v + " = " + nm() + "; } else { " + v + " = " +
                 nm() + "; }\n";
          break;
        default:
          src += "while (0) { " + v + " = " + nm() + "; }\n";
          break;
        }
        break;
      }
      default: { // the bounded loop ( the loop-carried phis )
        const std::string i = "_i" + std::string(1, char('a' + s));
        const uintlen_t bound = 1 + pick(4);
        src += i + " = 0;\n";
        src += "while (" + i + " < " + std::to_string(bound) + ") { " + v +
               " = " + v + " + " + i + "; " + i + " = " + i + " + 1; }\n";
        break;
      }
      }
    }
    if (!inputs_total)
      src += "q = input();\n";
    src += "print(" + nm() + ");\n";
    compiled_t c = compile(src);
    if (!c.ok) {
      // the generator 's reads-before-defs are the language 's zero reads --
      // a parse fail only ( never expected )
      printf("FAIL the draw %u : the compile\n", (unsigned)draw);
      ++failures;
      continue;
    }
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    std::string why{};
    std::vector<std::vector<int64_t>> samples{{0, 0, 0, 0, 0, 0},
                                              {1, 2, 3, 4, 5, 6},
                                              {-1, -2, -3, -4, -5, -6},
                                              {7, 0, -3, 1, 9, 2}};
    if (!optz_differential(c, opt, samples, why)) {
      printf("FAIL the draw %u : %s\n", (unsigned)draw, why.c_str());
      ++failures;
    }
    const optz_stats_t &s = o.st;
    agg.folds += s.folds;
    agg.copies += s.copies;
    agg.trivial_phis += s.trivial_phis;
    agg.algebraic += s.algebraic;
    agg.relaxed += s.relaxed;
    agg.reassoc_add += s.reassoc_add;
    agg.reassoc_mul += s.reassoc_mul;
    agg.reassoc_lin += s.reassoc_lin;
    agg.affine_collapse += s.affine_collapse;
    agg.affine_const += s.affine_const;
    agg.cmp_offset += s.cmp_offset;
    agg.cmp_self += s.cmp_self;
    agg.double_not += s.double_not;
    agg.zero_sub += s.zero_sub;
    agg.mul_neg_one += s.mul_neg_one;
    agg.div_neg_one += s.div_neg_one;
    agg.mod_one += s.mod_one;
    agg.mod_neg_one += s.mod_neg_one;
    agg.div_zero_lhs += s.div_zero_lhs;
    agg.mod_zero_lhs += s.mod_zero_lhs;
    agg.mul_zero += s.mul_zero;
    agg.mul_one += s.mul_one;
    agg.add_zero += s.add_zero;
    agg.sub_zero += s.sub_zero;
    agg.sub_self += s.sub_self;
    agg.div_one += s.div_one;
    agg.neg_neg += s.neg_neg;
    agg.dead_defs += s.dead_defs;
    agg.dead_assigns += s.dead_assigns;
    agg.defs += s.defs;
    agg.live += s.live;
    agg.ops_before += s.ops_before;
    agg.ops_after += s.ops_after;
    agg.mks += s.mks;
    agg.rounds += s.rounds;
  }
  printf("the fuzz : %u draws , %u failures\n", (unsigned)draws,
         (unsigned)failures);
  printf("the fuzz ledger : folds %u , copies %u , phi joins %u , relaxed "
         "%u , reassoc add %u / mul %u / lin %u , collapse %u , affine-const "
         "%u , cmp-offset %u , cmp-self %u , double-not %u ; the defs %u -> "
         "%u live ( %u mks ) , the ops %u -> %u\n",
         (unsigned)agg.folds, (unsigned)agg.copies, (unsigned)agg.trivial_phis,
         (unsigned)agg.relaxed, (unsigned)agg.reassoc_add,
         (unsigned)agg.reassoc_mul, (unsigned)agg.reassoc_lin,
         (unsigned)agg.affine_collapse, (unsigned)agg.affine_const,
         (unsigned)agg.cmp_offset, (unsigned)agg.cmp_self,
         (unsigned)agg.double_not, (unsigned)agg.defs, (unsigned)agg.live,
         (unsigned)agg.mks, (unsigned)agg.ops_before, (unsigned)agg.ops_after);
  return int(failures);
}

// ------------------------------------------------------------- the CLI face

inline int run_optz_main(int argc, char **argv) noexcept {
  if (argc < 2) {
    printf("usage : %s <program.mjz> [-fuzz draws seed]\n", argv[0]);
    return 0;
  }
  if (2 < argc && std::string_view(argv[1]) == "-fuzz")
    return run_optz_compiler_fuzz(uintlen_t(std::atoi(argv[2])),
                                  uint64_t(std::atoi(argv[3])));
  std::FILE *f = std::fopen(argv[1], "rb");
  if (!f) {
    printf("the file %s never opened\n", argv[1]);
    return 1;
  }
  std::string src{};
  char buf[4096];
  size_t got = 0;
  while ((got = std::fread(buf, 1, sizeof buf, f)))
    src.append(buf, got);
  std::fclose(f);
  compiled_t c = compile(src);
  if (!c.ok) {
    printf("the compile failed\n");
    return 1;
  }
  optz_t o = optimize(c);
  const program_t opt = o.build_optimized();
  printf("== the original ( %u blocks , %u defs ) ==\n",
         (unsigned)c.pg.blocks.size(), (unsigned)c.dg.defs.size());
  printf("== the optimized program ==\n");
  print_optz_listing(opt);
  print_optz_report(o);
  std::string why{};
  const std::vector<std::vector<int64_t>> samples{
      {0, 0, 0, 0}, {1, 2, 3, 4}, {-1, 5, 2, 7}};
  printf("== the differential : %s ==\n",
         optz_differential(c, opt, samples, why) ? "PASS" : why.c_str());
  return 0;
}

} // namespace mjz::graph_ns::test_ns::minijz_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_optz_compiler(int argc, char **argv) {
  return minijz_ns::run_optz_main(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_optz_compiler_FILE_
