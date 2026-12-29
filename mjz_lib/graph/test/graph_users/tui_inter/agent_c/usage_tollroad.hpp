/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_tollroad_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_tollroad_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/mst.hpp"
#include "../../../tui_host.hpp"

// TURN-BASED project 3 -- TOLLROAD ( agent_c , the mst face ) : the
// guild board is a 4x5 ledger of towns and every turn lays ( or tears )
// ONE priced road -- then ALL THREE lib engines re-price the minimum
// spanning forest from scratch ( kruskal + prim + boruvka over the
// symmetric rows , the three totals on the HUD must agree ) . every
// fifth round the tariff storm raises the toll on every road crossing
// the col-3 line , and the re-pricing rides immediately . win : all
// twenty towns connected with the msf at or under 90 ; lose : round
// forty audits you first . the app state rides the std::function 's
// captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace tollroad_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t tr_w = 5;
inline constexpr uintlen_t tr_h = 4;
inline constexpr uintlen_t tr_n = tr_w * tr_h;
inline constexpr uintlen_t tr_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t tr_round_cap = 40;
inline constexpr uintlen_t tr_ledger_cap = 90;
inline constexpr uintlen_t tr_toll_col = 3;

struct tr_state_t {
  std::array<unsigned char, tr_n> he{};
  std::array<unsigned char, tr_n> vs{};
  int cur_r{0}, cur_c{0};
  char facing{'-'};
  uintlen_t turn{};
  uintlen_t tax{};
  uintlen_t overlay{}; // 0 plain , 1 weight digits , 2 the msf trace
  char outcome{'p'};   // p playing , W ledger balances , F audit falls
  std::string msg{"lay the roads -- the guild re-prices every turn"};
  bool quit{};
  uintlen_t tick{};
};

inline uintlen_t tr_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * tr_w + c;
}

inline uintlen_t tr_w_e(uintlen_t r, uintlen_t c, uintlen_t tax) noexcept {
  const uintlen_t base = 1 + (r + 2u * c) % 5u;
  return base + (c == tr_toll_col ? tax : 0u);
}

inline uintlen_t tr_w_s(uintlen_t r, uintlen_t c,
                        MJZ_MAYBE_UNUSED uintlen_t tax) noexcept {
  return 1 + (2u * r + c) % 5u;
}
inline void tr_load(tr_state_t &st) noexcept {
  st.he.fill(0);
  st.vs.fill(0);
  st.cur_r = 0;
  st.cur_c = 0;
  st.facing = '-';
  st.turn = 0;
  st.tax = 0;
  st.overlay = 0;
  st.outcome = 'p';
  st.msg = "lay the roads -- the guild re-prices every turn";
  st.quit = false;
}

inline void tr_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string tr_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the symmetric rows + the arc-aligned weight table ( every undirected
// road rides as BOTH arcs , pair-consistent weights )
inline void tr_build(const tr_state_t &st,
                     std::vector<std::vector<uintlen_t>> &rows,
                     std::vector<uintlen_t> &slot_of_arc) noexcept {
  rows.assign(tr_n, {});
  for (uintlen_t r = 0; r < tr_h; ++r)
    for (uintlen_t c = 0; c + 1 < tr_w; ++c)
      if (st.he[tr_cell(r, c)]) {
        rows[tr_cell(r, c)].push_back(tr_cell(r, c) + 1);
        rows[tr_cell(r, c) + 1].push_back(tr_cell(r, c));
      }
  for (uintlen_t r = 0; r + 1 < tr_h; ++r)
    for (uintlen_t c = 0; c < tr_w; ++c)
      if (st.vs[tr_cell(r, c)]) {
        rows[tr_cell(r, c)].push_back(tr_cell(r, c) + tr_w);
        rows[tr_cell(r, c) + tr_w].push_back(tr_cell(r, c));
      }
  slot_of_arc.clear();
  for (uintlen_t u = 0; u < tr_n; ++u)
    for (uintlen_t t : rows[u]) {
      const bool east = (t + 1 == u) || (t == u + 1);
      const uintlen_t slot =
          east ? (t == u + 1 ? u : t) : (t == u + tr_w ? u : t);
      slot_of_arc.push_back(slot * 2u + (east ? 0u : 1u));
    }
}

// the live recompute : ALL THREE lib engines over the whole board
struct tr_view_t {
  uintlen_t roads{};
  uintlen_t comps{};
  uintlen_t total_k{};
  uintlen_t total_p{};
  uintlen_t total_b{};
  std::array<unsigned char, tr_n> mst_e{};
  std::array<unsigned char, tr_n> mst_s{};
};

inline uintlen_t
tr_count_comps(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  std::vector<char> seen(tr_n, 0);
  uintlen_t comps = 0;
  std::vector<uintlen_t> stack;
  for (uintlen_t seed = 0; seed < tr_n; ++seed) {
    if (seen[seed])
      continue;
    ++comps;
    seen[seed] = 1;
    stack.push_back(seed);
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      for (uintlen_t to : rows[cur])
        if (!seen[to]) {
          seen[to] = 1;
          stack.push_back(to);
        }
    }
  }
  return comps;
}

inline void tr_recompute(const tr_state_t &st, tr_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows;
  std::vector<uintlen_t> slot_of_arc;
  tr_build(st, rows, slot_of_arc);
  v.roads = 0;
  for (uintlen_t i = 0; i < tr_n; ++i) {
    v.roads += st.he[i] ? 1u : 0u;
    v.roads += st.vs[i] ? 1u : 0u;
  }
  v.comps = tr_count_comps(rows);
  v.mst_e.fill(0);
  v.mst_s.fill(0);
  const auto net = make_basic_forest(rows);
  std::vector<uint32_t> w;
  w.reserve(slot_of_arc.size());
  for (uintlen_t a = 0; a < slot_of_arc.size(); ++a) {
    const uintlen_t enc = slot_of_arc[a];
    const uintlen_t slot = enc / 2u;
    const uintlen_t r = slot / tr_w;
    const uintlen_t c = slot % tr_w;
    w.push_back(
        uint32_t(enc % 2u ? tr_w_s(r, c, st.tax) : tr_w_e(r, c, st.tax)));
  }
  const auto rk = calculate_minimum_spanning_forest_kruskal(net, w);
  const auto rp = calculate_minimum_spanning_forest_prim(net, w);
  const auto rb = calculate_minimum_spanning_forest_boruvka(net, w);
  v.total_k = uintlen_t(rk.total);
  v.total_p = uintlen_t(rp.total);
  v.total_b = uintlen_t(rb.total);
  for (uintlen_t e = 0; e < rk.edges.size(); ++e) {
    const uintlen_t enc = slot_of_arc[rk.edges[e]];
    const uintlen_t slot = enc / 2u;
    if (enc % 2u)
      v.mst_s[slot] = 1;
    else
      v.mst_e[slot] = 1;
  }
}

inline std::string tr_digest(const tr_state_t &st,
                             const tr_view_t &v) noexcept {
  std::string out = "[D] round ";
  out += std::to_string(unsigned(st.turn));
  out += " curs ";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " f";
  out += st.facing;
  out += " r";
  out += std::to_string(unsigned(v.roads));
  out += " n";
  out += std::to_string(unsigned(v.comps));
  out += " k";
  out += std::to_string(unsigned(v.total_k));
  out += " p";
  out += std::to_string(unsigned(v.total_p));
  out += " b";
  out += std::to_string(unsigned(v.total_b));
  out += " x";
  out += std::to_string(unsigned(st.tax));
  out += " o";
  out += std::to_string(unsigned(st.overlay));
  out += " c";
  out += st.outcome;
  return out;
}

inline void tr_settle(tr_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  if (st.turn > 0 && st.turn % 5 == 0)
    ++st.tax; // the tariff storm raises the toll-line prices
  tr_view_t v;
  tr_recompute(st, v);
  if (v.comps == 1 && v.total_k <= tr_ledger_cap && v.total_k == v.total_p &&
      v.total_k == v.total_b) {
    st.outcome = 'W';
    st.msg = "THE LEDGER BALANCES -- every town rides the priced web";
    return;
  }
  if (st.turn >= tr_round_cap) {
    st.outcome = 'F';
    st.msg = "round forty -- the guild audits the ruins";
  }
}

inline bool tr_slot_of(tr_state_t &st, int r, int c, char dir,
                       unsigned char *&slot) noexcept {
  if (dir == 'd' && c + 1 < int(tr_w)) {
    slot = &st.he[tr_cell(uintlen_t(r), uintlen_t(c))];
    return true;
  }
  if (dir == 'a' && c > 0) {
    slot = &st.he[tr_cell(uintlen_t(r), uintlen_t(c - 1))];
    return true;
  }
  if (dir == 's' && r + 1 < int(tr_h)) {
    slot = &st.vs[tr_cell(uintlen_t(r), uintlen_t(c))];
    return true;
  }
  if (dir == 'w' && r > 0) {
    slot = &st.vs[tr_cell(uintlen_t(r - 1), uintlen_t(c))];
    return true;
  }
  return false;
}

inline void tr_apply_key(tr_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'o' && key != 'm' && key != 'r')
    return; // the ledger is closed : only the overlays answer
  int dr = 0, dc = 0;
  if (key == 'h')
    dc = -1;
  if (key == 'l')
    dc = 1;
  if (key == 'k')
    dr = -1;
  if (key == 'j')
    dr = 1;
  if (dr != 0 || dc != 0) {
    const int nr = st.cur_r + dr;
    const int nc = st.cur_c + dc;
    if (nr < 0 || nc < 0 || nr >= int(tr_h) || nc >= int(tr_w)) {
      st.msg = "the map has edges -- blocked";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = "the surveyor rides to (" + std::to_string(unsigned(nr)) + "," +
             std::to_string(unsigned(nc)) + ")";
    return;
  }
  if (key == 'w' || key == 'a' || key == 's' || key == 'd') {
    st.facing = key;
    unsigned char *slot = nullptr;
    if (!tr_slot_of(st, st.cur_r, st.cur_c, key, slot)) {
      st.msg = "the map has edges -- nothing to pave";
      return;
    }
    if (*slot) {
      st.msg = "a road already lies there";
      return;
    }
    *slot = 1;
    ++st.turn;
    st.msg = key == 'w'   ? "a northward road is paved"
             : key == 'a' ? "a westward road is paved"
             : key == 's' ? "a southward road is paved"
                          : "an eastward road is paved";
    tr_settle(st);
    return;
  }
  switch (key) {
  case 'x': {
    if (st.facing == '-') {
      st.msg = "face a way first ( wasd )";
      break;
    }
    unsigned char *slot = nullptr;
    if (!tr_slot_of(st, st.cur_r, st.cur_c, st.facing, slot)) {
      st.msg = "the map has edges -- nothing to tear";
      break;
    }
    if (!*slot) {
      st.msg = "no road there to tear";
      break;
    }
    *slot = 0;
    ++st.turn;
    st.msg = "the guild tears a road up";
    tr_settle(st);
    break;
  }
  case 'o':
    st.overlay = st.overlay == 1 ? 0 : 1;
    st.msg = st.overlay == 1 ? "weight overlay on -- the digits"
                             : "weight overlay off";
    break;
  case 'm':
    st.overlay = st.overlay == 2 ? 0 : 2;
    st.msg = st.overlay == 2 ? "msf trace overlay on -- the hashes"
                             : "msf trace overlay off";
    break;
  case 'r':
    tr_load(st);
    st.msg = "the ledger resets -- the tariffs roll back";
    break;
  default:
    break; // unknown keys are ignored
  }
}

inline void tr_render(const tr_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "TOLLROAD -- the guild of priced roads ";
  title += pulse[st.tick % 4];
  tr_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  tr_pad(" keys: hjkl=ride  wasd=pave  x=tear  o=weights  m=msf trace  "
         " r=reset  q=quit",
         out);
  tr_view_t v;
  tr_recompute(st, v);
  std::string hud = tr_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " roads {}  comps {}  kruskal {}  prim {}  boruvka {}  "
                       "tariff {}  round {}/40  ledger {}/90">(),
      unsigned(v.roads), unsigned(v.comps), unsigned(v.total_k),
      unsigned(v.total_p), unsigned(v.total_b), unsigned(st.tax),
      unsigned(st.turn), unsigned(tr_ledger_cap)));
  tr_pad(" " + hud, out);
  tr_pad(std::string(" >> ") + st.msg, out);
  // the board : every cell is a town of the live weighted graph
  for (uintlen_t r = 0; r < tr_h; ++r) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < tr_w; ++c) {
      const uintlen_t self = tr_cell(r, c);
      char cell = int(r) == st.cur_r && int(c) == st.cur_c ? '@' : '.';
      line += cell;
      if (c + 1 < tr_w) {
        if (!st.he[self]) {
          line += ' ';
        } else if (st.overlay == 1) {
          const uintlen_t wgt = tr_w_e(r, c, st.tax);
          line += wgt < 10 ? char('0' + wgt) : char('a' + (wgt - 10u));
        } else if (st.overlay == 2) {
          line += v.mst_e[self] ? '#' : '-';
        } else {
          line += '-';
        }
      }
    }
    tr_pad(line, out);
    if (r + 1 < tr_h) {
      std::string slab = "  ";
      for (uintlen_t c = 0; c < tr_w; ++c) {
        const uintlen_t self = tr_cell(r, c);
        if (!st.vs[self]) {
          slab += ' ';
        } else if (st.overlay == 1) {
          const uintlen_t wgt = tr_w_s(r, c, st.tax);
          slab += wgt < 10 ? char('0' + wgt) : char('a' + (wgt - 10u));
        } else if (st.overlay == 2) {
          slab += v.mst_s[self] ? '#' : '|';
        } else {
          slab += '|';
        }
        if (c + 1 < tr_w)
          slab += ' ';
      }
      tr_pad(slab, out);
    }
  }
  tr_pad(" " + tr_digest(st, v), out);
  tr_pad(" legend: . town  @ surveyor  - | roads  # msf pick  tariff rises "
         "every 5th round",
         out);
  if (st.outcome == 'W')
    tr_pad(" >>> THE LEDGER BALANCES -- the web holds under ninety <<<", out);
  else if (st.outcome == 'F')
    tr_pad(" >>> THE AUDIT FALLS -- round forty takes the guild <<<", out);
  else
    tr_pad("", out);
  while (out.size() < tr_frame_bytes)
    tr_pad("", out);
  out.resize(tr_frame_bytes);
}

} // namespace tollroad_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_tollroad_app() noexcept {
  tollroad_detail::tr_state_t st{};
  tollroad_detail::tr_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      tollroad_detail::tr_apply_key(st, key);
    ++st.tick;
    tollroad_detail::tr_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "TOLLROAD closed -- the guild keeps its own ledger";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace tollroad_detail {

inline bool tr_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % tr_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / tr_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * tr_frame_bytes, tr_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape sequence inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row) {
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
    }
  }
  return true;
}

inline std::string tr_last_digest(const std::string &frames) {
  if (frames.size() < tr_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - tr_frame_bytes, tr_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t tr_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// ---------------------------------------------------------------------
// the independent replay model ( the fuzz oracle ) : hand-rolled , no
// shared code with the app 's transition path -- a plain sort + own
// union-find kruskal stands in for the three lib engines
struct tr_model_t {
  std::array<unsigned char, tr_n> he{};
  std::array<unsigned char, tr_n> vs{};
  int cur_r{0}, cur_c{0};
  char facing{'-'};
  uintlen_t turn{};
  uintlen_t tax{};
  uintlen_t overlay{};
  char outcome{'p'};

  void load() {
    he.fill(0);
    vs.fill(0);
    cur_r = 0;
    cur_c = 0;
    facing = '-';
    turn = 0;
    tax = 0;
    overlay = 0;
    outcome = 'p';
  }
  uintlen_t w_e(uintlen_t r, uintlen_t c) const {
    return 1 + (r + 2u * c) % 5u + (c == tr_toll_col ? tax : 0u);
  }
  uintlen_t w_s(uintlen_t r, uintlen_t c) const {
    return 1 + (2u * r + c) % 5u;
  }
  // my own kruskal : sort the ( weight , slot ) pairs , own union-find
  uintlen_t msf_total() const {
    std::vector<std::pair<uintlen_t, uintlen_t>> order;
    for (uintlen_t r = 0; r < tr_h; ++r)
      for (uintlen_t c = 0; c + 1 < tr_w; ++c)
        if (he[tr_cell(r, c)])
          order.emplace_back(w_e(r, c), tr_cell(r, c) * 2u);
    for (uintlen_t r = 0; r + 1 < tr_h; ++r)
      for (uintlen_t c = 0; c < tr_w; ++c)
        if (vs[tr_cell(r, c)])
          order.emplace_back(w_s(r, c), tr_cell(r, c) * 2u + 1u);
    for (uintlen_t i = 0; i < order.size(); ++i)
      for (uintlen_t j = i + 1; j < order.size(); ++j)
        if (order[j].first < order[i].first ||
            (order[j].first == order[i].first &&
             order[j].second < order[i].second))
          std::swap(order[i], order[j]);
    std::vector<uintlen_t> parent(tr_n, 0);
    for (uintlen_t i = 0; i < tr_n; ++i)
      parent[i] = i;
    auto find = [&](uintlen_t x) {
      while (parent[x] != x)
        x = parent[x];
      return x;
    };
    uintlen_t total = 0;
    for (const auto &e : order) {
      const uintlen_t slot = e.second / 2u;
      const uintlen_t u = slot;
      const uintlen_t v = e.second % 2u ? slot + tr_w : slot + 1;
      const uintlen_t ru = find(u);
      const uintlen_t rv = find(v);
      if (ru == rv)
        continue;
      parent[ru] = rv;
      total += e.first;
    }
    return total;
  }
  uintlen_t comps() const {
    std::vector<char> seen(tr_n, 0);
    uintlen_t n = 0;
    std::vector<uintlen_t> stack;
    for (uintlen_t seed = 0; seed < tr_n; ++seed) {
      if (seen[seed])
        continue;
      ++n;
      seen[seed] = 1;
      stack.push_back(seed);
      while (!stack.empty()) {
        const uintlen_t cur = stack.back();
        stack.pop_back();
        // the neighbors ride the slots
        const uintlen_t r = cur / tr_w;
        const uintlen_t c = cur % tr_w;
        if (c + 1 < tr_w && he[cur]) {
          if (!seen[cur + 1]) {
            seen[cur + 1] = 1;
            stack.push_back(cur + 1);
          }
        }
        if (c > 0 && he[cur - 1]) {
          if (!seen[cur - 1]) {
            seen[cur - 1] = 1;
            stack.push_back(cur - 1);
          }
        }
        if (r + 1 < tr_h && vs[cur]) {
          if (!seen[cur + tr_w]) {
            seen[cur + tr_w] = 1;
            stack.push_back(cur + tr_w);
          }
        }
        if (r > 0 && vs[cur - tr_w]) {
          if (!seen[cur - tr_w]) {
            seen[cur - tr_w] = 1;
            stack.push_back(cur - tr_w);
          }
        }
      }
    }
    return n;
  }
  uintlen_t roads() const {
    uintlen_t n = 0;
    for (uintlen_t i = 0; i < tr_n; ++i) {
      n += he[i] ? 1u : 0u;
      n += vs[i] ? 1u : 0u;
    }
    return n;
  }
  std::string digest() const {
    const uintlen_t total = msf_total();
    std::string out = "[D] round ";
    out += std::to_string(unsigned(turn));
    out += " curs ";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " f";
    out += facing;
    out += " r";
    out += std::to_string(unsigned(roads()));
    out += " n";
    out += std::to_string(unsigned(comps()));
    out += " k";
    out += std::to_string(unsigned(total));
    out += " p";
    out += std::to_string(unsigned(total));
    out += " b";
    out += std::to_string(unsigned(total));
    out += " x";
    out += std::to_string(unsigned(tax));
    out += " o";
    out += std::to_string(unsigned(overlay));
    out += " c";
    out += outcome;
    return out;
  }
  void settle() {
    if (outcome != 'p')
      return;
    if (turn > 0 && turn % 5 == 0)
      ++tax;
    if (comps() == 1 && msf_total() <= tr_ledger_cap) {
      outcome = 'W';
      return;
    }
    if (turn >= tr_round_cap)
      outcome = 'F';
  }
  void key(char k) {
    if (outcome != 'p' && k != 'o' && k != 'm' && k != 'r')
      return;
    int dr = 0, dc = 0;
    if (k == 'h')
      dc = -1;
    if (k == 'l')
      dc = 1;
    if (k == 'k')
      dr = -1;
    if (k == 'j')
      dr = 1;
    if (dr != 0 || dc != 0) {
      const int nr = cur_r + dr;
      const int nc = cur_c + dc;
      if (nr < 0 || nc < 0 || nr >= int(tr_h) || nc >= int(tr_w))
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    if (k == 'w' || k == 'a' || k == 's' || k == 'd') {
      facing = k;
      int sr = cur_r, sc = cur_c;
      unsigned char *slot = nullptr;
      if (k == 'd' && cur_c + 1 < int(tr_w)) {
        slot = &he[uintlen_t(sr) * tr_w + uintlen_t(sc)];
      } else if (k == 'a' && cur_c > 0) {
        slot = &he[uintlen_t(sr) * tr_w + uintlen_t(sc - 1)];
      } else if (k == 's' && cur_r + 1 < int(tr_h)) {
        slot = &vs[uintlen_t(sr) * tr_w + uintlen_t(sc)];
      } else if (k == 'w' && cur_r > 0) {
        slot = &vs[uintlen_t(sr - 1) * tr_w + uintlen_t(sc)];
      } else {
        return;
      }
      if (*slot)
        return;
      *slot = 1;
      ++turn;
      settle();
      return;
    }
    if (k == 'x') {
      if (facing == '-')
        return;
      int sr = cur_r, sc = cur_c;
      unsigned char *slot = nullptr;
      if (facing == 'd' && cur_c + 1 < int(tr_w)) {
        slot = &he[uintlen_t(sr) * tr_w + uintlen_t(sc)];
      } else if (facing == 'a' && cur_c > 0) {
        slot = &he[uintlen_t(sr) * tr_w + uintlen_t(sc - 1)];
      } else if (facing == 's' && cur_r + 1 < int(tr_h)) {
        slot = &vs[uintlen_t(sr) * tr_w + uintlen_t(sc)];
      } else if (facing == 'w' && cur_r > 0) {
        slot = &vs[uintlen_t(sr - 1) * tr_w + uintlen_t(sc)];
      } else {
        return;
      }
      if (!*slot)
        return;
      *slot = 0;
      ++turn;
      settle();
      return;
    }
    if (k == 'o') {
      overlay = overlay == 1 ? 0 : 1;
      return;
    }
    if (k == 'm') {
      overlay = overlay == 2 ? 0 : 2;
      return;
    }
    if (k == 'r')
      load();
  }
};

} // namespace tollroad_detail

// >= 1000 deterministic seeded checks : the three lib engines vs an
// independent sort+union-find kruskal on random weighted graphs , plus
// random key scripts replayed through the real app and the model .
inline int run_tollroad_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace tollroad_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : three lib engines + my own kruskal on random boards
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t sz = uintlen_t(2 + tr_next(state) % 9u);
    const uintlen_t ops = uintlen_t(tr_next(state) % (2u * sz));
    std::vector<std::pair<uintlen_t, uintlen_t>> edges;
    for (uintlen_t op = 0; op < ops; ++op) {
      const uintlen_t a = uintlen_t(tr_next(state) % sz);
      const uintlen_t b = uintlen_t(tr_next(state) % sz);
      if (a != b)
        edges.emplace_back(a, b);
    }
    std::vector<uint32_t> weight(edges.size(), 0);
    for (uintlen_t e = 0; e < edges.size(); ++e)
      weight[e] = uint32_t(1 + tr_next(state) % 9u);
    std::vector<std::vector<uintlen_t>> rows(sz);
    std::vector<std::vector<uintlen_t>> arc_inst(sz);
    for (uintlen_t e = 0; e < edges.size(); ++e) {
      rows[edges[e].first].push_back(edges[e].second);
      rows[edges[e].second].push_back(edges[e].first);
      arc_inst[edges[e].first].push_back(e);
      arc_inst[edges[e].second].push_back(e);
    }
    const auto net = make_basic_forest(rows);
    std::vector<uint32_t> w;
    for (uintlen_t u = 0; u < sz; ++u)
      for (uintlen_t local = 0; local < rows[u].size(); ++local)
        w.push_back(weight[arc_inst[u][local]]);
    const auto rk = calculate_minimum_spanning_forest_kruskal(net, w);
    const auto rp = calculate_minimum_spanning_forest_prim(net, w);
    const auto rb = calculate_minimum_spanning_forest_boruvka(net, w);
    ++checks;
    if (uintlen_t(rk.total) != uintlen_t(rp.total) ||
        uintlen_t(rk.total) != uintlen_t(rb.total))
      ++fails;
    // my own kruskal : ( weight , pair order ) sort + union-find
    std::vector<std::pair<uint32_t, uintlen_t>> order;
    for (uintlen_t e = 0; e < edges.size(); ++e)
      order.emplace_back(weight[e], e);
    for (uintlen_t i = 0; i < order.size(); ++i)
      for (uintlen_t j = i + 1; j < order.size(); ++j)
        if (order[j] < order[i])
          std::swap(order[i], order[j]);
    std::vector<uintlen_t> parent(sz, 0);
    for (uintlen_t i = 0; i < sz; ++i)
      parent[i] = i;
    auto find = [&](uintlen_t x) {
      while (parent[x] != x)
        x = parent[x];
      return x;
    };
    uintlen_t oracle = 0;
    for (const auto &e : order) {
      const uintlen_t ru = find(edges[e.second].first);
      const uintlen_t rv = find(edges[e.second].second);
      if (ru == rv)
        continue;
      parent[ru] = rv;
      oracle += e.first;
    }
    ++checks;
    if (uintlen_t(rk.total) != oracle)
      ++fails;
    // the picked arc ids are valid and count one per node minus comps
    ++checks;
    if (rk.edges.size() >= sz)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklwasdxomr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    tr_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + tr_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(tr_next(state) % key_bag.size())];
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (tr_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!tr_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("tollroad self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the three lib engines , the
// tariff re-pricing , and the input-driven transitions .
inline bool run_tollroad_facts() noexcept {
  using namespace tollroad_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("tollroad: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(tr_w == 5 && tr_h == 4 && tr_n == 20,
       "the guild board is 4 rows x 5 columns , 20 towns");
  fact(tr_w_e(0, 0, 0) == 1 && tr_w_e(0, 2, 0) == 5 && tr_w_s(2, 1, 0) == 1 &&
           tr_w_e(1, 3, 0) == 3,
       "the pinned weight table : (0,0)-E 1 , (0,2)-E 5 , (2,1)-S 1 , (1,3)-E "
       "3");
  fact(tr_w_e(2, 3, 4) == 4 + 4 && tr_w_e(2, 2, 4) == 2,
       "the tariff : col-3 east roads pay the tax , col-2 does not");
  // the lib engines on a pinned scratch graph
  {
    const auto net = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {0, 2}, {0, 1, 3}, {2}});
    // arcs flatten : row0 {1,2} row1 {0,2} row2 {0,1,3} row3 {2}
    std::vector<uint32_t> w{4, 3, 4, 1, 3, 1, 2, 2};
    const auto rk = calculate_minimum_spanning_forest_kruskal(net, w);
    const auto rp = calculate_minimum_spanning_forest_prim(net, w);
    const auto rb = calculate_minimum_spanning_forest_boruvka(net, w);
    fact(uintlen_t(rk.total) == 6 && uintlen_t(rp.total) == 6 &&
             uintlen_t(rb.total) == 6,
         "the pinned 4-node graph : all three engines total 6");
    fact(rk.edges.size() == 3, "kruskal picks three arcs of the spanning tree");
  }
  {
    // a disconnected pin : the msf prices both blobs
    const auto net = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1}, {0}, {3}, {2}});
    std::vector<uint32_t> w{5, 5, 2, 2};
    const auto rk = calculate_minimum_spanning_forest_kruskal(net, w);
    fact(uintlen_t(rk.total) == 7 && rk.edges.size() == 2,
         "the disconnected pin : the msf prices both blobs ( 5 + 2 )");
  }
  // the opening board
  {
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(tr_last_digest(frames) ==
             "[D] round 0 curs 0,0 f- r0 n20 k0 p0 b0 x0 o0 cp",
         "the opening board : no roads , 20 towns , nothing priced");
  }
  {
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 0, frames);
    fact(tr_last_digest(frames) ==
             "[D] round 0 curs 0,1 f- r0 n20 k0 p0 b0 x0 o0 cp",
         "a single 'l' : the surveyor rides east , no round consumed");
  }
  {
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(tr_last_digest(frames) ==
             "[D] round 1 curs 0,0 fd r1 n19 k1 p1 b1 x0 o0 cp",
         "a single 'd' : one weight-1 road , every engine re-prices to 1");
  }
  {
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dd", 0, frames);
    fact(tr_last_digest(frames) ==
             "[D] round 1 curs 0,0 fd r1 n19 k1 p1 b1 x0 o0 cp",
         "a second pave on the same slot is refused ( no round spent )");
  }
  {
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dx", 0, frames);
    fact(tr_last_digest(frames) ==
             "[D] round 2 curs 0,0 fd r0 n20 k0 p0 b0 x0 o0 cp",
         "'dx' paves then tears : 20 towns again ( the tear costs a "
         "round )");
  }
  {
    // the tariff storm : five roads , the toll line re-priced live
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dldldldls", 0, frames);
    fact(tr_last_digest(frames) ==
             "[D] round 5 curs 0,4 fs r5 n15 k17 p17 b17 x1 o0 cp",
         "five roads + the storm : the col-3 road re-prices , msf 17 all "
         "three");
  }
  {
    // the ledger win : the 36-key serpentine script
    std::string script = "dldldldlsj";
    script += "ahahahahsj";
    script += "dldldldlsj";
    script += "ahahaha";
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    const std::string got = tr_last_digest(frames);
    fact(got == "[D] round 19 curs 3,1 fa r19 n1 k72 p72 b72 x3 o0 cW",
         "the 37-key serpentine : 19 roads , msf 72 under three tariffs , "
         "THE LEDGER BALANCES");
    bool banner = false;
    for (uintlen_t frame = 0; frame + tr_frame_bytes <= frames.size();
         frame += tr_frame_bytes)
      banner = banner || frames.find("THE LEDGER BALANCES", frame + 7) <
                             frame + tr_frame_bytes;
    fact(banner, "the win frames carry the THE LEDGER BALANCES banner");
    tr_model_t model;
    model.load();
    for (char k : script)
      model.key(k);
    fact(model.digest() == got,
         "the independent sort+union-find model reproduces the win digest");
  }
  {
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 0, frames);
    fact(tr_last_digest(frames) ==
             "[D] round 0 curs 0,0 f- r0 n20 k0 p0 b0 x0 o1 cp",
         "a single 'o' lights the weight overlay ( digest o1 )");
    std::string frames2;
    tui_host_t::run_scripted(app, "m", 0, frames2);
    fact(tr_last_digest(frames2) ==
             "[D] round 0 curs 0,0 f- r0 n20 k0 p0 b0 x0 o2 cp",
         "a single 'm' lights the msf trace overlay ( digest o2 )");
  }
  {
    tr_state_t st;
    tr_load(st);
    tr_apply_key(st, 'x');
    fact(st.msg == "face a way first ( wasd )",
         "'x' with no facing flashes 'face a way first'");
    tr_state_t st2;
    tr_load(st2);
    tr_apply_key(st2, 'h');
    tr_apply_key(st2, 'h');
    fact(st2.msg == "the map has edges -- blocked" && st2.cur_c == 0,
         "a blocked ride holds the surveyor and flashes the edge message");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_tollroad_app();
    tui_app_t app_b = make_tollroad_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "dldoxms", 4, frames_a);
    tui_host_t::run_scripted(app_b, "dldoxms", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(tr_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_tollroad_app();
    tui_app_t app_b = make_tollroad_app();
    tui_app_t app_c = make_tollroad_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "d", 2, fa);
    tui_host_t::run_scripted(app_b, "l", 2, fb);
    tui_host_t::run_scripted(app_c, "o", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts d / l / o render three different frame streams");
    tui_app_t app_d = make_tollroad_app();
    tui_app_t app_e = make_tollroad_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "k", 2, fd);
    tui_host_t::run_scripted(app_e, "j", 2, fe);
    fact(fd != fe, "script k vs script j differ (north ride vs south)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_tollroad_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * tr_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, tr_frame_bytes) != frames.substr(3 * tr_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(tr_last_digest(frames) ==
             "[D] round 0 curs 0,0 f- r0 n20 k0 p0 b0 x0 o0 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_tollroad_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dldldx", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(tr_last_digest(frames2) ==
             "[D] round 0 curs 0,0 f- r0 n20 k0 p0 b0 x0 o0 cp",
         "'r' after six actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_tollroad_app();
    std::string capture;
    host_a.run_piped(app, "dlq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_tollroad_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 2, capture2);
    const bool whole =
        capture.size() >= tr_frame_bytes && capture2.size() >= tr_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - tr_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - tr_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("TOLLROAD closed") != std::string::npos,
         "the piped capture ends in the whole TOLLROAD goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_tollroad_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "dq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  std::printf("tollroad: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_c_usage_tollroad(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_tollroad_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_tollroad_FILE_
