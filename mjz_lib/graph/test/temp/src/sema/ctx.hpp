#ifndef MJZ_MCC_SRC_SEMA_CTX_FILE_
#define MJZ_MCC_SRC_SEMA_CTX_FILE_
#include "../mjz_lib.hpp"
#include "../parser/base.hpp"

namespace mcc::hir_ns {
#define MJZ_MCC_ast_node_info_all                                              \
  MJZ_MCC_ast_node_info_elem(                                                  \
      loop) /*                                                    */           \
      MJZ_MCC_ast_node_info_elem(                                              \
          scope) /*                                                     */     \
      MJZ_MCC_ast_node_info_elem(                                              \
          object) /*                                                 */        \
      MJZ_MCC_ast_node_info_elem(                                              \
          match) /*                                                 */         \
      MJZ_MCC_ast_node_info_elem(                                              \
          cwitch) /*                                                 */        \
      MJZ_MCC_ast_node_info_elem(                                              \
          statement) /*                                               */       \
      MJZ_MCC_ast_node_info_elem(                                              \
          function) /*                                               */        \
      MJZ_MCC_ast_node_info_elem(                                              \
          context) /*                                               */

#define MJZ_MCC_ast_node_info_elem(X) X##_v,

enum class ast_node_info_t : uintlen_t { MJZ_MCC_ast_node_info_all };

#undef MJZ_MCC_ast_node_info_elem

MJZ_ENUM_MATH_FOR(ast_node_info_t);

#define MJZ_MCC_ast_node_info_elem(X)                                          \
  X##_v = uintlen_t(1) << +ast_node_info_t::X##_v,
enum class ast_node_family_t : uintlen_t {
  none = 0,
  MJZ_MCC_ast_node_info_all
};

#undef MJZ_MCC_ast_node_info_elem

MJZ_ENUM_MATH_FOR(ast_node_family_t);
struct propagate_pass_t {

#define MJZ_MCC_ast_node_info_elem(X) uintlen_t parent_##X{uintlen_t(-1)};
  struct ctx_info_t {
    MJZ_MCC_ast_node_info_all
  };
#undef MJZ_MCC_ast_node_info_elem
  struct ast_node_t {
    uintlen_t file_index{uintlen_t(-1)};
    uintlen_t token_index{uintlen_t(-1)};
    uintlen_t parent_node{uintlen_t(-1)};
    ast_node_family_t ast_node_family{};
  };

#define MJZ_MCC_ast_node_info_elem(X)                                          \
  MJZ_CX_FN bool is_##X(uintlen_t i) const noexcept {                          \
    return !!(ast_nodes[i].ast_node_family & ast_node_family_t::X##_v);        \
  }

  MJZ_MCC_ast_node_info_all
#undef MJZ_MCC_ast_node_info_elem

      //
      MJZ_CX_FN uintlen_t
      parent_node(uintlen_t i) const noexcept {
    return ast_nodes[i].parent_node;
  }
  // reverse poslish order.
  std::vector<ast_node_t> ast_nodes{};
  std::vector<ctx_info_t> ctx_infos{};
  MJZ_CX_FN void propagate(uintlen_t first, uintlen_t last) noexcept {
    while (last != first) {
      uintlen_t parent_i = parent_node(--last);
      ctx_info_t child = ctx_infos[parent_i];

#define MJZ_MCC_ast_node_info_elem(X)                                          \
  child.parent_##X =                                                           \
      branchless_teranary(is_##X(parent_i), parent_i, child.parent_##X);

      MJZ_MCC_ast_node_info_all
#undef MJZ_MCC_ast_node_info_elem

          ctx_infos[last] = child;
    };
  }
};

}; // namespace mcc::hir_ns

#endif // MJZ_MCC_SRC_SEMA_CTX_FILE_