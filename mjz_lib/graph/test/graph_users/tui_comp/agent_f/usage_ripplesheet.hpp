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
#ifndef MJZ_TUI_AGENT_F_ripplesheet_FILE_
#define MJZ_TUI_AGENT_F_ripplesheet_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/views.hpp"
#include "../../../../../tuple.hpp"
#include "../../../../toposort_acyclic.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using bstr_ns::litteral_ns::operator""_view;
using mjz::bstr_ns::format_ns::format;
using view64_t = mjz::bstr_ns::basic_string_view_t<version_t{}>;

namespace ripplesheet_ns {

using operand_t = tuple_t<int, uintlen_t>;
using formula_t = tuple_t<int, operand_t, char, operand_t>;
inline constexpr int64_t blocked_value_v = INT64_MIN;

inline const std::string &sheet_source() {
  static const std::string s = "A1 = 7\n"
                               "B1 = A1 + 7\n"
                               "C1 = A1 * 3\n"
                               "W1 = A1 + 1\n"
                               "D1 = B1 * C1\n"
                               "E1 = B1 - C1\n"
                               "F1 = D1 + E1\n"
                               "G1 = F1 * 287\n"
                               "H1 = G1 - A1\n"
                               "X1 = Y1 + 1\n"
                               "Y1 = X1 + 2\n"
                               "Z1 = X1 + B1";
  return s;
}

struct sheet_t {
  std::vector<std::string> names{};
  std::vector<formula_t> forms{};
  std::vector<std::pair<uintlen_t, uintlen_t>> refs{};
  std::vector<std::vector<uintlen_t>> rows{};

  uintlen_t intern(std::string_view nm) {
    for (uintlen_t i{}; i < names.size(); ++i)
      if (names[i] == nm)
        return i;
    names.emplace_back(nm);
    forms.emplace_back();
    rows.emplace_back();
    return uintlen_t(names.size() - 1);
  }
  bool parse(const std::string &src, std::string &err) {
    names.clear();
    forms.clear();
    refs.clear();
    rows.clear();
    err.clear();
    uintlen_t pos{}, line_no{};
    while (pos < uintlen_t(src.size())) {
      uintlen_t end = uintlen_t(src.find('\n', pos));
      if (end == uintlen_t(std::string::npos))
        end = uintlen_t(src.size());
      std::string_view line{src.data() + pos, end - pos};
      line_no++;
      if (!parse_line(line, err)) {
        err += " (line ";
        err += std::to_string(line_no);
        err += ")";
        return false;
      }
      pos = end + 1;
    }
    return true;
  }
  bool parse_line(std::string_view ln, std::string &err) {
    uintlen_t i{};
    auto skip_ws = [&] {
      while (i < ln.size() && ln[i] == ' ')
        i++;
    };
    skip_ws();
    if (i >= ln.size() ||
        (!(ln[i] >= 'A' && ln[i] <= 'Z') && !(ln[i] >= 'a' && ln[i] <= 'z'))) {
      err = "cell name expected";
      return false;
    }
    uintlen_t b = i;
    while (i < ln.size() &&
           ((ln[i] >= 'A' && ln[i] <= 'Z') || (ln[i] >= 'a' && ln[i] <= 'z') ||
            (ln[i] >= '0' && ln[i] <= '9')))
      i++;
    uintlen_t user = intern(ln.substr(b, i - b));
    skip_ws();
    if (i >= ln.size() || ln[i] != '=') {
      err = "'=' expected";
      return false;
    }
    i++;
    skip_ws();
    operand_t left{};
    if (!parse_operand(ln, i, user, left, err))
      return false;
    skip_ws();
    if (i >= ln.size()) {
      if (left.get<0>() != 0) {
        err = "constants must be numeric";
        return false;
      }
      forms[user] = formula_t{0, left, ' ', operand_t{0, uintlen_t(0)}};
      return true;
    }
    char op = ln[i];
    if (op != '+' && op != '-' && op != '*') {
      err = "operator expected";
      return false;
    }
    i++;
    skip_ws();
    operand_t right{};
    if (!parse_operand(ln, i, user, right, err))
      return false;
    skip_ws();
    if (i < ln.size()) {
      err = "trailing text";
      return false;
    }
    forms[user] = formula_t{1, left, op, right};
    return true;
  }
  bool parse_operand(std::string_view ln, uintlen_t &i, uintlen_t user,
                     operand_t &out, std::string &err) {
    if (i >= ln.size()) {
      err = "operand expected";
      return false;
    }
    if (ln[i] >= '0' && ln[i] <= '9') {
      uintlen_t v{};
      while (i < ln.size() && ln[i] >= '0' && ln[i] <= '9')
        v = v * 10 + uintlen_t(ln[i++] - '0');
      out = operand_t{0, v};
      return true;
    }
    if ((ln[i] >= 'A' && ln[i] <= 'Z') || (ln[i] >= 'a' && ln[i] <= 'z')) {
      uintlen_t b = i;
      while (i < ln.size() &&
             ((ln[i] >= 'A' && ln[i] <= 'Z') ||
              (ln[i] >= 'a' && ln[i] <= 'z') || (ln[i] >= '0' && ln[i] <= '9')))
        i++;
      uintlen_t dep = intern(ln.substr(b, i - b));
      refs.emplace_back(dep, user);
      rows[dep].push_back(user);
      out = operand_t{1, dep};
      return true;
    }
    err = "operand expected";
    return false;
  }
};

struct cascade_t {
  const sheet_t *sh{};
  traversal_result_t<> g{};
  std::vector<uintlen_t> order{}, wave{};
  uintlen_t wave_count{};
  std::vector<int64_t> vals{};
  explicit cascade_t(const sheet_t &s) : sh(&s) { run(); }
  void run() {
    g = make_basic_forest(sh->rows);
    auto got = calculate_acyclic_graph_topological_sort_components(g);
    order = std::move(got.first);
    wave_count = got.second;
    auto seq = calculate_acyclic_graph_topological_sort_sequenced_components(g);
    wave.assign(seq.first.begin(),
                seq.first.begin() + int64_t(sh->names.size()));
    vals.assign(sh->names.size(), blocked_value_v);
    for (uintlen_t k{}; k < order.size(); ++k) {
      if (order[k] == uintlen_t(-1))
        break;
      vals[order[k]] = eval_cell(order[k]);
    }
  }
  int64_t operand_value(const operand_t &o) const {
    return o.get<0>() ? vals[o.get<1>()] : int64_t(o.get<1>());
  }
  int64_t eval_cell(uintlen_t c) const {
    auto [kind, l, op, r] = sh->forms[c];
    if (kind == 0)
      return operand_value(l);
    int64_t lv = operand_value(l), rv = operand_value(r);
    return op == '+' ? lv + rv : op == '-' ? lv - rv : lv * rv;
  }
};

struct events_t {
  std::vector<uintlen_t> order{};
  uintlen_t wave_count{};
  uintlen_t edge_found{}, node_found{}, node_entry{}, node_exit{};
  uintlen_t edge_removed{}, wave_entries{}, wave_exits{};
  uintlen_t first_arcs{}, second_arcs{};
  std::vector<uintlen_t> wave_sizes{}, in_degree{}, decrements{}, first_slot{};
  explicit events_t(const traversal_result_t<> &g) {
    const uintlen_t n = g.node_count();
    in_degree.assign(n, 0);
    decrements.assign(n, 0);
    first_slot.assign(n, uintlen_t(-1));
    auto got = calculate_acyclic_graph_topological_sort_events(
        g,
        [&](edge_id_t<>, uintlen_t d) noexcept {
          edge_found++;
          first_arcs += (d == 0);
          second_arcs += (d == 1);
          return false;
        },
        [&](uintlen_t idx, uintlen_t deg) noexcept {
          node_found++;
          in_degree[idx] = deg;
          return false;
        },
        [&](uintlen_t idx) noexcept {
          if (first_slot[idx] == uintlen_t(-1))
            first_slot[idx] = node_entry;
          node_entry++;
          return false;
        },
        [&](uintlen_t, bool) noexcept {
          node_exit++;
          return false;
        },
        [&](edge_id_t<> e, uintlen_t) noexcept {
          decrements[e.to]++;
          edge_removed++;
          return false;
        },
        [&](uintlen_t, std::span<const uintlen_t> sp) noexcept {
          wave_sizes.push_back(uintlen_t(sp.size()));
          wave_entries++;
          return false;
        },
        [&](uintlen_t, std::span<const uintlen_t>, bool) noexcept {
          wave_exits++;
          return false;
        });
    order = std::move(got.first);
    wave_count = got.second;
  }
  std::vector<uintlen_t> residual() const {
    std::vector<uintlen_t> r(in_degree.size(), 0);
    for (uintlen_t i{}; i < r.size(); ++i)
      r[i] = in_degree[i] - decrements[i];
    return r;
  }
};

struct sheet_facts_t {
  uintlen_t total{}, failed{};
  void check(const std::string &desc, bool ok) {
    std::printf("%s ... %s\n", desc.c_str(), ok ? "PASS" : "FAIL");
    total++;
    failed += !ok;
  }
};

inline uint64_t sheet_lcg(uint64_t &state) {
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

inline std::string formula_text(const sheet_t &sh, uintlen_t c) {
  auto [kind, l, op, r] = sh.forms[c];
  if (kind == 0)
    return fmt_str(
        format("{} = {}"_view, sv(sh.names[c]), uintlen_t(l.get<1>())));
  std::string txt = fmt_str(format(
      "{} = {}"_view, sv(sh.names[c]),
      sv(l.get<0>() ? sh.names[l.get<1>()] : std::to_string(l.get<1>()))));
  txt += ' ';
  txt += op;
  txt += ' ';
  txt += r.get<0>() ? sh.names[r.get<1>()] : std::to_string(r.get<1>());
  return txt;
}

} // namespace ripplesheet_ns

inline int run_ripplesheet() {
  using namespace ripplesheet_ns;
  std::printf("=== agent_f project 4: ripplesheet (toposort cascade + tuple "
              "formula ASTs) ===\n");
  sheet_facts_t facts{};
  sheet_t sh{};
  std::string err{};
  const bool parsed = sh.parse(sheet_source(), err);
  facts.check("sheet: the 145-byte source parses clean over 12 formula lines",
              parsed && err.empty() && sheet_source().size() == 145);
  const std::vector<std::string> want_names = {
      "A1", "B1", "C1", "W1", "D1", "E1", "F1", "G1", "H1", "X1", "Y1", "Z1"};
  facts.check("sheet: cells intern in first-appearance order A1..Z1",
              sh.names == want_names && sh.names.size() == 12);
  facts.check("sheet: A1 is the lone constant (kind 0, literal 7)",
              sh.forms[0] == formula_t{0, operand_t{0, uintlen_t(7)}, ' ',
                                       operand_t{0, uintlen_t(0)}});
  {
    uintlen_t binaries{};
    for (const auto &f : sh.forms)
      binaries += (f.get<0>() == 1);
    facts.check("sheet: the other 11 cells are binary formulas (kind 1)",
                binaries == 11);
  }
  {
    auto [kind, l, op, r] = sh.forms[4];
    facts.check("sheet: D1's AST tuple pins (binary, B1, '*', C1)",
                kind == 1 && l == operand_t{1, uintlen_t(1)} && op == '*' &&
                    r == operand_t{1, uintlen_t(2)});
  }
  facts.check("sheet: G1's right operand is the literal 287",
              sh.forms[7].get<3>() == operand_t{0, uintlen_t(287)});
  {
    uintlen_t literals{};
    for (const auto &f : sh.forms) {
      literals += (f.get<1>().get<0>() == 0);
      literals += (f.get<0>() == 1 && f.get<3>().get<0>() == 0);
    }
    facts.check("sheet: the lexer collects 16 cell refs and 7 numeric literals",
                sh.refs.size() == 16 && literals == 7);
  }
  cascade_t cascade{sh};
  facts.check("sheet: the dep graph is a well-formed 12-node 16-arc CSR",
              cascade.g.is_graph() && cascade.g.node_count() == 12 &&
                  cascade.g.edge_count() == 16);
  {
    std::vector<uintlen_t> row(cascade.g.get_row_of(0).begin(),
                               cascade.g.get_row_of(0).end());
    facts.check("sheet: row A1 feeds B1 C1 W1 H1 in appearance order",
                row == std::vector<uintlen_t>({1, 2, 3, 8}));
    std::vector<uintlen_t> rb(cascade.g.get_row_of(1).begin(),
                              cascade.g.get_row_of(1).end());
    std::vector<uintlen_t> rx(cascade.g.get_row_of(9).begin(),
                              cascade.g.get_row_of(9).end());
    std::vector<uintlen_t> ry(cascade.g.get_row_of(10).begin(),
                              cascade.g.get_row_of(10).end());
    facts.check("sheet: row B1 feeds D1 E1 Z1; cycle rows X1=[Y1 Z1] Y1=[X1]",
                rb == std::vector<uintlen_t>({4, 5, 11}) &&
                    rx == std::vector<uintlen_t>({10, 11}) &&
                    ry == std::vector<uintlen_t>({9}));
  }
  events_t ev{cascade.g};
  facts.check("cascade: in-degree column [0 1 1 1 2 2 2 1 2 1 1 2] sums to 16",
              ev.in_degree ==
                  std::vector<uintlen_t>({0, 1, 1, 1, 2, 2, 2, 1, 2, 1, 1, 2}));
  facts.check("cascade: edge_found fires 16 times: 11 firsts (d=0), 5 "
              "seconds (d=1)",
              ev.edge_found == 16 && ev.first_arcs == 11 &&
                  ev.second_arcs == 5);
  facts.check("cascade: Kahn peels 6 waves off the 12-cell sheet",
              cascade.wave_count == 6 && ev.wave_count == 6);
  {
    auto waves = calculate_acyclic_graph_topological_sort_waves(cascade.g);
    std::vector<uintlen_t> w0(waves.get_row_of(0).begin(),
                              waves.get_row_of(0).end());
    facts.check("cascade: wave 1 is A1 alone (the only in-degree-0 cell)",
                waves.node_count() == 6 && w0 == std::vector<uintlen_t>({0}));
    std::vector<uintlen_t> w1(waves.get_row_of(1).begin(),
                              waves.get_row_of(1).end());
    std::vector<uintlen_t> w2(waves.get_row_of(2).begin(),
                              waves.get_row_of(2).end());
    facts.check("cascade: wave 2 = B1 C1 W1; wave 3 = D1 E1",
                w1 == std::vector<uintlen_t>({1, 2, 3}) &&
                    w2 == std::vector<uintlen_t>({4, 5}));
    std::vector<uintlen_t> w3(waves.get_row_of(3).begin(),
                              waves.get_row_of(3).end());
    std::vector<uintlen_t> w4(waves.get_row_of(4).begin(),
                              waves.get_row_of(4).end());
    std::vector<uintlen_t> w5(waves.get_row_of(5).begin(),
                              waves.get_row_of(5).end());
    facts.check("cascade: waves 4,5,6 are the F1 G1 H1 singleton chain",
                w3 == std::vector<uintlen_t>({6}) &&
                    w4 == std::vector<uintlen_t>({7}) &&
                    w5 == std::vector<uintlen_t>({8}));
  }
  facts.check("cascade: wave_entry spans pin 1 3 2 1 1 1 (sum 9)",
              ev.wave_sizes == std::vector<uintlen_t>({1, 3, 2, 1, 1, 1}));
  facts.check("cascade: order opens A1 B1 C1 W1 D1 E1 F1 G1 H1 (entry "
              "stamps 0..8)",
              std::vector<uintlen_t>(cascade.order.begin(),
                                     cascade.order.begin() + 9) ==
                      std::vector<uintlen_t>({0, 1, 2, 3, 4, 5, 6, 7, 8}) &&
                  ev.first_slot[0] == 0 && ev.first_slot[4] == 4 &&
                  ev.first_slot[8] == 8);
  {
    bool tail_ok = cascade.order.size() == 12;
    for (uintlen_t k{}; k < 9; ++k)
      tail_ok = tail_ok && cascade.order[k] != uintlen_t(-1);
    for (uintlen_t k{9}; k < 12; ++k)
      tail_ok = tail_ok && cascade.order[k] == uintlen_t(-1);
    facts.check("cascade: the -1 pads sit tail-positional at slots 9,10,11",
                tail_ok);
  }
  {
    std::vector<std::string> blocked_names{};
    for (uintlen_t c{}; c < sh.names.size(); ++c)
      if (cascade.wave[c] == 0)
        blocked_names.push_back(sh.names[c]);
    facts.check("cascade: the blocked set is exactly X1, Y1, Z1",
                blocked_names == std::vector<std::string>({"X1", "Y1", "Z1"}));
  }
  facts.check("cascade: events face: node_found 12, node_entry 9, node_exit "
              "9, waves 6/6",
              ev.node_found == 12 && ev.node_entry == 9 && ev.node_exit == 9 &&
                  ev.wave_entries == 6 && ev.wave_exits == 6);
  facts.check("cascade: edge_remove drains 13 of 16 arcs (3 cycle-side arcs "
              "never fire)",
              ev.edge_removed == 13 && ev.edge_found - ev.edge_removed == 3);
  {
    const auto res = ev.residual();
    facts.check("cascade: residual in-degree: live cells 0; X1 Y1 Z1 keep 1 "
                "(stuck arcs)",
                res[0] == 0 && res[1] == 0 && res[4] == 0 && res[8] == 0 &&
                    res[9] == 1 && res[10] == 1 && res[11] == 1);
  }
  facts.check("cascade: the sequenced face stamps waves 1 2 2 2 3 3 4 5 6 "
              "(blocked 0)",
              cascade.wave ==
                  std::vector<uintlen_t>({1, 2, 2, 2, 3, 3, 4, 5, 6, 0, 0, 0}));
  facts.check("values: wave 1 sets A1=7 and wave 2 ripples B1=14 C1=21 W1=8",
              cascade.vals[0] == 7 && cascade.vals[1] == 14 &&
                  cascade.vals[2] == 21 && cascade.vals[3] == 8);
  facts.check("values: wave 3 lands D1=294 and E1=-7 (the negative ripple)",
              cascade.vals[4] == 294 && cascade.vals[5] == -7);
  facts.check("values: waves 4-6: F1=287, G1=82369 (=287*287), H1=82362",
              cascade.vals[6] == 287 && cascade.vals[7] == 82369 &&
                  cascade.vals[8] == 82362);
  facts.check("values: blocked cells hold the sentinel, never evaluated",
              cascade.vals[9] == blocked_value_v &&
                  cascade.vals[10] == blocked_value_v &&
                  cascade.vals[11] == blocked_value_v);
  {
    sheet_t touched = sh;
    touched.forms[0] = formula_t{0, operand_t{0, uintlen_t(8)}, ' ',
                                 operand_t{0, uintlen_t(0)}};
    cascade_t tc{touched};
    uintlen_t changed{};
    for (uintlen_t i{}; i < 9; ++i)
      changed += (tc.vals[i] != cascade.vals[i]);
    facts.check("what-if: touching A1=8 re-ripples all 9 live cells",
                changed == 9 && tc.vals[6] == 351);
    facts.check("what-if: touched values pin B1=15 C1=24 D1=360 E1=-9 "
                "H1=100729",
                tc.vals[1] == 15 && tc.vals[2] == 24 && tc.vals[3] == 9 &&
                    tc.vals[4] == 360 && tc.vals[5] == -9 &&
                    tc.vals[8] == 100729);
    facts.check("what-if: the waves and order survive the touch untouched",
                tc.wave == cascade.wave && tc.order == cascade.order &&
                    tc.wave_count == 6);
  }
  {
    auto [kind, l, op, r] = sh.forms[5];
    formula_t re{kind, l, op, r};
    facts.check("tuple: structured bindings re-assemble E1's AST equal",
                re == sh.forms[5] && kind == 1 && op == '-' &&
                    l == operand_t{1, uintlen_t(1)} &&
                    r == operand_t{1, uintlen_t(2)});
    facts.check("tuple: std::get reads G1's '*' op and kind 1 through the "
                "std face",
                std::get<2>(sh.forms[7]) == '*' &&
                    std::get<0>(sh.forms[7]) == 1);
    operand_t lit = std::get<3>(sh.forms[7]);
    facts.check("tuple: nested tuple get<0>/<1> splits G1's literal (0, 287)",
                std::get<0>(lit) == 0 && std::get<1>(lit) == 287);
  }
  {
    sheet_t bad{};
    std::string why{};
    const bool ok1 = bad.parse("Q9 = * 3", why);
    const bool line1 = why.find("line 1") != std::string::npos;
    sheet_t bad2{};
    const bool ok2 = bad2.parse("K1 = A1", why);
    sheet_t bad3{};
    const bool ok3 = bad3.parse("A1 = 7\nB2 = A1 +", why);
    facts.check("parse: 'Q9 = * 3', 'K1 = A1' and a dangling operand all "
                "reject",
                !ok1 && line1 && !ok2 && !ok3 &&
                    why.find("line 2") != std::string::npos);
  }
  facts.check("fmt: '[{:>2}][{:<4}][{:>6}]' renders '[ 4][D1  ][    -7]'",
              fmt_str(format("[{:>2}][{:<4}][{:>6}]"_view, uintlen_t(4),
                             "D1"_view, int64_t(-7))) == "[ 4][D1  ][    -7]");
  facts.check("fmt: '{:x}' renders the G1 ripple 82369 as 141c1",
              fmt_str(format("{:x}"_view, 82369)) == "141c1");
  facts.check("fmt: the sheet header row composes from three args",
              fmt_str(format("[{}] [{}] [{}]"_view, "wave"_view, uintlen_t(3),
                             "D1 E1"_view)) == "[wave] [3] [D1 E1]");

  std::printf("ripplesheet: %u facts, %u failed\n", unsigned(facts.total),
              unsigned(facts.failed));

  uintlen_t checks{}, fails{};
  uint64_t lcg = 0x9e3779b97f4a7c15ULL;
  for (uintlen_t iter{}; iter < 130; ++iter) {
    const uintlen_t n = 3 + uintlen_t(sheet_lcg(lcg) % 6);
    std::vector<std::string> exp_names{};
    std::vector<formula_t> exp_forms{};
    std::vector<std::pair<uintlen_t, uintlen_t>> exp_refs{};
    std::vector<std::vector<uintlen_t>> exp_rows{};
    std::vector<std::vector<uintlen_t>> exp_deps{};
    auto intern = [&](const std::string &nm) {
      for (uintlen_t i{}; i < exp_names.size(); ++i)
        if (exp_names[i] == nm)
          return i;
      exp_names.push_back(nm);
      exp_forms.emplace_back();
      exp_rows.emplace_back();
      exp_deps.emplace_back();
      return uintlen_t(exp_names.size() - 1);
    };
    std::vector<std::string> lines{};
    for (uintlen_t i{}; i < n; ++i) {
      std::string name = "c" + std::to_string(i);
      std::string line = name + " = ";
      const uintlen_t user = intern(name);
      exp_deps.resize(exp_names.size());
      const bool constant = (sheet_lcg(lcg) % 10) < 4;
      if (constant) {
        const uintlen_t v = uintlen_t(sheet_lcg(lcg) % 100);
        line += std::to_string(v);
        exp_forms[user] =
            formula_t{0, operand_t{0, v}, ' ', operand_t{0, uintlen_t(0)}};
      } else {
        std::string txt{};
        operand_t lo{}, ro{};
        if ((sheet_lcg(lcg) % 5) < 2) {
          const uintlen_t v = uintlen_t(sheet_lcg(lcg) % 100);
          lo = operand_t{0, v};
          txt += std::to_string(v);
        } else {
          const uintlen_t dep =
              intern("c" + std::to_string(sheet_lcg(lcg) % n));
          lo = operand_t{1, dep};
          exp_refs.emplace_back(dep, user);
          exp_rows[dep].push_back(user);
          exp_deps[user].push_back(dep);
          txt += exp_names[dep];
        }
        const char op = (sheet_lcg(lcg) % 2) ? '-' : '+';
        txt += ' ';
        txt += op;
        txt += ' ';
        if ((sheet_lcg(lcg) % 5) < 2) {
          const uintlen_t v = uintlen_t(sheet_lcg(lcg) % 100);
          ro = operand_t{0, v};
          txt += std::to_string(v);
        } else {
          const uintlen_t dep =
              intern("c" + std::to_string(sheet_lcg(lcg) % n));
          ro = operand_t{1, dep};
          exp_refs.emplace_back(dep, user);
          exp_rows[dep].push_back(user);
          exp_deps[user].push_back(dep);
          txt += exp_names[dep];
        }
        exp_forms[user] = formula_t{1, lo, op, ro};
        line += txt;
      }
      lines.push_back(line);
    }
    std::string joined{};
    for (uintlen_t i{}; i < lines.size(); ++i) {
      if (i)
        joined += '\n';
      joined += lines[i];
    }
    sheet_t fsh{};
    std::string ferr{};
    const bool fok = fsh.parse(joined, ferr);
    checks++;
    fails += !(fok && ferr.empty());
    checks++;
    fails += !(fsh.names == exp_names);
    checks++;
    fails += !(fsh.forms == exp_forms);
    checks++;
    fails += !(fsh.refs == exp_refs && fsh.rows == exp_rows);
    const uintlen_t m = uintlen_t(exp_refs.size());
    cascade_t fc{fsh};
    events_t fev{fc.g};
    checks++;
    fails += !(fev.edge_found == m && fc.g.edge_count() == m &&
               fc.g.node_count() == exp_names.size() && fc.g.is_graph());
    std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
    for (uintlen_t v{}; v < n; ++v) {
      std::vector<uintlen_t> stack(exp_rows[v].begin(), exp_rows[v].end());
      while (!stack.empty()) {
        uintlen_t u = stack.back();
        stack.pop_back();
        if (reach[v][u])
          continue;
        reach[v][u] = 1;
        for (uintlen_t t : exp_rows[u])
          stack.push_back(t);
      }
    }
    std::vector<uint8_t> on_cycle(n, 0), blocked(n, 0);
    for (uintlen_t v{}; v < n; ++v)
      on_cycle[v] = reach[v][v];
    for (uintlen_t v{}; v < n; ++v)
      for (uintlen_t c{}; c < n; ++c)
        blocked[v] = uint8_t(blocked[v] || (on_cycle[c] && reach[c][v]));
    std::vector<uintlen_t> brute_wave(n, 0);
    for (uintlen_t v{}; v < n; ++v)
      if (!blocked[v])
        brute_wave[v] = exp_deps[v].empty() ? 1 : uintlen_t(-1);
    for (uintlen_t round{}; round <= n; ++round)
      for (uintlen_t v{}; v < n; ++v) {
        if (blocked[v] || brute_wave[v] != uintlen_t(-1))
          continue;
        uintlen_t mx = 0;
        bool ready = true;
        for (uintlen_t dep : exp_deps[v]) {
          if (brute_wave[dep] == uintlen_t(-1))
            ready = false;
          else
            mx = std::max(mx, brute_wave[dep]);
        }
        if (ready)
          brute_wave[v] = mx + 1;
      }
    uintlen_t live{}, live_arcs{}, max_wave{};
    std::vector<uintlen_t> pos(n, uintlen_t(-1));
    for (uintlen_t v{}; v < n; ++v) {
      live += !blocked[v];
      max_wave = std::max(max_wave, brute_wave[v]);
      if (!blocked[v])
        live_arcs += uintlen_t(exp_rows[v].size());
    }
    for (uintlen_t k{}; k < fc.order.size(); ++k)
      if (fc.order[k] != uintlen_t(-1))
        pos[fc.order[k]] = k;
    checks++;
    fails += !(live == fev.node_entry && fev.wave_entries == fc.wave_count &&
               fc.wave_count == max_wave);
    bool slot_ok = true;
    for (uintlen_t v{}; v < n; ++v) {
      if (blocked[v])
        continue;
      slot_ok = slot_ok && fev.first_slot[v] != uintlen_t(-1) &&
                fc.order[fev.first_slot[v]] == v && pos[v] != uintlen_t(-1);
    }
    checks++;
    fails += !slot_ok;
    bool topo_ok = fc.order.size() == n;
    for (uintlen_t k = live; k < n; ++k)
      topo_ok = topo_ok && fc.order[k] == uintlen_t(-1);
    for (uintlen_t k{}; k < live; ++k)
      topo_ok =
          topo_ok && fc.order[k] != uintlen_t(-1) && !blocked[fc.order[k]];
    for (uintlen_t v{}; v < n; ++v)
      for (uintlen_t u : exp_rows[v])
        if (!blocked[v] && !blocked[u])
          topo_ok = topo_ok && pos[v] < pos[u];
    checks++;
    fails += !topo_ok;
    checks++;
    fails += !(fev.edge_removed == live_arcs);
    {
      const auto res = fev.residual();
      bool res_ok = true;
      for (uintlen_t v{}; v < n; ++v)
        res_ok = res_ok && ((res[v] == 0) == !blocked[v]) &&
                 (!blocked[v] || res[v] >= 1);
      checks++;
      fails += !res_ok;
    }
    checks++;
    fails += !(fc.wave == brute_wave);
    auto fwaves = calculate_acyclic_graph_topological_sort_waves(fc.g);
    bool waves_ok = fwaves.node_count() == fc.wave_count;
    uintlen_t wave_sum{};
    for (uintlen_t k{}; k < fwaves.node_count(); ++k) {
      std::vector<uintlen_t> row(fwaves.get_row_of(k).begin(),
                                 fwaves.get_row_of(k).end());
      wave_sum += uintlen_t(row.size());
      std::vector<uintlen_t> want{};
      for (uintlen_t v{}; v < n; ++v)
        if (brute_wave[v] == k + 1)
          want.push_back(v);
      std::sort(row.begin(), row.end());
      waves_ok = waves_ok && row == want;
    }
    checks++;
    fails += !(waves_ok && wave_sum == live);
    {
      std::vector<int64_t> oracle(n, blocked_value_v);
      std::vector<uintlen_t> sweep(n, 0);
      for (uintlen_t v{}; v < n; ++v)
        sweep[v] = v;
      for (uintlen_t v{}; v < n; ++v) {
        uintlen_t j = uintlen_t(sheet_lcg(lcg) % n);
        std::swap(sweep[v], sweep[j]);
      }
      auto opnd = [&](const operand_t &o, bool &ready) -> int64_t {
        if (o.get<0>() == 0)
          return int64_t(o.get<1>());
        if (oracle[o.get<1>()] == blocked_value_v) {
          ready = false;
          return 0;
        }
        return oracle[o.get<1>()];
      };
      for (uintlen_t round{}; round < n + 2; ++round)
        for (uintlen_t idx{}; idx < n; ++idx) {
          uintlen_t v = sweep[idx];
          if (blocked[v] || oracle[v] != blocked_value_v)
            continue;
          auto [kind, l, op, r] = exp_forms[v];
          bool ready = true;
          if (kind == 0) {
            oracle[v] = opnd(l, ready);
          } else {
            int64_t a = opnd(l, ready), b = opnd(r, ready);
            if (ready)
              oracle[v] = op == '+' ? a + b : op == '-' ? a - b : a * b;
          }
        }
      checks++;
      fails += !(fc.vals == oracle);
    }
    {
      const uintlen_t pick = uintlen_t(sheet_lcg(lcg) % n);
      auto [kind, l, op, r] = exp_forms[pick];
      formula_t re{kind, l, op, r};
      checks++;
      fails += !(re == fsh.forms[pick]);
    }
  }
  for (uintlen_t iter{}; iter < 20; ++iter) {
    std::vector<std::string> exp_names{};
    std::vector<formula_t> exp_forms{};
    std::string joined{};
    const uintlen_t n = 2 + uintlen_t(sheet_lcg(lcg) % 5);
    for (uintlen_t i{}; i < n; ++i) {
      std::string name = "d" + std::to_string(i);
      exp_names.push_back(name);
      if (i)
        joined += '\n';
      joined += name + " = ";
      if ((sheet_lcg(lcg) % 10) < 3) {
        const uintlen_t v = uintlen_t(sheet_lcg(lcg) % 1000);
        joined += std::to_string(v);
        exp_forms.push_back(
            formula_t{0, operand_t{0, v}, ' ', operand_t{0, uintlen_t(0)}});
      } else {
        const uintlen_t a = uintlen_t(sheet_lcg(lcg) % 1000);
        const uintlen_t b = uintlen_t(sheet_lcg(lcg) % 1000);
        const char ops[3] = {'+', '-', '*'};
        const char op = char(ops[sheet_lcg(lcg) % 3]);
        joined += std::to_string(a);
        joined += ' ';
        joined += op;
        joined += ' ';
        joined += std::to_string(b);
        exp_forms.push_back(formula_t{1, operand_t{0, a}, op, operand_t{0, b}});
      }
    }
    sheet_t fsh{};
    std::string ferr{};
    const bool fok = fsh.parse(joined, ferr);
    checks++;
    fails += !(fok && ferr.empty() && fsh.names == exp_names &&
               fsh.forms == exp_forms);
    checks++;
    fails += !(fsh.refs.empty());
    cascade_t fc{fsh};
    bool vals_ok = fc.wave_count == 1;
    for (uintlen_t i{}; i < n; ++i)
      vals_ok = vals_ok && fc.vals[i] != blocked_value_v && fc.wave[i] == 1;
    checks++;
    fails += !vals_ok;
  }
  std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(facts.failed + fails);
}

inline void tui_ripplesheet_frame(uintlen_t frame, std::string &out) {
  using namespace ripplesheet_ns;
  frame = frame < 12 ? frame : 11;
  sheet_t sh{};
  std::string err{};
  sh.parse(sheet_source(), err);
  cascade_t cascade{sh};
  events_t ev{cascade.g};
  const uintlen_t n = uintlen_t(sh.names.size());
  std::vector<std::string> lines{};
  lines.reserve(24);
  emit(lines, std::string(80, '='));
  emit(lines,
       fmt_str(format(
           " RIPPLESHEET -- formulas to waves to values   frame {}/12"_view,
           frame)));
  emit(lines,
       " faces: graph/toposort_acyclic.hpp + tuple.hpp (+ byte_str format)");
  emit(lines, std::string(80, '-'));
  auto emit_value_grid = [&](const cascade_t &cc, uintlen_t up_to_wave) {
    for (uintlen_t half{}; half < 2; ++half) {
      std::string txt = "  ";
      for (uintlen_t c = half * 6; c < half * 6 + 6; ++c) {
        if (cc.wave[c] == 0)
          txt += fmt_str(format("{:<3} --     "_view, sv(sh.names[c])));
        else if (cc.wave[c] > up_to_wave)
          txt += fmt_str(format("{:<3} ..     "_view, sv(sh.names[c])));
        else
          txt += fmt_str(
              format("{:<3}{:>7} "_view, sv(sh.names[c]), int64_t(cc.vals[c])));
      }
      emit(lines, txt);
    }
  };
  if (frame == 0) {
    emit(lines, " the recipe -- 145 bytes of text, 12 formula lines:");
    emit(lines, "");
    for (const std::string &ln :
         {"A1 = 7", "B1 = A1 + 7", "C1 = A1 * 3", "W1 = A1 + 1", "D1 = B1 * C1",
          "E1 = B1 - C1", "F1 = D1 + E1", "G1 = F1 * 287", "H1 = G1 - A1",
          "X1 = Y1 + 1", "Y1 = X1 + 2", "Z1 = X1 + B1"})
      emit(lines, "   " + ln);
    emit(lines, "");
    emit(lines, " question: touch A1 -- what ripples, in what order?");
  } else if (frame == 1) {
    emit(lines, " step 1 -- the lexer turns every line into a tuple AST:");
    emit(lines, " (kind, left operand, op, right operand):");
    for (uintlen_t c{}; c < n; ++c)
      emit(lines, fmt_str(format("  {:>2} {:<4}"_view, c, sv(sh.names[c]))) +
                      "  " + formula_text(sh, c));
  } else if (frame == 2) {
    emit(lines, " step 2 -- every cell operand is an arc ref -> user (16):");
    for (uintlen_t u{}; u < n; ++u) {
      if (cascade.g.get_row_of(u).empty())
        continue;
      std::string txt = fmt_str(format("  {:<3}->"_view, sv(sh.names[u])));
      for (uintlen_t v : cascade.g.get_row_of(u))
        txt += " " + sh.names[v];
      emit(lines, txt);
    }
    emit(lines, "");
    {
      std::string txt = "  in-degree: ";
      for (uintlen_t v{}; v < n; ++v)
        txt += sh.names[v] + "=" + std::to_string(ev.in_degree[v]) + " ";
      emit(lines, txt);
    }
    emit(lines, " X1/Y1 point at each other: the circular reference.");
  } else if (frame == 3) {
    emit(lines, " step 3 -- Kahn waves: the ripple schedule (6 waves):");
    emit(lines, "");
    {
      auto waves = calculate_acyclic_graph_topological_sort_waves(cascade.g);
      for (uintlen_t k{}; k < waves.node_count(); ++k) {
        std::string txt = fmt_str(format("  wave {}: "_view, k + 1));
        for (uintlen_t v : waves.get_row_of(k))
          txt += sh.names[v] + " ";
        emit(lines, txt);
      }
    }
    emit(lines, "  blocked (wave 0): X1 Y1 Z1");
    emit(lines, "");
    emit(lines, "  order = A1 B1 C1 W1 D1 E1 F1 G1 H1 | -1 -1 -1");
    emit(lines, "  the -1 pads ride the tail: blocked cells never sort.");
  } else if (frame <= 9) {
    const uintlen_t wave_no = frame - 3;
    emit(lines, fmt_str(format(" ripple {}/6 -- wave {} enters:"_view, wave_no,
                               wave_no)));
    emit(lines, "");
    {
      auto waves = calculate_acyclic_graph_topological_sort_waves(cascade.g);
      for (uintlen_t v : waves.get_row_of(wave_no - 1))
        emit(lines, fmt_str(format("   {} -> {}"_view, sv(formula_text(sh, v)),
                                   int64_t(cascade.vals[v]))));
    }
    emit(lines, "");
    emit_value_grid(cascade, wave_no);
    emit(lines, "");
    uintlen_t lit{};
    for (uintlen_t c{}; c < n; ++c)
      lit += (cascade.wave[c] != 0 && cascade.wave[c] <= wave_no);
    emit(lines, fmt_str(format(" {} of 9 live cells lit after wave {}."_view,
                               lit, wave_no)));
  } else if (frame == 10) {
    emit(lines, " the blocked anatomy (the -1 tail of the order):");
    emit(lines, "");
    emit(lines, "  X1 = Y1 + 1     in-degree 1, residual 1: the arc from");
    emit(lines, "                  Y1 never drains -- neither can sort.");
    emit(lines, "  Z1 = X1 + B1    B1's arc DID drain (live source), but");
    emit(lines, "                  X1's arc is stuck: Z1 stays blocked.");
    emit(lines, "");
    emit(lines, "  edge_remove fired 13 of 16 arcs; the 3 cycle-side");
    emit(lines, "  arcs never came off. blocked cells keep the sentinel.");
    emit(lines, "");
    emit(lines, " downstream-of-a-cycle poisons too: that is the");
    emit(lines, " documented contract, honored as-is.");
  } else {
    emit(lines, " what-if: touch A1 = 8 and re-ripple:");
    emit(lines, "");
    {
      sheet_t touched = sh;
      touched.forms[0] = formula_t{0, operand_t{0, uintlen_t(8)}, ' ',
                                   operand_t{0, uintlen_t(0)}};
      cascade_t tc{touched};
      emit_value_grid(tc, 6);
      emit(lines, "");
      emit(lines, " all 9 live cells changed; F1 287 -> 351; the wave");
      emit(lines, " schedule itself did not move.");
    }
    emit(lines, "");
    emit(lines, " credits: toposort_acyclic (events/components/waves/");
    emit(lines, " sequenced) + mjz tuple_t ASTs + byte_str format.");
  }
  while (lines.size() < 21)
    emit(lines, "");
  emit(lines,
       fmt_str(format(" [{}{}] ripple {}"_view, sv(std::string(frame + 1, '#')),
                      sv(std::string(11 - frame, '.')), frame)));
  emit(lines, std::string(80, '='));
  emit(lines, " agent_f | strings+text as graphs | project 4/4: ripplesheet");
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
inline int
run_test_graph_users_tui_comp_agent_f_usage_ripplesheet(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_ripplesheet();
}
} // namespace mjz::graph_ns::test_ns

#endif
