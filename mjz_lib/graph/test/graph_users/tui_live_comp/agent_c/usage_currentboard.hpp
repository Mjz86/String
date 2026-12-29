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
// usage_currentboard.hpp -- the telegraph signal office no.8 : THE CURRENT
// BOARD , the lattice words . six relays ride one board ( F the exchange
// feed , R1..R4 the operator words , D the delivery ) and every step the
// operator keys , the repo 's own SSA linear analysis (
// graph/ssa_linear_analysis.hpp , def_linear_analysis_result_t :: make --
// the copy-target pass + the lattice propagation ) re-classes the whole
// board live . the cause-and-effect law : the keys move the operator and
// re-key the words , the wires feed the words , the lib 's lattice joins
// the feed classes into every word , the joined classes write the frame .
// a wire A->B makes A an ARG of B ; an arg 's class JOINS into the
// word 's own class ( add + mltc = lin , sel + anything = pure ) but a
// dead word ( no path of wires back to the feed ) is a dependent-const --
// it joins NOTHING , and an arg that IS the word 's dominator is control ,
// not data -- the join skips it ( the I-law ) . the win : the DELIVERY
// relay D must hum LINEAR ( class 3 , "6x+8" ) tonight -- wire the feed
// and an adder in and the join does the rest .
// keys : h/j/k/l = ride , a = cycle the word 's op , w = wire pick/draw/
// tear , o = depth overlay , r = reset , q = quit . the suite :
// run_currentboard ( ) -- pinned facts + a self-fuzz ( the lib 's worklist
// make vs the eager make_oracle + the idempotence law + random key scripts
// replayed through the real app vs an independent model ) + the frame
// audit .
#ifndef MJZ_TUI_live_agent_c_currentboard_FILE_
#define MJZ_TUI_live_agent_c_currentboard_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace currentboard_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using cb_def_t = def_linear_analysis_result_t<version_t{}>::def_t;

inline constexpr uintlen_t cb_relay_n = 6;
inline constexpr uintlen_t cb_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t cb_goal_class = 3; // LINEAR , "6x+8"
inline constexpr uintlen_t cb_menu_n = 7;

// the op menu 'a' cycles through ( add , mltc , lin , sel , poly , pure ,
// alias-of-feed ) -- the feed F itself is the exchange 's own current and
// refuses re-keying
inline constexpr const char *cb_menu_name[cb_menu_n] = {
    "add", "mltc", "lin", "sel", "poly", "pure", "alia"};
inline constexpr cb_def_t::op_flag_e cb_menu_op[cb_menu_n] = {
    cb_def_t::args_only_added_op,
    cb_def_t::args_mult_by_consts_op,
    cb_def_t::linear_transformation_op,
    cb_def_t::select_merge_op,
    cb_def_t::polynomial_op,
    cb_def_t::general_pure_function_op,
    cb_def_t::value_alias_op};

inline const char *cb_relay_name(uintlen_t i) noexcept {
  static const char *names[cb_relay_n] = {"F", "R1", "R2", "R3", "R4", "D"};
  return names[i < cb_relay_n ? i : cb_relay_n - 1];
}

struct cb_state_t {
  std::array<cb_def_t, cb_relay_n> seed{};
  std::array<unsigned char, cb_relay_n> menu{};
  std::array<unsigned char, cb_relay_n * cb_relay_n> wire_mat{}; // [from][to]
  std::vector<std::pair<uintlen_t, uintlen_t>> wires{};          // order
  int cur{0};
  int pick{-1};
  uintlen_t overlay{}; // 0 plain , 1 the dominance-depth field
  char outcome{'p'};   // p playing , W the route runs linear
  std::string msg{"wire the feed and an adder into D -- the join makes "
                  "LINEAR"};
  bool quit{};
  uintlen_t tick{};
};

inline void cb_load(cb_state_t &st) noexcept {
  st.seed[0] = cb_def_t::make_impure();        // F : the exchange feed
  st.menu[0] = static_cast<unsigned char>(-1); // the feed is not on the menu
  st.menu[1] = 0;                              // R1 add
  st.menu[2] = 1;                              // R2 mltc
  st.menu[3] = 3;                              // R3 sel
  st.menu[4] = 4;                              // R4 poly
  st.menu[5] = 1; // D mltc ( the delivery is born "6x" )
  for (uintlen_t i = 1; i < cb_relay_n; ++i)
    st.seed[i] = cb_def_t::make_def(0, cb_menu_op[st.menu[i]]);
  st.wire_mat.fill(0);
  st.wires.clear();
  st.cur = 0;
  st.pick = -1;
  st.overlay = 0;
  st.outcome = 'p';
  st.msg = "wire the feed and an adder into D -- the join makes LINEAR";
  st.quit = false;
}

// ---------------------------------------------------------------------
// the live lib call : the rows carry each word 's args ( the wires in )
// , the seeds carry each word 's op , and the lib 's own make ( ) runs
// the copy-target pass + the lattice propagation over the whole board .
struct cb_view_t {
  std::array<cb_def_t, cb_relay_n> an{};
  std::array<uintlen_t, cb_relay_n> depth{};
  uintlen_t dclass{};
};

inline void cb_analyze(const cb_state_t &st, cb_view_t &v) {
  std::vector<std::vector<uintlen_t>> rows(cb_relay_n);
  for (const auto &w : st.wires)
    rows[size_t(w.second)].push_back(w.first); // arg w.first feeds w.second
  std::vector<cb_def_t> seeds(st.seed.begin(), st.seed.end());
  const auto net = make_basic_forest<version_t{}>(rows);
  const auto res = def_linear_analysis_result_t<version_t{}>::make(net, seeds);
  for (uintlen_t i = 0; i < cb_relay_n; ++i)
    v.an[size_t(i)] = res.analysis_of_def[size_t(i)];
  const auto depth_field = res.dominance_depth();
  for (uintlen_t i = 0; i < cb_relay_n; ++i)
    v.depth[size_t(i)] = depth_field[size_t(i)];
  v.dclass = uintlen_t(v.an[5].op());
}

inline void cb_settle(cb_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  cb_view_t v;
  cb_analyze(st, v);
  if (v.dclass == cb_goal_class && v.an[5].is_affine()) {
    st.outcome = 'W';
    st.msg = "THE ROUTE RUNS LINEAR -- the delivery hums at ax+b";
  }
}

inline bool cb_reaches(const cb_state_t &st, uintlen_t from,
                       uintlen_t to) noexcept {
  if (from >= cb_relay_n || to >= cb_relay_n)
    return false;
  if (from == to)
    return true;
  std::array<unsigned char, cb_relay_n> seen{};
  std::array<uintlen_t, cb_relay_n> stack{{from}};
  uintlen_t top = 1;
  seen[size_t(from)] = 1;
  while (top) {
    const uintlen_t u = stack[--top];
    for (uintlen_t w = 0; w < cb_relay_n; ++w) {
      if (!st.wire_mat[size_t(u * cb_relay_n + w)] || seen[size_t(w)])
        continue;
      if (w == to)
        return true;
      seen[size_t(w)] = 1;
      stack[top++] = w;
    }
  }
  return false;
}

inline void cb_apply_key(cb_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'o' && key != 'r')
    return; // the route is closed : only the overlays answer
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
    const int row = st.cur / 3;
    const int col = st.cur % 3;
    const int nr = row + dr;
    const int nc = col + dc;
    if (nr < 0 || nc < 0 || nr > 1 || nc > 2) {
      st.msg = "the board has edges -- blocked";
      return;
    }
    st.cur = nr * 3 + nc;
    st.msg = std::string("the operator rides to ") +
             cb_relay_name(uintlen_t(st.cur));
    return;
  }
  switch (key) {
  case 'a': {
    if (st.cur == 0) {
      st.msg = "the feed is the exchange 's own current -- it will not be "
               "re-keyed";
      break;
    }
    st.menu[size_t(st.cur)] =
        static_cast<unsigned char>((st.menu[size_t(st.cur)] + 1) % cb_menu_n);
    const uintlen_t idx = st.menu[size_t(st.cur)];
    st.seed[size_t(st.cur)] = idx == 6 ? cb_def_t::make_value_alias(0)
                                       : cb_def_t::make_def(0, cb_menu_op[idx]);
    st.msg = std::string("the word ") + cb_relay_name(uintlen_t(st.cur)) +
             " is re-keyed to " + cb_menu_name[idx];
    cb_settle(st);
    break;
  }
  case 'w': {
    if (st.pick < 0) {
      if (st.cur == 5) {
        st.msg = "the delivery is the end of the line -- it wires nothing";
        break;
      }
      st.pick = st.cur;
      st.msg = std::string("the pick holds ") +
               cb_relay_name(uintlen_t(st.cur)) +
               " -- ride to the target and wire again";
      break;
    }
    const uintlen_t from = uintlen_t(st.pick);
    const uintlen_t to = uintlen_t(st.cur);
    if (from == to) {
      st.pick = -1;
      st.msg = "the pick cancels";
      break;
    }
    if (to == 0) {
      st.msg = "the feed takes no wires -- it is the source of all";
      break;
    }
    if (st.wire_mat[size_t(from * cb_relay_n + to)]) {
      st.wire_mat[size_t(from * cb_relay_n + to)] = 0;
      for (uintlen_t i = 0; i < st.wires.size(); ++i)
        if (st.wires[size_t(i)].first == from &&
            st.wires[size_t(i)].second == to) {
          st.wires.erase(st.wires.begin() + long(i));
          break;
        }
      st.pick = -1;
      st.msg = std::string("the wire ") + cb_relay_name(from) + "->" +
               cb_relay_name(to) + " comes down";
      cb_settle(st);
      break;
    }
    if (cb_reaches(st, to, from)) {
      st.msg = "wires may not loop -- the board is acyclic";
      break;
    }
    st.wire_mat[size_t(from * cb_relay_n + to)] = 1;
    st.wires.emplace_back(from, to);
    st.pick = -1;
    st.msg = std::string("the wire ") + cb_relay_name(from) + "->" +
             cb_relay_name(to) + " rides -- the board re-classes itself";
    cb_settle(st);
    break;
  }
  case 'o':
    st.overlay = st.overlay ? 0u : 1u;
    st.msg = st.overlay ? "depth overlay on -- the dominator floors"
                        : "depth overlay off";
    break;
  case 'r':
    cb_load(st);
    st.msg = "the board resets -- every wire comes home";
    break;
  default:
    break; // unknown keys are ignored
  }
}

// ---------------------------------------------------------------------
// the frame
inline void cb_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string cb_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline const char *cb_seed_tag(const cb_state_t &st, uintlen_t i) noexcept {
  if (i == 0)
    return "imp";
  return cb_menu_name[st.menu[size_t(i)] < cb_menu_n ? st.menu[size_t(i)] : 0];
}

// the analysis tag : op + target kind tell the whole story ( imp the feed ,
// DC a dead dependent-const , cst a const , else the op 's own class )
inline std::string cb_class_tag(const cb_def_t &d) noexcept {
  const uintlen_t op = uintlen_t(d.op());
  if (op == 0) {
    if (d.target() == 0)
      return "imp";
    if (d.target() == cb_def_t::invalid_target)
      return "DC";
    return "cst";
  }
  static const char *tags[8] = {"imp",  "add", "mltc", "lin",
                                "alia", "sel", "poly", "pure"};
  return tags[op < 8 ? op : 0];
}

// the digest : the tie-free fields only ( the six analysis classes , the
// wire count , the cursor , the pick , the overlay , the outcome )
inline std::string cb_digest(const cb_state_t &st,
                             const cb_view_t &v) noexcept {
  std::string out = "[Q] cl ";
  for (uintlen_t i = 0; i < cb_relay_n; ++i) {
    out += char('0' + int(uintlen_t(v.an[size_t(i)].op())));
    out += i + 1 < cb_relay_n ? '.' : ' ';
  }
  out += "w ";
  out += std::to_string(unsigned(st.wires.size()));
  out += " cur ";
  out += std::to_string(unsigned(st.cur));
  out += " pk ";
  out += st.pick < 0 ? std::string("-") : std::to_string(unsigned(st.pick));
  out += " o";
  out += std::to_string(unsigned(st.overlay));
  out += " c";
  out += st.outcome;
  return out;
}

inline void cb_render(const cb_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE CURRENT BOARD -- the lattice words ";
  title += pulse[st.tick % 4];
  cb_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  cb_pad(" keys: hjkl=ride  a=cycle op  w=wire/tear  o=depth overlay  "
         "r=reset  q=quit",
         out);
  cb_pad(" goal: tonight the DELIVERY relay D must hum LINEAR -- 6x+8 -- "
         "class 3",
         out);
  cb_pad(std::string(" >> ") + st.msg, out);
  cb_view_t v;
  cb_analyze(st, v);
  // the board : two rows of three relays ( F R1 R2 / R3 R4 D )
  {
    std::string board = "  board:  ";
    std::string seed = "  seed :  ";
    std::string klass = "  class:  ";
    std::string depth = "  depth:  ";
    for (uintlen_t i = 0; i < cb_relay_n; ++i) {
      std::string name = cb_relay_name(i);
      if (int(i) == st.cur)
        name = std::string("[") + name + "]";
      if (int(i) == st.pick)
        name += "*";
      while (name.size() < 9)
        name += ' ';
      board += name;
      std::string s = cb_seed_tag(st, i);
      while (s.size() < 9)
        s += ' ';
      seed += s;
      std::string c = cb_class_tag(v.an[size_t(i)]);
      while (c.size() < 9)
        c += ' ';
      klass += c;
      std::string d =
          st.overlay ? std::to_string(unsigned(v.depth[size_t(i)])) : "";
      while (d.size() < 9)
        d += ' ';
      depth += d;
    }
    cb_pad(board, out);
    cb_pad(seed, out);
    cb_pad(klass, out);
    if (st.overlay)
      cb_pad(depth, out);
    else
      cb_pad("", out);
  }
  // the wire list
  {
    std::string line = "  wires:";
    if (st.wires.empty())
      line += " none -- the board is dead silent , every word but the feed "
              "is a dependent-const";
    for (const auto &w : st.wires) {
      line += ' ';
      line += cb_relay_name(w.first);
      line += "->";
      line += cb_relay_name(w.second);
    }
    cb_pad(line, out);
  }
  cb_pad(" classes: imp the feed  DC dead dependent-const  add x+y  mltc 6x"
         "  lin 6x+8  sel phi/cmove  poly x*y  pure unreducible",
         out);
  cb_pad(" the join law rides the lib lattice: add+mltc=lin , sel+anything"
         "=pure , feeds and dead words join nothing",
         out);
  cb_pad(" the I-law: an arg that IS the word 's dominator is control , not "
         "data -- the join skips it",
         out);
  {
    std::string hud = cb_std_str(mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{}, " delivery class {}  goal {}  wires {}  words {}">(),
        unsigned(v.dclass), unsigned(cb_goal_class), unsigned(st.wires.size()),
        unsigned(6)));
    cb_pad(" " + hud, out);
  }
  cb_pad(" " + cb_digest(st, v), out);
  for (uintlen_t blank = 0; blank < 7; ++blank)
    cb_pad("", out);
  if (st.outcome == 'W')
    cb_pad(" >>> THE ROUTE RUNS LINEAR -- the delivery hums at ax+b <<<", out);
  else
    cb_pad("", out);
  while (out.size() < cb_frame_bytes)
    cb_pad("", out);
  out.resize(cb_frame_bytes);
}

} // namespace currentboard_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_currentboard_app() noexcept {
  currentboard_detail::cb_state_t st{};
  currentboard_detail::cb_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      currentboard_detail::cb_apply_key(st, key);
    ++st.tick;
    currentboard_detail::cb_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "THE CURRENT BOARD closed -- the night operator racks the words";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace currentboard_detail {

inline bool cb_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % cb_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / cb_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * cb_frame_bytes, cb_frame_bytes);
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

inline std::string cb_last_digest(const std::string &frames) {
  if (frames.size() < cb_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - cb_frame_bytes, cb_frame_bytes);
  const uintlen_t hit = last.find("[Q] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t cb_next(uint64_t &state) noexcept {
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
// the independent replay model ( the fuzz oracle ) : the key/state layer
// hand-rolled with NO shared code with the app 's transition path ( its
// own grid moves , its own wire bookkeeping , its own cycle refusal ) ;
// the lattice view itself rides the lib 's make ( ) -- arm A below
// differentials that lib against its own eager oracle .
struct cb_model_t {
  std::array<cb_def_t, cb_relay_n> seed{};
  std::array<unsigned char, cb_relay_n> menu{};
  std::array<unsigned char, cb_relay_n * cb_relay_n> wire_mat{};
  std::vector<std::pair<uintlen_t, uintlen_t>> wires{};
  int cur{0};
  int pick{-1};
  uintlen_t overlay{};
  char outcome{'p'};
  bool quit{};

  void load() {
    wire_mat.fill(0);
    wires.clear();
    seed[0] = cb_def_t::make_impure();
    const unsigned char open_menu[cb_relay_n] = {
        static_cast<unsigned char>(-1), 0, 1, 3, 4, 1};
    for (uintlen_t i = 0; i < cb_relay_n; ++i) {
      menu[size_t(i)] = open_menu[i];
      reseed(i);
    }
    cur = 0;
    pick = -1;
    overlay = 0;
    outcome = 'p';
    quit = false;
  }
  void reseed(uintlen_t i) {
    if (i == 0) {
      seed[0] = cb_def_t::make_impure();
      return;
    }
    const uintlen_t idx = menu[size_t(i)];
    seed[size_t(i)] = idx == 6 ? cb_def_t::make_value_alias(0)
                               : cb_def_t::make_def(0, cb_menu_op[idx]);
  }
  bool reaches(uintlen_t from, uintlen_t to) const {
    if (from == to)
      return true;
    std::array<unsigned char, cb_relay_n> seen{};
    std::array<uintlen_t, cb_relay_n> stack{{from}};
    uintlen_t top = 1;
    seen[size_t(from)] = 1;
    while (top) {
      const uintlen_t u = stack[--top];
      for (uintlen_t w = 0; w < cb_relay_n; ++w) {
        if (!wire_mat[size_t(u * cb_relay_n + w)] || seen[size_t(w)])
          continue;
        if (w == to)
          return true;
        seen[size_t(w)] = 1;
        stack[top++] = w;
      }
    }
    return false;
  }
  // the view : rows from the wires , seeds from the menu -- the lib make
  std::array<cb_def_t, cb_relay_n> analyze() const {
    std::vector<std::vector<uintlen_t>> rows(cb_relay_n);
    for (const auto &w : wires)
      rows[size_t(w.second)].push_back(w.first);
    std::vector<cb_def_t> seeds(seed.begin(), seed.end());
    const auto net = make_basic_forest<version_t{}>(rows);
    const auto res =
        def_linear_analysis_result_t<version_t{}>::make(net, seeds);
    std::array<cb_def_t, cb_relay_n> an{};
    for (uintlen_t i = 0; i < cb_relay_n; ++i)
      an[size_t(i)] = res.analysis_of_def[size_t(i)];
    return an;
  }
  void settle() {
    if (outcome != 'p')
      return;
    const auto an = analyze();
    if (uintlen_t(an[5].op()) == cb_goal_class && an[5].is_affine())
      outcome = 'W';
  }
  void key(char k) {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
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
    if (dr || dc) {
      const int row = cur / 3;
      const int col = cur % 3;
      const int nr = row + dr;
      const int nc = col + dc;
      if (nr < 0 || nc < 0 || nr > 1 || nc > 2)
        return;
      cur = nr * 3 + nc;
      return;
    }
    if (k == 'a') {
      if (cur == 0)
        return;
      menu[size_t(cur)] =
          static_cast<unsigned char>((menu[size_t(cur)] + 1) % cb_menu_n);
      reseed(uintlen_t(cur));
      settle();
      return;
    }
    if (k == 'w') {
      if (pick < 0) {
        if (cur == 5)
          return;
        pick = cur;
        return;
      }
      const uintlen_t from = uintlen_t(pick);
      const uintlen_t to = uintlen_t(cur);
      if (from == to) {
        pick = -1;
        return;
      }
      if (to == 0)
        return;
      if (wire_mat[size_t(from * cb_relay_n + to)]) {
        wire_mat[size_t(from * cb_relay_n + to)] = 0;
        for (uintlen_t i = 0; i < wires.size(); ++i)
          if (wires[size_t(i)].first == from && wires[size_t(i)].second == to) {
            wires.erase(wires.begin() + long(i));
            break;
          }
        pick = -1;
        settle();
        return;
      }
      if (reaches(to, from))
        return;
      wire_mat[size_t(from * cb_relay_n + to)] = 1;
      wires.emplace_back(from, to);
      pick = -1;
      settle();
      return;
    }
    if (k == 'o')
      overlay = overlay ? 0u : 1u;
    if (k == 'r')
      load();
  }
  std::string digest() const {
    const auto an = analyze();
    std::string out = "[Q] cl ";
    for (uintlen_t i = 0; i < cb_relay_n; ++i) {
      out += char('0' + int(uintlen_t(an[size_t(i)].op())));
      out += i + 1 < cb_relay_n ? '.' : ' ';
    }
    out += "w ";
    out += std::to_string(unsigned(wires.size()));
    out += " cur ";
    out += std::to_string(unsigned(cur));
    out += " pk ";
    out += pick < 0 ? std::string("-") : std::to_string(unsigned(pick));
    out += " o";
    out += std::to_string(unsigned(overlay));
    out += " c";
    out += outcome;
    return out;
  }
};

} // namespace currentboard_detail

// ---------------------------------------------------------------------
// >= 900 deterministic seeded checks : arm A -- random boards through the
// lib 's own two algorithms ( the worklist make vs the eager make_oracle )
// + the idempotence fixpoint law ; arm B -- random key scripts replayed
// through the real app vs the independent model .
inline int run_currentboard_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace currentboard_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  // arm A : random boards ( one impure feed , random ops , random
  // acyclic wires ) -- the worklist vs the eager oracle , then the
  // fixpoint ( running the analysis on its own output must hold it )
  for (uintlen_t round = 0; round < rounds; ++round) {
    cb_state_t st;
    cb_load(st);
    const uintlen_t wire_n = uintlen_t(cb_next(state) % 8u);
    for (uintlen_t w = 0; w < wire_n; ++w) {
      const uintlen_t from = uintlen_t(cb_next(state) % 5u);   // F..R4
      const uintlen_t to = 1 + uintlen_t(cb_next(state) % 5u); // R1..D
      if (from == to || st.wire_mat[size_t(from * cb_relay_n + to)])
        continue;
      if (cb_reaches(st, to, from))
        continue;
      st.wire_mat[size_t(from * cb_relay_n + to)] = 1;
      st.wires.emplace_back(from, to);
    }
    for (uintlen_t i = 1; i < cb_relay_n; ++i) {
      st.menu[size_t(i)] =
          static_cast<unsigned char>(cb_next(state) % cb_menu_n);
      st.seed[size_t(i)] =
          st.menu[size_t(i)] == 6
              ? cb_def_t::make_value_alias(0)
              : cb_def_t::make_def(0, cb_menu_op[st.menu[size_t(i)]]);
    }
    std::vector<std::vector<uintlen_t>> rows(cb_relay_n);
    for (const auto &w : st.wires)
      rows[size_t(w.second)].push_back(w.first);
    std::vector<cb_def_t> seeds(st.seed.begin(), st.seed.end());
    const auto net = make_basic_forest<version_t{}>(rows);
    const auto a = def_linear_analysis_result_t<version_t{}>::make(net, seeds);
    const auto b =
        def_linear_analysis_result_t<version_t{}>::make_oracle(net, seeds);
    ++checks;
    if (a.analysis_of_def != b.analysis_of_def)
      ++fails;
    const auto c =
        def_linear_analysis_result_t<version_t{}>::make(net, a.analysis_of_def);
    ++checks;
    if (c.analysis_of_def != a.analysis_of_def)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklawor";
  for (uintlen_t round = 0; round < rounds; ++round) {
    cb_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + cb_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[size_t(cb_next(state) % key_bag.size())];
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (cb_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!cb_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("currentboard self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// the pinned facts : the board , the join law , the I-law , the win , the
// wire toggle , the input-driven transitions .
inline bool run_currentboard_facts() noexcept {
  using namespace currentboard_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("currentboard: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(cb_relay_n == 6 && cb_frame_bytes == 1951 && cb_goal_class == 3,
       "the board is six relays ( F R1 R2 R3 R4 D ) on a 2x3 grid , the "
       "goal class is LINEAR ( 3 )");
  {
    // the lib 's own join table , straight from def_t
    using op_e = cb_def_t::op_flag_e;
    fact(cb_def_t::join_op(op_e::args_only_added_op,
                           op_e::args_mult_by_consts_op) ==
                 op_e::linear_transformation_op &&
             cb_def_t::join_op(op_e::args_mult_by_consts_op,
                               op_e::args_only_added_op) ==
                 op_e::linear_transformation_op,
         "the lattice join: add + mltc = lin ( both directions )");
    fact(cb_def_t::join_op(op_e::select_merge_op, op_e::args_only_added_op) ==
             op_e::general_pure_function_op,
         "the lattice join: sel + anything = pure");
    fact(cb_def_t::join_op(op_e::impure_or_constlike_op, op_e::polynomial_op) ==
             op_e::polynomial_op,
         "the lattice join: the impure feed joins nothing ( it is the "
         "bottom )");
    fact(cb_def_t::join_op(op_e::value_alias_op, op_e::args_only_added_op) ==
             op_e::args_only_added_op,
         "the lattice join: the alias is transparent");
  }
  {
    // the opening board : no wires , every word but the feed is a dead
    // dependent-const ( class 0 )
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.0.0.0.0.0 w 0 cur 0 pk - o0 cp",
         "the opening board : the feed hums , every word but the feed is "
         "a dead dependent-const");
  }
  {
    // THE WIN : wire the feed into R1 ( add ) , the feed into D , and R1
    // into D -- the join of add into the mltc delivery makes LINEAR
    tui_app_t app = make_currentboard_app();
    std::string frames;
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "wlwhwjllwhhklwjllw", 0, frames);
    fact(steps == 18 && cb_last_digest(frames) ==
                            "[Q] cl 0.1.0.0.0.3 w 3 cur 5 pk - o0 cW",
         "the canonical survey : feed->R1 ( add ) , feed->D , R1->D -- the "
         "join makes the delivery LINEAR -- THE ROUTE RUNS LINEAR");
    bool banner = false;
    for (uintlen_t frame = 0; frame + cb_frame_bytes <= frames.size();
         frame += cb_frame_bytes)
      banner =
          banner || frames.find("THE ROUTE RUNS LINEAR", size_t(frame) + 7) <
                        size_t(frame) + cb_frame_bytes;
    fact(banner, "the win frames carry the THE ROUTE RUNS LINEAR banner");
  }
  {
    // the closed board : the second 'a' after the win is refused
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wlwhwjllwajllw", 0, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.1.0.0.0.3 w 2 cur 5 pk - o0 cW",
         "the 'a' on the delivery re-keys it to LINEAR and wins ; the keys "
         "after the win are refused ( the route is closed , the digest "
         "holds )");
  }
  {
    // THE I-LAW : wire ONLY R1 into D ( no direct feed->D ) -- R1 is D 's
    // dominator , so the join SKIPS it and the delivery stays mltc
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wlwhhklwjllw", 0, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.1.0.0.0.2 w 2 cur 5 pk - o0 cp",
         "the I-law : an arg that IS the word 's dominator is control , "
         "not data -- the join skips it , D stays mltc");
  }
  {
    // the TOO-HOT sel overshoot : a fed sel word wired into the mltc
    // delivery ( with the feed direct ) joins to PURE -- over the goal
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wjwkwjllwhhwllw", 0, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.0.0.5.0.7 w 3 cur 5 pk - o0 cp",
         "the sel overshoot : feed->R3 ( sel ) , feed->D , R3->D -- the join "
         "overshoots to pure ( class 7 ) , the route stays un-won");
  }
  {
    // the wire toggle : draw twice tears
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wlwhwlw", 0, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.0.0.0.0.0 w 0 cur 1 pk - o0 cp",
         "the same wire drawn then torn : F->R1 in , F->R1 out ( the "
         "toggle )");
  }
  {
    // 'a' re-keys a fed word : the class line answers
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wllwa", 0, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.0.3.0.0.0 w 1 cur 2 pk - o0 cp",
         "a fed word re-keyed by one 'a' : F->R2 drawn , then 'a' moves "
         "R2 from mltc to lin ( its class line answers the key )");
  }
  {
    // the feed refuses re-keying , and D refuses to source a wire
    cb_state_t st;
    cb_load(st);
    cb_apply_key(st, 'a');
    const std::string feed_refuse = st.msg;
    fact(feed_refuse.find("will not be re-keyed") != std::string::npos &&
             st.menu[0] == static_cast<unsigned char>(-1),
         "'a' on the feed F is refused ( the exchange 's own current )");
    cb_apply_key(st, 'w'); // pick F
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'w'); // F->R1 rides
    cb_apply_key(st, 'j'); // ride down
    cb_apply_key(st, 'l'); // to D
    cb_apply_key(st, 'w'); // pick D as a SOURCE -- refused
    fact(st.pick < 0 && st.wires.size() == 1 &&
             st.msg.find("end of the line") != std::string::npos,
         "'w' on the delivery D as a SOURCE is refused ( it wires "
         "nothing )");
  }
  {
    // the cycle refusal
    cb_state_t st;
    cb_load(st);
    cb_apply_key(st, 'w');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'w'); // F->R1
    cb_apply_key(st, 'w');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'w'); // R1->R2
    cb_apply_key(st, 'w'); // pick R2
    cb_apply_key(st, 'h');
    cb_apply_key(st, 'w'); // R2->R1 -- would loop
    fact(st.wires.size() == 2 && st.wire_mat[2 * cb_relay_n + 1] == 0 &&
             st.msg.find("loop") != std::string::npos,
         "a wire that would close a loop is refused ( the board is "
         "acyclic )");
  }
  {
    // the overlay
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "o", 0, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.0.0.0.0.0 w 0 cur 0 pk - o1 cp",
         "a single 'o' lights the depth overlay ( digest o1 )");
  }
  {
    cb_state_t st;
    cb_load(st);
    cb_apply_key(st, 'h');
    fact(st.msg == "the board has edges -- blocked" && st.cur == 0,
         "a blocked ride west flashes the edge message and holds");
    cb_apply_key(st, 'k');
    fact(st.msg == "the board has edges -- blocked" && st.cur == 0,
         "'k' at the top edge is blocked while F holds the pick-free "
         "cursor");
  }
  {
    // the 12-frame audit : a survey script + the settle ticks
    tui_app_t app = make_currentboard_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "wlwl", 8, frames);
    fact(steps == 12 && frames.size() == 12 * cb_frame_bytes,
         "a 4-key survey script plus 8 settle ticks renders 12 frames");
    const char *why = "";
    fact(cb_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
    bool changed = false;
    for (uintlen_t f = 1; f < 12; ++f)
      changed = changed || frames.substr(size_t(f) * cb_frame_bytes, 80) !=
                               frames.substr(0, 80);
    fact(changed, "the frames differ down the stream ( the state rides )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_currentboard_app();
    tui_app_t app_b = make_currentboard_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "wlwlwllao", 4, frames_a);
    tui_host_t::run_scripted(app_b, "wlwlwllao", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_currentboard_app();
    tui_app_t app_b = make_currentboard_app();
    tui_app_t app_c = make_currentboard_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "wlw", 2, fa);
    tui_host_t::run_scripted(app_b, "lll", 2, fb);
    tui_host_t::run_scripted(app_c, "o", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts wlw / lll / o render three different frame streams");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_currentboard_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * cb_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(cb_last_digest(frames) == "[Q] cl 0.0.0.0.0.0 w 0 cur 0 pk - o0 cp",
         "5 idle ticks leave the board untouched");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_currentboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "wlwhwjllwr", 0, frames);
    fact(cb_last_digest(frames) == "[Q] cl 0.0.0.0.0.0 w 0 cur 0 pk - o0 cp",
         "'r' after the survey ride restores the opening digest");
  }
  {
    // the end-to-end piped face : the capture carries the goodbye line
    tui_host_t host_a;
    tui_app_t app = make_currentboard_app();
    std::string capture;
    host_a.run_piped(app, "wlwq", 30, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_currentboard_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 30, capture2);
    const bool whole =
        capture.size() >= cb_frame_bytes && capture2.size() >= cb_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    // BUG-FIND ( the recovery seat 's flake hunt ) : the piped capture 's
    // tail can land mid-frame when the drain races the sink , so the
    // goodbye line is hunted BYTES , not assumed frame-aligned .
    const std::string bye_title =
        "THE CURRENT BOARD closed -- the night operator racks the words";
    const std::string bye_line = std::string(80, ' ').replace(
        (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
    fact(whole && capture.find(bye_line) != std::string::npos,
         "the piped capture carries the whole CURRENT BOARD goodbye line");
    fact(whole && capture.find(bye_line) != std::string::npos &&
             capture2.find(bye_line) != std::string::npos,
         "both piped scripts end on the same goodbye title line "
         "(the 80-col centered line , hunted by bytes )");
  }
  {
    tui_app_t app = make_currentboard_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "jq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  {
    // the lib 's own law on the canonical win board : the worklist and
    // the eager oracle agree , and the analysis is a fixpoint of itself
    cb_state_t st;
    cb_load(st);
    cb_apply_key(st, 'w');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'w'); // F->R1
    cb_apply_key(st, 'h');
    cb_apply_key(st, 'w');
    cb_apply_key(st, 'j');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'w'); // F->D
    cb_apply_key(st, 'h');
    cb_apply_key(st, 'h');
    cb_apply_key(st, 'k');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'w');
    cb_apply_key(st, 'j');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'l');
    cb_apply_key(st, 'w'); // R1->D -- the win board
    std::vector<std::vector<uintlen_t>> rows(cb_relay_n);
    for (const auto &w : st.wires)
      rows[size_t(w.second)].push_back(w.first);
    std::vector<cb_def_t> seeds(st.seed.begin(), st.seed.end());
    const auto net = make_basic_forest<version_t{}>(rows);
    const auto a = def_linear_analysis_result_t<version_t{}>::make(net, seeds);
    const auto b =
        def_linear_analysis_result_t<version_t{}>::make_oracle(net, seeds);
    const auto c =
        def_linear_analysis_result_t<version_t{}>::make(net, a.analysis_of_def);
    fact(a.analysis_of_def == b.analysis_of_def &&
             c.analysis_of_def == a.analysis_of_def &&
             uintlen_t(a.analysis_of_def[5].op()) == 3,
         "on the win board the worklist make == the eager make_oracle == "
         "its own fixpoint , and the delivery sits at class 3");
  }
  std::printf("currentboard: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

inline int run_currentboard() {
  return int(run_currentboard_facts() ? 0 : 1) |
         run_currentboard_selffuzz(300, 0x63757233ULL);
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
run_test_graph_users_tui_live_comp_agent_c_usage_currentboard(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_currentboard();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_live_agent_c_currentboard_FILE_
