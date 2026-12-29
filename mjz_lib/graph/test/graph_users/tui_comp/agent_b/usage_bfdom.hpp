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
#ifndef MJZ_SRC_TUI_COMP_agent_b_bfdom_FILE_
#define MJZ_SRC_TUI_COMP_agent_b_bfdom_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/formatting/range_formatters.hpp"
#include "../../../../csr.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../search_breadth_first.hpp"
#include "../../../../search_depth_first.hpp"
#include "agent_b_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace bfdom_ns {
using namespace mjz::bstr_ns::format_ns;
using namespace mjz::bstr_ns::format_ns::fmt_litteral_ns;

inline constexpr uintlen_t bfdom_frames_v = 10;
inline constexpr const char *bfdom_src_v = "++[>++[>+<-]<-]";
inline constexpr const char *bfdom_echo_src_v = ",[.,]";
inline constexpr uintlen_t bfdom_tape_cells_v = 64;
inline constexpr uintlen_t bfdom_step_cap_v = 200000;

inline void tui_bfdom_frame(uintlen_t frame, std::string &out);

inline mjz::bstr_ns::dynamic_string_view_t<mjz::version_t{}>
    bfdom_dview(const std::string &s) noexcept {
  return {s.data(), s.length()};
}
template <class S> inline std::string bfdom_to_std(const S &s) {
  return std::string(s.data(), s.length());
}
struct bfdom_block_t {
  std::string ops{};
  bool is_header{};
  uintlen_t next_body{};
  uintlen_t next_exit{};
  bool has_back{};
  uintlen_t jump_back{};
};
struct bfdom_cfg_t {
  std::vector<bfdom_block_t> blocks{};
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<uintlen_t> back_blocks{};
  uintlen_t bracket_count{};
};
inline bfdom_cfg_t bfdom_compile(const char *src) {
  bfdom_cfg_t cfg{};
  auto &blocks = cfg.blocks;
  blocks.push_back({});
  std::vector<uintlen_t> stack{};
  for (const char *p = src; *p; ++p) {
    const uintlen_t cur = uintlen_t(blocks.size() - 1);
    const char c = *p;
    switch (c) {
    case '+':
    case '-':
    case '<':
    case '>':
    case '.':
    case ',':
      blocks[cur].ops.push_back(c);
      break;
    case '[': {
      const uintlen_t test = uintlen_t(blocks.size());
      blocks[cur].jump_back = test; // plain fallthrough to the test block
      blocks.push_back({});         // the loop test block
      blocks.back().is_header = true;
      blocks.back().next_body = uintlen_t(blocks.size());
      blocks.back().jump_back = uintlen_t(-1);
      stack.push_back(test);
      blocks.push_back({}); // the loop body block
      ++cfg.bracket_count;
      break;
    }
    case ']': {
      if (stack.empty())
        break;
      const uintlen_t test = stack.back();
      stack.pop_back();
      blocks[cur].has_back = true;
      blocks[cur].jump_back = test;
      blocks[test].next_exit = uintlen_t(blocks.size());
      blocks.push_back({}); // the loop exit block
      break;
    }
    default:
      break;
    }
  }
  while (!stack.empty()) {
    blocks[stack.back()].next_exit = uintlen_t(blocks.size() - 1);
    stack.pop_back();
  }
  blocks.back().jump_back = uintlen_t(-1); // the trailing block is the halt
  cfg.rows.resize(blocks.size());
  for (uintlen_t b = 0; b < blocks.size(); ++b) {
    if (blocks[b].is_header) {
      cfg.rows[b].push_back(blocks[b].next_body);
      cfg.rows[b].push_back(blocks[b].next_exit);
    } else if (blocks[b].has_back) {
      cfg.rows[b].push_back(blocks[b].jump_back);
      cfg.back_blocks.push_back(b);
    } else if (blocks[b].jump_back != uintlen_t(-1)) {
      cfg.rows[b].push_back(blocks[b].jump_back);
    }
  }
  return cfg;
}
struct bfdom_run_t {
  std::vector<uintlen_t> trace{};
  std::vector<std::array<uint8_t, 8>> tape_at_entry{};
  std::vector<uintlen_t> ptr_at_entry{};
  std::vector<uint8_t> tape{};
  std::string out{};
  uintlen_t steps{};
  bool capped{};
};
inline void bfdom_step_op(char c, uintlen_t &ptr, std::vector<uint8_t> &tape,
                          const std::string &input, uintlen_t &in,
                          bool &printed) {
  printed = false;
  switch (c) {
  case '+':
    tape[ptr] = uint8_t(tape[ptr] + 1);
    break;
  case '-':
    tape[ptr] = uint8_t(tape[ptr] - 1);
    break;
  case '>':
    ptr = (ptr + 1) % bfdom_tape_cells_v;
    break;
  case '<':
    ptr = (ptr + bfdom_tape_cells_v - 1) % bfdom_tape_cells_v;
    break;
  case '.':
    printed = true;
    break;
  case ',':
    tape[ptr] = in < input.size() ? uint8_t(input[in++]) : uint8_t(0);
    break;
  default:
    break;
  }
}
inline bfdom_run_t bfdom_run_blocks(const bfdom_cfg_t &cfg,
                                    const std::string &input) {
  bfdom_run_t run{};
  run.tape.assign(bfdom_tape_cells_v, 0);
  uintlen_t ptr = 0, in = 0, pc = 0;
  while (true) {
    if (run.trace.size() > 40000) {
      run.capped = true;
      break;
    }
    run.trace.push_back(pc);
    std::array<uint8_t, 8> snap{};
    for (uintlen_t k = 0; k < 8; ++k)
      snap[k] = run.tape[k];
    run.tape_at_entry.push_back(snap);
    run.ptr_at_entry.push_back(ptr);
    const bfdom_block_t &b = cfg.blocks[pc];
    bool printed = false;
    for (char c : b.ops) {
      bfdom_step_op(c, ptr, run.tape, input, in, printed);
      if (printed)
        run.out.push_back(char(run.tape[ptr]));
      if (++run.steps > bfdom_step_cap_v) {
        run.capped = true;
        return run;
      }
    }
    if (b.is_header)
      pc = run.tape[ptr] ? b.next_body : b.next_exit;
    else
      pc = b.jump_back;
    if (pc == uintlen_t(-1))
      break;
  }
  return run;
}
inline bfdom_run_t bfdom_run_chars(const char *src, const std::string &input) {
  bfdom_run_t run{};
  run.tape.assign(bfdom_tape_cells_v, 0);
  uintlen_t ptr = 0, in = 0, pc = 0;
  uintlen_t spins = 0;
  bool printed = false;
  while (src[pc]) {
    if (++spins > 4000000) {
      run.capped = true;
      break;
    }
    const char c = src[pc];
    if (c == '[') {
      if (!run.tape[ptr]) {
        uintlen_t depth = 1;
        while (src[pc] && depth != 0) {
          ++pc;
          if (src[pc] == '[')
            ++depth;
          else if (src[pc] == ']')
            --depth;
        }
      }
      ++pc;
      continue;
    }
    if (c == ']') {
      if (run.tape[ptr]) {
        uintlen_t depth = 1;
        while (pc > 0 && depth != 0) {
          --pc;
          if (src[pc] == '[')
            --depth;
          else if (src[pc] == ']')
            ++depth;
        }
      }
      ++pc;
      continue;
    }
    bfdom_step_op(c, ptr, run.tape, input, in, printed);
    if (printed)
      run.out.push_back(char(run.tape[ptr]));
    ++run.steps;
    if (run.steps > bfdom_step_cap_v) {
      run.capped = true;
      break;
    }
    ++pc;
  }
  return run;
}
struct bfdom_walk_t {
  traversal_result_t<> g{};
  traversal_result_t<> preds{};
  std::vector<uintlen_t> idoms{};
  std::vector<uintlen_t> pdoms{};
  traversal_result_t<> dom_forest{};
  std::vector<uintlen_t> level{}, order{}, parent{}, dfs_begin{}, dfs_end{},
      dfs_parent{};
  uintlen_t max_level{}, visited{}, timer{};
  std::vector<uintlen_t> bfs_tree_edges{}, bfs_visited_edges{};
  std::vector<uintlen_t> dfs_tree_edges{}, dfs_back_edges{}, dfs_cross_edges{},
      dfs_forward_edges{};
};
inline bfdom_walk_t bfdom_analyze(const bfdom_cfg_t &cfg) {
  bfdom_walk_t w{};
  w.g = make_basic_forest(cfg.rows);
  w.preds = w.g.make_inv();
  w.idoms = calculate_dominators_from_entry(uintlen_t(0), w.g, w.preds);
  uintlen_t halt = uintlen_t(-1);
  for (uintlen_t b = 0; b < w.g.node_count(); ++b)
    if (w.g.get_row_of(b).empty())
      halt = b;
  if (halt != uintlen_t(-1))
    w.pdoms = calculate_post_dominators_from_exit(halt, w.g, w.preds);
  w.dom_forest = make_dominator_forest_given_dominators(w.idoms);
  w.level.assign(w.g.node_count(), 0);
  w.order.assign(w.g.node_count(), 0);
  w.parent.assign(w.g.node_count(), 0);
  std::vector<uintlen_t> seeds{0};
  const pair_t<uintlen_t, uintlen_t> bfs =
      calculate_breadth_first_levels_and_parent(
          std::span(w.level), std::span(w.order), std::span(w.parent), w.g,
          std::span(seeds), [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
          [&](edge_id_t<> e) noexcept { w.bfs_tree_edges.push_back(e.index); },
          [&](edge_id_t<> e) noexcept {
            w.bfs_visited_edges.push_back(e.index);
          });
  w.max_level = bfs.first;
  w.visited = bfs.second;
  w.dfs_begin.assign(w.g.node_count(), 0);
  w.dfs_end.assign(w.g.node_count(), 0);
  w.dfs_parent.assign(w.g.node_count(), 0);
  std::vector<uintlen_t> visit_order(w.g.node_count());
  for (uintlen_t i = 0; i < w.g.node_count(); ++i)
    visit_order[i] = i;
  w.timer = calculate_depth_first_intervals(
      std::span(w.dfs_begin), std::span(w.dfs_end), std::span(w.dfs_parent),
      w.g, std::span(visit_order),
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [&](edge_id_t<> e) noexcept { w.dfs_tree_edges.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { w.dfs_back_edges.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { w.dfs_cross_edges.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { w.dfs_forward_edges.push_back(e.index); },
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
  return w;
}
inline std::vector<uintlen_t> bfdom_brute_idoms(const traversal_result_t<> &g) {
  const uintlen_t n = g.node_count();
  std::vector<uintlen_t> idom(n, uintlen_t(-1));
  std::vector<char> reach(n, 0);
  std::vector<uintlen_t> q{0};
  reach[0] = 1;
  for (uintlen_t qi = 0; qi < q.size(); ++qi)
    for (uintlen_t v : g.get_row_of(q[qi]))
      if (!reach[v]) {
        reach[v] = 1;
        q.push_back(v);
      }
  if (n == 0 || !reach[0])
    return idom;
  std::vector<std::vector<char>> dom(n, std::vector<char>(n, 0));
  for (uintlen_t v = 0; v < n; ++v)
    if (reach[v])
      for (uintlen_t u = 0; u < n; ++u)
        dom[v][u] = reach[u];
  dom[0].assign(n, 0);
  dom[0][0] = 1;
  const traversal_result_t<> preds = g.make_inv();
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t v = 1; v < n; ++v) {
      if (!reach[v])
        continue;
      std::vector<char> next(dom[v]);
      bool first = true;
      for (uintlen_t p : preds.get_row_of(v)) {
        if (!reach[p])
          continue;
        if (first) {
          next = dom[p];
          first = false;
        } else {
          for (uintlen_t u = 0; u < n; ++u)
            next[u] &= dom[p][u];
        }
      }
      next[v] = 1;
      if (next != dom[v]) {
        dom[v] = next;
        changed = true;
      }
    }
  }
  idom[0] = 0;
  for (uintlen_t v = 1; v < n; ++v) {
    if (!reach[v])
      continue;
    uintlen_t best = uintlen_t(-1), best_size = 0;
    for (uintlen_t d = 0; d < n; ++d) {
      if (d == v || !dom[v][d])
        continue;
      uintlen_t size = 0;
      for (uintlen_t u = 0; u < n; ++u)
        size += uintlen_t(uint8_t(dom[d][u]));
      if (size >= best_size) {
        best_size = size;
        best = d;
      }
    }
    idom[v] = best;
  }
  return idom;
}
inline std::vector<uintlen_t>
bfdom_brute_levels(const traversal_result_t<> &g) {
  const uintlen_t n = g.node_count();
  std::vector<uintlen_t> dist(n, 0);
  std::vector<uintlen_t> q{0};
  dist[0] = 1;
  for (uintlen_t qi = 0; qi < q.size(); ++qi)
    for (uintlen_t v : g.get_row_of(q[qi]))
      if (!dist[v]) {
        dist[v] = dist[q[qi]] + 1;
        q.push_back(v);
      }
  return dist;
}
struct bfdom_pipeline_t {
  bfdom_cfg_t cfg{};
  bfdom_walk_t walk{};
  bfdom_run_t run{};
};
inline bfdom_pipeline_t bfdom_pipeline(const char *src) {
  bfdom_pipeline_t all{};
  all.cfg = bfdom_compile(src);
  all.walk = bfdom_analyze(all.cfg);
  all.run = bfdom_run_blocks(all.cfg, std::string{});
  return all;
}
struct bfdom_counts_t {
  uintlen_t checks{}, fails{};
  void add(bool ok) {
    ++checks;
    if (!ok)
      ++fails;
  }
};
inline void bfdom_fuzz(bfdom_counts_t &c) {
  uint64_t lcg = agent_b_seed_v;
  static const char ops[4] = {'+', '-', '<', '>'};
  for (uintlen_t round = 0; round < 150; ++round) {
    std::string prog{};
    std::string input{};
    uintlen_t depth = 0;
    const uintlen_t len = 4 + (agent_b_lcg(lcg) % 20);
    for (uintlen_t t = 0; t < len; ++t) {
      const uint64_t r = agent_b_lcg(lcg) % 8;
      if (r < 4)
        prog.push_back(ops[r]);
      else if (r == 4)
        prog.push_back('.');
      else if (r == 5) {
        input.push_back(char('a' + agent_b_lcg(lcg) % 26));
        prog.push_back(',');
      } else if (r == 6) {
        if (depth < 3) {
          prog.push_back('[');
          ++depth;
        }
      } else if (depth > 0) {
        prog.push_back(']');
        --depth;
      }
    }
    while (depth > 0) {
      prog.push_back(']');
      --depth;
    }
    const bfdom_cfg_t cfg = bfdom_compile(prog.c_str());
    const bfdom_walk_t walk = bfdom_analyze(cfg);
    const uintlen_t n = walk.g.node_count();
    c.add(walk.g.is_graph());
    c.add(walk.g.edge_count() ==
          walk.dfs_tree_edges.size() + walk.dfs_back_edges.size() +
              walk.dfs_cross_edges.size() + walk.dfs_forward_edges.size());
    std::vector<uintlen_t> lib_back_froms{};
    for (uintlen_t e : walk.dfs_back_edges)
      lib_back_froms.push_back(walk.g.get_edge_from(e));
    c.add(lib_back_froms == cfg.back_blocks);
    const std::vector<uintlen_t> oracle_idoms = bfdom_brute_idoms(walk.g);
    for (uintlen_t v = 0; v < n; ++v)
      c.add(oracle_idoms[v] == walk.idoms[v]);
    const std::vector<uintlen_t> oracle_levels = bfdom_brute_levels(walk.g);
    for (uintlen_t v = 0; v < n; ++v)
      c.add(oracle_levels[v] == walk.level[v]);
    const bfdom_run_t by_blocks = bfdom_run_blocks(cfg, input);
    if (!by_blocks.capped) {
      const bfdom_run_t by_chars = bfdom_run_chars(prog.c_str(), input);
      if (!by_chars.capped) {
        c.add(by_blocks.tape == by_chars.tape);
        c.add(by_blocks.out == by_chars.out);
        c.add(by_blocks.steps == by_chars.steps);
      }
    }
  }
}
inline int run_bfdom() {
  agent_b_factlog_t log{"bfdom"};
  const bfdom_pipeline_t p1 = bfdom_pipeline(bfdom_src_v);
  const bfdom_cfg_t echo_cfg = bfdom_compile(bfdom_echo_src_v);
  const bfdom_walk_t echo = bfdom_analyze(echo_cfg);
  uintlen_t counts[8] = {};
  for (const char *p = bfdom_src_v; *p; ++p)
    for (uintlen_t k = 0; k < 8; ++k)
      if (*p == "+-><[],."[k])
        ++counts[k];
  log.fact("source '++[>++[>+<-]<-]': 15 chars, '['x2, ']'x2",
           std::string(bfdom_src_v).size() == 15 && counts[4] == 2 &&
               counts[5] == 2);
  log.fact("token census '+'x5 '-'x2 '>'x2 '<'x2 (hand count)",
           counts[0] == 5 && counts[1] == 2 && counts[2] == 2 &&
               counts[3] == 2);
  log.fact("frontend lowers it to 7 basic blocks and 8 CFG edges",
           p1.cfg.blocks.size() == 7 && p1.walk.g.edge_count() == 8);
  log.fact("ops split b0='++' b2='>++' b4='>+<-' b5='<-', tests empty",
           p1.cfg.blocks[0].ops == "++" && p1.cfg.blocks[1].ops.empty() &&
               p1.cfg.blocks[2].ops == ">++" && p1.cfg.blocks[3].ops.empty() &&
               p1.cfg.blocks[4].ops == ">+<-" && p1.cfg.blocks[5].ops == "<-" &&
               p1.cfg.blocks[6].ops.empty());
  log.fact("blocks 1,3 are the loop test blocks; 4,5 close with ']'",
           p1.cfg.blocks[1].is_header && p1.cfg.blocks[3].is_header &&
               p1.cfg.blocks[4].has_back && p1.cfg.blocks[5].has_back);
  log.fact("tests branch body/exit 2/6 and 4/5",
           p1.cfg.blocks[1].next_body == 2 && p1.cfg.blocks[1].next_exit == 6 &&
               p1.cfg.blocks[3].next_body == 4 &&
               p1.cfg.blocks[3].next_exit == 5);
  log.fact("']' blocks jump back to tests 3 and 1",
           p1.cfg.blocks[4].jump_back == 3 && p1.cfg.blocks[5].jump_back == 1);
  log.fact("the compiled CSR rows answer is_graph() (no junk targets)",
           p1.walk.g.is_graph());
  log.fact("BFS from block 0 reaches all 7 blocks, none unreachable",
           p1.walk.visited == 7);
  log.fact("BFS levels: entry 1, tests 2/4, bodies 3/5, exits 3/5",
           p1.walk.level[0] == 1 && p1.walk.level[1] == 2 &&
               p1.walk.level[2] == 3 && p1.walk.level[3] == 4 &&
               p1.walk.level[4] == 5 && p1.walk.level[5] == 5 &&
               p1.walk.level[6] == 3);
  log.fact("BFS max level is 5", p1.walk.max_level == 5);
  log.fact("BFS builds 6 tree arcs and sees 2 already-visited arcs",
           p1.walk.bfs_tree_edges.size() == 6 &&
               p1.walk.bfs_visited_edges.size() == 2);
  log.fact("DFS stamps 2n = 14 interval slots", p1.walk.timer == 14);
  log.fact("DFS intervals: b0 [1,14], b6 [11,12], b4 [5,6]",
           p1.walk.dfs_begin[0] == 1 && p1.walk.dfs_end[0] == 14 &&
               p1.walk.dfs_begin[6] == 11 && p1.walk.dfs_end[6] == 12 &&
               p1.walk.dfs_begin[4] == 5 && p1.walk.dfs_end[4] == 6);
  log.fact("DFS classifies 6 tree / 2 back / 0 cross / 0 forward edges",
           p1.walk.dfs_tree_edges.size() == 6 &&
               p1.walk.dfs_back_edges.size() == 2 &&
               p1.walk.dfs_cross_edges.size() == 0 &&
               p1.walk.dfs_forward_edges.size() == 0);
  log.fact(
      "the DFS back-edge rows are exactly the two ']' arcs",
      p1.walk.dfs_back_edges == std::vector<uintlen_t>{6, 7} &&
          p1.walk.g.get_edge_from(6) == 4 && p1.walk.g.get_edge_to(6) == 3 &&
          p1.walk.g.get_edge_from(7) == 5 && p1.walk.g.get_edge_to(7) == 1);
  log.fact("immediate dominators are [0,0,1,2,3,3,1] (hand derived)",
           p1.walk.idoms == std::vector<uintlen_t>{0, 0, 1, 2, 3, 3, 1});
  log.fact("post-dominators are [1,6,3,5,3,1,6]: escapes funnel into b6",
           p1.walk.pdoms == std::vector<uintlen_t>{1, 6, 3, 5, 3, 1, 6});
  {
    const auto rows = p1.walk.dom_forest.range();
    log.fact("dom tree: b0->{1}, b1->{2,6}, b2->{3}, b3->{4,5}, rest empty",
             rows[0].size() == 1 && rows[0][0] == 1 && rows[1].size() == 2 &&
                 rows[1][0] == 2 && rows[1][1] == 6 && rows[2].size() == 1 &&
                 rows[2][0] == 3 && rows[3].size() == 2 && rows[3][0] == 4 &&
                 rows[3][1] == 5 && rows[4].empty() && rows[5].empty() &&
                 rows[6].empty());
  }
  log.fact("trace runs 19 block entries and halts at b6",
           p1.run.trace.size() == 19 && p1.run.trace.back() == 6);
  log.fact("trace is b0 b1 b2 b3 b4 b3 b4 b3 b5 b1 b2 b3 b4 b3 b4 b3 b5 b1 b6",
           p1.run.trace == std::vector<uintlen_t>{0, 1, 2, 3, 4, 3, 4, 3, 5, 1,
                                                  2, 3, 4, 3, 4, 3, 5, 1, 6});
  log.fact("final tape: cell2=4, cells 0 and 1 back at 0",
           p1.run.tape[0] == 0 && p1.run.tape[1] == 0 && p1.run.tape[2] == 4);
  log.fact("char-level interpreter matches the block-level one exactly", [&] {
    const bfdom_run_t by_chars = bfdom_run_chars(bfdom_src_v, std::string{});
    return by_chars.tape == p1.run.tape && by_chars.steps == p1.run.steps &&
           by_chars.out == p1.run.out && !by_chars.capped;
  }());
  log.fact("echo ',[.,]' compiles to 4 blocks / 4 edges",
           echo.g.node_count() == 4 && echo.g.edge_count() == 4);
  log.fact("echo ']' closes the loop with the b2->b1 back edge",
           echo.dfs_back_edges.size() == 1 &&
               echo.g.get_edge_from(echo.dfs_back_edges[0]) == 2 &&
               echo.g.get_edge_to(echo.dfs_back_edges[0]) == 1);
  log.fact("echo dominators are [0,0,1,1]: the exit is the test's child",
           echo.idoms == std::vector<uintlen_t>{0, 0, 1, 1});
  log.fact("echo DFS: 3 tree / 1 back / 0 cross / 0 forward",
           echo.dfs_tree_edges.size() == 3 && echo.dfs_back_edges.size() == 1 &&
               echo.dfs_cross_edges.size() == 0 &&
               echo.dfs_forward_edges.size() == 0);
  {
    const bfdom_run_t echo_b = bfdom_run_blocks(echo_cfg, "ab");
    const bfdom_run_t echo_c = bfdom_run_chars(bfdom_echo_src_v, "ab");
    log.fact("echo on input 'ab' prints 'ab' via both interpreters",
             echo_b.out == "ab" && echo_c.out == "ab" &&
                 echo_b.steps == echo_c.steps && echo_b.steps == 5);
  }
  {
    const auto rows =
        make_basic_forest(std::vector<std::vector<uintlen_t>>{{1}, {}, {}});
    uintlen_t unreach = for_each_unreachable_block(
        rows, std::vector<uintlen_t>{0}, [](uintlen_t) noexcept { return; });
    log.fact("unreachable scan finds the 1 stranded block of a 3-node CFG",
             unreach == 1);
  }
  std::string frame{};
  bool frames_ok = true;
  for (uintlen_t f = 0; f <= bfdom_frames_v; ++f) {
    tui_bfdom_frame(f, frame);
    frames_ok = frames_ok && agent_b_csi_clean(frame);
  }
  log.fact("all TUI frames render CSI-clean at 24 lines x 80 columns",
           frames_ok);
  bfdom_counts_t fuzz{};
  bfdom_fuzz(fuzz);
  agent_b_fuzz_report("bfdom", fuzz.checks, fuzz.fails);
  const bool ok = log.finish() && fuzz.fails == 0;
  return ok ? 0 : 1;
}
inline std::string bfdom_edge_str(const bfdom_walk_t &w, uintlen_t e) {
  return bfdom_to_std(
      format("{}->{}"_fmt, w.g.get_edge_from(e), w.g.get_edge_to(e)));
}
inline std::string bfdom_tape_str(const bfdom_run_t &run, uintlen_t step) {
  std::vector<uintlen_t> cells{};
  for (uintlen_t k = 0; k < 8; ++k)
    cells.push_back(run.tape_at_entry[step][k]);
  return bfdom_to_std(format("{}"_fmt, std::span<const uintlen_t>(cells)));
}
inline void tui_bfdom_frame(uintlen_t frame, std::string &out) {
  if (frame >= bfdom_frames_v)
    frame = bfdom_frames_v - 1;
  const bfdom_pipeline_t p1 = bfdom_pipeline(bfdom_src_v);
  std::vector<std::string> lines{};
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  lines.push_back(bfdom_to_std(format(
      " bfdom  [ frame {:>2} / {:>2} ]  brainfuck frontend -> CFG -> dominance -> trace"_fmt,
      frame + 1, bfdom_frames_v)));
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  if (frame == 0) {
    uintlen_t counts[8] = {};
    for (const char *p = bfdom_src_v; *p; ++p)
      for (uintlen_t k = 0; k < 8; ++k)
        if (*p == "+-><[],."[k])
          ++counts[k];
    lines.push_back(bfdom_to_std(
        format(" source   : {}"_fmt, bfdom_dview(std::string(bfdom_src_v)))));
    lines.push_back(bfdom_to_std(format(
        " lexer    : {} chars -> '+'x{} '-'x{} '>'x{} '<'x{} '['x{} ']'x{}"_fmt,
        std::string(bfdom_src_v).size(), counts[0], counts[1], counts[2],
        counts[3], counts[4], counts[5])));
    lines.push_back("");
    lines.push_back(" the parser walks the string with a loop-header stack:");
    lines.push_back(
        "   '[' ends a block and mints a TEST block (2-way branch)");
    lines.push_back("   ']' ends a block and jumps back to that test block");
    lines.push_back("");
    lines.push_back(" token census row (a byte_str-formatted span):");
    lines.push_back(bfdom_to_std(
        format("   {}"_fmt, std::span<const uintlen_t>{counts, 8})));
    lines.push_back("");
    lines.push_back(
        bfdom_to_std(format(" blocks   : {}     edges : {}"_fmt,
                            p1.cfg.blocks.size(), p1.walk.g.edge_count())));
    lines.push_back(" next: the disassembly of every block");
  } else if (frame == 1) {
    lines.push_back(" disassembly (block | ops | terminator):");
    for (uintlen_t b = 0; b < p1.cfg.blocks.size(); ++b) {
      const bfdom_block_t &blk = p1.cfg.blocks[b];
      std::string term;
      if (blk.is_header)
        term = bfdom_to_std(format("'[' test -> body b{} / exit b{}"_fmt,
                                   blk.next_body, blk.next_exit));
      else if (blk.has_back)
        term =
            bfdom_to_std(format("']' -> back to test b{}"_fmt, blk.jump_back));
      else if (blk.jump_back != uintlen_t(-1))
        term = bfdom_to_std(format("fallthrough -> b{}"_fmt, blk.jump_back));
      else
        term = "halt (no successors)";
      lines.push_back(bfdom_to_std(
          format("  b{} | ops {:<6} | {}"_fmt, b,
                 bfdom_dview(blk.ops.empty() ? std::string("-") : blk.ops),
                 bfdom_dview(term))));
    }
    lines.push_back("");
    lines.push_back(" CFG edge list (flat CSR ids):");
    const auto edge_rows = p1.walk.g.edge_range();
    for (uintlen_t b = 0; b < p1.walk.g.node_count(); ++b)
      for (auto e : edge_rows[b])
        lines.push_back(bfdom_to_std(
            format("   edge {}  {}->{}"_fmt, e.index, e.from, e.to)));
    lines.push_back(" next: breadth-first layering of the CFG");
  } else if (frame == 2) {
    lines.push_back(" breadth-first layers from entry b0 (levels 1-based):");
    for (uintlen_t lvl = 1; lvl <= p1.walk.max_level; ++lvl) {
      std::vector<uintlen_t> members{};
      for (uintlen_t b = 0; b < p1.walk.g.node_count(); ++b)
        if (p1.walk.level[b] == lvl)
          members.push_back(b);
      lines.push_back(bfdom_to_std(format(
          "  level {} : {}"_fmt, lvl, std::span<const uintlen_t>(members))));
    }
    lines.push_back("");
    lines.push_back(" per-block BFS table:");
    for (uintlen_t b = 0; b < p1.walk.g.node_count(); ++b) {
      const bool is_root = p1.walk.parent[b] == uintlen_t(-1);
      lines.push_back(bfdom_to_std(
          format("  b{}   level {}   bfs_parent {}"_fmt, b, p1.walk.level[b],
                 is_root ? bfdom_dview(std::string{"root"})
                         : bfdom_dview(bfdom_to_std(
                               format("{}"_fmt, p1.walk.parent[b]))))));
    }
    lines.push_back("");
    lines.push_back(bfdom_to_std(format(
        " visited {} of {} blocks; {} tree + {} non-tree arcs"_fmt,
        p1.walk.visited, p1.walk.g.node_count(), p1.walk.bfs_tree_edges.size(),
        p1.walk.bfs_visited_edges.size())));
    lines.push_back(" next: depth-first intervals and edge classes");
  } else if (frame == 3) {
    lines.push_back(" depth-first intervals (begin..end, timer ++ from 1):");
    for (uintlen_t b = 0; b < p1.walk.g.node_count(); ++b)
      lines.push_back(bfdom_to_std(format(
          "  b{}   [{}..{}]   dfs_parent {}"_fmt, b, p1.walk.dfs_begin[b],
          p1.walk.dfs_end[b], p1.walk.dfs_parent[b])));
    lines.push_back("");
    lines.push_back(bfdom_to_std(format(
        " classes: tree {} back {} cross {} forward {}"_fmt,
        p1.walk.dfs_tree_edges.size(), p1.walk.dfs_back_edges.size(),
        p1.walk.dfs_cross_edges.size(), p1.walk.dfs_forward_edges.size())));
    for (uintlen_t e : p1.walk.dfs_back_edges)
      lines.push_back("   back  edge " + bfdom_edge_str(p1.walk, e) +
                      "  (a loop closure)");
    for (uintlen_t e : p1.walk.dfs_tree_edges)
      lines.push_back("   tree  edge " + bfdom_edge_str(p1.walk, e));
    lines.push_back("");
    lines.push_back(" the 2 back edges are exactly the two ']' jumps --");
    lines.push_back(" the DFS classifier proves both loops are reducible.");
    lines.push_back(" next: dominators");
  } else if (frame == 4) {
    lines.push_back(" immediate dominators (Lengauer-Tarjan):");
    lines.push_back(bfdom_to_std(format(
        "  idom row: {}"_fmt, std::span<const uintlen_t>(p1.walk.idoms))));
    lines.push_back("");
    lines.push_back(" dominator tree (per-block children rows):");
    const auto rows = p1.walk.dom_forest.range();
    for (uintlen_t b = 0; b < p1.walk.dom_forest.node_count(); ++b) {
      std::vector<uintlen_t> kids{};
      for (uintlen_t k : rows[b])
        kids.push_back(k);
      lines.push_back(bfdom_to_std(format("  dom_kids[b{}] = {}"_fmt, b,
                                          std::span<const uintlen_t>(kids))));
    }
    lines.push_back("");
    lines.push_back(" b4 and b5 only run inside b3's body; b6 only after");
    lines.push_back(" both loops closed -- that is dominance, the compiler's");
    lines.push_back(" contract for where a value is guaranteed available.");
    lines.push_back(" next: post-dominators (the same question backwards)");
  } else if (frame == 5) {
    lines.push_back(" post-dominators from the halt block b6:");
    lines.push_back(bfdom_to_std(format(
        "  pdom row: {}"_fmt, std::span<const uintlen_t>(p1.walk.pdoms))));
    lines.push_back("");
    lines.push_back(" every escaping path runs 5 -> 1 -> b6, so b5 is on");
    lines.push_back(" b3's only way home (ipdom b3 = b5) while b1's only");
    lines.push_back(" true exit is b1->b6 -- the SESE spine loops ride.");
    lines.push_back("");
    lines.push_back(
        bfdom_to_std(format("  idom {}  vs  pdom {}  (the two spines)"_fmt,
                            std::span<const uintlen_t>(p1.walk.idoms),
                            std::span<const uintlen_t>(p1.walk.pdoms))));
    lines.push_back(" next: run the program, watch the blocks fire");
  } else if (frame == 6 || frame == 7) {
    const uintlen_t from = (frame == 6) ? 0 : 10;
    const uintlen_t to = (frame == 6) ? 10 : p1.run.trace.size();
    lines.push_back(bfdom_to_std(
        format(" interpreter trace, block entries [{}..{}] of {}:"_fmt, from,
               to - 1, p1.run.trace.size())));
    lines.push_back("   step  block  ptr   tape[0..7] at block entry");
    for (uintlen_t s = from; s < to; ++s)
      lines.push_back(bfdom_to_std(format(
          "   {:>3}   b{}    {}   {}"_fmt, s, p1.run.trace[s],
          p1.run.ptr_at_entry[s], bfdom_dview(bfdom_tape_str(p1.run, s)))));
    lines.push_back("");
    lines.push_back(" b0 sets cell0=2. test b1 passes, b2 bumps cell1 by 2,");
    lines.push_back(" test b3 passes, b4 drains cell1 into cell2, b5 counts");
    lines.push_back(" cell0 down. The CFG walk IS the program.");
    if (frame == 6) {
      lines.push_back("");
      lines.push_back(" next: the outer loop's second pass + the exit");
    }
  } else if (frame == 8) {
    lines.push_back(" run recap:");
    lines.push_back(
        bfdom_to_std(format("  block entries : {}"_fmt, p1.run.trace.size())));
    std::vector<uintlen_t> visits(p1.cfg.blocks.size(), 0);
    for (uintlen_t b : p1.run.trace)
      ++visits[b];
    lines.push_back(bfdom_to_std(format("  visits/block  : {}"_fmt,
                                        std::span<const uintlen_t>(visits))));
    lines.push_back(
        bfdom_to_std(format("  char ops run  : {}"_fmt, p1.run.steps)));
    std::vector<uintlen_t> cells{};
    for (uintlen_t k = 0; k < 8; ++k)
      cells.push_back(p1.run.tape[k]);
    lines.push_back(bfdom_to_std(
        format("  final tape    : {}"_fmt, std::span<const uintlen_t>(cells))));
    lines.push_back("");
    lines.push_back(" hand math: the outer loop runs cell0 times (2); each");
    lines.push_back(" pass adds 2 to cell1; the inner loop drains cell1 into");
    lines.push_back(" cell2; so cell2 = 2 passes x 2 = 4. The trace said so.");
    lines.push_back("");
    lines.push_back(" next: the whole pipeline on one screen");
  } else {
    lines.push_back(" pipeline recap:");
    lines.push_back("  [1] lexer       15 chars, 6 kinds, brackets balanced");
    lines.push_back("  [2] parser      header stack -> 7 blocks, 8 arcs");
    lines.push_back("  [3] BFS         levels 1..5, 6 tree arcs");
    lines.push_back("  [4] DFS         intervals, 2 back edges = 2 loops");
    lines.push_back("  [5] dominance   idoms [0,0,1,2,3,3,1] + pdoms + forest");
    lines.push_back("  [6] trace       19 block entries, cell2 = 4");
    lines.push_back("");
    lines.push_back(" graph families driven:");
    lines.push_back("  csr / search_breadth_first / search_depth_first");
    lines.push_back("  dom_dominators / dom_forest");
    lines.push_back(" bonus: byte_str formatting built the disassembler text");
    lines.push_back("");
    lines.push_back(" self-fuzz: 150 random programs, each checked against");
    lines.push_back(" brute dominator/level oracles + interpreter agreement.");
  }
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  agent_b_render(out, lines);
}
} // namespace bfdom_ns
using bfdom_ns::run_bfdom;
using bfdom_ns::tui_bfdom_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_b_usage_bfdom(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_bfdom();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_COMP_agent_b_bfdom_FILE_
