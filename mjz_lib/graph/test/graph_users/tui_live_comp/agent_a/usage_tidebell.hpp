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
// usage_tidebell.hpp -- ROUND 2 / project 3 of agent_a THE CLOCKWORK
// ORRERY : TIDEBELL , the harbor tide lock . the tide climbs one tooth
// per step toward the spring peak ( 24 teeth ) and the water percolates
// the open sluices into the six bell coves . every bell keeps its own
// height : the tide STRIKES a bell the first step its height is reached
// while its cove is still joined to the sea -- and the lunar almanac
// demands the strikes land in the READING order ( A B C D E F ) while the
// water's own order is the height order ( A D B E C F ) . the player
// rides the DSU : EVERY step rebuilds the union-find over the live
// channel graph ( the sea united into one root , the open sluices pass ,
// the closed sluices block ) and the pane shows which bells sit joined to
// the sea root . the keys close a sluice ( 'x' -- only while it is dry ,
// it costs one gold of six ) , open it again ( 'o' -- free , the water
// rushes in ) , walk the cursor ( hjkl + wasd ) , toggle the pane ,
// reset , quit . cause : the keys cut + restore the unions ; effect :
// the fresh DSU answers which bells the tide can reach , the strike
// order re-sequences , the almanac lives or breaks .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_tidebell_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_tidebell_FILE_
#include "../../../../dsu.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace tidebell_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t tb_w = 10;
inline constexpr uintlen_t tb_h = 8;
inline constexpr uintlen_t tb_n = tb_w * tb_h;
inline constexpr uintlen_t tb_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t tb_peak = 24; // the spring tide 's 24 teeth
inline constexpr uintlen_t tb_gold = 6;

// the harbor : the sea rides the top + bottom rows , the mid-wall splits
// the two basins , six coves each mouthed by one sluice , six bells .
inline constexpr const char *tb_map[tb_h] = {
    "~~~~~~~~~~",  // r0 the open sea
    "#=##=##=##",  // r1 the top sluices g0 g1 g2
    "#.B#.B#.B#",  // r2 the top bells A B C
    "#..#..#..#",  // r3
    "##########",  // r4 the mid wall
    "#.B#.B#.B#",  // r5 the bottom bells D E F
    "#=##=##=##",  // r6 the bottom sluices g3 g4 g5 ( the sealed floor )
    "~~~~~~~~~~"}; // r7 the open sea

inline constexpr uintlen_t tb_bell_row[6] = {2, 2, 2, 5, 5, 5};
inline constexpr uintlen_t tb_bell_col[6] = {2, 5, 8, 2, 5, 8};
inline constexpr const char tb_bell_name[6] = {'A', 'B', 'C', 'D', 'E', 'F'};
inline constexpr uintlen_t tb_bell_h[6] = {2, 4, 6, 3, 5, 9};
// the almanac 's demanded order ( the reading order ) ; the water 's own
// order is the height order A D B E C F .
inline constexpr const char *tb_almanac = "ABCDEF";

inline constexpr uintlen_t tb_gate_row[6] = {1, 1, 1, 6, 6, 6};
inline constexpr uintlen_t tb_gate_col[6] = {1, 4, 7, 1, 4, 7};
inline constexpr uintlen_t tb_gate_h = 9; // the lock-keeper reaches a dry
                                          // sluice only before tide 9

inline uintlen_t tb_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * tb_w + c;
}

// the height table ( the coves ' stairs ) : the formula fills the walk
// cells , the bells + sluices carry their own
inline uintlen_t tb_height(uintlen_t r, uintlen_t c) noexcept {
  for (uintlen_t b{}; b < 6; ++b)
    if (tb_bell_row[b] == r && tb_bell_col[b] == c)
      return tb_bell_h[b];
  for (uintlen_t g{}; g < 6; ++g)
    if (tb_gate_row[g] == r && tb_gate_col[g] == c)
      return tb_gate_h;
  return 1 + (r * 5 + c * 3) % 7;
}

inline bool tb_is_sea(uintlen_t r, MJZ_MAYBE_UNUSED uintlen_t c) noexcept {
  return r == 0 || r == tb_h - 1;
}

inline uintlen_t tb_gate_at(uintlen_t r, uintlen_t c) noexcept {
  for (uintlen_t g{}; g < 6; ++g)
    if (tb_gate_row[g] == r && tb_gate_col[g] == c)
      return g;
  return uintlen_t(-1);
}

inline bool tb_is_bell(uintlen_t r, uintlen_t c) noexcept {
  for (uintlen_t b{}; b < 6; ++b)
    if (tb_bell_row[b] == r && tb_bell_col[b] == c)
      return true;
  return false;
}

// the live channel graph : a cell passes water iff it is not rock and not
// a CLOSED sluice . returns the adjacency rows .
inline std::vector<std::vector<uintlen_t>>
tb_rows(const uint8_t *gate_closed) noexcept {
  std::vector<std::vector<uintlen_t>> rows(tb_n);
  const auto passable = [&](uintlen_t r, uintlen_t c) noexcept {
    const char cell = tb_map[r][c];
    if (cell == '#')
      return false;
    const uintlen_t g = tb_gate_at(r, c);
    if (g != uintlen_t(-1) && gate_closed[g])
      return false; // the shut sluice blocks
    return true;
  };
  const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (uintlen_t r{}; r < tb_h; ++r)
    for (uintlen_t c{}; c < tb_w; ++c) {
      if (!passable(r, c))
        continue;
      for (auto &d : dirs) {
        const int nr = int(r) + d[0];
        const int nc = int(c) + d[1];
        if (nr < 0 || nc < 0 || nr >= int(tb_h) || nc >= int(tb_w))
          continue;
        if (passable(uintlen_t(nr), uintlen_t(nc)))
          rows[tb_cell(r, c)].push_back(tb_cell(uintlen_t(nr), uintlen_t(nc)));
      }
    }
  return rows;
}

// THE LIVE KERNEL : the fresh DSU over the live channel graph . the sea
// cells unite into one root , the passable adjacencies unite , the
// answer rides find_and_cache_root .
struct tb_dsu_answer_t {
  std::vector<uintlen_t> roots{}; // the root of every cell
  uintlen_t unions{};             // the successful unions spent
};

inline tb_dsu_answer_t tb_unite(const uint8_t *gate_closed) noexcept {
  const auto rows = tb_rows(gate_closed);
  std::vector<uintlen_t> store(tb_n);
  disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(store)};
  dsu.init(tb_n);
  uintlen_t unions{};
  const auto unite = [&](uintlen_t a, uintlen_t b) noexcept {
    if (dsu.find_and_unite_root(a, b))
      ++unions;
  };
  for (uintlen_t c{1}; c + 1 < tb_w; ++c)
    unite(tb_cell(0, c), tb_cell(0, c - 1)); // the top sea band
  for (uintlen_t c{}; c < tb_w; ++c)
    unite(tb_cell(tb_h - 1, c), tb_cell(tb_h - 1, 0)); // the bottom sea band
  unite(tb_cell(0, 0),
        tb_cell(tb_h - 1, 0)); // the two mouths are ONE body of water
  for (uintlen_t u{}; u < tb_n; ++u)
    for (uintlen_t v : rows[size_t(u)])
      if (u < v)
        unite(u, v);
  std::vector<uintlen_t> roots(tb_n);
  for (uintlen_t u{}; u < tb_n; ++u)
    roots[size_t(u)] = dsu.find_and_cache_root(u);
  return {std::move(roots), unions};
}

inline bool tb_joined_to_sea(const tb_dsu_answer_t &ans,
                             uintlen_t cell) noexcept {
  return ans.roots[size_t(cell)] == ans.roots[tb_cell(0, 0)];
}

// wetness : the sea is always wet ; a cell wets when the tide reaches its
// height while it is joined to the sea root .
inline bool tb_wet(const tb_dsu_answer_t &ans, uintlen_t tide, uintlen_t r,
                   uintlen_t c) noexcept {
  if (tb_is_sea(r, c))
    return true;
  const char cell = tb_map[r][c];
  if (cell == '#')
    return false;
  return tide >= tb_height(r, c) && tb_joined_to_sea(ans, tb_cell(r, c));
}

struct tb_state_t {
  uintlen_t cur_r{tb_gate_row[3]};
  uintlen_t cur_c{tb_gate_col[3]}; // the cursor opens on D 's sluice
  uint8_t gate_closed[6]{0, 0, 0, 0, 0, 0};
  uintlen_t gold{tb_gold};
  uintlen_t tide{};
  uintlen_t struck{};
  char strikes[7]{};
  bool pane{false};
  bool quit{false};
  std::string msg{"the almanac wants the reading order -- gate the coves"};

  tb_dsu_answer_t last_answer() const noexcept { return tb_unite(gate_closed); }
  char outcome() const noexcept {
    if (strikes[0] == '!')
      return 'L'; // the almanac broken
    if (struck == 6)
      return 'W';
    if (tide >= tb_peak && struck < 6)
      return 'L'; // the spring tide spent
    return 'p';
  }
};

inline void tb_load(tb_state_t &st) noexcept {
  st.cur_r = tb_gate_row[3];
  st.cur_c = tb_gate_col[3];
  for (uintlen_t g{}; g < 6; ++g)
    st.gate_closed[g] = 0;
  st.gold = tb_gold;
  st.tide = 0;
  st.struck = 0;
  for (uintlen_t i{}; i < 7; ++i)
    st.strikes[i] = 0;
  st.pane = false;
  st.quit = false;
  st.msg = "the almanac wants the reading order -- gate the coves";
}

// the strike check : the alphabetical scan , the almanac verdicts . the
// guard ends the cycle only when it is already broken or already satisfied
// -- the last tooth ( tide == peak ) still lets its strike land ( the
// syzygy pays at the spring tide 's final tooth ) .
inline void tb_strike_check(tb_state_t &st) noexcept {
  if (st.strikes[0] == '!' || st.struck == 6)
    return; // the water froze on a finished cycle
  const tb_dsu_answer_t ans = tb_unite(st.gate_closed);
  for (uintlen_t b{}; b < 6; ++b) {
    const uintlen_t r = tb_bell_row[b];
    const uintlen_t c = tb_bell_col[b];
    if (!tb_wet(ans, st.tide, r, c))
      continue;
    // already struck ? ( a struck bell stays rung )
    bool done{};
    for (uintlen_t i{}; i < st.struck; ++i)
      done = done || st.strikes[i] == tb_bell_name[b];
    if (done)
      continue;
    if (tb_almanac[st.struck] != tb_bell_name[b]) {
      st.strikes[0] = '!'; // the broken almanac marker
      return;
    }
    st.strikes[st.struck] = tb_bell_name[b];
    ++st.struck;
    if (st.struck == 6)
      return;
  }
}

inline void tb_apply_key(tb_state_t &st, char key) noexcept {
  const bool live = st.outcome() == 'p';
  switch (key) {
  case 'h':
  case 'a':
    if (st.cur_c)
      --st.cur_c;
    st.msg = "the cursor walks the harbor";
    return;
  case 'l':
  case 'd':
    if (st.cur_c + 1 < tb_w)
      ++st.cur_c;
    st.msg = "the cursor walks the harbor";
    return;
  case 'k':
  case 'w':
    if (st.cur_r)
      --st.cur_r;
    st.msg = "the cursor walks the harbor";
    return;
  case 'j':
  case 's':
    if (st.cur_r + 1 < tb_h)
      ++st.cur_r;
    st.msg = "the cursor walks the harbor";
    return;
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the DSU pane is up ( the live unions )"
                     : "the DSU pane is down";
    return;
  case 'r':
    tb_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  case 'x': {
    if (!live) {
      st.msg = "the cycle is over -- 'r' resets the lock";
      return;
    }
    const uintlen_t g = tb_gate_at(st.cur_r, st.cur_c);
    if (g == uintlen_t(-1)) {
      st.msg = "no sluice under the cursor";
      return;
    }
    if (st.gate_closed[g]) {
      st.msg = "that sluice is already shut";
      return;
    }
    const tb_dsu_answer_t ans = tb_unite(st.gate_closed);
    if (tb_wet(ans, st.tide, st.cur_r, st.cur_c)) {
      st.msg = "the sluice is under water -- the lock-keeper cannot reach";
      return;
    }
    if (!st.gold) {
      st.msg = "no gold left to shut a sluice";
      return;
    }
    st.gate_closed[g] = 1;
    --st.gold;
    st.msg = std::string("sluice g") + char('0' + g) +
             " SHUT -- the cove's union is cut ( gold " +
             std::to_string(unsigned(st.gold)) + " )";
    return;
  }
  case 'o': {
    if (!live) {
      st.msg = "the cycle is over -- 'r' resets the lock";
      return;
    }
    const uintlen_t g = tb_gate_at(st.cur_r, st.cur_c);
    if (g == uintlen_t(-1)) {
      st.msg = "no sluice under the cursor";
      return;
    }
    if (!st.gate_closed[g]) {
      st.msg = "that sluice already stands open";
      return;
    }
    st.gate_closed[g] = 0;
    st.msg = std::string("sluice g") + char('0' + g) +
             " OPEN -- the water rejoins the cove";
    return;
  }
  default:
    st.msg = std::string("the key '") + key +
             "' is not on the lock -- try hjkl xo g r q";
    return;
  }
}

inline void tb_beat(tb_state_t &st) noexcept {
  if (st.strikes[0] == '!' || st.struck == 6)
    return; // broken or satisfied -- the clock froze
  if (st.tide < tb_peak)
    ++st.tide;
  tb_strike_check(st);
}

inline void tb_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}

inline void tb_render(const tb_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "TIDEBELL -- the harbor tide lock ";
  title += pulse[st.tide % 4];
  tb_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  tb_pad(out, "");
  tb_pad(out, " keys: hjkl/wasd=cursor x=shut sluice ( gold ) o=open g=pane"
              " r=reset q=quit");
  tb_pad(out, "");
  const tb_dsu_answer_t ans = tb_unite(st.gate_closed);
  // the harbor + the height stairs ( the cursor rides brackets )
  for (uintlen_t r{}; r < tb_h; ++r) {
    std::string line = " ";
    for (uintlen_t c{}; c < tb_w; ++c) {
      char cell = tb_map[r][c];
      if (cell == '#')
        cell = '#';
      else if (tb_is_sea(r, c))
        cell = '~';
      else if (tb_gate_at(r, c) != uintlen_t(-1)) {
        const uintlen_t g = tb_gate_at(r, c);
        cell = st.gate_closed[g] ? '|' : '=';
        if (tb_wet(ans, st.tide, r, c))
          cell = '~';
      } else if (tb_is_bell(r, c)) {
        // the rung bell prints low -- wet means struck ( or the water is
        // on a broken almanac 's bell )
        cell = tb_wet(ans, st.tide, r, c) ? char(tb_map[r][c] + 32) : 'B';
      } else {
        cell = tb_wet(ans, st.tide, r, c) ? '~' : '.';
      }
      if (r == st.cur_r && c == st.cur_c) {
        line += '[';
        line += cell;
        line += ']';
      } else {
        line += cell;
        line += ' ';
      }
    }
    line += "  h:";
    for (uintlen_t c{}; c < tb_w; ++c) {
      const uintlen_t h = tb_height(r, c);
      line += char('0' + (h < 10 ? h : 9));
    }
    tb_pad(out, line);
  }
  tb_pad(out, "");
  std::string almanac = " the almanac order: ";
  for (uintlen_t i{}; i < 6; ++i)
    almanac += std::string(1, tb_almanac[i]) + " ";
  almanac += "| water's own: A D B E C F";
  tb_pad(out, almanac);
  {
    std::string struck = " struck:";
    if (st.strikes[0] == '!')
      struck += " THE ALMANAC BROKEN";
    else
      for (uintlen_t i{}; i < st.struck; ++i)
        struck += std::string(" ") + st.strikes[i];
    struck += "  ( " + std::to_string(unsigned(st.struck)) + "/6 )";
    tb_pad(out, struck);
    tb_pad(out, " the water strikes a bell the first step its height is met"
                " while joined");
    tb_pad(out, " to the sea root -- gate the coves to re-sequence the"
                " strikes .");
  }
  tb_pad(
      out, " tide " + std::to_string(unsigned(st.tide)) + "/" +
               std::to_string(unsigned(tb_peak)) + " gold " +
               std::to_string(unsigned(st.gold)) + "  [shut: " +
               [&] {
                 std::string s;
                 for (uintlen_t g{}; g < 6; ++g)
                   s += st.gate_closed[g] ? char('0' + g) : '.';
                 return s;
               }() +
               "]");
  if (st.pane) {
    std::string pane = " pane: joined-to-sea ";
    for (uintlen_t b{}; b < 6; ++b)
      pane += std::string(1, tb_bell_name[b]) +
              (tb_joined_to_sea(ans, tb_cell(tb_bell_row[b], tb_bell_col[b]))
                   ? "+"
                   : "-") +
              " ";
    pane += "| unions " + std::to_string(unsigned(ans.unions));
    tb_pad(out, pane);
    tb_pad(out, " the kernel: disjoint_set_union_t -- rebuilt every step");
    tb_pad(out, " ( find_and_unite_root over the live channel graph )");
  } else {
    tb_pad(out, " the DSU rides dsu.hpp -- every step rebuilds the union");
    tb_pad(out, " over the channel graph ; 'g' shows the bells ' sea roots .");
    tb_pad(out, " a shut sluice blocks , an open one passes .");
  }
  tb_pad(out, "");
  if (st.outcome() == 'W')
    tb_pad(out, " THE ALMANAC SATISFIED -- six strikes in the reading order");
  else if (st.outcome() == 'L')
    tb_pad(out, st.strikes[0] == '!'
                    ? " THE ALMANAC BROKEN -- a strike landed out of order"
                    : " THE SPRING TIDE SPENT -- bells left unstruck");
  else
    tb_pad(out, std::string(" note: ") + st.msg);
  std::string digest = "[D] c";
  digest += char('0' + st.cur_r);
  digest += char('0' + st.cur_c);
  digest += " s";
  uintlen_t mask{};
  for (uintlen_t g{}; g < 6; ++g)
    mask |= uintlen_t(st.gate_closed[g]) << g;
  digest += std::to_string(unsigned(mask));
  digest += " b";
  digest += std::to_string(unsigned(st.gold));
  digest += " n";
  digest += std::to_string(unsigned(st.struck));
  digest += " t";
  digest += std::to_string(unsigned(st.tide));
  digest += " o";
  digest += st.outcome();
  tb_pad(out, digest);
  while (out.size() < tb_frame_bytes)
    tb_pad(out, "");
  out.resize(tb_frame_bytes);
}

inline bool tb_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % tb_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / tb_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * tb_frame_bytes, tb_frame_bytes);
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
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
  }
  return true;
}

inline std::string tb_last_digest(const std::string &frames) noexcept {
  if (frames.size() < tb_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - tb_frame_bytes, tb_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t tb_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// THE INDEPENDENT MODEL : the author 's own flood-fill ( a plain queue ,
// no DSU , no lib types ) + the same almanac rules , step for step .
struct tb_model_t {
  uintlen_t cur_r{tb_gate_row[3]};
  uintlen_t cur_c{tb_gate_col[3]};
  uint8_t gate_closed[6]{};
  uintlen_t gold{tb_gold};
  uintlen_t tide{};
  uintlen_t struck{};
  char strikes[7]{};

  static bool msea(uintlen_t r, MJZ_MAYBE_UNUSED uintlen_t c) noexcept {
    return r == 0 || r == tb_h - 1;
  }
  static bool mpass(uintlen_t r, uintlen_t c, const uint8_t *gc) noexcept {
    if (msea(r, c))
      return true;
    if (tb_map[r][c] == '#')
      return false;
    for (uintlen_t g{}; g < 6; ++g)
      if (tb_gate_row[g] == r && tb_gate_col[g] == c)
        return !gc[g];
    return true;
  }
  static uintlen_t mheight(uintlen_t r, uintlen_t c) noexcept {
    for (uintlen_t b{}; b < 6; ++b)
      if (tb_bell_row[b] == r && tb_bell_col[b] == c)
        return tb_bell_h[b];
    for (uintlen_t g{}; g < 6; ++g)
      if (tb_gate_row[g] == r && tb_gate_col[g] == c)
        return tb_gate_h;
    return 1 + (r * 5 + c * 3) % 7;
  }
  // the flood fill : which cells the sea can reach at all
  static std::vector<uint8_t> mreach(const uint8_t *gc) noexcept {
    std::vector<uint8_t> reach(tb_n, 0);
    std::vector<uintlen_t> queue;
    for (uintlen_t c{}; c < tb_w; ++c) {
      reach[tb_cell(0, c)] = 1;
      queue.push_back(tb_cell(0, c));
      reach[tb_cell(tb_h - 1, c)] = 1;
      queue.push_back(tb_cell(tb_h - 1, c));
    }
    for (uintlen_t head{}; head < queue.size(); ++head) {
      const uintlen_t u = queue[head];
      const uintlen_t r = u / tb_w;
      const uintlen_t c = u % tb_w;
      const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      for (auto &d : dirs) {
        const int nr = int(r) + d[0];
        const int nc = int(c) + d[1];
        if (nr < 0 || nc < 0 || nr >= int(tb_h) || nc >= int(tb_w))
          continue;
        const uintlen_t v = tb_cell(uintlen_t(nr), uintlen_t(nc));
        if (reach[v] || !mpass(uintlen_t(nr), uintlen_t(nc), gc))
          continue;
        reach[v] = 1;
        queue.push_back(v);
      }
    }
    return reach;
  }
  static bool mwet(uintlen_t r, uintlen_t c, uintlen_t tide,
                   const std::vector<uint8_t> &reach) noexcept {
    if (msea(r, c))
      return true;
    if (tb_map[r][c] == '#')
      return false;
    return tide >= mheight(r, c) && reach[tb_cell(r, c)];
  }
  char outcome() const noexcept {
    if (strikes[0] == '!')
      return 'L';
    if (struck == 6)
      return 'W';
    if (tide >= tb_peak && struck < 6)
      return 'L';
    return 'p';
  }
  void strike_check() noexcept {
    if (strikes[0] == '!' || struck == 6)
      return; // the water froze on a finished cycle
    const std::vector<uint8_t> reach = mreach(gate_closed);
    for (uintlen_t b{}; b < 6; ++b) {
      const uintlen_t r = tb_bell_row[b];
      const uintlen_t c = tb_bell_col[b];
      if (!mwet(r, c, tide, reach))
        continue;
      bool done{};
      for (uintlen_t i{}; i < struck; ++i)
        done = done || strikes[i] == tb_bell_name[b];
      if (done)
        continue;
      if (tb_almanac[struck] != tb_bell_name[b]) {
        strikes[0] = '!';
        return;
      }
      strikes[struck] = tb_bell_name[b];
      ++struck;
      if (struck == 6)
        return;
    }
  }
  void step(char k) noexcept {
    const bool live = outcome() == 'p';
    switch (k) {
    case 'h':
    case 'a':
      if (cur_c)
        --cur_c;
      break;
    case 'l':
    case 'd':
      if (cur_c + 1 < tb_w)
        ++cur_c;
      break;
    case 'k':
    case 'w':
      if (cur_r)
        --cur_r;
      break;
    case 'j':
    case 's':
      if (cur_r + 1 < tb_h)
        ++cur_r;
      break;
    case 'g':
      break; // the pane carries no lock state
    case 'r':
      cur_r = tb_gate_row[3];
      cur_c = tb_gate_col[3];
      for (uintlen_t g{}; g < 6; ++g)
        gate_closed[g] = 0;
      gold = tb_gold;
      tide = 0;
      struck = 0;
      for (uintlen_t i{}; i < 7; ++i)
        strikes[i] = 0;
      break;
    case 'x': {
      if (!live)
        break;
      uintlen_t g = uintlen_t(-1);
      for (uintlen_t i{}; i < 6; ++i)
        if (tb_gate_row[i] == cur_r && tb_gate_col[i] == cur_c)
          g = i;
      if (g == uintlen_t(-1) || gate_closed[g] || !gold)
        break;
      const std::vector<uint8_t> reach = mreach(gate_closed);
      if (mwet(cur_r, cur_c, tide, reach))
        break;
      gate_closed[g] = 1;
      --gold;
      break;
    }
    case 'o': {
      if (!live)
        break;
      uintlen_t g = uintlen_t(-1);
      for (uintlen_t i{}; i < 6; ++i)
        if (tb_gate_row[i] == cur_r && tb_gate_col[i] == cur_c)
          g = i;
      if (g == uintlen_t(-1) || !gate_closed[g])
        break;
      gate_closed[g] = 0;
      break;
    }
    default:
      break;
    }
    if (strikes[0] == '!' || struck == 6) {
      // frozen : a finished cycle beats no further
    } else {
      if (tide < tb_peak)
        ++tide;
      strike_check();
    }
    // note : the digest carries no tick , the tide IS the clock
  }
  std::string digest() const noexcept {
    std::string out = "[D] c";
    out += char('0' + cur_r);
    out += char('0' + cur_c);
    out += " s";
    uintlen_t mask{};
    for (uintlen_t g{}; g < 6; ++g)
      mask |= uintlen_t(gate_closed[g]) << g;
    out += std::to_string(unsigned(mask));
    out += " b";
    out += std::to_string(unsigned(gold));
    out += " n";
    out += std::to_string(unsigned(struck));
    out += " t";
    out += std::to_string(unsigned(tide));
    out += " o";
    out += outcome();
    return out;
  }
};

} // namespace tidebell_detail

// the app face : the closure 's captures ARE the lock state .
inline tui_app_t make_tidebell_app() noexcept {
  tidebell_detail::tb_state_t st{};
  tidebell_detail::tb_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      tidebell_detail::tb_apply_key(st, key);
    tidebell_detail::tb_beat(st);
    tidebell_detail::tb_render(st, io);
    if (st.quit) {
      const std::string bye_title = "TIDEBELL closed -- the tide rests";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace tidebell_detail {

inline int tb_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("tidebell: %s ... FAIL\n", desc);
  } else {
    std::printf("tidebell: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_tidebell_facts() noexcept {
  using namespace tidebell_detail;
  int total = 0;
  int failed = 0;

  // the census
  {
    uintlen_t gates{}, bells{}, rocks{}, seas{};
    for (uintlen_t r{}; r < tb_h; ++r)
      for (uintlen_t c{}; c < tb_w; ++c) {
        if (tb_gate_at(r, c) != uintlen_t(-1))
          ++gates;
        if (tb_is_bell(r, c))
          ++bells;
        if (tb_map[r][c] == '#')
          ++rocks;
        if (tb_is_sea(r, c))
          ++seas;
      }
    tb_fact(gates == 6 && bells == 6 && rocks == 36 && seas == 20,
            "the harbor : 6 sluices , 6 bells , 36 rocks , 20 sea cells", total,
            failed);
  }
  // the open lock : every bell joined to the sea root
  {
    uint8_t gc[6]{};
    const tb_dsu_answer_t ans = tb_unite(gc);
    bool all = true;
    for (uintlen_t b{}; b < 6; ++b)
      all =
          all && tb_joined_to_sea(ans, tb_cell(tb_bell_row[b], tb_bell_col[b]));
    uintlen_t joined_cells{};
    for (uintlen_t u{}; u < tb_n; ++u)
      joined_cells += tb_joined_to_sea(ans, u);
    tb_fact(all && joined_cells == tb_n - 36,
            "the open lock : all six bells joined to the sea root ( every "
            "passable cell rides the water 's component )",
            total, failed);
  }
  // the shut sluice cuts its cove : shut g3 and D+ the pocket cells part
  {
    uint8_t gc[6]{};
    gc[3] = 1; // shut D 's sluice
    const tb_dsu_answer_t ans = tb_unite(gc);
    bool cut = !tb_joined_to_sea(ans, tb_cell(tb_bell_row[3], tb_bell_col[3]));
    for (uintlen_t r = 5; r <= 6; ++r)
      for (uintlen_t c = 1; c <= 2; ++c)
        cut = cut && !tb_joined_to_sea(ans, tb_cell(r, c));
    bool others = true;
    for (uintlen_t b : {0u, 1u, 2u, 4u, 5u})
      others = others &&
               tb_joined_to_sea(ans, tb_cell(tb_bell_row[b], tb_bell_col[b]));
    tb_fact(cut && others,
            "shutting g3 cuts D 's cove alone -- the other five bells stay "
            "joined",
            total, failed);
  }
  // the heights table
  {
    bool h = tb_height(tb_bell_row[0], tb_bell_col[0]) == 2 &&
             tb_height(tb_bell_row[3], tb_bell_col[3]) == 3 &&
             tb_height(tb_bell_row[2], tb_bell_col[2]) == 6 &&
             tb_height(tb_bell_row[5], tb_bell_col[5]) == 9 &&
             tb_height(1, 1) == 9;
    tb_fact(h,
            "the stair table : A2 D3 B4 E5 C6 F9 , every sluice at 9 ( the "
            "lock-keeper 's reach )",
            total, failed);
  }
  // the idle lock : the water strikes A then D -- the almanac breaks at
  // the third tooth
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 5, frames);
    tb_fact(tb_last_digest(frames) == "[D] c61 s0 b6 n1 t3 oL",
            "5 idle steps : A strikes at tide 2 , D strikes at tide 3 -- the "
            "almanac breaks ( n1 , the clock frozen at 3 )",
            total, failed);
    const std::string last =
        frames.substr(frames.size() - tb_frame_bytes, tb_frame_bytes);
    tb_fact(last.find("THE ALMANAC BROKEN") != std::string::npos,
            "the broken frame carries the THE ALMANAC BROKEN banner", total,
            failed);
  }
  // a shut sluice holds its cove : shut g3 at tide 1 , the water 's D
  // strike is held
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x....", 0, frames);
    tb_fact(tb_last_digest(frames) == "[D] c61 s8 b5 n2 t5 oL",
            "script x.... : g3 shut at tide 1 holds D , A ( t2 ) + B ( t4 ) "
            "strike in order , then E ( t5 ) lands before C -- broken at n2",
            total, failed);
  }
  // THE WIN : the full lock-keeping script , the almanac satisfied at the
  // spring tide 's last tooth
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xlllxlllxhhhhhholllolllo", 0, frames);
    tb_fact(tb_last_digest(frames) == "[D] c67 s0 b3 n6 t24 oW",
            "the 24-key win script : six strikes in the reading order at the "
            "last tooth ( W )",
            total, failed);
    const std::string last =
        frames.substr(frames.size() - tb_frame_bytes, tb_frame_bytes);
    tb_fact(last.find("THE ALMANAC SATISFIED") != std::string::npos,
            "the win frame carries the THE ALMANAC SATISFIED banner", total,
            failed);
  }
  // the shut-while-wet law : at tide 9+ the sluice is under water
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, ".........x", 0, frames);
    tb_fact(tb_last_digest(frames) == "[D] c61 s0 b6 n1 t3 oL",
            "ten idle steps then 'x' : the almanac broke at tide 3 ( the wet "
            "sluice never matters )",
            total, failed);
    tui_app_t app2 = make_tidebell_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "x...o...x", 0, frames2);
    tb_fact(tb_last_digest(frames2) == "[D] c61 s0 b5 n2 t5 oL",
            "script x...o...x : reopen D 's sluice at tide 5 -- D strikes out "
            "of order ( n2 then broken )",
            total, failed);
  }
  // the pane
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, "g", 0, frames);
    const std::string last =
        frames.substr(frames.size() - tb_frame_bytes, tb_frame_bytes);
    tb_fact(last.find("pane: joined-to-sea") != std::string::npos &&
                last.find("disjoint_set_union_t") != std::string::npos,
            "a single 'g' lifts the DSU pane ( the kernel 's own name )", total,
            failed);
    tb_fact(tb_last_digest(frames) == "[D] c61 s0 b6 n0 t1 op",
            "the pane key itself still rides the tide ( t1 )", total, failed);
  }
  // the cursor walk + the unknown key
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, "klhh", 0, frames);
    tb_fact(tb_last_digest(frames) == "[D] c50 s0 b6 n1 t3 oL",
            "script klhh walks the cursor ( c61 -> c50 ) ; the idle almanac "
            "breaks at tide 3 underfoot",
            total, failed);
    tui_app_t app2 = make_tidebell_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "z", 0, frames2);
    tb_fact(tb_last_digest(frames2) == "[D] c61 s0 b6 n0 t1 op",
            "an unknown key still steps the tide ( the lock ignores it )",
            total, failed);
  }
  // determinism
  {
    tui_app_t app_a = make_tidebell_app();
    tui_app_t app_b = make_tidebell_app();
    std::string fa, fb;
    tui_host_t::run_scripted(app_a, "xlg.o", 4, fa);
    tui_host_t::run_scripted(app_b, "xlg.o", 4, fb);
    tb_fact(fa == fb, "the same script twice renders byte-identical streams",
            total, failed);
    const char *why = "";
    tb_fact(tb_audit_frames(fa, 9, why),
            "the 9-frame stream audits clean ( 24x80 , CSI-clean )", total,
            failed);
  }
  // three DIFFERENT scripts render DIFFERENT frames
  {
    tui_app_t a = make_tidebell_app();
    tui_app_t b = make_tidebell_app();
    tui_app_t c = make_tidebell_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(a, "h", 2, fa);
    tui_host_t::run_scripted(b, "l", 2, fb);
    tui_host_t::run_scripted(c, "x", 2, fc);
    tb_fact(fa != fb && fb != fc && fa != fc,
            "scripts h / l / x render three different frame streams", total,
            failed);
  }
  // the reset
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xlll", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    tb_fact(tb_last_digest(frames2) == "[D] c61 s0 b6 n0 t1 op",
            "'r' after four keys restores the opening lock", total, failed);
  }
  // THE FRAME AUDIT : 12 frames , 24x80 , via run_scripted
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xlgxg.rh", 4, frames);
    const char *why = "";
    tb_fact(tb_audit_frames(frames, 12, why),
            "THE FRAME AUDIT : the 12-frame stream ( 8 keys + 4 settles ) "
            "audits clean",
            total, failed);
  }
  // the end-to-end piped face
  {
    tui_host_t host;
    tui_app_t app = make_tidebell_app();
    std::string capture;
    host.run_piped(app, "xq", 30, capture);
    const bool whole = capture.size() >= tb_frame_bytes;
    tb_fact(whole &&
                capture.substr(capture.size() - tb_frame_bytes)
                        .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                capture.find("TIDEBELL closed") != std::string::npos,
            "the piped capture ends in the whole TIDEBELL goodbye frame", total,
            failed);
  }
  {
    tui_app_t app = make_tidebell_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "lq", 0, frames);
    tb_fact(steps == 1,
            "'q' quits on the second step of lq ( the goodbye frame is the "
            "last )",
            total, failed);
  }
  std::printf("tidebell facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// >= 1000 deterministic seeded checks : the DSU partition vs a brute
// flood-fill on random harbors + the union-count law + random key scripts
// replayed through the real app vs the independent model .
inline int run_tidebell_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace tidebell_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random harbors -- the DSU components vs the brute flood-fill
  for (uintlen_t round{}; round < rounds; ++round) {
    constexpr uintlen_t fw = 7, fh = 5, fn = fw * fh;
    std::vector<char> grid(fn);
    for (auto &cell : grid)
      cell = char((tb_next(state) % 5 == 0)
                      ? '#'
                      : ((tb_next(state) % 6 == 0) ? '~' : '.'));
    // the sea seeds the flood ; ~ cells are sea , # blocks , . passes ;
    // the arm rides ONE shared open-bit for its sluice cells
    const uintlen_t ngates = 1 + uintlen_t(tb_next(state) % 4);
    std::vector<uint8_t> gc(ngates, 0);
    for (uintlen_t g{}; g < ngates; ++g)
      gc[g] = uint8_t(tb_next(state) % 2);
    for (uintlen_t g{}; g < ngates; ++g) {
      const uintlen_t cell = uintlen_t(tb_next(state) % fn);
      if (grid[size_t(cell)] == '.') {
        grid[size_t(cell)] = '=';
      } else
        gc[g] = 0; // only a dock cell may host the sluice
    }
    const bool open = gc[0] != 0;
    const auto passable = [&](uintlen_t u) noexcept {
      const char cell = grid[size_t(u)];
      if (cell == '#')
        return false;
      if (cell == '=')
        return open; // the shut sluice blocks , the open one passes
      return true;
    };
    std::vector<std::vector<uintlen_t>> rows(fn);
    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (uintlen_t r{}; r < fh; ++r)
      for (uintlen_t c{}; c < fw; ++c) {
        const uintlen_t u = r * fw + c;
        if (!passable(u))
          continue;
        for (auto &d : dirs) {
          const int nr = int(r) + d[0];
          const int nc = int(c) + d[1];
          if (nr < 0 || nc < 0 || nr >= int(fh) || nc >= int(fw))
            continue;
          const uintlen_t v = uintlen_t(nr) * fw + uintlen_t(nc);
          if (passable(v))
            rows[size_t(u)].push_back(v);
        }
      }
    // the DSU ( the lib kernel )
    std::vector<uintlen_t> store(fn);
    disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
        std::span<uintlen_t>(store)};
    dsu.init(fn);
    uintlen_t unions{};
    for (uintlen_t u{}; u < fn; ++u)
      for (uintlen_t v : rows[size_t(u)])
        if (u < v && dsu.find_and_unite_root(u, v))
          ++unions;
    // the brute flood-fill components ( a plain queue )
    std::vector<uintlen_t> comp(fn, uintlen_t(-1));
    uintlen_t ncomp{};
    for (uintlen_t s{}; s < fn; ++s) {
      if (comp[size_t(s)] != uintlen_t(-1) || !passable(s))
        continue;
      std::vector<uintlen_t> queue{s};
      comp[size_t(s)] = ncomp;
      for (uintlen_t head{}; head < queue.size(); ++head) {
        const uintlen_t u = queue[head];
        for (uintlen_t v : rows[size_t(u)])
          if (comp[size_t(v)] == uintlen_t(-1)) {
            comp[size_t(v)] = ncomp;
            queue.push_back(v);
          }
      }
      ++ncomp;
    }
    ++checks;
    bool partition = true;
    for (uintlen_t probe{}; probe < 12; ++probe) {
      const uintlen_t a = uintlen_t(tb_next(state) % fn);
      const uintlen_t b = uintlen_t(tb_next(state) % fn);
      if (a == b)
        continue; // the self-pair on a dead cell is no live component
      const bool ua = dsu.find_and_cache_root(a) == dsu.find_and_cache_root(b);
      const bool ub = comp[size_t(a)] != uintlen_t(-1) &&
                      comp[size_t(a)] == comp[size_t(b)];
      partition = partition && ua == ub;
    }
    if (!partition)
      ++fails;
    // the union-count law : successful unions + components == live cells
    // ( every successful union folds one component away )
    ++checks;
    uintlen_t live{};
    for (uintlen_t u{}; u < fn; ++u)
      live += passable(u);
    if (unions + ncomp != live)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklawdsxogrz";
  for (uintlen_t round{}; round < 400; ++round) {
    tb_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + tb_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(tb_next(state) % key_bag.size())];
    tui_app_t app = make_tidebell_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0);
    ++checks;
    if (tb_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!tb_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("tidebell self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace tidebell_detail

inline int run_tidebell() noexcept {
  return tidebell_detail::run_tidebell_facts() |
         tidebell_detail::run_tidebell_selffuzz(1500, 0x7469646533131ULL);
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
run_test_graph_users_tui_live_comp_agent_a_usage_tidebell(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return tidebell_detail::run_tidebell_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_a_tidebell_FILE_
