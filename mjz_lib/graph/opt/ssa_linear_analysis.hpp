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
// ssa_linear_analysis.hpp -- the def-use lattice folding constant prop ,
// copy prop and linear analysis into one fixpoint : every def carries one
// word ( target << 3 | op ) whose target names the single def the value is
// linear in ( the most rooted def , composed through the chains ) and whose
// op names the dependence class . the catalog lives in ALGO.md .
#ifndef MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_
#define MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_
#include "../csr.hpp"
#include "../dom_dominators.hpp"
#include "../dom_forest.hpp"
#include "../scc_analysis.hpp"
#include "../scc_components.hpp"
#include "../search_dominance_intervals.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v = version_t{}>
struct def_linear_analysis_result_t {
  struct def_t {

    uintlen_t packed_target_op_{};

    enum op_flag_e : uintlen_t {
      impure_or_constlike_op = 0b000,
      args_only_added_op = 0b001,
      args_mult_by_consts_op = 0b010,
      linear_transformation_op = 0b011,
      value_alias_op = 0b100,
      select_merge_op = 0b101,
      mul_by_nonconst_op = 0b110,
      polynomial_op = mul_by_nonconst_op,
      general_pure_function_op = 0b111,
    };

    static constexpr uintlen_t op_bits = 3;
    static constexpr uintlen_t op_mask = 0b111;

    static constexpr uintlen_t invalid_target = uintlen_t(-1) >> op_bits;

    MJZ_CX_FN static def_t make_def(uintlen_t target_, op_flag_e op_) noexcept {
      return {(target_ << op_bits) | uintlen_t(op_)};
    }
    MJZ_CX_FN void set_target(uintlen_t target_) noexcept {
      *this = make_def(target_, op());
    }

    MJZ_CX_FN void set_op(op_flag_e op_) noexcept {
      *this = make_def(target(), op_);
    }

    MJZ_CX_FN uintlen_t target() const noexcept {
      return packed_target_op_ >> op_bits;
    }

    MJZ_CX_FN op_flag_e op() const noexcept {
      return op_flag_e(packed_target_op_ & op_mask);
    }

    MJZ_CX_FN pair_t<uintlen_t, op_flag_e> get() const noexcept {
      return {target(), op()};
    }

    MJZ_CX_FN uintlen_t raw() const noexcept { return packed_target_op_; }

    MJZ_CX_FN bool operator==(const def_t &) const noexcept = default;

    MJZ_CX_FN static def_t
    make_args_only_added(uintlen_t index = invalid_target) noexcept {
      return make_def(index, args_only_added_op);
    }

    MJZ_CX_FN static def_t
    make_args_mult_by_consts(uintlen_t index = invalid_target) noexcept {
      return make_def(index, args_mult_by_consts_op);
    }

    MJZ_CX_FN static def_t
    make_linear_transformation(uintlen_t index = invalid_target) noexcept {
      return make_def(index, linear_transformation_op);
    }

    MJZ_CX_FN static def_t make_value_alias(uintlen_t index) noexcept {
      return make_def(index, value_alias_op);
    }

    MJZ_CX_FN static def_t make_uninitialized() noexcept {
      return make_value_alias(invalid_target);
    }

    MJZ_CX_FN static def_t
    make_const(uintlen_t non_zero_intern_index) noexcept {
      return make_def(non_zero_intern_index, impure_or_constlike_op);
    }

    MJZ_CX_FN static def_t make_impure() noexcept {
      return make_def(0, impure_or_constlike_op);
    }

    MJZ_CX_FN static def_t make_dependent_const() noexcept {
      return make_const(invalid_target);
    }

    MJZ_CX_FN static def_t
    make_polynomial(uintlen_t index = invalid_target) noexcept {
      return make_def(index, polynomial_op);
    }

    MJZ_CX_FN static def_t
    make_general_pure_function(uintlen_t index = invalid_target) noexcept {
      return make_def(index, general_pure_function_op);
    }

    MJZ_CX_FN static def_t
    make_select_merge(uintlen_t index = invalid_target) noexcept {
      return make_def(index, select_merge_op);
    }

    MJZ_CX_FN bool is_impure_or_constlike() const noexcept {
      return op() == impure_or_constlike_op;
    }

    MJZ_CX_FN bool is_unreducible() const noexcept {
      return is_impure() || is_constlike() || is_uninitialized();
    }

    MJZ_CX_FN bool is_unreducible_or_alias() const noexcept {
      return is_unreducible() || is_alias();
    }
    MJZ_CX_FN bool is_foldable() const noexcept { return !is_impure(); }
    MJZ_CX_FN bool has_foldable_target() const noexcept {
      return is_foldable() && has_target();
    }

    MJZ_CX_FN bool has_target() const noexcept {
      return target() != invalid_target;
    }
    MJZ_CX_FN bool target_is_zero() const noexcept { return target() == 0; }

    MJZ_CX_FN bool is_impure() const noexcept {
      return equivalent(!raw(), is_impure_or_constlike() && target_is_zero());
    }

    MJZ_CX_FN bool is_uninitialized() const noexcept {
      return op() == value_alias_op && !has_target();
    }
    MJZ_CX_FN bool is_unpredictable() const noexcept {
      return is_uninitialized() || is_impure();
    }

    MJZ_CX_FN bool is_const() const noexcept {
      return is_impure_or_constlike() && has_target() && !target_is_zero();
    }

    MJZ_CX_FN bool is_dependent_const() const noexcept {
      return is_impure_or_constlike() && !has_target();
    }

    MJZ_CX_FN bool is_constlike() const noexcept {
      return is_dependent_const() || is_const();
    }

    MJZ_CX_FN bool is_alias() const noexcept {
      return op() == value_alias_op && has_target();
    }

    MJZ_CX_FN bool is_triviallike() const noexcept {
      return is_alias() || is_constlike();
    }

    MJZ_CX_FN bool is_additive() const noexcept {
      return equivalent_class(is_triviallike(), args_only_added_op);
    }

    MJZ_CX_FN bool is_multiplicative() const noexcept {
      return equivalent_class(is_triviallike(), args_mult_by_consts_op);
    }

    MJZ_CX_FN bool is_phi() const noexcept {
      return equivalent_class(is_triviallike(), select_merge_op);
    }

    MJZ_CX_FN bool is_affine() const noexcept {
      return equivalent_class(is_additive() || is_multiplicative(),
                              linear_transformation_op);
    }

    MJZ_CX_FN bool is_polynomial() const noexcept {
      return equivalent_class(is_affine(), polynomial_op);
    }

    MJZ_CX_FN bool is_pure_function() const noexcept {
      return equivalent_class(is_polynomial() || is_phi(),
                              general_pure_function_op);
    }

    MJZ_CX_FN bool is_in_class(op_flag_e op_) const noexcept {
      if (is_unpredictable())
        return impure_or_constlike_op == op_;
      return join_op(op_, op()) == op_;
    }

  private:
    MJZ_CX_FN static bool equivalent(bool a, bool b) noexcept {
      asserts(a == b);
      return a;
    }

    MJZ_CX_FN bool equivalent_class(bool subclass,
                                    op_flag_e op_class) const noexcept {
      return equivalent(is_in_class(op_class), subclass || op_class == op());
    }

  public:
    MJZ_CX_FN static op_flag_e join_op(op_flag_e a, op_flag_e b) noexcept {
      if (a == b)
        return a;
      if (b < a)
        std::swap(b, a);
      if (value_alias_op == b)
        return a;
      if (value_alias_op == a)
        return b;
      if (impure_or_constlike_op == a)
        return b;
      if (select_merge_op == b || select_merge_op == a) {
        return general_pure_function_op;
      }
      auto chk = [a, b](op_flag_e a_, op_flag_e b_) noexcept {
        if (b_ < a_)
          std::swap(b_, a_);
        return a_ == a && b_ == b;
      };
      if (chk(args_only_added_op, args_mult_by_consts_op))
        return linear_transformation_op;

      return b;
    }
  };

  using op_flag_e = typename def_t::op_flag_e;
  /*
  - imidiate_dependancies_of_def:


  -------
  given a copy:
  it only has less than 2 dependancies, the dependancy is the source

  -------
  * given an SSA phi-def with (args,pred)... :
   the set of arg definitions.
   the set of conditions that made the pred-edge be executed ,  given an
   uncoditional jump , empty set , a conditional jump , the def of the condition
   , a switch the switch-ed opon value, an unknown condition like an exeption
   would take an impure .

  ------

  *given an SSA non-phi-def with args...  : the set of
  arg definitions.
  */
  traversal_result_t<version_v> imidiate_dependancies_of_def{};
  traversal_result_t<version_v> imidiate_dependants_of_def{};
  traversal_result_t<version_v> imidiate_dependants_of_def_that_are_in_scc{};
  scc_analysis_t<version_v> dependancy_scc_analysis{};
  // the 4-section arena : idoms | interval-begin | interval-end | depth
  std::vector<uintlen_t> dominance_data{};
  traversal_result_t<version_v> dominance_forest{};
  // the max of dominance_depth ( the depth callback 's own byproduct )
  uintlen_t dominance_max_depth{};
  std::vector<def_t> analysis_of_def{};
  uintlen_t total_update_count{};
  uintlen_t total_nonconst_count{};

  MJZ_CX_FN std::span<uintlen_t>
  dominance_span_impl(uintlen_t section) noexcept {
    uintlen_t sz = imidiate_dependants_of_def.node_count();
    return std::span<uintlen_t>(dominance_data).subspan(sz * section, sz);
  }
  // the const view ( the cc27429 friction cure ) : a read-only seat reads
  // the same arena without copying the kernel out -- the mutable faces
  // ( the update_* writers ) keep the non-const spans above
  MJZ_CX_FN std::span<const uintlen_t>
  dominance_span_impl(uintlen_t section) const noexcept {
    uintlen_t sz = imidiate_dependants_of_def.node_count();
    return std::span<const uintlen_t>(dominance_data).subspan(sz * section, sz);
  }
  MJZ_CX_FN std::span<uintlen_t> immediate_dominators() noexcept {
    return dominance_span_impl(0);
  }
  MJZ_CX_FN std::span<const uintlen_t> immediate_dominators() const noexcept {
    return dominance_span_impl(0);
  }
  MJZ_CX_FN std::span<uintlen_t> dominance_interval_begin() noexcept {
    return dominance_span_impl(1);
  }
  MJZ_CX_FN std::span<const uintlen_t>
  dominance_interval_begin() const noexcept {
    return dominance_span_impl(1);
  }
  MJZ_CX_FN std::span<uintlen_t> dominance_interval_end() noexcept {
    return dominance_span_impl(2);
  }
  MJZ_CX_FN std::span<const uintlen_t> dominance_interval_end() const noexcept {
    return dominance_span_impl(2);
  }
  MJZ_CX_FN std::span<uintlen_t> dominance_depth() noexcept {
    return dominance_span_impl(3);
  }
  MJZ_CX_FN std::span<const uintlen_t> dominance_depth() const noexcept {
    return dominance_span_impl(3);
  }
  MJZ_CX_FN bool dominates(uintlen_t dom, uintlen_t sub) const noexcept {
    if (imidiate_dependants_of_def.node_count() <= std::max(dom, sub))
      return false;
    return is_superset_forward_interval_of_fn<version_v>(
        dominance_interval_begin(), dominance_interval_end())(dom, sub);
  }

  // the dominance half ( the idoms + the forest + the intervals + the
  // depths + the max -- the seats every face reads )
  MJZ_CX_FN void update_dominance_analysis() noexcept {
    imidiate_dependants_of_def = imidiate_dependancies_of_def.make_inv();
    dominance_data = calculate_dominators_from_entries<version_v>(
        imidiate_dependants_of_def.node_index_range() |
            std::views::filter([this](uintlen_t def) noexcept {
              return analysis_of_def[def].is_impure();
            }),
        imidiate_dependants_of_def);
    dominance_data.resize(dominance_data.size() * 4);
    dominance_forest = make_dominator_forest_given_dominators<version_v>(
        immediate_dominators());
    dominance_max_depth = uintlen_t();
    calculate_dominance_intervals_given_dominators_and_forest<version_v>(
        dominance_interval_begin(), dominance_interval_end(), dominance_forest,
        immediate_dominators(), imidiate_dependants_of_def.node_index_range(),
        [this](uintlen_t node, uintlen_t depth_, uintlen_t) noexcept {
          dominance_depth()[node] = depth_;
          dominance_max_depth =
              dominance_max_depth < depth_ ? depth_ : dominance_max_depth;
        },
        dummy_lambda_t{});
  }

  // the scc half ( the canon rows + the in-scc dependants -- the
  // scc-ordered drivers read them ; the sweep face 's own level
  // discipline replaces the scc order , the 45a4479 seat )
  MJZ_CX_FN void update_dependancy_scc_analysis() noexcept {
    dependancy_scc_analysis =
        calculate_strongly_connected_components_canon_analysis<version_v>(
            imidiate_dependancies_of_def);
    imidiate_dependants_of_def_that_are_in_scc = make_basic_forest<version_v>(
        imidiate_dependants_of_def.edge_range() |
        std::views::transform([this](auto &&edge_view) noexcept {
          return std::forward<decltype(edge_view)>(edge_view) |
                 std::views::filter([this](edge_id_t<version_v> edge) noexcept {
                   return dependancy_scc_analysis
                              .scc_indices_of_node[edge.from] ==
                          dependancy_scc_analysis.scc_indices_of_node[edge.to];
                 }) |
                 std::views::transform([](edge_id_t<version_v> edge) noexcept {
                   return +edge.to;
                 });
        }));
  }

  MJZ_CX_FN void update_dominance_scc_analysis() noexcept {
    update_dominance_analysis();
    update_dependancy_scc_analysis();
  }

  MJZ_CX_FN def_t get_updated_target(uintlen_t def_index,
                                     const def_t old_def) noexcept {
    def_t new_def = old_def;
    if (old_def.is_impure() || old_def.is_uninitialized())
      return new_def;
    uintlen_t new_target = immediate_dominators()[def_index];
    if (new_target == def_index)
      return def_t::make_def(def_t::invalid_target, old_def.op());
    const bool non_visited = uintlen_t(-1) == new_target;
    if (old_def.is_alias() && !non_visited &&
        uintlen_t(std::ranges::size(
            imidiate_dependancies_of_def.get_row_of(def_index))) != 1)
      return def_t::make_uninitialized();
    const bool was_consteval = old_def.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return new_def;
      return def_t::make_dependent_const();
    }
    if (was_consteval) {
      return def_t::make_uninitialized();
    }
    if (old_def.target() != new_target) {
      new_def.set_target(new_target);
    }
    return new_def;
  }

  MJZ_CX_FN def_t find_root_cpy_def(uintlen_t def_index) noexcept {
    uintlen_t first = def_index;
    uintlen_t prev = uintlen_t(-1);
    auto chain = [&]() noexcept {
      if (analysis_of_def[def_index].is_alias() &&
          analysis_of_def[analysis_of_def[def_index].target()].is_alias()) {
        prev = std::exchange(def_index, analysis_of_def[def_index].target());
        return true;
      }
      return false;
    };
    while (chain())
      ;
    if (prev == uintlen_t(-1))
      return analysis_of_def[def_index];
    uintlen_t root = analysis_of_def[std::exchange(def_index, first)].target();
    prev = uintlen_t(-1);
    while (chain())
      analysis_of_def[prev].set_target(root);
    return analysis_of_def[def_index];
  }
  MJZ_CX_FN uintlen_t get_aliased_target(def_t def) noexcept {
    if (def.is_unreducible_or_alias() || !def.has_target() ||
        !analysis_of_def[def.target()].is_alias())
      return def.target();
    return analysis_of_def[def.target()].target();
  }

  MJZ_CX_FN uintlen_t get_def_alias(uintlen_t def_index) noexcept {
    def_t &def = analysis_of_def[def_index];
    if (!def.is_alias())
      return def_index;
    return def.target();
  }

  MJZ_CX_FN void update_all_copy_targets() noexcept {
    total_nonconst_count = 0;
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dominance_data.size() == sz * 4);
    for (uintlen_t def_index : imidiate_dependants_of_def.node_index_range()) {
      total_nonconst_count +=
          uintlen_t(!(analysis_of_def[def_index] = get_updated_target(
                          def_index, analysis_of_def[def_index]))
                         .is_constlike());
    }

    for (uintlen_t def_index : imidiate_dependants_of_def.node_index_range()) {
      find_root_cpy_def(def_index);
    }

    for (uintlen_t def_index : imidiate_dependants_of_def.node_index_range()) {
      def_t &def = analysis_of_def[def_index];
      def.set_target(get_aliased_target(def));
      asserts(def.target() == get_aliased_target(def));
    }
  }

  // the oracle ( the 7dd2a10 definition , verbatim ) -- the walk below :
  //    the previous massages were about definitions , so , i wanna ground the
  //    task ,   a def d has the target t that is the idom from the impure
  //    entries to the def  (in the direction of dataflow wich
  //    isimidiate_dependants_of_def), if idom=-1 (no visit) then def is
  //    constlike/uninit, if idom=self then the target is invalid , or
  //    conceptually the virtual root  , given a def with a valid target (other
  //    idoms) ,  the operation in it is the join of the subgraph that is
  //    strictly dominated by target and is  also an indirect/direct  dependancy
  //    of the def ,  treversing the args using a visit and pruning will give
  //    the subgraph  , also , by this definion , an impure def cannot become
  //    non-impure ( and by extention it should not be touched at all ) and an
  //    non-impure def cannot become impure ,   a constlike def cannot become
  //    dependant on impure , if it does it is uninitikized , and a copy has
  //    trivial joining semantics as it does litterally nothing , hoever ,  what
  //    if a copy  was a target ? hmm , then we would have to extend the target
  //    to the target of the copy ! , becuse a copy is just an alias , a copy
  //    with 0 arg is uninit , a copy with 1 arg has its target be the arg , and
  //    a copy with more than this is uninit , also , when comsidering copy
  //    target selection we need to go all the way to a non copy def , becuse
  //    the alias chain must end ,  if the target of a copy does not dominate it
  //    , it is also uninitilized( <- maybe not required ? its hard to make this
  //    a fixpoint , hoverwe , we at least can know that if a copy has only 1
  //    arg , then either it ends in a non copy (ok) or in a copy with an arg ,
  //    this continues , if the chain doesnt stop at a non copy , then we have a
  //    degenarate copy loop that is constlike-ed becuse it has no impure , so ,
  //    only need to make copy have 1 args) . make it so that this definition is
  //    the oracle
  //
  //    it seems the geger vs fixpoint thing is anooying , u have to know that
  //    the target itself is EXCLUDED from the join , the rson being that the
  //    target is the prameter of the function , lets say tar=sin(x);  y=tar*7;
  //    , y is mul in tar , tar is y's target , but that doesnt stop tar from
  //    bring a pure-general function

  MJZ_CX_FN def_t get_updated_operation_eagar(
      mutable_index_range_c<version_v> auto &&zero_init_zero_out_buffer,
      uintlen_t def_index, const def_t old_def) noexcept {
    def_t cur = old_def;
    if (cur.is_unreducible_or_alias())
      return cur;
    // the count is demanded only where the walk joins : a reached word
    // is a live word , so the pre-pass count holds ( the all-constlike
    // seat , the 543a209 debug lanes ) .
    asserts(!!total_nonconst_count);
    auto join_arg = [&](uintlen_t arg_index) noexcept {
      // i think this is uneeded arg_index = get_def_alias(arg_index);
      if (arg_index == def_index || arg_index == cur.target())
        return false;
      const def_t arg = analysis_of_def[arg_index];
      if (arg.is_unreducible())
        return false;
      const op_flag_e op_ = def_t::join_op(cur.op(), arg.op());
      if (op_ == cur.op())
        return false;
      cur.set_op(op_);
      return true;
    };
    auto worklist =
        basic_once_worklist_t<version_v, decltype(zero_init_zero_out_buffer) &>{
            zero_init_zero_out_buffer, uintlen_t(), uintlen_t()};
    worklist.push(def_index);
    uintlen_t diving_min{};
    auto def_depth = dominance_depth();
    if (cur.has_target())
      diving_min = def_depth[cur.target()];
    while (!worklist.is_empty()) {
      uintlen_t arg_index = worklist.pop_next();
      join_arg(arg_index);
      for (uintlen_t dep : imidiate_dependancies_of_def.get_row_of(arg_index)) {
        // 'dep == analysis_of_def[arg_index].target() ||' this  makes the
        // subgraph not be fully traversed ! the subgraph from (def.target,def)
        // ( all nodes that are strictly dominated by target can reach def
        // transitivly as a dependancy  )
        if (analysis_of_def[dep].is_unreducible() ||
            def_depth[dep] <= diving_min)
          continue;
        worklist.push(dep);
      }
    };
    worklist.clear();
    return cur;
  }

  MJZ_CX_FN bool update_operation(uintlen_t def_index,
                                  const def_t new_def) noexcept {
    def_t &def = analysis_of_def[def_index];
    if (new_def == def)
      return false;
    def = new_def;
    return true;
  }

  MJZ_CX_FN uintlen_t update_opeartion_egare() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    //
    dominance_data.resize(sz * 5);
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    std::span<uintlen_t> buffer = dominance_span_impl(4);
    uintlen_t count{};
    for (uintlen_t def : imidiate_dependancies_of_def.node_index_range()) {
      if (!update_operation(def, get_updated_operation_eagar(
                                     buffer, def, analysis_of_def[def])))
        continue;
      total_update_count++;
      count++;
    }
    return count;
  }

  // the inverse-frontier band DP ( the 932fa29 ask : " for the DP to
  // work , we say : join ( Def ) = is_unreducible ? empty-set : join (
  // dominance-frontier ( def ) ... ) U def.op , then def itself " + the
  // 3aebb4b rider : " make a new function using the new DP definition ,
  // ... reading calculate_iterated_dominance_frontiers_given_
  // dominance_frontiers_callbacked_scc_condensed might help ( the DF'ers
  // r cyclic somtimes so join ( DF-SCC ) = join ( SCC-members ) ) " ) --
  // the dominance frontier INTO the def : the idom-chain segments
  // climbing from each arg up to ( excluding ) the word-target ( the
  // floor , the collapsed copy-chain end ) -- the walk 's subgraph join
  // re-expressed as the join over the frontier members ' OWN final words
  // , the 932fa29 spelling made walkable . THE CUT : the climb stops at
  // the unreducible runners ( the eager walk 's descent-cut mirrored --
  // the band through an unreducible node is dead ; the live-idom
  // const-arg seat : without the cut the band leaks the arg 's
  // dominators ' ops ) . THE CYCLIC DF'ERS : the cyclic frontier families
  // live inside the deps SCCs -- the intra-scc bounded repetition closes
  // them all-around ( the join ( DF-SCC ) = join ( SCC-members ) , the
  // three-cycle pinned seat ) . THE FRONTIERS NEED NO STORAGE ( the
  // author 's own musing -- " maybe we dont need to even store the
  // frontiers ? " ) : the bands climb the idom chains on the fly , no
  // forest , no worklist buffer .
  MJZ_CX_FN def_t get_updated_operation_eagar_df(uintlen_t def_index,
                                                 const def_t old_def) noexcept {
    def_t cur = old_def;
    if (cur.is_unreducible_or_alias())
      return cur;
    // the count is demanded only where the walk joins : a reached word
    // is a live word , so the pre-pass count holds ( the all-constlike
    // seat , the 543a209 debug lanes ) .
    asserts(!!total_nonconst_count);
    auto join_frontier_word = [&](uintlen_t y) noexcept {
      if (y == def_index)
        return;
      const def_t word = analysis_of_def[y];
      const op_flag_e op_ = def_t::join_op(cur.op(), word.op());
      if (op_ == cur.op())
        return;
      cur.set_op(op_);
    };
    auto idoms = immediate_dominators();
    const uintlen_t stop = cur.has_target() ? cur.target() : uintlen_t(-1);
    for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(def_index)) {
      uintlen_t runner = arg;
      while (runner != stop && runner != uintlen_t(-1)) {
        if (analysis_of_def[runner].is_unreducible())
          break; // the cut : the band through an unreducible is dead
        join_frontier_word(runner);
        const uintlen_t next = idoms[runner];
        if (next == runner)
          break; // the entry self-idom guard
        runner = next;
      }
    }
    return cur;
  }

  // the df driver ( the scc-ordered sweep -- the providers-first canon
  // rows -- + the intra-scc bounded repetition , the cyclic frontier
  // families ) . NO scratch sections : the bands climb the idom chains
  // on the fly .
  MJZ_CX_FN uintlen_t update_opeartion_egare_df() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    uintlen_t count{};
    for (uintlen_t scc_i : dependancy_scc_analysis.sccs.node_index_range()) {
      const auto members = dependancy_scc_analysis.sccs.get_row_of(scc_i);
      for (uintlen_t pass = 0, passes = 2 * members.size() + 8; pass <= passes;
           ++pass) {
        bool changed = false;
        for (uintlen_t def : members) {
          if (!update_operation(def, get_updated_operation_eagar_df(
                                         def, analysis_of_def[def])))
            continue;
          total_update_count++;
          count++;
          changed = true;
        }
        if (!changed)
          break;
      }
    }
    return count;
  }

  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
       const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare();
    return ret;
  }

  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
             const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare();
    return ret;
  }

  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager_df(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_df();
    return ret;
  }

  // the sweep face ( the b6b9715 rider 's own idea -- the recovered-log
  // derivation riding SESSION_SUMMARY.md , the 27af5b9 ask ) : the
  // level-descending arrival sweep with the 8-bit presence masks .
  // " time " L runs from the max depth down to 0 , the live region at
  // time L is { v : depth ( v ) > L } ( the walk 's diving floor -- the
  // region only grows as L drops ) , the depth- ( L+1 ) class ARRIVES
  // at time L ( the mask seeded with the own op-bit | the or of the
  // already-arrived args ' masks , the intra-class revival rides the
  // drain ) , every bit-gain RELAXES into the arrived users over the
  // dependants CSR ( the masks only grow -- each ( node , bit ) pair
  // flips once ) , and the QUERIES of the defs whose word-floor sits
  // at L ( the target 's depth -- the idom seat , 0 for the targetless
  // words ) read presence = the own op-bit | the or of the args '
  // current masks ( every live arg sits strictly deeper than the floor
  // so the arrival discipline IS the walk 's depth filter , and the
  // target + the barriers + the not-yet-arrived all read as the empty
  // mask ) . the barriers never arrive ( the mask stays 0 , the paths
  // block exactly like the walk 's unreducible cut ) , the copies
  // arrive + flow ( the identity bit joins nothing ) but never query .
  // the bit-event bound : each label enters each mask once ( 8N events
  // ) , every relaxation rides the dependants row ( <= 8E edge
  // touches ) , the arrival inits scan the args rows ( E ) -- the
  // whole face is O ( 8 * ( N + E ) ) , LINEAR , the constant = the
  // lattice size , vs the eager 's Theta ( N^2 ) closure re-walks .
  // THE SEATS ( the prune round 's restyle ) : the level rows r the
  // library 's own inverse CSR ( the setup-ends pair over the node rows
  // -- the buckets-to-elems direction , no hand chains ) : the
  // arrivals ride depth-1 , the queries ride the word-floor ; the drain
  // rides the library 's own dedup ring ( basic_dedup_worklist_t -- the
  // 65fdbdd ask : the flag clears at the pop so the gainers re-enter ,
  // the in-queue keep their one entry ( the pop reads the grown mask )
  // , the queue memory drops the 8x slab ) .
  // the presence fold 's 256-seat join table ( the semilattice laws --
  // commutative + associative , the s101 vocab pins -- make the fold
  // order-free , ONE load answers the 8 join_op calls , the 45a4479
  // seat )
  struct join_presence_table_t {
    uintlen_t cells[256]{};
    constexpr join_presence_table_t() noexcept {
      for (uintlen_t p = 0; p < 256; ++p) {
        op_flag_e acc = op_flag_e::impure_or_constlike_op;
        for (uintlen_t bit = 0; bit < 8; ++bit)
          if ((p >> bit) & 1u)
            acc = def_t::join_op(acc, op_flag_e(bit));
        cells[size_t(p)] = uintlen_t(acc);
      }
    }
  };
  static constexpr join_presence_table_t join_of_presence{};

  MJZ_CX_FN uintlen_t update_opeartion_egare_sweep() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    //
    // the packed masks : 8 nodes ' 8-bit masks per uintlen_t ( the
    // fc47d35 ask -- the hottest array 8x denser , one cache line
    // covers 8x the nodes ) . the forest seats ( the 89c9765 ask ) :
    // ONE arena hosts the masks + the ring + BOTH forests ' storage --
    // the resize is the single allocation , the 4 vector allocs of the
    // 2 inverse builders drop away , the + 1 scratch seat each hosts
    // the pair 's self-heal ( the shifted view hands the counting the
    // slots 1 .. max , the ends ' post-increments turn the slots into
    // the next-row starts , the pop_back 's arena twin -- the 3dfa1cc
    // pair ask )
    const uintlen_t packed = sz / 8 + 1;
    const uintlen_t forest_rows = dominance_max_depth + 1;
    dominance_data.resize(sz * 5 + packed + 2 * forest_rows + 2 * sz);
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    const std::span<uintlen_t> arena = std::span<uintlen_t>(dominance_data);
    std::span<uintlen_t> masks = arena.subspan(sz * 4, packed);
    std::span<uintlen_t> drain_storage = arena.subspan(sz * 4 + packed, sz);
    basic_dedup_worklist_t<version_v, std::span<uintlen_t> &> drain{
        drain_storage, uintlen_t(), uintlen_t()};
    const auto mask_of = [&masks](uintlen_t v) noexcept {
      return (masks[size_t(v >> 3)] >> ((v & uintlen_t(7)) * 8)) & 255u;
    };
    auto or_mask = [&masks](uintlen_t v, const uintlen_t m) noexcept {
      masks[size_t(v >> 3)] |= m << ((v & uintlen_t(7)) * 8);
    };
    const auto depth = dominance_depth();
    // the arrival rows : the barriers neither arrive nor query , the
    // unreachable never enter any region -- the element IS the level
    const auto arrival_row = [this, &depth](uintlen_t def) noexcept {
      const def_t &word = analysis_of_def[def];
      if (word.is_unreducible() || !depth[def])
        return std::views::iota(uintlen_t(), uintlen_t());
      return std::views::iota(depth[def] - 1, depth[def]);
    };
    // the query rows : the copies arrive + flow , their own words stay
    // -- the element IS the word-floor
    const auto query_row = [this, &depth](uintlen_t def) noexcept {
      const def_t &word = analysis_of_def[def];
      if (word.is_unreducible() || word.is_alias() || !depth[def])
        return std::views::iota(uintlen_t(), uintlen_t());
      const uintlen_t floor_ =
          word.has_target() ? depth[word.target()] : uintlen_t();
      return std::views::iota(floor_, floor_ + 1);
    };
    // the level forests ( the setup-ends pair , the 3dfa1cc ask ) : the
    // setup counts + prefixes the node rows , the ends scatter the
    // elems -- the view rides the starts + the EXACT fill , NO sentinel
    // ( the 99710bb + d86caea ruling : the lib 's CSR never had one ,
    // the last row ends at the fill -- get_node_basic_index_range 's
    // own invariant )
    const auto inv_csr_pair_on_arena = [this](std::span<uintlen_t> nodes,
                                              std::span<uintlen_t> edges,
                                              auto &&rows) noexcept {
      const std::span<uintlen_t> nds = nodes.subspan(1, dominance_max_depth);
      const uintlen_t filled =
          make_edge_count_setup_inv_csr_nodes_index<false, version_v>(
              nds, rows, dummy_lambda_t{});
      make_edge_count_setup_inv_csr_nodes_index_ends<false, version_v>(
          edges, nds, rows, dummy_lambda_t{}, dummy_lambda_t{},
          dummy_lambda_t{});
      return basic_forest_t<version_v, std::span<uintlen_t>>{
          .edges = edges.subspan(0, filled),
          .nodes_index = nodes.subspan(0, dominance_max_depth)};
    };
    const auto arrivals_by_level =
        inv_csr_pair_on_arena(arena.subspan(sz * 5 + packed, forest_rows),
                              arena.subspan(sz * 5 + packed + forest_rows, sz),
                              imidiate_dependancies_of_def.node_index_range() |
                                  std::views::transform(arrival_row));
    const auto queries_by_floor = inv_csr_pair_on_arena(
        arena.subspan(sz * 5 + packed + sz + forest_rows, forest_rows),
        arena.subspan(sz * 5 + packed + sz + 2 * forest_rows, sz),
        imidiate_dependancies_of_def.node_index_range() |
            std::views::transform(query_row));
    // the sweep itself : L descends ( the max rides the depth callback
    // 's own byproduct -- the 8358c5c + 61f7ac0 asks , no extra pass )
    // , the class- ( L+1 ) arrivals seed the masks , the drain settles
    // the bit-gain relaxations , the floor-L queries fold the presences
    uintlen_t count{};
    for (uintlen_t lvl = dominance_max_depth; lvl-- > 0;) {
      for (uintlen_t def : arrivals_by_level.get_row_of(lvl)) {
        // the presence encoding : bit k of the mask ⟺ the op value k
        // occurs in the node 's region-closure ( the 1 << op seeding ,
        // never the raw op value -- the bit k IS the label k )
        uintlen_t mask_ = uintlen_t(1) << uintlen_t(analysis_of_def[def].op());
        for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(def))
          mask_ |= mask_of(arg); // the not-yet-arrived read the empty mask
        or_mask(def, mask_);     // the byte was 0 -- the OR IS the store
        drain.push(def);
      }
      while (!drain.is_empty()) {
        const uintlen_t v = drain.pop_next();
        const uintlen_t mask_ = mask_of(v);
        for (uintlen_t user : imidiate_dependants_of_def.get_row_of(v)) {
          const uintlen_t cur = mask_of(user);
          if (!cur)
            continue; // the shallower + the barriers -- the empty mask IS
                      // the arrival discipline + the unreducible cut
          if ((cur | mask_) == cur)
            continue;
          or_mask(user, mask_);
          // the dedup ring : the in-queue user keeps its entry ( the pop
          // reads the grown mask ) , the popped one re-enters
          drain.push(user);
        }
      }
      for (uintlen_t def : queries_by_floor.get_row_of(lvl)) {
        const def_t &word = analysis_of_def[def];
        // the query presence : the own seed label + the args ' current
        // label sets ( the same 1 << op encoding )
        uintlen_t presence = uintlen_t(1) << uintlen_t(word.op());
        for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(def))
          presence |= mask_of(arg);
        def_t new_def = word;
        new_def.set_op(op_flag_e(join_of_presence.cells[presence & 255u]));
        if (!update_operation(def, new_def))
          continue;
        total_update_count++;
        count++;
      }
    }
    return count;
  }

  // the sweep twin ( the same pipeline shape , the LIGHT setup -- the
  // criterion contract rides it like every eager sibling : the
  // identical words ) : the level discipline replaces the scc order ,
  // the scc half rides only the scc-ordered faces ( the 45a4479 ask )
  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager_sweep(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                   const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_sweep();
    return ret;
  }
};

} // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_