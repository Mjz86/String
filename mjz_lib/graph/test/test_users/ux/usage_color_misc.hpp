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
#ifndef MJZ_UX_USAGE_COLOR_MISC_FILE_
#define MJZ_UX_USAGE_COLOR_MISC_FILE_

// First-time-user UX drive of:
//   mjz_lib/graph/color.hpp    (greedy / by-order / chordal coloring,
//                               timeline coloring, linear-scan assignment,
//                               interference-graph building)
//   mjz_lib/graph/dot.hpp      (directed_graph_to_dot,
//                               directed_graph_to_dot_styled)
//   mjz_lib/graph/bijective.hpp (original_order_transform,
//                               optimize_transformer_ordering,
//                               make_reorder[_inv]_bijective_transform_indices,
//                               reorder_range_bijective_transform_indices,
//                               reorder_range_bijective_transform_iterators)
//
// Includes are TRUE-RELATIVE from this file's directory
// (mjz_lib/test_users/ux/):  ../../graph/*.hpp  ->  mjz_lib/graph/*.hpp

#include "../../../bijective.hpp"
#include "../../../color.hpp"
#include "../../../dot.hpp"

namespace ux_color_misc_ns {

namespace g = mjz::graph_ns;

// ------------------------------------------------------------------ helpers
struct ux_counter_t {
  unsigned total_{};
  unsigned failed_{};
  void chk(bool ok, const char *what) {
    ++total_;
    if (!ok)
      ++failed_;
    std::printf("[%s] check %u: %s\n", ok ? "PASS" : "FAIL", total_, what);
  }
};

inline bool ux_vec_eq(const std::vector<g::uintlen_t> &got,
                      std::initializer_list<g::uintlen_t> want) {
  if (got.size() != want.size())
    return false;
  size_t i = 0;
  for (auto x : want) {
    if (got[i] != x) {
      return false;
    }
    ++i;
  }
  return true;
}

inline unsigned ux_count(const std::string &s, const char *needle) {
  unsigned n = 0;
  size_t p = 0;
  while ((p = s.find(needle, p)) != std::string::npos) {
    ++n;
    ++p;
  }
  return n;
}

// build a CSR forest from explicit successor rows (make_basic_forest is the
// factory advertised by the csr.hpp part of color.hpp's include chain)
inline g::traversal_result_t<g::version_t{}>
    ux_graph(std::vector<std::vector<g::uintlen_t>> rows) {
  return g::make_basic_forest<g::version_t{}>(rows);
}

// ----------------------------------------------------------------- color.hpp
using bir_t = mjz::basic_index_range_t<g::version_t{}>;

struct ux_lr_t {
  g::uintlen_t source;
  g::uintlen_t i;
  g::uintlen_t n;
};

inline void ux_color_checks(ux_counter_t &c) {
  { // degenerate: empty graph
    auto e = ux_graph({});
    auto [cols, cnt] = g::color_graph_greedy(e);
    c.chk(cols.empty() && cnt == 0,
          "color_graph_greedy(empty graph) -> no colors, color_count 0");
  }
  { // degenerate: lone node
    auto lg = ux_graph({{}});
    auto [cols, cnt] = g::color_graph_greedy(lg);
    c.chk(ux_vec_eq(cols, {0}) && cnt == 1,
          "color_graph_greedy(lone node) -> {0}, color_count 1");
  }
  { // path 0-1-2
    auto p = ux_graph({{1}, {0, 2}, {1}});
    auto [cols, cnt] = g::color_graph_greedy(p);
    c.chk(ux_vec_eq(cols, {0, 1, 0}) && cnt == 2,
          "color_graph_greedy(path 0-1-2) -> {0,1,0}, color_count 2");
  }
  { // degenerate: K4 clique
    auto k = ux_graph({{1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}});
    auto [cols, cnt] = g::color_graph_greedy(k);
    c.chk(ux_vec_eq(cols, {0, 1, 2, 3}) && cnt == 4,
          "color_graph_greedy(K4) -> {0,1,2,3}, color_count 4");
  }
  { // by_order: same path, order {1,0,2} colors the middle node first
    auto p = ux_graph({{1}, {0, 2}, {1}});
    std::vector<g::uintlen_t> order{1, 0, 2};
    auto [cols, cnt] = g::color_graph_greedy_by_order(p, order);
    c.chk(ux_vec_eq(cols, {1, 0, 1}) && cnt == 2,
          "color_graph_greedy_by_order(path, order {1,0,2}) -> {1,0,1}, "
          "color_count 2 (order is honored: middle node colored first)");
  }
  { // chordal coloring of K4 (MCS order)
    auto k = ux_graph({{1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}});
    auto [cols, cnt] = g::color_chordal_graph(k);
    bool all4 = cnt == 4 && cols.size() == 4;
    g::uintlen_t seen[4] = {0, 0, 0, 0};
    for (auto x : cols) {
      if (x >= 4)
        all4 = false;
      else
        seen[x] = 1;
    }
    all4 = all4 && seen[0] && seen[1] && seen[2] && seen[3];
    c.chk(all4, "color_chordal_graph(K4) -> 4 pairwise-distinct colors");
  }
  { // chordal coloring of path
    auto p = ux_graph({{1}, {0, 2}, {1}});
    auto [cols, cnt] = g::color_chordal_graph(p);
    c.chk(ux_vec_eq(cols, {0, 1, 0}) && cnt == 2,
          "color_chordal_graph(path) -> {0,1,0}, color_count 2");
  }
  { // timeline interval coloring: A[0,2) B[1,3) C[2,4)
    std::vector<bir_t> tl{{.i = 0, .n = 2}, {.i = 1, .n = 3}, {.i = 2, .n = 4}};
    auto [cols, cnt] = g::color_timeline(tl);
    c.chk(ux_vec_eq(cols, {0, 1, 0}) && cnt == 2,
          "color_timeline(A[0,2) B[1,3) C[2,4)) -> {0,1,0}, color_count 2");
  }
  { // degenerate: no timelines
    std::vector<bir_t> tl{};
    auto [cols, cnt] = g::color_timeline(tl);
    c.chk(cols.empty() && cnt == 0,
          "color_timeline(empty timelines) -> no colors, count 0");
  }
  { // degenerate: a single empty timeline is marked uncolored (-1)
    std::vector<bir_t> tl{{.i = 5, .n = 0}};
    auto [cols, cnt] = g::color_timeline(tl);
    c.chk(cols.size() == 1 && cols[0] == g::uintlen_t(-1) && cnt == 0,
          "color_timeline(one empty timeline) -> {uintlen_t(-1)}, count 0");
  }
  { // timeline coloring with packed_keys=true on same input
    std::vector<bir_t> tl{{.i = 0, .n = 2}, {.i = 1, .n = 3}, {.i = 2, .n = 4}};
    auto [cols, cnt] = g::color_timeline<g::version_t{}, true>(tl);
    c.chk(ux_vec_eq(cols, {0, 1, 0}) && cnt == 2,
          "color_timeline<packed_keys=true>(same) -> {0,1,0}, count 2");
  }
  { // disjoint timelines share one color
    std::vector<bir_t> tl{{.i = 0, .n = 1}, {.i = 5, .n = 1}};
    auto [cols, cnt] = g::color_timeline(tl);
    c.chk(ux_vec_eq(cols, {0, 0}) && cnt == 1,
          "color_timeline(disjoint A[0,1) B[5,6)) -> {0,0}, count 1");
  }
  { // linear-scan assignment: 3 live ranges, 1 register -> 1 reg + 1 spill
    std::vector<ux_lr_t> lr{{10, 0, 2}, {11, 1, 3}, {12, 2, 4}};
    std::vector<std::string> log;
    auto [regs, spills] = g::assign_locations_linear_scan(
        lr, 1,
        [&](g::uintlen_t, g::uintlen_t, g::uintlen_t src, bool is_reg,
            g::uintlen_t loc) noexcept {
          log.push_back(std::to_string((unsigned long long)src) +
                        (is_reg ? "R" : "S") +
                        std::to_string((unsigned long long)loc));
        });
    bool log_ok = log.size() == 3 && log[0] == "10R0" && log[1] == "11S0" &&
                  log[2] == "12R0";
    c.chk(regs == 1 && spills == 1 && log_ok,
          "assign_locations_linear_scan(3 ranges, 1 reg) -> {1,1}; "
          "A@reg0 B@spill0 C@reg0");
  }
  { // compact linear scan: 0 registers -> everything spills into shared slots
    std::vector<ux_lr_t> lr{{1, 0, 2}, {2, 1, 3}, {3, 5, 7}};
    std::vector<std::string> log;
    auto [regs, spills] = g::assign_locations_linear_scan_compact(
        lr, 0,
        [&](g::uintlen_t, g::uintlen_t, g::uintlen_t src, bool,
            g::uintlen_t loc) noexcept {
          log.push_back(std::to_string((unsigned long long)src) + "S" +
                        std::to_string((unsigned long long)loc));
        });
    bool log_ok = log.size() == 3 && log[0] == "1S0" && log[1] == "2S1" &&
                  log[2] == "3S1";
    c.chk(regs == 0 && spills == 2 && log_ok,
          "assign_locations_linear_scan_compact(3 ranges, 0 regs) -> {0,2}; "
          "A@slot0 B@slot1 C@slot1 (B,C share a spill slot)");
  }
  { // interference graph build + greedy color
    std::vector<bir_t> ivs{
        {.i = 0, .n = 2}, {.i = 1, .n = 3}, {.i = 2, .n = 4}};
    auto interf = g::build_interference_undirected_graph(
        3, [&ivs](g::uintlen_t a, g::uintlen_t b) noexcept {
          return ivs[a].i < ivs[b].i + ivs[b].n &&
                 ivs[b].i < ivs[a].i + ivs[a].n;
        });
    std::vector<std::vector<g::uintlen_t>> rows;
    for (auto row : interf.range()) {
      rows.emplace_back(row.begin(), row.end());
    }
    bool shape = interf.node_count() == 3 && interf.edge_count() == 4 &&
                 ux_vec_eq(rows[0], {1}) && ux_vec_eq(rows[1], {0, 2}) &&
                 ux_vec_eq(rows[2], {1});
    auto [cols, cnt] = g::color_graph_greedy(interf);
    c.chk(shape && ux_vec_eq(cols, {0, 1, 0}) && cnt == 2,
          "build_interference_undirected_graph(A-B,B-C) -> mirror CSR rows "
          "{1},{0,2},{1}; greedy -> {0,1,0}, count 2");
  }
}

// ------------------------------------------------------------------- dot.hpp
// ATTEMPT 5 for turning the returned string type into printable bytes.
// Facts learned via compile-error probing: basic_str_t has .data() and
// .size() members (GCC "did you mean" hints); its nested 'bview' type has
// no begin()/end()/data()/size()/c_str(). So read the string directly.
inline std::string ux_dot_str(auto &&str) {
  const char *p = reinterpret_cast<const char *>(str.data());
  return std::string(p, p + str.size());
}

inline void ux_dot_checks(ux_counter_t &c) {
  { // default face: names are node indices
    auto dg = ux_graph({{1, 2}, {2}, {}});
    std::string s = ux_dot_str(g::directed_graph_to_dot(dg));
    std::printf("---- dot(default) ----\n%s-----------------------\n",
                s.c_str());
    bool ok = std::strstr(s.c_str(), "digraph G") != nullptr &&
              ux_count(s, "->") == 3;
    c.chk(ok, "directed_graph_to_dot(dag 0->1,0->2,1->2) -> 'digraph G', "
              "exactly 3 arrows");
  }
  { // styled face: custom node-name array + graph name
    auto dg = ux_graph({{1, 2}, {2}, {}});
    std::vector<g::uintlen_t> names{10, 11, 12};
    std::string s = ux_dot_str(g::directed_graph_to_dot_styled(
        dg, names, mjz::bstr_ns::static_string_view_t<g::version_t{}>("T")));
    std::printf("---- dot(styled) ----\n%s-----------------------\n",
                s.c_str());
    bool ok = std::strstr(s.c_str(), "digraph T") != nullptr &&
              ux_count(s, "->") == 3 &&
              std::strstr(s.c_str(), "10") != nullptr &&
              std::strstr(s.c_str(), "11") != nullptr &&
              std::strstr(s.c_str(), "12") != nullptr;
    c.chk(ok, "directed_graph_to_dot_styled(names 10/11/12, name T) -> "
              "'digraph T', 3 arrows, custom names appear");
  }
  { // degenerate: empty graph
    auto dg = ux_graph({});
    std::string s = ux_dot_str(g::directed_graph_to_dot(dg));
    bool ok = std::strstr(s.c_str(), "digraph G") != nullptr &&
              ux_count(s, "->") == 0;
    c.chk(ok, "directed_graph_to_dot(empty graph) -> header only, 0 arrows");
  }
}

// ------------------------------------------------------------- bijective.hpp
inline void ux_bijective_checks(ux_counter_t &c) {
  { // inverse of a permutation
    std::vector<g::uintlen_t> p{2, 0, 1};
    auto inv = g::range_bijective_inv(p);
    c.chk(ux_vec_eq(inv, {1, 2, 0}), "range_bijective_inv({2,0,1}) -> {1,2,0}");
  }
  { // -1 entries are skipped by the inverse
    std::vector<g::uintlen_t> p{0, g::uintlen_t(-1), 2};
    auto inv = g::range_bijective_inv(p);
    c.chk(ux_vec_eq(inv, {0, g::uintlen_t(-1), 2}),
          "range_bijective_inv({0,-1,2}) -> {0,-1,2} (holes stay holes)");
  }
  { // original_order_transform: element x maps to range[x]
    std::vector<g::uintlen_t> p{1, 2, 0};
    auto v = std::views::iota(g::uintlen_t{0}, g::uintlen_t{3}) |
             g::original_order_transform(p);
    std::vector<g::uintlen_t> out;
    for (auto x : v) {
      out.push_back(x);
    }
    c.chk(ux_vec_eq(out, {1, 2, 0}),
          "original_order_transform({1,2,0}) piped over iota -> {1,2,0} "
          "(old indices in new order)");
  }
  { // order indices by a transformer/key
    g::uintlen_t keys[3] = {30, 10, 20};
    auto ord = g::optimize_transformer_ordering(
        3, [&keys](g::uintlen_t i) noexcept { return keys[i]; });
    c.chk(ux_vec_eq(ord, {1, 2, 0}),
          "optimize_transformer_ordering(keys 30,10,20) -> {1,2,0}");
  }
  { // gather-reorder: out[i] = data[map[i]]
    std::vector<g::uintlen_t> p{2, 0, 1};
    std::vector<char> data{'a', 'b', 'c'};
    auto out = g::make_reorder_bijective_transform_indices(p, data.begin());
    c.chk(std::string(out.begin(), out.end()) == "cab",
          "make_reorder_bijective_transform_indices({2,0,1}, \"abc\") -> "
          "\"cab\"");
  }
  { // inverse-reorder and roundtrip
    std::vector<g::uintlen_t> p{2, 0, 1};
    std::vector<char> data{'a', 'b', 'c'};
    auto fwd = g::make_reorder_bijective_transform_indices(p, data.begin());
    auto back = g::make_reorder_inv_bijective_transform_indices(p, fwd.begin());
    auto direct =
        g::make_reorder_inv_bijective_transform_indices(p, data.begin());
    c.chk(std::string(direct.begin(), direct.end()) == "bca" &&
              std::string(back.begin(), back.end()) == "abc",
          "make_reorder_inv_bijective_transform_indices({2,0,1}, \"abc\") -> "
          "\"bca\"; applying both round-trips to \"abc\"");
  }
  { // in-place reorder: data reordered, map CONSUMED to identity
    std::vector<g::uintlen_t> p{2, 0, 1};
    std::vector<char> data{'a', 'b', 'c'};
    g::reorder_range_bijective_transform_indices(p, data.begin());
    c.chk(std::string(data.begin(), data.end()) == "cab" &&
              ux_vec_eq(p, {0, 1, 2}),
          "reorder_range_bijective_transform_indices({2,0,1}, \"abc\") -> "
          "data \"cab\", map rewritten to identity {0,1,2}");
  }
  { // in-place reorder driven by iterators
    std::vector<char> data{'a', 'b', 'c'};
    auto b = data.begin();
    std::vector<std::vector<char>::iterator> p{b + 2, b + 0, b + 1};
    g::reorder_range_bijective_transform_iterators(p, b);
    bool map_identity = p[0] == b + 0 && p[1] == b + 1 && p[2] == b + 2;
    c.chk(std::string(data.begin(), data.end()) == "cab" && map_identity,
          "reorder_range_bijective_transform_iterators({it2,it0,it1}) -> "
          "data \"cab\", map becomes identity iterators");
  }
}

// ------------------------------------------------------------------- entry
inline int ux_color_misc() {
  ux_counter_t c;
  ux_color_checks(c);
  ux_dot_checks(c);
  ux_bijective_checks(c);
  std::printf("ux_color_misc: %u/%u checks passed, %u failed\n",
              c.total_ - c.failed_, c.total_, c.failed_);
  return int(c.failed_);
}

} // namespace ux_color_misc_ns

#endif // MJZ_UX_USAGE_COLOR_MISC_FILE_
