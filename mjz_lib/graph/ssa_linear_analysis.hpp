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
#ifndef MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_
#define MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_
#include "../restricted_arguments.hpp"
#include "csr.hpp"
#include "dom_dominators.hpp"
#include "search_dominance_intervals.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {

template <version_t version_v = version_t{}> struct ssa_linear_analysis_def_t {
  using def_t = ssa_linear_analysis_def_t<version_v>;

  uintlen_t packed_target_op_{};

  enum op_flag_e : uintlen_t {
    //  impure: funcion inputs , and  operations that depend on things not
    //  specified by their dependancy
    //  target = 0 -> impure
    // target != 0  -> constlike
    impure_or_constlike_op = 0b000,
    // y+x+8 , x+y+z, 5+y
    args_only_added_op = 0b001,
    // x*3, -x , -9*x , ect
    args_mult_by_consts_op = 0b010,
    // 6*x+8
    linear_transformation_op = 0b011,
    // z=y , we do copyprop on it
    value_alias_op = 0b100,
    // phi nodes ,  cmove ,    a bitor b , a bitand b , a xor b
    // the reason bit ops and phis are togheter ,
    // is becz u can reduce a cmove
    // to bit masks, and a phi to cmoves
    // hoverwer this is reductive tho it saves lattice space ,
    // we would need a bigger lattice ,
    // and 8 is already pretty big of a constant
    // more would make the lattice need more than a byte
    select_merge_op = 0b101,
    // x*y , x*y +x*3+7, x*x
    mul_by_nonconst_op = 0b110,
    polynomial_op = mul_by_nonconst_op,
    // x! , sin(x)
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

  MJZ_CX_FN static def_t make_const(uintlen_t non_zero_intern_index) noexcept {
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
    return is_unpredictable() || is_constlike();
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
  MJZ_CX_FN static op_flag_e join_lattice(uint8_t lattice) noexcept {
    return make_static_data([]() noexcept {
      std::array<op_flag_e, 256> ret{};
      for (uintlen_t lat{}; lat < 256; ++lat) {
        op_flag_e acc = op_flag_e::value_alias_op;
        for (uintlen_t bit{}; bit < 8; ++bit) {
          if ((lat >> bit) & 1) {
            acc = join_op(acc, op_flag_e(bit));
          }
        }
        ret[lat] = acc;
      }
      return ret;
    })[uintlen_t(lattice)];
  }

  MJZ_CX_FN static uint8_t full_lattice(uint8_t lattice) noexcept {
    return make_static_data([]() noexcept {
      std::array<uint8_t, 256> ret{};
      for (uintlen_t lat{}; lat < 256; ++lat) {
        op_flag_e op = join_lattice(uint8_t(lat));
        uintlen_t acc{lat};
        for (uintlen_t bit{}; bit < 8; ++bit) {
          acc |= uintlen_t(op == join_op(op, op_flag_e(bit))) << bit;
        }
        asserts(join_lattice(ret[lat] = uint8_t(acc)) == op);
      }
      return ret;
    })[uintlen_t(lattice)];
  }

  MJZ_CX_FN void set_lattice(uint8_t lattice) noexcept {
    set_op(join_lattice(lattice));
  }

  MJZ_CX_FN static uint8_t make_lattice(op_flag_e op_) noexcept {
    return uint8_t(uint8_t(1) << uintlen_t(op_));
  }

  MJZ_CX_FN uint8_t get_lattice() const noexcept {
    if (is_unpredictable())
      return uint8_t();
    return make_lattice(op());
  }

  MJZ_CX_FN uint8_t get_full_lattice() const noexcept {
    if (is_unpredictable())
      return uint8_t();
    return make_static_data([]() noexcept {
      std::array<uint8_t, 8> ret{};
      for (uintlen_t bit{}; bit < 8; ++bit) {
        ret[bit] = full_lattice(uint8_t(uintlen_t(1) << bit));
      }
      return ret;
    })[uintlen_t(op())];
  }

public:
  MJZ_CX_FN static op_flag_e join_op_impl(op_flag_e a, op_flag_e b) noexcept {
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

  MJZ_CX_FN static op_flag_e join_op(op_flag_e a, op_flag_e b) noexcept {
    return make_static_data([]() noexcept {
      std::array<op_flag_e, 64> ret{};
      for (uintlen_t rhs{}; rhs < 8; ++rhs) {
        for (uintlen_t lhs{}; lhs < 8; ++lhs) {
          ret[lhs * 8 + rhs] = join_op_impl(op_flag_e(lhs), op_flag_e(rhs));
        }
      }
      return ret;
    })[uintlen_t(a) * 8 + uintlen_t(b)];
  }
};

template <class crtp_type_t, version_t version_v = version_t{}>
struct def_linear_analysis_generic_t {
  using def_t = ssa_linear_analysis_def_t<version_v>;
  using op_flag_e = typename def_t::op_flag_e;
  /*
get_dependancies_base:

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

  * in the case of a loop with a constlike  loop condition , meaning it can be
 fully unrolled , the analysis assumes unroll of the loop , if the loop is not
 intended to be unroled , be upfront and add a dummy inpure input to the phis in
 the loop body
 ------

 *given an SSA non-phi-def with args...  : the set of
 arg definitions.
 */

  std::vector<uintlen_t> dominance_data{};
  std::vector<def_t> analysis_of_def{};
  uintlen_t dominance_max_depth{};
  uintlen_t total_nonconst_count{};

  MJZ_CX_FN uintlen_t node_count() const noexcept {
    return analysis_of_def.size();
  }
  MJZ_CX_FN const crtp_type_t &crtp() const noexcept {
    return static_cast<const crtp_type_t &>(*this);
  }
  MJZ_CX_FN decltype(auto) get_dependants_base(uintlen_t def) const noexcept
    requires requires(const crtp_type_t &o) {
      { o.get_dependants(+def) } noexcept -> usable_index_range_c<version_v>;
    }
  {
    return crtp().get_dependants(+def);
  }
  MJZ_CX_FN decltype(auto) get_dependancies_base(uintlen_t def) const noexcept
    requires requires(const crtp_type_t &o) {
      { o.get_dependancies(+def) } noexcept -> usable_index_range_c<version_v>;
    }
  {
    return crtp().get_dependancies(+def);
  }
  MJZ_CX_FN auto node_index_range() const noexcept {
    return std::views::iota(uintlen_t(), node_count());
  }

  MJZ_CX_FN std::span<uintlen_t>
  dominance_span_impl(uintlen_t section) noexcept {
    uintlen_t sz = node_count();
    return std::span<uintlen_t>(dominance_data).subspan(sz * section, sz);
  }
  MJZ_CX_FN std::span<const uintlen_t>
  dominance_span_impl(uintlen_t section) const noexcept {
    uintlen_t sz = node_count();
    return std::span<const uintlen_t>(dominance_data).subspan(sz * section, sz);
  }
  MJZ_CX_FN std::span<uintlen_t> dominance_depth() noexcept {
    return dominance_span_impl(0);
  }
  MJZ_CX_FN std::span<const uintlen_t> dominance_depth() const noexcept {
    return dominance_span_impl(0);
  }

  // the main reason for this pass is to reduce the operation complexity class
  // tho not full algereic simplification ( x-x cant become const during
  // analisys ) the motivating example is  z=x*y  , which z normaly is a
  // polynomial , but if y=constlike , then we can say its only multiplicitive.
  // this optionally runs btween update_operation and update_all_copy_targets
  MJZ_CX_FN uintlen_t relax_operation_pass(auto &&relax_by_lattice) noexcept
    requires requires(uintlen_t def_index, def_t &def_ref,
                      uint8_t lattice_of_options) {
      {
        relax_by_lattice(+def_index, def_ref, uint8_t(lattice_of_options))
      } noexcept -> std::same_as<void>;
    }
  {

    uintlen_t relaxed_count{};
    for (uintlen_t def_index :
         std::views::iota(uintlen_t(), uintlen_t(analysis_of_def.size()))) {
      def_t &def_ref = analysis_of_def[def_index];
      const def_t old_def = def_ref;
      if (old_def.is_unreducible_or_alias())
        continue;
      uint8_t past_full_lattice = old_def.get_full_lattice();
      constexpr uint8_t relax_allows = uint8_t(~def_t::full_lattice(
          def_t::make_lattice(def_t::impure_or_constlike_op)));
      uint8_t lattice_of_options =
          uint8_t(past_full_lattice & ~old_def.get_lattice() & relax_allows);
      if (!lattice_of_options)
        continue;
      relax_by_lattice(+def_index, def_ref, uint8_t(lattice_of_options));
      asserts(old_def.target() == def_ref.target() &&
              (past_full_lattice | def_ref.get_full_lattice()) ==
                  past_full_lattice &&
              !def_ref.is_unreducible_or_alias());
      if (def_ref == old_def)
        continue;
      relaxed_count++;
    }
    return relaxed_count;
  }

  MJZ_CX_FN uintlen_t get_def_alias(uintlen_t def_index) const noexcept {
    const def_t def = analysis_of_def[def_index];
    if (!def.is_alias())
      return def_index;
    return def.target();
  }
  MJZ_CX_FN void update_all_copy_targets() noexcept {
    auto find_root_cpy_def = [this](uintlen_t def_index) noexcept -> def_t {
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
      uintlen_t root =
          analysis_of_def[std::exchange(def_index, first)].target();
      prev = uintlen_t(-1);
      while (chain())
        analysis_of_def[prev].set_target(root);
      return analysis_of_def[def_index];
    };
    auto get_aliased_target = [this](def_t def) noexcept -> uintlen_t {
      if (def.is_unreducible_or_alias() || !def.has_target() ||
          !analysis_of_def[def.target()].is_alias())
        return def.target();
      return analysis_of_def[def.target()].target();
    };
    auto get_updated_target = [this](uintlen_t def_index,
                                     const def_t old_def) noexcept -> def_t {
      def_t new_def = old_def;
      if (old_def.is_unpredictable())
        return new_def;
      uintlen_t new_target = dominance_data[def_index];
      if (new_target == def_index)
        return def_t::make_def(def_t::invalid_target, old_def.op());
      const bool non_visited = uintlen_t(-1) == new_target;
      if (old_def.is_alias() && !non_visited &&
          uintlen_t(std::ranges::size(get_dependancies_base(def_index))) != 1)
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
    };

    total_nonconst_count = 0;
    const uintlen_t sz = node_count();
    dominance_data.clear();
    calculate_dominators_from_entries_pred<version_v>(
        dominance_data,
        [this](uintlen_t def) noexcept {
          return analysis_of_def[def].is_impure();
        },
        node_index_range() |
            std::views::transform(
                [this](uintlen_t def) noexcept -> decltype(auto) {
                  return get_dependants_base(def);
                }),
        node_index_range() |
            std::views::transform(
                [this](uintlen_t def) noexcept -> decltype(auto) {
                  return get_dependancies_base(def);
                }));
    for (uintlen_t def_index : node_index_range()) {
      total_nonconst_count +=
          uintlen_t(!(analysis_of_def[def_index] = get_updated_target(
                          def_index, analysis_of_def[def_index]))
                         .is_constlike());
    }

    for (uintlen_t def_index : node_index_range()) {
      find_root_cpy_def(def_index);
    }

    for (uintlen_t def_index : node_index_range()) {
      def_t &def = analysis_of_def[def_index];
      def.set_target(get_aliased_target(def));
      asserts(def.target() == get_aliased_target(def));
    }

    dominance_data.resize(sz * 2);
    for (uintlen_t def_index : node_index_range()) {
      dominance_data[sz + def_index] =
          std::exchange(dominance_data[def_index], uintlen_t());
    }
    dominance_max_depth = calculate_depth_given_immediate_dominators<version_v>(
        dominance_depth(), dominance_span_impl(1));
    dominance_data.resize(sz);
  }

  MJZ_CX_FN def_t get_updated_operation_eagar(
      mutable_index_range_c<version_v> auto &&zero_init_zero_out_buffer,
      uintlen_t def_index, const def_t old_def) noexcept {
    def_t cur = old_def;
    if (cur.is_unreducible_or_alias())
      return cur;
    asserts(!!total_nonconst_count);
    auto join_arg = [&](uintlen_t arg_index) noexcept {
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
      for (uintlen_t dep : get_dependancies_base(arg_index)) {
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

  MJZ_CX_FN uintlen_t update_operation_oracle() noexcept {
    uintlen_t sz = node_count();
    asserts(dominance_data.size() == sz);
    if (!total_nonconst_count)
      return 0;
    //
    dominance_data.resize(sz * 2);
    MJZ_RAII_RELEASE { dominance_data.resize(sz); };
    ///
    std::span<uintlen_t> buffer = dominance_span_impl(1);
    uintlen_t count{};
    for (uintlen_t def : node_index_range()) {
      if (!update_operation(def, get_updated_operation_eagar(
                                     buffer, def, analysis_of_def[def])))
        continue;
      count++;
    }
    return count;
  }

  MJZ_CX_FN uintlen_t update_operations() noexcept {
    const uintlen_t sz = node_count();
    asserts(dominance_data.size() == sz);
    if (!total_nonconst_count)
      return 0;
    //
    const uintlen_t packed_lattice_sz =
        (sz + sizeof(uintlen_t) - 1) / sizeof(uintlen_t);
    const uintlen_t forest_rows = dominance_max_depth + 1;
    //
    uintlen_t bump_calloc_ptr = sz;
    auto bump_calloc = [&](uintlen_t word_cnt) noexcept {
      bump_calloc_ptr += word_cnt;
      return std::span<uintlen_t>(dominance_data)
          .subspan(bump_calloc_ptr - word_cnt, word_cnt);
    };

    ///
    auto inv_csr_pair_on_arena = [&](auto &&rows_transform_arg) noexcept {
      auto &&rows =
          node_index_range() | std::views::transform(rows_transform_arg);
      std::span<uintlen_t> nodes = bump_calloc(forest_rows);
      std::span<uintlen_t> edges = bump_calloc(sz);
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

    ////
    dominance_data.resize(sz * 2 + packed_lattice_sz + 2 * (forest_rows + sz));
    MJZ_RAII_RELEASE { dominance_data.resize(sz); };
    ///

    basic_dedup_worklist_t<version_v, std::span<uintlen_t>> inspect_change_q{
        bump_calloc(sz), uintlen_t(), uintlen_t()};

    //
    std::span<uintlen_t> packed_lattice_masks = bump_calloc(packed_lattice_sz);

    const auto lattice_of = [&](uintlen_t def_index) noexcept -> uintlen_t {
      return uint8_t(packed_lattice_masks[def_index / sizeof(uintlen_t)] >>
                     ((def_index % sizeof(uintlen_t)) * 8));
    };
    auto lattice_join = [&](uintlen_t def_index,
                            const uint8_t joinee) noexcept {
      packed_lattice_masks[def_index / sizeof(uintlen_t)] |=
          uintlen_t(def_t::full_lattice(joinee))
          << ((def_index % sizeof(uintlen_t)) * 8);

      inspect_change_q.push(def_index);
    };

    //
    const auto arrivals_by_level =
        inv_csr_pair_on_arena([&](uintlen_t def) noexcept {
          const auto depth = dominance_depth();
          const def_t &word = analysis_of_def[def];
          if (word.is_unreducible())
            return std::views::iota(uintlen_t(), uintlen_t());
          asserts(!!depth[def]);
          return std::views::iota(depth[def] - 1, depth[def]);
        });
    ////
    const auto queries_by_floor =
        inv_csr_pair_on_arena([&](uintlen_t def) noexcept {
          const auto depth = dominance_depth();
          const def_t &word = analysis_of_def[def];
          if (word.is_unreducible_or_alias())
            return std::views::iota(uintlen_t(), uintlen_t());
          asserts(!!depth[def]);
          const uintlen_t floor_ =
              word.has_target() ? depth[word.target()] : uintlen_t();
          return std::views::iota(floor_, floor_ + 1);
        });
    ///
    uintlen_t count{};
    for (const uintlen_t lvl :
         std::views::iota(uintlen_t(), dominance_max_depth) |
             std::views::reverse) {

      for (uintlen_t def : arrivals_by_level.get_row_of(lvl)) {
        uint8_t def_lattice = analysis_of_def[def].get_lattice();
        asserts(!!def_lattice);
        for (uintlen_t arg : get_dependancies_base(def))
          def_lattice = uint8_t(def_lattice | lattice_of(arg));
        lattice_join(def, def_lattice);
      }

      while (!inspect_change_q.is_empty()) {
        const uintlen_t def_index = inspect_change_q.pop_next();
        uint8_t def_lattice = lattice_of(def_index);
        asserts(!!def_lattice);
        for (uintlen_t user : get_dependants_base(def_index)) {
          const uint8_t cur = lattice_of(user);
          if (!cur || uint8_t(cur | def_lattice) == cur)
            continue;
          lattice_join(user, def_lattice);
        }
      };
      for (uintlen_t def : queries_by_floor.get_row_of(lvl)) {
        def_t new_def = analysis_of_def[def];
        uint8_t def_lattice = new_def.get_lattice();
        asserts(!!def_lattice);
        for (uintlen_t arg : get_dependancies_base(def))
          def_lattice = uint8_t(def_lattice | lattice_of(arg));
        new_def.set_lattice(def_lattice);
        if (!update_operation(def, new_def))
          continue;
        count++;
      }
    }
    return count;
  }
};

template <version_t version_v = version_t{}>
struct def_linear_analysis_result_t
    : def_linear_analysis_generic_t<def_linear_analysis_result_t<version_v>,
                                    version_v> {
  using def_t = ssa_linear_analysis_def_t<version_v>;
  traversal_result_t<version_v> imidiate_dependancies_of_def{};
  traversal_result_t<version_v> imidiate_dependants_of_def{};
  MJZ_CX_FN decltype(auto) get_dependants(uintlen_t def) const noexcept {
    return imidiate_dependants_of_def.get_row_of(+def);
  }
  MJZ_CX_FN decltype(auto) get_dependancies(uintlen_t def) const noexcept {
    return imidiate_dependancies_of_def.get_row_of(+def);
  }
  template <class R, usable_type_range_c<def_t &, version_v> seeds_t>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_base(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
            const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret{};
    ret.imidiate_dependancies_of_def =
        make_basic_forest<version_v>(args_of_def.range());
    ret.imidiate_dependants_of_def =
        ret.imidiate_dependancies_of_def.make_inv();
    ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                               std::ranges::end(seed_analysis_of_def));
    return ret;
  }
  template <class R, usable_type_range_c<def_t &, version_v> seeds_t>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_copy_targets(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
                    const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret =
        make_base(args_of_def, seed_analysis_of_def);
    ret.update_all_copy_targets();
    return ret;
  }

  template <class R, usable_type_range_c<def_t &, version_v> seeds_t>
  MJZ_CX_FN static def_linear_analysis_result_t
  make(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
       const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret =
        make_copy_targets(args_of_def, seed_analysis_of_def);
    ret.update_operations();
    return ret;
  }
  template <class R, usable_type_range_c<def_t &, version_v> seeds_t>
  MJZ_CX_FN static def_linear_analysis_result_t
  make_oracle(const graph_ns::basic_forest_t<version_v, R> &args_of_def,
              const seeds_t &seed_analysis_of_def) noexcept {
    def_linear_analysis_result_t ret =
        make_copy_targets(args_of_def, seed_analysis_of_def);
    ret.update_operation_oracle();
    return ret;
  }
};
} // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_