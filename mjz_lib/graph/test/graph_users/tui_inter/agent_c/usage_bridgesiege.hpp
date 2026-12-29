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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_bridgesiege_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_bridgesiege_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/biconnect.hpp"
#include "../../../tui_host.hpp"

// TURN-BASED project 2 -- BRIDGESIEGE ( agent_c , the biconnect face ) :
// the hold is a 6x8 moor and the board IS the undirected graph . every
// player turn raises ( or saps ) ONE bridge and the whole board
// re-runs the lib low-link biconnectivity from scratch
// ( calculate_biconnectivity over the symmetric rows ) -- the bridges ,
// the articulation points and the bcc count on the HUD are the fresh
// recomputation , the overlay stars ARE the fresh articulation set .
// every third round the rams burn the first standing bridge in
// row-major order , so the hold only survives inside cycles ( a closed
// ring owns no bridge and the rams find no timber ) . win : all three
// villages sit 2-edge-connected to the keep ( no lib bridge is
// critical ) . lose : round forty falls first . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace bridgesiege_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t bs_w = 8;
inline constexpr uintlen_t bs_h = 6;
inline constexpr uintlen_t bs_n = bs_w * bs_h;
inline constexpr uintlen_t bs_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t bs_keep = bs_w + 1; // (1,1)
inline constexpr uintlen_t bs_round_cap = 40;
inline constexpr uintlen_t bs_villages = 3;
inline constexpr uintlen_t bs_village[bs_villages] = {
    bs_w + 2, 2 * bs_w + 1, 2 * bs_w + 2}; // (1,2) (2,1) (2,2)

struct bs_state_t {
  std::array<unsigned char, bs_n> he{}; // undirected edge (r,c)-(r,c+1)
  std::array<unsigned char, bs_n> vs{}; // undirected edge (r,c)-(r+1,c)
  int cur_r{1}, cur_c{1};
  char facing{'-'};
  uintlen_t turn{};
  bool overlay{};
  char outcome{'p'}; // p playing , W hold stands , F rams take it
  std::string msg{"raise the ring around the keep -- rams burn bridges"};
  bool quit{};
  uintlen_t tick{};
};

inline uintlen_t bs_cell(uintlen_t r, uintlen_t c) noexcept {
  return r * bs_w + c;
}

inline void bs_load(bs_state_t &st) noexcept {
  st.he.fill(0);
  st.vs.fill(0);
  st.cur_r = 1;
  st.cur_c = 1;
  st.facing = '-';
  st.turn = 0;
  st.overlay = false;
  st.outcome = 'p';
  st.msg = "raise the ring around the keep -- rams burn bridges";
  st.quit = false;
}

inline void bs_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string bs_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline bool bs_village_at(uintlen_t cell) noexcept {
  for (uintlen_t i = 0; i < bs_villages; ++i)
    if (bs_village[i] == cell)
      return true;
  return false;
}

// the symmetric rows : every edge rides as BOTH arcs ( the undirected
// contract ) , forward pushes in row-major slot order then the mirrors
inline void bs_build_rows(const bs_state_t &st,
                          std::vector<std::vector<uintlen_t>> &rows) noexcept {
  rows.assign(bs_n, {});
  for (uintlen_t r = 0; r < bs_h; ++r)
    for (uintlen_t c = 0; c + 1 < bs_w; ++c)
      if (st.he[bs_cell(r, c)]) {
        rows[bs_cell(r, c)].push_back(bs_cell(r, c) + 1);
        rows[bs_cell(r, c) + 1].push_back(bs_cell(r, c));
      }
  for (uintlen_t r = 0; r + 1 < bs_h; ++r)
    for (uintlen_t c = 0; c < bs_w; ++c)
      if (st.vs[bs_cell(r, c)]) {
        rows[bs_cell(r, c)].push_back(bs_cell(r, c) + bs_w);
        rows[bs_cell(r, c) + bs_w].push_back(bs_cell(r, c));
      }
}

// walk the flattened rows ; each arc 's slot rides its ( tail , head )
// -- no parallel edges exist on this board so the pair IS the slot .
// the encoding : slot * 2 + ( 1 when the south slot )
inline void bs_map_slots(const std::vector<std::vector<uintlen_t>> &rows,
                         std::vector<uintlen_t> &slot_of_arc) noexcept {
  slot_of_arc.clear();
  for (uintlen_t u = 0; u < bs_n; ++u)
    for (uintlen_t t : rows[u]) {
      const bool east = (t + 1 == u) || (t == u + 1);
      const uintlen_t slot =
          east ? (t == u + 1 ? u : t) : (t == u + bs_w ? u : t);
      slot_of_arc.push_back(slot * 2u + (east ? 0u : 1u));
    }
}

// the live recompute : a FRESH lib biconnectivity over the whole board .
struct bs_view_t {
  std::array<unsigned char, bs_n> bridge_e{}; // bridge edge slots
  std::array<unsigned char, bs_n> bridge_s{};
  std::array<unsigned char, bs_n> artic{};
  uintlen_t bridges{};
  uintlen_t artic_count{};
  uintlen_t bcc{};
  uintlen_t comps{};
  uintlen_t safe{};
};

inline uintlen_t bs_count_comps(const std::vector<std::vector<uintlen_t>> &rows,
                                std::array<uintlen_t, bs_n> &comp) noexcept {
  comp.fill(uintlen_t(-1));
  uintlen_t comps = 0;
  std::vector<uintlen_t> stack;
  for (uintlen_t seed = 0; seed < bs_n; ++seed) {
    if (comp[seed] != uintlen_t(-1))
      continue;
    comp[seed] = comps;
    stack.push_back(seed);
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      for (uintlen_t to : rows[cur])
        if (comp[to] == uintlen_t(-1)) {
          comp[to] = comps;
          stack.push_back(to);
        }
    }
    ++comps;
  }
  return comps;
}

inline void bs_recompute(const bs_state_t &st, bs_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows;
  bs_build_rows(st, rows);
  std::vector<uintlen_t> slot_of_arc;
  bs_map_slots(rows, slot_of_arc);
  const auto net = make_basic_forest(rows);
  const auto bc = calculate_biconnectivity(net);
  v.bridge_e.fill(0);
  v.bridge_s.fill(0);
  v.artic.fill(0);
  v.bridges = 0;
  for (uintlen_t a = 0; a < bc.is_bridge_edge.size() && a < slot_of_arc.size();
       ++a)
    if (bc.is_bridge_edge[a]) {
      const uintlen_t enc = slot_of_arc[a];
      const uintlen_t slot = enc / 2u;
      if (enc % 2u) {
        if (!v.bridge_s[slot]) {
          v.bridge_s[slot] = 1;
          ++v.bridges;
        }
      } else {
        if (!v.bridge_e[slot]) {
          v.bridge_e[slot] = 1;
          ++v.bridges;
        }
      }
    }
  v.artic_count = 0;
  for (uintlen_t i = 0; i < bs_n; ++i) {
    v.artic[i] = static_cast<unsigned char>(bc.is_articulation[i] ? 1 : 0);
    v.artic_count += v.artic[i] ? 1u : 0u;
  }
  v.bcc = bc.bcc_count;
  std::array<uintlen_t, bs_n> comp{};
  v.comps = bs_count_comps(rows, comp);
  v.safe = 0;
  for (uintlen_t i = 0; i < bs_villages; ++i)
    v.safe += comp[bs_village[i]] == comp[bs_keep] ? 1u : 0u;
}

inline std::string bs_digest(const bs_state_t &st,
                             const bs_view_t &v) noexcept {
  std::string out = "[D] round ";
  out += std::to_string(unsigned(st.turn));
  out += " curs ";
  out += std::to_string(unsigned(st.cur_r));
  out += ',';
  out += std::to_string(unsigned(st.cur_c));
  out += " f";
  out += st.facing;
  out += " b";
  out += std::to_string(unsigned(v.bridges));
  out += " a";
  out += std::to_string(unsigned(v.artic_count));
  out += " k";
  out += std::to_string(unsigned(v.bcc));
  out += " c";
  out += std::to_string(unsigned(v.comps));
  out += " s";
  out += std::to_string(unsigned(v.safe));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  out += " c";
  out += st.outcome;
  return out;
}

// is every village 2-edge-connected to the keep ? ( no lib bridge is
// critical : removing any bridge keeps every village on the keep side )
inline bool bs_hold_stands(bs_state_t &st, const bs_view_t &v) noexcept {
  if (v.safe != bs_villages)
    return false;
  for (uintlen_t r = 0; r < bs_h; ++r)
    for (uintlen_t c = 0; c + 1 < bs_w; ++c) {
      const uintlen_t slot = bs_cell(r, c);
      if (!v.bridge_e[slot])
        continue;
      st.he[slot] = 0;
      bs_view_t probe;
      bs_recompute(st, probe);
      const bool cut = probe.safe != bs_villages;
      st.he[slot] = 1;
      if (cut)
        return false;
    }
  for (uintlen_t r = 0; r + 1 < bs_h; ++r)
    for (uintlen_t c = 0; c < bs_w; ++c) {
      const uintlen_t slot = bs_cell(r, c);
      if (!v.bridge_s[slot])
        continue;
      st.vs[slot] = 0;
      bs_view_t probe;
      bs_recompute(st, probe);
      const bool cut = probe.safe != bs_villages;
      st.vs[slot] = 1;
      if (cut)
        return false;
    }
  return true;
}

// the rams : burn the first standing bridge in row-major slot order
inline bool bs_rams_burn(bs_state_t &st) noexcept {
  bs_view_t v;
  bs_recompute(st, v);
  for (uintlen_t r = 0; r < bs_h; ++r)
    for (uintlen_t c = 0; c < bs_w; ++c) {
      const uintlen_t slot = bs_cell(r, c);
      if (c + 1 < bs_w && v.bridge_e[slot]) {
        st.he[slot] = 0;
        st.msg = "the rams break a bridge at (" + std::to_string(unsigned(r)) +
                 "," + std::to_string(unsigned(c)) + ")-east";
        return true;
      }
      if (r + 1 < bs_h && v.bridge_s[slot]) {
        st.vs[slot] = 0;
        st.msg = "the rams break a bridge at (" + std::to_string(unsigned(r)) +
                 "," + std::to_string(unsigned(c)) + ")-south";
        return true;
      }
    }
  st.msg = "the rams find no timber";
  return false;
}

inline void bs_settle(bs_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  if (st.turn > 0 && st.turn % 3 == 0)
    bs_rams_burn(st);
  bs_view_t v;
  bs_recompute(st, v);
  if (bs_hold_stands(st, v)) {
    st.outcome = 'W';
    st.msg = "THE HOLD STANDS -- every village rides two roads";
    return;
  }
  if (st.turn >= bs_round_cap) {
    st.outcome = 'F';
    st.msg = "round forty -- the rams take the field";
  }
}

inline bool bs_slot_of(bs_state_t &st, int r, int c, char dir,
                       unsigned char *&slot) noexcept {
  if (dir == 'd' && c + 1 < int(bs_w)) {
    slot = &st.he[bs_cell(uintlen_t(r), uintlen_t(c))];
    return true;
  }
  if (dir == 'a' && c > 0) {
    slot = &st.he[bs_cell(uintlen_t(r), uintlen_t(c - 1))];
    return true;
  }
  if (dir == 's' && r + 1 < int(bs_h)) {
    slot = &st.vs[bs_cell(uintlen_t(r), uintlen_t(c))];
    return true;
  }
  if (dir == 'w' && r > 0) {
    slot = &st.vs[bs_cell(uintlen_t(r - 1), uintlen_t(c))];
    return true;
  }
  return false;
}

inline void bs_apply_key(bs_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'o' && key != 'r')
    return; // the field is called : only the overlays answer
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
    if (nr < 0 || nc < 0 || nr >= int(bs_h) || nc >= int(bs_w)) {
      st.msg = "the world has edges -- blocked";
      return;
    }
    st.cur_r = nr;
    st.cur_c = nc;
    st.msg = "the surveyor walks to (" + std::to_string(unsigned(nr)) + "," +
             std::to_string(unsigned(nc)) + ")";
    return;
  }
  if (key == 'w' || key == 'a' || key == 's' || key == 'd') {
    st.facing = key;
    unsigned char *slot = nullptr;
    if (!bs_slot_of(st, st.cur_r, st.cur_c, key, slot)) {
      st.msg = "the world has edges -- nothing to span";
      return;
    }
    if (*slot) {
      st.msg = "a bridge already spans there";
      return;
    }
    *slot = 1;
    ++st.turn;
    st.msg = key == 'w'   ? "a northward bridge rises"
             : key == 'a' ? "a westward bridge rises"
             : key == 's' ? "a southward bridge rises"
                          : "an eastward bridge rises";
    bs_settle(st);
    return;
  }
  switch (key) {
  case 'x': {
    if (st.facing == '-') {
      st.msg = "face a way first ( wasd )";
      break;
    }
    unsigned char *slot = nullptr;
    if (!bs_slot_of(st, st.cur_r, st.cur_c, st.facing, slot)) {
      st.msg = "the world has edges -- nothing to sap";
      break;
    }
    if (!*slot) {
      st.msg = "no bridge there to sap";
      break;
    }
    *slot = 0;
    ++st.turn;
    st.msg = "your own sappers cut the bridge";
    bs_settle(st);
    break;
  }
  case 'o':
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "articulation overlay on -- the stars"
                        : "articulation overlay off";
    break;
  case 'r':
    bs_load(st);
    st.msg = "the moor resets -- the rams fall silent";
    break;
  default:
    break; // unknown keys are ignored
  }
}

inline void bs_render(const bs_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "BRIDGESIEGE -- the hold of two roads ";
  title += pulse[st.tick % 4];
  bs_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  bs_pad(" keys: hjkl=walk  wasd=raise bridge  x=sap  o=artic overlay  "
         " r=reset  q=quit",
         out);
  bs_view_t v;
  bs_recompute(st, v);
  std::string hud = bs_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " bridges {}  articulation {}  bcc {}  comps {}  safe "
                       "{}/3  round {}/40">(),
      unsigned(v.bridges), unsigned(v.artic_count), unsigned(v.bcc),
      unsigned(v.comps), unsigned(v.safe), unsigned(st.turn)));
  bs_pad(" " + hud, out);
  bs_pad(std::string(" >> ") + st.msg, out);
  // the board : every cell is a node of the live undirected graph
  for (uintlen_t r = 0; r < bs_h; ++r) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < bs_w; ++c) {
      const uintlen_t self = bs_cell(r, c);
      char cell;
      if (self == bs_keep) {
        cell = 'K';
      } else if (bs_village_at(self)) {
        cell = 'v'; // the settle refreshes the safe bit below
      } else {
        cell = '.';
      }
      bs_view_t probe;
      (void)probe; // ( the safe villages carry the v glyph verbatim )
      if (st.overlay && v.artic[self] && self != bs_keep &&
          !bs_village_at(self))
        cell = '*';
      if (int(r) == st.cur_r && int(c) == st.cur_c) {
        if (cell >= 'A' && cell <= 'Z')
          cell = char(cell + 32);
        else if (cell == '.' || cell == '*')
          cell = '@';
      }
      line += cell;
      if (c + 1 < bs_w)
        line += st.he[self] ? '=' : ' ';
    }
    bs_pad(line, out);
    if (r + 1 < bs_h) {
      std::string slab = "  ";
      for (uintlen_t c = 0; c < bs_w; ++c) {
        slab += st.vs[bs_cell(r, c)] ? '|' : ' ';
        if (c + 1 < bs_w)
          slab += ' ';
      }
      bs_pad(slab, out);
    }
  }
  bs_pad(" " + bs_digest(st, v), out);
  bs_pad(" legend: K keep  v villages  = | bridges  * artic  . moor  "
         "rams burn every 3rd round",
         out);
  if (st.outcome == 'W')
    bs_pad(" >>> THE HOLD STANDS -- three villages ride two roads <<<", out);
  else if (st.outcome == 'F')
    bs_pad(" >>> THE RAMS TAKE THE FIELD <<<", out);
  else
    bs_pad("", out);
  while (out.size() < bs_frame_bytes)
    bs_pad("", out);
  out.resize(bs_frame_bytes);
}

} // namespace bridgesiege_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_bridgesiege_app() noexcept {
  bridgesiege_detail::bs_state_t st{};
  bridgesiege_detail::bs_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      bridgesiege_detail::bs_apply_key(st, key);
    ++st.tick;
    bridgesiege_detail::bs_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "BRIDGESIEGE closed -- the rams keep their own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace bridgesiege_detail {

inline bool bs_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % bs_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / bs_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * bs_frame_bytes, bs_frame_bytes);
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

inline std::string bs_last_digest(const std::string &frames) {
  if (frames.size() < bs_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - bs_frame_bytes, bs_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t bs_next(uint64_t &state) noexcept {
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
// shared code with the app 's transition path -- edge-removal
// connectivity probes stand in for the lib low-link DFS
struct bs_model_t {
  std::array<unsigned char, bs_n> he{};
  std::array<unsigned char, bs_n> vs{};
  int cur_r{1}, cur_c{1};
  char facing{'-'};
  uintlen_t turn{};
  bool overlay{};
  char outcome{'p'};

  void load() {
    he.fill(0);
    vs.fill(0);
    cur_r = 1;
    cur_c = 1;
    facing = '-';
    turn = 0;
    overlay = false;
    outcome = 'p';
  }
  std::vector<std::vector<uintlen_t>> rows_without(uintlen_t skip_slot,
                                                   char kind) const {
    std::vector<std::vector<uintlen_t>> out(bs_n);
    for (uintlen_t r = 0; r < bs_h; ++r)
      for (uintlen_t c = 0; c + 1 < bs_w; ++c) {
        const uintlen_t slot = bs_cell(r, c);
        if (!he[slot] || (kind == 'e' && slot == skip_slot))
          continue;
        out[slot].push_back(slot + 1);
        out[slot + 1].push_back(slot);
      }
    for (uintlen_t r = 0; r + 1 < bs_h; ++r)
      for (uintlen_t c = 0; c < bs_w; ++c) {
        const uintlen_t slot = bs_cell(r, c);
        if (!vs[slot] || (kind == 's' && slot == skip_slot))
          continue;
        out[slot].push_back(slot + bs_w);
        out[slot + bs_w].push_back(slot);
      }
    return out;
  }
  void comps_of(const std::vector<std::vector<uintlen_t>> &adj,
                std::array<uintlen_t, bs_n> &comp, uintlen_t &comps,
                uintlen_t exclude = bs_n) const {
    comp.fill(uintlen_t(-1));
    comps = 0;
    std::vector<uintlen_t> stack;
    for (uintlen_t seed = 0; seed < bs_n; ++seed) {
      if (comp[seed] != uintlen_t(-1) || seed == exclude)
        continue;
      comp[seed] = comps;
      stack.push_back(seed);
      while (!stack.empty()) {
        const uintlen_t cur = stack.back();
        stack.pop_back();
        for (uintlen_t to : adj[cur])
          if (comp[to] == uintlen_t(-1)) {
            comp[to] = comps;
            stack.push_back(to);
          }
      }
      ++comps;
    }
  }
  bool bridge_slot(uintlen_t slot, char kind) const {
    const auto adj = rows_without(slot, kind);
    std::array<uintlen_t, bs_n> comp{};
    uintlen_t comps = 0;
    comps_of(adj, comp, comps);
    return kind == 'e' ? comp[slot] != comp[slot + 1]
                       : comp[slot] != comp[slot + bs_w];
  }
  bool artic_node(uintlen_t v) const {
    // brute : remove v ( and its edges ) , compare component counts
    std::vector<std::vector<uintlen_t>> adj(bs_n);
    for (uintlen_t r = 0; r < bs_h; ++r)
      for (uintlen_t c = 0; c + 1 < bs_w; ++c) {
        const uintlen_t slot = bs_cell(r, c);
        if (!he[slot])
          continue;
        if (slot == v || slot + 1 == v)
          continue;
        adj[slot].push_back(slot + 1);
        adj[slot + 1].push_back(slot);
      }
    for (uintlen_t r = 0; r + 1 < bs_h; ++r)
      for (uintlen_t c = 0; c < bs_w; ++c) {
        const uintlen_t slot = bs_cell(r, c);
        if (!vs[slot])
          continue;
        if (slot == v || slot + bs_w == v)
          continue;
        adj[slot].push_back(slot + bs_w);
        adj[slot + bs_w].push_back(slot);
      }
    std::array<uintlen_t, bs_n> comp{};
    uintlen_t without = 0;
    comps_of(adj, comp, without, v);
    const auto full = rows_without(bs_n, 'z');
    uintlen_t with_v = 0;
    comps_of(full, comp, with_v);
    return without > with_v;
  }
  std::string digest() const {
    uintlen_t bridges = 0;
    for (uintlen_t r = 0; r < bs_h; ++r)
      for (uintlen_t c = 0; c + 1 < bs_w; ++c)
        if (he[bs_cell(r, c)] && bridge_slot(bs_cell(r, c), 'e'))
          ++bridges;
    for (uintlen_t r = 0; r + 1 < bs_h; ++r)
      for (uintlen_t c = 0; c < bs_w; ++c)
        if (vs[bs_cell(r, c)] && bridge_slot(bs_cell(r, c), 's'))
          ++bridges;
    uintlen_t artic = 0;
    for (uintlen_t i = 0; i < bs_n; ++i)
      artic += artic_node(i) ? 1u : 0u;
    // bcc : components after burning every bridge , edge-carrying only
    std::array<unsigned char, bs_n> burn_he = he;
    std::array<unsigned char, bs_n> burn_vs = vs;
    for (uintlen_t r = 0; r < bs_h; ++r)
      for (uintlen_t c = 0; c + 1 < bs_w; ++c)
        if (he[bs_cell(r, c)] && bridge_slot(bs_cell(r, c), 'e'))
          burn_he[bs_cell(r, c)] = 0;
    for (uintlen_t r = 0; r + 1 < bs_h; ++r)
      for (uintlen_t c = 0; c < bs_w; ++c)
        if (vs[bs_cell(r, c)] && bridge_slot(bs_cell(r, c), 's'))
          burn_vs[bs_cell(r, c)] = 0;
    std::vector<std::vector<uintlen_t>> adj(bs_n);
    for (uintlen_t r = 0; r < bs_h; ++r)
      for (uintlen_t c = 0; c + 1 < bs_w; ++c)
        if (burn_he[bs_cell(r, c)]) {
          adj[bs_cell(r, c)].push_back(bs_cell(r, c) + 1);
          adj[bs_cell(r, c) + 1].push_back(bs_cell(r, c));
        }
    for (uintlen_t r = 0; r + 1 < bs_h; ++r)
      for (uintlen_t c = 0; c < bs_w; ++c)
        if (burn_vs[bs_cell(r, c)]) {
          adj[bs_cell(r, c)].push_back(bs_cell(r, c) + bs_w);
          adj[bs_cell(r, c) + bs_w].push_back(bs_cell(r, c));
        }
    std::array<uintlen_t, bs_n> comp{};
    uintlen_t blobs = 0;
    comps_of(adj, comp, blobs);
    uintlen_t bcc = bridges;
    for (uintlen_t seed = 0; seed < bs_n; ++seed)
      if (comp[seed] == seed && !adj[seed].empty())
        ++bcc;
    const auto full = rows_without(bs_n, 'z');
    uintlen_t comps = 0;
    comps_of(full, comp, comps);
    uintlen_t safe = 0;
    for (uintlen_t i = 0; i < bs_villages; ++i)
      safe += comp[bs_village[i]] == comp[bs_keep] ? 1u : 0u;
    std::string out = "[D] round ";
    out += std::to_string(unsigned(turn));
    out += " curs ";
    out += std::to_string(unsigned(cur_r));
    out += ',';
    out += std::to_string(unsigned(cur_c));
    out += " f";
    out += facing;
    out += " b";
    out += std::to_string(unsigned(bridges));
    out += " a";
    out += std::to_string(unsigned(artic));
    out += " k";
    out += std::to_string(unsigned(bcc));
    out += " c";
    out += std::to_string(unsigned(comps));
    out += " s";
    out += std::to_string(unsigned(safe));
    out += " o";
    out += std::to_string(unsigned(overlay ? 1u : 0u));
    out += " c";
    out += outcome;
    return out;
  }
  bool rams_burn() {
    for (uintlen_t r = 0; r < bs_h; ++r)
      for (uintlen_t c = 0; c < bs_w; ++c) {
        const uintlen_t slot = bs_cell(r, c);
        if (c + 1 < bs_w && he[slot] && bridge_slot(slot, 'e')) {
          he[slot] = 0;
          return true;
        }
        if (r + 1 < bs_h && vs[slot] && bridge_slot(slot, 's')) {
          vs[slot] = 0;
          return true;
        }
      }
    return false;
  }
  bool hold_stands() const {
    const auto full = rows_without(bs_n, 'z');
    std::array<uintlen_t, bs_n> comp{};
    uintlen_t comps = 0;
    comps_of(full, comp, comps);
    for (uintlen_t i = 0; i < bs_villages; ++i)
      if (comp[bs_village[i]] != comp[bs_keep])
        return false;
    for (uintlen_t r = 0; r < bs_h; ++r)
      for (uintlen_t c = 0; c + 1 < bs_w; ++c)
        if (he[bs_cell(r, c)] && bridge_slot(bs_cell(r, c), 'e'))
          return false;
    for (uintlen_t r = 0; r + 1 < bs_h; ++r)
      for (uintlen_t c = 0; c < bs_w; ++c)
        if (vs[bs_cell(r, c)] && bridge_slot(bs_cell(r, c), 's'))
          return false;
    return true;
  }
  void settle() {
    if (outcome != 'p')
      return;
    if (turn > 0 && turn % 3 == 0)
      rams_burn();
    if (hold_stands()) {
      outcome = 'W';
      return;
    }
    if (turn >= bs_round_cap)
      outcome = 'F';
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
      if (nr < 0 || nc < 0 || nr >= int(bs_h) || nc >= int(bs_w))
        return;
      cur_r = nr;
      cur_c = nc;
      return;
    }
    if (k == 'w' || k == 'a' || k == 's' || k == 'd') {
      facing = k;
      int sr = cur_r, sc = cur_c;
      unsigned char *slot = nullptr;
      if (k == 'd' && cur_c + 1 < int(bs_w)) {
        slot = &he[uintlen_t(sr) * bs_w + uintlen_t(sc)];
      } else if (k == 'a' && cur_c > 0) {
        slot = &he[uintlen_t(sr) * bs_w + uintlen_t(sc - 1)];
      } else if (k == 's' && cur_r + 1 < int(bs_h)) {
        slot = &vs[uintlen_t(sr) * bs_w + uintlen_t(sc)];
      } else if (k == 'w' && cur_r > 0) {
        slot = &vs[uintlen_t(sr - 1) * bs_w + uintlen_t(sc)];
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
      if (facing == 'd' && cur_c + 1 < int(bs_w)) {
        slot = &he[uintlen_t(sr) * bs_w + uintlen_t(sc)];
      } else if (facing == 'a' && cur_c > 0) {
        slot = &he[uintlen_t(sr) * bs_w + uintlen_t(sc - 1)];
      } else if (facing == 's' && cur_r + 1 < int(bs_h)) {
        slot = &vs[uintlen_t(sr) * bs_w + uintlen_t(sc)];
      } else if (facing == 'w' && cur_r > 0) {
        slot = &vs[uintlen_t(sr - 1) * bs_w + uintlen_t(sc)];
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
      overlay = !overlay;
      return;
    }
    if (k == 'r')
      load();
  }
};

} // namespace bridgesiege_detail

// >= 1000 deterministic seeded checks : the lib biconnectivity flags vs
// edge-removal / node-removal oracles on random undirected graphs ,
// plus random key scripts replayed through the real app and the model .
inline int run_bridgesiege_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace bridgesiege_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : the lib bridges / articulation / bcc vs brute oracles
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t sz = uintlen_t(3 + bs_next(state) % 10u);
    const uintlen_t ops = uintlen_t(bs_next(state) % (2u * sz));
    std::vector<std::pair<uintlen_t, uintlen_t>> edges;
    for (uintlen_t op = 0; op < ops; ++op) {
      const uintlen_t a = uintlen_t(bs_next(state) % sz);
      const uintlen_t b = uintlen_t(bs_next(state) % sz);
      if (a != b)
        edges.emplace_back(a, b); // parallel pairs ride verbatim
    }
    std::vector<std::vector<uintlen_t>> rows(sz);
    for (const auto &e : edges) {
      rows[e.first].push_back(e.second);
      rows[e.second].push_back(e.first);
    }
    const auto net = make_basic_forest(rows);
    const auto bc = calculate_biconnectivity(net);
    ++checks;
    if (bc.is_bridge_edge.size() != net.edge_count() ||
        bc.is_articulation.size() != sz)
      ++fails;
    // brute bridges : remove ONE instance , endpoints still tied ?
    for (uintlen_t e = 0; e < edges.size(); ++e) {
      std::vector<std::vector<uintlen_t>> probe(sz);
      for (uintlen_t f = 0; f < edges.size(); ++f)
        if (f != e) {
          probe[edges[f].first].push_back(edges[f].second);
          probe[edges[f].second].push_back(edges[f].first);
        }
      std::vector<char> seen(sz, 0);
      std::vector<uintlen_t> stack;
      seen[edges[e].first] = 1;
      stack.push_back(edges[e].first);
      while (!stack.empty()) {
        const uintlen_t cur = stack.back();
        stack.pop_back();
        for (uintlen_t to : probe[cur])
          if (!seen[to]) {
            seen[to] = 1;
            stack.push_back(to);
          }
      }
      const bool tied = seen[edges[e].second] != 0;
      ++checks;
      // the lib flags ONE arc per bridge edge ; find that edge 's arcs
      uintlen_t arc1 = uintlen_t(-1), arc2 = uintlen_t(-1);
      uintlen_t walk = 0;
      for (uintlen_t u = 0; u < sz; ++u)
        for (uintlen_t local = 0; local < rows[u].size(); ++local) {
          if (u == edges[e].first && rows[u][local] == edges[e].second)
            arc1 = walk;
          if (u == edges[e].second && rows[u][local] == edges[e].first)
            arc2 = walk;
          ++walk;
        }
      const bool lib_bridge =
          (arc1 != uintlen_t(-1) && bc.is_bridge_edge[arc1]) ||
          (arc2 != uintlen_t(-1) && bc.is_bridge_edge[arc2]);
      if (lib_bridge != !tied)
        ++fails;
    }
    // brute articulation : remove the node , components grow ?
    {
      std::vector<char> seen(sz, 0);
      uintlen_t with_v = 0;
      std::vector<uintlen_t> stack;
      for (uintlen_t seed_node = 0; seed_node < sz; ++seed_node) {
        if (seen[seed_node])
          continue;
        ++with_v;
        seen[seed_node] = 1;
        stack.push_back(seed_node);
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
      for (uintlen_t v = 0; v < sz; ++v) {
        std::vector<char> seen2(sz, 0);
        uintlen_t without_v = 0;
        for (uintlen_t seed_node = 0; seed_node < sz; ++seed_node) {
          if (seen2[seed_node] || seed_node == v)
            continue;
          ++without_v;
          seen2[seed_node] = 1;
          stack.push_back(seed_node);
          while (!stack.empty()) {
            const uintlen_t cur = stack.back();
            stack.pop_back();
            for (uintlen_t to : rows[cur])
              if (to != v && !seen2[to]) {
                seen2[to] = 1;
                stack.push_back(to);
              }
          }
        }
        ++checks;
        const bool oracle = without_v > with_v;
        if (bool(bc.is_articulation[v]) != oracle)
          ++fails;
      }
    }
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklwasdxor";
  for (uintlen_t round = 0; round < rounds; ++round) {
    bs_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + bs_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(bs_next(state) % key_bag.size())];
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (bs_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!bs_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("bridgesiege self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib biconnectivity fields ,
// the live bridge hunt , and the input-driven transitions .
inline bool run_bridgesiege_facts() noexcept {
  using namespace bridgesiege_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("bridgesiege: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(bs_w == 8 && bs_h == 6 && bs_n == 48,
       "the moor is 6 rows x 8 columns , 48 nodes");
  fact(bs_keep == bs_cell(1, 1) && bs_village[0] == bs_cell(1, 2) &&
           bs_village[1] == bs_cell(2, 1) && bs_village[2] == bs_cell(2, 2),
       "the keep sits (1,1) , the three villages hug it");
  // the lib low-link on pinned scratch graphs
  {
    const auto net = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1}, {0, 2}, {1}});
    const auto bc = calculate_biconnectivity(net);
    uintlen_t flagged = 0;
    for (char f : bc.is_bridge_edge)
      flagged += f ? 1u : 0u;
    fact(flagged == 4 && bc.bcc_count == 2 && bc.is_articulation.size() == 3 &&
             bc.is_articulation[1] && !bc.is_articulation[0] &&
             !bc.is_articulation[2],
         "the pinned path 0-1-2 : both arcs of each bridge flagged ( 4 ) , "
         "node 1 the only articulation");
    const auto arts = calculate_articulation_points(net);
    fact(arts.size() == 3 && arts[1] && !arts[0] && !arts[2],
         "calculate_articulation_points moves out the same verdict");
  }
  {
    const auto net = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {0, 2}, {0, 1}});
    const auto bc = calculate_biconnectivity(net);
    uintlen_t flagged = 0;
    for (char f : bc.is_bridge_edge)
      flagged += f ? 1u : 0u;
    uintlen_t arts = 0;
    for (char f : bc.is_articulation)
      arts += f ? 1u : 0u;
    fact(flagged == 0 && arts == 0 && bc.bcc_count == 1,
         "the pinned triangle : no bridges , no articulation , one bcc");
  }
  {
    // the bowtie : two triangles sharing node 2
    const auto net = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {0, 2}, {0, 1, 3}, {2}});
    const auto bc = calculate_biconnectivity(net);
    uintlen_t arts = 0;
    for (uintlen_t v = 0; v < 4; ++v)
      arts += bc.is_articulation[v] ? 1u : 0u;
    fact(arts == 1 && bc.is_articulation[2] && bc.bcc_count == 2,
         "the pinned bowtie : node 2 is the shared articulation , two bccs");
  }
  // the opening board
  {
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(bs_last_digest(frames) ==
             "[D] round 0 curs 1,1 f- b0 a0 k0 c48 s0 o0 cp",
         "the opening board : 48 isolated nodes , no timber at all");
  }
  {
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, "l", 0, frames);
    fact(bs_last_digest(frames) ==
             "[D] round 0 curs 1,2 f- b0 a0 k0 c48 s0 o0 cp",
         "a single 'l' : the surveyor walks east , no round consumed");
  }
  {
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(bs_last_digest(frames) ==
             "[D] round 1 curs 1,1 fd b1 a0 k1 c47 s1 o0 cp",
         "a single 'd' : one bridge stands , village (1,2) is safe");
  }
  {
    // mid-script : two bridges left after the third-round ram strike
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dsjd", 0, frames);
    fact(bs_last_digest(frames) ==
             "[D] round 3 curs 2,1 fd b2 a1 k2 c46 s2 o0 cp",
         "'dsjd' : the rams burn the first bridge (1,1)-east at round 3");
  }
  {
    bs_state_t st;
    bs_load(st);
    bs_apply_key(st, 'd');
    bs_apply_key(st, 's');
    bs_apply_key(st, 'j');
    bs_apply_key(st, 'd');
    fact(st.msg == "the rams break a bridge at (1,1)-east",
         "the ram strike flashes its exact tile 'the rams break a bridge at "
         "(1,1)-east'");
  }
  {
    // the 8-key ring : the hold stands
    const char *script = "dsjdkdls";
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    const std::string got = bs_last_digest(frames);
    fact(got == "[D] round 5 curs 1,2 fs b0 a0 k1 c45 s3 o0 cW",
         "the 8-key ring script : the closed cycle owns no bridge , THE "
         "HOLD STANDS");
    bool banner = false;
    for (uintlen_t frame = 0; frame + bs_frame_bytes <= frames.size();
         frame += bs_frame_bytes)
      banner = banner || frames.find("THE HOLD STANDS", frame + 7) <
                             frame + bs_frame_bytes;
    fact(banner, "the win frames carry the THE HOLD STANDS banner");
    bs_model_t model;
    model.load();
    for (const char *p = script; *p; ++p)
      model.key(*p);
    fact(model.digest() == got,
         "the independent removal-probe model reproduces the win digest");
  }
  {
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 0, frames);
    fact(bs_last_digest(frames) ==
             "[D] round 0 curs 1,1 f- b0 a0 k0 c48 s0 o1 cp",
         "a single 'o' lights the articulation overlay ( digest o1 )");
  }
  {
    bs_state_t st;
    bs_load(st);
    bs_apply_key(st, 'x');
    fact(st.msg == "face a way first ( wasd )",
         "'x' with no facing flashes 'face a way first'");
    bs_state_t st2;
    bs_load(st2);
    bs_apply_key(st2, 'h');
    bs_apply_key(st2, 'h');
    fact(st2.msg == "the world has edges -- blocked" && st2.cur_c == 0,
         "a blocked walk holds the surveyor and flashes the edge message");
    bs_state_t st3;
    bs_load(st3);
    bs_apply_key(st3, 'd');
    bs_apply_key(st3, 'd');
    fact(st3.msg == "a bridge already spans there" && st3.turn == 1,
         "a second raise on the same slot is refused ( no round spent )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_bridgesiege_app();
    tui_app_t app_b = make_bridgesiege_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "dsjdxos", 4, frames_a);
    tui_host_t::run_scripted(app_b, "dsjdxos", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(bs_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_bridgesiege_app();
    tui_app_t app_b = make_bridgesiege_app();
    tui_app_t app_c = make_bridgesiege_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "d", 2, fa);
    tui_host_t::run_scripted(app_b, "l", 2, fb);
    tui_host_t::run_scripted(app_c, "o", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts d / l / o render three different frame streams");
    tui_app_t app_d = make_bridgesiege_app();
    tui_app_t app_e = make_bridgesiege_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "k", 2, fd);
    tui_host_t::run_scripted(app_e, "j", 2, fe);
    fact(fd != fe, "script k vs script j differ (north walk vs south)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * bs_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(frames.substr(0, bs_frame_bytes) != frames.substr(3 * bs_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(bs_last_digest(frames) ==
             "[D] round 0 curs 1,1 f- b0 a0 k0 c48 s0 o0 cp",
         "5 idle ticks leave the state untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, "dsjdx", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(bs_last_digest(frames2) ==
             "[D] round 0 curs 1,1 f- b0 a0 k0 c48 s0 o0 cp",
         "'r' after five actions restores the opening digest");
  }
  {
    // the long war : raise / sap forever , the round cap falls first
    std::string script;
    for (uintlen_t i = 0; i < 60; ++i)
      script += "dx";
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 2, frames);
    const std::string got = bs_last_digest(frames);
    fact(got.size() > 2 && got.substr(got.size() - 2) == "cF",
         "120 raise/sap keys : the round cap falls -- THE RAMS TAKE IT");
    bs_model_t model;
    model.load();
    for (char k : script)
      model.key(k);
    fact(model.digest() == got,
         "the independent model reproduces the round-cap digest");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_bridgesiege_app();
    std::string capture;
    host_a.run_piped(app, "dlq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_bridgesiege_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 2, capture2);
    const bool whole =
        capture.size() >= bs_frame_bytes && capture2.size() >= bs_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - bs_frame_bytes) : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - bs_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("BRIDGESIEGE closed") != std::string::npos,
         "the piped capture ends in the whole BRIDGESIEGE goodbye frame");
    fact(whole && tail1.compare(0, 87, tail2, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line "
         "(clear + 80 cols , byte one )");
  }
  {
    tui_app_t app = make_bridgesiege_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "dq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  std::printf("bridgesiege: %d facts, %d failed\n", total, failed);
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
inline int
run_test_graph_users_tui_inter_agent_c_usage_bridgesiege(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_bridgesiege_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_c_bridgesiege_FILE_
