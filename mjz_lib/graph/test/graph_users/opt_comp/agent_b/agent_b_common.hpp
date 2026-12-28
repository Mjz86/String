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
// agent_b_common.hpp -- THE ALGEBRA ENGINE ( the opt-comp competition seat ,
// agent b " the algebra engine " ) . the minijz front-end ( the include )
// builds the CFG + the SSA def graph ; THE OPTIMIZER IS THIS HEADER 'S OWN :
// an identity-driven fleet whose spine is the def-linear analysis sweep ( the
// sweep itself runs update_all_copy_targets -- the analysis 's own copyprop )
// + the algebraic peephole with the deep idiom catalog ( the offset
// comparisons + the zero/negative divisors + the bool-origin double-not +
// the phi joins + the power-of-two strength policy ) , + a LINEAR-FORM
// REASSOCIATION pass that normalizes every affine word to ( base , coeff ,
// const ) over the analysis 's own affine license ( only defs whose lattice
// word is_affine ( ) fire -- the impure / select / poly words never
// reassociate ) -- the cheap idioms fire first so their ledger credit stays
// their own , the affine stack catches what they leave -- + the const fold
// ( the interpreter 's own semantics -- the div guards ) + the DCE ( the
// prints / the conds / the input consumption as the roots ) + the rebuilt
// optimized program . THE DIFFERENTIAL IS THE CRITERION : the interpreted
// original == the interpreted optimized , every print site , every sample
// . the ledgers count every identity that fired .
#ifndef MJZ_SRC_GRAPH_USERS_opt_comp_agent_b_common_FILE_
#define MJZ_SRC_GRAPH_USERS_opt_comp_agent_b_common_FILE_
#include "../../../minijz_compiler.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns::algbr_ns {

// ------------------------------------------------------------- the ledgers

struct algbr_stats_t {
  // the program shape
  uintlen_t defs{}; // the entry defs ( before the engine 's own mks )
  uintlen_t live{}; // the survivors ( the engine 's mks included )
  uintlen_t dead_defs{};
  uintlen_t dead_assigns{};
  uintlen_t rounds{};
  uintlen_t sweeps{}; // the analysis make ( ) calls
  uintlen_t ops_before{};
  uintlen_t ops_after{};
  uintlen_t last_round_fires{}; // the fixpoint witness ( 0 at quiet )
  // the pass totals
  uintlen_t folds{};  // the value-fold hits ( non-literal defs )
  uintlen_t copies{}; // the analysis 's own copyprop adoptions
  uintlen_t trivial_phis{};
  // ---- the identity catalog ( every rewrite that fired ) ----
  // the base trio 's algebraic simplification
  uintlen_t add_zero{}, sub_zero{}, sub_self{}, mul_one{}, mul_zero{},
      div_one{}, mod_one{}, neg_neg{}, cmp_self{};
  // the theme 's deeper idioms
  uintlen_t zero_sub{}, mul_neg_one{}, div_neg_one{}, mod_neg_one{},
      div_zero_lhs{}, mod_zero_lhs{}, land_zero{}, lor_one{}, double_not{},
      cmp_offset{};
  // the affine reassociation stack ( the linear forms )
  uintlen_t affine_collapse{}, affine_const{}, reassoc_add{}, reassoc_mul{},
      reassoc_lin{};
  // the strength policy ( off in the fleet , fired in its own seat )
  uintlen_t mul_pow2{};
  uintlen_t sum() const noexcept {
    return add_zero + sub_zero + sub_self + mul_one + mul_zero + div_one +
           mod_one + neg_neg + cmp_self + zero_sub + mul_neg_one + div_neg_one +
           mod_neg_one + div_zero_lhs + mod_zero_lhs + land_zero + lor_one +
           double_not + cmp_offset + affine_collapse + affine_const +
           reassoc_add + reassoc_mul + reassoc_lin + mul_pow2 + trivial_phis +
           copies;
  }
};

// --------------------------------------------------- the linear form ( lin )
// value = sum ( coeff_i * base_i ) + c over the opaque bases ( the inputs ,
// the phis , the divs , the mods , the bools , the impure words ) . the
// arithmetic is the machine 's own wrapping ring ( Z / 2^64 ) -- the
// reassociation of + - * neg over it is exact , the coeffs saturate-guard
// ( a __int128 bound ) so the pathological programs simply refuse the
// rewrite instead of lying .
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

inline constexpr int64_t algbr_sat_v = (int64_t(1) << 58); // the saturation
inline bool algbr_ok_i128(__int128 v) noexcept {
  return v > -__int128(algbr_sat_v) && v < __int128(algbr_sat_v);
}

// ------------------------------------------------------------- the engine

struct algebra_t {
  const compiled_t *c{};
  def_graph_t *dg{};
  std::vector<la_def_t> words{};    // the last sweep 's words
  std::vector<uintlen_t> repl{};    // def -> the redirect ( self = none )
  std::vector<uint8_t> has_const{}; // def -> folded ?
  std::vector<int64_t> const_of{};
  std::vector<uint8_t> live{};        // the DCE verdict
  std::vector<uint8_t> phi_carrier{}; // the surviving phis ' runtime vars
  // the linear-form machinery ( per round )
  std::vector<uint8_t> lstate{}; // 0 unknown , 1 visiting , 2 done
  std::vector<lin_t> lins{};
  std::vector<uint8_t> lhas{}; // the round 's lin validity
  bool policy_mul_pow2{false}; // x*2 -> x+x ( the strength policy )
  algbr_stats_t st{};
  std::vector<uint8_t> color{}, fold_memo{};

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

  // the mk primitives : the reassociation 's synthesized words ( the seeds
  // are the lattice 's own -- the analysis re-classifies them next sweep )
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
    return d;
  }
  void grow(uintlen_t n) noexcept {
    // the resize keeps the new words at their defaults ( self-redirected ,
    // unfolded , dead , un-memoized )
    const uintlen_t old = uintlen_t(repl.size());
    repl.resize(n);
    has_const.resize(n);
    const_of.resize(n);
    color.resize(n);
    fold_memo.resize(n);
    live.resize(n);
    phi_carrier.resize(n);
    lstate.resize(n);
    lins.resize(n);
    lhas.resize(n);
    for (uintlen_t d = old; d < n; ++d)
      repl[d] = d;
  }

  // ------------------------------------------------------- the const fold
  // the gray/black walk ( the loop-carried cycle stays unfoldable ) . the
  // semantics ARE interp_t 's own -- the differential 's oracle : the
  // guarded div/mod fold to the guard 's 0 , the boolean family never
  // short-circuits .
  bool fold(uintlen_t d_raw) noexcept {
    const uintlen_t d = resolve(d_raw);
    if (has_const[d])
      return true;
    if (2 == color[d])
      return fold_memo[d];
    if (1 == color[d])
      return false;
    color[d] = 1;
    const bool out = fold_impl(d);
    color[d] = 2;
    fold_memo[d] = uint8_t(out);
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

  // -------------------------------------------------- the linear form pass
  // the round 's lins : a memo walk over the redirected + folded graph .
  // the bases : the inputs , the phis , the divs , the mods , the bools --
  // the words the affine algebra may not look through .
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
      if (!algbr_ok_i128(c))
        return false;
      out.terms.emplace_back(t.first, int64_t(c));
    }
    const __int128 cc = __int128(a.c) * k;
    if (!algbr_ok_i128(cc))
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
        if (!algbr_ok_i128(c))
          return false;
        out.terms.emplace_back(b.terms[j].first, int64_t(c));
        ++j;
      } else {
        const __int128 c =
            __int128(a.terms[i].second) + __int128(b.terms[j].second) * sign;
        if (!algbr_ok_i128(c))
          return false;
        if (0 != c)
          out.terms.emplace_back(a.terms[i].first, int64_t(c));
        ++i;
        ++j;
      }
    }
    const __int128 cc = __int128(a.c) + __int128(b.c) * sign;
    if (!algbr_ok_i128(cc))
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

  // THE REASSOCIATION : only the defs whose lattice word is_affine ( ) --
  // the analysis 's own license ( the impure / the select / the poly words
  // refuse ) . the single-base normal form ( base , coeff k , const c ) :
  //   k == 1 , c == 0 -> the base itself ( the collapse )
  //   k == 1         -> base + c          ( the (x+1)+1 -> x+2 seat )
  //   k != 1 , c == 0 -> base * k         ( the (x*2)*3 -> x*6 seat )
  //   k != 1         -> ( base * k ) + c  ( the linear form )
  // a rewrite fires only when it is STRICTLY cheaper ( the strict '>' is
  // the termination proof : the synthesized word is smaller than the tree
  // it replaces , the rounds can only descend ) .
  void affine_pass() noexcept {
    const uintlen_t n = uintlen_t(dg->defs.size());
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
  // the catalog : the base trio 's identities + the theme 's deeper ones .
  // the div/mod family never folds a zero divisor ( the interpreter 's own
  // guard : b ? a / b : 0 -- the 0-lhs identities hold under the guard too )
  // ; the offset comparisons ride the linear forms ( the no-overflow domain
  // , the pinned + the fuzz seats keep the machine there ) .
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
      const auto redirect = [&](uintlen_t to) noexcept { repl[d] = to; };
      const auto fold_to = [&](int64_t v) noexcept {
        has_const[d] = 1;
        const_of[d] = v;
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
        else if (policy_mul_pow2 && d < st.defs &&
                 (arg_is(0, 2) || arg_is(1, 2))) {
          // x*2 == x+x over the wrapping ring ( both are the doubling map
          // mod 2^64 ) -- the strength policy , off in the fleet runs
          const uintlen_t x = arg_is(0, 2) ? r.args[1] : r.args[0];
          redirect(mk_add(x, x));
          st.mul_pow2++;
        }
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
          // const ( lhs == rhs + delta ) -> the truth is delta 's sign .
          lin_t A{}, B{};
          int64_t delta{};
          if (lin_of(r.args[0], A) && lin_of(r.args[1], B) && A.same_terms(B) &&
              algbr_ok_i128(__int128(A.c) - B.c)) {
            delta = A.c - B.c;
            if (0 != delta) {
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
                v = 0;
                break;
              case ex_ne:
                v = 1;
                break;
              default:
                v = 0;
                break;
              }
              fold_to(v);
              st.cmp_offset++;
            }
          }
        }
        break;
      }
      case def_rec_t::ev_phi: {
        // the trivial-phi join : all the non-self args resolve to ONE def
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

  // ------------------------------------------------------------- the rounds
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
      words = la_draft_t::make(forest, seeds).analysis_of_def;
      st.sweeps++;
      const uintlen_t before = st.sum();
      // ( 2 ) the copyprop adoption ( the sweep 's own collapsed targets )
      const uintlen_t n_words = uintlen_t(dg->defs.size());
      for (uintlen_t d{}; d < n_words; ++d) {
        if (repl[d] != d || has_const[d])
          continue;
        const la_def_t &w = words[d];
        if (!w.is_alias())
          continue;
        const uintlen_t t = w.target();
        if (d != t) {
          repl[d] = t;
          st.copies++;
        }
      }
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
      // ( 5 ) the linear-form reassociation ( the affine license ) : what
      // the cheap idioms left , the deep stack normalizes
      affine_pass();
      // the redirected defs never keep a stale const
      for (uintlen_t d{}; d < dg->defs.size(); ++d)
        if (repl[d] != d)
          has_const[d] = 0;
      st.last_round_fires = st.sum() - before;
      uintlen_t new_folds{};
      for (uintlen_t d{}; d < dg->defs.size(); ++d)
        new_folds += uintlen_t(has_const[d] && d < st.defs
                                   ? def_rec_t::ev_const != dg->defs[d].eval
                                   : false);
      const bool folded = new_folds != st.folds;
      st.folds = new_folds;
      if (0 == st.last_round_fires && !folded)
        break;
      if (st.rounds >= 12)
        break;
    }
    dce();
  }

  // ------------------------------------------------------------------- the
  // DCE -- the roots : every print site , every cond site , EVERY input def
  // ( the consumption order is observable -- a dead input is still consumed
  // ) + the uninit word . the sweep rides the redirect : the use lands on
  // the eventual def , the redirected + the folded defs ' own args die with
  // them .
  void dce() noexcept {
    live.assign(dg->defs.size(), 0);
    const auto mark = [&](auto &&self, uintlen_t d) noexcept {
      d = resolve(d);
      if (live[d])
        return;
      live[d] = 1;
      if (has_const[d])
        return;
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
    mark_phi_carriers();
  }

  // the phi carriers : a SURVIVING phi reads its VAR at runtime -- every
  // assign-def that feeds one ( directly or through phi chains ) must EMIT
  // even when the def-level passes would drop it .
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

  std::vector<std::string> temp_of{};        // def -> the input temp 's name
  std::vector<std::string> phi_temp_of{};    // a surviving phi -> its temp
  std::vector<std::string> assign_temp_of{}; // an emitted assign -> its temp

  uintlen_t temp_var_id(program_t &opt, uintlen_t d) noexcept {
    if (!temp_of[d].empty())
      return opt.find_var(temp_of[d]);
    const std::string name = std::to_string(d); // digits : never a source id
    temp_of[d] = name;
    return opt.var_of(name);
  }

  expr_t expr_of(uintlen_t d_raw, bool inline_self) noexcept;

  // ------------------------------------------------- the optimized program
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
      // the input temps : the home block 's head , the def-id order ( the
      // consumption order is the observable contract )
      for (uintlen_t d{}; d < dg->defs.size(); ++d)
        if (def_rec_t::ev_input == dg->defs[d].eval && live[d] &&
            dg->defs[d].block == b) {
          op_t op{op_assign, temp_var_id(opt, d), {}};
          op.rhs.kind = ex_input;
          blk.ops.push_back(std::move(op));
        }
      // THE PHI TEMPS ( the e51099b port -- the adf4f60 fuzz find 's own
      // shape , caught here by the big-program corpus ) : every surviving
      // phi materializes at ITS home block 's head -- the assign reads the
      // var BEFORE the block 's own ops rebind it ( the incoming value IS
      // the phi 's semantics ) , every later leaf reads the captured temp
      // never the rebound var ( the def-id order keeps the phis '
      // interdependence stable ) .
      for (uintlen_t d{}; d < dg->defs.size(); ++d) {
        if (def_rec_t::ev_phi != dg->defs[size_t(d)].eval || repl[d] != d ||
            !live[d] || has_const[d] || dg->defs[size_t(d)].block != b)
          continue;
        const std::string name = std::to_string(d);
        phi_temp_of[size_t(d)] = name;
        op_t o{op_assign, opt.var_of(name), {}};
        o.rhs.kind = ex_var;
        o.rhs.name = pg.var_names[dg->defs[size_t(d)].var];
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
          const bool reads_as_name = repl[d] == d && live[d] && !has_const[d] &&
                                     def_rec_t::ev_input != dg->defs[d].eval;
          if (!reads_as_name && !phi_carrier[d]) {
            st.dead_assigns++;
            continue;
          }
          // THE ASSIGN TEMPS ( the assign-leaf read-back cure , the
          // phi-temps twin ) : the assign writes the DEF 's OWN TEMP ( the
          // digits , written exactly once -- the SSA-faithful rename , a
          // later leaf that reads this def through a redirect can never
          // follow a rebinding ) + the phi carriers keep the VAR write (
          // the phi 's runtime carrier -- the phi temps read the var at
          // their home heads ) . the names ride the STABLE member ( the
          // expr_t leaf is a string_view -- a to_string temporary dangles )
          const std::string &dtemp = assign_temp_of[size_t(d)] =
              std::to_string(d);
          op_t o{op_assign, opt.var_of(dtemp), {}};
          o.rhs = expr_of(d, true);
          blk.ops.push_back(std::move(o));
          if (phi_carrier[d]) {
            op_t c{op_assign, op.var, {}};
            c.rhs.kind = ex_var;
            c.rhs.name = dtemp;
            blk.ops.push_back(std::move(c));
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
};

// the expression rebuild : the leaves r the folded literals , the input
// temps , the phi vars , the assign-live vars ; the inline bodies recurse .
inline expr_t algebra_t::expr_of(uintlen_t d_raw, bool inline_self) noexcept {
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
    // the var may be REBOUND after the phi 's home , a leaf that reads
    // the var at the read point would follow the rebinding .
    e.kind = ex_var;
    e.name = phi_temp_of[size_t(d)];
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
  const auto kind_of = [&]() noexcept -> expr_k_e {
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
// THE CRITERION : the interpreted original == the interpreted optimized ,
// every print site , every sample . returns the failures , fills the checks .
inline uintlen_t
algbr_differential(const compiled_t &c, const program_t &opt,
                   const std::vector<std::vector<int64_t>> &samples,
                   std::string &why, uintlen_t &checks,
                   uintlen_t &prints_compared) noexcept {
  uintlen_t failures = 0;
  checks = uintlen_t(samples.size());
  prints_compared = 0;
  for (const std::vector<int64_t> &in : samples) {
    interp_t it{&c.pg, {}, &in, {}, {}, {}};
    it.run();
    interp_t jt{&opt, {}, &in, {}, {}, {}};
    jt.run();
    if (it.prints.size() != jt.prints.size()) {
      why = "the print-site count mismatch";
      ++failures;
      continue;
    }
    for (uintlen_t s{}; s < it.prints.size(); ++s) {
      prints_compared++;
      if (it.prints[s].second != jt.prints[s].second) {
        why = "the site " + std::to_string(s) +
              " : the optimized != the interpreted original";
        ++failures;
        break;
      }
    }
  }
  return failures;
}

// ------------------------------------------------------------- the report

inline void expr_to_text(const expr_t &e, std::string &out) noexcept {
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
    expr_to_text(e.kids[0], out);
    out += ")";
    return;
  }
  if (ex_not == e.kind) {
    out += "(!";
    expr_to_text(e.kids[0], out);
    out += ")";
    return;
  }
  out += "(";
  expr_to_text(e.kids[0], out);
  out += sym(e.kind);
  expr_to_text(e.kids[1], out);
  out += ")";
}

inline void print_algbr_listing(const program_t &opt) noexcept {
  for (uintlen_t b{}; b < opt.blocks.size(); ++b) {
    printf("b%u:", (unsigned)b);
    for (const op_t &op : opt.blocks[b].ops) {
      std::string s{};
      expr_to_text(op.rhs, s);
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

inline void print_algbr_report(const algebra_t &o) noexcept {
  const algbr_stats_t &s = o.st;
  printf("== the algebra engine : %u rounds , %u analysis sweeps , the last "
         "round fired %u ==\n",
         (unsigned)s.rounds, (unsigned)s.sweeps, (unsigned)s.last_round_fires);
  printf("== the defs : %u entry , %u live ( %u engine mks ) , %u dead ; %u "
         "dead assigns ; the ops %u -> %u ==\n",
         (unsigned)s.defs, (unsigned)s.live,
         (unsigned)(uintlen_t(o.dg->defs.size()) > s.defs
                        ? uintlen_t(o.dg->defs.size()) - s.defs
                        : 0),
         (unsigned)s.dead_defs, (unsigned)s.dead_assigns,
         (unsigned)s.ops_before, (unsigned)s.ops_after);
  printf("== the passes : %u folds , %u copies ( the analysis 's own ) , %u "
         "trivial-phi joins ==\n",
         (unsigned)s.folds, (unsigned)s.copies, (unsigned)s.trivial_phis);
  printf("== the base identities : add0 x%u , sub0 x%u , subself x%u , mul1 "
         "x%u , mul0 x%u , div1 x%u , mod1 x%u , negneg x%u , cmpself x%u ==\n",
         (unsigned)s.add_zero, (unsigned)s.sub_zero, (unsigned)s.sub_self,
         (unsigned)s.mul_one, (unsigned)s.mul_zero, (unsigned)s.div_one,
         (unsigned)s.mod_one, (unsigned)s.neg_neg, (unsigned)s.cmp_self);
  printf("== the theme idioms : zero-sub x%u , mul-neg1 x%u , div-neg1 x%u , "
         "mod-neg1 x%u , 0/x x%u , 0%%x x%u , land0 x%u , lor1 x%u , "
         "double-not x%u , cmp-offset x%u , mul-pow2 x%u ==\n",
         (unsigned)s.zero_sub, (unsigned)s.mul_neg_one, (unsigned)s.div_neg_one,
         (unsigned)s.mod_neg_one, (unsigned)s.div_zero_lhs,
         (unsigned)s.mod_zero_lhs, (unsigned)s.land_zero, (unsigned)s.lor_one,
         (unsigned)s.double_not, (unsigned)s.cmp_offset, (unsigned)s.mul_pow2);
  printf("== the affine stack : collapse x%u , const x%u , reassoc-add x%u , "
         "reassoc-mul x%u , reassoc-lin x%u ==\n",
         (unsigned)s.affine_collapse, (unsigned)s.affine_const,
         (unsigned)s.reassoc_add, (unsigned)s.reassoc_mul,
         (unsigned)s.reassoc_lin);
}

// ------------------------------------------------------ the optimize faces
// NOTE : algebra_t takes a NON-const compiled_t -- the reassociation 's mk
// words append to the def graph ( the rounds ' sweeps re-forest the rows ) .
inline algebra_t optimize_algebra(compiled_t &c,
                                  bool policy_mul_pow2 = false) noexcept {
  algebra_t o{};
  o.c = &c;
  o.dg = &c.dg;
  o.policy_mul_pow2 = policy_mul_pow2;
  o.run();
  return o;
}

} // namespace mjz::graph_ns::test_ns::minijz_ns::algbr_ns
#endif // MJZ_SRC_GRAPH_USERS_opt_comp_agent_b_common_FILE_
