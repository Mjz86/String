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

// s112_def_t_eager_family.hpp -- THE DEF_T + EAGER FAMILY ROUND ( the
// s112 ask batch ) : the def_t word faces + the eager faces of
// def_linear_analysis_result_t + the shared scoped walk -- ( a ) the
// packed-word accessors get ( ) / op ( ) / raw ( ) round-tripped against
// the bit mirror ( the junk full-width words + every factory spelling ) ;
// ( b ) the PRIVATE pair-checkers equivalent + equivalent_class driven
// through their public carriers -- is_impure carries equivalent ( the
// !raw ( ) vs the class spelling pair ) , the six family predicates carry
// equivalent_class ( the family matrix + the in-class join-table
// membership + the class closure over drawn word pairs ) ; ( c )
// join_op_impl against the ruled 8x8 join lattice table written out from
// the header 's own ladder ( the exhaustive 64 pairs + the semilattice
// laws + the memo face ) ; ( d ) update_operation +
// get_updated_operation_eagar + dominance_span_impl over drawn programs
// ( make vs make_oracle -- the eager pipeline vs the lazy sweep ; the
// fixpoint no-op of the DIRECT eager calls + the zero-out buffer contract
// + the commit contract of update_operation ; the span sectioning vs the
// subspan mirror + the depths vs the plain dominance-walk mirror over the
// independent CHK oracle -- the impure-only entry set ) ; ( e )
// for_each_dom_scoped_block over built forests ( the raw-rows face + the
// CSR face vs an independent recursive DFS mirror -- the capture / enter /
// leave event log , the marks discipline , the junk-child skip rule +
// the empty board + the harness CFG 's own dom tree ) .

#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s112_def_t_eager_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s112_def_t_eager_family_FILE_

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

static void s112_def_t_eager_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s112]\n");

  // the ruled join lattice -- the table written out from the header 's own
  // join_op_impl ladder : the constlike bottom plays const into every join
  // ( and WINS the const-vs-alias pair -- a copy of a const IS the const )
  // , the alias joins into every class ( both orders answer the other
  // element ) , select past the triviallikes answers the general top ,
  // add|mult lifts to the linear class , the ladder max everywhere else
  constexpr uintlen_t jt[8][8] = {
      {0, 1, 2, 3, 0, 5, 6, 7}, // impure_or_constlike
      {1, 1, 3, 3, 1, 7, 6, 7}, // args_only_added
      {2, 3, 2, 3, 2, 7, 6, 7}, // args_mult_by_consts
      {3, 3, 3, 3, 3, 7, 6, 7}, // linear_transformation
      {0, 1, 2, 3, 4, 5, 6, 7}, // value_alias
      {5, 7, 7, 7, 5, 5, 7, 7}, // select_merge
      {6, 6, 6, 6, 6, 7, 6, 7}, // mul_by_nonconst ( polynomial )
      {7, 7, 7, 7, 7, 7, 7, 7}, // general_pure_function
  };
  // the family matrix -- the six family predicates per op code ( the
  // const / dep + the alias seats answer everything , the phi + the pure
  // seats the two bottoms ) , the unpredictable override at the caller (
  // an ACTUAL impure or an uninit answers the base case alone )
  constexpr bool fmat[8][6] = {
      {1, 1, 1, 1, 1, 1}, // impure_or_constlike ( the const / dep seat )
      {1, 0, 1, 1, 0, 1}, // args_only_added
      {0, 1, 1, 1, 0, 1}, // args_mult_by_consts
      {0, 0, 1, 1, 0, 1}, // linear_transformation
      {1, 1, 1, 1, 1, 1}, // value_alias ( the alias seat )
      {0, 0, 0, 0, 1, 1}, // select_merge ( the phi seat )
      {0, 0, 0, 1, 0, 1}, // mul_by_nonconst ( the poly seat )
      {0, 0, 0, 0, 0, 1}, // general_pure_function ( the pure seat )
  };
  const auto mjoin = [&](op_t a, op_t b) noexcept {
    return op_t(jt[uintlen_t(a)][uintlen_t(b)]);
  };
  const auto mirror_unpred = [&](const la_def_t &w) noexcept {
    return (w.op() == op_t::impure_or_constlike_op && w.target() == 0) ||
           (w.op() == op_t::value_alias_op &&
            w.target() == la_def_t::invalid_target);
  };
  const auto mirror_impure = [&](const la_def_t &w) noexcept {
    const bool a = w.raw() == 0; // the !raw ( ) spelling of the pair
    const bool b = w.op() == op_t::impure_or_constlike_op && w.target() == 0;
    if (a != b) // the private equivalent 's own pair law , mirrored
      fail("s112b-equivalent-pair", seed);
    return a;
  };
  const auto mirror_in_class = [&](op_t word_op, bool unpred,
                                   op_t klass) noexcept {
    if (unpred) // the unpredictable early return -- the base case alone
      return klass == op_t::impure_or_constlike_op;
    return jt[uintlen_t(klass)][uintlen_t(word_op)] == uintlen_t(klass);
  };
  const auto mirror_family = [&](op_t word_op, bool unpred,
                                 int which) noexcept {
    if (unpred)
      return false;
    return fmat[uintlen_t(word_op)][which];
  };
  const uintlen_t shapes[4] = {
      la_def_t::invalid_target,
      uintlen_t(),
      uintlen_t(1 + g_div.mod(rng(), 8, seed)),
      uintlen_t(g_div.mod(rng(), 97, seed))
          << uintlen_t(g_div.mod(rng(), sizeof(uintlen_t) * 8 - 6, seed)),
  };

  // ( s112a ) the packing differential -- get ( ) / op ( ) / raw ( ) vs
  // the bit mirror : raw ( ) must answer the EXACT input word , the
  // unpack must agree with the pack everywhere ( the junk words included )
  {
    const auto check_word = [&](const la_def_t &word, uintlen_t target_,
                                op_t op_) noexcept {
      // the pack may WRAP : a full-width target loses its top bits to
      // the shift -- the unpack answers the wrapped target , not the
      // input ( the junk shapes carry such targets )
      const uintlen_t packed = (target_ << la_def_t::op_bits) | uintlen_t(op_);
      const uintlen_t t_back = packed >> la_def_t::op_bits;
      if (word.raw() != packed)
        fail("s112a-raw-packing", seed);
      const auto got = word.get();
      if (got.first != t_back || got.second != op_)
        fail("s112a-get-pair", seed);
      if (word.op() != op_)
        fail("s112a-op-flag", seed);
      if (word.target() != t_back)
        fail("s112a-target-flag", seed);
    };
    for (int oc = 0; oc < 8; ++oc)
      for (uintlen_t si = 0; si < 4; ++si)
        check_word(la_def_t::make_def(shapes[si], op_t(oc)), shapes[si],
                   op_t(oc));
    g_checks++;
    // the junk words -- the menu : the raw draw , -1 , the huge bit , the
    // shifted draw ; any full-width word unpacks the same way
    for (uintlen_t round = 0; round < 96; ++round) {
      const uintlen_t menu = g_div.mod(rng(), 4, seed);
      const uintlen_t w =
          menu == 0   ? uintlen_t(rng())
          : menu == 1 ? uintlen_t(-1)
          : menu == 2
              ? uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1)
              : uintlen_t(rng()) >>
                    uintlen_t(g_div.mod(rng(), sizeof(uintlen_t) * 8, seed));
      const la_def_t word{w};
      if (word.raw() != w)
        fail("s112a-raw-exact-word", seed);
      check_word(word, w >> la_def_t::op_bits, op_t(w & la_def_t::op_mask));
      g_checks++;
    }
    // the factories -- every face answers its ( target , op ) spelling
    const uintlen_t k = uintlen_t(1 + g_div.mod(rng(), 8, seed));
    check_word(la_def_t::make_def(k, op_t::args_mult_by_consts_op), k,
               op_t::args_mult_by_consts_op);
    check_word(la_def_t::make_args_only_added(k), k, op_t::args_only_added_op);
    check_word(la_def_t::make_args_mult_by_consts(k), k,
               op_t::args_mult_by_consts_op);
    check_word(la_def_t::make_linear_transformation(k), k,
               op_t::linear_transformation_op);
    check_word(la_def_t::make_value_alias(k), k, op_t::value_alias_op);
    check_word(la_def_t::make_const(k), k, op_t::impure_or_constlike_op);
    check_word(la_def_t::make_impure(), uintlen_t(),
               op_t::impure_or_constlike_op);
    check_word(la_def_t::make_dependent_const(), la_def_t::invalid_target,
               op_t::impure_or_constlike_op);
    check_word(la_def_t::make_uninitialized(), la_def_t::invalid_target,
               op_t::value_alias_op);
    check_word(la_def_t::make_polynomial(k), k, op_t::mul_by_nonconst_op);
    check_word(la_def_t::make_general_pure_function(k), k,
               op_t::general_pure_function_op);
    check_word(la_def_t::make_select_merge(k), k, op_t::select_merge_op);
    // the parameterless spellings intern the invalid target
    check_word(la_def_t::make_args_only_added(), la_def_t::invalid_target,
               op_t::args_only_added_op);
    check_word(la_def_t::make_args_mult_by_consts(), la_def_t::invalid_target,
               op_t::args_mult_by_consts_op);
    check_word(la_def_t::make_linear_transformation(), la_def_t::invalid_target,
               op_t::linear_transformation_op);
    check_word(la_def_t::make_polynomial(), la_def_t::invalid_target,
               op_t::mul_by_nonconst_op);
    check_word(la_def_t::make_general_pure_function(), la_def_t::invalid_target,
               op_t::general_pure_function_op);
    check_word(la_def_t::make_select_merge(), la_def_t::invalid_target,
               op_t::select_merge_op);
    g_checks++;
  }

  // ( s112b ) the class faces -- equivalent + equivalent_class , the
  // PRIVATE pair-checkers , driven through their public carriers :
  // is_impure carries equivalent , the six family predicates carry
  // equivalent_class ; the mirrors : the pair-agreement law , the family
  // matrix , the in-class join-table membership , the class closure over
  // drawn word pairs
  {
    const auto word_round = [&](const la_def_t &w) noexcept {
      const bool unpred = mirror_unpred(w);
      if (w.is_unpredictable() != unpred || w.is_impure() != mirror_impure(w))
        fail("s112b-impure-face", seed); // the equivalent carrier
      if (w.is_additive() != mirror_family(w.op(), unpred, 0) ||
          w.is_multiplicative() != mirror_family(w.op(), unpred, 1) ||
          w.is_affine() != mirror_family(w.op(), unpred, 2) ||
          w.is_polynomial() != mirror_family(w.op(), unpred, 3) ||
          w.is_phi() != mirror_family(w.op(), unpred, 4) ||
          w.is_pure_function() != mirror_family(w.op(), unpred, 5))
        fail("s112b-family-matrix", seed); // the equivalent_class carriers
      for (int cc = 0; cc < 8; ++cc)
        if (w.is_in_class(op_t(cc)) !=
            mirror_in_class(w.op(), unpred, op_t(cc)))
          fail("s112b-is-in-class", seed);
      g_checks++;
    };
    // the sweep : every op code x the four target shapes + the junk words
    for (int oc = 0; oc < 8; ++oc)
      for (uintlen_t si = 0; si < 4; ++si)
        word_round(la_def_t::make_def(shapes[si], op_t(oc)));
    for (uintlen_t round = 0; round < 48; ++round)
      word_round(la_def_t{uintlen_t(rng())});
    // the pairs : the lib 's own join of the two words -- the joined
    // word 's family + the class closure ( both members of a class ->
    // the join stays inside it )
    for (uintlen_t round = 0; round < 48; ++round) {
      const la_def_t x{uintlen_t(rng())};
      const la_def_t y{uintlen_t(rng())};
      const op_t j = la_def_t::join_op_impl(x.op(), y.op());
      const la_def_t joined = la_def_t::make_def(x.target(), j);
      const bool junpred = mirror_unpred(joined);
      if (joined.is_additive() != mirror_family(j, junpred, 0) ||
          joined.is_multiplicative() != mirror_family(j, junpred, 1) ||
          joined.is_affine() != mirror_family(j, junpred, 2) ||
          joined.is_polynomial() != mirror_family(j, junpred, 3) ||
          joined.is_phi() != mirror_family(j, junpred, 4) ||
          joined.is_pure_function() != mirror_family(j, junpred, 5))
        fail("s112b-pair-joined-family", seed);
      for (int cc = 0; cc < 8; ++cc) {
        const op_t klass = op_t(cc);
        const bool both = mirror_in_class(x.op(), mirror_unpred(x), klass) &&
                          mirror_in_class(y.op(), mirror_unpred(y), klass);
        if (both && jt[cc][uintlen_t(j)] != uintlen_t(klass))
          fail("s112b-pair-class-closure", seed);
      }
      g_checks++;
    }
  }

  // ( s112c ) the join differential -- join_op_impl vs the ruled table ,
  // EXHAUSTIVE : the 64 ordered pairs + the commutativity + the
  // idempotence + the associativity + the memo face join_op 's agreement
  {
    for (int a = 0; a < 8; ++a) {
      for (int b = 0; b < 8; ++b) {
        const op_t oa = op_t(a), ob = op_t(b);
        const op_t got = la_def_t::join_op_impl(oa, ob);
        if (got != mjoin(oa, ob))
          fail("s112c-join-table", seed);
        if (la_def_t::join_op_impl(ob, oa) != got)
          fail("s112c-join-commutative", seed);
        if (a == b && got != oa)
          fail("s112c-join-idempotent", seed);
        if (la_def_t::join_op(oa, ob) != got)
          fail("s112c-join-memo-face", seed);
        for (int cc = 0; cc < 8; ++cc) {
          const op_t third = op_t(cc);
          if (la_def_t::join_op_impl(la_def_t::join_op_impl(oa, ob), third) !=
              la_def_t::join_op_impl(oa, la_def_t::join_op_impl(ob, third)))
            fail("s112c-join-associative", seed);
        }
      }
    }
    g_checks++;
    // the ruling pins -- the load-bearing cells spelled out
    if (la_def_t::join_op_impl(op_t::impure_or_constlike_op,
                               op_t::value_alias_op) !=
            op_t::impure_or_constlike_op ||
        la_def_t::join_op_impl(op_t::value_alias_op, op_t::select_merge_op) !=
            op_t::select_merge_op ||
        la_def_t::join_op_impl(op_t::args_only_added_op,
                               op_t::args_mult_by_consts_op) !=
            op_t::linear_transformation_op ||
        la_def_t::join_op_impl(op_t::select_merge_op,
                               op_t::mul_by_nonconst_op) !=
            op_t::general_pure_function_op)
      fail("s112c-join-pins", seed);
    g_checks++;
  }

  // ( s112d ) the struct faces over drawn programs -- update_operation +
  // get_updated_operation_eagar + dominance_span_impl : the eager
  // pipeline ( make_oracle ) vs the lazy sweep ( make ) , the DIRECT
  // eager calls at the fixpoint ( the no-op + the zero-out buffer
  // contract ) , the commit contract , the span sectioning vs the
  // subspan mirror + the depths vs the plain dominance-walk mirror
  for (uintlen_t round = 0; round < 8; ++round) {
    const bool no_impure_round = round == 7;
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
    // the seeds -- the s101 menu ( the random op per site ) , the last
    // round the degenerate board : no impure anywhere -> every word
    // folds constlike ( total_nonconst_count == 0 , the eager face 's own
    // nonzero guard stays asleep )
    std::vector<la_def_t> seeds(nn);
    for (uintlen_t d = 0; d < nn; ++d) {
      if (no_impure_round) {
        seeds[size_t(d)] =
            rows[size_t(d)].size() == 1 && g_div.mod(rng(), 2, seed) == 0
                ? la_def_t::make_value_alias(rows[size_t(d)][0])
                : la_def_t::make_const(1 +
                                       uintlen_t(g_div.mod(rng(), 8, seed)));
        continue;
      }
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
    const auto args = make_basic_forest<pi_version_v>(rows);
    draft_t r = draft_t::make(args, seeds);        // the lazy sweep
    draft_t o = draft_t::make_oracle(args, seeds); // the eager pipeline
    if (r.analysis_of_def != o.analysis_of_def)
      fail("s112d-eager-vs-lazy", seed);
    g_checks++;
    const uintlen_t sz = r.imidiate_dependants_of_def.node_count();
    // the plain dominance-walk mirror : the transposed usage rows + the
    // impure-only entry set + the independent CHK oracle ( the entries
    // self-idom , the unreached -1 ) ; the depths the idom-chain walk +
    // the virtual-root offset ( the unreached answer the kernel 's zero )
    std::vector<uintlen_t> want_depth(nn, 0);
    uintlen_t want_max{};
    {
      std::vector<std::vector<uintlen_t>> users(nn);
      for (uintlen_t d = 0; d < nn; ++d)
        for (uintlen_t arg : rows[size_t(d)])
          users[size_t(arg)].push_back(d);
      std::vector<uintlen_t> entries{};
      for (uintlen_t d = 0; d < nn; ++d)
        if (seeds[size_t(d)].is_impure())
          entries.push_back(d);
      const ref_dominators_t chk(users, entries);
      std::vector<uintlen_t> idoms(nn, uintlen_t(-1));
      for (uintlen_t d = 0; d < nn; ++d) {
        if (chk.idom[size_t(d)] == uintlen_t(-1))
          continue; // the unreached keep -1 ( the kernel 's zero depth )
        idoms[size_t(d)] =
            chk.idom[size_t(d)] == chk.root ? d : chk.idom[size_t(d)];
      }
      for (uintlen_t d = 0; d < nn; ++d) {
        if (idoms[size_t(d)] == uintlen_t(-1))
          continue;
        uintlen_t hops = 0, v = d; // the plain idom-chain walk
        while (idoms[size_t(v)] != v) {
          v = idoms[size_t(v)];
          ++hops;
        }
        want_depth[size_t(d)] = hops + 1;
        want_max =
            want_max < want_depth[size_t(d)] ? want_depth[size_t(d)] : want_max;
      }
      // the span faces : dominance_span_impl ( 0 ) IS the depth half --
      // the size + the data pointer + the depth contents vs the walk
      // mirror ( both the mutable + the const overload )
      auto sp0 = r.dominance_span_impl(0);
      const draft_t &cr = r;
      auto csp0 = cr.dominance_span_impl(0);
      if (sp0.size() != sz || csp0.size() != sz ||
          r.dominance_data.size() != sz ||
          sp0.data() != r.dominance_data.data())
        fail("s112d-span-shape", seed);
      for (uintlen_t d = 0; d < nn; ++d) {
        if (sp0[size_t(d)] != want_depth[size_t(d)] ||
            csp0[size_t(d)] != want_depth[size_t(d)] ||
            r.dominance_depth()[size_t(d)] != want_depth[size_t(d)])
          fail("s112d-span-depth-walk", seed);
        g_checks++;
      }
      if (r.dominance_max_depth != want_max)
        fail("s112d-span-max-depth", seed);
      g_checks++;
    }
    // the section-1 face -- the buffer half : the doubled vector ( the
    // lib 's own update_operation_oracle spelling ) , the zero back ,
    // the junk scribbles seen through the view , the front untouched
    {
      draft_t t = r;
      t.dominance_data.resize(sz * 2);
      auto sp1 = t.dominance_span_impl(1);
      if (sp1.size() != sz || sp1.data() != t.dominance_data.data() + sz)
        fail("s112d-span1-shape", seed);
      for (uintlen_t d = 0; d < nn; ++d)
        if (sp1[size_t(d)] != t.dominance_data[size_t(sz + d)] ||
            sp1[size_t(d)] != 0)
          fail("s112d-span1-zero-back", seed);
      for (uintlen_t d = 0; d < nn; ++d)
        t.dominance_data[size_t(sz + d)] = uintlen_t(-1) - d * 3;
      auto sp1b = t.dominance_span_impl(1);
      auto csp1b = static_cast<const draft_t &>(t).dominance_span_impl(1);
      auto sp0b = t.dominance_span_impl(0);
      for (uintlen_t d = 0; d < nn; ++d)
        if (sp1b[size_t(d)] != t.dominance_data[size_t(sz + d)] ||
            csp1b[size_t(d)] != sp1b[size_t(d)] ||
            sp0b[size_t(d)] != want_depth[size_t(d)])
          fail("s112d-span1-junk-view", seed);
      g_checks++;
    }
    // the fold-count mirror -- total_nonconst_count over the
    // copy-targets stage ( the member 's own definition , mirrored )
    {
      draft_t mid = draft_t::make_copy_targets(args, seeds);
      uintlen_t want_nonconst{};
      for (uintlen_t d = 0; d < nn; ++d)
        want_nonconst +=
            uintlen_t(!mid.analysis_of_def[size_t(d)].is_constlike());
      if (mid.total_nonconst_count != want_nonconst)
        fail("s112d-nonconst-count", seed);
      g_checks++;
    }
    // the update_operation contract -- both return polarities , the word
    // lands , the others keep , the identity call the no-op
    {
      draft_t t = r;
      const uintlen_t d = uintlen_t(g_div.mod(rng(), nn, seed));
      const la_def_t before = t.analysis_of_def[size_t(d)];
      const la_def_t w =
          g_div.mod(rng(), 4, seed) == 0
              ? la_def_t{uintlen_t(rng())}
              : la_def_t::make_def(uintlen_t(rng()),
                                   op_t(g_div.mod(rng(), 8, seed)));
      const bool changed = t.update_operation(d, w);
      if (changed != (w != before))
        fail("s112d-update-ret", seed);
      if (t.analysis_of_def[size_t(d)] != w)
        fail("s112d-update-word", seed);
      for (uintlen_t other = 0; other < nn; ++other)
        if (other != d && t.analysis_of_def[size_t(other)] !=
                              r.analysis_of_def[size_t(other)])
          fail("s112d-update-prefix", seed);
      if (t.update_operation(d, t.analysis_of_def[size_t(d)]))
        fail("s112d-update-noop-ret", seed);
      if (t.analysis_of_def[size_t(d)] != w)
        fail("s112d-update-noop-word", seed);
      g_checks += 2;
    }
    // the eager face -- the DIRECT calls at the fixpoint : the word comes
    // back identical ( the no-op ) , the buffer re-zeroed ( the zero_out
    // half of the contract ) , the commit side answers false
    if (r.total_nonconst_count) {
      std::vector<uintlen_t> buf(sz, 0);
      std::span<uintlen_t> buf_sp{buf};
      for (uintlen_t d = 0; d < nn; ++d) {
        const la_def_t got = r.get_updated_operation_eagar(
            buf_sp, d, r.analysis_of_def[size_t(d)]);
        if (got != r.analysis_of_def[size_t(d)])
          fail("s112d-eager-fixpoint-noop", seed);
        if (r.update_operation(d, got))
          fail("s112d-eager-commit-noop", seed);
        for (uintlen_t wI = 0; wI < sz; ++wI)
          if (buf[size_t(wI)] != 0)
            fail("s112d-eager-buffer-zero-out", seed);
        g_checks++;
      }
    }
    // the drivers themselves -- the eager loop + the sweep at the fixpoint
    if (r.update_operation_oracle())
      fail("s112d-eager-driver-noop", seed);
    if (r.update_operations())
      fail("s112d-lazy-driver-noop", seed);
    g_checks += 2;
  }

  // ( s112e ) for_each_dom_scoped_block -- the shared scoped dominator
  // preorder over built forests : the raw-rows face + the CSR face ( the
  // forest 's range ( ) ) , both against an independent recursive DFS
  // mirror -- the capture / enter / leave event log , the marks
  // discipline ( the subtree 's growth fully dies at the leave ) , the
  // junk-child skip rule ( the out-of-range + none_v rows )
  {
    struct s112_marks_t {
      uintlen_t table_size{};
    };
    // the lib walk driver -- my own table discipline riding the callbacks
    // ( the block 's own scan at the enter , the marks-truncating leave )
    // , the event log triple per callback ( kind , block , value )
    const auto drive = [&](const auto &dom_rows,
                           const std::vector<std::vector<uintlen_t>> &rowsv,
                           std::vector<uintlen_t> &logv) {
      std::vector<uintlen_t> table{};
      mjz::graph_ns::opt_ns::for_each_dom_scoped_block<pi_version_v,
                                                       s112_marks_t>(
          dom_rows,
          [&]() noexcept -> s112_marks_t {
            logv.push_back(0);
            logv.push_back(0);
            logv.push_back(uintlen_t(table.size()));
            return s112_marks_t{uintlen_t(table.size())};
          },
          [&](uintlen_t b) noexcept {
            logv.push_back(1);
            logv.push_back(b);
            logv.push_back(uintlen_t(table.size()));
            for (uintlen_t kk = 0; kk < 1 + uintlen_t(rowsv[size_t(b)].size());
                 ++kk)
              table.push_back(b); // the block 's own scan
          },
          [&](uintlen_t b, s112_marks_t m) noexcept {
            if (table.size() !=
                m.table_size + 1 + uintlen_t(rowsv[size_t(b)].size()))
              fail("s112e-subtree-leak", seed);
            logv.push_back(2);
            logv.push_back(b);
            logv.push_back(m.table_size);
            table.resize(m.table_size);
          });
    };
    // the independent mirror -- a plain recursive DFS , the same table
    // discipline + the same log ( the capture before the enter , the
    // children in row order , the junk skipped )
    const auto mirror = [&](const std::vector<std::vector<uintlen_t>> &rowsv,
                            std::vector<uintlen_t> &logv) {
      const uintlen_t nb = uintlen_t(rowsv.size());
      std::vector<uintlen_t> table{};
      std::function<void(uintlen_t)> dfs = [&](uintlen_t b) {
        const uintlen_t m = uintlen_t(table.size());
        logv.push_back(0);
        logv.push_back(0);
        logv.push_back(m);
        logv.push_back(1);
        logv.push_back(b);
        logv.push_back(m);
        for (uintlen_t kk = 0; kk < 1 + uintlen_t(rowsv[size_t(b)].size());
             ++kk)
          table.push_back(b);
        for (uintlen_t ch : rowsv[size_t(b)])
          if (ch < nb)
            dfs(ch);
        if (table.size() != m + 1 + uintlen_t(rowsv[size_t(b)].size()))
          fail("s112e-mirror-subtree-leak", seed);
        logv.push_back(2);
        logv.push_back(b);
        logv.push_back(m);
        table.resize(m);
      };
      if (nb)
        dfs(0);
    };
    // the built forest : the parents drawn in [ 0 , b ) ( the tree rooted
    // at 0 -- the walk 's own start ) + the junk children ( the
    // out-of-range + none_v + the huge bit -- the family 's junk rule )
    // + the duplicate real child ( the walk enters it twice )
    const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows(nb);
    for (uintlen_t b = 1; b < nb; ++b)
      rows[size_t(uintlen_t(g_div.mod(rng(), b, seed)))].push_back(b);
    for (uintlen_t b = 0; b < nb; ++b) {
      if (g_div.mod(rng(), 3, seed) != 0)
        continue;
      rows[size_t(b)].push_back(nb + 1);
      rows[size_t(b)].push_back(nb + uintlen_t(g_div.mod(rng(), 4, seed)));
      rows[size_t(b)].push_back(uintlen_t(-1));
      rows[size_t(b)].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
    }
    if (nb > 1 && g_div.mod(rng(), 5, seed) == 0)
      rows[size_t(0)].push_back(uintlen_t(1 + g_div.mod(rng(), nb - 1, seed)));
    std::vector<uintlen_t> logA{}, logB{}, logM{};
    drive(rows, rows, logA); // the raw-rows face
    mirror(rows, logM);
    const auto forest = make_basic_forest<pi_version_v>(rows);
    auto rowsf = forest.range(); // the CSR face
    drive(rowsf, rows, logB);
    if (logA != logM || logB != logM)
      fail("s112e-walk-log", seed);
    g_checks += 3;
    // the empty board -- no rows at all , the walk answers nothing
    {
      const std::vector<std::vector<uintlen_t>> empty{};
      std::vector<uintlen_t> logE{}, logEM{}, logEF{};
      drive(empty, empty, logE);
      mirror(empty, logEM);
      if (logE != logEM || !logE.empty())
        fail("s112e-empty-board", seed);
      const auto eforest = make_basic_forest<pi_version_v>(empty);
      auto erows = eforest.range();
      drive(erows, empty, logEF);
      if (logEF != logEM)
        fail("s112e-empty-board-csr", seed);
      g_checks += 2;
    }
    // the harness CFG 's own dominator tree ( my own CHK instance -- no
    // dependence on the state 's filled reference ) : the dom children
    // rows , the same three-way differential
    {
      const uintlen_t cn = uintlen_t(c.raw_succs.size());
      std::vector<std::vector<uintlen_t>> drows(cn);
      if (cn) {
        const ref_dominators_t cfg_ref(c.raw_succs, c.entries);
        for (uintlen_t b = 0; b < cn; ++b) {
          const uintlen_t dom = cfg_ref.idom[size_t(b)];
          if (dom == uintlen_t(-1) || dom == cfg_ref.root || dom == b)
            continue;
          drows[size_t(dom)].push_back(b);
        }
      }
      std::vector<uintlen_t> logD{}, logDF{}, logDM{};
      drive(drows, drows, logD);
      mirror(drows, logDM);
      const auto dforest = make_basic_forest<pi_version_v>(drows);
      auto drowsf = dforest.range();
      drive(drowsf, drows, logDF);
      if (logD != logDM || logDF != logDM)
        fail("s112e-cfg-dom-walk", seed);
      g_checks += 3;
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
inline int run_test_graph_fuzz_ssa_s112_def_t_eager_family(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s112_def_t_eager_family",
      [](fn::fuzz_state_t &st) { fn::s112_def_t_eager_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
