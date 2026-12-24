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

#ifndef MJZ_SRC_OPT_escape_FILE_
#define MJZ_SRC_OPT_escape_FILE_
#include "../search.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// escape_ns: the copy alias closure + the positional escape scan
// ---------------------------------------------------------------------------
// THE MODEL. copy_src/copy_dst are parallel rows of identity-preserving
// moves (a Copy passes the value through without observing it); seeds is
// the row of vars the closure starts from. args_of_site[s] is site s's
// operand vars in ANY order; arg_safe_of_site[s] is the parallel 0/1 row
// -- 1 marks a position where an alias member may legally appear (the
// handle position of a load, the source of a copy), 0 marks a position
// that OBSERVES the value (an index, a stored value, an arithmetic
// operand, a call argument). A missing flag means unsafe: an escape
// analysis must fail closed.
//
// THE CLOSURE (calculate_copy_closure): the seeds plus every var
// reachable from them through copy edges -- the least fixpoint
// containing the seeds, the same set a graph BFS from the seeds would
// collect ( the banner 's own promise , now the implementation : the
// copy graph rides the NAMED-EDGE face -- the edge ids ARE the copy
// ordinals , { i , src , dst } , junk dropped at the keep face -- and
// the lib 's own BFS collects the closure in O ( V + C ) . the old
// rescan sweep paid a whole copies pass per growth round , a chain
// paid one round per link : O ( C ^ 2 ) for the order-independent
// set the fixpoint promised ) . DIRECTION : the closure walks src ->
// dst only -- the DESCENDANTS of live roots ( the spilled-anywhere
// question ) ; the ancestors-of-loads question ( " where could this
// value have come from " ) is the REVERSED rows ' walk , the caller
// builds it by transposing copy_src / copy_dst before the call .
//
// THE SCAN (scan_position_escapes): does any closure member appear at
// an UNSAFE position of any site? Unsafe positions are exactly the ones
// whose flag is not 1 -- the client's position policy is the whole
// table, which is what makes this the stack-array analysis for ANY
// client (a different backend with different handle positions passes
// different flags, not a different kernel). none_v and junk operands
// are invisible: they are never members of a well-formed closure.

template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<char>
    calculate_copy_closure(const auto &copy_src, const auto &copy_dst,
                           const auto &seeds, uintlen_t n_vars) noexcept {
  std::vector<char> ali(n_vars, 0);
  const uintlen_t n_copies = uintlen_t(copy_src.size());
  const graph_ns::graph_from_sparse_id_edges_t<version_v> copy_graph(
      std::views::iota(uintlen_t(), n_copies) |
          std::views::transform([&](uintlen_t i) noexcept {
            return graph_ns::edge_id_t<version_v>{+i, +uintlen_t(copy_src[i]),
                                                  +uintlen_t(copy_dst[i])};
          }),
      [n_vars](graph_ns::edge_id_t<version_v> edge_id) noexcept {
        // junk ordinals never enter the closure space
        return edge_id.from < n_vars && edge_id.to < n_vars;
      },
      dummy_lambda_t{}, dummy_lambda_t{});
  const uintlen_t n_nodes = copy_graph.graph.node_count();
  std::vector<uintlen_t> level(n_nodes, 0), order(n_nodes, 0), entries{};
  for (const auto &ss : seeds) {
    const uintlen_t v = uintlen_t(ss);
    if (v >= n_vars)
      continue; // junk seed
    ali[v] = 1; // a seed is a member even when no copy ever touches it
    const uintlen_t node = copy_graph.checked_get_index_of(v);
    if (node != none_v)
      entries.push_back(node);
  }
  if (entries.empty())
    return ali;
  std::ignore = graph_ns::calculate_breadth_first_levels_no_parent<version_v>(
      level, order, copy_graph.graph, entries,
      [](uintlen_t, uintlen_t) noexcept {},
      [](graph_ns::edge_id_t<version_v>) noexcept {},
      [](graph_ns::edge_id_t<version_v>) noexcept {});
  for (uintlen_t b = 0; b < n_nodes; ++b)
    if (level[b])
      ali[copy_graph.get_var_of(b)] = 1;
  return ali;
}

MJZ_CX_FN bool scan_position_escapes(const auto &args_of_site,
                                     const auto &arg_safe_of_site,
                                     const auto &alias) noexcept {
  const uintlen_t n_sites = uintlen_t(std::ranges::size(args_of_site));
  const uintlen_t n_vars = uintlen_t(std::ranges::size(alias));
  for (uintlen_t s = 0; s < n_sites; ++s) {
    const auto &args = args_of_site[s];
    const bool row_present = s < uintlen_t(std::ranges::size(arg_safe_of_site));
    const uintlen_t safe_sz =
        row_present ? uintlen_t(std::ranges::size(arg_safe_of_site[s]))
                    : uintlen_t(0);
    uintlen_t j = 0;
    for (const auto &vv : args) {
      const uintlen_t v = uintlen_t(vv);
      const bool is_safe =
          (row_present && j < safe_sz) ? bool(arg_safe_of_site[s][j]) : false;
      if (!is_safe && v < n_vars && alias[v])
        return true; // a closure member observed at an unsafe position
      ++j;
    }
  }
  return false;
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_escape_FILE_
