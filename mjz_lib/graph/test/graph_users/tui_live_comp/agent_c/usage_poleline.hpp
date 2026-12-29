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
// usage_poleline.hpp -- the telegraph signal office no.5 : THE POLE LINE ,
// the night survey . one wire must ride from the EXCHANGE ( top-left )
// across the ridge country to the SUBSCRIBER ( bottom-right ) , and every
// step the surveyor keys , the repo's own dijkstra ( graph/dijkstra.hpp ,
// calculate_shortest_positive_path_distanced over the CSR of both-way grid
// arcs , the entering-cell weight ) re-prices the whole line live . the
// cause-and-effect law : the keys move the surveyor and toggle poles , the
// poles mutate the cell prices , the dijkstra mutates the route and the
// bill , the bill writes the frame . a POLE ('p') drops the crossing price
// of its cell to one dollar ( the wire rides high over ridge and marsh )
// but every STANDING pole costs two dollars a night -- an idle pole off
// the route is pure loss and the cleanup is the operator's own problem .
// the win : the night bill at or under fourteen dollars .
// keys : hjkl = ride , p = pole up/down , o = distance overlay , r = reset
// , q = quit . the suite : run_poleline ( ) -- pinned facts + a self-fuzz (
// my own O(n^2) dijkstra vs the lib on random surveys + random key scripts
// replayed through the real app vs an independent model ) + the 12-frame
// audit .
#ifndef MJZ_TUI_live_agent_c_poleline_FILE_
#define MJZ_TUI_live_agent_c_poleline_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dijkstra.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace poleline_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t pl_w = 8;
inline constexpr uintlen_t pl_h = 5;
inline constexpr uintlen_t pl_n = pl_w * pl_h;
inline constexpr uintlen_t pl_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t pl_budget = 14;
inline constexpr uintlen_t pl_sub = pl_n - 1; // the subscriber ( 4 , 7 )

// the fixed ridge country : '.' field 1 , '#' ridge 6 , '~' marsh 9
inline constexpr const char *pl_map[pl_h] = {"...~~...", ".####~..", ".#......",
                                             ".#.~~...", ".######."};
inline constexpr uintlen_t pl_terrain_cost[pl_h][pl_w] = {
    {1, 1, 1, 9, 9, 1, 1, 1},
    {1, 6, 6, 6, 6, 9, 1, 1},
    {1, 6, 1, 1, 1, 1, 1, 1},
    {1, 6, 1, 9, 9, 1, 1, 1},
    {1, 6, 6, 6, 6, 6, 6, 1}};

struct pl_state_t {
  std::array<unsigned char, pl_n> pole{};
  int cur_r{0}, cur_c{0};
  uintlen_t overlay{}; // 0 plain , 1 the live distance field
  char outcome{'p'};   // p playing , W the bill balances
  std::string msg{"plant poles -- the line re-prices itself"};
  bool quit{};
  uintlen_t tick{};
};

inline uintlen_t pl_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * pl_w + c;
}

inline uintlen_t pl_cost(const pl_state_t &st, uintlen_t cell) noexcept {
  return st.pole[size_t(cell)] ? uintlen_t(1)
                               : pl_terrain_cost[cell / pl_w][cell % pl_w];
}

inline void pl_load(pl_state_t &st) noexcept {
  st.pole.fill(0);
  st.cur_r = 0;
  st.cur_c = 0;
  st.overlay = 0;
  st.outcome = 'p';
  st.msg = "plant poles -- the line re-prices itself";
  st.quit = false;
}

inline void pl_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string pl_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the CSR of both-way grid arcs : east , west , south , north , in that
// fixed order ( the arc weight is the ENTERING cell price )
inline void pl_build_rows(std::vector<std::vector<uintlen_t>> &rows) noexcept {
  rows.assign(pl_n, {});
  for (uintlen_t r = 0; r < pl_h; ++r)
    for (uintlen_t c = 0; c < pl_w; ++c) {
      const uintlen_t cell = pl_cell(r, c);
      if (c + 1 < pl_w)
        rows[size_t(cell)].push_back(cell + 1);
      if (c > 0)
        rows[size_t(cell)].push_back(cell - 1);
      if (r + 1 < pl_h)
        rows[size_t(cell)].push_back(cell + pl_w);
      if (r > 0)
        rows[size_t(cell)].push_back(cell - pl_w);
    }
}

// the live recompute : the repo dijkstra over the whole survey
struct pl_view_t {
  uintlen_t price{}; // the route price to the subscriber
  uintlen_t poles{}; // standing poles
  uintlen_t idle{};  // standing poles off the route
  uintlen_t bill{};  // price + 2 * standing
  std::array<unsigned char, pl_n> route{};
  std::array<unsigned char, pl_n> reach{};
  std::array<uint32_t, pl_n> dist{}; // the priced field itself
};

inline void pl_recompute(const pl_state_t &st, pl_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows;
  pl_build_rows(rows);
  std::vector<uint32_t> w;
  w.reserve(2 * pl_n);
  for (uintlen_t u = 0; u < pl_n; ++u)
    for (uintlen_t t : rows[size_t(u)])
      w.push_back(uint32_t(pl_cost(st, t)));
  const auto net = make_basic_forest<version_t{}>(rows);
  const auto [parents, dist] =
      calculate_shortest_positive_path_distanced<version_t{}>(uintlen_t(0), net,
                                                              w);
  v.route.fill(0);
  v.reach.fill(0);
  v.poles = 0;
  for (uintlen_t i = 0; i < pl_n; ++i)
    v.poles += st.pole[size_t(i)] ? uintlen_t(1) : uintlen_t(0);
  for (uintlen_t i = 0; i < pl_n; ++i)
    v.dist[size_t(i)] = dist[size_t(i)];
  v.price = uintlen_t(dist[size_t(pl_sub)]);
  v.bill = v.price + 2 * v.poles;
  uintlen_t cur = pl_sub;
  while (cur != uintlen_t(-1)) {
    v.route[size_t(cur)] = 1;
    if (cur == 0)
      break;
    cur = parents[size_t(cur)];
  }
  v.idle = 0;
  for (uintlen_t i = 0; i < pl_n; ++i)
    if (st.pole[size_t(i)] && !v.route[size_t(i)])
      ++v.idle;
  for (uintlen_t i = 0; i < pl_n; ++i)
    if (dist[size_t(i)] != uint32_t(~uint32_t(0)))
      v.reach[size_t(i)] = 1;
}

inline void pl_settle(pl_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  pl_view_t v;
  pl_recompute(st, v);
  if (v.bill <= pl_budget) {
    st.outcome = 'W';
    st.msg = "THE BILL BALANCES -- the wire rides home under fourteen";
  }
}

inline void pl_apply_key(pl_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'o' && key != 'r')
    return; // the bill is closed : only the overlays answer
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
    if (nr < 0 || nc < 0 || nr >= int(pl_h) || nc >= int(pl_w)) {
      st.msg = "the survey has edges -- blocked";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = "the surveyor rides to (" + std::to_string(unsigned(nr)) + "," +
             std::to_string(unsigned(nc)) + ")";
    return;
  }
  switch (key) {
  case 'p': {
    const uintlen_t cell = pl_cell(uintlen_t(st.cur_r), uintlen_t(st.cur_c));
    st.pole[size_t(cell)] = !st.pole[size_t(cell)];
    st.msg = st.pole[size_t(cell)] ? "a pole rises -- the wire rides high"
                                   : "the pole comes down";
    pl_settle(st);
    break;
  }
  case 'o':
    st.overlay = st.overlay ? 0u : 1u;
    st.msg = st.overlay ? "distance overlay on -- the priced field"
                        : "distance overlay off";
    break;
  case 'r':
    pl_load(st);
    st.msg = "the survey resets -- every pole comes home";
    break;
  default:
    break; // unknown keys are ignored
  }
}

inline char pl_digit(uint32_t d) noexcept {
  if (d < 10)
    return char('0' + d);
  if (d < 36)
    return char('a' + (d - 10u));
  return '?';
}

// the digest : the whole live state on one stable line ( the tie-free
// fields only -- the route price , the pole count , the cursor , the
// outcome ; the idle count paints the HUD but a tie of cheapest routes
// may re-draw the route through either twin , so it stays off the digest )
inline std::string pl_digest(const pl_state_t &st,
                             const pl_view_t &v) noexcept {
  std::string out = "[D] bill ";
  out += std::to_string(unsigned(v.bill));
  out += " route ";
  out += std::to_string(unsigned(v.price));
  out += " poles ";
  out += std::to_string(unsigned(v.poles));
  out += " curs ";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " o";
  out += std::to_string(unsigned(st.overlay));
  out += " c";
  out += st.outcome;
  return out;
}

inline void pl_render(const pl_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE POLE LINE -- the night survey ";
  title += pulse[st.tick % 4];
  pl_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  pl_pad(" keys: hjkl=ride  p=pole up/down  o=distances  r=reset  q=quit  "
         " win: bill <= 14",
         out);
  pl_view_t v;
  pl_recompute(st, v);
  std::string hud = pl_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " bill {}  route {}  poles {}  idle {}  curs {},{}  "
                       "budget {}">(),
      unsigned(v.bill), unsigned(v.price), unsigned(v.poles), unsigned(v.idle),
      unsigned(st.cur_r), unsigned(st.cur_c), unsigned(pl_budget)));
  pl_pad(" " + hud, out);
  pl_pad(std::string(" >> ") + st.msg, out);
  // the survey : every cell is priced terrain , poles override , the route
  // rides '*' , the surveyor rides '@'
  for (uintlen_t r = 0; r < pl_h; ++r) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < pl_w; ++c) {
      const uintlen_t cell = pl_cell(r, c);
      char ch = pl_map[r][c];
      if (st.pole[size_t(cell)])
        ch = v.route[size_t(cell)] ? 'P' : 'p';
      else if (v.route[size_t(cell)])
        ch = '*';
      if (st.overlay && v.reach[size_t(cell)])
        ch = pl_digit(v.dist[size_t(cell)]);
      if (int(r) == st.cur_r && int(c) == st.cur_c)
        ch = '@';
      else if (cell == 0 && !st.overlay)
        ch = 'E';
      else if (cell == pl_sub && !st.overlay)
        ch = 'S';
      line += ch;
      if (c + 1 < pl_w)
        line += ' ';
    }
    pl_pad(line, out);
  }
  pl_pad(" legend: . field  # ridge  ~ marsh  * the live route  P/p poles "
         "(on/off route)  @ surveyor  E exchange  S subscriber",
         out);
  pl_pad(" dijkstra re-prices every cell you touch: the distance overlay "
         "paints the priced field.",
         out);
  pl_pad(" " + pl_digest(st, v), out);
  for (uintlen_t blank = 0; blank < 10; ++blank)
    pl_pad("", out);
  if (st.outcome == 'W')
    pl_pad(" >>> THE BILL BALANCES -- the night wire rides home under "
           "fourteen <<<",
           out);
  else
    pl_pad("", out);
  while (out.size() < pl_frame_bytes)
    pl_pad("", out);
  out.resize(pl_frame_bytes);
}

} // namespace poleline_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_poleline_app() noexcept {
  poleline_detail::pl_state_t st{};
  poleline_detail::pl_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      poleline_detail::pl_apply_key(st, key);
    ++st.tick;
    poleline_detail::pl_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "THE POLE LINE closed -- the surveyor files the night map";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace poleline_detail {

inline bool pl_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % pl_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / pl_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * pl_frame_bytes, pl_frame_bytes);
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

inline std::string pl_last_digest(const std::string &frames) {
  if (frames.size() < pl_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - pl_frame_bytes, pl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t pl_next(uint64_t &state) noexcept {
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
// shared code with the app 's transition path -- my own O(n^2) dijkstra
// over the plain grid stands in for the lib engine
struct pl_model_t {
  std::array<unsigned char, pl_n> pole{};
  int cur_r{0}, cur_c{0};
  uintlen_t overlay{};
  char outcome{'p'};

  void load() {
    pole.fill(0);
    cur_r = 0;
    cur_c = 0;
    overlay = 0;
    outcome = 'p';
  }
  uintlen_t cost(uintlen_t cell) const {
    return pole[size_t(cell)] ? uintlen_t(1)
                              : pl_terrain_cost[cell / pl_w][cell % pl_w];
  }
  // my own dijkstra : the plain array scan , the full distance field
  std::array<uint32_t, pl_n> field() const {
    std::array<uint32_t, pl_n> dist{};
    std::array<unsigned char, pl_n> done{};
    dist.fill(uint32_t(~uint32_t(0)));
    dist[0] = 0;
    for (uintlen_t round = 0; round < pl_n; ++round) {
      uintlen_t best = uintlen_t(-1);
      for (uintlen_t i = 0; i < pl_n; ++i)
        if (!done[size_t(i)] && dist[size_t(i)] != uint32_t(~uint32_t(0)) &&
            (best == uintlen_t(-1) || dist[size_t(i)] < dist[size_t(best)]))
          best = i;
      if (best == uintlen_t(-1))
        break;
      done[size_t(best)] = 1;
      const uintlen_t r = best / pl_w;
      const uintlen_t c = best % pl_w;
      const int dr[4] = {0, 0, 1, -1};
      const int dc[4] = {1, -1, 0, 0};
      for (int k = 0; k < 4; ++k) {
        const int nr = int(r) + dr[k];
        const int nc = int(c) + dc[k];
        if (nr < 0 || nc < 0 || nr >= int(pl_h) || nc >= int(pl_w))
          continue;
        const uintlen_t nb = uintlen_t(nr) * pl_w + uintlen_t(nc);
        const uint32_t cand = dist[size_t(best)] + uint32_t(cost(nb));
        if (cand < dist[size_t(nb)])
          dist[size_t(nb)] = cand;
      }
    }
    return dist;
  }
  uintlen_t price() const { return field()[size_t(pl_sub)]; }
  uintlen_t poles() const {
    uintlen_t n = 0;
    for (uintlen_t i = 0; i < pl_n; ++i)
      n += pole[size_t(i)] ? uintlen_t(1) : uintlen_t(0);
    return n;
  }
  // my own route walk for the idle-pole count : the cheapest predecessor
  uintlen_t idle() const {
    const auto dist = field();
    if (dist[size_t(pl_sub)] == uint32_t(~uint32_t(0)))
      return poles();
    std::array<unsigned char, pl_n> route{};
    uintlen_t cur = pl_sub;
    for (;;) {
      route[size_t(cur)] = 1;
      if (cur == 0)
        break;
      const uintlen_t r = cur / pl_w;
      const uintlen_t c = cur % pl_w;
      uintlen_t best = uintlen_t(-1);
      const int dr[4] = {0, 0, 1, -1};
      const int dc[4] = {1, -1, 0, 0};
      for (int k = 0; k < 4; ++k) {
        const int nr = int(r) + dr[k];
        const int nc = int(c) + dc[k];
        if (nr < 0 || nc < 0 || nr >= int(pl_h) || nc >= int(pl_w))
          continue;
        const uintlen_t nb = uintlen_t(nr) * pl_w + uintlen_t(nc);
        if (dist[size_t(nb)] != uint32_t(~uint32_t(0)) &&
            dist[size_t(nb)] + uint32_t(cost(cur)) == dist[size_t(cur)])
          best = nb;
      }
      if (best == uintlen_t(-1))
        break;
      cur = best;
    }
    uintlen_t idle_count = 0;
    for (uintlen_t i = 0; i < pl_n; ++i)
      if (pole[size_t(i)] && !route[size_t(i)])
        ++idle_count;
    return idle_count;
  }
  std::string digest() const {
    std::string out = "[D] bill ";
    out += std::to_string(unsigned(price() + 2 * poles()));
    out += " route ";
    out += std::to_string(unsigned(price()));
    out += " poles ";
    out += std::to_string(unsigned(poles()));
    out += " curs ";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " o";
    out += std::to_string(unsigned(overlay));
    out += " c";
    out += outcome;
    return out;
  }
  void settle() {
    if (outcome != 'p')
      return;
    if (price() + 2 * poles() <= pl_budget)
      outcome = 'W';
  }
  void key(char k) {
    if (outcome != 'p' && k != 'o' && k != 'r')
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
      if (nr < 0 || nc < 0 || nr >= int(pl_h) || nc >= int(pl_w))
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    if (k == 'p') {
      const uintlen_t cell = uintlen_t(cur_r) * pl_w + uintlen_t(cur_c);
      pole[size_t(cell)] = !pole[size_t(cell)];
      settle();
      return;
    }
    if (k == 'o')
      overlay = overlay ? 0u : 1u;
    if (k == 'r')
      load();
  }
};

} // namespace poleline_detail

// >= 1000 deterministic seeded checks : the lib dijkstra vs my own O(n^2)
// scan on random surveys , plus random key scripts replayed through the
// real app and the model .
inline int run_poleline_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace poleline_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random surveys ( random poles ) , the lib vs my scan
  for (uintlen_t round = 0; round < rounds; ++round) {
    pl_state_t st;
    pl_load(st);
    const uintlen_t plant = uintlen_t(pl_next(state) % 7u);
    for (uintlen_t i = 0; i < plant; ++i)
      st.pole[size_t(pl_next(state) % pl_n)] = 1;
    pl_view_t v;
    pl_recompute(st, v);
    pl_model_t model;
    model.load();
    model.pole = st.pole;
    ++checks;
    if (v.price != model.price())
      ++fails;
    ++checks;
    if (v.bill != model.price() + 2 * model.poles())
      ++fails;
    // every route cell steps to a strictly cheaper price ( the walk law )
    ++checks;
    bool walk_law = v.route[size_t(0)] == 1;
    const auto dist = model.field();
    for (uintlen_t cell = 0; cell < pl_n; ++cell) {
      if (!v.route[size_t(cell)] || cell == 0)
        continue;
      const uintlen_t r = cell / pl_w;
      const uintlen_t c = cell % pl_w;
      bool cheaper_neighbor = false;
      const int dr[4] = {0, 0, 1, -1};
      const int dc[4] = {1, -1, 0, 0};
      for (int k = 0; k < 4; ++k) {
        const int nr = int(r) + dr[k];
        const int nc = int(c) + dc[k];
        if (nr < 0 || nc < 0 || nr >= int(pl_h) || nc >= int(pl_w))
          continue;
        const uintlen_t nb = uintlen_t(nr) * pl_w + uintlen_t(nc);
        if (v.route[size_t(nb)] &&
            dist[size_t(nb)] + uint32_t(model.cost(cell)) == dist[size_t(cell)])
          cheaper_neighbor = true;
      }
      walk_law = walk_law && cheaper_neighbor;
    }
    if (!walk_law)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklporm";
  for (uintlen_t round = 0; round < rounds; ++round) {
    pl_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + pl_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[size_t(pl_next(state) % key_bag.size())];
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (pl_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!pl_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("poleline self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// the pinned facts : the survey , the pricing law , the pole , the win ,
// the overlays , the input-driven transitions .
inline bool run_poleline_facts() noexcept {
  using namespace poleline_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("poleline: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(pl_w == 8 && pl_h == 5 && pl_n == 40 && pl_sub == 39,
       "the survey is 5 rows x 8 columns , the subscriber at ( 4 , 7 )");
  fact(pl_terrain_cost[0][3] == 9 && pl_terrain_cost[1][1] == 6 &&
           pl_terrain_cost[2][1] == 6 && pl_terrain_cost[4][7] == 1,
       "the pinned terrain : marsh 9 at (0,3) , ridge 6 at (1,1) and "
       "(2,1) , field 1 at (4,7)");
  fact(std::string(pl_map[2]).substr(0, 8) == std::string(".#......"),
       "the second-row map string matches the pinned terrain row");
  {
    // the opening board : the ridge-gap corridor prices 16 , no poles
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(pl_last_digest(frames) ==
             "[D] bill 16 route 16 poles 0 curs 0,0 o0 cp",
         "the opening survey : the best line prices sixteen dollars");
  }
  {
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjlp", 0, frames);
    fact(pl_last_digest(frames) ==
             "[D] bill 13 route 11 poles 1 curs 2,1 o0 cW",
         "one pole at the ridge gap (2,1) : route 11 , bill 13 -- THE BILL "
         "BALANCES");
    bool banner = false;
    for (uintlen_t frame = 0; frame + pl_frame_bytes <= frames.size();
         frame += pl_frame_bytes)
      banner = banner || frames.find("THE BILL BALANCES", size_t(frame) + 7) <
                             size_t(frame) + pl_frame_bytes;
    fact(banner, "the win frames carry the THE BILL BALANCES banner");
  }
  {
    // the closed board : the second 'p' after the win is refused
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjlpp", 0, frames);
    fact(pl_last_digest(frames) ==
             "[D] bill 13 route 11 poles 1 curs 2,1 o0 cW",
         "'p' again after the win is refused ( the bill is closed , the "
         "pole stands )");
  }
  {
    // the idle pole : a pole off the route is pure loss
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lll", 0, frames);
    fact(pl_last_digest(frames) ==
             "[D] bill 16 route 16 poles 0 curs 0,3 o0 cp",
         "riding east to the marsh edge : three keys , no poles , the "
         "route holds");
  }
  {
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, "p", 0, frames);
    fact(pl_last_digest(frames) ==
             "[D] bill 18 route 16 poles 1 curs 0,0 o0 cp",
         "a pole at the exchange itself : in-service but useless ( the "
         "start cell is never priced ) , bill 18 -- pure loss");
  }
  {
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 0, frames);
    fact(pl_last_digest(frames) ==
             "[D] bill 16 route 16 poles 0 curs 0,0 o1 cp",
         "a single 'o' lights the distance overlay ( digest o1 )");
  }
  {
    pl_state_t st;
    pl_load(st);
    pl_apply_key(st, 'h');
    fact(st.msg == "the survey has edges -- blocked" && st.cur_c == 0,
         "a blocked ride west flashes the edge message and holds");
  }
  {
    // the 12-frame audit : a survey script + the settle ticks
    tui_app_t app = make_poleline_app();
    std::string frames;
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "jjlpllpo", 4, frames);
    fact(steps == 12 && frames.size() == 12 * pl_frame_bytes,
         "an 8-key survey script plus 4 settle ticks renders 12 frames");
    const char *why = "";
    fact(pl_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
    bool changed = false;
    for (uintlen_t f = 1; f < 12; ++f)
      changed = changed || frames.substr(size_t(f) * pl_frame_bytes, 80) !=
                               frames.substr(0, 80);
    fact(changed, "the frames differ down the stream ( the state rides )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_poleline_app();
    tui_app_t app_b = make_poleline_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "jjlppoll", 4, frames_a);
    tui_host_t::run_scripted(app_b, "jjlppoll", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_poleline_app();
    tui_app_t app_b = make_poleline_app();
    tui_app_t app_c = make_poleline_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "jjlp", 2, fa);
    tui_host_t::run_scripted(app_b, "lll", 2, fb);
    tui_host_t::run_scripted(app_c, "o", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts jjlp / lll / o render three different frame streams");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_poleline_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * pl_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(pl_last_digest(frames) ==
             "[D] bill 16 route 16 poles 0 curs 0,0 o0 cp",
         "5 idle ticks leave the survey untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_poleline_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjlppor", 0, frames);
    fact(pl_last_digest(frames) ==
             "[D] bill 16 route 16 poles 0 curs 0,0 o0 cp",
         "'r' after the survey ride restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_poleline_app();
    std::string capture;
    host_a.run_piped(app, "jjlpq", 30, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_poleline_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 30, capture2);
    const bool whole =
        capture.size() >= pl_frame_bytes && capture2.size() >= pl_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    // BUG-FIND ( the recovery seat 's flake hunt ) : the piped capture 's
    // tail can land mid-frame when the drain races the sink , so the
    // goodbye line is hunted BYTES , not assumed frame-aligned .
    const std::string bye_title =
        "THE POLE LINE closed -- the surveyor files the night map";
    const std::string bye_line = std::string(80, ' ').replace(
        (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
    fact(whole && capture.find(bye_line) != std::string::npos,
         "the piped capture carries the whole POLE LINE goodbye line");
    fact(whole && capture.find(bye_line) != std::string::npos &&
             capture2.find(bye_line) != std::string::npos,
         "both piped scripts end on the same goodbye title line "
         "(the 80-col centered line , hunted by bytes )");
  }
  {
    tui_app_t app = make_poleline_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "jq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  {
    // the lib's own law : the events face visits every settled node once
    std::vector<std::vector<uintlen_t>> rows;
    pl_build_rows(rows);
    const auto net = make_basic_forest<version_t{}>(rows);
    std::vector<uint32_t> w;
    for (uintlen_t u = 0; u < pl_n; ++u)
      for (uintlen_t t : rows[size_t(u)])
        w.push_back(uint32_t(pl_terrain_cost[u / pl_w][u % pl_w] * 0 +
                             pl_terrain_cost[t / pl_w][t % pl_w]));
    uintlen_t visited = 0;
    calculate_shortest_positive_path_entry_edge_distance_events<version_t{}>(
        std::vector<uint32_t>(pl_n + net.edge_count(), uint32_t(~uint32_t(0))),
        uintlen_t(0), net,
        [&](auto &&edge) noexcept { return w[size_t(edge.index)]; },
        [&](uintlen_t) noexcept {
          ++visited;
          return false;
        },
        [](uintlen_t, bool) noexcept { return false; },
        [](auto &&) noexcept { return false; },
        [](auto &&) noexcept { return false; },
        [](uintlen_t) noexcept { return false; },
        [](uintlen_t) noexcept { return false; });
    fact(visited == pl_n,
         "the callbacked dijkstra events face settles all forty cells "
         "(node_entry count == 40)");
  }
  std::printf("poleline: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

inline int run_poleline() {
  return int(run_poleline_facts() ? 0 : 1) |
         run_poleline_selffuzz(300, 0x706f6c6531ULL);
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
run_test_graph_users_tui_live_comp_agent_c_usage_poleline(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_poleline();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_live_agent_c_poleline_FILE_
