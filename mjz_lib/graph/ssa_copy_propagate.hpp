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
#ifndef MJZ_SRC_GRAPH_ssa_copy_propagate_FILE_
#define MJZ_SRC_GRAPH_ssa_copy_propagate_FILE_
#include "base.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {
template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<uintlen_t>
    make_copy_rename(uintlen_t var_count,
                     const auto &ordered_dest_src_pair_range) noexcept {
  std::vector<uintlen_t> def_of_ssa = make_index_vector_range(var_count);
  auto dsu_root_of_ssa_def =
      [&](const uintlen_t dest_var) noexcept -> uintlen_t {
    auto is_unreducibles_def_ssa = [&](uintlen_t var) noexcept {
      return var == uintlen_t(-1) || def_of_ssa[var] == uintlen_t(-1) ||
             def_of_ssa[var] == var;
    };

    uintlen_t cur_var = dest_var;
    uintlen_t budget = def_of_ssa.size() + 1;
    while (!is_unreducibles_def_ssa(cur_var)) {
      cur_var = def_of_ssa[cur_var];
      // def cycle  src->(a->b->a)
      if (dest_var == cur_var || !budget)
        MJZ_IS_UNLIKELY { return dest_var; }
      budget--;
    }
    uintlen_t root_var = std::exchange(cur_var, +dest_var);
    while (cur_var != root_var) {
      cur_var = std::exchange(def_of_ssa[cur_var], root_var);
    }
    return root_var;
  };
  std::vector<uintlen_t> ssa_top_of_var = def_of_ssa;
  for (auto &&[dest, src] : ordered_dest_src_pair_range) {
    if (var_count <= dest)
      continue;
    uintlen_t def = src < var_count ? ssa_top_of_var[src] : uintlen_t(-1);
    ssa_top_of_var[dest] = def_of_ssa.size();
    def_of_ssa.push_back(def);
  }
  for (uintlen_t &top : ssa_top_of_var) {
    top = dsu_root_of_ssa_def(top);
    if (var_count <= top)
      top = uintlen_t(-1);
  }
  return ssa_top_of_var;
}

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_ssa_copy_propagate_FILE_
