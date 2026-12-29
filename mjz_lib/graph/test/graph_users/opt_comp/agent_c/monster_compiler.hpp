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
// monster_compiler.hpp -- THE VERIFICATION MONSTER ( the oc_c seat of the
// opt_comp round ) . the theme is TRUST : the optimizer is the full trio (
// copy-propagation + algebraic simplification + constant folding + DCE )
// and the crown is the PROOF depth -- the optimized program must behave
// EXACTLY like the interpreted original ( every print site , every sample ,
// the input-cursor consumption order included ) . the engine : the
// library 's own ssa_linear_analysis sweep per round ( update_all_copy_
// targets IS the copy-prop -- the alias words ' collapsed targets ) over
// refined seeds , then MY OWN monotone lattice const-prop ( the
// interpreter 's exact semantics -- the guarded div/mod fold to the guard
// 's 0 , the phi agreement , the never-short-circuit booleans ) , then the
// trap-aware algebraic peephole ( x+0 / x*1 / x*0 / x-x / x/1 / --x / the
// same-arg comparisons / x%x -> 0 / 0/x -> 0 / x%1 -> 0 / 0&&x -> 0 /
// 1||x -> 1 -- and THE TRAP : x/x is NEVER folded , the zero guard
// answers 0 at x=0 ) , the trivial-phi joins ( phi ( a , a ) -> a ) , the
// pure-def cse dedup , the standing contract gate ( make == make_oracle
// over the FINAL seeds -- the eager == fixpoint criterion , counted ) ,
// the mark-sweep DCE ( the roots : the print sites + the cond sites +
// EVERY input def -- the consumption order is observable , a dead input is
// still consumed -- + the uninit word ) , the phi-carrier rule ( a def
// feeding a SURVIVING phi keeps its assign : the phi reads the VAR at
// runtime ; MY refinement : a FOLDED phi never reads its var , so it needs
// no carriers ) , then the rebuilt optimized program ( the input temps at
// their home block 's head in def-id order , the assign-live leaves read
// back as their var , the phis read back as their var , everything else
// inlined ) . THE DIFFERENTIAL : the prints ' count + per-site value +
// the input CURSOR equality , over the edge samples ( 0 , 1 , -1 , large ,
// negatives ) , every seat , every fuzz draw -- the exact check counts r
// ledgered . the fuzz face ( the adversarial generator : the trap catalog
// -- dead inputs , loop-carried phis , equal / unequal branch joins , deep
// const cascades , div / mod guards , uninit reads , same-arg cmps , copy
// chains , neg chains , the mixed trees ) lives in monster_fuzz.hpp . the
// driver : any TU includes this header + calls run_agent_c_comp_test ( )
// ( 0 on pass ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_opt_comp_agent_c_monster_compiler_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_opt_comp_agent_c_monster_compiler_FILE_
#include "../../../minijz_compiler.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns {

// ------------------------------------------------------------- the ledgers

struct monster_stats_t {
  // the program shape ( before -> after )
  uintlen_t defs{};
  uintlen_t live{};
  uintlen_t dead_defs{};
  uintlen_t dead_assigns{};
  uintlen_t ops_before{};
  uintlen_t ops_after{};
  uintlen_t rounds{};
  uintlen_t sweeps{};         // the make ( ) calls ( the library 's own work )
  uintlen_t lattice_passes{}; // the const-prop rounds inside MY lattice
  // the pass ledgers
  uintlen_t folds{};        // the non-literal defs holding a const at the end
  uintlen_t fold_events{};  // every const that ever landed
  uintlen_t copies{};       // the alias adoptions ( the analysis 's copyprop )
  uintlen_t algebraic{};    // the peephole redirects + folds
  uintlen_t trivial_phis{}; // the phi joins collapsed
  uintlen_t cse_hits{};     // the pure-def dedups ( MY cse face )
  // the identity breakdown
  uintlen_t add_zero{}, mul_one{}, mul_zero{}, sub_zero{}, sub_self{},
      div_one{}, neg_neg{}, cmp_self{}, mod_self{}, mod_one{}, div_zero_lhs{},
      mod_zero_lhs{}, land_zero{}, lor_one{};
  // the analysis-use ledger ( the " how useful is the engine " answer )
  uintlen_t constlike_candidates{}, alias_words{};
  uintlen_t word_histogram[8]{}; // the final words over the live defs
  // the trust ledger
  uintlen_t contract_checks{}; // the make == make_oracle gates over the
                               // refined seeds
  uintlen_t contract_failures{};
};

struct monster_ledger_t {
  uintlen_t sample_runs{};   // the interpreted pairs ( original , optimized )
  uintlen_t count_checks{};  // the print-count comparisons
  uintlen_t site_checks{};   // the per-site value comparisons
  uintlen_t cursor_checks{}; // the input-cursor ( consumption order ) ones
};

// the fuzz face 's report ( filled by run_agent_c_fuzz , printed by the
// test face ) .
struct monster_fuzz_report_t {
  uintlen_t draws{};
  monster_ledger_t ledger{};
  uintlen_t trap_hits[12]{};
  uintlen_t failures{};
  // the fuzz 's own measured wins ( the aggregate over the draws )
  uintlen_t defs{}, live{}, ops_before{}, ops_after{}, dead_assigns{};
  uintlen_t folds{}, copies{}, algebraic{}, trivial_phis{}, cse_hits{};
  uintlen_t rounds{}, sweeps{};
};

// the definition rides the sibling header ( monster_fuzz.hpp -- a
// MUTUAL pair : it needs this header 's monster_t , this header needs
// its run_agent_c_fuzz body . the per-file TU ask ( the 49th round )
// compiles the PAIR in one TU -- the generated wrapper includes both ,
// exactly as the old door did ) .
inline int run_agent_c_fuzz(uintlen_t draws, uint64_t seed,
                            monster_fuzz_report_t *rep = nullptr) noexcept;

// ------------------------------------------------------------- the optimizer

// the const intern for the refined seeds : the analysis 's const word only
// needs a NONZERO index ( the classification face -- make_const ( 0 ) would
// read as impure ) , so the encoding is opaque + injective : 2|v|+2 for
// v <= 0 , 2v+1 for v > 0 .
MJZ_CX_FN uintlen_t monster_const_intern(int64_t v) noexcept {
  return v > 0 ? uintlen_t(2 * v) + 1 : uintlen_t(2 * uint64_t(-v)) + 2;
}

struct monster_t {
  const compiled_t *c{};
  const def_graph_t *dg{};
  std::vector<la_def_t> words{};      // the last sweep 's words
  std::vector<uintlen_t> repl{};      // def -> the redirect ( self = none )
  std::vector<uint8_t> has_const{};   // def -> folded ?
  std::vector<int64_t> const_of{};    // def -> the folded value
  std::vector<uint8_t> live{};        // the DCE verdict
  std::vector<uint8_t> phi_carrier{}; // the surviving phis ' runtime vars
  std::vector<uint8_t> has_assign{};  // the def is an assign op 's own def
  std::vector<std::string> temp_of{}; // def -> the input temp 's name
  monster_stats_t st{};

  MJZ_CX_FN uintlen_t resolve(uintlen_t d) const noexcept {
    for (uintlen_t hops{}; repl[d] != d; d = repl[d])
      asserts(hops++ < repl.size() + 1);
    return d;
  }

  MJZ_CX_FN bool kconst(uintlen_t d, int64_t &out) const noexcept {
    d = resolve(d);
    if (!has_const[d])
      return false;
    out = const_of[d];
    return true;
  }

  // ------------------------------------------------- MY const-prop lattice
  // the monotone rounds over the def graph : a def gains a const only from
  // args whose consts already landed , the semantics ARE the interpreter 's
  // own ( the differential 's oracle ) : the guarded div / mod answer the
  // guard 's 0 , the booleans never short-circuit , the phi folds only on
  // the full agreement ( the self back-edge args skip -- a cycle reads as
  // unfoldable ) . a def that is redirected never folds again ( its value
  // rides the redirect ) .
  bool try_fold(uintlen_t d) noexcept {
    if (repl[d] != d || has_const[d])
      return false;
    const def_rec_t &r = dg->defs[d];
    const auto set_c = [&](int64_t v) noexcept {
      has_const[d] = 1;
      const_of[d] = v;
      return true;
    };
    int64_t a{}, b{};
    switch (r.eval) {
    case def_rec_t::ev_const:
      return set_c(r.num);
    case def_rec_t::ev_input:
      return false;
    case def_rec_t::ev_copy: {
      const uintlen_t t = resolve(r.args[0]);
      if (!has_const[t])
        return false;
      return set_c(const_of[t]);
    }
    case def_rec_t::ev_add:
      return kconst(r.args[0], a) && kconst(r.args[1], b) && set_c(a + b);
    case def_rec_t::ev_sub:
      return kconst(r.args[0], a) && kconst(r.args[1], b) && set_c(a - b);
    case def_rec_t::ev_mul:
      return kconst(r.args[0], a) && kconst(r.args[1], b) && set_c(a * b);
    case def_rec_t::ev_div:
      if (!kconst(r.args[0], a) || !kconst(r.args[1], b))
        return false;
      return set_c(b ? a / b : 0); // the guard 's own 0
    case def_rec_t::ev_mod:
      if (!kconst(r.args[0], a) || !kconst(r.args[1], b))
        return false;
      return set_c(b ? a % b : 0);
    case def_rec_t::ev_neg:
      return kconst(r.args[0], a) && set_c(-a);
    case def_rec_t::ev_phi: {
      bool any = false;
      int64_t agree{};
      for (uintlen_t a_i : r.args) {
        const uintlen_t t = resolve(a_i);
        if (t == d)
          continue; // the self back edge : the loop-carried skip
        if (!has_const[t])
          return false;
        const int64_t v = const_of[t];
        if (!any) {
          agree = v;
          any = true;
        } else if (agree != v)
          return false;
      }
      return any ? set_c(agree) : false;
    }
    default: { // ev_bool : the recorded sub-kind , both operands always fold
      if (def_rec_t::ev_bool != r.eval)
        return false;
      if (r.args.empty() || !kconst(r.args[0], a))
        return false;
      if (r.args.size() > 1 && !kconst(r.args[1], b))
        return false;
      switch (r.boole) {
      case ex_not:
        return set_c(!a);
      case ex_land:
        return set_c(!!a && !!b);
      case ex_lor:
        return set_c(!!a || !!b);
      case ex_lt:
        return set_c(a < b);
      case ex_le:
        return set_c(a <= b);
      case ex_gt:
        return set_c(a > b);
      case ex_ge:
        return set_c(a >= b);
      case ex_eq:
        return set_c(a == b);
      case ex_ne:
        return set_c(a != b);
      default:
        return false;
      }
    }
    }
    return false;
  }

  uintlen_t lattice_fold() noexcept {
    const uintlen_t n = uintlen_t(dg->defs.size());
    uintlen_t hits{};
    for (bool again = true; again;) {
      again = false;
      ++st.lattice_passes;
      for (uintlen_t d{}; d < n; ++d) {
        if (has_const[d] || repl[d] != d)
          continue;
        if (!try_fold(d))
          continue;
        ++hits;
        ++st.fold_events;
        again = true;
      }
      if (st.lattice_passes > n + 2)
        break; // the monotone bound ( a cycle never lands a const )
    }
    return hits;
  }

  // ------------------------------------------------- the algebraic peephole
  // THE TRAP SET : x/x is never folded ( the zero guard answers 0 at x=0 ,
  // a naive 1 would fail the x=0 sample ) ; x%x IS always 0 ( x==0 -> the
  // guard 's 0 ) ; 0/x and 0%x r always the guard 's 0 ; x%1 is always 0 ;
  // the same-arg comparisons fold to their truth ; 0&&x answers 0 and
  // 1||x answers 1 ( the family never short-circuits , the input 's
  // consumption rides the DCE 's input roots -- the consumption order is
  // preserved at the block head ) .
  void algebraic_pass() noexcept {
    for (uintlen_t d{}; d < dg->defs.size(); ++d) {
      if (repl[d] != d || has_const[d])
        continue;
      const def_rec_t &r = dg->defs[d];
      const auto arg_is = [&](uintlen_t i, int64_t v) noexcept {
        int64_t x{};
        return r.args.size() > i && kconst(r.args[i], x) && x == v;
      };
      const auto same_two = [&]() noexcept {
        return r.args.size() > 1 && resolve(r.args[0]) == resolve(r.args[1]);
      };
      const auto redirect = [&](uintlen_t to) noexcept {
        repl[d] = to;
        ++st.algebraic;
      };
      const auto fold_to = [&](int64_t v) noexcept {
        has_const[d] = 1;
        const_of[d] = v;
        ++st.algebraic;
      };
      switch (r.eval) {
      case def_rec_t::ev_add:
        if (arg_is(1, 0)) {
          redirect(r.args[0]);
          ++st.add_zero;
        } else if (arg_is(0, 0)) {
          redirect(r.args[1]);
          ++st.add_zero;
        }
        break;
      case def_rec_t::ev_sub:
        if (arg_is(1, 0)) {
          redirect(r.args[0]);
          ++st.sub_zero;
        } else if (same_two()) {
          fold_to(0);
          ++st.sub_self;
        }
        break;
      case def_rec_t::ev_mul:
        if (arg_is(1, 1)) {
          redirect(r.args[0]);
          ++st.mul_one;
        } else if (arg_is(0, 1)) {
          redirect(r.args[1]);
          ++st.mul_one;
        } else if (arg_is(1, 0) || arg_is(0, 0)) {
          fold_to(0);
          ++st.mul_zero;
        }
        break;
      case def_rec_t::ev_div:
        // THE TRAP : x / x is NEVER one -- the zero guard answers 0 at
        // x = 0 . the /1 and the 0/x forms r the sound ones .
        if (arg_is(1, 1)) {
          redirect(r.args[0]);
          ++st.div_one;
        } else if (arg_is(0, 0)) {
          fold_to(0);
          ++st.div_zero_lhs;
        }
        break;
      case def_rec_t::ev_mod:
        if (arg_is(1, 1)) {
          fold_to(0);
          ++st.mod_one;
        } else if (arg_is(0, 0)) {
          fold_to(0);
          ++st.mod_zero_lhs;
        } else if (same_two()) {
          fold_to(0);
          ++st.mod_self;
        }
        break;
      case def_rec_t::ev_neg: {
        const uintlen_t inner = resolve(r.args[0]);
        if (def_rec_t::ev_neg == dg->defs[inner].eval && !has_const[inner] &&
            repl[inner] == inner) {
          redirect(dg->defs[inner].args[0]);
          ++st.neg_neg;
        }
        break;
      }
      case def_rec_t::ev_bool: {
        if (r.args.size() > 1 && same_two()) {
          bool truth = false;
          switch (r.boole) {
          case ex_lt:
          case ex_gt:
          case ex_ne:
            truth = false;
            break;
          default: // le , ge , eq : the reflex truth
            truth = true;
            break;
          }
          fold_to(truth ? 1 : 0);
          ++st.cmp_self;
        } else if (ex_land == r.boole && r.args.size() > 1 &&
                   (arg_is(0, 0) || arg_is(1, 0))) {
          fold_to(0);
          ++st.land_zero;
        } else if (ex_lor == r.boole && r.args.size() > 1 &&
                   (arg_is(0, 1) || arg_is(1, 1))) {
          fold_to(1);
          ++st.lor_one;
        }
        break;
      }
      default:
        break;
      }
    }
  }

  // ------------------------------------------- the trivial-phi joins
  // phi ( a , a , ... ) -> a : every non-self arg resolves to ONE def ( the
  // copies already collapsed ) . the self back-edge args r skipped -- a
  // loop-carried phi keeps its runtime var .
  void trivial_phi_pass() noexcept {
    for (uintlen_t d{}; d < dg->defs.size(); ++d) {
      if (repl[d] != d || has_const[d])
        continue;
      if (def_rec_t::ev_phi != dg->defs[d].eval)
        continue;
      uintlen_t first = uintlen_t(-1);
      bool joins = true;
      for (uintlen_t a_i : dg->defs[d].args) {
        const uintlen_t t = resolve(a_i);
        if (t == d)
          continue;
        if (uintlen_t(-1) == first)
          first = t;
        else if (first != t)
          joins = false;
      }
      if (joins && uintlen_t(-1) != first && first != d) {
        repl[d] = first;
        ++st.trivial_phis;
      }
    }
  }

  // ------------------------------------------- the pure-def cse dedup
  // MY cse face : two pure defs with the same ( kind , sub-kind , constant ,
  // resolved args ) r the same value -- the later one redirects to the
  // first . the inputs ( impure ) + the phis ( position-bound ) never dedup .
  void cse_pass() noexcept {
    std::map<std::tuple<uint64_t, int64_t, std::vector<uintlen_t>>, uintlen_t>
        seen{};
    for (uintlen_t d = 1; d < dg->defs.size(); ++d) { // 0 = the uninit word
      if (repl[d] != d || has_const[d])
        continue;
      const def_rec_t &r = dg->defs[d];
      if (def_rec_t::ev_input == r.eval || def_rec_t::ev_phi == r.eval)
        continue;
      std::vector<uintlen_t> args{};
      for (uintlen_t a_i : r.args)
        args.push_back(resolve(a_i));
      const uint64_t kind = uint64_t(r.eval) | (uint64_t(r.boole) << 16);
      const auto key = std::make_tuple(kind, r.num, std::move(args));
      const auto it = seen.find(key);
      if (seen.end() != it) {
        repl[d] = it->second;
        ++st.cse_hits;
        continue;
      }
      seen.emplace(std::move(key), d);
    }
  }

  // --------------------------------------------------------- the pipeline
  void run() noexcept {
    const uintlen_t n = uintlen_t(dg->defs.size());
    repl.resize(n);
    has_const.assign(n, 0);
    const_of.assign(n, 0);
    words.assign(n, la_def_t::make_impure());
    has_assign.assign(n, 0);
    for (uintlen_t d{}; d < n; ++d)
      repl[d] = d;
    for (const def_graph_t::site_t &s : dg->assign_sites)
      has_assign[s.def] = 1;
    st.defs = n;
    const auto forest = make_basic_forest<version_v>(dg->rows);
    for (st.rounds = 1;; ++st.rounds) {
      // ( 1 ) the analysis sweep over the refined seeds -- the library 's
      // own engine ( update_all_copy_targets IS the copy-propagation )
      std::vector<la_def_t> seeds = dg->seeds;
      for (uintlen_t d{}; d < n; ++d) {
        if (has_const[d])
          seeds[d] = la_def_t::make_const(monster_const_intern(const_of[d]));
        else if (repl[d] != d)
          seeds[d] = la_def_t::make_value_alias(repl[d]);
      }
      words = la_draft_t::make(forest, seeds).analysis_of_def;
      ++st.sweeps;
      st.constlike_candidates = 0;
      st.alias_words = 0;
      for (uintlen_t d{}; d < n; ++d) {
        st.constlike_candidates += uintlen_t(words[d].is_constlike());
        st.alias_words += uintlen_t(words[d].is_alias());
      }
      const uintlen_t before = st.copies + st.algebraic + st.trivial_phis +
                               st.cse_hits + st.fold_events;
      // ( 2 ) the copyprop adoption ( the sweep 's own alias words )
      for (uintlen_t d{}; d < n; ++d) {
        const la_def_t &w = words[d];
        if (!w.is_alias() || repl[d] != d)
          continue; // an earlier route already redirected it
        const uintlen_t t = w.target();
        asserts(d != t);
        repl[d] = t;
        ++st.copies;
      }
      // ( 3 ) my lattice const-prop
      lattice_fold();
      // ( 4 ) the algebraic peephole
      algebraic_pass();
      // ( 5 ) the trivial-phi joins
      trivial_phi_pass();
      // ( 6 ) the pure-def cse dedup
      cse_pass();
      // the redirected defs never keep a stale const
      for (uintlen_t d{}; d < n; ++d)
        if (repl[d] != d)
          has_const[d] = 0;
      const uintlen_t after = st.copies + st.algebraic + st.trivial_phis +
                              st.cse_hits + st.fold_events;
      if (after == before || st.rounds >= 16)
        break;
    }
    // the final folds census ( the non-literal defs holding a const )
    st.folds = 0;
    for (uintlen_t d{}; d < n; ++d)
      st.folds +=
          uintlen_t(has_const[d] && def_rec_t::ev_const != dg->defs[d].eval);
    // THE STANDING CONTRACT ( the trust gate ) : the eager face == the
    // fixpoint face over the FINAL refined seeds -- the analysis 's own
    // criterion , re-checked by the optimizer itself , counted .
    {
      std::vector<la_def_t> seeds = dg->seeds;
      for (uintlen_t d{}; d < n; ++d) {
        if (has_const[d])
          seeds[d] = la_def_t::make_const(monster_const_intern(const_of[d]));
        else if (repl[d] != d)
          seeds[d] = la_def_t::make_value_alias(repl[d]);
      }
      const la_draft_t eager = la_draft_t::make_oracle(forest, seeds);
      const la_draft_t fixpoint = la_draft_t::make(forest, seeds);
      ++st.contract_checks;
      if (eager.analysis_of_def != fixpoint.analysis_of_def)
        ++st.contract_failures;
    }
    dce();
  }

  // ------------------------------------------------------------------- the DCE
  // the roots : every print site , every cond site , EVERY input def ( the
  // input ( ) consumption order is observable -- a dead input is still
  // consumed , as its temp ) , the uninit word . the sweep rides the
  // redirect : a folded def 's args died with it ( the inputs r the
  // exception , they r roots of their own ) .
  void dce() noexcept {
    live.assign(dg->defs.size(), 0);
    const auto mark = [&](auto &&mself, uintlen_t d_raw) noexcept {
      const uintlen_t d = resolve(d_raw);
      if (live[d])
        return;
      live[d] = 1;
      if (has_const[d])
        return; // the folded def : a literal now , its args died with it
      for (uintlen_t a : dg->rows[d])
        mself(mself, a);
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
    st.dead_defs = st.defs - st.live;
    // the final words ' histogram over the live defs ( the taxonomy face )
    for (uintlen_t d{}; d < dg->defs.size(); ++d)
      if (live[d])
        st.word_histogram[uintlen_t(words[d].op())]++;
    mark_phi_carriers();
  }

  // ------------------------------------------- the phi carriers
  // a SURVIVING phi ( neither redirected nor folded -- MY refinement : a
  // folded phi reads its literal , never its var ) reads its VAR at
  // runtime : the var 's value rides the source assigns along the incoming
  // paths , so every assign-def that feeds it ( directly or through phi
  // chains ) must EMIT even when the def-level passes would drop it . the
  // walk : an arg that is a phi recurses into ITS args , an arg with an
  // assign site carries , the uninit word carries nothing .
  void mark_phi_carriers() noexcept {
    phi_carrier.assign(dg->defs.size(), 0);
    std::vector<uint8_t> seen(dg->defs.size(), 0);
    const auto carrier = [&](auto &&cself, uintlen_t a) noexcept {
      if (seen[a])
        return;
      seen[a] = 1;
      if (def_rec_t::ev_phi == dg->defs[a].eval) {
        for (uintlen_t arg : dg->defs[a].args)
          if (arg != a)
            cself(cself, arg);
        return;
      }
      if (has_assign[a])
        phi_carrier[a] = 1;
    };
    for (uintlen_t p{}; p < dg->defs.size(); ++p) {
      if (def_rec_t::ev_phi != dg->defs[p].eval || repl[p] != p || has_const[p])
        continue; // only the SURVIVING phis read their vars
      for (uintlen_t a : dg->defs[p].args)
        if (a != p)
          carrier(carrier, a);
    }
  }

  // ------------------------------------------------- the optimized program
  // the rebuilt CFG : the same blocks + succ , the dead assigns dropped ,
  // the live input defs as temp assigns at their home block 's head ( the
  // def-id order IS the creation order -- the consumption order preserved )
  // , every SURVIVING phi gets its COPY at its home block 's head ( the
  // classic phi-copy : the var 's ENTRY value , read before the block 's own
  // writes -- a body that inlines a phi leaf after an in-block reassign of
  // the var would read the NEW value , the exact desync my fuzz catches )
  // , the carrier assigns emit ( a surviving phi 's var rides the writes
  // along the incoming paths ) , everything else INLINED . MY discipline :
  // the only runtime reads r the leaves -- literals , the input temps , the
  // phi copies -- + the carriers ' writes ; a stale var read is impossible
  // by construction .
  uintlen_t leaf_var_id(program_t &opt, uintlen_t d, bool phi) noexcept {
    if (temp_of[d].empty())
      // digits ( + the p-suffix ) never start a source ident : the name
      // can never collide with the program 's own vars
      temp_of[d] = std::to_string(d) + (phi ? "p" : "");
    return opt.var_of(temp_of[d]);
  }

  // the phi homes : the front-end pre-makes the phi defs BEFORE the walk
  // , so their recorded block is the creation-time 0 -- the emitter
  // recomputes the placement with the repo 's OWN kernels ( the same
  // dominators + frontiers + phi-placement ride the front-end used ) and
  // zips the ( block , var ) pairs to the phi defs ' id order ( the exact
  // order the front-end created them in ) .
  std::vector<uintlen_t> compute_phi_homes() const noexcept {
    const program_t &pg = c->pg;
    const uintlen_t nb = uintlen_t(pg.blocks.size());
    const uintlen_t nv = uintlen_t(pg.var_names.size());
    std::vector<std::vector<uintlen_t>> succ_rows(nb);
    for (uintlen_t b{}; b < nb; ++b)
      succ_rows[b] = pg.blocks[b].succ;
    const traversal_result_t<version_v> succs =
        make_basic_forest<version_v>(succ_rows);
    const traversal_result_t<version_v> preds = succs.make_inv();
    const std::vector<uintlen_t> idoms =
        calculate_dominators_from_entry<version_v>(0, succs, preds);
    const auto frontiers =
        calculate_dominance_frontiers_given_dominators<version_v>(idoms, preds);
    std::vector<std::vector<uintlen_t>> writes(nv);
    for (uintlen_t b{}; b < nb; ++b)
      for (const op_t &op : pg.blocks[b].ops)
        if (op_assign == op.kind)
          writes[op.var].push_back(b);
    const auto writes_forest = make_basic_forest<version_v>(writes);
    const traversal_result_t<version_v> phis_of_block =
        calculate_phis_of_block<version_v>(
            frontiers, writes_forest,
            make_edgeless_view_of<version_v>(writes_forest));
    // the zip : the phi defs ' ids follow the placement 's ( block , var )
    // nesting exactly
    std::vector<uintlen_t> phi_ids{};
    for (uintlen_t d{}; d < dg->defs.size(); ++d)
      if (def_rec_t::ev_phi == dg->defs[d].eval)
        phi_ids.push_back(d);
    std::vector<uintlen_t> homes(dg->defs.size(), uintlen_t(-1));
    uintlen_t k{};
    for (uintlen_t b{}; b < nb && k < phi_ids.size(); ++b)
      for (uintlen_t v : phis_of_block.get_row_of(b)) {
        asserts(k < phi_ids.size());
        asserts(dg->defs[phi_ids[k]].var == v);
        homes[phi_ids[k]] = b;
        ++k;
      }
    asserts(k == phi_ids.size());
    return homes;
  }

  expr_t expr_of(program_t &opt, uintlen_t d_raw) noexcept;

  program_t emit_optimized() noexcept {
    const program_t &pg = c->pg;
    program_t opt{};
    opt.src = pg.src;
    opt.var_names = pg.var_names;
    temp_of.assign(dg->defs.size(), {});
    st.ops_before = 0;
    for (const block_t &blk : pg.blocks)
      st.ops_before += uintlen_t(blk.ops.size());
    st.dead_assigns = 0;
    // the per-block site runs ( the walk pushed them in op order )
    const uintlen_t nb = uintlen_t(pg.blocks.size());
    std::vector<std::vector<uintlen_t>> assign_defs(nb), print_defs(nb),
        cond_defs(nb);
    for (const def_graph_t::site_t &s : dg->assign_sites)
      assign_defs[s.block].push_back(s.def);
    for (const def_graph_t::site_t &s : dg->sites)
      print_defs[s.block].push_back(s.def);
    for (const def_graph_t::site_t &s : dg->cond_sites)
      cond_defs[s.block].push_back(s.def);
    opt.blocks.resize(nb);
    const std::vector<uintlen_t> phi_homes = compute_phi_homes();
    for (uintlen_t b{}; b < nb; ++b) {
      block_t &blk = opt.blocks[b];
      blk.succ = pg.blocks[b].succ;
      // the block head : the input temps + the surviving phis ' copies ,
      // the def-id order ( the phi defs pre-date the walk 's defs )
      for (uintlen_t d{}; d < dg->defs.size(); ++d) {
        if (!live[d])
          continue;
        if (def_rec_t::ev_input == dg->defs[d].eval && dg->defs[d].block == b) {
          op_t op{op_assign, leaf_var_id(opt, d, false), {}};
          op.rhs.kind = ex_input;
          blk.ops.push_back(std::move(op));
        } else if (def_rec_t::ev_phi == dg->defs[d].eval && repl[d] == d &&
                   !has_const[d] && b == phi_homes[d]) {
          // the phi 's copy : the source var 's ENTRY value ( the phi IS
          // the reaching def at the block 's entry -- the carriers wrote
          // the var along the incoming paths )
          op_t op{op_assign, leaf_var_id(opt, d, true), {}};
          op.rhs.kind = ex_var;
          op.rhs.name = pg.var_names[dg->defs[d].var];
          blk.ops.push_back(std::move(op));
        }
      }
      // the ops : the zip over the per-block site runs
      uintlen_t a_i = 0, p_i = 0, k_i = 0;
      for (const op_t &op : pg.blocks[b].ops) {
        if (op_assign == op.kind) {
          const uintlen_t d = assign_defs[b][a_i++];
          // the emission : an assign emits ONLY as a phi carrier ( the
          // surviving phi reads the VAR at runtime -- the value rides the
          // writes along the incoming paths ) . every other use inlines
          // the body , so a non-carrier assign is a dead write -- dropped .
          if (!phi_carrier[d]) {
            ++st.dead_assigns;
            continue;
          }
          op_t o{op_assign, op.var, {}};
          o.rhs = expr_of(opt, d);
          blk.ops.push_back(std::move(o));
        } else if (op_print == op.kind) {
          const uintlen_t d = print_defs[b][p_i++];
          op_t o{op_print, uintlen_t(-1), {}};
          o.rhs = expr_of(opt, d);
          blk.ops.push_back(std::move(o));
        } else {
          const uintlen_t d = cond_defs[b][k_i++];
          op_t o{op_cond, uintlen_t(-1), {}};
          o.rhs = expr_of(opt, d);
          blk.ops.push_back(std::move(o));
        }
      }
    }
    st.ops_after = 0;
    for (const block_t &blk : opt.blocks)
      st.ops_after += uintlen_t(blk.ops.size());
    return opt;
  }
};

// the expression rebuild : THE INLINE-ONLY LEAF DISCIPLINE ( my own ) --
// the leaves r exactly the folded literals , the uninit 0 , the input temps
// ( read back as the monster 's OWN temp names -- the growing opt var table
// never hands out a view a reallocation could dangle ) , the SURVIVING
// phis ' source vars ; every other def inlines its body over its ORIGINAL
// args . a stale-var read is impossible by construction : no leaf ever
// reads a var whose write could have been dropped on an incoming path .
inline expr_t monster_t::expr_of(program_t &opt, uintlen_t d_raw) noexcept {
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
    (void)leaf_var_id(opt, d, false); // the name is interned ( the head )
    e.kind = ex_var;
    e.name = temp_of[d]; // the monster 's own storage : never dangles
    return e;
  }
  if (def_rec_t::ev_phi == r.eval) {
    // the surviving phi 's leaf : its COPY ( the entry value ) , never
    // the source var itself ( an in-block reassign would desync it )
    (void)leaf_var_id(opt, d, true); // the name is interned ( the head )
    e.kind = ex_var;
    e.name = temp_of[d];
    return e;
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
    return expr_of(opt, r.args[0]);
  for (uintlen_t a : r.args)
    e.kids.push_back(expr_of(opt, a));
  return e;
}

inline monster_t monster_optimize(const compiled_t &c) noexcept {
  monster_t m{};
  m.c = &c;
  m.dg = &c.dg;
  m.run();
  return m;
}

// --------------------------------------------------------- the differential

// THE MONSTER 'S OWN FACE : the optimized program INTERPRETS to the
// original 's own output , every print site ( the count + the value + the
// site ordinal ) , every sample , PLUS the input CURSOR equality ( the
// consumption order is observable -- the dead inputs r consumed too ) .
// the exact check counts r ledgered .
inline bool
monster_differential(const compiled_t &c, const program_t &opt,
                     const std::vector<std::vector<int64_t>> &samples,
                     std::string &why,
                     monster_ledger_t *ledger = nullptr) noexcept {
  for (const std::vector<int64_t> &in : samples) {
    interp_t it{&c.pg, {}, &in, {}, {}, {}};
    it.run();
    interp_t jt{&opt, {}, &in, {}, {}, {}};
    jt.run();
    if (ledger) {
      ++ledger->sample_runs;
      ++ledger->count_checks;
    }
    if (it.prints.size() != jt.prints.size()) {
      why = "the print-site count mismatch ( " +
            std::to_string(it.prints.size()) + " vs " +
            std::to_string(jt.prints.size()) + " )";
      return false;
    }
    for (uintlen_t s{}; s < it.prints.size(); ++s) {
      if (ledger)
        ++ledger->site_checks;
      if (it.prints[s].first != jt.prints[s].first ||
          it.prints[s].second != jt.prints[s].second) {
        why = "the site " + std::to_string(s) +
              " : the optimized != the interpreted original ( " +
              std::to_string(it.prints[s].second) + " vs " +
              std::to_string(jt.prints[s].second) + " )";
        return false;
      }
    }
    if (ledger)
      ++ledger->cursor_checks;
    if (it.input_cursor != jt.input_cursor) {
      why = "the input-cursor desync ( " + std::to_string(it.input_cursor) +
            " vs " + std::to_string(jt.input_cursor) +
            " ) : the consumption order";
      return false;
    }
  }
  return true;
}

// --------------------------------------------------------- the sample pool

// the edge samples : 0 , 1 , -1 , the smalls , the larges , the alternating
// sign pattern -- each as a full input vector . the loop-bound seats ride
// the small pool ( the interpreter 's own 100000-step cliff is a semantic
// hazard -- the bounded trips keep both sides far from it ) .
inline std::vector<std::vector<int64_t>>
monster_edge_samples(uintlen_t input_count, bool small) noexcept {
  if (!input_count)
    return {{}};
  const std::vector<int64_t> pool =
      small ? std::vector<int64_t>{0, 1, -1, 3, -3, 5}
            : std::vector<int64_t>{0,  1,       -1,       3, -3, 7,
                                   -7, 1000000, -1000000, 2, -2};
  std::vector<std::vector<int64_t>> out{};
  for (int64_t v : pool)
    out.push_back(std::vector<int64_t>(input_count, v));
  std::vector<int64_t> alt(input_count);
  for (uintlen_t i{}; i < input_count; ++i)
    alt[i] = i % 2 ? 1 : -1;
  out.push_back(std::move(alt));
  return out;
}

// ------------------------------------------------------------- the test face

inline int run_agent_c_comp_test() noexcept {
  struct seat_t {
    std::string_view src;
    const char *name;
    bool small_samples;
  };
  // the seat catalog : every trap family with its own pinned facts below .
  const seat_t seats[]{
      {"y = 2;\n"
       "z = y * 3 + 1;\n"
       "w = z - 0;\n"
       "print(w);\n",
       "the const cascade seat", false},
      {"a = input();\n"
       "b = input();\n"
       "print(b);\n",
       "the dead-input consumption seat", false},
      {"x = input();\n"
       "print(x / x);\n",
       "the x/x division-guard seat", false},
      {"x = input();\n"
       "print(x % x);\n",
       "the x%x always-zero seat", false},
      {"x = input();\n"
       "c = input();\n"
       "if (c) { y = x; } else { y = x; }\n"
       "print(y);\n",
       "the equal-arms join seat", false},
      {"x = input();\n"
       "if (x) { y = x + 1; } else { y = x - 1; }\n"
       "print(y);\n",
       "the unequal-arms join seat", false},
      {"x = input();\n"
       "s = 0;\n"
       "i = 0;\n"
       "while (i < x) { s = s + i; i = i + 1; }\n"
       "print(s);\n",
       "the loop-carried phi seat", true},
      {"print(q);\n"
       "q = input();\n"
       "print(q);\n",
       "the uninit read seat", false},
      {"x = input();\n"
       "print(- ( - ( - ( - x ) ) ) );\n",
       "the neg-chain seat", false},
      {"x = input();\n"
       "print((x < x) + (x == x) + (x != x));\n",
       "the same-arg comparison seat", false},
      {"x = input();\n"
       "a = x;\n"
       "b = a;\n"
       "c = b;\n"
       "print(c);\n",
       "the copy-chain seat", false},
      {"v = 2;\n"
       "v = v + 1;\n"
       "v = v * 2;\n"
       "v = v + 3;\n"
       "v = v - 1;\n"
       "v = v * 3;\n"
       "v = v + 4;\n"
       "v = v / 2;\n"
       "v = v % 5;\n"
       "v = v + 0;\n"
       "v = v * 1;\n"
       "print(v);\n",
       "the deep-cascade seat", false},
  };
  uintlen_t failures = 0;
  monster_ledger_t ledger{};
  monster_stats_t agg{};
  std::vector<program_t> opts{};
  std::vector<monster_t> monsters{};
  std::vector<compiled_t> comps{}; // stable storage : the monsters keep
                                   // pointers into their compiled_t
  comps.reserve(sizeof(seats) / sizeof(seats[0]));
  for (const seat_t &seat : seats) {
    comps.push_back(compile(seat.src));
    const compiled_t &c = comps.back();
    if (!c.ok) {
      printf("FAIL %s : the compile\n", seat.name);
      ++failures;
      continue;
    }
    monster_t m = monster_optimize(c);
    const program_t opt = m.emit_optimized();
    std::string why{};
    if (!monster_differential(
            c, opt, monster_edge_samples(c.dg.input_count, seat.small_samples),
            why, &ledger)) {
      printf("FAIL %s : %s\n", seat.name, why.c_str());
      ++failures;
      continue;
    }
    printf("PASS %s ( %u defs -> %u live , %u ops -> %u ops , %u rounds , "
           "%u folds , %u copies , %u algebraic , %u phi joins , %u cse )\n",
           seat.name, (unsigned)m.st.defs, (unsigned)m.st.live,
           (unsigned)m.st.ops_before, (unsigned)m.st.ops_after,
           (unsigned)m.st.rounds, (unsigned)m.st.folds, (unsigned)m.st.copies,
           (unsigned)m.st.algebraic, (unsigned)m.st.trivial_phis,
           (unsigned)m.st.cse_hits);
    agg.defs += m.st.defs;
    agg.live += m.st.live;
    agg.dead_assigns += m.st.dead_assigns;
    agg.ops_before += m.st.ops_before;
    agg.ops_after += m.st.ops_after;
    agg.folds += m.st.folds;
    agg.copies += m.st.copies;
    agg.algebraic += m.st.algebraic;
    agg.trivial_phis += m.st.trivial_phis;
    agg.cse_hits += m.st.cse_hits;
    agg.contract_checks += m.st.contract_checks;
    agg.contract_failures += m.st.contract_failures;
    monsters.push_back(std::move(m));
    opts.push_back(std::move(opt));
  }
  // ------------------------------------------------- the pinned exact facts
  {
    const program_t &opt = opts[0];
    const bool pass = 1 == opt.blocks[0].ops.size() &&
                      op_print == opt.blocks[0].ops[0].kind &&
                      ex_num == opt.blocks[0].ops[0].rhs.kind &&
                      7 == opt.blocks[0].ops[0].rhs.num;
    printf("%s the const cascade : the whole program is print ( 7 )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[1];
    uintlen_t temps = 0;
    for (const op_t &op : opt.blocks[0].ops)
      temps += uintlen_t(op_assign == op.kind && ex_input == op.rhs.kind);
    const bool pass = 2 == temps && 3 == opt.blocks[0].ops.size() &&
                      ex_var == opt.blocks[0].ops.back().rhs.kind &&
                      monsters[1].st.dead_assigns == 2;
    printf("%s the dead input : both inputs consumed ( the temps ) , the "
           "print reads the temp\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // THE TRAP : x / x must NEVER fold to 1 -- the x = 0 sample answers the
    // guard 's 0 . the rebuilt print keeps the division on the temp .
    const program_t &opt = opts[2];
    const bool pass = 2 == opt.blocks[0].ops.size() &&
                      ex_div == opt.blocks[0].ops.back().rhs.kind &&
                      monsters[2].st.div_one + monsters[2].st.div_zero_lhs +
                              monsters[2].st.folds ==
                          0;
    printf("%s the x/x trap : never 1 ( the x=0 sample rides the guard )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[3];
    const op_t &last = opt.blocks[0].ops.back();
    const bool pass = op_print == last.kind && ex_num == last.rhs.kind &&
                      0 == last.rhs.num && 1 == monsters[3].st.mod_self;
    printf("%s the x%%x fold : print ( 0 ) exactly ( x=0 rides the guard )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[4];
    const bool pass = monsters[4].st.trivial_phis >= 1 &&
                      ex_var == opt.blocks[2].ops.back().rhs.kind;
    printf("%s the equal arms : the trivial-phi join , the print reads the "
           "temp straight\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[5];
    const bool pass =
        ex_var == opt.blocks[2].ops.back().rhs.kind &&
        0 == monsters[5].st.trivial_phis; // the phi survives the split
    printf("%s the unequal arms : the phi survives , the print reads the "
           "var , the carriers emit\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    // the loop-carried seat : the loop 's phis + the print survive ( the
    // differential over the small pool already passed above ) .
    const monster_t &m = monsters[6];
    uintlen_t phis = 0;
    for (uintlen_t d{}; d < m.dg->defs.size(); ++d)
      phis += uintlen_t(def_rec_t::ev_phi == m.dg->defs[d].eval && m.live[d]);
    const bool pass =
        phis >= 2 && // the two carried loop phis ( s , i ) stay live
        m.st.contract_checks == 1 && 0 == m.st.contract_failures;
    printf("%s the loop : >= 2 live phis ( the carried values ) , the "
           "bounded samples agree\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[7];
    // the uninit read : the temp rides the block head , the first print is
    // the literal 0 ( the reads-before-defs read the zero )
    const bool pass = 3 == opt.blocks[0].ops.size() &&
                      op_assign == opt.blocks[0].ops[0].kind &&
                      ex_input == opt.blocks[0].ops[0].rhs.kind &&
                      op_print == opt.blocks[0].ops[1].kind &&
                      ex_num == opt.blocks[0].ops[1].rhs.kind &&
                      0 == opt.blocks[0].ops[1].rhs.num &&
                      ex_var == opt.blocks[0].ops[2].rhs.kind;
    printf("%s the uninit read : the first print is the literal 0\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[8];
    const bool pass = monsters[8].st.neg_neg >= 2 &&
                      ex_var == opt.blocks[0].ops.back().rhs.kind;
    printf("%s the neg chain : - ( - ( - ( - x ) ) ) reads the temp "
           "straight\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[9];
    const op_t &last = opt.blocks[0].ops.back();
    const bool pass = op_print == last.kind && ex_num == last.rhs.kind &&
                      1 == last.rhs.num && 3 == monsters[9].st.cmp_self;
    printf("%s the same-arg comparisons : ( x<x ) + ( x==x ) + ( x!=x ) is "
           "print ( 1 )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[10];
    const bool pass = 2 == opt.blocks[0].ops.size() &&
                      ex_var == opt.blocks[0].ops.back().rhs.kind &&
                      monsters[10].st.copies >= 3 &&
                      monsters[10].st.dead_assigns == 4;
    printf("%s the copy chain : a = b = c = x collapses onto the temp\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    const program_t &opt = opts[11];
    const op_t &last = opt.blocks[0].ops.back();
    const bool pass = 1 == opt.blocks[0].ops.size() && op_print == last.kind &&
                      ex_num == last.rhs.kind && 4 == last.rhs.num;
    printf("%s the deep cascade : the 11-step chain is print ( 4 )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  // ----------------------------------------------------- THE FUZZ FACE
  // the crown : the adversarial generator ( the trap catalog ) x the
  // differential , 3 deterministic runs ( 2000 draws total ) . the numbers
  // r printed by the fuzz itself + folded into the aggregate below .
  monster_fuzz_report_t fuzz_a{}, fuzz_b{}, fuzz_c{};
  failures += uintlen_t(run_agent_c_fuzz(1000, 0xC0FFEEull, &fuzz_a));
  failures += uintlen_t(run_agent_c_fuzz(600, 0x5EEDull, &fuzz_b));
  failures += uintlen_t(run_agent_c_fuzz(400, 0xABCDull, &fuzz_c));
  const monster_fuzz_report_t *const fuzzes[]{&fuzz_a, &fuzz_b, &fuzz_c};
  for (const monster_fuzz_report_t *const fz : fuzzes) {
    ledger.sample_runs += fz->ledger.sample_runs;
    ledger.count_checks += fz->ledger.count_checks;
    ledger.site_checks += fz->ledger.site_checks;
    ledger.cursor_checks += fz->ledger.cursor_checks;
  }
  // ----------------------------------------------------- the measured face
  printf("== the monster 's measured wins : %u defs -> %u live , %u ops -> "
         "%u ops , %u dead assigns ==\n",
         (unsigned)agg.defs, (unsigned)agg.live, (unsigned)agg.ops_before,
         (unsigned)agg.ops_after, (unsigned)agg.dead_assigns);
  printf("== the passes : %u folds , %u copies ( the analysis 's own ) , %u "
         "algebraic , %u trivial-phi joins , %u cse ; %u contract gates "
         "( %u failures ) ==\n",
         (unsigned)agg.folds, (unsigned)agg.copies, (unsigned)agg.algebraic,
         (unsigned)agg.trivial_phis, (unsigned)agg.cse_hits,
         (unsigned)agg.contract_checks, (unsigned)agg.contract_failures);
  printf("== the verification : %u sample runs , %u count checks , %u site "
         "checks , %u cursor checks ==\n",
         (unsigned)ledger.sample_runs, (unsigned)ledger.count_checks,
         (unsigned)ledger.site_checks, (unsigned)ledger.cursor_checks);
  return int(failures);
}

} // namespace mjz::graph_ns::test_ns::minijz_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_opt_comp_agent_c_monster_compiler(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  return minijz_ns::run_agent_c_comp_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_opt_comp_agent_c_monster_compiler_FILE_
