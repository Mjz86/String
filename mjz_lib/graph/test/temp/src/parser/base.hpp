
#ifndef MJZ_MCC_SRC_PARSER_BASE_FILE_
#define MJZ_MCC_SRC_PARSER_BASE_FILE_
#include "../lexer/token.hpp"
namespace mcc::lexer_ns {
struct output_config_t {
  bool dont_earse_nothing{true};
  bool will_dub_semicolons{true};
  bool post_parse{false};
  bool semantic_analize{false};
  bool codegen{false};
  bool code_run{false};

  MJZ_CX_FN static output_config_t make_args(const str_t &args) noexcept {
    output_config_t ret{};
    if (args.contains("post_parse"_str))
      ret.post_parse = true;
    if (args.contains("semantic_analize"_str))
      ret.semantic_analize = true;
    if (args.contains("codegen"_str))
      ret.codegen = true;
    if (args.contains("code_run"_str))
      ret.code_run = true;
    return ret;
  }
};

struct error_output_base_t {

  std::vector<merr_t> errors{};
  std::vector<merr_t> warnings{};
};

struct lexer_output_base_t : error_output_base_t, output_config_t {
  std::vector<token_t> all_text_groups{};
  std::vector<token_t> text_groups{};
  std::vector<line_t> line_groups{};
};
MJZ_CX_FN lexer_output_base_t eval_lex_file(const file_t &,
                                            output_config_t) noexcept;
}; // namespace mcc::lexer_ns
namespace mcc::parser_ns {
using lexer_ns::keyword_e;
using lexer_ns::merr_t;
using lexer_ns::operator_family_e;
using lexer_ns::result_t;
using lexer_ns::token_info_t;

constexpr static inline auto nothing_fix_op_mask_v =
    ~(operator_family_e::prefix_like | operator_family_e::hl_prefix |
      operator_family_e::hl_postfix | operator_family_e::postfix |
      operator_family_e::binary_both_associative);

constexpr static inline auto freeze_fix_op_mask_v =
    ~(operator_family_e::prefix_like | operator_family_e::postfix |
      operator_family_e::binary_both_associative);

constexpr static inline auto max_op_mask_v = ~operator_family_e::none;

struct bind_power_t {
  uint64_t pw{};
  MJZ_CX_FN std::strong_ordering
  operator<=>(const bind_power_t &) const noexcept = default;
  MJZ_CX_FN bool operator==(const bind_power_t &) const noexcept = default;
  MJZ_CX_FN bind_power_t() noexcept = default;

  MJZ_CX_FN bind_power_t(operator_family_e families,
                         operator_family_e associative,
                         bind_power_t min) noexcept
      : bind_power_t(families, associative) {
    pw = std::max(pw, min.pw);
  };
  MJZ_CX_FN bind_power_t(operator_family_e families,
                         operator_family_e associative) noexcept {
    pw = +(families & associative);
  };

  MJZ_CX_FN bind_power_t
  tighter(operator_family_e or_tight,
          operator_family_e min_tight = operator_family_e::none,
          operator_family_e max_tight = max_op_mask_v) const noexcept {
    bind_power_t tighter_expr = *this;
    tighter_expr.pw =
        std::min(+max_tight, std::max(tighter_expr.pw, +min_tight) | +or_tight);
    return tighter_expr;
  }
  MJZ_CX_FN bind_power_t
  very_tight(operator_family_e max_tight = max_op_mask_v) const noexcept {
    return tighter(~nothing_fix_op_mask_v, operator_family_e::non_assignment,
                   max_tight);
  }
  // fix tightness
  MJZ_CX_FN bind_power_t
  tighter_both(operator_family_e max_tight = max_op_mask_v) const noexcept {
    return tighter(operator_family_e::prefix | operator_family_e::postfix |
                       operator_family_e::binary_both_associative,
                   operator_family_e::none, max_tight);
  }

  MJZ_CX_FN bind_power_t tighter_exprstmt_unbounded(
      operator_family_e max_tight = max_op_mask_v) const noexcept {
    return tighter(operator_family_e::prefix_like | operator_family_e::postfix |
                       operator_family_e::binary_both_associative,
                   operator_family_e::none, max_tight);
  }

  MJZ_CX_FN bind_power_t tighter_exprstmt() const noexcept {
    return tighter_exprstmt_unbounded(operator_family_e::non_assignment |
                                      operator_family_e::pipeline |
                                      operator_family_e::exprstmt);
  }
};
struct bind_powers_t {
  static inline constexpr bind_power_t min_v{};
  bind_power_t lhs{};
  bind_power_t rhs{};
  bind_power_t min{};
  bind_power_t mid{};
  MJZ_CX_FN static std::optional<bind_powers_t>
  make(lexer_ns::token_info_t expr, operator_family_e family,
       bind_power_t min_ = min_v) noexcept {
    if (!+(family & expr.family))
      return {};
    operator_family_e left{};
    operator_family_e right{};
    switch (family) {
    case operator_family_e::prefix_like:
      right = operator_family_e::hl_prefix | operator_family_e::prefix_like;
      break;

    case operator_family_e::postfix:
      left = operator_family_e::hl_postfix | operator_family_e::postfix;
      break;
    case operator_family_e::binary_both_associative:
      right = operator_family_e::binary_right_associative;
      left = operator_family_e::binary_left_associative;

      //  the logic is upside down
      std::swap(left, right);
      break;
    default:
      return {};
    }

    if (!+(expr.family & (left | right))) {
      left = right = ~nothing_fix_op_mask_v;
    }
    auto bps = bind_powers_t{
        bind_power_t(expr.family, left | nothing_fix_op_mask_v, min_),
        bind_power_t(expr.family, right | nothing_fix_op_mask_v, min_), min_,
        make_pwr(expr, min_)};

    return bps;
  }

  MJZ_CX_FN static bind_power_t
  make_pwr(lexer_ns::token_info_t expr, bind_power_t min_,
           operator_family_e f = nothing_fix_op_mask_v) noexcept {
    return bind_power_t(expr.family, f, min_);
  }
};

MJZ_CX_FN bool is_atom(operator_family_e family) noexcept {
  operator_family_e mask =
      (operator_family_e::identifier | operator_family_e::literal |
       operator_family_e::escaped);
  operator_family_e implicit_operator =
      operator_family_e::escaped | operator_family_e::implicit_;
  return (family & ~mask) != family &&
         ((family & implicit_operator) != implicit_operator);
}

MJZ_CX_FN bool is_identifier(operator_family_e family) noexcept {
  operator_family_e mask = (operator_family_e::identifier);
  return (family & ~mask) != family && is_atom(family);
}
struct lex_token_t : lexer_ns::token_info_t {

  MJZ_CX_FN void as_densified_impl() noexcept {
    family |= operator_family_e::densified;
  }
  MJZ_CX_FN bool is_densified_impl() const noexcept {
    return (this->family & operator_family_e::densified) ==
           operator_family_e::densified;
  }
  MJZ_CX_FN void as_ambigous() noexcept {
    family |= operator_family_e::reserved;
  }
  MJZ_CX_FN bool is_err() const noexcept {
    return (this->family & operator_family_e::reserved) ==
           operator_family_e::reserved;
  }
  MJZ_CX_FN bool is_none() const noexcept {
    return this->state == keyword_e::none_token;
  }
  MJZ_CX_FN bool is_eof() const noexcept {
    return this->state == keyword_e::eof_token;
  }
  MJZ_CX_FN bool is_keyword() const noexcept {
    return !is_atom() && (this->family & operator_family_e::keyword) ==
                             operator_family_e::keyword;
  }

  MJZ_CX_FN bool is_atom() const noexcept {
    return parser_ns::is_atom(this->family);
  }
  MJZ_CX_FN bool is_identifier() const noexcept {
    return parser_ns::is_identifier(this->family);
  }
  MJZ_CX_FN bool is_implicit(keyword_e kw) const noexcept {
    return is_implicit() && this->state == kw;
  }
  MJZ_CX_FN bool is_implicit() const noexcept {
    return (this->family & operator_family_e::implicit_) ==
           operator_family_e::implicit_;
  }
  MJZ_CX_FN bool is_leaf() const noexcept { return !is_closing(); }
  MJZ_CX_FN bool is_closing() const noexcept {
    return !is_atom() && (this->family & operator_family_e::closing) ==
                             operator_family_e::closing;
  }
  MJZ_CX_FN bool is_opening() const noexcept {
    return !is_atom() && (this->family & operator_family_e::opening) ==
                             operator_family_e::opening;
  }
  MJZ_CX_FN bool is_operator() const noexcept {
    return !is_atom() && (this->family & operator_family_e::operator_) ==
                             operator_family_e::operator_;
  }
  MJZ_CX_FN bool is_keyop() const noexcept {
    return is_keyword() || is_operator();
  }

  MJZ_CX_FN std::optional<bind_powers_t> prefix_binding_power(
      bind_power_t min_ = bind_powers_t::min_v) const noexcept {
    return bind_powers_t::make(*this, operator_family_e::prefix_like, min_);
  }
  MJZ_CX_FN std::optional<bind_powers_t> postfix_binding_power(
      bind_power_t min_ = bind_powers_t::min_v) const noexcept {
    return bind_powers_t::make(*this, operator_family_e::postfix, min_);
  }
  MJZ_CX_FN std::optional<bind_powers_t>
  infix_binding_power(bind_power_t min_ = bind_powers_t::min_v) const noexcept {
    return bind_powers_t::make(
        *this, (operator_family_e::binary_both_associative), min_);
  }

  MJZ_CX_FN bool can_prefix() const noexcept {
    return !!prefix_binding_power();
  }
  MJZ_CX_FN bool can_postfix() const noexcept {
    return !!postfix_binding_power();
  }
  MJZ_CX_FN bool can_infix() const noexcept { return !!infix_binding_power(); }

  MJZ_CX_FN bool cant_warn_precedence() const noexcept {
    return (is_atom() || is_closing() || is_opening() || !*this || !can_fix());
  }

  MJZ_CX_FN bool
  can_insert_implicit_semi_before(bool can_atom = true) const noexcept {
    return (is_atom() && can_atom) ||
           (can_prefix() && !(can_infix() || can_postfix())) || is_eof();
  }
  MJZ_CX_FN bool can_fix() const noexcept {
    return can_prefix() || can_infix() || can_postfix();
  }

  MJZ_CX_FN bind_power_t
  fix_binding_power(bind_power_t min_ = bind_powers_t::min_v) const noexcept {
    return bind_powers_t::make_pwr(*this, min_);
  }
  MJZ_CX_FN bind_power_t high_fix_binding_power(
      operator_family_e f,
      bind_power_t min_ = bind_powers_t::min_v) const noexcept {
    return bind_powers_t::make_pwr(*this, min_, f);
  }

  MJZ_CX_FN bind_power_t make_hbp(operator_family_e bar) const noexcept {
    lex_token_t temp = *this;
    bar = operator_family_e((+bar) - 1);
    return temp.high_fix_binding_power(~bar);
  }
  MJZ_CX_FN explicit operator bool() const noexcept {
    return !is_err() && !is_none() && !is_eof();
  }
  MJZ_CX_FN operator_family_e original_family() const noexcept {
    return lexer_ns::key_to_families(this->state);
  }
  MJZ_CX_FN lex_token_t original() const noexcept {
    return lex_token_t{lexer_ns::token_info_t{this->state, original_family()}};
  }
  MJZ_CX_FN operator_family_e diff_original_family() const noexcept {
    return original_family() ^ this->family;
  }
  MJZ_CX_FN bind_powers_t
  unique_bind_powers(bind_power_t min_ = bind_powers_t::min_v) const noexcept {
    bool pre_ = can_prefix();
    bool in_ = can_infix();
    bool post_ = can_postfix();
    bool had{};
    bind_powers_t ret{};
    if (pre_) {
      asserts(!had);
      had = true;
      ret = *prefix_binding_power(min_);
    }
    if (in_) {
      asserts(!had);
      had = true;
      ret = *infix_binding_power(min_);
    }
    if (post_) {
      asserts(!had);
      had = true;
      ret = *postfix_binding_power(min_);
    }
    asserts(had);
    return ret;
  }
};
struct AST_base_t : lex_token_t {
  uintlen_t token_index = uintlen_t(-1);

  MJZ_CX_FN bool is_lexical() const noexcept { return !!~token_index; }
};
struct AST_node_t : AST_base_t {
  uintlen_t weight{1};
  index_range_t id_of_children{};

  MJZ_CX_FN AST_node_t(AST_base_t b) noexcept : AST_base_t{b} {};

  MJZ_CX_FN AST_node_t(keyword_e kw = keyword_e::none_token) noexcept
      : AST_base_t{lex_token_t{lexer_ns::token_info_t{kw}}.original()} {};

public:
  MJZ_CX_FN bool is_tree() const noexcept { return !!id_of_children; }
};

template <keyword_e kw> struct kwtag_t {};

struct ast_node_context_t;
struct scope_node_t;

struct parse_output_base_t : lexer_ns::error_output_base_t,
                             lexer_ns::output_config_t {
  AST_node_t processed_nodes{keyword_e::eof_token};

  std::vector<uintlen_t> id_areana{};
  std::vector<AST_node_t> node_areana{};
  std::vector<uintlen_t> node_parent{};

  /////////////
  using udict_id_t =
      recycling_inline_two_leveled_interning_vector_t<version_v, uinthash_t>;
  udict_id_t identifiers_i{};
  udict_id_t litterals_i{};
  std::vector<str_t> identifiers_txt{};
  std::vector<str_t> litterals_txt{};
  std::vector<uintlen_t> id_index_for_lex_tokens{};
  std::vector<uinthash_t> hash_of_lex_tokens{};
  std::vector<uintlen_t> sorted_index_hash_of_lex_tokens{};
  /////////////
  std::vector<ast_node_context_t> node_context;
  std::vector<scope_node_t> scope_node;
  /////////////

  MJZ_CX_FN bool is_post_parse_started() const noexcept;

  MJZ_CX_FN static auto children_ids_of(const AST_node_t &node) noexcept {
    return node.id_of_children.iota();
  }
  MJZ_CX_FN auto children_of(const AST_node_t &node) const noexcept {
    return node.id_of_children.iota() |
           std::views::transform(
               [this](uintlen_t id_index) noexcept -> const AST_node_t & {
                 return node_areana[id_areana[id_index]];
               });
  }
  // reverse polish notation style is canonical
  MJZ_CX_FN AST_node_t densify_weight(AST_node_t op,
                                      std::span<uintlen_t> new_ids_arena,
                                      std::span<AST_node_t> new_nodes_arena,
                                      uintlen_t ids_offset,
                                      uintlen_t nodes_offset) const noexcept {
    const auto iota_ = children_ids_of(op);
    uintlen_t offset_child_ids = ids_offset + std::ranges::size(iota_);
    uintlen_t offset_child_nodes = nodes_offset;
    uintlen_t child_index{ids_offset};
    for (uintlen_t i : iota_) {
      AST_node_t child =
          densify_weight(node_areana[id_areana[i]], new_ids_arena,
                         new_nodes_arena, offset_child_ids, offset_child_nodes);
      uintlen_t delta = child.weight - 1;
      offset_child_ids += delta;
      offset_child_nodes += delta;
      auto child_offset = offset_child_nodes++;
      new_nodes_arena[child_offset] = std::move(child);
      new_ids_arena[child_index] = child_offset;
      child_index++;
    }
    op.as_densified_impl();
    op.id_of_children.i = ids_offset;
    op.id_of_children.n = child_index - ids_offset;
    return op;
  }

  MJZ_CX_FN void densify_pass() noexcept {
    asserts(!is_post_parse_started(),
            "context_pass must not run before densify_pass");
    AST_node_t op = std::move(processed_nodes);
    auto new_ids_arena = std::vector<uintlen_t>(op.weight);
    auto new_nodes_arena = std::vector<AST_node_t>(op.weight);
    new_nodes_arena.back() = processed_nodes =
        densify_weight(op, new_ids_arena, new_nodes_arena, 1, 0);
    new_ids_arena.front() = new_nodes_arena.size() - 1;
    id_areana = std::move(new_ids_arena);
    node_areana = std::move(new_nodes_arena);
  }
};

struct parser_lex_base_t : parse_output_base_t {
  const lexer_ns::file_t &file;
  std::span<const lexer_ns::token_t> lex_tokens{};
  uintlen_t token_grand_parent{};
  uintlen_t token_parent{};
  uintlen_t token_pos{};
  bool allow_ambigous_expr_expr{};
  bool ambigous_expr_expr{};
  MJZ_CX_FN void reserve_extra() noexcept {
    id_areana.reserve(lex_tokens.size() * 4);
    node_areana.reserve(lex_tokens.size() * 2);
  }

  MJZ_CX_FN void free_id_range_impl(index_range_t o) noexcept {
    o.n++;

    // no op? , lets dead it so i can debug
    uintlen_t dead_values = uintlen_t(-3) >> 2;
    for (uintlen_t i : o.iota())
      id_areana[i] = dead_values;

    std::ignore = 0;
  }
  MJZ_CX_FN uintlen_t expand_id_range(AST_node_t &op,
                                      uintlen_t expand_amount) noexcept {
    uintlen_t capacity{};
    uintlen_t end_i = op.id_of_children.i + op.id_of_children.n;

    if (!expand_amount)
      return end_i;
    if (!op.is_densified_impl() && op.id_of_children.n) {
      capacity = id_areana[end_i];
    }
    if (op.id_of_children.n + expand_amount <= capacity) {
      op.id_of_children.n += expand_amount;
      id_areana[op.id_of_children.i + op.id_of_children.n] = capacity;
      return end_i;
    }

    index_range_t prev = op.id_of_children;

    uintlen_t new_capacity =
        std::max(capacity, expand_amount + op.id_of_children.n) * 2;

    uintlen_t alloc_i = id_areana.size();
    uintlen_t dead_values = uintlen_t(-1) >> 2;
    id_areana.resize(alloc_i + new_capacity + 1, dead_values);

    end_i = alloc_i;
    for (uintlen_t old_id : op.id_of_children.iota()) {
      id_areana[end_i++] = id_areana[old_id];
    }
    op.id_of_children.i = alloc_i;
    op.id_of_children.n = (end_i - alloc_i) + expand_amount;
    id_areana[op.id_of_children.i + op.id_of_children.n] = new_capacity;
    if (capacity) {
      free_id_range_impl(prev);
    }
    return end_i;
  }

  MJZ_CX_FN void free_id_range(AST_node_t &&op) noexcept {
    if (op.is_densified_impl() || !op.id_of_children.n)
      return;
    free_id_range_impl(op.id_of_children);
  }

  template <std::convertible_to<AST_node_t>... Ts>
  MJZ_CX_FN success_t add_child_impl(AST_node_t &op, Ts &&...node) noexcept {
    bool good{true};
    uintlen_t push_begin_i = expand_id_range(op, sizeof...(node));

    auto func_ = [this, &push_begin_i](AST_node_t n) noexcept {
      uintlen_t id = node_areana.size();
      node_areana.push_back(std::move(n));
      id_areana[push_begin_i++] = id;
    };

    uintlen_t count_iter =
        std::array{(func_(std::forward<Ts>(node)), 0)...}.size();
    for (auto &w : children_of(op) | std::views::reverse) {
      if (!count_iter)
        break;
      count_iter--;
      good &= w.is_leaf();
      op.weight += w.weight;
    }

    return good;
  }
  MJZ_CX_FN void add_children_to(AST_node_t &op, AST_node_t &&temp) noexcept {
    uintlen_t push_begin_i = expand_id_range(op, temp.id_of_children.n);
    for (uintlen_t id : children_ids_of(temp))
      id_areana[push_begin_i++] = id_areana[id];
    op.weight += temp.weight - 1;
    free_id_range(std::move(temp));
  }

  MJZ_CX_FN AST_base_t error_impl(AST_base_t &nd, auto &&msg, bool soft = true,
                                  bool warn = false) noexcept {

    lexer_ns::line_t line_{};
    if (nd.is_lexical()) {
      line_ = lex_tokens[nd.token_index].expr.line;
    }

    auto linep = line_;
    if (token_grand_parent < lex_tokens.size() - 1) {
      linep = lexer_ns::line_t::from_union(
          lex_tokens[token_grand_parent].expr.line, linep);
    }
    if (token_parent < lex_tokens.size() - 1) {
      linep = lexer_ns::line_t::from_union(linep,
                                           lex_tokens[token_parent].expr.line);
    }

    lexer_ns::minimal_location_t loc{.section = linep.content,
                                     .smallsec = line_.content,
                                     .line_index = linep.index,
                                     .line_count = linep.count,
                                     .file = file};
    auto er = lexer_ns::merr_t{.err{std::move(msg)}, .loc = std::move(loc)};
    if (!soft) {
      token_pos = lex_tokens.size() - 1;
    }
    if (warn)
      warnings.push_back(std::move(er));
    else
      errors.push_back(std::move(er));
    nd.as_ambigous();
    return nd;
  }
  MJZ_CX_FN AST_base_t error(AST_base_t &&nd, auto &&msg, bool soft = true,
                             bool warn = false) noexcept {
    return error_impl(nd, std::move(msg), soft, warn);
  }
  MJZ_CX_FN AST_node_t error(AST_node_t &&nd, auto &&msg, bool soft = true,
                             bool warn = false) noexcept {
    error_impl(nd, std::move(msg), soft, warn);
    return std::move(nd);
  }

  MJZ_CX_FN AST_base_t error(uintlen_t i, str_t &&msg, bool soft = true,
                             bool warn = false) noexcept {
    return error(ahead(i), std::move(msg), soft, warn);
  }
  MJZ_CX_FN AST_base_t error(uintlen_t i, sview_t view, bool soft = true,
                             bool warn = false) noexcept {
    return error(ahead(i), view, soft, warn);
  }
  MJZ_CX_FN AST_base_t error(str_t &&msg, bool soft = true,
                             bool warn = false) noexcept {
    return error(0, std::move(msg), soft, warn);
  }
  MJZ_CX_FN AST_base_t error(sview_t view, bool soft = true,
                             bool warn = false) noexcept {
    return error(0, view, soft, warn);
  }
  MJZ_CX_FN AST_base_t at_exact(uintlen_t i) noexcept {
    i = std::min(lex_tokens.size() - 1, i);
    if constexpr (mjz_do_prefetch_v)
      mjz_prefetch_p(lex_tokens.data() + i + 1);
    auto &tkn = lex_tokens[i];
    AST_base_t ret{lex_token_t{lexer_ns::token_info_t{tkn.expr}},
                   tkn.expr.expr_index};
    if (ambigous_expr_expr)
      ret.as_ambigous();
    return ret;
  }
  MJZ_CX_FN uintlen_t pos() const noexcept { return token_pos; }
  MJZ_CX_FN AST_base_t ahead(uintlen_t i = 0) noexcept {
    return at_exact(i + pos());
  }
  MJZ_CX_FN void advance() noexcept {
    if (pos() < lex_tokens.size() - 1)
      token_pos++;
  }

  MJZ_CX_FN AST_base_t pop_ahead() noexcept {
    if (lex_tokens.size() - 1 <= pos()) {
      return error(" unexpected end of file "_view);
    }
    AST_base_t ret = ahead();
    advance();
    return ret;
  }

  template <std::convertible_to<AST_node_t>... Ts>
  MJZ_CX_FN void add_child_to(AST_node_t &op, Ts &&...args) noexcept {
    std::ignore = ((precedence_confusion(op, args), 0) & ...);
    if (add_child_impl(op, std::forward<Ts>(args)...))
      return;

    error(std::move(op), " could not resolve operands "_view);
  }

  template <std::convertible_to<AST_node_t>... Ts>
  MJZ_CX_FN void propagating_add_child_to(AST_node_t &op,
                                          Ts &&...args) noexcept {
    if (((args.is_err()) || ...)) {
      op.as_ambigous();
    }
    return add_child_to(op, std::forward<Ts>(args)...);
  }

  MJZ_CX_FN void propagating_add_children_to(AST_node_t &op,
                                             AST_node_t &&arg) noexcept {
    if (arg.is_err()) {
      op.as_ambigous();
    }
    return add_children_to(op, std::move(arg));
  }

  MJZ_CX_FN std::optional<uintlen_t> get_pair(AST_base_t op) const noexcept {
    if (!op.is_lexical())
      return {};
    auto p = std::get_if<lexer_ns::token_t::tkn_pair>(
        &lex_tokens[op.token_index].data);
    if (!p)
      return {};
    return p->corresponding;
  }

  MJZ_CX_FN sview_t precedence_confusion_from_other_langs_impl_(
      AST_base_t &, AST_base_t &) noexcept {
    // one may add specific cases
    return ""_view;
  }

  MJZ_CX_FN void warning_confusion(AST_base_t parent, AST_base_t child,
                                   sview_t viewerr) noexcept {
    if (!viewerr.size())
      return;

    MJZ_UNUSED scope_switcher_t ss1_{token_grand_parent, lex_tokens.size() - 1};
    MJZ_UNUSED scope_switcher_t ss0_{
        token_parent, std::min(parent.token_index, lex_tokens.size() - 1)};
    MJZ_UNUSED scope_switcher_t ss2_{
        token_pos, std::min(child.token_index, lex_tokens.size() - 1)};
    error(viewerr, true, true);
  }
  //
  MJZ_CX_FN void precedence_confusion(AST_base_t parent,
                                      AST_base_t child) noexcept {
    if (child.token_index == parent.token_index || !child.is_lexical() ||
        !parent.is_lexical())
      return;
    sview_t viewerr = ""_view;
    MJZ_RAII_RELEASE {
      if (!viewerr.size()) {
        viewerr = precedence_confusion_from_other_langs_impl_(parent, child);
      }
      warning_confusion(parent, child, viewerr);
    };
    if (parent.cant_warn_precedence() || child.cant_warn_precedence())
      return;
    // child binds tighter than parent

    auto [p_lbp, p_rbp, p_min_bp, p_mid_bp] = parent.unique_bind_powers();
    auto [c_lbp, c_rbp, c_min_bp, c_mid_bp] = child.unique_bind_powers();

    bind_power_t parent_child_side{};
    bind_power_t child_parent_side{};

    if (+((parent.family | child.family) & operator_family_e::exprstmt)) {
      /*
      TODO?:
      test for +fn()x+y; cuz its kinda ambigous, however the testing requires
      knowing alternate tree structure from  '((+(fn()x))+y)' infering that
      '+(fn()(x+y))' may be intended , however for a general tree this algoritim
      needs combinatorialy more time, a good way however may be testing last
      nodes after any tightening of the expression to see iif them falling out
      is a falure or not
      */
      // maybe later?
      return;
    }
    if (child.token_index < parent.token_index) {
      parent_child_side = p_lbp;
      child_parent_side = c_rbp;
      asserts(!parent.can_prefix());
      if (child.can_postfix()) {
        // no other way
        //(( x++)--)
        parent_child_side = p_min_bp;
      }

    } else {
      parent_child_side = p_rbp;
      child_parent_side = c_lbp;
      asserts(!parent.can_postfix());
      if (child.can_prefix()) {
        // no other way
        //(--(++x))
        parent_child_side = p_min_bp;
      }
    }
    if (child_parent_side < parent_child_side) {

      viewerr =
          " opposite ordering is confusingly used , parenthesize the expression  "_view;
      return;
    }

    if (operator_and(
            operator_or(operator_and(parent.can_postfix(), child.can_prefix()),
                        operator_and(child.can_postfix(), parent.can_prefix())),
            c_mid_bp == p_mid_bp)) {
      viewerr =
          " prefix and postfix mismatch e.g what  is '++x--' really ,  '++(x--)' or '(++x)--'  confusingly used , parenthesize the expression  "_view;
      return;
    }

    if (c_mid_bp == p_mid_bp && child.can_infix() && parent.can_infix() &&
        !!(operator_family_e::binary_both_associative &
           (parent.family ^ child.family))) {
      viewerr =
          " right and left binary operator mismatch e.g what  is 'a |> b <| c' really ,  '(a |> b) <| c' or 'a |> (b <| c)'  confusingly used , parenthesize the expression  "_view;
      return;
    }
  }

public:
  MJZ_CX_FN void intern_pass() noexcept {
    id_index_for_lex_tokens.reserve(lex_tokens.size());
    hash_of_lex_tokens = std::vector<uinthash_t>(lex_tokens.size());
    sorted_index_hash_of_lex_tokens =
        graph_ns::make_index_vector_range<version_v>(lex_tokens.size());

    uintlen_t non_atom_index{1};
    uintlen_t other_stuff{};
    uintlen_t lex_tokens_i_{};
    for (const lexer_ns::token_t &tkn : lex_tokens) {
      uintlen_t lex_tokens_i = lex_tokens_i_++;
      uintlen_t &id_index_ = id_index_for_lex_tokens.emplace_back();
      if (!parser_ns::is_atom(tkn.expr.family)) {
        id_index_ = non_atom_index++;
        continue;
      }
      id_index_ = std::visit(
          multilambda_t{
              [&](const lexer_ns::token_t::litteral &self) noexcept
                  -> uintlen_t {
                uintlen_t ret = litterals_i.insert(
                    uinthash_t(hash_of_lex_tokens[lex_tokens_i] =
                                   hash_of_bytes(self.content)));
                if (litterals_txt.size() == ret)
                  litterals_txt.push_back(self.content);
                return ++ret;
              },
              [&](const lexer_ns::token_t::identifier &self) noexcept
                  -> uintlen_t {
                uintlen_t ret = identifiers_i.insert(
                    uinthash_t(hash_of_lex_tokens[lex_tokens_i] =
                                   hash_of_bytes(self.name)));
                if (identifiers_txt.size() == ret)
                  identifiers_txt.push_back(self.name);
                return ++ret;
              },
              [&](const lexer_ns::token_t::identifier_alike &self) noexcept {
                hash_of_lex_tokens[lex_tokens_i] = hash_of_bytes(self.name);
                return ++other_stuff;
              },
              [&](const lexer_ns::token_t::tkn_pair &) noexcept {
                hash_of_lex_tokens[lex_tokens_i] =
                    hash_of_bytes(make_bitcast(tkn.expr.state));
                return ++other_stuff;
              },

              [&](const lexer_ns::token_t::numeral &self) noexcept {
                hash_of_lex_tokens[lex_tokens_i] =
                    hash_of_bytes(make_bitcast(uint1024_t(self.data)));
                return ++other_stuff;
              },
              [&](std::monostate) noexcept {
                hash_of_lex_tokens[lex_tokens_i] =
                    hash_of_bytes(make_bitcast(tkn.expr.state));
                return ++other_stuff;
              }},
          tkn.data);
    }
    std::ranges::sort(sorted_index_hash_of_lex_tokens, std::ranges::less{},
                      [&](uintlen_t i) noexcept {
                        return tuple_t{hash_of_lex_tokens[i], i};
                      });
  }
  MJZ_CX_FN auto identifiers() const noexcept {
    return std::views::iota(uintlen_t(), identifiers_i.size()) |
           std::views::transform([this](uintlen_t i) noexcept {
             return pair_t{identifiers_txt[i], i + 1};
           });
  }
  MJZ_CX_FN auto litterals() const noexcept {
    return std::views::iota(uintlen_t(), litterals_i.size()) |
           std::views::transform([this](uintlen_t i) noexcept {
             return pair_t{litterals_txt[i], i + 1};
           });
  }
  MJZ_CX_FN str_t name_of_lex_tkn(uintlen_t token_index) const noexcept {
    return std::visit(
        multilambda_t{
            [&](const lexer_ns::token_t::litteral &self) noexcept -> str_t {
              return self.content;
            },
            [&](const lexer_ns::token_t::identifier &self) noexcept -> str_t {
              return self.name;
            },
            [&](const auto &) noexcept -> str_t { return str_t(); },
        },
        lex_tokens[token_index].data);
  }
};

MJZ_CX_FN parse_output_base_t
eval_parse_file(const lexer_ns::file_t &file,
                const lexer_ns::lexer_output_base_t &) noexcept;

}; // namespace mcc::parser_ns

#endif // MJZ_MCC_SRC_PARSER_BASE_FILE_