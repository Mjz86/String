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
#ifndef MJZ_TUI_AGENT_F_editdag_FILE_
#define MJZ_TUI_AGENT_F_editdag_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/hash_bytes.hpp"
#include "../../../../../byte_str/views.hpp"
#include "../../../../search_depth_first.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using bstr_ns::litteral_ns::operator""_view;
using mjz::bstr_ns::format_ns::format;
using view64_t = mjz::bstr_ns::basic_string_view_t<version_t{}>;
using hash_t = hash_bytes_t<version_t{}>;

namespace editdag_ns {

inline const std::vector<std::string> &old_text() {
  static const std::vector<std::string> t = {"the", "quick", "brown", "fox",
                                             "jumps"};
  return t;
}
inline const std::vector<std::string> &new_text() {
  static const std::vector<std::string> t = {"the", "quick", "red",
                                             "fox", "leaps", "high"};
  return t;
}

struct edit_dag_t {
  traversal_result_t<> g{};
  uintlen_t n{}, m{}, w{};
  uintlen_t diag_count{}, ins_count{}, del_count{};
  void build(const std::vector<std::string> &a,
             const std::vector<std::string> &b) {
    n = uintlen_t(a.size());
    m = uintlen_t(b.size());
    w = m + 1;
    diag_count = ins_count = del_count = 0;
    std::vector<std::vector<uintlen_t>> rows((n + 1) * w);
    for (uintlen_t i{}; i <= n; ++i)
      for (uintlen_t j{}; j <= m; ++j) {
        uintlen_t id = i * w + j;
        if (i < n && j < m && a[i] == b[j]) {
          rows[id].push_back((i + 1) * w + (j + 1));
          diag_count++;
        }
        if (j < m) {
          rows[id].push_back(i * w + (j + 1));
          ins_count++;
        }
        if (i < n) {
          rows[id].push_back((i + 1) * w + j);
          del_count++;
        }
      }
    g = make_basic_forest(rows);
  }
  edit_dag_t() { build(old_text(), new_text()); }
};

struct dfs_run_t {
  std::vector<uintlen_t> begin{}, end{}, par{};
  uintlen_t timer{}, visited{};
  uintlen_t tree{}, back{}, cross{}, forward{};
  dfs_run_t(const edit_dag_t &dag, std::vector<uintlen_t> seeds) {
    const uintlen_t nodes = dag.g.node_count();
    begin.assign(nodes, 0);
    end.assign(nodes, 0);
    par.assign(nodes, 0);
    auto e_cb = [&](uintlen_t, uintlen_t, uintlen_t) noexcept {};
    auto t_cb = [&](edge_id_t<>) noexcept { tree++; };
    auto b_cb = [&](edge_id_t<>) noexcept { back++; };
    auto c_cb = [&](edge_id_t<>) noexcept { cross++; };
    auto f_cb = [&](edge_id_t<>) noexcept { forward++; };
    auto x_cb = [&](uintlen_t, uintlen_t, uintlen_t) noexcept {};
    timer = calculate_depth_first_intervals(
        std::span(begin), std::span(end), std::span(par), dag.g,
        std::move(seeds), e_cb, t_cb, b_cb, c_cb, f_cb, x_cb);
    for (uintlen_t v : begin)
      visited += !!v;
  }
};

enum class step_e : uint8_t { match, del, ins };

struct edit_plan_t {
  std::vector<step_e> steps{};
  uintlen_t cost{};
  std::vector<uintlen_t> dist{};
  void plan(const std::vector<std::string> &a,
            const std::vector<std::string> &b) {
    const uintlen_t n = uintlen_t(a.size()), m = uintlen_t(b.size());
    steps.clear();
    cost = 0;
    const uintlen_t inf = (n + m + 1) * 4;
    dist.assign((n + 1) * (m + 1), inf);
    dist[n * (m + 1) + m] = 0;
    for (uintlen_t i = n + 1; i-- > 0;)
      for (uintlen_t j = m + 1; j-- > 0;) {
        if (i == n && j == m)
          continue;
        uintlen_t best = inf;
        if (i < n && j < m && a[i] == b[j])
          best = std::min(best, dist[(i + 1) * (m + 1) + (j + 1)]);
        if (j < m)
          best = std::min(best, 1 + dist[i * (m + 1) + (j + 1)]);
        if (i < n)
          best = std::min(best, 1 + dist[(i + 1) * (m + 1) + j]);
        dist[i * (m + 1) + j] = best;
      }
    uintlen_t i{}, j{};
    while (i != n || j != m) {
      if (i < n && j < m && a[i] == b[j] &&
          dist[i * (m + 1) + j] == dist[(i + 1) * (m + 1) + (j + 1)]) {
        steps.push_back(step_e::match);
        i++;
        j++;
      } else if (i < n &&
                 dist[i * (m + 1) + j] == 1 + dist[(i + 1) * (m + 1) + j]) {
        steps.push_back(step_e::del);
        i++;
        cost++;
      } else {
        steps.push_back(step_e::ins);
        j++;
        cost++;
      }
    }
  }
  edit_plan_t() { plan(old_text(), new_text()); }
};

inline uint64_t line_hash(const std::string &s) {
  return hash_t::hash_bytes(s.data(), s.size());
}

struct edit_facts_t {
  uintlen_t total{}, failed{};
  void check(const std::string &desc, bool ok) {
    std::printf("%s ... %s\n", desc.c_str(), ok ? "PASS" : "FAIL");
    total++;
    failed += !ok;
  }
};

inline uint64_t edit_lcg(uint64_t &state) {
  state += 0x9e3779b97f4a7c15ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

inline std::string fmt_str(const auto &f) {
  return std::string(f.data(), f.length());
}

inline view64_t sv(const std::string &s) {
  return view64_t{s.data(), s.size()};
}

inline void pad80(std::string &line) {
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
}

inline void emit(std::vector<std::string> &lines, const std::string &text) {
  std::string line = text;
  pad80(line);
  lines.push_back(std::move(line));
}

} // namespace editdag_ns

inline int run_editdag() {
  using namespace editdag_ns;
  std::printf("=== agent_f project 2: editdag (DFS over the edit DAG + "
              "byte_str hashing) ===\n");
  edit_facts_t facts{};
  const auto &oldt = old_text();
  const auto &newt = new_text();

  const uint64_t h_the = 0xb3c87b2fd8032876ULL;
  const uint64_t h_red = 0x99973692c6502230ULL;
  facts.check("editdag: THE fingerprints to b3c87b2fd8032876 (pinned murmur64 "
              "answer)",
              line_hash(oldt[0]) == h_the);
  bool shared = true;
  shared = shared && line_hash(oldt[0]) == line_hash(newt[0]);
  shared = shared && line_hash(oldt[1]) == line_hash(newt[1]);
  shared = shared && line_hash(oldt[3]) == line_hash(newt[3]);
  facts.check("editdag: THE/QUICK/FOX hash identical on both sides of the "
              "diff",
              shared);
  bool brown_alone = true;
  for (const auto &l : newt)
    brown_alone = brown_alone && line_hash(l) != line_hash(oldt[2]);
  facts.check("editdag: BROWN finds no hash partner in the new text",
              brown_alone);
  facts.check("editdag: THE vs RED: one letter apart on paper, 64 bits apart "
              "in the hash",
              line_hash(oldt[0]) != h_red && line_hash(newt[2]) == h_red);
  {
    hash64_prime_engine_t<version_t{}> e{};
    e.seed(1);
    e.feed(7);
    e.feed(42);
    facts.check("editdag: prime engine seed(1),feed(7),feed(42) pins to "
                "63072a042d6d602f",
                e.get() == 0x63072a042d6d602fULL);
    hash64_prime_engine_t<version_t{}> e2{};
    e2.seed(1);
    e2.feed(8);
    e2.feed(42);
    facts.check("editdag: feeding 8 instead of 7 moves the digest to "
                "8454f0f7ec85e87d",
                e2.get() == 0x8454f0f7ec85e87dULL && e.get() != e2.get());
  }
  {
    std::string old_join{}, new_join{};
    for (const auto &l : oldt)
      old_join += l + "\n";
    for (const auto &l : newt)
      new_join += l + "\n";
    auto d_old =
        claculate_hash64xN_of<version_t{}, 2>(std::string_view(old_join));
    auto d_new =
        claculate_hash64xN_of<version_t{}, 2>(std::string_view(new_join));
    facts.check("editdag: hash64x2 digest of the old text pins to "
                "(3504ea2f93e50bd0, 9770939bcbba01df)",
                d_old[0] == 0x3504ea2f93e50bd0ULL &&
                    d_old[1] == 0x9770939bcbba01dfULL);
    facts.check("editdag: the new text digests differently: "
                "(6acf38debc1decf0, b71be6b0bb8dd30e)",
                d_new[0] == 0x6acf38debc1decf0ULL &&
                    d_new[1] == 0xb71be6b0bb8dd30eULL &&
                    (d_old[0] != d_new[0] || d_old[1] != d_new[1]));
  }

  const edit_dag_t dag{};
  const dfs_run_t walk{dag, std::vector<uintlen_t>{0}};
  facts.check("editdag: the edit DAG spans 42 prefix cells (6 x 7 grid)",
              dag.g.node_count() == 42 && dag.g.is_graph());
  facts.check("editdag: 74 arcs total: 3 match diagonals + 36 inserts + 35 "
              "deletes",
              dag.g.edge_count() == 74 && dag.diag_count == 3 &&
                  dag.ins_count == 36 && dag.del_count == 35);
  {
    auto row22 = dag.g.get_row_of(2 * dag.w + 2);
    std::vector<uintlen_t> row(row22.begin(), row22.end());
    facts.check("editdag: the BROWN x RED cell (2,2) carries no diagonal arc",
                row == std::vector<uintlen_t>({2 * dag.w + 3, 3 * dag.w + 2}));
  }
  facts.check("editdag: DFS from the empty prefix stamps all 42 cells",
              walk.visited == 42);
  facts.check("editdag: the DFS timer closes at 84 (entry+exit per cell)",
              walk.timer == 84);
  facts.check("editdag: begin[(0,0)] = 1 (the walk opens at the source)",
              walk.begin[0] == 1);
  facts.check("editdag: end[(0,0)] = 84 (the source cell exits last)",
              walk.end[0] == 84);
  facts.check("editdag: zero back edges: the walk itself proves the grid "
              "acyclic",
              walk.back == 0);
  facts.check("editdag: 41 tree edges span the 42 cells", walk.tree == 41);
  facts.check("editdag: 33 cross+forward arcs (74 classified, none left "
              "over)",
              walk.cross + walk.forward == 33 &&
                  walk.tree + walk.back + walk.cross + walk.forward == 74);

  {
    std::vector<std::string> tiny_a{"a"}, tiny_b{"b"};
    edit_dag_t tiny{};
    tiny.build(tiny_a, tiny_b);
    dfs_run_t tiny_walk{tiny, std::vector<uintlen_t>{0}};
    facts.check("editdag: tiny 1x1 grid: begin stamps are [1,2,6,3]",
                tiny_walk.begin == std::vector<uintlen_t>({1, 2, 6, 3}));
    facts.check("editdag: tiny 1x1 grid: end stamps are [8,5,7,4]",
                tiny_walk.end == std::vector<uintlen_t>({8, 5, 7, 4}));
    facts.check("editdag: tiny 1x1 grid: tree 3, cross 1, forward 0, back 0",
                tiny_walk.tree == 3 && tiny_walk.cross == 1 &&
                    tiny_walk.forward == 0 && tiny_walk.back == 0 &&
                    tiny_walk.timer == 8);
  }

  const edit_plan_t plan{};
  {
    std::string script{};
    for (uintlen_t s{}; s < plan.steps.size(); ++s) {
      if (plan.steps[s] == step_e::match)
        script += "= ";
      else if (plan.steps[s] == step_e::del)
        script += "- ";
      else
        script += "+ ";
    }
    facts.check("editdag: the descent script is 8 steps (= = - + = - + + "
                "pattern)",
                script == "= = - + = - + + " && plan.steps.size() == 8);
  }
  {
    uintlen_t matches{}, i{}, j{};
    for (auto s : plan.steps) {
      if (s == step_e::match) {
        matches += old_text()[i] == new_text()[j];
        i++;
        j++;
      } else if (s == step_e::del)
        i++;
      else
        j++;
    }
    facts.check("editdag: the script keeps 3 matches (the LCS of the texts)",
                matches == 3 && i == 5 && j == 6);
    facts.check("editdag: script cost 5 = 5 old + 6 new - 2x3 LCS",
                plan.cost == 5 && plan.cost == 5 + 6 - 2 * 3);
  }
  {
    bool all_arcs = true;
    uintlen_t i{}, j{};
    for (auto s : plan.steps) {
      uintlen_t id = i * dag.w + j;
      std::vector<uintlen_t> row(dag.g.get_row_of(id).begin(),
                                 dag.g.get_row_of(id).end());
      uintlen_t target{};
      if (s == step_e::match) {
        target = (i + 1) * dag.w + (j + 1);
        i++;
        j++;
      } else if (s == step_e::del) {
        target = (i + 1) * dag.w + j;
        i++;
      } else {
        target = i * dag.w + (j + 1);
        j++;
      }
      bool found = false;
      for (uintlen_t t : row)
        found = found || t == target;
      all_arcs = all_arcs && found;
    }
    facts.check("editdag: every script step walks a real CSR arc of the DAG",
                all_arcs && i == 5 && j == 6);
  }
  facts.check("editdag: format '{:>3} {:<6} =' renders '  5 jumps  ='",
              fmt_str(format("{:>3} {:<6} ="_view, 5, "jumps"_view)) ==
                  "  5 jumps  =");
  facts.check("editdag: format {:08x} zero-pads the RED fingerprint",
              fmt_str(format("{:08x}"_view, 0xab12)) == "0000ab12");

  std::printf("editdag: %u facts, %u failed\n", unsigned(facts.total),
              unsigned(facts.failed));

  uintlen_t checks{}, fails{};
  uint64_t lcg = 0x9e3779b97f4a7c15ULL;
  const std::vector<std::string> pool{"aa", "bb", "cc", "dd",
                                      "ee", "ff", "gg", "hh"};
  for (uintlen_t iter{}; iter < 130; ++iter) {
    uintlen_t n = 2 + uintlen_t(edit_lcg(lcg) % 4);
    uintlen_t m = 2 + uintlen_t(edit_lcg(lcg) % 5);
    std::vector<std::string> a(n), b(m);
    for (auto &l : a)
      l = pool[edit_lcg(lcg) % pool.size()];
    for (auto &l : b)
      l = pool[edit_lcg(lcg) % pool.size()];
    edit_dag_t f_dag{};
    f_dag.build(a, b);
    dfs_run_t f_walk{f_dag, std::vector<uintlen_t>{0}};
    checks++;
    fails += !(f_walk.visited == (n + 1) * (m + 1));
    checks++;
    fails += !(f_walk.back == 0);
    checks++;
    fails += !(f_walk.timer == 2 * (n + 1) * (m + 1) &&
               f_walk.end[0] == f_walk.timer);
    checks++;
    fails +=
        !(f_walk.tree + f_walk.cross + f_walk.forward == f_dag.g.edge_count());
    edit_plan_t f_plan{};
    f_plan.plan(a, b);
    std::vector<std::vector<uintlen_t>> brute(n + 1,
                                              std::vector<uintlen_t>(m + 1, 0));
    for (uintlen_t i = n + 1; i-- > 0;)
      for (uintlen_t j = m + 1; j-- > 0;) {
        if (i == n && j == m)
          continue;
        uintlen_t best = (n - i) + (m - j);
        if (i < n && j < m && a[i] == b[j])
          best = std::min(best, brute[i + 1][j + 1]);
        if (i < n)
          best = std::min(best, 1 + brute[i + 1][j]);
        if (j < m)
          best = std::min(best, 1 + brute[i][j + 1]);
        brute[i][j] = best;
      }
    checks++;
    fails += !(f_plan.cost == brute[0][0]);
    bool path_ok = true;
    {
      uintlen_t i{}, j{}, cost{};
      for (auto s : f_plan.steps) {
        uintlen_t id = i * (m + 1) + j;
        std::vector<uintlen_t> row(f_dag.g.get_row_of(id).begin(),
                                   f_dag.g.get_row_of(id).end());
        uintlen_t target{};
        if (s == step_e::match) {
          target = (i + 1) * (m + 1) + (j + 1);
          path_ok = path_ok && a[i] == b[j];
          i++;
          j++;
        } else if (s == step_e::del) {
          target = (i + 1) * (m + 1) + j;
          i++;
          cost++;
        } else {
          target = i * (m + 1) + (j + 1);
          j++;
          cost++;
        }
        bool found = false;
        for (uintlen_t t : row)
          found = found || t == target;
        path_ok = path_ok && found;
      }
      path_ok = path_ok && i == n && j == m && cost == f_plan.cost;
    }
    checks++;
    fails += !path_ok;
    std::string ra = pool[edit_lcg(lcg) % pool.size()];
    std::string rb = pool[edit_lcg(lcg) % pool.size()];
    uint64_t ha = hash_t::hash_bytes(ra.data(), ra.size());
    uint64_t hb = hash_t::hash_bytes(rb.data(), rb.size());
    checks++;
    fails += !((ra == rb) == (ha == hb));
    checks++;
    fails += !(ha == hash_t::hash_bytes(ra.data(), ra.size()));
  }
  std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(facts.failed + fails);
}

inline void tui_editdag_frame(uintlen_t frame, std::string &out) {
  using namespace editdag_ns;
  frame = frame < 12 ? frame : 11;
  const edit_dag_t dag{};
  const dfs_run_t walk{dag, std::vector<uintlen_t>{0}};
  const edit_plan_t plan{};
  const auto &oldt = old_text();
  const auto &newt = new_text();
  std::vector<std::string> lines{};
  lines.reserve(24);
  emit(lines, std::string(80, '='));
  emit(lines,
       fmt_str(format(
           " DAGLINE -- diff as a walk over the edit DAG   frame {}/12"_view,
           frame)));
  emit(lines, " faces: graph/search_depth_first.hpp + byte_str/hash_bytes.hpp");
  emit(lines, std::string(80, '-'));
  if (frame == 0) {
    emit(lines, " two texts walk into a diff:");
    emit(lines, "");
    for (uintlen_t i{}; i < 6; ++i) {
      std::string l = "", r = "";
      if (i < oldt.size())
        l = oldt[i];
      if (i < newt.size())
        r = newt[i];
      emit(lines, fmt_str(format("   old {:>2}: {:<10} new {:>2}: {}"_view, i,
                                 sv(l), i, sv(r))));
    }
    emit(lines, "");
    emit(lines, " every prefix pair (i,j) is a cell of a 6x7 grid;");
    emit(lines, " every edit step is an arc. diff = a path to the corner.");
  } else if (frame == 1) {
    emit(lines, " step 1 -- fingerprint every line (murmur64 hash_bytes):");
    emit(lines, "");
    for (uintlen_t i{}; i < 6; ++i) {
      if (i < oldt.size())
        emit(lines, fmt_str(format("   old {:<7} {:x}"_view, sv(oldt[i]),
                                   line_hash(oldt[i]))));
    }
    for (uintlen_t i{}; i < newt.size(); ++i) {
      if (i == 0 || i == 1 || i == 3)
        continue;
      emit(lines, fmt_str(format("   new {:<7} {:x}"_view, sv(newt[i]),
                                 line_hash(newt[i]))));
    }
    emit(lines, "");
    emit(lines, " THE/QUICK/FOX hash equal on both sides -> match arcs.");
  } else if (frame == 2) {
    emit(lines, " the edit DAG as a grid (cell = (old prefix, new prefix)):");
    emit(lines, "");
    emit(lines, "         new:0    1     2     3     4     5     6");
    for (uintlen_t i{}; i < 6; ++i) {
      std::string text = fmt_str(format("   old:{}  "_view, i));
      for (uintlen_t j{}; j < 7; ++j)
        text += fmt_str(format("[{:>2}] "_view, i * 7 + j));
      emit(lines, text);
    }
    emit(lines, "");
    emit(lines,
         fmt_str(format(
             " {} cells, {} arcs: the substrate of every alignment."_view,
             dag.g.node_count(), dag.g.edge_count())));
  } else if (frame == 3) {
    emit(lines, " the arcs (row order: match-diagonal, insert, delete):");
    emit(lines, "");
    emit(lines, "   (0,0) THE==THE  -> diag (1,1)   a free match step");
    emit(lines, "   (2,2) BROWN/RED -> insert (2,3) + delete (3,2)");
    emit(lines, "   (5,4) end row   -> insert (5,5) only");
    emit(lines, "");
    emit(lines, fmt_str(format("   diag arcs: {}   insert arcs: {}   delete "
                               "arcs: {}"_view,
                               dag.diag_count, dag.ins_count, dag.del_count)));
    emit(lines, "");
    emit(lines, " arcs only ever grow i or j, so the grid is a DAG:");
    emit(lines, " a topological walk can never loop.");
  } else if (frame == 4) {
    emit(lines, " the depth-first walk stamps entry times (begin):");
    emit(lines, "");
    for (uintlen_t i{}; i < 6; ++i) {
      std::string text = fmt_str(format("   old:{}  "_view, i));
      for (uintlen_t j{}; j < 7; ++j)
        text += fmt_str(format("{:>4} "_view, walk.begin[i * 7 + j]
                                                  ? walk.begin[i * 7 + j]
                                                  : uintlen_t(0)));
      emit(lines, text);
    }
    emit(lines, "");
    emit(lines, fmt_str(format(
                    " timer closed at {} (entry + exit stamps per cell)."_view,
                    walk.timer)));
  } else if (frame == 5) {
    emit(lines, " edge classification, straight from the callbacks:");
    emit(lines, "");
    emit(lines,
         fmt_str(format("   tree    arcs : {}  (the spanning forest)"_view,
                        walk.tree)));
    emit(lines, fmt_str(format("   back    arcs : {}  (a DAG has none)"_view,
                               walk.back)));
    emit(lines, fmt_str(format("   cross   arcs : {}"_view, walk.cross)));
    emit(lines, fmt_str(format("   forward arcs : {}"_view, walk.forward)));
    emit(lines, "");
    emit(lines, " zero back edges is the walk's own acyclicity proof:");
    emit(lines, " every one of the 74 arcs was reported exactly once.");
  } else if (frame == 6) {
    emit(lines, " the tiny 1x1 warm-up (old=[a], new=[b]), by hand:");
    emit(lines, "");
    emit(lines, "   cells: (0,0) -> insert (0,1); delete (1,0)");
    emit(lines, "          (0,1) -> delete (1,1)");
    emit(lines, "          (1,0) -> insert (1,1)");
    emit(lines, "");
    emit(lines, "   begin = [1, 2, 6, 3]   end = [8, 5, 7, 4]");
    emit(lines, "   tree 3, cross 1 (the (1,0)->(1,1) late hop), back 0.");
    emit(lines, "");
    emit(lines, " the pinned facts match the walk to the letter.");
  } else if (frame == 7) {
    emit(lines, " now walk the optimal alignment (free matches first):");
    emit(lines, "");
    emit(lines, "   (0,0) THE == THE        step: =the");
    emit(lines, "   (1,1) QUICK == QUICK    step: =quick");
    emit(lines, "");
    emit(lines, "   remaining cost from (2,2): the DP-to-go says 5 edits.");
    emit(lines, "");
    emit(lines, " the DAG gives the moves; the DP-to-go picks the cheap "
                "ones;");
    emit(lines, " ties break delete-before-insert, deterministically.");
  } else if (frame == 8) {
    emit(lines, " the BROWN x RED crossroads:");
    emit(lines, "");
    emit(lines, "   delete BROWN -> cost 1 + 4 = 5");
    emit(lines, "   insert RED   -> cost 1 + 4 = 5");
    emit(lines, "   tie -> delete goes first (the pinned rule)");
    emit(lines, "");
    emit(lines, "   then (3,2): insert RED (1+3) beats delete FOX (1+5).");
    emit(lines, "   then (3,3): FOX == FOX, a free diagonal.");
  } else if (frame == 9) {
    emit(lines, " the final script (8 steps, markers = - +):");
    emit(lines, "");
    uintlen_t i{}, j{}, k{};
    for (auto s : plan.steps) {
      if (s == step_e::match) {
        emit(lines, fmt_str(format("   step {} : = {}   (kept)"_view, k,
                                   sv(oldt[i]))));
        i++;
        j++;
      } else if (s == step_e::del) {
        emit(lines, fmt_str(format("   step {} : - {}   (old line gone)"_view,
                                   k, sv(oldt[i]))));
        i++;
      } else {
        emit(lines, fmt_str(format("   step {} : + {}   (new line added)"_view,
                                   k, sv(newt[j]))));
        j++;
      }
      k++;
    }
  } else if (frame == 10) {
    emit(lines, " scorecard:");
    emit(lines, "");
    emit(lines,
         fmt_str(format("   LCS (free diagonals) : {}"_view, uintlen_t(3))));
    emit(lines, fmt_str(format("   edit cost            : {} = 5 + 6 - "
                               "2*3"_view,
                               plan.cost)));
    emit(lines, "   old digest : 3504ea2f93e50bd0 9770939bcbba01df");
    emit(lines, "   new digest : 6acf38debc1decf0 b71be6b0bb8dd30e");
    emit(lines, "");
    emit(lines, " the hash64xN pair is the diff's receipt: any byte");
    emit(lines, " change would rewrite both digest words.");
  } else {
    emit(lines, " credits:");
    emit(lines, "");
    emit(lines, "   graph face : calculate_depth_first_intervals (4-class");
    emit(lines, "                 edge walk, zero allocation, iterative)");
    emit(lines, "   hash face  : hash_bytes_t murmur64 + hash64_prime_engine");
    emit(lines, "                 + claculate_hash64xN_of (the x2 digest)");
    emit(lines, "");
    emit(lines, "   every rendered number above went through the byte_str");
    emit(lines, "   format engine ({:>3} {:x} {:08x} specs).");
  }
  while (lines.size() < 21)
    emit(lines, "");
  emit(lines,
       fmt_str(format(" [{}{}] walk {}"_view, sv(std::string(frame + 1, '#')),
                      sv(std::string(11 - frame, '.')), frame)));
  emit(lines, std::string(80, '='));
  emit(lines, " agent_f | strings+text as graphs | project 2/4: editdag");
  lines.resize(24);
  out.clear();
  for (uintlen_t i{}; i < lines.size(); ++i) {
    pad80(lines[i]);
    out += lines[i];
    if (i + 1 < lines.size())
      out += '\n';
  }
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_f_usage_editdag(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_editdag();
}
} // namespace mjz::graph_ns::test_ns

#endif
