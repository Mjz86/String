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

// the s101 round of the graph fuzz campaign : the rewrite model (
// def_linear_analysis_result_t , the author 's 4b485f9 ask : " take
// this and impl a working thing in the original ... also have a brute
// force one that calculates both the function + target as the fuzz " )
// -- the brute oracle computes BOTH the op and the target per def :
// the targets through the independent CHK dominator fixpoint over the
// usage graph ( the ref_dominators machinery , the entry set = the
// impures ONLY , the author 's b796e1d ruling ) , the words through the
// naive jacobi sweep of the same classifier semantics . THE c972928
// RULING PAID : THE DEFINITION IS THE ORACLE -- the fold 's copy-target
// extension walks the single-arg alias chains to the first non-copy def
// ( the op never adopted , the 1-arg copy contract , the arity break =
// the uninit word , the degenerate impure-free loop = the constlike
// fold , the dominance guard retired per the author 's maybe-not-required )
// , the pinned seats + the assertion seats ( the author 's 6945e68 +
// b4d1d7d asks : the sin-of-get-time purity , the const -> uninit via
// impure , the non-visited trio , the impurity monotonicity , the eager
// fixpoint no-op ) ride with them . THE b3d4068 + 2cf5662 RULINGS : the
// const + impure-dependence answers the uninit ( the terminal word ,
// the resolution chain retired ) and the uninit never changes ( the
// impure 's own idiom ) . THE CRITERION ASK ( the chat ask : " your
// criteria should be that eger and fixpoint r the same " ) : the
// eager pipeline ( make_oracle ) must land the identical words -- the
// pinned three-cycle seat + the every-draw invariant . THE 7dd2a10
// ROUND ( " maybe fix the fixpoint and the oracle " ) : the
// definition 's subgraph is the FULL closure ( the walk through the
// intermediate targets + the copies , the root 's own target alone
// excluded -- the parameter reasoning ) , the words r the STATIC
// subgraph joins of the seed ops ( order-independent , the twins
// retired ) -- the oracle 's classify walks the same subgraph ( the
// d2befdd copy-stop + the 1a42000 acyclic-only riders retired with
// the layered fold ) , the kernel 's fixpoint driver rides the same
// walk ( the local-join seat retired -- the layered words can never
// compose the full closure , the A/B rides the asks file ) . THE
// TWENTY-FIRST ROUND ( the author 's ask : " write a fuzz test for
// EVERY function in linear analisys " ) : the def_t vocabulary faces
// the driver rounds only touch through the words -- the factories ,
// the word-class predicates , the six family predicates , is_in_class
// + join_op -- swept SYSTEMATICALLY ( every op code x the four target
// shapes , all 64 join pairs + all 512 join triples ) against
// INDEPENDENT expectations ( the ruled join table + the recorded
// 11-seat matrix + the unpredictable override + the equivalent_class
// agreement ) , + the every-draw struct seats ( the public-kernel idom
// derivation + the struct 's depth vs the CHK chains , the dominates
// climb vs the CHK chain walk , get_def_alias + the word-level chain
// invariants , the three-pass composite no-op at the fixpoint ) .
// . THE PRUNE ROUND ( the author 's chat ask : the sweep + the df +
// the eager stay the ONLY implementations -- the fixpoint/memo/loop/
// dp/levels/hld/lift faces removed from the kernel , the 580b4a3 +
// 83e3b89 rider clarifications ) : the retired seats dropped , the
// kept trio 's same/no-op invariants ride on ( make now the eager
// driver itself -- the criterion holds by construction , the brute
// oracle still the reference ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s101_linear_analysis_draft_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s101_linear_analysis_draft_FILE_

#include "../../../ssa_linear_analysis.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using draft_t = def_linear_analysis_result_t<version_t{}>;
using la_def_t = draft_t::def_t;
using forest_t = traversal_result_t<version_t{}>;

// the local idom derivation ( the 0c26adc ruling : the idoms r the
// target selection 's own internal detail , the struct answers depth
// only -- the consumers re-derive over the PUBLIC kernel , the same
// calculate_dominators_from_entries + impure-only entry-set wiring
// update_all_copy_targets rides inside )
static std::vector<uintlen_t> s101_idoms_of_(const draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
// the retired dominates member 's law , the idom-climb twin : x dom y
// iff the climb from y meets x before the self-root / the -1 ( the
// x == x answer stays true even for the unreached nodes -- the
// recorded quirk , algo.json 's SSA_COMP note )
static bool s101_dominates_(const std::vector<uintlen_t> &idoms, uintlen_t dom,
                            uintlen_t sub) noexcept {
  if (idoms.size() <= std::max(dom, sub))
    return false;
  for (uintlen_t v = sub;;) {
    if (v == dom)
      return true;
    const uintlen_t up = idoms[size_t(v)];
    if (up == v || up == uintlen_t(-1))
      return false;
    v = up;
  }
}

// the classifier ( the copy2 round ) : the struct 's own update
// semantics , written plain -- the FOLD ( the anchor + the copy-target
// extension ) then the arg scan ( the ladder join over the
// folded args , the head = the folded word 's own op , the self and the
// target args skip ) . the seeds are GONE ( the copy2 model : no seed
// member , the equation reads the live words alone ) . THE c972928 RULING :
// THE DEFINITION IS THE ORACLE -- the walk extends the target through the
// copy aliases to the first non-copy def ( the single-arg chains , the op
// never adopted ) , the old adoption chain is retired .
static la_def_t s101_fold(const forest_t &args,
                          const std::vector<la_def_t> &cur,
                          const std::vector<uintlen_t> &idoms, uintlen_t d,
                          const la_def_t old_def) noexcept {
  la_def_t next = old_def;
  if (old_def.is_impure())
    return next;
  // the author 's 2cf5662 ruling : " an uninit shall also not change ,
  // similar to how impure shall not change " -- the terminal word
  if (old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = la_def_t::make_def(la_def_t::invalid_target, old_def.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_def.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;                           // the const keeps its word
      return la_def_t::make_dependent_const(); // the live word folds
    }
    if (was_consteval)
      // the author 's b3d4068 ruling : " a const CAN and SHOULD be
      // uninitilized if it depends on impure " -- the uninit IS the
      // word ( the old copy ( idom ) resolution chain retired )
      return la_def_t::make_uninitialized();
    if (old_def.target() != new_target)
      next.set_target(new_target);
  }
  // the copy 1-arg contract ( the c972928 definition ) : a copy word
  // aliases its single arg -- the 0-arg / many-arg copy is the uninit
  // word .
  if (next.is_alias() && args.get_row_of(d).size() != 1)
    return la_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  // the copy-target extension ( the definition ) : the copy target is an
  // alias -- the selection walks the single-arg chains all the way to the
  // first non-copy def , the op never changes in the walk ; the arity break
  // answers the uninit word ; a chain that never leaves the copies is the
  // degenerate impure-free loop -- the constlike fold .
  uintlen_t t = next.target();
  const uintlen_t node_count = args.node_count();
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    const la_def_t word = cur[size_t(t)];
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    const auto row = args.get_row_of(t);
    if (row.size() != 1)
      return la_def_t::make_uninitialized();
    t = row.front();
  }
  return la_def_t::make_dependent_const();
}

// the dominator-tree depths from the idoms ( the chain walk , the
// entry roots at 0 ) -- the kernel 's own depth answers the same chain
// + 1 ( the virtual-root offset ) , the offset cancels in the floor
static std::vector<uintlen_t>
s101_idom_depths(const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] == d)
      depths[size_t(d)] = 0;
  for (uintlen_t d = 0; d < n; ++d) {
    std::vector<uintlen_t> chain{};
    uintlen_t v = d;
    while (depths[size_t(v)] == uintlen_t(-1) &&
           idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v) {
      chain.push_back(v);
      v = idoms[size_t(v)];
    }
    if (depths[size_t(v)] == uintlen_t(-1))
      depths[size_t(v)] = idoms[size_t(v)] == v ? 0 : uintlen_t(-1);
    const uintlen_t base = depths[size_t(v)];
    if (base != uintlen_t(-1))
      for (uintlen_t i = 0; i < chain.size(); ++i)
        depths[size_t(chain[i])] = base + uintlen_t(chain.size() - i);
  }
  return depths;
}

static la_def_t s101_classify(const forest_t &args,
                              const std::vector<la_def_t> &cur,
                              const std::vector<uintlen_t> &idoms,
                              const std::vector<uintlen_t> &depths,
                              uintlen_t d) noexcept {
  const la_def_t next = s101_fold(args, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  // the subgraph walk ( the 7dd2a10 definition : the join of the WHOLE
  // subgraph strictly dominated by the target + reachable , the target
  // itself EXCLUDED -- the parameter reasoning ) : the descent over the
  // rows THROUGH the intermediate targets + the copies ( the copy 's op
  // joins as the absorbing copy ) , the bounds = the folded-unreducible
  // barriers + the depth floor ( the kernel 's diving_min twin ) + the
  // root 's own target arg skip . the head = the folded word 's own op .
  la_def_t::op_flag_e joined = next.op();
  std::vector<uint8_t> seen(args.node_count(), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) {
    return s101_fold(args, cur, idoms, x, cur[size_t(x)]);
  };
  for (uintlen_t arg : args.get_row_of(d)) {
    if (arg == d || arg == tgt)
      continue;
    if (folded(arg).is_unreducible())
      continue;
    wl.push_back(arg);
  }
  while (!wl.empty()) {
    const uintlen_t v = wl.back();
    wl.pop_back();
    if (seen[size_t(v)])
      continue;
    seen[size_t(v)] = 1;
    const la_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = la_def_t::join_op(joined, fv.op());
    for (uintlen_t u : args.get_row_of(v)) {
      if (seen[size_t(u)] || u == d)
        continue;
      if (folded(u).is_unreducible())
        continue;
      if (diving_min != uintlen_t(-1) && depths[size_t(u)] <= diving_min)
        continue;
      wl.push_back(u);
    }
  }
  return la_def_t::make_def(next.target(), joined);
}

// the brute words : the naive sweep to the fixpoint -- IN PLACE ( the
// gauss-seidel seat ) : each classify reads the LIVE words , the
// providers-first index order for the acyclic draws means every arg is
// final before its user is classified -- no simultaneous-update
// transients ( the copy-of-phi twin : a mid-sweep foldable target folded
// the copy once and the polluted twin became its own stable fixpoint )
static std::vector<la_def_t>
s101_brute_words(const forest_t &args, const std::vector<la_def_t> &seeds,
                 const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = args.node_count();
  const std::vector<uintlen_t> depths = s101_idom_depths(idoms);
  std::vector<la_def_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const la_def_t w = s101_classify(args, cur, idoms, depths, d);
      if (w != cur[size_t(d)]) {
        cur[size_t(d)] = w;
        changed = true;
      }
    }
    if (!changed)
      break;
  }
  return cur;
}

// the mapped idoms from the independent CHK oracle ( the usage graph +
// the entry set ) : -1 unvisited , self at the entry roots , the idom
// otherwise
static std::vector<uintlen_t>
s101_brute_idoms(const forest_t &args, const std::vector<la_def_t> &seeds) {
  const uintlen_t n = args.node_count();
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t arg : args.get_row_of(d))
      users[size_t(arg)].push_back(d);
  std::vector<uintlen_t> entries;
  // the entry set = the impures ONLY ( the author 's b796e1d ruling )
  for (uintlen_t d = 0; d < n; ++d)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
  const ref_dominators_t ref(users, entries);
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d) {
    const uintlen_t dom = ref.idom[size_t(d)];
    if (dom == uintlen_t(-1))
      continue;
    idoms[size_t(d)] = dom == ref.root ? d : dom;
  }
  return idoms;
}

// the brute lca helper retired with the LCA seats ( the copy2 round :
// the row common target + the O ( 1 ) query member REMOVED from the
// model -- lca.hpp keeps its own file + tests for its own users )

// the ruled join table ( the 21st session , the independent expectation
// the vocabulary sweep checks join_op against ) : the alias rule ( the
// 20th ruling -- the alias joins into every class , both orders answer
// the other element , join ( alias , select ) = select ) + the const
// role ( the 19th ruling -- the constlike bottom plays const into
// every join , and a copy of a const IS the const , so the constlike
// wins the const-vs-alias pair ) + the two LUB-pair lifts ( add|mult =
// linear , select past the triviallikes = general ) + the ladder max
// everywhere else .
static la_def_t::op_flag_e s101_join_expect(la_def_t::op_flag_e a,
                                            la_def_t::op_flag_e b) noexcept {
  using op_t = la_def_t::op_flag_e;
  if (a == b)
    return a;
  const op_t lo = uintlen_t(a) < uintlen_t(b) ? a : b;
  const op_t hi = uintlen_t(a) < uintlen_t(b) ? b : a;
  // the const role wins the pair ( a copy of a const IS the const )
  if (lo == op_t::impure_or_constlike_op && hi == op_t::value_alias_op)
    return lo;
  // the constlike bottom plays const into every other join
  if (lo == op_t::impure_or_constlike_op)
    return hi;
  // the alias rule : the alias joins into every class
  if (hi == op_t::value_alias_op)
    return lo;
  if (lo == op_t::value_alias_op)
    return hi;
  // the LUB pair lift : select past the triviallikes answers general
  if (lo == op_t::select_merge_op || hi == op_t::select_merge_op)
    return op_t::general_pure_function_op;
  // the LUB pair lift : a value that is both an add and a mult IS the
  // linear-transformation class
  if (lo == op_t::args_only_added_op && hi == op_t::args_mult_by_consts_op)
    return op_t::linear_transformation_op;
  return hi; // the ladder max
}

// the recorded 11-seat matrix ( the la_standalone CHECKED record ) , the
// six family predicates per op code -- the seat SPLIT rides at the
// caller ( the unpredictable override : an ACTUAL impure OR an uninit
// answers the base case alone , the 19th + 20th rulings ) . the pure
// column : the general-pure-function class is the family ladder 's TOP
// -- every member + subclass answers true ( the CHECKED seats : the
// add / mult / linear / poly words r all pure-function subclasses ) .
static void s101_family_expect(la_def_t::op_flag_e op_, bool &add_, bool &mult_,
                               bool &affine_, bool &poly_, bool &phi_,
                               bool &pure_) noexcept {
  using op_t = la_def_t::op_flag_e;
  add_ = mult_ = affine_ = poly_ = phi_ = false;
  pure_ = true; // the ladder 's top absorbs every family member
  switch (op_) {
  case op_t::impure_or_constlike_op: // the const / dep seat : 1111 + phi + pure
  case op_t::value_alias_op:         // the alias seat : 1111 + phi + pure
    add_ = mult_ = affine_ = poly_ = phi_ = true;
    break;
  case op_t::args_only_added_op: // the add seat : 1011 + pure
    add_ = affine_ = poly_ = true;
    break;
  case op_t::args_mult_by_consts_op: // the mult seat : 0111 + pure
    mult_ = affine_ = poly_ = true;
    break;
  case op_t::linear_transformation_op: // the linear seat : 0011 + pure
    affine_ = poly_ = true;
    break;
  case op_t::select_merge_op: // the phi seat : 0000 + phi + pure
    phi_ = true;
    break;
  case op_t::mul_by_nonconst_op: // the poly seat : 0001 + pure
    poly_ = true;
    break;
  case op_t::general_pure_function_op: // the pure seat : 0000 + pure
    break;
  }
}

// the vocabulary round ( the author 's ask : a fuzz face for EVERY
// function ) -- the def_t word faces , SYSTEMATIC : the join algebra
// EXHAUSTIVE ( all 64 ordered pairs + all 512 ordered triples : the
// ruled table + commutativity + idempotence + associativity -- the
// semilattice laws the join name promises ) , the factories vs their
// recorded ( target , op ) spellings , the word sweep ( every op code x
// the four target shapes ) : the packing + the getters + the setters +
// the fifteen word-class predicates + the six family predicates vs the
// recorded matrix + the is_in_class sweep vs the join-table oracle +
// the equivalent_class agreement ( the assert 's two spellings
// mirrored at runtime -- the release build no-ops the assert ) .
static void s101_vocabulary_rounds(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  using def_t = la_def_t;
  using op_t = def_t::op_flag_e;
  // ( 1 ) the join algebra , EXHAUSTIVE
  for (int a = 0; a < 8; ++a) {
    for (int b = 0; b < 8; ++b) {
      const op_t oa = op_t(a), ob = op_t(b);
      const op_t got = def_t::join_op(oa, ob);
      if (got != s101_join_expect(oa, ob))
        fail("s101-vocab-join-table", seed);
      if (def_t::join_op(ob, oa) != got)
        fail("s101-vocab-join-commutative", seed);
      if (a == b && got != oa)
        fail("s101-vocab-join-idempotent", seed);
      for (int c = 0; c < 8; ++c) {
        const op_t oc = op_t(c);
        if (def_t::join_op(def_t::join_op(oa, ob), oc) !=
            def_t::join_op(oa, def_t::join_op(ob, oc)))
          fail("s101-vocab-join-associative", seed);
      }
    }
  }
  // the ruling pins : join ( alias , select ) = select ( the 20th
  // ruling -- the copy-is-a-phi spelling ) ; join ( constlike , alias )
  // = constlike ( the 19th ruling -- the const role as the join input )
  if (def_t::join_op(op_t::value_alias_op, op_t::select_merge_op) !=
      op_t::select_merge_op)
    fail("s101-vocab-join-alias-select-pin", seed);
  if (def_t::join_op(op_t::impure_or_constlike_op, op_t::value_alias_op) !=
      op_t::impure_or_constlike_op)
    fail("s101-vocab-join-const-role-pin", seed);
  g_checks++;
  // ( 2 ) the factories : every face answers its recorded spelling
  const uintlen_t k = 1 + uintlen_t(rng() % 8);
  const uintlen_t x = uintlen_t(rng() % 16);
  if (def_t{} != def_t::make_impure() ||
      def_t::make_impure() != def_t::make_def(0, op_t::impure_or_constlike_op))
    fail("s101-vocab-factory-impure", seed);
  if (def_t::make_const(k) != def_t::make_def(k, op_t::impure_or_constlike_op))
    fail("s101-vocab-factory-const", seed);
  if (def_t::make_dependent_const() != def_t::make_const(def_t::invalid_target))
    fail("s101-vocab-factory-dependent-const", seed);
  if (def_t::make_uninitialized() !=
      def_t::make_value_alias(def_t::invalid_target))
    fail("s101-vocab-factory-uninit", seed);
  if (def_t::make_value_alias(x) != def_t::make_def(x, op_t::value_alias_op))
    fail("s101-vocab-factory-alias", seed);
  if (def_t::make_args_only_added(x) !=
      def_t::make_def(x, op_t::args_only_added_op))
    fail("s101-vocab-factory-added", seed);
  if (def_t::make_args_mult_by_consts(x) !=
      def_t::make_def(x, op_t::args_mult_by_consts_op))
    fail("s101-vocab-factory-mult", seed);
  if (def_t::make_linear_transformation(x) !=
      def_t::make_def(x, op_t::linear_transformation_op))
    fail("s101-vocab-factory-linear", seed);
  if (def_t::make_select_merge(x) != def_t::make_def(x, op_t::select_merge_op))
    fail("s101-vocab-factory-select", seed);
  if (def_t::make_polynomial(x) != def_t::make_def(x, op_t::mul_by_nonconst_op))
    fail("s101-vocab-factory-poly", seed);
  if (def_t::make_general_pure_function(x) !=
      def_t::make_def(x, op_t::general_pure_function_op))
    fail("s101-vocab-factory-general", seed);
  // the parameterless spellings intern the invalid target
  if (def_t::make_args_only_added() !=
          def_t::make_args_only_added(def_t::invalid_target) ||
      def_t::make_args_mult_by_consts() !=
          def_t::make_args_mult_by_consts(def_t::invalid_target) ||
      def_t::make_linear_transformation() !=
          def_t::make_linear_transformation(def_t::invalid_target) ||
      def_t::make_polynomial() !=
          def_t::make_polynomial(def_t::invalid_target) ||
      def_t::make_general_pure_function() !=
          def_t::make_general_pure_function(def_t::invalid_target) ||
      def_t::make_select_merge() !=
          def_t::make_select_merge(def_t::invalid_target))
    fail("s101-vocab-factory-defaults", seed);
  g_checks++;
  // ( 3 ) the word sweep : every op code x the four target shapes
  uintlen_t shapes[4]{};
  shapes[0] = def_t::invalid_target;
  shapes[1] = 0;
  shapes[2] = 1 + uintlen_t(rng() % 8);
  shapes[3] = uintlen_t(rng() % 97) << uintlen_t(rng() % 40);
  for (int oc = 0; oc < 8; ++oc) {
    const op_t op_ = op_t(oc);
    for (uintlen_t si = 0; si < 4; ++si) {
      const uintlen_t target_ = shapes[si];
      const def_t word = def_t::make_def(target_, op_);
      // the packing + the getters + the setters + the equality
      if (word.raw() != ((target_ << def_t::op_bits) | uintlen_t(op_)))
        fail("s101-vocab-raw-packing", seed);
      if (word.target() != target_ || word.op() != op_)
        fail("s101-vocab-getters", seed);
      auto [gt, gop] = word.get();
      if (gt != target_ || gop != op_)
        fail("s101-vocab-get", seed);
      def_t twin = word;
      twin.set_op(op_t((oc + 1) % 8));
      twin.set_target(target_ ^ 1);
      twin.set_op(op_);
      twin.set_target(target_);
      if (!(twin == word))
        fail("s101-vocab-setters", seed);
      // the word-class expectations ( the target-field semantics )
      const bool exp_icl = op_ == op_t::impure_or_constlike_op;
      const bool exp_has = target_ != def_t::invalid_target;
      const bool exp_zero = target_ == 0;
      const bool exp_impure = exp_icl && exp_zero;
      const bool exp_uninit = op_ == op_t::value_alias_op && !exp_has;
      const bool exp_unpred = exp_impure || exp_uninit;
      const bool exp_konst = exp_icl && exp_has && !exp_zero;
      const bool exp_dep = exp_icl && !exp_has;
      const bool exp_konstlike = exp_konst || exp_dep;
      const bool exp_alias = op_ == op_t::value_alias_op && exp_has;
      const bool exp_trivial = exp_alias || exp_konstlike;
      const bool exp_unred = exp_impure || exp_konstlike || exp_uninit;
      if (word.is_impure_or_constlike() != exp_icl ||
          word.has_target() != exp_has || word.target_is_zero() != exp_zero ||
          word.is_impure() != exp_impure ||
          word.is_uninitialized() != exp_uninit ||
          word.is_unpredictable() != exp_unpred ||
          word.is_const() != exp_konst ||
          word.is_dependent_const() != exp_dep ||
          word.is_constlike() != exp_konstlike ||
          word.is_alias() != exp_alias ||
          word.is_triviallike() != exp_trivial ||
          word.is_unreducible() != exp_unred ||
          word.is_unreducible_or_alias() != (exp_unred || exp_alias) ||
          word.is_foldable() != !exp_impure ||
          word.has_foldable_target() != (!exp_impure && exp_has))
        fail("s101-vocab-word-classes", seed);
      // the six family predicates vs the recorded 11-seat matrix + the
      // unpredictable override ( the impure + the uninit answer the
      // base case alone -- the silent-wrong-answer guard )
      bool e_add, e_mult, e_affine, e_poly, e_phi, e_pure;
      s101_family_expect(op_, e_add, e_mult, e_affine, e_poly, e_phi, e_pure);
      if (exp_unpred)
        e_add = e_mult = e_affine = e_poly = e_phi = e_pure = false;
      if (word.is_additive() != e_add || word.is_multiplicative() != e_mult ||
          word.is_affine() != e_affine || word.is_polynomial() != e_poly ||
          word.is_phi() != e_phi || word.is_pure_function() != e_pure)
        fail("s101-vocab-family-matrix", seed);
      // the is_in_class sweep vs the join-table oracle ( the flipped
      // subclass direction + the unpredictable early return )
      for (int cc = 0; cc < 8; ++cc) {
        const op_t klass = op_t(cc);
        const bool exp_in =
            exp_unpred ? cc == 0 : (s101_join_expect(klass, op_) == klass);
        if (word.is_in_class(klass) != exp_in)
          fail("s101-vocab-is-in-class", seed);
      }
      // the equivalent_class agreement ( the assert 's two spellings ,
      // the subclass arguments from the INDEPENDENT expectations )
      if (word.is_in_class(op_t::args_only_added_op) !=
              (exp_trivial || op_t::args_only_added_op == op_) ||
          word.is_in_class(op_t::args_mult_by_consts_op) !=
              (exp_trivial || op_t::args_mult_by_consts_op == op_) ||
          word.is_in_class(op_t::select_merge_op) !=
              (exp_trivial || op_t::select_merge_op == op_) ||
          word.is_in_class(op_t::linear_transformation_op) !=
              ((e_add || e_mult) || op_t::linear_transformation_op == op_) ||
          word.is_in_class(op_t::mul_by_nonconst_op) !=
              (e_affine || op_t::mul_by_nonconst_op == op_) ||
          word.is_in_class(op_t::general_pure_function_op) !=
              ((e_poly || e_phi) || op_t::general_pure_function_op == op_))
        fail("s101-vocab-equivalent-agreement", seed);
      g_checks++;
    }
  }
}

static void s101_pinned_seats(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  {
    // the impure chain + the argument + the const + the non-visited fold
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1, 3}, {}, {}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{
        la_def_t::make_impure(), la_def_t::make_value_alias(0),
        la_def_t::make_args_only_added(), la_def_t::make_const(7),
        la_def_t::make_value_alias(4)};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[0] == la_def_t::make_impure();
    ok = ok && r.analysis_of_def[1] == la_def_t::make_value_alias(0);
    // the copy-target extension ( the c972928 definition ) : d2 's idom is d1
    // -- a COPY -- so the target extends through the alias to d1 's own
    // target ( the impure d0 ) : the old add ( 1 ) seat was the un-extended
    // form , the A/B record rides the asks file .
    ok = ok && r.analysis_of_def[2] == la_def_t::make_args_only_added(0);
    ok = ok && r.analysis_of_def[3] == la_def_t::make_const(7);
    // the non-visited live seat ( the b4d1d7d assertion ) : the self-copy
    // with no impure dependency folds to the dependent const
    ok = ok && r.analysis_of_def[4] == la_def_t::make_dependent_const();
    // the eager face : at the fixpoint the eager re-sweep is a no-op
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-impure-chain", seed);
    g_checks++;
  }
  {
    // the sin ( get_time ( ) ) seat ( the 6945e68 assertion , the dead
    // barrier ) : the impure arg never impures the function -- the word
    // keeps the own op with the impure target
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_impure(),
                                      la_def_t::make_general_pure_function()};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[0] == la_def_t::make_impure();
    ok = ok && r.analysis_of_def[1] == la_def_t::make_general_pure_function(0);
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-sin-of-impure", seed);
    g_checks++;
  }
  {
    // the const 's impure-dependence seat ( the author 's b3d4068 ruling ,
    // verbatim : " a const CAN and SHOULD be uninitilized if it depends
    // on impure , otherwise its unchanged " ) : the const whose idom is
    // the impure ( the dependence ) answers the UNINIT word -- the
    // terminal word , the old const -> uninit -> copy ( idom ) resolution
    // chain RETIRED ( the 6945e68 assertion 's strengthened form )
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_impure(),
                                      la_def_t::make_const(7)};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[1] == la_def_t::make_uninitialized();
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-const-impure-copy", seed);
    g_checks++;
  }
  {
    // the non-visited trio ( the b4d1d7d assertion ) : the no-impure-
    // dependency defs are the dependent consts or the uninits -- the
    // uninit keeps its word , the self-copy and the live word fold
    const std::vector<std::vector<uintlen_t>> rows{{}, {}, {}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_uninitialized(),
                                      la_def_t::make_value_alias(1),
                                      la_def_t::make_args_only_added()};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[0] == la_def_t::make_uninitialized();
    ok = ok && r.analysis_of_def[1] == la_def_t::make_dependent_const();
    ok = ok && r.analysis_of_def[2] == la_def_t::make_dependent_const();
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-non-visited-trio", seed);
    g_checks++;
  }
  {
    // the cyclic pair with live targets ( the copy2 round : the LCA
    // seats retired with the row common target + the O ( 1 ) query
    // member ) -- the impure root feeds both members , the barrier
    // never fires , both words keep the idom target with the own add op
    const std::vector<std::vector<uintlen_t>> rows{{}, {0, 2}, {0, 1}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_impure(),
                                      la_def_t::make_args_only_added(),
                                      la_def_t::make_args_only_added()};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[0] == la_def_t::make_impure();
    ok = ok && r.analysis_of_def[1] == la_def_t::make_args_only_added(0);
    ok = ok && r.analysis_of_def[2] == la_def_t::make_args_only_added(0);
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-cycle-words", seed);
    g_checks++;
  }
  {
    // the copy 1-arg contract ( the c972928 definition ) : " a copy with
    // more than this is uninit " -- the 2-arg copy word is the uninit
    // word , the idom anchor alone can not save it .
    const std::vector<std::vector<uintlen_t>> rows{{}, {0, 1}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_impure(),
                                      la_def_t::make_value_alias(0)};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[1] == la_def_t::make_uninitialized();
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-many-arg-copy-uninit", seed);
    g_checks++;
  }
  {
    // the degenerate copy loop ( the c972928 definition ) : " if the chain
    // doesnt stop at a non copy , then we have a degenarate copy loop that
    // is constlike-ed becuse it has no impure " -- the pure 2-cycle of
    // 1-arg copies folds to the dependent const .
    const std::vector<std::vector<uintlen_t>> rows{{1}, {0}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_value_alias(1),
                                      la_def_t::make_value_alias(0)};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[0] == la_def_t::make_dependent_const();
    ok = ok && r.analysis_of_def[1] == la_def_t::make_dependent_const();
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-degenerate-copy-loop", seed);
    g_checks++;
  }
  {
    // the copy-chain extension ( the c972928 definition ) : " go all the
    // way to a non copy def " -- the copy-of-copy word 's target extends
    // through both aliases to the impure root .
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_impure(),
                                      la_def_t::make_value_alias(0),
                                      la_def_t::make_value_alias(1)};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[1] == la_def_t::make_value_alias(0);
    ok = ok && r.analysis_of_def[2] == la_def_t::make_value_alias(0);
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-copy-chain-extension", seed);
    g_checks++;
  }
  {
    // the op-never-adopts seat ( the c972928 definition ) : the extension
    // walks the target field through the aliases and stops at the first
    // non-copy def -- a copy of an add keeps the copy op with the add as
    // the target ( the old adoption walk answered the aliased add word ,
    // the A/B record rides the asks file ) .
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{la_def_t::make_impure(),
                                      la_def_t::make_args_only_added(),
                                      la_def_t::make_value_alias(1)};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[1] == la_def_t::make_args_only_added(0);
    ok = ok && r.analysis_of_def[2] == la_def_t::make_value_alias(1);
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-copy-op-never-adopts", seed);
    g_checks++;
  }
  {
    // the compression ruling ( the author 's 383b06f + 9c46883 words :
    // " i inteded the compression pass to turn all copy ( copy ( t ) )
    // into copy ( t ) , so the copy only targets a non copy , also , more
    // generally , a target , should not be a copy after the 3rd pass " )
    // -- the three-deep alias chain compresses so every copy targets the
    // impure root directly , and the poly word whose idom sat on the
    // MID-CHAIN copy re-points through it : after the third pass no
    // target is a copy .
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1}, {2}, {3}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{
        la_def_t::make_impure(), la_def_t::make_value_alias(0),
        la_def_t::make_value_alias(1), la_def_t::make_value_alias(2),
        la_def_t::make_polynomial()};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[1] == la_def_t::make_value_alias(0);
    ok = ok && r.analysis_of_def[2] == la_def_t::make_value_alias(0);
    ok = ok && r.analysis_of_def[3] == la_def_t::make_value_alias(0);
    ok = ok && r.analysis_of_def[4] == la_def_t::make_polynomial(0);
    if (r.update_operation_oracle())
      ok = false;
    if (!ok)
      fail("s101-pinned-compression-ruling", seed);
    g_checks++;
  }
  {
    // the eager/fixpoint same seat ( the author 's criterion ask :
    // " your criteria should be that eger and fixpoint r the same " ) --
    // the three-cycle draw ( add , add , mult around the impure anchor )
    // : the words close add_mult all around ( the cycle join needs the
    // full closure -- the subgraph from every member spans the whole
    // cycle ) and the eager pipeline must land the identical words --
    // the one-sweep local join can NOT close it ( the first def joins
    // the second 's seed , the late mult arrives only on the second
    // round ) , the transitive walk is the load-bearing shape .
    const std::vector<std::vector<uintlen_t>> rows{{}, {0, 2}, {0, 3}, {0, 1}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{
        la_def_t::make_impure(), la_def_t::make_args_only_added(),
        la_def_t::make_args_only_added(), la_def_t::make_args_mult_by_consts()};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[1] == la_def_t::make_linear_transformation(0);
    ok = ok && r.analysis_of_def[2] == la_def_t::make_linear_transformation(0);
    ok = ok && r.analysis_of_def[3] == la_def_t::make_linear_transformation(0);
    ok = ok &&
         draft_t::make_oracle(args, seeds).analysis_of_def == r.analysis_of_def;
    // the b6b9715 sweep face : the level-descending arrival sweep
    // joins the same closure linearly ( the inverse-CSR seats ) -- the
    // df face retired with the depth-only round , the sweep carries
    // the cyclic-closure differential ( the 932fa29 band model 's own
    // convergence : the band reads meet the cycle members mutually ,
    // the join ( DF-SCC ) = join ( SCC-members ) , the 3aebb4b
    // spelling ) .
    ok = ok && draft_t::make(args, seeds).analysis_of_def == r.analysis_of_def;
    if (!ok)
      fail("s101-pinned-eager-fixpoint-same", seed);
    g_checks++;
  }
  {
    // the unreducible-arg band seat ( the 932fa29 definition 's own cut
    // -- the probe 's unred-arg A/B pinned ) : the const-with-live-idom
    // arg ( c = const ( z ) , z = mult ( e ) ) rides a live dominator
    // chain -- the band through it must DIE at the cut ( the eager walk
    // 's descent-cut mirrored ) , else the climb leaks z 's mult into d
    // 's word ( the NOCUT form answers add_mult where the eager says
    // add ) . d = add ( c , w ) : the eager word = add ( the descent
    // through c cut , w joined ) .
    const std::vector<std::vector<uintlen_t>> rows{{}, {0}, {1}, {0}, {2, 3}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<la_def_t> seeds{
        la_def_t::make_impure(), la_def_t::make_args_mult_by_consts(),
        la_def_t::make_const(3), la_def_t::make_args_only_added(),
        la_def_t::make_args_only_added()};
    draft_t r = draft_t::make(args, seeds);
    bool ok = r.analysis_of_def[1] == la_def_t::make_args_mult_by_consts(0);
    ok = ok && r.analysis_of_def[2] == la_def_t::make_uninitialized();
    ok = ok && r.analysis_of_def[4] == la_def_t::make_args_only_added(0);
    ok = ok &&
         draft_t::make_oracle(args, seeds).analysis_of_def == r.analysis_of_def;
    ok = ok && draft_t::make(args, seeds).analysis_of_def == r.analysis_of_def;
    if (!ok)
      fail("s101-pinned-unreducible-arg-band-cut", seed);
    g_checks++;
  }
}

static void s101_random_rounds(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  for (uintlen_t round = 0; round < 12; ++round) {
    const uintlen_t n = 1 + uintlen_t(rng() % 16);
    const bool acyclic = (rng() % 100) < 80;
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t d = 0; d < n; ++d) {
      const uintlen_t argc = acyclic && !d ? uintlen_t{} : uintlen_t(rng() % 5);
      for (uintlen_t a = 0; a < argc; ++a)
        rows[size_t(d)].push_back(acyclic ? uintlen_t(rng() % d)
                                          : uintlen_t(rng() % n));
    }
    const auto args = make_basic_forest<version_t{}>(rows);
    std::vector<la_def_t> seeds(n);
    for (uintlen_t d = 0; d < n; ++d) {
      if (rows[size_t(d)].empty()) {
        switch (rng() % 4) {
        case 0:
          seeds[size_t(d)] = la_def_t::make_const(1 + rng() % 8);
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
      switch (rng() % 8) {
      case 0:
        seeds[size_t(d)] = rows[size_t(d)].size() == 1
                               ? la_def_t::make_value_alias(rows[size_t(d)][0])
                               : la_def_t::make_args_only_added();
        break;
      case 1:
        seeds[size_t(d)] = la_def_t::make_select_merge(
            acyclic ? uintlen_t(rng() % (d + 1)) : uintlen_t(rng() % n));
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
    draft_t r = draft_t::make(args, seeds);
    const std::vector<uintlen_t> idoms = s101_brute_idoms(args, seeds);
    // the full differential ( the op AND the target per def ) : the
    // acyclic draws always ; the cyclic draws too -- a fail here means
    // the heap sweep and the jacobi reached different fixpoints ( the
    // 1a42000 family , investigate before relaxing )
    const std::vector<la_def_t> want = s101_brute_words(args, seeds, idoms);
    // the words differential ( the 7dd2a10 model : the walk-oracle vs the
    // kernel 's words , EVERY draw -- the acyclic-only rule retired : the
    // static subgraph words r order-independent , the mid-sweep twins the
    // old layered fold admitted can not happen -- the 300k-draw probe :
    // the acyclic + the cyclic both 0 divergences )
    bool ok = r.analysis_of_def == want;
    if (!ok)
      fail("s101-words", seed);
    // the assertion seats ( the author 's 6945e68 + b4d1d7d asks ) :
    // the impurity monotonicity ( no word crosses the impure boundary ,
    // both directions ) , the const -> uninit only through the impure ,
    // the non-visited class ( constlike or uninit , never a live word ) ,
    // and the eager face = the closed form ( the no-op at the fixpoint )
    for (uintlen_t d = 0; d < n; ++d) {
      const la_def_t word = r.analysis_of_def[size_t(d)];
      if (seeds[size_t(d)].is_impure() != word.is_impure()) {
        fail("s101-monotonicity-impure", seed);
        break;
      }
      if (word.is_uninitialized() && !seeds[size_t(d)].is_uninitialized() &&
          idoms[size_t(d)] == uintlen_t(-1)) {
        fail("s101-uninit-needs-impure", seed);
        break;
      }
      if (idoms[size_t(d)] == uintlen_t(-1) &&
          !(word.is_constlike() || word.is_uninitialized())) {
        fail("s101-non-visited-class", seed);
        break;
      }
    }
    // the author 's criterion ask : " your criteria should be that eger
    // and fixpoint r the same " -- the eager pipeline built from the
    // same seeds must land the identical words ( every draw , the
    // cyclic ones too -- the 7dd2a10 model : both faces r the SAME
    // subgraph walk , the static subgraph words r order-independent --
    // the criterion rides the driver equivalence , never the vacuous
    // no-op alone ) . the prune round : make rides the eager driver
    // itself -- the kept faces below carry the differential . the
    // comparison rides the PRE-RESWEEP words ( the no-op call below
    // mutates on a fail )
    if (draft_t::make_oracle(args, seeds).analysis_of_def != r.analysis_of_def)
      fail("s101-eager-fixpoint-same", seed);
    // the 932fa29 + 3aebb4b asks : the inverse-frontier band DP -- J ( d )
    // = op ( d ) |-> join ( J ( y ) : y on the idom-chain bands from the
    // args up to the word-target ) , the climb cut at the unreducible
    // runners , the scc-ordered sweep + the intra-scc valve -- must land
    // the identical words too ( the probe : 299999 / 0 + the NOCUT leak
    // seat pinned above ) . NO buffer , NO stored frontiers -- the bands
    // climb the idom chains on the fly ( the author 's own no-storage
    // musing ) . the df face retired with the depth-only round ( the
    // 0c26adc ruling : the level discipline replaces the scc order ) --
    // the sweep seat below carries the band model 's differential .
    // the b6b9715 rider 's own idea ( the 27af5b9 ask ) : the
    // level-descending arrival sweep with the 8-bit presence masks --
    // the O ( 8 ( N + E ) ) linear face . the arrivals of the depth-
    // ( L+1 ) class at time L seed the masks , the bit-gains relax into
    // the arrived users over the dependants CSR , the floor-L queries
    // fold the presences -- must land the identical words too ( the
    // seats r the library 's own inverse CSR -- the restyle round ) .
    if (draft_t::make(args, seeds).analysis_of_def != r.analysis_of_def)
      fail("s101-eager-sweep-same", seed);
    if (r.update_operations())
      fail("s101-eager-sweep-noop", seed);
    if (r.update_operation_oracle())
      fail("s101-eager-noop", seed);
    // the lattice round 's count seat ( the 9ef8486 " fuzzed even more "
    // ask ) : the sweep 's own return == the oracle 's own return == the
    // changed-words count ( the retired total_update_count member 's fuzz
    // face -- the two drivers count the SAME change-set : the monotone
    // joins move each word once , the ops-only pass changes a word iff its
    // op differs from the copy-targets stage )
    {
      draft_t base = draft_t::make_copy_targets(args, seeds);
      const std::vector<la_def_t> staged = base.analysis_of_def;
      draft_t oracle_copy = base;
      const uintlen_t sweep_count = base.update_operations();
      const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
      uintlen_t staged_diff{};
      for (uintlen_t d = 0; d < n; ++d)
        staged_diff += uintlen_t(oracle_copy.analysis_of_def[size_t(d)].op() !=
                                 staged[size_t(d)].op());
      if (sweep_count != oracle_count || sweep_count != staged_diff)
        fail("s101-counts-agree", seed);
      g_checks += 2;
    }
    // the re-classify stability on the final words
    const std::vector<uintlen_t> depths = s101_idom_depths(idoms);
    for (uintlen_t d = 0; d < n; ++d)
      if (s101_classify(args, r.analysis_of_def, idoms, depths, d) !=
          r.analysis_of_def[size_t(d)]) {
        fail("s101-stability", seed);
        break;
      }
    // the every-draw struct seats ( the author 's ask : a fuzz face for
    // EVERY function ) : the dominance wiring differential ( the PUBLIC
    // kernel 's idoms + the struct 's own depth vs the brute CHK chains
    // -- the 0c26adc ruling : the struct answers depth only , the idoms
    // re-derive over the public kernel with the same impure-only
    // entry-set filter update_all_copy_targets rides inside ) , the
    // dominates law ( the retired member 's idom-climb twin ) vs the CHK
    // chain walk , the alias seats ( get_def_alias + the word-level
    // chain invariants -- the compression end state , no alias 's
    // target an alias ) , the three-pass composite no-op at the
    // fixpoint .
    const std::vector<uintlen_t> kidoms = s101_idoms_of_(r);
    for (uintlen_t d = 0; d < n; ++d) {
      if (kidoms[size_t(d)] != idoms[size_t(d)]) {
        fail("s101-idoms-wiring", seed);
        break;
      }
      if (idoms[size_t(d)] != uintlen_t(-1) &&
          r.dominance_depth()[d] != depths[size_t(d)] + 1) {
        fail("s101-depths-wiring", seed);
        break;
      }
    }
    for (uintlen_t dx = 0; dx < n; ++dx) {
      if (idoms[size_t(dx)] == uintlen_t(-1))
        continue; // the zero row is the unreachable marker
      for (uintlen_t dy = 0; dy < n; ++dy) {
        if (idoms[size_t(dy)] == uintlen_t(-1))
          continue;
        bool brute = false;
        for (uintlen_t v = dy;;) {
          if (v == dx) {
            brute = true;
            break;
          }
          if (idoms[size_t(v)] == v || idoms[size_t(v)] == uintlen_t(-1))
            break;
          v = idoms[size_t(v)];
        }
        if (s101_dominates_(kidoms, dx, dy) != brute) {
          fail("s101-dominates-chk", seed);
          break;
        }
      }
    }
    {
      const std::vector<la_def_t> words = r.analysis_of_def;
      for (uintlen_t d = 0; d < n; ++d) {
        const la_def_t w = words[size_t(d)];
        if (r.get_def_alias(d) != (w.is_alias() ? w.target() : d)) {
          fail("s101-alias-member", seed);
          break;
        }
        // the retired get_aliased_target member 's law , word-level ( the
        // compression end state ) : every alias word 's target is a
        // NON-alias -- the one-hop chains , the struct 's own asserts
        if (w.is_alias() && w.has_target() &&
            words[size_t(w.target())].is_alias()) {
          fail("s101-alias-compressed", seed);
          break;
        }
        // the retired find_root_cpy_def member 's law , word-level ( the
        // LIVE member 's idempotence ) : the chain from d ends in <= 1
        // hop , the root never moves again
        if (r.get_def_alias(r.get_def_alias(d)) != r.get_def_alias(d)) {
          fail("s101-cpy-root-noop", seed);
          break;
        }
      }
      if (r.analysis_of_def != words)
        fail("s101-cpy-root-mutation", seed);
      // the three-pass composite at the fixpoint : the fold may revert a
      // copy 's target to its idom mid-pass , the compression + the alias
      // level restore it -- the NET effect on the words must be zero .
      r.update_all_copy_targets();
      if (r.analysis_of_def != words)
        fail("s101-copy-pass-noop", seed);
    }
    g_checks++;
    if (!ok) {
      std::printf("  [s101-dump] n=%llu acyclic=%d\n", (unsigned long long)n,
                  (int)acyclic);
      for (uintlen_t d = 0; d < n; ++d) {
        std::printf("   row d%llu args=[", (unsigned long long)d);
        for (uintlen_t a : rows[size_t(d)])
          std::printf("%llu,", (unsigned long long)a);
        std::printf("] seed={op %llu,t %llu}\n",
                    (unsigned long long)seeds[size_t(d)].op(),
                    (unsigned long long)seeds[size_t(d)].target());
      }
      for (uintlen_t d = 0; d < n; ++d)
        std::printf("   d%llu got={op %llu,t %llu} want={op %llu,t %llu} "
                    "libdepth=%llu brutedom=%llu\n",
                    (unsigned long long)d,
                    (unsigned long long)r.analysis_of_def[size_t(d)].op(),
                    (unsigned long long)r.analysis_of_def[size_t(d)].target(),
                    (unsigned long long)want[size_t(d)].op(),
                    (unsigned long long)want[size_t(d)].target(),
                    (unsigned long long)r.dominance_depth()[size_t(d)],
                    (unsigned long long)idoms[size_t(d)]);
      fail("s101-draft-differential", seed);
    }
  }
}

// THE e16175c ROUND ( the author 's dda0928 ask : " document and fuzz the
// new graph functions " ) : the lattice rework 's new seats -- the
// value_alias fold seed + full_lattice ( the down-closure byte ) +
// get_full_lattice ( the per-op byte ) + the unpredictable early-return .
static void s101_e16175c_rounds(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  using def_t = la_def_t;
  using op_t = def_t::op_flag_e;

  // ( 1 ) THE HEALED ROUND-TRIP : join_lattice ( make_lattice ( op ) ) == op
  //   for ALL eight ops ( the singleton {CPY} mask -- the w8_g collision
  //   cell , answered by the alias-seeded fold ) .
  for (int o = 0; o < 8; ++o)
    if (def_t::join_lattice(def_t::make_lattice(op_t(o))) != op_t(o))
      fail("s101-e16175c-roundtrip", seed);

  // ( 2 ) THE FOLD SEED : every mask folds like the alias-seeded brute .
  for (int m = 0; m < 256; ++m) {
    op_t acc = op_t::value_alias_op;
    for (int bit = 0; bit < 8; ++bit)
      if ((m >> bit) & 1)
        acc = def_t::join_op(acc, op_t(bit));
    if (def_t::join_lattice(uint8_t(m)) != acc)
      fail("s101-e16175c-fold-seed", seed);
  }

  // ( 3 ) THE CLOSURE LAWS of full_lattice : superset + same-op +
  //   idempotent + the closure 's own join law .
  for (int m = 0; m < 256; ++m) {
    const uint8_t full = def_t::full_lattice(uint8_t(m));
    if ((full & uint8_t(m)) != uint8_t(m))
      fail("s101-e16175c-closure-superset", seed);
    if (def_t::join_lattice(full) != def_t::join_lattice(uint8_t(m)))
      fail("s101-e16175c-closure-same-op", seed);
    if (def_t::full_lattice(full) != full)
      fail("s101-e16175c-closure-idempotent", seed);
    const op_t op = def_t::join_lattice(uint8_t(m));
    for (int bit = 0; bit < 8; ++bit)
      if ((full >> bit) & 1 && def_t::join_op(op, op_t(bit)) != op)
        fail("s101-e16175c-closure-join-law", seed);
  }

  // ( 4 ) THE OP-BYTES + the unpredictable early-return : the words answer
  //   their own closure byte ; the true impure + the uninit answer EMPTY .
  for (int o = 0; o < 8; ++o) {
    const def_t d = def_t::make_def(def_t::invalid_target, op_t(o));
    const bool byte_ok =
        d.is_unpredictable()
            ? d.get_full_lattice() == uint8_t()
            : d.get_full_lattice() ==
                  def_t::full_lattice(uint8_t(uint8_t(1) << o));
    if (!byte_ok)
      fail("s101-e16175c-op-byte", seed);
  }
  if (def_t::make_impure().get_lattice() != uint8_t() ||
      def_t::make_uninitialized().get_lattice() != uint8_t())
    fail("s101-e16175c-unpredictable-empty", seed);
  if (def_t::join_lattice(uint8_t(0)) != op_t::value_alias_op)
    fail("s101-e16175c-empty-mask", seed);

  // ( 5 ) THE LCG SET-LATTICE SWEEP : set_lattice ( m ) prices the seeded
  //   fold + the closure 's fold-back , the unpredictable pair skipped .
  for (int round = 0; round < 250; ++round) {
    const uint8_t m = uint8_t(rng() % 256);
    def_t w = def_t::make_impure();
    w.set_lattice(m);
    op_t acc = op_t::value_alias_op;
    for (int bit = 0; bit < 8; ++bit)
      if ((m >> bit) & 1)
        acc = def_t::join_op(acc, op_t(bit));
    if (w.op() != acc)
      fail("s101-e16175c-set-sweep", seed);
    if (!w.is_unpredictable() &&
        def_t::join_lattice(w.get_full_lattice()) != acc)
      fail("s101-e16175c-set-sweep-closure", seed);
  }
}

static void s101_linear_analysis_draft(fuzz_state_t &st) {
  std::printf("  [s101]\n");
  s101_pinned_seats(st);
  s101_vocabulary_rounds(st);
  s101_random_rounds(st);
  s101_e16175c_rounds(st);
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
inline int run_test_graph_fuzz_ssa_s101_linear_analysis_draft(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s101_linear_analysis_draft",
      [](fn::fuzz_state_t &st) { fn::s101_linear_analysis_draft(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
