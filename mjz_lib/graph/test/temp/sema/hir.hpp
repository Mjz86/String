#ifndef MJZ_MCC_SRC_HIR_HIR_FILE_
#define MJZ_MCC_SRC_HIR_HIR_FILE_
#include "../mjz_lib.hpp"
namespace mcc::hir_ns {

template <class T> struct id_of_t {
  uintlen_t index{};
  template <class U>
  requires std::derived_from<T, U>
      MJZ_CX_FN operator id_of_t<U>() const noexcept {
    return id_of_t<U>(index);
  }
};

struct scope_t;
struct action_t;
struct decl_t;
struct value_t;

using action_id_t = id_of_t<action_t>;
using scope_id_t = id_of_t<scope_t>;
using decl_id_t = id_of_t<decl_t>;
using value_id_t = id_of_t<value_t>;

struct scope_t {
  std::vector<scope_id_t> parent{};
  interning_vector_t<version_v, uinthash_t> name_to_overloadset{};
  std::vector<uintlen_t> overloadset_to_first_decl{};
  std::vector<decl_id_t> every_decl{};
};

struct decl_t {};

struct value_t {
  struct op_t {};
  op_t op{};
  std::vector<value_id_t> inputs{};
};

struct action_t : value_t {
  std::vector<action_id_t> paths{};
};

struct node_t {
  uintlen_t file_index{};
  uintlen_t ast_index{};
  constexpr static inline uintlen_t sentinel_v = uintlen_t(-1) >> 8;
  enum place_e : uintlen_t { none, write, append, read };
  uintlen_t place : 2 {};
  uintlen_t kind : 6 {};
  uintlen_t obj_index : sizeof(uintlen_t) * 8 - 8 = sentinel_v;
  MJZ_CX_FN bool is_valid() const noexcept { return value != sentinel_v; }
  MJZ_CX_FN explicit operator bool() const noexcept { return is_valid(); }
};

enum semantic_phase_e {
  none,
  hi,
  omega,
};

struct semantic_database_t {
  graph_ns::basic_dependency_graph_base_t<version_v, semantic_phase_e::omega>
      m_dependency_graph{};
};

struct scope_usage_t {};

struct definition_t {};
struct interner_t {};
struct scope_t {
  interner_t interner{};
  std::vector<scope_usage_t> parents{};
  std::vector<definition_t> definitions{};
};

};     // namespace mcc::hir_ns
#endif // MJZ_MCC_SRC_HIR_HIR_FILE_
