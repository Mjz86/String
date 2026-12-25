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

  MJZ_CX_FN void update_dominance_scc_analysis() noexcept {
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
    calculate_dominance_intervals_and_depth_given_dominators_and_forest<
        version_v>(dominance_interval_begin(), dominance_interval_end(),
                   dominance_depth(), dominance_forest, immediate_dominators(),
                   imidiate_dependants_of_def.node_index_range());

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
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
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

  MJZ_CX_FN void update_opeartion_fixpoint() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return;
    //
    dominance_data.resize(sz * 7);
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    std::span<uintlen_t> update_count_of_def_and_flag = dominance_span_impl(4);
    std::span<uintlen_t> heap_storage = dominance_span_impl(5);
    std::span<uintlen_t> egar_buffer = dominance_span_impl(6);
    //
    uintlen_t heap_count{};
    const auto depth = dominance_depth();
    auto update_def = [&](uintlen_t def) noexcept {
      if (!update_operation(def, get_updated_operation_eagar(
                                     egar_buffer, def, analysis_of_def[def])))
        return false;
      uintlen_t &cnt = update_count_of_def_and_flag[def];
      total_update_count += uintlen_t(!cnt);
      cnt += 2;
      return true;
    };
    auto update_dominators_first_comp = [&](uintlen_t lhs,
                                            uintlen_t rhs) noexcept {
      uintlen_t lhs_update_count_thats_frozen_in_q =
          update_count_of_def_and_flag[lhs] >> 1;
      uintlen_t rhs_update_count_thats_frozen_in_q =
          update_count_of_def_and_flag[rhs] >> 1;
      return pair_t(lhs_update_count_thats_frozen_in_q, depth[lhs]) >
             pair_t(rhs_update_count_thats_frozen_in_q, depth[rhs]);
    };
    auto heap = [&]() noexcept { return heap_storage.subspan(0, heap_count); };
    auto push = [&](uintlen_t def) noexcept {
      auto &flag_ref = update_count_of_def_and_flag[def];
      if (flag_ref & 1)
        return;
      flag_ref |= 1;
      heap_storage[heap_count++] = def;
      std::ranges::push_heap(heap(), update_dominators_first_comp);
    };
    auto pop = [&]() noexcept {
      std::ranges::pop_heap(heap(), update_dominators_first_comp);
      const uintlen_t def = heap_storage[--heap_count];
      update_count_of_def_and_flag[def] &= uintlen_t(-1) << 1;
      return def;
    };
    for (uintlen_t scc_i : dependancy_scc_analysis.sccs.node_index_range()) {
      for (uintlen_t def : dependancy_scc_analysis.sccs.get_row_of(scc_i))
        push(def);
      while (heap_count) {
        uintlen_t def = pop();
        if (!update_def(def))
          continue;
        push(def);
        for (uintlen_t dep :
             imidiate_dependants_of_def_that_are_in_scc.get_row_of(def))
          push(dep);
      };
    }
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

  // the memoized walk ( the 111c931 ruling : " consider a def d1 that is
  // reachable by the set R1 , if we have a def d2 that depends on d1 , and
  // has THE SAME TARGET , then we are in good shape to join the R1 ! and
  // skip it " ) -- the popped node with the SAME target rides the SAME
  // floor as the asking def , so its ( already-computed ) word subsumes
  // exactly what the descent through it would join -- the cut skips the
  // re-descent , the shared closures join once per target family .
  MJZ_CX_FN def_t get_updated_operation_eagar_memo(
      mutable_index_range_c<version_v> auto &&zero_init_zero_out_buffer,
      mutable_index_range_c<version_v> auto &&processed_marks,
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
      if (analysis_of_def[arg_index].has_target() && cur.has_target() &&
          analysis_of_def[arg_index].target() == cur.target() &&
          processed_marks[arg_index])
        continue;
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

  MJZ_CX_FN uintlen_t update_opeartion_egare_memo() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    //
    dominance_data.resize(sz * 6);
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    std::span<uintlen_t> buffer = dominance_span_impl(4);
    std::span<uintlen_t> processed_marks = dominance_span_impl(5);
    uintlen_t count{};
    for (uintlen_t def : imidiate_dependancies_of_def.node_index_range()) {
      const bool changed = update_operation(
          def, get_updated_operation_eagar_memo(buffer, processed_marks, def,
                                                analysis_of_def[def]));
      processed_marks[def] = 1;
      if (!changed)
        continue;
      total_update_count++;
      count++;
    }
    return count;
  }

  // the loop-nested memo driver ( the 8158026 ask : " make the
  // LOOP-like dominace-driven reachability driven variable analisys
  // with goal of matching eager's quadratic walks but in lower time
  // complexity O(nlogn) " -- the 2e4ef5b prescription : the
  // target->users inverse IS the dominator tree , the memo marks
  // scheduled by the TREE order ) -- the memo walk ( the same-target
  // cut , the 111c931 ruling verbatim ) driven by the
  // dominator-forest POST-ORDER : the pre-order DFS reversed = the
  // children before the parents , the innermost families ( the
  // inner loops ) resolved first , the outer walks then meet their
  // inner families ' final words . the cuts make the target-shared
  // chains + families walk ONCE ( the probe : the 64-chain 1953 eager
  // hops vs 62 -- the quadratic prefix walks made linear ) .
  MJZ_CX_FN uintlen_t update_opeartion_egare_loop() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    //
    dominance_data.resize(sz * 9);
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    std::span<uintlen_t> buffer = dominance_span_impl(4);
    std::span<uintlen_t> processed_marks = dominance_span_impl(5);
    std::span<uintlen_t> visited_marks = dominance_span_impl(6);
    std::span<uintlen_t> dfs_stack = dominance_span_impl(7);
    std::span<uintlen_t> pre_order_seq = dominance_span_impl(8);
    uintlen_t pre_order_cnt{};
    uintlen_t stack_cnt{};
    for (uintlen_t root : imidiate_dependancies_of_def.node_index_range()) {
      if (visited_marks[root])
        continue;
      visited_marks[root] = 1;
      dfs_stack[stack_cnt++] = root;
      while (stack_cnt) {
        const uintlen_t node = dfs_stack[--stack_cnt];
        pre_order_seq[pre_order_cnt++] = node;
        for (uintlen_t child : dominance_forest.get_row_of(node)) {
          if (visited_marks[child])
            continue;
          visited_marks[child] = 1;
          dfs_stack[stack_cnt++] = child;
        }
      }
    }
    uintlen_t count{};
    for (uintlen_t i = pre_order_cnt; i-- > 0;) {
      const uintlen_t def = pre_order_seq[i];
      const bool changed = update_operation(
          def, get_updated_operation_eagar_memo(buffer, processed_marks, def,
                                                analysis_of_def[def]));
      processed_marks[def] = 1;
      if (!changed)
        continue;
      total_update_count++;
      count++;
    }
    return count;
  }

  // the I0-jump walk ( the 0ff765c ask : " lets say that I0 is the
  // immidiate dominator of def d0 , in the treversal with IN as our
  // floor , if we reach d0 for our join operation , here are 2 cases ,
  // I0==IN : join d0 and dont search its deps . IN dominates I0 , we
  // join d0 , then enqueue I0 instead of d0's deps . , doing this ,
  // means that we can make this using dp , becuse resolving I0 becomes
  // a subtask " ) -- the scc-ordered driver below computes the words
  // providers-first , so the popped node 's current word already joins
  // its whole closure below ITS OWN floor : the I0==IN cut is the
  // same-floor subsumption ( the 111c931 ruling 's geometry , the idom
  // spelling -- a 1-arg copy 's idom IS its arg , the rule descends
  // through the copies exactly like the plain walk ) , the
  // IN-dominates-I0 enqueue is the 9d1c479 band made walkable ( the
  // closure between the floors rides the idom chain , each chain node
  // 's word joining its own cone below its own idom , the chain
  // strictly inside IN 's subtree so the floor holds and the walk
  // stops at IN ) , the off-branch reached nodes keep the plain
  // descent . the virtual-root floor ( the ask 's own second half :
  // " if we have target=invalid , then the treversal just becomes
  // joining all the transitive dependancies , and by using the SCC
  // ordering we can do that much easier in order for the nodes " ) is
  // the unreducible-anchor degenerate -- the live words always carry
  // real targets , the scc order is the linear sweep there .
  MJZ_CX_FN def_t get_updated_operation_eagar_dp(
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
    auto idoms = immediate_dominators();
    if (cur.has_target())
      diving_min = def_depth[cur.target()];
    while (!worklist.is_empty()) {
      uintlen_t arg_index = worklist.pop_next();
      join_arg(arg_index);
      if (arg_index == def_index) {
        for (uintlen_t dep :
             imidiate_dependancies_of_def.get_row_of(def_index)) {
          if (analysis_of_def[dep].is_unreducible() ||
              def_depth[dep] <= diving_min)
            continue;
          worklist.push(dep);
        }
        continue;
      }
      const uintlen_t i0 = idoms[arg_index];
      if (i0 != arg_index && i0 != uintlen_t(-1) && cur.has_target() &&
          i0 == cur.target())
        continue;
      if (i0 != arg_index && i0 != uintlen_t(-1) && cur.has_target() &&
          dominates(cur.target(), i0) &&
          !analysis_of_def[i0].is_unreducible()) {
        worklist.push(i0);
        continue;
      }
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

  // the dp driver ( the 0ff765c ask : " by using the SCC ordering we
  // can do that much easier in order for the nodes " ) -- the words
  // computed providers-first ( the scc sweep the fixpoint driver 's
  // own order ) so the walks read the final words : the cut subsumes ,
  // the chain nodes ' words cover the bands . the intra-scc members
  // mutually depend -- the bounded inner repetition is the small
  // fixpoint ( the levels face 's own valve shape ) .
  MJZ_CX_FN uintlen_t update_opeartion_egare_dp() noexcept {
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
    for (uintlen_t scc_i : dependancy_scc_analysis.sccs.node_index_range()) {
      const auto members = dependancy_scc_analysis.sccs.get_row_of(scc_i);
      for (uintlen_t pass = 0, passes = 2 * members.size() + 8; pass <= passes;
           ++pass) {
        bool changed = false;
        for (uintlen_t def : members) {
          if (!update_operation(def, get_updated_operation_eagar_dp(
                                         buffer, def, analysis_of_def[def])))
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
  // rows , the same sweep the fixpoint + the dp faces ride -- + the
  // intra-scc bounded repetition , the cyclic frontier families ) . NO
  // scratch sections : the bands climb the idom chains on the fly .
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

  // the HLD band lift ( the ssa_comp round 's complexity face promoted ,
  // the author 's " implement all the preposed optimal algos as member
  // functions like eger one " ask ) -- the df face 's own band equation (
  // the 932fa29 ruling ) computed with the idom-tree MACHINERY instead of
  // the one-step climbs : BINARY LIFTING ( the K-level ancestor table over
  // the idom forest , anc ( v , h ) in O ( log n ) ) + the HEAVY-LIGHT
  // DECOMPOSITION ( the idom tree cut into chains , each chain contiguous
  // in one flat order ) + ONE ITERATIVE SEGMENT TREE of join_op cells over
  // the flat order ( the join identity = the alias op , join ( alias , x )
  // = x for every live x -- the band nodes r all reducible-or-alias so the
  // fold is exact ) -- a band the df face climbs one idom hop at a time (
  // Theta ( chain ) per band ) becomes O ( log^2 n ) segment cells : the
  // eager re-walk 's Theta ( subgraph ) per def ( the staircase family 's
  // Theta ( n^2 ) , judge-checked ) drops to O ( ( n + m ) polylog ) per
  // sweep pass . the stops r the df face 's own : the unreducible cut
  // ceiling ( the hop count to the first unreducible runner / the tree
  // top ) , the word-target clamped when it sits on the arg 's chain (
  // the lifting location ) , the target-arg empty band ( the parameter
  // rule ) , the def 's own word never joins ( the join_frontier guard ,
  // the split around the def 's chain position ) . the driver is the df /
  // dp faces ' own : the scc-ordered Gauss-Seidel + the intra-scc bounded
  // repetition ( the cyclic DF'ers , join ( DF-SCC ) = join (
  // SCC-members ) ) , the live point-updates into the tree .
  MJZ_CX_FN uintlen_t update_opeartion_egare_hld() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    if (!sz)
      return 0;
    // the idom forest ( the self-parent roots at the entries + the
    // unvisited anchors -- a forest , the depth arithmetic stays local )
    std::vector<uintlen_t> parent((size_t(sz)));
    {
      const std::span<uintlen_t> idoms = immediate_dominators();
      for (uintlen_t v = 0; v < sz; ++v)
        parent[size_t(v)] =
            (idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v)
                ? idoms[size_t(v)]
                : v;
    }
    // the kids rows + the bfs order ( the roots first , the depths below
    // them -- MY OWN depths , the roots at 0 , the ancestor arithmetic
    // alone reads them so the kernel 's virtual-root offset never leaks )
    std::vector<std::vector<uintlen_t>> kids((size_t(sz)));
    std::vector<uintlen_t> dep((size_t(sz)), 0);
    std::vector<uintlen_t> bfs{};
    {
      for (uintlen_t v = 0; v < sz; ++v)
        if (parent[size_t(v)] != v)
          kids[size_t(parent[size_t(v)])].push_back(v);
      std::vector<uintlen_t> queue{};
      for (uintlen_t v = 0; v < sz; ++v)
        if (parent[size_t(v)] == v)
          queue.push_back(v);
      for (std::size_t qi = 0; qi < queue.size(); ++qi) {
        const uintlen_t v = queue[qi];
        for (const uintlen_t w : kids[size_t(v)]) {
          dep[size_t(w)] = dep[size_t(v)] + 1;
          queue.push_back(w);
        }
        bfs.push_back(v);
      }
    }
    // the climb-stop hop counts : the unreducible cut ceiling + the tree
    // top ( the df face 's own stops , precomputed -- the live roots '
    // bands join the root itself )
    std::vector<uintlen_t> stopat((size_t(sz)), 0);
    for (const uintlen_t v : bfs) {
      const bool unr = analysis_of_def[size_t(v)].is_unreducible();
      const uintlen_t stop_next = stopat[size_t(parent[size_t(v)])] + 1;
      stopat[size_t(v)] =
          unr ? uintlen_t{}
              : (parent[size_t(v)] == v ? uintlen_t(1) : stop_next);
    }
    // the subtree sizes + the heavy children ( the reverse bfs )
    std::vector<uintlen_t> heavy((size_t(sz)), uintlen_t(-1));
    {
      std::vector<uintlen_t> sub((size_t(sz)), 1);
      for (std::size_t i = bfs.size(); i-- > 0;) {
        const uintlen_t v = bfs[i];
        uintlen_t best = uintlen_t(-1);
        for (const uintlen_t w : kids[size_t(v)])
          if (best == uintlen_t(-1) || sub[size_t(best)] < sub[size_t(w)])
            best = w;
        heavy[size_t(v)] = best;
        if (best != uintlen_t(-1))
          sub[size_t(v)] += sub[size_t(best)];
      }
    }
    // the HLD chains : the flat positions , each chain contiguous ( the
    // heads at the roots + at the light children )
    std::vector<uintlen_t> pos((size_t(sz)), 0);
    std::vector<uintlen_t> head((size_t(sz)), 0);
    std::vector<uintlen_t> chainpos((size_t(sz)), 0);
    {
      std::vector<uint8_t> done((size_t(sz)), 0);
      std::vector<uintlen_t> stack{};
      uintlen_t flat = 0;
      for (uintlen_t v = 0; v < sz; ++v) {
        if (parent[size_t(v)] != v || done[size_t(v)])
          continue;
        stack.push_back(v);
        while (!stack.empty()) {
          const uintlen_t h = stack.back();
          stack.pop_back();
          if (done[size_t(h)])
            continue;
          std::vector<uintlen_t> lights{};
          uintlen_t cp = 0;
          for (uintlen_t u = h;; u = heavy[size_t(u)]) {
            pos[size_t(u)] = flat++;
            head[size_t(u)] = h;
            chainpos[size_t(u)] = cp++;
            done[size_t(u)] = 1;
            for (const uintlen_t w : kids[size_t(u)])
              if (w != heavy[size_t(u)])
                lights.push_back(w);
            if (heavy[size_t(u)] == uintlen_t(-1))
              break;
          }
          for (std::size_t i = lights.size(); i-- > 0;)
            stack.push_back(lights[i]);
        }
      }
    }
    // the binary-lifting ancestor table ( the chain hops answered in
    // O ( log n ) -- the target-on-chain location + the def 's split )
    uintlen_t K = 0;
    while ((uintlen_t(1) << K) < sz + 1)
      ++K;
    std::vector<uintlen_t> upk((size_t((K + 1) * sz)), 0);
    {
      for (uintlen_t v = 0; v < sz; ++v)
        upk[size_t(v)] = parent[size_t(v)];
      for (uintlen_t k = 1; k <= K; ++k)
        for (uintlen_t v = 0; v < sz; ++v)
          upk[size_t(k * sz + v)] =
              upk[size_t((k - 1) * sz + upk[size_t((k - 1) * sz + v)])];
    }
    const auto anc = [&](uintlen_t v, uintlen_t h) noexcept {
      for (uintlen_t k = 0; h; ++k, h >>= 1)
        if (h & 1u)
          v = upk[size_t(k * sz + v)];
      return v;
    };
    // the one iterative segment tree of join_op cells over the flat
    // order ( the leaves = the live words ' ops , the internal cells =
    // the joined pairs -- the range join [ l , r ) answers a band )
    std::vector<uintlen_t> tree((size_t(2 * sz)),
                                uintlen_t(def_t::value_alias_op));
    {
      std::vector<uintlen_t> pos2node((size_t(sz)), 0);
      for (uintlen_t v = 0; v < sz; ++v)
        pos2node[size_t(pos[size_t(v)])] = v;
      for (uintlen_t i = 0; i < sz; ++i)
        tree[size_t(sz + i)] =
            uintlen_t(analysis_of_def[size_t(pos2node[size_t(i)])].op());
      for (uintlen_t i = sz; i-- > 1;)
        tree[size_t(i)] =
            uintlen_t(def_t::join_op(op_flag_e(tree[size_t(2 * i)]),
                                     op_flag_e(tree[size_t(2 * i + 1)])));
    }
    const auto join2 = [&](uintlen_t a, uintlen_t b) noexcept {
      return uintlen_t(def_t::join_op(op_flag_e(a), op_flag_e(b)));
    };
    const auto range_query = [&](uintlen_t l, uintlen_t r) noexcept {
      uintlen_t res = uintlen_t(def_t::value_alias_op);
      for (uintlen_t lo = l + sz, hi = r + sz; lo < hi; lo >>= 1, hi >>= 1) {
        if (lo & 1u)
          res = join2(res, tree[size_t(lo++)]);
        if (hi & 1u)
          res = join2(res, tree[size_t(--hi)]);
      }
      return res;
    };
    // the chain-segment fold : the first `cnt` nodes above x ( x
    // included ) , the light hops between the chains
    const auto fold_up = [&](uintlen_t x, uintlen_t cnt) noexcept {
      uintlen_t res = uintlen_t(def_t::value_alias_op);
      while (cnt) {
        const uintlen_t inchain = chainpos[size_t(x)];
        const uintlen_t take = inchain + 1 < cnt ? inchain + 1 : cnt;
        res = join2(res,
                    range_query(pos[size_t(x)] + 1 - take, pos[size_t(x)] + 1));
        cnt -= take;
        if (!cnt)
          break;
        const uintlen_t hop = parent[size_t(head[size_t(x)])];
        if (hop == head[size_t(x)])
          break; // the chain head was a tree root -- the band caps here
        x = hop;
      }
      return res;
    };
    // the band join for one arg : the df face 's segment , answered with
    // the tree ( the def 's own word never joins -- the split around the
    // def 's chain position , the join_frontier guard )
    const auto band = [&](uintlen_t a, uintlen_t def,
                          const def_t &word) noexcept {
      uintlen_t h = stopat[size_t(a)];
      if (word.has_target()) {
        const uintlen_t tgt = word.target();
        if (tgt == a)
          return uintlen_t(
              def_t::value_alias_op); // the target-arg : empty band
        if (tgt < sz && dep[size_t(tgt)] < dep[size_t(a)]) {
          const uintlen_t delta = dep[size_t(a)] - dep[size_t(tgt)];
          if (anc(a, delta) == tgt)
            h = h < delta ? h : delta;
        }
      }
      if (!h)
        return uintlen_t(def_t::value_alias_op);
      uintlen_t dd = uintlen_t(-1);
      if (def < sz && dep[size_t(def)] <= dep[size_t(a)]) {
        const uintlen_t cand = dep[size_t(a)] - dep[size_t(def)];
        if (anc(a, cand) == def)
          dd = cand;
      }
      if (dd == uintlen_t(-1) || dd >= h)
        return fold_up(a, h);
      uintlen_t res = uintlen_t(def_t::value_alias_op);
      if (dd)
        res = join2(res, fold_up(a, dd));
      if (dd + 1 < h)
        res = join2(res, fold_up(anc(a, dd + 1), h - dd - 1));
      return res;
    };
    const auto point_update = [&](uintlen_t v, uintlen_t newop) noexcept {
      uintlen_t i = sz + pos[size_t(v)];
      tree[size_t(i)] = newop;
      for (i >>= 1; i; i >>= 1)
        tree[size_t(i)] = join2(tree[size_t(2 * i)], tree[size_t(2 * i + 1)]);
    };
    // the driver : the df / dp faces ' own scc-ordered sweep + the
    // intra-scc bounded repetition ( the cyclic DF'ers closed
    // all-around , the live point-updates into the tree )
    uintlen_t count{};
    for (uintlen_t scc_i : dependancy_scc_analysis.sccs.node_index_range()) {
      const auto members = dependancy_scc_analysis.sccs.get_row_of(scc_i);
      for (uintlen_t pass = 0, passes = 2 * members.size() + 8; pass <= passes;
           ++pass) {
        bool changed = false;
        for (uintlen_t def : members) {
          if (analysis_of_def[def].is_unreducible_or_alias())
            continue;
          const def_t word = analysis_of_def[def];
          op_flag_e acc = word.op();
          for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(def)) {
            if (arg == def)
              continue;
            acc = def_t::join_op(acc, op_flag_e(band(arg, def, word)));
          }
          if (acc == word.op())
            continue;
          def_t new_def = word;
          new_def.set_op(acc);
          if (!update_operation(def, new_def))
            continue;
          point_update(def, uintlen_t(acc));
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

  // the level-shared DP ( the ffc6225 ask : " cant we have a time
  // complexity smaller than the eger one? in a new function " ) -- the
  // walk 's floor is the def 's OWN floor held constant through its
  // whole walk , so the subgraph join decomposes at the FIXED level :
  // J ( v ) = join ( seed ( v ) , J ( a ) : a in args ( v ) , a
  // non-barrier , depth ( a ) > lvl ) , the words W ( d ) = J at d 's
  // own level -- the sibling families SHARE the level words ( the
  // walk re-traverses every sibling 's closure , the DP joins each
  // level once ) . the copies r plain DP nodes ( the absorbing op +
  // the descent through their rows ) .
  MJZ_CX_FN uintlen_t update_opeartion_egare_levels() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    //
    dominance_data.resize(sz * 6);
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    std::span<uintlen_t> level_ops = dominance_span_impl(4);
    std::span<uintlen_t> live_levels = dominance_span_impl(5);
    const auto depth = dominance_depth();
    for (uintlen_t def : imidiate_dependancies_of_def.node_index_range()) {
      if (analysis_of_def[def].is_unreducible_or_alias())
        continue;
      const def_t &word = analysis_of_def[def];
      live_levels[word.has_target() ? depth[word.target()] : uintlen_t()] = 1;
    }
    uintlen_t count{};
    for (uintlen_t lvl = 0; lvl < sz; ++lvl) {
      if (!live_levels[lvl])
        continue;
      for (uintlen_t def : imidiate_dependancies_of_def.node_index_range())
        level_ops[def] = uintlen_t(analysis_of_def[def].op());
      for (uintlen_t pass = 0; pass <= 2 * sz + 8; ++pass) {
        bool changed = false;
        for (uintlen_t def : imidiate_dependancies_of_def.node_index_range()) {
          uintlen_t acc = uintlen_t(analysis_of_def[def].op());
          for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(def)) {
            if (arg == def)
              continue;
            if (analysis_of_def[arg].is_unreducible())
              continue;
            if (depth[arg] <= lvl)
              continue;
            acc = uintlen_t(
                def_t::join_op(op_flag_e(acc), op_flag_e(level_ops[arg])));
          }
          if (level_ops[def] != acc) {
            level_ops[def] = acc;
            changed = true;
          }
        }
        if (!changed)
          break;
      }
      for (uintlen_t def : imidiate_dependancies_of_def.node_index_range()) {
        if (analysis_of_def[def].is_unreducible_or_alias())
          continue;
        const def_t &word = analysis_of_def[def];
        const uintlen_t word_lvl =
            word.has_target() ? depth[word.target()] : uintlen_t();
        if (word_lvl != lvl)
          continue;
        def_t new_def = word;
        new_def.set_op(op_flag_e(level_ops[def]));
        if (update_operation(def, new_def)) {
          total_update_count++;
          count++;
        }
      }
    }
    return count;
  }

  // the binary-lifting band DP ( the comp_C promotion : the hoprace lift
  // -- the 8158026 ask 's " matching eager's quadratic walks but in
  // lower time complexity O(nlogn) " + the member-face ask " implement
  // all the preposed optimal algos as member functions like eger one " )
  // -- the 932fa29 band model with the climbs made logarithmic : up[ k ]
  // the idom-ancestor jumps ( the roots + the unvisited self-loop -- the
  // ancestors r structural , built once ) , seg[ k ] the 2^k-word window
  // joins , the dead sentinel ( 8 ) marking every window that holds an
  // unreducible ( the eager walk 's descent-cut mirrored on the climb )
  // . THE QUERY : the greedy first-bad landing answers the cut depth (
  // the landed node is the first unreducible up the arg 's chain or the
  // clean self-idom root -- the band top , joined ) , the word-target
  // floor + the def hole split the run , the power-of-two windows tile
  // it -- O ( log band ) per arg . THE TOLL : the segments re-read the
  // live words every pass ( the words move between the passes -- the
  // per-pass rebuild honesty ) : O ( N log N ) fills a pass , the sweep
  // the levels valve shape ( the global bounded repetition , the jacobi
  // chain closes the join-closure -- the stale-in-pass joins stay under
  // the true fixpoint , the words land the eager twins ' identical image
  // , the s101 seat ) .
  MJZ_CX_FN def_t get_updated_operation_eagar_lift(
      std::span<uintlen_t> lift_storage, uintlen_t lift_log,
      uintlen_t def_index, const def_t old_def) noexcept {
    def_t cur = old_def;
    if (cur.is_unreducible_or_alias())
      return cur;
    // the count is demanded only where the walk joins : a reached word
    // is a live word , so the pre-pass count holds ( the all-constlike
    // seat , the 543a209 debug lanes ) .
    asserts(!!total_nonconst_count);
    const uintlen_t sz = imidiate_dependancies_of_def.node_count();
    const auto depth = dominance_depth();
    constexpr uintlen_t lift_dead_window = 8;
    auto up_of = [&](uintlen_t k, uintlen_t v) noexcept {
      return lift_storage[k * sz + v];
    };
    auto seg_of = [&](uintlen_t k, uintlen_t v) noexcept {
      return lift_storage[(lift_log + k) * sz + v];
    };
    auto lift_to = [&](uintlen_t v, uintlen_t target_depth) noexcept {
      uintlen_t rem = depth[v] - target_depth;
      for (uintlen_t k = lift_log; k-- > 0;)
        if ((uintlen_t(1) << k) <= rem) {
          rem -= uintlen_t(1) << k;
          v = up_of(k, v);
        }
      return v;
    };
    auto join_run = [&](uintlen_t v, uintlen_t run) noexcept {
      for (uintlen_t k = lift_log; k-- > 0;)
        if ((uintlen_t(1) << k) <= run) {
          run -= uintlen_t(1) << k;
          cur.set_op(def_t::join_op(cur.op(), op_flag_e(seg_of(k, v))));
          v = up_of(k, v);
        }
    };
    const uintlen_t stop = cur.has_target() ? cur.target() : uintlen_t(-1);
    for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(def_index)) {
      if (analysis_of_def[arg].is_unreducible())
        continue; // the cut at the arg itself : the band is empty
      const uintlen_t hi = depth[arg];
      uintlen_t runner = arg;
      for (uintlen_t k = lift_log; k-- > 0;) // the greedy first-bad
        if (seg_of(k, runner) != lift_dead_window)
          runner = up_of(k, runner);
      uintlen_t lo = analysis_of_def[runner].is_unreducible()
                         ? depth[runner] + 1 // the cut depth
                         : depth[runner];    // the clean root : the top
      if (stop != uintlen_t(-1) && depth[stop] <= hi &&
          lift_to(arg, depth[stop]) == stop && depth[stop] + 1 > lo)
        lo = depth[stop] + 1; // the floor : strictly below the target
      if (lo > hi)
        continue; // the empty band
      const uintlen_t def_depth = depth[def_index];
      if (def_depth <= hi && lo <= def_depth &&
          lift_to(arg, def_depth) == def_index) {
        // the def hole : the def itself sits mid-band unjoined
        if (def_depth + 1 <= hi)
          join_run(lift_to(arg, hi), hi - def_depth);
        if (lo + 1 <= def_depth)
          join_run(lift_to(arg, def_depth - 1), def_depth - lo);
        continue;
      }
      join_run(lift_to(arg, hi), hi - lo + 1);
    }
    return cur;
  }

  MJZ_CX_FN uintlen_t update_opeartion_egare_lift() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    //
    uintlen_t lift_log = 1;
    while ((uintlen_t(1) << lift_log) < sz)
      ++lift_log;
    dominance_data.resize(sz * (4 + 2 * lift_log));
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    std::span<uintlen_t> lift_storage{dominance_data.begin() + sz * 4,
                                      dominance_data.end()};
    {
      // the ancestors : structural , built once ( the roots + the
      // unvisited self-loop -- the unvisited words r unreducible , the
      // bands never climb through them )
      const auto idoms = immediate_dominators();
      for (uintlen_t v = 0; v < sz; ++v)
        lift_storage[v] =
            (idoms[v] != v && idoms[v] != uintlen_t(-1)) ? idoms[v] : v;
      for (uintlen_t k = 1; k < lift_log; ++k)
        for (uintlen_t v = 0; v < sz; ++v)
          lift_storage[k * sz + v] =
              lift_storage[(k - 1) * sz + lift_storage[(k - 1) * sz + v]];
    }
    constexpr uintlen_t lift_dead_window = 8;
    uintlen_t count{};
    for (uintlen_t pass = 0, passes = 2 * sz + 8; pass <= passes; ++pass) {
      // the segments re-read the live words ( the per-pass rebuild -- the
      // words move between the passes )
      for (uintlen_t v = 0; v < sz; ++v)
        lift_storage[lift_log * sz + v] =
            analysis_of_def[v].is_unreducible()
                ? lift_dead_window
                : uintlen_t(analysis_of_def[v].op());
      for (uintlen_t k = 1; k < lift_log; ++k)
        for (uintlen_t v = 0; v < sz; ++v) {
          const uintlen_t low_half = lift_storage[(lift_log + k - 1) * sz + v];
          const uintlen_t high_half =
              lift_storage[(lift_log + k - 1) * sz +
                           lift_storage[(k - 1) * sz + v]];
          lift_storage[(lift_log + k) * sz + v] =
              (low_half == lift_dead_window || high_half == lift_dead_window)
                  ? lift_dead_window
                  : uintlen_t(def_t::join_op(op_flag_e(low_half),
                                             op_flag_e(high_half)));
        }
      bool changed = false;
      for (uintlen_t def : imidiate_dependancies_of_def.node_index_range()) {
        if (!update_operation(
                def, get_updated_operation_eagar_lift(
                         lift_storage, lift_log, def, analysis_of_def[def])))
          continue;
        total_update_count++;
        count++;
        changed = true;
      }
      if (!changed)
        break;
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
    ret.update_opeartion_fixpoint();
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
  make_eager_levels(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                    const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_levels();
    return ret;
  }

  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager_memo(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_memo();
    return ret;
  }

  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager_loop(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_loop();
    return ret;
  }

  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager_dp(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_dp();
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
  MJZ_CX_FN uintlen_t update_opeartion_egare_sweep() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dependancy_scc_analysis.scc_indices_of_node.size() == sz &&
            dominance_data.size() == sz * 4);
    // the all-constlike draw : every word is an early-out , the sweep is
    // a no-op -- the count 's positivity is demanded only where the
    // walks join ( the 543a209 debug lanes ' seat ) .
    if (!total_nonconst_count)
      return 0;
    //
    dominance_data.resize(sz * 19);
    MJZ_RAII_RELEASE { dominance_data.resize(sz * 4); };
    ///
    std::span<uintlen_t> masks = dominance_span_impl(4);
    std::span<uintlen_t> arrived = dominance_span_impl(5);
    std::span<uintlen_t> arrival_bucket = dominance_span_impl(6);
    std::span<uintlen_t> arrival_next = dominance_span_impl(7);
    std::span<uintlen_t> queue =
        std::span<uintlen_t>(dominance_data).subspan(sz * 8, sz * 9);
    std::span<uintlen_t> query_bucket = dominance_span_impl(17);
    std::span<uintlen_t> query_next = dominance_span_impl(18);
    const auto depth = dominance_depth();
    // the bucket build : the max depth rides the WHOLE node set ( the
    // word-targets may sit on barrier nodes too -- the wellspring seats
    // ) , the arrivals ride depth-1 , the queries ride the word-floor (
    // the target 's depth , 0 for the targetless words )
    uintlen_t max_depth{};
    for (uintlen_t def : imidiate_dependancies_of_def.node_index_range()) {
      max_depth = max_depth < depth[def] ? depth[def] : max_depth;
      const def_t &word = analysis_of_def[def];
      if (word.is_unreducible())
        continue; // the barriers neither arrive nor query
      if (!depth[def])
        continue; // the unreachable never enter any region
      arrival_next[def] = arrival_bucket[depth[def] - 1];
      arrival_bucket[depth[def] - 1] = def + 1;
      if (word.is_alias())
        continue; // the copies arrive + flow , their own words stay
      const uintlen_t floor_ =
          word.has_target() ? depth[word.target()] : uintlen_t();
      query_next[def] = query_bucket[floor_];
      query_bucket[floor_] = def + 1;
    }
    // the sweep itself : L descends , the class- ( L+1 ) arrivals seed
    // the masks , the drain settles the bit-gain relaxations , the
    // floor-L queries fold the presences ( the +1 bucket encoding , 0 =
    // the empty bucket )
    uintlen_t count{};
    uintlen_t head{};
    uintlen_t tail{};
    for (uintlen_t lvl = max_depth; lvl-- > 0;) {
      for (uintlen_t x = arrival_bucket[lvl]; x; x = arrival_next[x - 1]) {
        arrived[x - 1] = 1;
        // the presence encoding : bit k of the mask ⟺ the op value k
        // occurs in the node 's region-closure ( the 1 << op seeding ,
        // never the raw op value -- the bit k IS the label k )
        uintlen_t mask_ = uintlen_t(1)
                          << uintlen_t(analysis_of_def[x - 1].op());
        for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(x - 1))
          if (arrived[arg])
            mask_ |= masks[arg];
        masks[x - 1] = mask_;
        queue[tail++] = x - 1;
      }
      while (head != tail) {
        const uintlen_t v = queue[head++];
        const uintlen_t mask_ = masks[v];
        for (uintlen_t user : imidiate_dependants_of_def.get_row_of(v)) {
          if (!arrived[user])
            continue; // the shallower users catch up at their own arrival
          if ((masks[user] | mask_) == masks[user])
            continue;
          masks[user] |= mask_;
          queue[tail++] = user;
        }
      }
      for (uintlen_t d = query_bucket[lvl]; d; d = query_next[d - 1]) {
        const uintlen_t def = d - 1;
        const def_t &word = analysis_of_def[def];
        // the query presence : the own seed label + the args ' current
        // label sets ( the same 1 << op encoding )
        uintlen_t presence = uintlen_t(1) << uintlen_t(word.op());
        for (uintlen_t arg : imidiate_dependancies_of_def.get_row_of(def))
          presence |= masks[arg];
        op_flag_e acc = op_flag_e::impure_or_constlike_op;
        for (uintlen_t bit = 0; bit < 8; ++bit)
          if ((presence >> bit) & 1u)
            acc = def_t::join_op(acc, op_flag_e(bit));
        def_t new_def = word;
        new_def.set_op(acc);
        if (!update_operation(def, new_def))
          continue;
        total_update_count++;
        count++;
      }
    }
    return count;
  }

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
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_sweep();
    return ret;
  }

  // the hld twin ( the same pipeline shape , the band-lift sweep in the
  // make ( ) seat -- the criterion contract rides it like every eager
  // sibling : the identical words ) .
  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager_hld(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                 const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_hld();
    return ret;
  }

  template <class R, class seeds_t>
    requires usable_type_range_c<seeds_t, def_t &, version_v>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_eager_lift(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    ret.update_dominance_scc_analysis();
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_lift();
    return ret;
  }
};

} // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_