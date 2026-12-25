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

    MJZ_CX_FN static op_flag_e join_lattice(uint8_t lattice) noexcept {
      return make_static_data([]() noexcept {
        std::array<op_flag_e, 256> ret{};
        for (uintlen_t lattice{}; lattice < 256; ++lattice) {
          op_flag_e acc = op_flag_e::impure_or_constlike_op;
          for (uintlen_t bit{}; bit < 8; ++bit) {
            if ((lattice >> bit) & 1) {
              acc = join_op(acc, op_flag_e(bit));
            }
          }
          ret[lattice] = acc;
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
      return make_lattice(op());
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
  std::vector<uintlen_t> dominance_data{};
  std::vector<def_t> analysis_of_def{};
  uintlen_t dominance_max_depth{};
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
  MJZ_CX_FN std::span<uintlen_t> dominance_depth() noexcept {
    return dominance_span_impl(0);
  }
  MJZ_CX_FN std::span<const uintlen_t> dominance_depth() const noexcept {
    return dominance_span_impl(0);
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
      if (old_def.is_impure() || old_def.is_uninitialized())
        return new_def;
      uintlen_t new_target = dominance_data[def_index];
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
    };

    total_nonconst_count = 0;
    imidiate_dependants_of_def = imidiate_dependancies_of_def.make_inv();
    dominance_data = calculate_dominators_from_entries<version_v>(
        imidiate_dependants_of_def.node_index_range() |
            std::views::filter([this](uintlen_t def) noexcept {
              return analysis_of_def[def].is_impure();
            }),
        imidiate_dependants_of_def);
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

    uintlen_t sz = imidiate_dependants_of_def.node_count();
    dominance_data.resize(sz * 2);
    for (uintlen_t def_index : imidiate_dependants_of_def.node_index_range()) {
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
      for (uintlen_t dep : imidiate_dependancies_of_def.get_row_of(arg_index)) {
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
    asserts(dominance_data.size() == sz);
    if (!total_nonconst_count)
      return 0;
    //
    dominance_data.resize(sz * 2);
    MJZ_RAII_RELEASE { dominance_data.resize(sz); };
    ///
    std::span<uintlen_t> buffer = dominance_span_impl(1);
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
    ret.update_all_copy_targets();
    ret.update_opeartion_egare();
    return ret;
  }

  MJZ_CX_FN uintlen_t update_opeartion_egare_sweep() noexcept {
    uintlen_t sz = imidiate_dependancies_of_def.node_count();
    asserts(dominance_data.size() == sz);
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
    dominance_data.resize(sz * 2 + packed + 2 * forest_rows + 2 * sz);
    MJZ_RAII_RELEASE { dominance_data.resize(sz); };
    ///
    const std::span<uintlen_t> arena = std::span<uintlen_t>(dominance_data);
    std::span<uintlen_t> masks = arena.subspan(sz, packed);
    std::span<uintlen_t> drain_storage = arena.subspan(sz + packed, sz);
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
        inv_csr_pair_on_arena(arena.subspan(sz * 2 + packed, forest_rows),
                              arena.subspan(sz * 2 + packed + forest_rows, sz),
                              imidiate_dependancies_of_def.node_index_range() |
                                  std::views::transform(arrival_row));
    const auto queries_by_floor = inv_csr_pair_on_arena(
        arena.subspan(sz * 2 + packed + sz + forest_rows, forest_rows),
        arena.subspan(sz * 2 + packed + sz + 2 * forest_rows, sz),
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
    ret.update_all_copy_targets();
    ret.update_opeartion_egare_sweep();
    return ret;
  }
};

} // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_ssa_linear_analysis_FILE_