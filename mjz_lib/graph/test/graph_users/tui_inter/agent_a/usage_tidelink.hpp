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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_tidelink_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_tidelink_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dsu.hpp"
#include "../../../tui_host.hpp"

// LIVE-ARCADE project 4 -- TIDELINK ( agent_a , the union-find face ) :
// the spanwright is steered by wasd across a drowning archipelago . the
// game IS the partition : EVERY action re-runs the lib DSU from scratch
// over the live span set ( a fresh ranked disjoint_set_union_t per
// recompute , every span one find_and_unite_root ) and the board 's
// letters ARE the recomputed roots -- knit two isles and a whole region
// flips its letter under your eyes . the tide is the clock : every span
// toggle winds it ( turn / 10 plus forced surges ) and the low isles
// drown , tearing their spans out of the partition -- components SPLIT
// live ( removal is free in a from-scratch recompute , the thing an
// incremental DSU can not answer ) . win : the home beacon and the vault
// end in one component before the flood takes them . the app state rides
// the std::function 's captures ( cause : the keys ; effect : the
// frame ) .
namespace mjz::graph_ns::test_ns {
namespace tidelink_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t tidelink_w = 12;
inline constexpr uintlen_t tidelink_h = 9;
inline constexpr uintlen_t tidelink_n = tidelink_w * tidelink_h;
inline constexpr uintlen_t tidelink_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t tidelink_isles = 53;
inline constexpr uintlen_t tidelink_home = tidelink_w + 1;       // (1,1)
inline constexpr uintlen_t tidelink_vault = 7 * tidelink_w + 10; // (7,10)
inline constexpr const char *tidelink_arena[tidelink_h] = {
    "############", "#H...#....g#", "#.#..#..#..#",
    "#.#.....#..#", "#...###.#..#", "#.#...#....#",
    "#.#.#..##..#", "#.g.....#.V#", "############"};
inline constexpr const char *tidelink_elevs[tidelink_h] = {
    "000000000000", "033220343420", "030130340330",
    "030132220340", "031100020330", "030111022430",
    "030101100330", "021111110330", "000000000000"};

inline bool tidelink_is_isle(char cell) noexcept { return cell != '#'; }

inline uintlen_t tidelink_cell(uintlen_t row, uintlen_t col) noexcept {
  return row * tidelink_w + col;
}

inline uintlen_t tidelink_elev(uintlen_t row, uintlen_t col) noexcept {
  return uintlen_t(tidelink_elevs[row][col] - '0');
}

// the prebuilt spans : the home corner is pre-knit and the vault keeps
// one approach span -- the opening board already shows merged pairs .
inline constexpr const char *tidelink_prebuilt[3] = {"E", "S", "S"};
inline constexpr uintlen_t tidelink_prebuilt_at[3][2] = {
    {1, 1}, {1, 1}, {6, 10}};

inline void tidelink_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string tidelink_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct tidelink_state_t {
  std::array<std::string, tidelink_h> grid{};
  std::array<unsigned char, tidelink_n> east{};  // span (r,c)-(r,c+1)
  std::array<unsigned char, tidelink_n> south{}; // span (r,c)-(r+1,c)
  int cur_r{1}, cur_c{1};
  char facing{'-'};
  uintlen_t turn{};
  uintlen_t surges{};
  uintlen_t gold{};
  bool overlay{};
  char outcome{'p'}; // p playing , W span holds , F flooded
  std::string msg{"the tide is out -- knit the spans to the vault"};
  bool quit{};
  uintlen_t tick{};
};

inline uintlen_t tidelink_tide(const tidelink_state_t &st) noexcept {
  return st.turn / 10 + st.surges;
}

inline bool tidelink_dry(const tidelink_state_t &st, uintlen_t row,
                         uintlen_t col) noexcept {
  return row < tidelink_h && col < tidelink_w &&
         tidelink_is_isle(st.grid[row][col]) &&
         tidelink_elev(row, col) > tidelink_tide(st);
}

inline void tidelink_load_arena(tidelink_state_t &st) noexcept {
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    st.grid[row] = tidelink_arena[row];
  st.east.fill(0);
  st.south.fill(0);
  for (uintlen_t idx = 0; idx < 3; ++idx) {
    const uintlen_t r = tidelink_prebuilt_at[idx][0];
    const uintlen_t c = tidelink_prebuilt_at[idx][1];
    if (tidelink_prebuilt[idx][0] == 'E')
      st.east[tidelink_cell(r, c)] = 1;
    else
      st.south[tidelink_cell(r, c)] = 1;
  }
  st.cur_r = 1;
  st.cur_c = 1;
  st.facing = '-';
  st.turn = 0;
  st.surges = 0;
  st.gold = 0;
  st.overlay = false;
  st.outcome = 'p';
  st.msg = "the tide is out -- knit the spans to the vault";
  st.quit = false;
}

// the live recompute : a FRESH ranked lib DSU over every span of the
// current board . the view answers the roots , the letters ( the
// canonical row-major first-seen spelling ) , the component count , the
// dry count , the span count and the home-vault united bit -- pure
// function of the state , no mutation of the state .
struct tidelink_view_t {
  std::array<uintlen_t, tidelink_n> root{};
  std::array<char, tidelink_n> letter{};
  std::array<unsigned char, tidelink_n> dry{};
  uintlen_t spans{};
  uintlen_t comps{};
  uintlen_t dry_count{};
  bool united{};
};

inline void tidelink_recompute(const tidelink_state_t &st,
                               tidelink_view_t &v) noexcept {
  std::vector<uintlen_t> store(2 * tidelink_n, 0);
  disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(store)};
  dsu.init(tidelink_n);
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    for (uintlen_t col = 0; col < tidelink_w; ++col)
      v.dry[tidelink_cell(row, col)] =
          static_cast<unsigned char>(tidelink_dry(st, row, col) ? 1 : 0);
  v.spans = 0;
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    for (uintlen_t col = 0; col < tidelink_w; ++col) {
      const uintlen_t self = tidelink_cell(row, col);
      if (!v.dry[self])
        continue;
      if (col + 1 < tidelink_w && st.east[self] && v.dry[self + 1]) {
        dsu.find_and_unite_root(self, self + 1);
        ++v.spans;
      }
      if (row + 1 < tidelink_h && st.south[self] && v.dry[self + tidelink_w]) {
        dsu.find_and_unite_root(self, self + tidelink_w);
        ++v.spans;
      }
    }
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    for (uintlen_t col = 0; col < tidelink_w; ++col) {
      const uintlen_t self = tidelink_cell(row, col);
      v.root[self] = self;
      v.letter[self] = 0;
    }
  std::array<char, tidelink_n> root_letter{};
  root_letter.fill(0);
  uintlen_t letter_index = 0;
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    for (uintlen_t col = 0; col < tidelink_w; ++col) {
      const uintlen_t self = tidelink_cell(row, col);
      if (!v.dry[self])
        continue;
      ++v.dry_count;
      const uintlen_t root = dsu.find_and_cache_root(self);
      v.root[self] = root;
      if (!root_letter[root]) {
        root_letter[root] = char('A' + (letter_index % 26u));
        ++letter_index;
      }
      v.letter[self] = root_letter[root];
    }
  v.comps = letter_index;
  v.united = v.dry[tidelink_home] && v.dry[tidelink_vault] &&
             v.root[tidelink_home] == v.root[tidelink_vault];
}

// the digest line : the fuzz oracle rebuilds this string from its own
// independent flood-fill model and the two must match byte-for-byte
inline std::string tidelink_digest(const tidelink_state_t &st,
                                   const tidelink_view_t &v) noexcept {
  std::string out = "[D] w";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " f";
  out += st.facing;
  out += " b";
  out += std::to_string(unsigned(v.spans));
  out += " g";
  out += std::to_string(unsigned(st.gold));
  out += " n";
  out += std::to_string(unsigned(v.comps));
  out += " t";
  out += std::to_string(unsigned(st.turn));
  out += " e";
  out += std::to_string(unsigned(tidelink_tide(st)));
  out += " s";
  out += std::to_string(unsigned(st.surges));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  out += " u";
  out += std::to_string(unsigned(v.united ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

// the settle after every tide-winding action : prune the drowned spans ,
// recompute the partition , take the gold , call the win , call the flood
inline void tidelink_settle(tidelink_state_t &st) noexcept {
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    for (uintlen_t col = 0; col < tidelink_w; ++col) {
      const uintlen_t self = tidelink_cell(row, col);
      if (st.east[self] &&
          (!tidelink_dry(st, row, col) || !tidelink_dry(st, row, col + 1)))
        st.east[self] = 0;
      if (st.south[self] &&
          (!tidelink_dry(st, row, col) || !tidelink_dry(st, row + 1, col)))
        st.south[self] = 0;
    }
  if (st.outcome != 'p')
    return;
  tidelink_view_t v;
  tidelink_recompute(st, v);
  if (!v.dry[tidelink_cell(uintlen_t(st.cur_r), uintlen_t(st.cur_c))]) {
    st.outcome = 'F';
    st.msg = "the flood takes the spanwright";
    return;
  }
  if (!v.dry[tidelink_home]) {
    st.outcome = 'F';
    st.msg = "the home beacon drowns -- all is lost";
    return;
  }
  if (!v.dry[tidelink_vault]) {
    st.outcome = 'F';
    st.msg = "the vault drowns -- all is lost";
    return;
  }
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    for (uintlen_t col = 0; col < tidelink_w; ++col)
      if (st.grid[row][col] == 'g' && v.dry[tidelink_cell(row, col)] &&
          v.root[tidelink_cell(row, col)] == v.root[tidelink_home]) {
        st.grid[row][col] = '.';
        ++st.gold;
        st.msg = "a gold isle locks onto the span !";
      }
  if (v.united) {
    st.outcome = 'W';
    st.msg = "THE SPAN HOLDS -- the beacon reaches the vault";
  }
}

inline bool tidelink_try_move(tidelink_state_t &st, int dr, int dc) noexcept {
  const int nr = st.cur_r + dr;
  const int nc = st.cur_c + dc;
  if (nr < 0 || nc < 0 || nr >= int(tidelink_h) || nc >= int(tidelink_w)) {
    st.msg = "the world has edges -- blocked";
    return false;
  }
  if (!tidelink_is_isle(st.grid[uintlen_t(nr)][uintlen_t(nc)])) {
    st.msg = "solid sea-stack blocks the way";
    return false;
  }
  if (!tidelink_dry(st, uintlen_t(nr), uintlen_t(nc))) {
    st.msg = "that isle lies under the tide";
    return false;
  }
  st.cur_r = nr;
  st.cur_c = nc;
  st.msg = "you step to (" + std::to_string(unsigned(nr)) + "," +
           std::to_string(unsigned(nc)) + ")";
  return true;
}

inline void tidelink_apply_key(tidelink_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  int dr = 0;
  int dc = 0;
  if (key == 'w' || key == 'k')
    dr = -1;
  if (key == 'a' || key == 'h')
    dc = -1;
  if (key == 's' || key == 'j')
    dr = 1;
  if (key == 'd' || key == 'l')
    dc = 1;
  if (dr != 0 || dc != 0) {
    if (st.outcome != 'p')
      return; // frozen : not even the facing turns
    st.facing = (key == 'w' || key == 'k')   ? 'w'
                : (key == 'a' || key == 'h') ? 'a'
                : (key == 's' || key == 'j') ? 's'
                                             : 'd';
    if (key == 'w' || key == 'a' || key == 's' || key == 'd')
      tidelink_try_move(st, dr, dc);
    return;
  }
  switch (key) {
  case 'x': {
    if (st.outcome != 'p')
      break;
    if (st.facing == '-') {
      st.msg = "face a gap first ( hjkl or wasd )";
      break;
    }
    const int dr2 = st.facing == 'w' ? -1 : st.facing == 's' ? 1 : 0;
    const int dc2 = st.facing == 'a' ? -1 : st.facing == 'd' ? 1 : 0;
    const int nr = st.cur_r + dr2;
    const int nc = st.cur_c + dc2;
    if (nr < 0 || nc < 0 || nr >= int(tidelink_h) || nc >= int(tidelink_w)) {
      st.msg = "the world has edges -- nothing to span";
      break;
    }
    if (!tidelink_is_isle(st.grid[uintlen_t(nr)][uintlen_t(nc)])) {
      st.msg = "no isle there to span";
      break;
    }
    if (!tidelink_dry(st, uintlen_t(nr), uintlen_t(nc))) {
      st.msg = "the tide owns that isle -- no span";
      break;
    }
    // the span slot : east rides at the west end , south at the north end
    const uintlen_t slot_row = uintlen_t(dr2 < 0 ? nr : st.cur_r);
    const uintlen_t slot_col = uintlen_t(dc2 < 0 ? nc : st.cur_c);
    const uintlen_t slot = tidelink_cell(slot_row, slot_col);
    unsigned char &slot_ref = dr2 != 0 ? st.south[slot] : st.east[slot];
    if (slot_ref) {
      slot_ref = 0;
      st.msg = "a span falls into the sea";
    } else {
      slot_ref = 1;
      st.msg = "a fresh span knits two isles";
    }
    ++st.turn; // every toggle winds the tide clock , even a removal
    tidelink_settle(st);
    break;
  }
  case 't':
    if (st.outcome != 'p')
      break;
    ++st.surges;
    st.msg = "the tide surges -- low isles drown";
    tidelink_settle(st);
    break;
  case 'o':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "elevation overlay on -- the depth digits"
                        : "elevation overlay off";
    break;
  case 'r':
    tidelink_load_arena(st);
    st.msg = "the shoal resets -- the tide rolls back";
    break;
  default:
    break; // unknown keys are ignored ( no state , no flash )
  }
}

inline void tidelink_render(const tidelink_state_t &st,
                            std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "TIDELINK -- knit the spans before the tide ";
  title += pulse[st.tick % 4];
  tidelink_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  tidelink_pad(" keys: wasd=step  hjkl=face  x=span  t=surge  o=elev  r=reset  "
               "q=quit",
               out);
  tidelink_view_t v;
  tidelink_recompute(st, v);
  std::string hud = tidelink_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " dry {}/53 comps {} spans {} gold {}/2 turn {} tide {} "
                       "united {}">(),
      unsigned(v.dry_count), unsigned(v.comps), unsigned(v.spans),
      unsigned(st.gold), unsigned(st.turn), unsigned(tidelink_tide(st)),
      unsigned(v.united ? 1u : 0u)));
  tidelink_pad(" " + hud, out);
  tidelink_pad(std::string(" >> ") + st.msg, out);
  // the board : every dry isle is a node of the live partition
  for (uintlen_t row = 0; row < tidelink_h; ++row) {
    std::string line = "  ";
    for (uintlen_t col = 0; col < tidelink_w; ++col) {
      const uintlen_t self = tidelink_cell(row, col);
      char cell = st.grid[row][col];
      if (cell != '#') {
        if (!v.dry[self]) {
          cell = '~';
        } else {
          if (cell == 'H' || cell == 'V' || cell == 'g') {
            // the specials keep their glyphs , the letters still order them
          } else if (st.overlay) {
            cell = char('0' + tidelink_elev(row, col));
          } else {
            cell = v.letter[self];
          }
          if (int(row) == st.cur_r && int(col) == st.cur_c) {
            if (st.overlay)
              cell = '*';
            else if (cell >= 'A' && cell <= 'Z')
              cell = char(cell + 32);
          }
        }
      }
      line += cell;
      if (col + 1 < tidelink_w)
        line += (st.east[self] && v.dry[self] && v.dry[self + 1]) ? '=' : ' ';
    }
    tidelink_pad(line, out);
    if (row + 1 < tidelink_h) {
      std::string slab = "  ";
      for (uintlen_t col = 0; col < tidelink_w; ++col) {
        const uintlen_t self = tidelink_cell(row, col);
        slab += (st.south[self] && v.dry[self] && v.dry[self + tidelink_w])
                    ? '|'
                    : ' ';
        if (col + 1 < tidelink_w)
          slab += ' ';
      }
      tidelink_pad(slab, out);
    }
  }
  tidelink_pad(" " + tidelink_digest(st, v), out);
  tidelink_pad(
      " legend: H home  V vault  g gold  ~ drowned  = | spans  A-Z comps", out);
  if (st.outcome == 'W')
    tidelink_pad(" >>> THE SPAN HOLDS -- the home beacon reaches the vault <<<",
                 out);
  else if (st.outcome == 'F')
    tidelink_pad(" >>> THE TIDE TAKES IT -- the last span is under <<<", out);
  else
    tidelink_pad("", out);
  while (out.size() < tidelink_frame_bytes)
    tidelink_pad("", out);
  out.resize(tidelink_frame_bytes);
}

} // namespace tidelink_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_tidelink_app() noexcept {
  tidelink_detail::tidelink_state_t st{};
  tidelink_detail::tidelink_load_arena(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      tidelink_detail::tidelink_apply_key(st, key);
    ++st.tick;
    tidelink_detail::tidelink_render(st, io);
    if (st.quit) {
      // one last disciplined frame : the goodbye face
      const std::string bye_title =
          "TIDELINK closed -- the tide keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace tidelink_detail {

inline bool tidelink_audit_frames(const std::string &frames,
                                  uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % tidelink_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / tidelink_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * tidelink_frame_bytes, tidelink_frame_bytes);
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

inline std::string tidelink_last_digest(const std::string &frames) {
  if (frames.size() < tidelink_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - tidelink_frame_bytes, tidelink_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back(); // the 80-column pad is not part of the digest
  return out;
}

inline uint64_t tidelink_next(uint64_t &state) noexcept {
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
// shared code with the app 's transition path , same rules -- a plain
// stack flood fill stands in for the lib DSU
struct tidelink_model_t {
  std::array<std::string, tidelink_h> grid{};
  std::array<unsigned char, tidelink_n> east{};
  std::array<unsigned char, tidelink_n> south{};
  int cur_r{1}, cur_c{1};
  char facing{'-'};
  uintlen_t turn{}, surges{}, gold{};
  bool overlay{};
  char outcome{'p'};

  void load() {
    for (uintlen_t row = 0; row < tidelink_h; ++row)
      grid[row] = tidelink_arena[row];
    east.fill(0);
    south.fill(0);
    for (uintlen_t idx = 0; idx < 3; ++idx) {
      const uintlen_t r = tidelink_prebuilt_at[idx][0];
      const uintlen_t c = tidelink_prebuilt_at[idx][1];
      if (tidelink_prebuilt[idx][0] == 'E')
        east[r * tidelink_w + c] = 1;
      else
        south[r * tidelink_w + c] = 1;
    }
    cur_r = 1;
    cur_c = 1;
    facing = '-';
    turn = surges = gold = 0;
    overlay = false;
    outcome = 'p';
  }
  uintlen_t tide() const { return turn / 10 + surges; }
  bool dry(uintlen_t r, uintlen_t c) const {
    return r < tidelink_h && c < tidelink_w && grid[r][c] != '#' &&
           tidelink_elev(r, c) > tide();
  }
  // the plain stack flood fill : label[ i ] = the component id of dry i
  void partition(std::array<uintlen_t, tidelink_n> &label,
                 uintlen_t &comps) const {
    label.fill(uintlen_t(-1));
    comps = 0;
    std::vector<uintlen_t> stack;
    for (uintlen_t seed = 0; seed < tidelink_n; ++seed) {
      const uintlen_t r = seed / tidelink_w;
      const uintlen_t c = seed % tidelink_w;
      if (label[seed] != uintlen_t(-1) || !dry(r, c))
        continue;
      label[seed] = comps;
      stack.push_back(seed);
      while (!stack.empty()) {
        const uintlen_t cur = stack.back();
        stack.pop_back();
        const uintlen_t cr = cur / tidelink_w;
        const uintlen_t cc = cur % tidelink_w;
        const uintlen_t nbr[4] = {cur + tidelink_w, cur - tidelink_w, cur + 1,
                                  cur - 1};
        const bool ok[4] = {cr + 1 < tidelink_h && south[cur] != 0,
                            cr > 0 && south[cur - tidelink_w] != 0,
                            cc + 1 < tidelink_w && east[cur] != 0,
                            cc > 0 && east[cur - 1] != 0};
        for (uintlen_t dir = 0; dir < 4; ++dir) {
          if (!ok[dir])
            continue;
          const uintlen_t nxt = nbr[dir];
          if (label[nxt] != uintlen_t(-1))
            continue;
          if (!dry(nxt / tidelink_w, nxt % tidelink_w))
            continue;
          label[nxt] = comps;
          stack.push_back(nxt);
        }
      }
      ++comps;
    }
  }
  void settle() {
    for (uintlen_t row = 0; row < tidelink_h; ++row)
      for (uintlen_t col = 0; col < tidelink_w; ++col) {
        const uintlen_t self = row * tidelink_w + col;
        if (east[self] && (!dry(row, col) || !dry(row, col + 1)))
          east[self] = 0;
        if (south[self] && (!dry(row, col) || !dry(row + 1, col)))
          south[self] = 0;
      }
    if (outcome != 'p')
      return;
    std::array<uintlen_t, tidelink_n> label;
    uintlen_t comps;
    partition(label, comps);
    if (!dry(uintlen_t(cur_r), uintlen_t(cur_c))) {
      outcome = 'F';
      return;
    }
    if (!dry(1, 1)) { // the home beacon
      outcome = 'F';
      return;
    }
    if (!dry(7, 10)) { // the vault
      outcome = 'F';
      return;
    }
    for (uintlen_t row = 0; row < tidelink_h; ++row)
      for (uintlen_t col = 0; col < tidelink_w; ++col)
        if (grid[row][col] == 'g' && dry(row, col) &&
            label[row * tidelink_w + col] == label[tidelink_home]) {
          grid[row][col] = '.';
          ++gold;
        }
    if (label[tidelink_home] == label[tidelink_vault])
      outcome = 'W';
  }
  void key(char k) {
    if (outcome != 'p' && k != 'o' && k != 'r')
      return;
    int dr = 0;
    int dc = 0;
    if (k == 'w' || k == 'k')
      dr = -1;
    if (k == 'a' || k == 'h')
      dc = -1;
    if (k == 's' || k == 'j')
      dr = 1;
    if (k == 'd' || k == 'l')
      dc = 1;
    if (dr != 0 || dc != 0) {
      if (outcome != 'p')
        return;
      facing = (k == 'w' || k == 'k')   ? 'w'
               : (k == 'a' || k == 'h') ? 'a'
               : (k == 's' || k == 'j') ? 's'
                                        : 'd';
      if (k == 'w' || k == 'a' || k == 's' || k == 'd') {
        const int nr = cur_r + dr;
        const int nc = cur_c + dc;
        if (nr < 0 || nc < 0 || nr >= int(tidelink_h) || nc >= int(tidelink_w))
          return;
        if (grid[uintlen_t(nr)][uintlen_t(nc)] == '#')
          return;
        if (!dry(uintlen_t(nr), uintlen_t(nc)))
          return;
        cur_r = nr;
        cur_c = nc;
      }
      return;
    }
    if (k == 'x') {
      if (outcome != 'p')
        return;
      if (facing == '-')
        return;
      const int dr2 = facing == 'w' ? -1 : facing == 's' ? 1 : 0;
      const int dc2 = facing == 'a' ? -1 : facing == 'd' ? 1 : 0;
      const int nr = cur_r + dr2;
      const int nc = cur_c + dc2;
      if (nr < 0 || nc < 0 || nr >= int(tidelink_h) || nc >= int(tidelink_w))
        return;
      if (grid[uintlen_t(nr)][uintlen_t(nc)] == '#')
        return;
      if (!dry(uintlen_t(nr), uintlen_t(nc)))
        return;
      const uintlen_t slot_row = uintlen_t(dr2 < 0 ? nr : cur_r);
      const uintlen_t slot_col = uintlen_t(dc2 < 0 ? nc : cur_c);
      const uintlen_t slot = slot_row * tidelink_w + slot_col;
      unsigned char &slot_ref = dr2 != 0 ? south[slot] : east[slot];
      slot_ref = static_cast<unsigned char>(slot_ref ? 0 : 1);
      ++turn;
      settle();
      return;
    }
    if (k == 't') {
      if (outcome != 'p')
        return;
      ++surges;
      settle();
      return;
    }
    if (k == 'o') {
      overlay = !overlay;
      return;
    }
    if (k == 'r') {
      load();
      return;
    }
  }
  std::string digest() const {
    std::array<uintlen_t, tidelink_n> label;
    uintlen_t comps;
    partition(label, comps);
    uintlen_t spans = 0;
    for (uintlen_t row = 0; row < tidelink_h; ++row)
      for (uintlen_t col = 0; col < tidelink_w; ++col) {
        const uintlen_t self = row * tidelink_w + col;
        if (east[self] && dry(row, col) && dry(row, col + 1))
          ++spans;
        if (south[self] && dry(row, col) && dry(row + 1, col))
          ++spans;
      }
    const bool united = dry(1, 1) && dry(7, 10) &&
                        label[tidelink_home] == label[tidelink_vault];
    std::string out = "[D] w";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " f";
    out += facing;
    out += " b";
    out += std::to_string(unsigned(spans));
    out += " g";
    out += std::to_string(unsigned(gold));
    out += " n";
    out += std::to_string(unsigned(comps));
    out += " t";
    out += std::to_string(unsigned(turn));
    out += " e";
    out += std::to_string(unsigned(tide()));
    out += " s";
    out += std::to_string(unsigned(surges));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    out += " u";
    out += std::to_string(unsigned(united ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
};

} // namespace tidelink_detail

// >= 1000 deterministic seeded checks : the lib DSU vs a naive parent
// oracle and a flood-fill oracle on random span sets , plus random key
// scripts replayed through the real app and the independent model .
inline int run_tidelink_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace tidelink_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the lib DSU vs the naive parent oracle and the flood-fill
  // oracle on random span sets ( the ranked and the rankless variants )
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t sz = uintlen_t(4 + tidelink_next(state) % 29u);
    const uintlen_t ops = uintlen_t(1 + tidelink_next(state) % (2u * sz));
    std::vector<uintlen_t> naive(sz);
    for (uintlen_t v = 0; v < sz; ++v)
      naive[v] = v;
    auto naive_find = [&](uintlen_t x) {
      while (naive[x] != x)
        x = naive[x];
      return x;
    };
    std::vector<std::vector<uintlen_t>> adj(sz);
    std::vector<std::pair<uintlen_t, uintlen_t>> log;
    {
      std::vector<uintlen_t> store(2 * sz, 0);
      disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      dsu.init(sz);
      for (uintlen_t op = 0; op < ops; ++op) {
        const uintlen_t a = uintlen_t(tidelink_next(state) % sz);
        const uintlen_t b = uintlen_t(tidelink_next(state) % sz);
        if (a == b)
          continue;
        const bool merged_ref = naive_find(a) != naive_find(b);
        ++checks;
        if (dsu.find_and_unite_root(a, b) != merged_ref)
          ++fails;
        if (merged_ref)
          naive[naive_find(b)] = naive_find(a);
        adj[a].push_back(b);
        adj[b].push_back(a);
        log.emplace_back(a, b);
      }
      for (uintlen_t q = 0; q < sz; ++q) {
        const uintlen_t a = uintlen_t(tidelink_next(state) % sz);
        const uintlen_t b = uintlen_t(tidelink_next(state) % sz);
        ++checks;
        if (dsu.is_united(a, b) != (naive_find(a) == naive_find(b)))
          ++fails;
      }
    }
    // the flood-fill oracle : same span set , partition by stack walk
    {
      std::vector<uintlen_t> label(sz, uintlen_t(-1));
      uintlen_t comps = 0;
      std::vector<uintlen_t> stack;
      for (uintlen_t seed_cell = 0; seed_cell < sz; ++seed_cell) {
        if (label[seed_cell] != uintlen_t(-1))
          continue;
        label[seed_cell] = comps;
        stack.push_back(seed_cell);
        while (!stack.empty()) {
          const uintlen_t cur = stack.back();
          stack.pop_back();
          for (uintlen_t toe : adj[cur])
            if (label[toe] == uintlen_t(-1)) {
              label[toe] = comps;
              stack.push_back(toe);
            }
        }
        ++comps;
      }
      std::vector<uintlen_t> store(2 * sz, 0);
      disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      dsu.init(sz);
      for (const auto &edge : log)
        dsu.find_and_unite_root(edge.first, edge.second);
      for (uintlen_t q = 0; q < sz; ++q) {
        const uintlen_t a = uintlen_t(tidelink_next(state) % sz);
        const uintlen_t b = uintlen_t(tidelink_next(state) % sz);
        ++checks;
        if ((label[a] == label[b]) != dsu.is_united(a, b))
          ++fails;
      }
    }
    // the rankless twin : same log on an n-sized store
    {
      for (uintlen_t v = 0; v < sz; ++v)
        naive[v] = v;
      std::vector<uintlen_t> store(sz, 0);
      disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      dsu.init(sz);
      ++checks;
      if (dsu.has_ranks())
        ++fails;
      for (const auto &edge : log) {
        const bool merged_ref =
            naive_find(edge.first) != naive_find(edge.second);
        ++checks;
        if (dsu.rankless_find_and_unite_root(edge.first, edge.second) !=
            merged_ref)
          ++fails;
        if (merged_ref)
          naive[naive_find(edge.second)] = naive_find(edge.first);
      }
      for (uintlen_t q = 0; q < sz; ++q) {
        const uintlen_t a = uintlen_t(tidelink_next(state) % sz);
        const uintlen_t b = uintlen_t(tidelink_next(state) % sz);
        ++checks;
        if (dsu.is_united(a, b) != (naive_find(a) == naive_find(b)))
          ++fails;
      }
    }
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "wasdhjklxxxtorz";
  for (uintlen_t round = 0; round < rounds; ++round) {
    tidelink_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + tidelink_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(tidelink_next(state) % key_bag.size())];
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (tidelink_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!tidelink_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("tidelink self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the DSU fields , the partition ,
// and the input-driven transitions ( scripts drive frames ) .
inline bool run_tidelink_facts() noexcept {
  using namespace tidelink_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("tidelink: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  // the arena shape
  bool shape = true;
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    shape = shape && std::string(tidelink_arena[row]).size() == tidelink_w &&
            std::string(tidelink_elevs[row]).size() == tidelink_w;
  fact(shape, "the arena and elevation maps are 9 rows x 12 columns");
  uintlen_t isles = 0;
  for (uintlen_t row = 0; row < tidelink_h; ++row)
    for (uintlen_t col = 0; col < tidelink_w; ++col)
      isles += tidelink_is_isle(tidelink_arena[row][col]) ? 1u : 0u;
  fact(isles == tidelink_isles, "the archipelago counts 53 isles");
  fact(tidelink_elev(7, 2) == 1 && tidelink_elev(1, 10) == 2,
       "the south gold sits at elevation 1 , the north gold at 2");
  // the lib DSU contracts on a scratch arena
  {
    std::vector<uintlen_t> store(2 * 40, 0);
    disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
        std::span<uintlen_t>(store)};
    dsu.init(40);
    bool roots = true;
    for (uintlen_t i = 0; i < 40; ++i)
      roots = roots && dsu.find_no_cache_root(i) == i;
    fact(dsu.has_ranks() && dsu.get_range_size() == 40 && roots,
         "init 40 on an 80-slot store : ranked , every isle its own root");
    fact(dsu.find_and_unite_root(0, 1) && !dsu.find_and_unite_root(0, 1) &&
             dsu.is_united(0, 1),
         "unite (0,1) answers true then false , is_united holds");
    dsu.find_and_unite_root(1, 2);
    dsu.find_and_unite_root(2, 3);
    const uintlen_t root = dsu.find_and_cache_root(3);
    fact(dsu.is_cache_root_of_found_valid(root, 3) &&
             dsu.is_cache_root_of_found_valid(root, 1),
         "path compression : the chain members point straight at the root");
    std::vector<uintlen_t> half(40, 0);
    disjoint_set_union_t<version_t{}, std::span<uintlen_t>> flat{
        std::span<uintlen_t>(half)};
    flat.init(40);
    fact(!flat.has_ranks() && flat.get_range_size() == 40 &&
             flat.rankless_find_and_unite_root(0, 1) &&
             !flat.rankless_find_and_unite_root(1, 0),
         "the rankless variant on a 40-slot store unites and dedups too");
  }
  // the opening board
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,1 f- b3 g0 n50 t0 e0 s0 o0 u0 cp",
         "the opening board : 3 prebuilt spans , 50 components , tide out");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,2 fd b3 g0 n50 t0 e0 s0 o0 u0 cp",
         "a single 'd' : the spanwright steps east onto the home knuckle");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dx", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,2 fd b4 g0 n49 t1 e0 s0 o0 u0 cp",
         "'dx' : a fresh span knits (1,2)-(1,3) , one component merges");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dxx", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,2 fd b3 g0 n50 t2 e0 s0 o0 u0 cp",
         "'dxx' : the built span falls back , but the removal still cost a"
         " turn");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dhx", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,2 fa b2 g0 n51 t1 e0 s0 o0 u0 cp",
         "'dhx' : facing west in place , 'x' lifts the prebuilt home span");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,1 fa b3 g0 n50 t0 e0 s0 o0 u0 cp",
         "a blocked 'a' : position held , the facing still turns");
  }
  {
    tidelink_state_t st;
    tidelink_load_arena(st);
    tidelink_apply_key(st, 'x');
    fact(st.msg == "face a gap first ( hjkl or wasd )",
         "'x' with no facing flashes 'face a gap first'");
    tidelink_state_t st2;
    tidelink_load_arena(st2);
    tidelink_apply_key(st2, 'a');
    fact(st2.msg == "solid sea-stack blocks the way",
         "a step into a sea-stack flashes 'solid sea-stack blocks the way'");
    tidelink_state_t st3;
    tidelink_load_arena(st3);
    tidelink_apply_key(st3, 'd');
    tidelink_apply_key(st3, 't');
    tidelink_apply_key(st3, 'd');
    tidelink_apply_key(st3, 's');
    fact(st3.msg == "that isle lies under the tide",
         "a step onto a drowned isle flashes 'that isle lies under the"
         " tide'");
  }
  {
    // the live partition : build a span square ( a cycle ) , watch the
    // redundant arc answer false , then tear two arcs and watch the SPLIT
    tidelink_state_t st;
    tidelink_load_arena(st);
    const uintlen_t a = tidelink_cell(5, 9);
    const uintlen_t b = tidelink_cell(5, 10);
    const uintlen_t c = tidelink_cell(6, 9);
    const uintlen_t d = tidelink_cell(6, 10);
    st.east[a] = 1;  // (5,9)-(5,10)
    st.south[a] = 1; // (5,9)-(6,9)
    st.south[b] = 1; // (5,10)-(6,10)
    st.east[c] = 1;  // (6,9)-(6,10)
    tidelink_view_t v;
    tidelink_recompute(st, v);
    fact(v.root[a] == v.root[b] && v.root[a] == v.root[c] &&
             v.root[a] == v.root[d] && v.comps == 47 && v.spans == 7,
         "a span square : four isles one component ( the cycle ' s fourth"
         " arc merges nothing )");
    std::vector<uintlen_t> store(2 * tidelink_n, 0);
    disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
        std::span<uintlen_t>(store)};
    dsu.init(tidelink_n);
    dsu.find_and_unite_root(a, b);
    dsu.find_and_unite_root(a, c);
    dsu.find_and_unite_root(b, d);
    dsu.find_and_unite_root(c, d);
    fact(!dsu.find_and_unite_root(a, b),
         "the redundant arc of the cycle answers false (already united)");
    st.south[a] = 0;
    st.south[b] = 0;
    tidelink_view_t v2;
    tidelink_recompute(st, v2);
    fact(v2.root[a] != v2.root[d] && v2.comps == 48 && v2.spans == 5,
         "tearing both vertical arcs splits the square live ( 48 comps ,"
         " two pairs )");
  }
  {
    // the gold lock : the south chain , built span by span
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "sxsxsxsxsxslx", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w7,1 fd b9 g1 n44 t6 e0 s0 o0 u0 cp",
         "the south chain : the gold isle locks onto the home span ( g1 )");
  }
  {
    // the surge : the tide drowns the low pocket without touching a span
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "t", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,1 f- b3 g0 n34 t0 e1 s1 o0 u0 cp",
         "one surge : 16 low isles drown , 34 components over 37 dry");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tt", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,1 f- b3 g0 n24 t0 e2 s2 o0 u0 cp",
         "two surges : 26 isles drown , the three home spans still stand");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ttt", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,1 f- b0 g0 n5 t0 e3 s3 o0 u0 cF",
         "three surges : the home beacon drowns , every span falls ,"
         " FLOOD");
  }
  {
    // the channel win : 13 fresh spans , the prebuilt vault approach
    // completes the chain at turn 13 ( tide 1 -- the channel still dry )
    const char *script = "dxdxdjxsxslxdxdxdjxsxslxdxdxdjx";
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    const std::string got = tidelink_last_digest(frames);
    fact(got == "[D] w5,10 fs b16 g0 n21 t13 e1 s0 o0 u1 cW",
         "the 31-key channel script : 16 spans , home united with the"
         " vault ( 21 comps over the 37 dry )");
    bool banner = false;
    for (uintlen_t frame = 0; frame + tidelink_frame_bytes <= frames.size();
         frame += tidelink_frame_bytes)
      banner = banner || frames.find("THE SPAN HOLDS", frame + 7) <
                             frame + tidelink_frame_bytes;
    fact(banner, "the win frames carry the THE SPAN HOLDS banner");
    tidelink_model_t model;
    model.load();
    for (const char *p = script; *p; ++p)
      model.key(*p);
    fact(model.digest() == got,
         "the independent flood-fill model reproduces the win digest");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 0, frames);
    fact(tidelink_last_digest(frames) ==
             "[D] w1,1 f- b3 g0 n50 t0 e0 s0 o1 u0 cp",
         "a single 'o' lights the elevation overlay ( digest o1 )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_tidelink_app();
    tui_app_t app_b = make_tidelink_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "dxdxtos", 4, frames_a);
    tui_host_t::run_scripted(app_b, "dxdxtos", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(tidelink_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_tidelink_app();
    tui_app_t app_b = make_tidelink_app();
    tui_app_t app_c = make_tidelink_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "w", 2, fa);
    tui_host_t::run_scripted(app_b, "s", 2, fb);
    tui_host_t::run_scripted(app_c, "d", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts w / s / d render three different frame streams");
    tui_app_t app_d = make_tidelink_app();
    tui_app_t app_e = make_tidelink_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "h", 2, fd);
    tui_host_t::run_scripted(app_e, "l", 2, fe);
    fact(fd != fe, "script h vs script l differ (the facing diverges)");
    tui_app_t app_f = make_tidelink_app();
    tui_app_t app_g = make_tidelink_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "o", 2, ff);
    tui_host_t::run_scripted(app_g, "t", 2, fg);
    fact(ff != fg, "script o vs script t differ (overlay vs surge)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_tidelink_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * tidelink_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, tidelink_frame_bytes);
    fact(first != frames.substr(3 * tidelink_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(tidelink_last_digest(frames) ==
             "[D] w1,1 f- b3 g0 n50 t0 e0 s0 o0 u0 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_tidelink_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dxtt", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(tidelink_last_digest(frames2) ==
             "[D] w1,1 f- b3 g0 n50 t0 e0 s0 o0 u0 cp",
         "'r' after four actions restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    // ( a fresh host per ride : one host , one piped drive )
    tui_host_t host_a;
    tui_app_t app = make_tidelink_app();
    std::string capture;
    host_a.run_piped(app, "dxq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_tidelink_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 2, capture2);
    const bool whole_frames = capture.size() >= tidelink_frame_bytes &&
                              capture2.size() >= tidelink_frame_bytes;
    fact(whole_frames,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole_frames ? capture.substr(capture.size() - tidelink_frame_bytes)
                     : std::string();
    const std::string tail2 =
        whole_frames ? capture2.substr(capture2.size() - tidelink_frame_bytes)
                     : std::string();
    fact(whole_frames && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("TIDELINK closed") != std::string::npos,
         "the piped capture ends in the whole TIDELINK goodbye frame");
    fact(whole_frames && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_tidelink_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "dq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step (the goodbye frame is the last)");
  }
  std::printf("tidelink: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_a_usage_tidelink(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_tidelink_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_a_tidelink_FILE_
