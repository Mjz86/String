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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
*/
// usage_trianglenet.hpp -- TRIANGLENET ( the cartographer 's garret , the
// live re-run of the round-one contour loom ) : the triangulation desk .
// ten survey stations wired by sight-lines ; every station carries a seed
// band ( the lattice op ) ; THE KEYS rewire the net -- cut lines , graft
// lines , twist a line 's target , raise or lower a station 's band --
// and the WHOLE lattice cloth ( def_linear_analysis_result_t :: make )
// re-folds on EVERY keypress while the eager oracle ( make_oracle ) and
// the independent brute ( the removal-dominance idoms + the definition
// sweep ) re-draw the relief from scratch . the criterion : the three
// weavers weave ONE cloth .
#ifndef MJZ_SRC_TUI_LIVE_AGENT_D_TRIANGLENET_FILE_
#define MJZ_SRC_TUI_LIVE_AGENT_D_TRIANGLENET_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {
namespace tn_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using tn_draft_t = def_linear_analysis_result_t<version_t{}>;
using tn_def_t = tn_draft_t::def_t;
using tn_op_t = tn_def_t::op_flag_e;

/* the province : ten stations , eleven sight-lines . the origin ( d0 )
   keeps its impure floor ; the channel d6 aliases the origin ; the
   north face d8 reads the observatory d5 and the harbor d7 ( its POLY
   band LIFTS into the sage band -- the glow ) ; the glacier step d9
   hangs from the massif . */
inline constexpr uintlen_t tn_stations_v = 10;
inline const char *const tn_names_v[tn_stations_v] = {
    "origin", "cairn",   "pillar", "spire",  "plinth",
    "eyrie",  "channel", "harbor", "massif", "glacier"};
inline constexpr uintlen_t tn_base_ops_v[tn_stations_v] = {0, 1, 2, 3, 5,
                                                           6, 4, 7, 6, 1};
inline const uintlen_t tn_base_args_v[tn_stations_v] = {0, 1, 1, 1, 1,
                                                        2, 1, 1, 2, 1};
inline const uintlen_t tn_base_lines_v[11] = {0, 1, 1, 0, 3, 4, 0, 6, 5, 7, 8};
inline constexpr uintlen_t tn_max_lines_v = 4;

struct tn_state_t {
  uintlen_t focus{1}; // the theodolite station
  uintlen_t arm{0};   // the armed sight-line of the focus
  uintlen_t op[tn_stations_v]{};
  std::vector<std::vector<uintlen_t>> lines{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"the province pinned : ten stations , eleven lines"};
};

inline void tn_load(tn_state_t &st) noexcept {
  for (uintlen_t d = 0; d < tn_stations_v; ++d)
    st.op[d] = tn_base_ops_v[d];
  st.lines.assign(tn_stations_v, {});
  uintlen_t at = 0;
  for (uintlen_t d = 1; d < tn_stations_v; ++d)
    for (uintlen_t a = 0; a < tn_base_args_v[d]; a++)
      st.lines[d].push_back(tn_base_lines_v[at++]);
  st.focus = 1;
  st.arm = 0;
  st.quit = false;
  st.tick = 0;
  st.msg = "the province pinned : ten stations , eleven lines";
}

/* the seeds : station 0 is pinned impure ( the origin ) ; band 0 is a
   const ( its own intern index ) ; band 4 ( the alias ) points at the
   origin ; the rest seed with an unset target . */
inline tn_def_t tn_seed_of(uintlen_t d, uintlen_t op) noexcept {
  if (d == 0)
    return tn_def_t::make_impure();
  if (op == 0)
    return tn_def_t::make_const(1 + d);
  if (op == uintlen_t(tn_op_t::value_alias_op))
    return tn_def_t::make_value_alias(0);
  return tn_def_t::make_def(tn_def_t::invalid_target, tn_op_t(op));
}

inline std::vector<tn_def_t> tn_seeds_of(const tn_state_t &st) {
  std::vector<tn_def_t> seeds(tn_stations_v);
  for (uintlen_t d = 0; d < tn_stations_v; ++d)
    seeds[d] = tn_seed_of(d, st.op[d]);
  return seeds;
}

inline const char *tn_band_name(tn_op_t op) noexcept {
  switch (op) {
  case tn_op_t::impure_or_constlike_op:
    return "CONLIKE";
  case tn_op_t::args_only_added_op:
    return "ADDED";
  case tn_op_t::args_mult_by_consts_op:
    return "MULCN";
  case tn_op_t::linear_transformation_op:
    return "LINEAR";
  case tn_op_t::value_alias_op:
    return "ALIAS";
  case tn_op_t::select_merge_op:
    return "SELECT";
  case tn_op_t::mul_by_nonconst_op:
    return "POLY";
  case tn_op_t::general_pure_function_op:
    return "SAGE";
  }
  return "?";
}

inline char tn_band_glyph(tn_op_t op) noexcept {
  switch (op) {
  case tn_op_t::impure_or_constlike_op:
    return '~';
  case tn_op_t::args_only_added_op:
    return '+';
  case tn_op_t::args_mult_by_consts_op:
    return '*';
  case tn_op_t::linear_transformation_op:
    return '/';
  case tn_op_t::value_alias_op:
    return '=';
  case tn_op_t::select_merge_op:
    return '?';
  case tn_op_t::mul_by_nonconst_op:
    return 'A';
  case tn_op_t::general_pure_function_op:
    return 'M';
  }
  return '?';
}

/* the live cloth : the sweep + the eager oracle over the LIVE wiring .
   the criterion : one cloth . */
struct tn_view_t {
  tn_draft_t woven{};
  tn_draft_t eager{};
  bool criterion{};
  uintlen_t edges{};
  uintlen_t sage{};
};

inline void tn_recompute(const tn_state_t &st, tn_view_t &v) {
  v.edges = 0;
  for (uintlen_t d = 0; d < tn_stations_v; ++d)
    v.edges += st.lines[d].size();
  const traversal_result_t<> args = make_basic_forest<version_t{}>(st.lines);
  const std::vector<tn_def_t> seeds = tn_seeds_of(st);
  v.woven = tn_draft_t::make(args, seeds);
  v.eager = tn_draft_t::make_oracle(args, seeds);
  tn_draft_t settled = v.woven;
  tn_draft_t settled2 = v.eager;
  v.criterion = v.woven.analysis_of_def == v.eager.analysis_of_def &&
                !settled.update_operations() &&
                !settled2.update_operation_oracle();
  v.sage = 0;
  for (uintlen_t d = 0; d < tn_stations_v; ++d)
    v.sage += uintlen_t(v.woven.analysis_of_def[d].op() ==
                        tn_op_t::general_pure_function_op);
}

inline std::string tn_digest(const tn_state_t &st) noexcept {
  tn_view_t v;
  tn_recompute(st, v);
  std::string out = "[T] f";
  out += std::to_string(unsigned(st.focus));
  out += " a";
  out += std::to_string(unsigned(st.arm));
  out += " s";
  for (uintlen_t d = 0; d < tn_stations_v; ++d)
    out += char('0' + int(st.op[d]));
  out += " e";
  out += std::to_string(unsigned(v.edges));
  out += " M";
  out += std::to_string(unsigned(v.sage));
  out += " C";
  out += v.criterion ? '1' : '0';
  return out;
}

inline void tn_apply_key(tn_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    tn_load(st);
    st.msg = "the net resets -- the pinned province again";
    return;
  }
  const uintlen_t cnt = st.lines[st.focus].size();
  if (key == 'j' || key == 's' || key == '2') {
    st.focus = (st.focus + 1) % tn_stations_v;
    st.arm = 0;
    st.msg = std::string("the theodolite -> ") + tn_names_v[st.focus];
    return;
  }
  if (key == 'k' || key == 'w' || key == '8') {
    st.focus = (st.focus + tn_stations_v - 1) % tn_stations_v;
    st.arm = 0;
    st.msg = std::string("the theodolite -> ") + tn_names_v[st.focus];
    return;
  }
  if (key == 'h' || key == 'a' || key == '4') {
    if (cnt)
      st.arm = (st.arm + cnt - 1) % cnt;
    st.msg = "the arm walks the sight-lines";
    return;
  }
  if (key == 'l' || key == 'd' || key == '6') {
    if (cnt)
      st.arm = (st.arm + 1) % cnt;
    st.msg = "the arm walks the sight-lines";
    return;
  }
  if (key == 'o' || key == 'i') {
    if (st.focus == 0) {
      st.msg = "the origin keeps its impure floor";
      return;
    }
    st.op[st.focus] = (st.op[st.focus] + (key == 'o' ? 1u : 7u)) & 7u;
    st.msg = std::string(tn_names_v[st.focus]) + " takes the " +
             tn_band_name(tn_op_t(st.op[st.focus])) + " band";
    return;
  }
  if (key == 'x') {
    if (!cnt) {
      st.msg = "no sight-line to cut";
      return;
    }
    const uintlen_t cut = st.lines[st.focus][st.arm];
    st.lines[st.focus].erase(st.lines[st.focus].begin() +
                             std::ptrdiff_t(st.arm));
    if (st.lines[st.focus].size())
      st.arm %= st.lines[st.focus].size();
    else
      st.arm = 0;
    st.msg = std::string("the line ") + tn_names_v[st.focus] + " -> " +
             tn_names_v[cut] + " is cut";
    return;
  }
  if (key == 'g') {
    if (cnt >= tn_max_lines_v) {
      st.msg = "the desk holds four sight-lines at most";
      return;
    }
    const uintlen_t to = (st.focus + 1) % tn_stations_v;
    st.lines[st.focus].push_back(to);
    st.arm = uintlen_t(st.lines[st.focus].size() - 1);
    st.msg = std::string("a new line ") + tn_names_v[st.focus] + " -> " +
             tn_names_v[to];
    return;
  }
  if (key == 't') {
    if (!cnt) {
      st.msg = "no sight-line to twist";
      return;
    }
    const uintlen_t from = st.lines[st.focus][st.arm];
    const uintlen_t to = (from + 1) % tn_stations_v;
    st.lines[st.focus][st.arm] = to;
    st.msg = std::string("the line twists : ") + tn_names_v[from] + " -> " +
             tn_names_v[to];
    return;
  }
  // unknown keys are ignored ( no state , no flash )
}

/* ------------------------------------------------------------------ the
   independent brute : the removal-dominance idoms + the definition
   sweep , re-written plain ( the round-one oracle , re-seeded here for
   the live nets ) */
inline std::vector<std::vector<uintlen_t>>
tn_users_of(const std::vector<std::vector<uintlen_t>> &lines) noexcept {
  const uintlen_t n = uintlen_t(lines.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; d++)
    for (uintlen_t arg : lines[size_t(d)])
      users[size_t(arg)].push_back(d);
  return users;
}

inline bool tn_reach(const std::vector<std::vector<uintlen_t>> &users,
                     const std::vector<uintlen_t> &entries, uintlen_t banned,
                     uintlen_t want) noexcept {
  if (banned == want)
    return false;
  const uintlen_t n = uintlen_t(users.size());
  std::vector<uint8_t> seen(n, 0);
  std::vector<uintlen_t> stack{};
  for (uintlen_t e : entries) {
    if (e == banned)
      continue;
    if (!seen[size_t(e)]) {
      seen[size_t(e)] = 1;
      stack.push_back(e);
    }
  }
  while (!stack.empty()) {
    const uintlen_t v = stack.back();
    stack.pop_back();
    if (v == want)
      return true;
    for (uintlen_t u : users[size_t(v)]) {
      if (u == banned || seen[size_t(u)])
        continue;
      seen[size_t(u)] = 1;
      stack.push_back(u);
    }
  }
  return false;
}

inline std::vector<uintlen_t>
tn_brute_idoms(const std::vector<std::vector<uintlen_t>> &lines,
               const std::vector<tn_def_t> &seeds) noexcept {
  const uintlen_t n = uintlen_t(lines.size());
  const std::vector<std::vector<uintlen_t>> users = tn_users_of(lines);
  std::vector<uintlen_t> entries{};
  for (uintlen_t d = 0; d < n; d++)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
  std::vector<std::vector<uint8_t>> doms(n, std::vector<uint8_t>(n, 0));
  std::vector<uintlen_t> dom_cnt(n, 0);
  for (uintlen_t v = 0; v < n; v++) {
    doms[size_t(v)][size_t(v)] = 1;
    dom_cnt[size_t(v)] = 1;
    if (!tn_reach(users, entries, uintlen_t(-1), v))
      continue;
    for (uintlen_t x = 0; x < n; x++)
      if (x != v && !tn_reach(users, entries, x, v)) {
        doms[size_t(v)][size_t(x)] = 1;
        dom_cnt[size_t(v)]++;
      }
  }
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t v = 0; v < n; v++) {
    if (!tn_reach(users, entries, uintlen_t(-1), v))
      continue;
    uintlen_t best = v, cnt = 0;
    for (uintlen_t x = 0; x < n; x++) {
      if (x == v || !doms[size_t(v)][size_t(x)])
        continue;
      if (dom_cnt[size_t(x)] >= cnt) {
        cnt = dom_cnt[size_t(x)];
        best = x;
      }
    }
    idoms[size_t(v)] = best;
  }
  return idoms;
}

inline std::vector<uintlen_t>
tn_depths_of(const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; d++) {
    if (idoms[size_t(d)] == uintlen_t(-1))
      continue;
    std::vector<uintlen_t> chain{};
    uintlen_t v = d;
    while (depths[size_t(v)] == uintlen_t(-1) &&
           idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v) {
      chain.push_back(v);
      v = idoms[size_t(v)];
    }
    if (depths[size_t(v)] == uintlen_t(-1))
      depths[size_t(v)] = idoms[size_t(v)] == v ? 0u : uintlen_t(-1);
    const uintlen_t base = depths[size_t(v)];
    if (base != uintlen_t(-1))
      for (uintlen_t i = 0; i < chain.size(); i++)
        depths[size_t(chain[i])] = base + uintlen_t(chain.size() - i);
  }
  return depths;
}

inline tn_def_t tn_fold(const std::vector<std::vector<uintlen_t>> &lines,
                        const std::vector<tn_def_t> &cur,
                        const std::vector<uintlen_t> &idoms, uintlen_t d,
                        const tn_def_t old_def) noexcept {
  tn_def_t next = old_def;
  if (old_def.is_impure() || old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    return tn_def_t::make_def(tn_def_t::invalid_target, old_def.op());
  }
  const bool non_visited = uintlen_t(-1) == new_target;
  const bool was_consteval = old_def.is_constlike();
  if (non_visited) {
    if (was_consteval)
      return next;
    return tn_def_t::make_dependent_const();
  }
  if (was_consteval)
    return tn_def_t::make_uninitialized();
  if (old_def.target() != new_target)
    next.set_target(new_target);
  if (next.is_alias() && lines[size_t(d)].size() != 1)
    return tn_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t node_count = uintlen_t(lines.size());
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    const tn_def_t word = tn_fold(lines, cur, idoms, t, cur[size_t(t)]);
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    if (lines[size_t(t)].size() != 1)
      return tn_def_t::make_uninitialized();
    t = lines[size_t(t)].front();
  }
  return tn_def_t::make_dependent_const();
}

inline tn_def_t tn_classify(const std::vector<std::vector<uintlen_t>> &lines,
                            const std::vector<tn_def_t> &cur,
                            const std::vector<uintlen_t> &idoms,
                            const std::vector<uintlen_t> &depths,
                            uintlen_t d) noexcept {
  const tn_def_t next = tn_fold(lines, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  tn_op_t joined = next.op();
  std::vector<uint8_t> seen(lines.size(), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) noexcept {
    return tn_fold(lines, cur, idoms, x, cur[size_t(x)]);
  };
  for (uintlen_t arg : lines[size_t(d)]) {
    if (arg == d || arg == tgt)
      continue;
    if (folded(arg).is_unreducible())
      continue;
    wl.push_back(arg);
  }
  while (!wl.empty()) {
    const uintlen_t v = wl.back();
    wl.pop_back();
    if (seen[size_t(v)])
      continue;
    seen[size_t(v)] = 1;
    const tn_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = tn_def_t::join_op(joined, fv.op());
    for (uintlen_t u : lines[size_t(v)]) {
      if (seen[size_t(u)] || u == d)
        continue;
      if (folded(u).is_unreducible())
        continue;
      if (diving_min != uintlen_t(-1) && depths[size_t(u)] <= diving_min)
        continue;
      wl.push_back(u);
    }
  }
  return tn_def_t::make_def(next.target(), joined);
}

inline std::vector<tn_def_t>
tn_brute_words(const std::vector<std::vector<uintlen_t>> &lines,
               const std::vector<tn_def_t> &seeds,
               const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(lines.size());
  const std::vector<uintlen_t> depths = tn_depths_of(idoms);
  std::vector<tn_def_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const tn_def_t w = tn_classify(lines, cur, idoms, depths, d);
      if (w != cur[size_t(d)]) {
        cur[size_t(d)] = w;
        changed = true;
      }
    }
    if (!changed)
      break;
  }
  return cur;
}

/* ------------------------------------------------------------------ the
   render : 24 rows x 80 columns , recomputed per step from the live
   state ( the input bytes mutated the state ; the state effects the
   frame ) */
inline void tn_render(const tn_state_t &st, std::string &out) {
  out.clear();
  out += "\x1b[2J\x1b[H";
  char buf[96];
  std::snprintf(buf, sizeof buf,
                "TRIANGLENET -- the triangulation desk -- tick %llu",
                (unsigned long long)st.tick);
  dlv_row(out, buf);
  dlv_row(out, "keys: jk walk  hl arm  o/i band  x cut  g graft  t twist"
               "  r reset  q quit");
  dlv_row(out, std::string(" >> ") + st.msg.substr(0, 72));
  tn_view_t v;
  tn_recompute(st, v);
  for (uintlen_t d = 0; d < tn_stations_v; ++d) {
    const tn_def_t word = v.woven.analysis_of_def[d];
    const bool drowned = word.is_uninitialized();
    std::string tstr =
        word.has_target() ? std::to_string(word.target()) : std::string("--");
    while (tstr.size() < 2)
      tstr = "0" + tstr;
    std::string ln = "(";
    for (uintlen_t a = 0; a < st.lines[d].size(); a++) {
      if (a)
        ln += ',';
      ln += std::to_string(unsigned(st.lines[d][a]));
    }
    ln += ')';
    std::snprintf(
        buf, sizeof buf, "d%02llu %-8s seed:%c t:%s %-6s z%-2llu arm:%02llu %s",
        (unsigned long long)d, tn_names_v[d], tn_band_glyph(tn_op_t(st.op[d])),
        tstr.c_str(), drowned ? "UNINIT" : tn_band_name(word.op()),
        (unsigned long long)v.woven.dominance_depth()[d],
        (unsigned long long)st.arm, ln.c_str());
    std::string line = d == st.focus ? ">> " : "   ";
    line += buf;
    if (d == st.focus)
      line += " <== theodolite";
    dlv_row(out, line);
  }
  dlv_row(out, "");
  dlv_row(out, std::string("criterion : make()==make_oracle() ... ") +
                   (v.criterion ? "ONE CLOTH" : "TORN"));
  dlv_row(out, "the woven cloth re-folds on EVERY key -- cause and effect");
  dlv_bar(out, "the warp ( woven stations )", v.woven.total_nonconst_count,
          tn_stations_v, '#');
  dlv_bar(out, "the weft ( sight-lines )", v.edges, 16, '-');
  dlv_row(out, "bands: ~ con + add * mul / lin = alias ? sel A poly M sage");
  dlv_row(out, tn_digest(st));
  while (std::ranges::count(out, '\n') < int(dlv_frame_rows_v))
    dlv_row(out, "");
}

} // namespace tn_detail

/* the app face : the closure 's captures ARE the state . */
inline tui_app_t make_trianglenet_app() noexcept {
  tn_detail::tn_state_t st{};
  tn_detail::tn_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      tn_detail::tn_apply_key(st, key);
    ++st.tick;
    tn_detail::tn_render(st, io);
    if (st.quit) {
      const std::string bye = "TRIANGLENET closed -- the cloth keeps its bands";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

/* ------------------------------------------------------------------ the
   suite : the pinned facts + the self-fuzz + the frame audit */
inline int run_trianglenet() {
  using namespace tn_detail;
  dlv_facts_t facts{"trianglenet"};
  const std::vector<std::vector<uintlen_t>> base = [] {
    std::vector<std::vector<uintlen_t>> rows(tn_stations_v);
    uintlen_t at = 0;
    for (uintlen_t d = 1; d < tn_stations_v; d++)
      for (uintlen_t a = 0; a < tn_base_args_v[d]; a++)
        rows[size_t(d)].push_back(tn_base_lines_v[at++]);
    return rows;
  }();
  const traversal_result_t<> base_args = make_basic_forest<version_t{}>(base);
  const std::vector<tn_def_t> seeds = [] {
    std::vector<tn_def_t> s(tn_stations_v);
    for (uintlen_t d = 0; d < tn_stations_v; d++)
      s[size_t(d)] = tn_seed_of(d, tn_base_ops_v[d]);
    return s;
  }();
  const tn_draft_t woven = tn_draft_t::make(base_args, seeds);
  const tn_draft_t eager = tn_draft_t::make_oracle(base_args, seeds);
  const tn_def_t *w = woven.analysis_of_def.data();

  facts.check_val("the province owns ten stations",
                  woven.imidiate_dependancies_of_def.node_count(), 10);
  facts.check_val("wired by eleven sight-lines",
                  woven.imidiate_dependancies_of_def.edge_count(), 11);
  facts.check("the sight-line table is a clean graph (is_graph)",
              woven.imidiate_dependancies_of_def.is_graph());
  facts.check("THE CRITERION : the sweep and the eager oracle weave ONE cloth",
              woven.analysis_of_def == eager.analysis_of_def);

  facts.check(
      "the origin keeps its impure floor ( target 0 , the IMPURE band )",
      w[0].is_impure() && w[0].target() == 0);
  facts.check("the cairn hangs from the origin ( ADD band )",
              w[1].target() == 0 && w[1].op() == tn_op_t::args_only_added_op);
  facts.check("the pillar hangs from the cairn ( MULCN band )",
              w[2].target() == 1 &&
                  w[2].op() == tn_op_t::args_mult_by_consts_op);
  facts.check("the spire hangs from the cairn and keeps LINEAR",
              w[3].target() == 1 &&
                  w[3].op() == tn_op_t::linear_transformation_op);
  facts.check("the plinth keeps its SELECT off the origin",
              w[4].target() == 0 && w[4].op() == tn_op_t::select_merge_op);
  facts.check("the eyrie LIFTS into the SAGE band ( the glow )",
              w[5].target() == 0 &&
                  w[5].op() == tn_op_t::general_pure_function_op);
  facts.check("the channel aliases the origin ( one-line copy contract )",
              w[6].is_alias() && w[6].target() == 0 &&
                  woven.get_def_alias(6) == 0);
  facts.check("the harbor rides the channel to the origin ( copy collapse )",
              w[7].target() == 0 &&
                  w[7].op() == tn_op_t::general_pure_function_op);
  facts.check("the massif glows SAGE off the origin",
              w[8].target() == 0 &&
                  w[8].op() == tn_op_t::general_pure_function_op);
  facts.check("the glacier step hangs from the massif ( ADD )",
              w[9].target() == 8 && w[9].op() == tn_op_t::args_only_added_op);

  facts.check_val("the cloth 's deepest contour chain",
                  woven.dominance_max_depth, 3);
  facts.check_val("the glacier 's contour depth is the deepest",
                  woven.dominance_depth()[9], 3);
  facts.check_val("the origin 's own contour depth is 1",
                  woven.dominance_depth()[0], 1);
  {
    uintlen_t sage_band = 0;
    for (uintlen_t d = 0; d < tn_stations_v; d++)
      sage_band += uintlen_t(w[d].op() == tn_op_t::general_pure_function_op);
    facts.check_val("the SAGE census : eyrie , harbor , massif", sage_band, 3);
    facts.check_val("the cloth counts ten non-const words",
                    woven.total_nonconst_count, 10);
  }
  {
    tn_state_t st{};
    tn_load(st);
    facts.check("the baseline digest is pinned",
                tn_digest(st) ==
                    std::string("[T] f1 a0 s0123564761 e11 M3 C1"));
  }

  /* the lattice vocabulary : the join table + the packed-lattice face */
  facts.check("the spire rule : join ( ADDED , MULCN ) = LINEAR",
              tn_def_t::join_op(tn_op_t::args_only_added_op,
                                tn_op_t::args_mult_by_consts_op) ==
                  tn_op_t::linear_transformation_op);
  facts.check("the phi lift : join ( SELECT , ADDED ) = SAGE",
              tn_def_t::join_op(tn_op_t::select_merge_op,
                                tn_op_t::args_only_added_op) ==
                  tn_op_t::general_pure_function_op);
  facts.check("the constlike bottom : join ( IMPURE , SAGE ) = SAGE",
              tn_def_t::join_op(tn_op_t::impure_or_constlike_op,
                                tn_op_t::general_pure_function_op) ==
                  tn_op_t::general_pure_function_op);
  facts.check(
      "the alias rule : join ( ALIAS , SELECT ) = SELECT",
      tn_def_t::join_op(tn_op_t::value_alias_op, tn_op_t::select_merge_op) ==
          tn_op_t::select_merge_op);
  facts.check("the ladder max : join ( LINEAR , POLY ) = POLY",
              tn_def_t::join_op(tn_op_t::linear_transformation_op,
                                tn_op_t::mul_by_nonconst_op) ==
                  tn_op_t::mul_by_nonconst_op);
  facts.check("the packed-lattice face agrees with the join table",
              tn_def_t::join_lattice(uint8_t(
                  tn_def_t::make_lattice(tn_op_t::args_only_added_op) |
                  tn_def_t::make_lattice(tn_op_t::args_mult_by_consts_op))) ==
                  tn_op_t::linear_transformation_op);
  facts.check("the join is commutative on the pinned pair ( SEL , ADD )",
              tn_def_t::join_op(tn_op_t::select_merge_op,
                                tn_op_t::args_only_added_op) ==
                  tn_def_t::join_op(tn_op_t::args_only_added_op,
                                    tn_op_t::select_merge_op));
  facts.check("the join is idempotent on the SAGE band",
              tn_def_t::join_op(tn_op_t::general_pure_function_op,
                                tn_op_t::general_pure_function_op) ==
                  tn_op_t::general_pure_function_op);

  /* the interactive gates : the keys mutate the state , the state
     effects the frame */
  const char *why = "";
  {
    std::string fa{}, fb{}, fc{}, fd{};
    tui_app_t a = make_trianglenet_app();
    tui_app_t b = make_trianglenet_app();
    tui_app_t c = make_trianglenet_app();
    tui_app_t d = make_trianglenet_app();
    tui_host_t::run_scripted(a, "o", 2, fa);
    tui_host_t::run_scripted(b, "x", 2, fb);
    tui_host_t::run_scripted(c, "g", 2, fc);
    tui_host_t::run_scripted(d, "t", 2, fd);
    facts.check("script 'o' vs 'x' answer different frame streams", fa != fb);
    facts.check("script 'o' vs 'g' answer different frame streams", fa != fc);
    facts.check("script 'x' vs 't' answer different frame streams", fb != fd);
    facts.check("script 'o' audits as 3 clean 24x80 frames",
                dlv_audit_frames(fa, 3, why));
    facts.check("'o' raises the cairn into the MULCN band ( digest pins )",
                dlv_last_digest(fa, "T") ==
                    std::string("[T] f1 a0 s0223564761 e11 M3 C1"));
    facts.check(
        "'x' cuts the cairn 's sight-line ( e drops to 10 , the glow dims )",
        dlv_last_digest(fb, "T") ==
            std::string("[T] f1 a0 s0123564761 e10 M2 C1"));
    facts.check("'g' grafts the cairn -> pillar ( e lifts to 12 )",
                dlv_last_digest(fc, "T") ==
                    std::string("[T] f1 a1 s0123564761 e12 M3 C1"));
    facts.check("'t' twists the cairn 's line onto itself ( a self-loop )",
                dlv_last_digest(fd, "T") ==
                    std::string("[T] f1 a0 s0123564761 e11 M2 C1"));
  }
  {
    std::string fr{};
    tui_app_t a = make_trianglenet_app();
    tui_host_t::run_scripted(a, "ojkxgtoir", 2, fr);
    facts.check("a nine-key scramble audits as 11 clean frames",
                dlv_audit_frames(fr, 11, why));
    facts.check("reset after the scramble answers the pinned digest",
                dlv_last_digest(fr, "T") ==
                    std::string("[T] f1 a0 s0123564761 e11 M3 C1"));
  }
  {
    std::string fz{};
    tui_app_t a = make_trianglenet_app();
    tui_host_t::run_scripted(a, "zyz19", 1, fz);
    facts.check("unknown keys leave the state alone",
                dlv_last_digest(fz, "T") ==
                    std::string("[T] f1 a0 s0123564761 e11 M3 C1"));
  }
  {
    std::string fq{};
    tui_app_t a = make_trianglenet_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    facts.check("'q' quits on its own step ( steps == 0 )", steps == 0);
    facts.check("the quitting step streams no frame", fq.empty());
  }
  {
    std::string fe{};
    tui_app_t a = make_trianglenet_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    facts.check("three idle ticks render three clean frames",
                dlv_audit_frames(fe, 3, why));
    facts.check("idle ticks keep the pinned digest",
                dlv_last_digest(fe, "T") ==
                    std::string("[T] f1 a0 s0123564761 e11 M3 C1"));
  }
  {
    std::string fk{};
    tui_app_t a = make_trianglenet_app();
    tui_host_t::run_scripted(a, "kji", 1, fk);
    facts.check("'kji' walks the theodolite and lowers the cairn 's band",
                dlv_last_digest(fk, "T") ==
                    std::string("[T] f1 a0 s0023564761 e11 M3 C1"));
  }
  {
    std::string fp{};
    tui_app_t a = make_trianglenet_app();
    tui_host_t host{};
    std::string cap{};
    host.run_piped(a, "o", 12, cap);
    facts.check("the piped capture holds whole frames only",
                cap.size() % dlv_frame_bytes_v == 0);
    facts.check("the piped capture starts with the clear-screen escape",
                cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    facts.check("the piped capture holds >= 3 frames",
                cap.size() / dlv_frame_bytes_v >= 3);
    facts.check(
        "the piped last frame lands the 'o' digest or the pre-race baseline",
        dlv_last_digest(cap, "T") ==
                std::string("[T] f1 a0 s0223564761 e11 M3 C1") ||
            dlv_last_digest(cap, "T") ==
                std::string("[T] f1 a0 s0123564761 e11 M3 C1"));
  }
  {
    /* the drowned lesson : a const band reading the impure origin goes
       uninitialized ( the station drowns ) */
    tn_state_t st{};
    tn_load(st);
    st.op[2] = 0; // the pillar takes a const band , still reading the cairn
    const traversal_result_t<> drown_args =
        make_basic_forest<version_t{}>(st.lines);
    const tn_draft_t drown = tn_draft_t::make(drown_args, tn_seeds_of(st));
    facts.check("a const band reading down the impure chain drowns ( uninit )",
                drown.analysis_of_def[2].is_uninitialized());
    facts.check("an ALIAS seed with two lines drowns too ( the contract )", [] {
      tn_state_t s{};
      tn_load(s);
      s.lines[6].push_back(1); // the channel gains a second line
      const traversal_result_t<> ch_args =
          make_basic_forest<version_t{}>(s.lines);
      const tn_draft_t d = tn_draft_t::make(ch_args, tn_seeds_of(s));
      return d.analysis_of_def[6].is_uninitialized();
    }());
  }

  /* the self-fuzz : the sweep vs the eager oracle vs the removal-idom
     brute on LCG nets ( cyclic + acyclic + tideless ) , plus whole
     random key scripts replayed app-vs-model */
  {
    dlv_fuzz_t fuzz;
    dlv_rng_t rng;
    const char pool[12] = {'h', 'j', 'k', 'l', 'o', 'i',
                           'x', 'g', 't', 'r', 'z', 'y'};
    for (uintlen_t trial = 0; trial < 260; ++trial) {
      const uintlen_t n = 4 + rng.pick(7);
      const bool cyclic = (rng.pick(4) == 0);
      const bool tideless = (trial % 13 == 0);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<tn_def_t> draws(n);
      for (uintlen_t d = 0; d < n; d++) {
        const uintlen_t argc = d ? rng.pick(4) : uintlen_t{};
        for (uintlen_t a = 0; a < argc; a++)
          rows[size_t(d)].push_back(cyclic ? rng.pick(n) : rng.pick(d + 1));
        if (d == 0 && !tideless) {
          draws[0] = tn_def_t::make_impure();
          continue;
        }
        const uintlen_t op = rng.pick(8);
        draws[size_t(d)] =
            op == 0 ? tn_def_t::make_const(1 + rng.pick(6))
                    : (op == 4 ? tn_def_t::make_value_alias(rng.pick(n))
                               : tn_def_t::make_def(tn_def_t::invalid_target,
                                                    tn_op_t(op)));
      }
      const traversal_result_t<> fargs = make_basic_forest<version_t{}>(rows);
      tn_draft_t sweep = tn_draft_t::make(fargs, draws);
      const tn_draft_t oracle = tn_draft_t::make_oracle(fargs, draws);
      const std::vector<uintlen_t> idoms = tn_brute_idoms(rows, draws);
      const std::vector<tn_def_t> brute = tn_brute_words(rows, draws, idoms);
      for (uintlen_t d = 0; d < n; d++) {
        fuzz.note(sweep.analysis_of_def[size_t(d)] ==
                  oracle.analysis_of_def[size_t(d)]);
        fuzz.note(sweep.analysis_of_def[size_t(d)] == brute[size_t(d)]);
      }
      tn_draft_t sweep2 = sweep;
      fuzz.note(!sweep.update_operations() &&
                !sweep2.update_operation_oracle());
      {
        const std::vector<std::vector<uintlen_t>> users = tn_users_of(rows);
        const traversal_result_t<> users_forest =
            make_basic_forest<version_t{}>(users);
        const std::vector<uintlen_t> lib_idoms =
            calculate_dominators_from_entries<version_t{}>(
                users_forest.node_index_range() |
                    std::views::filter([&draws](uintlen_t d) noexcept {
                      return draws[size_t(d)].is_impure();
                    }),
                users_forest);
        fuzz.note(lib_idoms == idoms);
      }
      /* the app-vs-model replay : the model walks ITS OWN key rules and
         re-folds through the brute words -- the digest must agree */
      if ((trial & 3u) == 0u) {
        std::string script{};
        const uintlen_t len = uintlen_t(1 + rng.pick(20));
        for (uintlen_t i = 0; i < len; i++)
          script += pool[rng.pick(12)];
        tui_app_t app = make_trianglenet_app();
        std::string frames{};
        tui_host_t::run_scripted(app, script, 1, frames);
        tn_state_t m{};
        tn_load(m);
        for (const char k : script) {
          const uintlen_t cnt = m.lines[m.focus].size();
          if (k == 'r')
            tn_load(m);
          else if (k == 'q')
            m.quit = true;
          else if (k == 'j' || k == 's' || k == '2') {
            m.focus = (m.focus + 1) % tn_stations_v;
            m.arm = 0;
          } else if (k == 'k' || k == 'w' || k == '8') {
            m.focus = (m.focus + tn_stations_v - 1) % tn_stations_v;
            m.arm = 0;
          } else if (k == 'h' || k == 'a' || k == '4') {
            if (cnt)
              m.arm = (m.arm + cnt - 1) % cnt;
          } else if (k == 'l' || k == 'd' || k == '6') {
            if (cnt)
              m.arm = (m.arm + 1) % cnt;
          } else if (k == 'o' || k == 'i') {
            if (m.focus)
              m.op[m.focus] = (m.op[m.focus] + (k == 'o' ? 1u : 7u)) & 7u;
          } else if (k == 'x') {
            if (cnt) {
              m.lines[m.focus].erase(m.lines[m.focus].begin() +
                                     std::ptrdiff_t(m.arm));
              m.arm =
                  m.lines[m.focus].size() ? m.arm % m.lines[m.focus].size() : 0;
            }
          } else if (k == 'g') {
            if (cnt < tn_max_lines_v) {
              m.lines[m.focus].push_back((m.focus + 1) % tn_stations_v);
              m.arm = uintlen_t(m.lines[m.focus].size() - 1);
            }
          } else if (k == 't') {
            if (cnt)
              m.lines[m.focus][m.arm] =
                  (m.lines[m.focus][m.arm] + 1) % tn_stations_v;
          }
        }
        /* the model 's digest from ITS OWN brute fold */
        const std::vector<tn_def_t> mseeds = tn_seeds_of(m);
        const std::vector<uintlen_t> midoms = tn_brute_idoms(m.lines, mseeds);
        const std::vector<tn_def_t> mwords =
            tn_brute_words(m.lines, mseeds, midoms);
        uintlen_t me = 0, msage = 0;
        for (uintlen_t d = 0; d < tn_stations_v; d++) {
          me += m.lines[d].size();
          msage +=
              uintlen_t(mwords[d].op() == tn_op_t::general_pure_function_op);
        }
        std::string want = "[T] f";
        want += std::to_string(unsigned(m.focus));
        want += " a";
        want += std::to_string(unsigned(m.arm));
        want += " s";
        for (uintlen_t d = 0; d < tn_stations_v; d++)
          want += char('0' + int(m.op[d]));
        want += " e";
        want += std::to_string(unsigned(me));
        want += " M";
        want += std::to_string(unsigned(msage));
        want += " C1";
        fuzz.note(dlv_last_digest(frames, "T") == want);
        fuzz.note(frames.size() % dlv_frame_bytes_v == 0);
      }
    }
    fuzz.finish("trianglenet");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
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
run_test_graph_users_tui_live_comp_agent_d_usage_trianglenet(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_trianglenet();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_AGENT_D_TRIANGLENET_FILE_
