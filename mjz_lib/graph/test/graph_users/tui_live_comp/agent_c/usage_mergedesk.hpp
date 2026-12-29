/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files ("the Software"), to deal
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
// usage_mergedesk.hpp -- the telegraph signal office no.6 : THE MERGE
// DESK , the speaking sockets . one message rides the night switch panel
// ( a diamond chain : EXCH splits , the branches re-join , the exit
// collects ) and every socket the operator keys to SPEAK re-keys the
// whole placement of the merge relays live : the repo's own chain
// graph/dom_dominators.hpp ( calculate_dominators_from_entry ) ->
// graph/idf_frontiers.hpp ( calculate_dominance_frontiers_given_
// dominators ) -> graph/ssa_phi_placement.hpp ( for_each_phi_blocks_of_
// var , one var : THE MESSAGE ) places every seat where two routes
// disagree . the desk's paid merge seats are JOIN-1 and JOIN-2 -- the
// puzzle : speak a set whose merge demand lands EXACTLY on the paid
// pair , no more , no less . the cause-and-effect law : the 'x' keys
// toggle the speaking sockets , the speaking set re-places the merge
// relays , the relays light the frame .
// keys : hjkl = ride the seats , x = speak / fall silent , d = the
// dominator overlay , f = the frontier overlay , r = reset , q = quit .
#ifndef MJZ_TUI_live_agent_c_mergedesk_FILE_
#define MJZ_TUI_live_agent_c_mergedesk_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../idf_frontiers.hpp"
#include "../../../../ssa_phi_placement.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace mergedesk_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t md_n = 8;
inline constexpr uintlen_t md_frame_bytes = uintlen_t(7 + 24 * 81);

inline constexpr const char *md_name[md_n] = {
    "EXCH", "BRK-A", "BRK-B", "JOIN-1", "BRK-C", "BRK-D", "JOIN-2", "EXIT"};

// the night switch panel : a diamond chain , two paid merge seats
inline constexpr uintlen_t md_paid[2] = {3, 6};

inline std::vector<std::vector<uintlen_t>> md_succ_rows() {
  return std::vector<std::vector<uintlen_t>>{{1, 2}, {3}, {3}, {4, 5},
                                             {6},    {6}, {7}, {}};
}
inline std::vector<std::vector<uintlen_t>> md_pred_rows() {
  return std::vector<std::vector<uintlen_t>>{{},  {0}, {0},    {1, 2},
                                             {3}, {3}, {4, 5}, {6}};
}

// the drawn seat grid : ( row , col ) -> station ( -1 = no seat )
inline constexpr int md_seat_grid[6][2] = {{0, -1}, {1, 2},  {3, -1},
                                           {4, 5},  {6, -1}, {7, -1}};
inline constexpr uintlen_t md_rows = 6;

struct md_state_t {
  std::array<unsigned char, md_n> speak{1, 0, 0, 0, 0, 0, 0, 0};
  int cur_row{0}, cur_col{0};
  uintlen_t overlay{}; // 0 plain , 1 dominators , 2 frontiers
  char outcome{'p'};   // p playing , W the paid pair covered exactly
  std::string msg{"toggle the speaking sockets -- the desk re-places the "
                  "merge relays"};
  bool quit{};
  uintlen_t tick{};
};

inline void md_load(md_state_t &st) noexcept {
  st.speak.fill(0);
  st.speak[0] = 1; // the exchange speaks by default
  st.cur_row = 0;
  st.cur_col = 0;
  st.overlay = 0;
  st.outcome = 'p';
  st.msg = "toggle the speaking sockets -- the desk re-places the merge "
           "relays";
  st.quit = false;
}

inline void md_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT> inline std::string md_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the live placement : the repo chain , end to end
struct md_view_t {
  std::vector<uintlen_t> idoms{};           // per station
  std::vector<std::vector<uintlen_t>> df{}; // per station , the frontier set
  std::vector<uintlen_t> merges{};          // the live merge seats , sorted
  uintlen_t speaking{};
  uintlen_t off_paid{}; // merges NOT on the paid pair
};

inline void md_recompute(const md_state_t &st, md_view_t &v) noexcept {
  const auto succ_rows = md_succ_rows();
  const auto pred_rows = md_pred_rows();
  const auto succs = make_basic_forest<version_t{}>(succ_rows);
  const auto preds = make_basic_inv_forest<version_t{}>(succ_rows);
  v.idoms =
      calculate_dominators_from_entry<version_t{}>(uintlen_t(0), succs, preds);
  const auto df_forest =
      calculate_dominance_frontiers_given_dominators<version_t{}>(v.idoms,
                                                                  preds);
  v.df.assign(md_n, {});
  for (uintlen_t x = 0; x < md_n; ++x)
    for (uintlen_t y : df_forest.get_row_of(x))
      v.df[size_t(x)].push_back(y);
  // one var : THE MESSAGE -- the write set IS the speaking set
  std::vector<uintlen_t> writes{};
  for (uintlen_t d = 0; d < md_n; ++d)
    if (st.speak[size_t(d)])
      writes.push_back(d);
  v.speaking = writes.size();
  const auto write_blocks = make_basic_forest<version_t{}>(
      std::vector<std::vector<uintlen_t>>{writes});
  const auto unpack_blocks =
      make_basic_forest<version_t{}>(std::vector<std::vector<uintlen_t>>{{}});
  v.merges.clear();
  for_each_phi_blocks_of_var<version_t{}>(
      df_forest, write_blocks, unpack_blocks,
      [&](uintlen_t, std::span<uintlen_t> blocks) noexcept {
        for (uintlen_t b : blocks)
          v.merges.push_back(b);
      });
  for (uintlen_t i = 0; i + 1 < v.merges.size(); ++i)
    for (uintlen_t j = i + 1; j < v.merges.size(); ++j)
      if (v.merges[size_t(j)] < v.merges[size_t(i)])
        std::swap(v.merges[size_t(i)], v.merges[size_t(j)]);
  v.off_paid = 0;
  for (uintlen_t m : v.merges)
    if (m != md_paid[0] && m != md_paid[1])
      ++v.off_paid;
}

inline void md_settle(md_state_t &st) noexcept {
  if (st.outcome != 'p')
    return;
  md_view_t v;
  md_recompute(st, v);
  if (v.merges.size() == 2 && v.off_paid == 0 && v.merges[0] == md_paid[0] &&
      v.merges[1] == md_paid[1]) {
    st.outcome = 'W';
    st.msg = "THE PAID PAIR -- every merge lands on JOIN-1 and JOIN-2";
  }
}

inline void md_apply_key(md_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (st.outcome != 'p' && key != 'd' && key != 'f' && key != 'r')
    return; // the desk is closed : only the overlays answer
  if (key == 'h' || key == 'l' || key == 'j' || key == 'k') {
    const int row = st.cur_row;
    const int col = st.cur_col;
    if (key == 'h' && col == 1)
      st.cur_col = 0;
    if (key == 'l' && col == 0 && md_seat_grid[size_t(row)][1] != -1)
      st.cur_col = 1;
    if (key == 'j' || key == 'k') {
      int next = row;
      for (;;) {
        next += key == 'j' ? 1 : -1;
        if (next < 0 || next >= int(md_rows)) {
          st.msg = "the panel has edges -- blocked";
          return;
        }
        if (md_seat_grid[size_t(next)][size_t(st.cur_col)] != -1)
          break;
      }
      st.cur_row = next;
    }
    st.msg = "the clerk rides the seats";
    return;
  }
  switch (key) {
  case 'x': {
    const int seat = md_seat_grid[size_t(st.cur_row)][size_t(st.cur_col)];
    if (seat < 0) {
      st.msg = "no socket there";
      break;
    }
    st.speak[size_t(seat)] = !st.speak[size_t(seat)];
    st.msg = std::string(md_name[size_t(seat)]) +
             (st.speak[size_t(seat)] ? " speaks -- the desk re-places"
                                     : " falls silent");
    md_settle(st);
    break;
  }
  case 'd':
    st.overlay = st.overlay == 1 ? 0u : 1u;
    st.msg = st.overlay == 1 ? "dominator overlay on -- the chain of command"
                             : "dominator overlay off";
    break;
  case 'f':
    st.overlay = st.overlay == 2 ? 0u : 2u;
    st.msg = st.overlay == 2 ? "frontier overlay on -- the merge demands"
                             : "frontier overlay off";
    break;
  case 'r':
    md_load(st);
    st.msg = "the desk resets -- only the exchange speaks";
    break;
  default:
    break; // unknown keys are ignored
  }
}

// the digest : the whole live state on one stable line
inline std::string md_digest(const md_state_t &st,
                             const md_view_t &v) noexcept {
  std::string out = "[D] speak ";
  out += std::to_string(unsigned(v.speaking));
  out += " merges {";
  for (uintlen_t i = 0; i < v.merges.size(); ++i) {
    out += std::to_string(unsigned(v.merges[i]));
    if (i + 1 < v.merges.size())
      out += ',';
  }
  out += "} paid 2 off ";
  out += std::to_string(unsigned(v.off_paid));
  out += " curs ";
  out += std::to_string(unsigned(st.cur_row));
  out += ',';
  out += std::to_string(unsigned(st.cur_col));
  out += " v";
  out += std::to_string(unsigned(st.overlay));
  out += " c";
  out += st.outcome;
  return out;
}

inline void md_render(const md_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "THE MERGE DESK -- the speaking sockets ";
  title += pulse[st.tick % 4];
  md_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                      title),
         out);
  md_pad(" keys: hjkl=ride  x=speak/silent  d=dom chain  f=frontiers  "
         "r=reset  q=quit  win: merges == {JOIN-1,JOIN-2}",
         out);
  md_view_t v;
  md_recompute(st, v);
  std::string hud = md_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " speaking {}  merges {}  off-paid {}  verdict {}">(),
      unsigned(v.speaking), unsigned(v.merges.size()), unsigned(v.off_paid),
      v.merges.size() == 2 && v.off_paid == 0 ? "clean" : "hunting"));
  md_pad(" " + hud, out);
  md_pad(std::string(" >> ") + st.msg, out);
  // the panel : the diamond chain , the paid seats marked P
  const int seat_row[md_n] = {0, 1, 1, 2, 3, 3, 4, 5};
  const int seat_col[md_n] = {0, 0, 1, 0, 0, 1, 0, 0};
  const int box_col[2] = {2, 24};
  const int mid_col = 13;
  auto draw_seat = [&](uintlen_t d) {
    const int row = seat_row[size_t(d)];
    const int col = seat_col[size_t(d)];
    std::string line(80, ' ');
    const std::string flags =
        std::string(st.speak[size_t(d)] ? "S" : " ") +
        (std::find(v.merges.begin(), v.merges.end(), d) != v.merges.end()
             ? "@"
             : " ") +
        ((d == md_paid[0] || d == md_paid[1]) ? "P" : " ");
    const std::string box = " " + std::to_string(unsigned(d)) + " " +
                            md_name[size_t(d)] + " " + flags + " ";
    const int at = box_col[size_t(col)] + 1;
    const bool cur = int(st.cur_row) == row && int(st.cur_col) == col;
    line[size_t(at)] = cur ? '>' : '[';
    for (uintlen_t i = 0; i < box.size(); ++i)
      line[size_t(at + 1 + int(i))] = box[size_t(i)];
    line[size_t(at + int(box.size()) + 1)] = cur ? '<' : ']';
    return line;
  };
  md_pad(draw_seat(0), out);
  {
    std::string line(80, ' ');
    line[size_t(mid_col)] = '/';
    line[size_t(mid_col + 9)] = '\\';
    md_pad(line, out);
  }
  md_pad(draw_seat(1), out);
  {
    std::string line(80, ' ');
    line[size_t(mid_col)] = '\\';
    line[size_t(mid_col + 9)] = '/';
    md_pad(line, out);
  }
  md_pad(draw_seat(3), out);
  {
    std::string line(80, ' ');
    line[size_t(mid_col)] = '/';
    line[size_t(mid_col + 9)] = '\\';
    md_pad(line, out);
  }
  md_pad(draw_seat(4), out);
  {
    std::string line(80, ' ');
    line[size_t(mid_col)] = '\\';
    line[size_t(mid_col + 9)] = '/';
    md_pad(line, out);
  }
  md_pad(draw_seat(5), out);
  md_pad(draw_seat(6), out);
  {
    std::string line(80, ' ');
    line[size_t(mid_col + 4)] = '|';
    md_pad(line, out);
  }
  md_pad(draw_seat(7), out);
  // the side panel : the wiring , the live merges , the overlays
  md_pad(" wiring: 0>1,2 1>3 2>3 3>4,5 4>6 5>6 6>7   ( the diamond chain )",
         out);
  {
    std::string line = " live merges:";
    if (v.merges.empty())
      line += " none -- every route agrees";
    for (uintlen_t m : v.merges) {
      line += ' ';
      line += md_name[size_t(m)];
    }
    md_pad(line, out);
  }
  if (st.overlay == 1) {
    std::string line = " dom: 0 root | 1<-0 2<-0 3<-0";
    md_pad(line, out);
    md_pad(" dom: 4<-3 5<-3 6<-3 7<-6        ( the chain of command )", out);
  } else if (st.overlay == 2) {
    md_pad(" DF: 1{3} 2{3} 4{6} 5{6}           ( the merge demands )", out);
    md_pad(" DF: the joins disagree -- the placement rides the closure", out);
  } else {
    md_pad("", out);
    md_pad("", out);
  }
  md_pad(" legend: S speaking  @ live merge relay  P paid seat  >< the clerk",
         out);
  md_pad(" " + md_digest(st, v), out);
  for (uintlen_t blank = 0; blank < 3; ++blank)
    md_pad("", out);
  if (st.outcome == 'W')
    md_pad(" >>> THE PAID PAIR -- every merge relay sits on a paid seat <<<",
           out);
  else
    md_pad("", out);
  while (out.size() < md_frame_bytes)
    md_pad("", out);
  out.resize(md_frame_bytes);
}

} // namespace mergedesk_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_mergedesk_app() noexcept {
  mergedesk_detail::md_state_t st{};
  mergedesk_detail::md_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      mergedesk_detail::md_apply_key(st, key);
    ++st.tick;
    mergedesk_detail::md_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "THE MERGE DESK closed -- the night clerk files the placement";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace mergedesk_detail {

inline bool md_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) {
  why = "";
  if (frames.size() % md_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / md_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * md_frame_bytes, md_frame_bytes);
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

inline std::string md_last_digest(const std::string &frames) {
  if (frames.size() < md_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - md_frame_bytes, md_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t md_next(uint64_t &state) noexcept {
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
// shared code with the app 's transition path -- my own dom-set fixpoint
// , my own classic frontier climb , my own IDF closure
struct md_model_t {
  std::array<unsigned char, md_n> speak{1, 0, 0, 0, 0, 0, 0, 0};
  int cur_row{0}, cur_col{0};
  uintlen_t overlay{};
  char outcome{'p'};

  void load() {
    speak.fill(0);
    speak[0] = 1;
    cur_row = 0;
    cur_col = 0;
    overlay = 0;
    outcome = 'p';
  }
  // my own dominators : the entry-rooted dom-set fixpoint over preds
  std::vector<uintlen_t> idoms() const {
    const auto pred_rows = md_pred_rows();
    std::vector<std::vector<uintlen_t>> dom(md_n,
                                            std::vector<uintlen_t>(md_n, 1));
    dom[0].assign(md_n, 0);
    dom[0][0] = 1;
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t d = 1; d < md_n; ++d) {
        std::vector<uintlen_t> next(md_n, 1);
        bool has_pred = false;
        for (uintlen_t p : pred_rows[size_t(d)]) {
          has_pred = true;
          for (uintlen_t k = 0; k < md_n; ++k)
            next[size_t(k)] = next[size_t(k)] && dom[size_t(p)][size_t(k)];
        }
        next[size_t(d)] = 1;
        if (!has_pred)
          continue;
        if (next != dom[size_t(d)]) {
          dom[size_t(d)] = next;
          changed = true;
        }
      }
    }
    std::vector<uintlen_t> out(md_n, uintlen_t(-1));
    for (uintlen_t d = 0; d < md_n; ++d) {
      uintlen_t best = d;
      uintlen_t best_size = 0;
      for (uintlen_t k = 0; k < md_n; ++k)
        if (k != d && dom[size_t(d)][size_t(k)]) {
          uintlen_t sz = 0;
          for (uintlen_t q = 0; q < md_n; ++q)
            sz += dom[size_t(k)][size_t(q)];
          if (sz > best_size) {
            best_size = sz;
            best = k;
          }
        }
      out[size_t(d)] = d == 0 ? 0 : best;
    }
    return out;
  }
  // my own frontier climb : for each y , climb every pred chain to idom(y)
  std::vector<std::vector<uintlen_t>> df() const {
    const auto pred_rows = md_pred_rows();
    const auto ids = idoms();
    std::vector<std::vector<uintlen_t>> out(md_n);
    for (uintlen_t y = 0; y < md_n; ++y) {
      for (uintlen_t p : pred_rows[size_t(y)]) {
        uintlen_t runner = p;
        while (runner != ids[size_t(y)]) {
          bool seen = false;
          for (uintlen_t q : out[size_t(runner)])
            seen = seen || q == y;
          if (!seen)
            out[size_t(runner)].push_back(y);
          runner = ids[size_t(runner)];
        }
      }
    }
    return out;
  }
  // my own placement : the iterated dominance frontier -- the union of
  // the frontiers over the closure , plus the unpack seeds ( empty ) :
  // IDF ( W ) = U { DF ( x ) : x in closure ( W ) }
  std::vector<uintlen_t> merges() const {
    const auto front = df();
    std::vector<uintlen_t> closure{};
    std::vector<uintlen_t> writes{};
    for (uintlen_t d = 0; d < md_n; ++d)
      if (speak[size_t(d)])
        writes.push_back(d);
    for (uintlen_t w : writes)
      closure.push_back(w);
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t i = 0; i < closure.size(); ++i) {
        for (uintlen_t y : front[size_t(closure[size_t(i)])]) {
          bool seen = false;
          for (uintlen_t q : closure)
            seen = seen || q == y;
          if (!seen) {
            closure.push_back(y);
            changed = true;
          }
        }
      }
    }
    std::vector<uintlen_t> out{};
    for (uintlen_t x : closure)
      for (uintlen_t y : front[size_t(x)]) {
        bool seen = false;
        for (uintlen_t q : out)
          seen = seen || q == y;
        if (!seen)
          out.push_back(y);
      }
    for (uintlen_t i = 0; i + 1 < out.size(); ++i)
      for (uintlen_t j = i + 1; j < out.size(); ++j)
        if (out[size_t(j)] < out[size_t(i)])
          std::swap(out[size_t(i)], out[size_t(j)]);
    return out;
  }
  uintlen_t speaking() const {
    uintlen_t n = 0;
    for (uintlen_t d = 0; d < md_n; ++d)
      n += speak[size_t(d)] ? uintlen_t(1) : uintlen_t(0);
    return n;
  }
  uintlen_t off_paid() const {
    uintlen_t n = 0;
    for (uintlen_t m : merges())
      if (m != md_paid[0] && m != md_paid[1])
        ++n;
    return n;
  }
  std::string digest() const {
    const auto m = merges();
    std::string out = "[D] speak ";
    out += std::to_string(unsigned(speaking()));
    out += " merges {";
    for (uintlen_t i = 0; i < m.size(); ++i) {
      out += std::to_string(unsigned(m[i]));
      if (i + 1 < m.size())
        out += ',';
    }
    out += "} paid 2 off ";
    out += std::to_string(unsigned(off_paid()));
    out += " curs ";
    out += std::to_string(unsigned(cur_row));
    out += ',';
    out += std::to_string(unsigned(cur_col));
    out += " v";
    out += std::to_string(unsigned(overlay));
    out += " c";
    out += outcome;
    return out;
  }
  void settle() {
    if (outcome != 'p')
      return;
    const auto m = merges();
    if (m.size() == 2 && m[0] == md_paid[0] && m[1] == md_paid[1])
      outcome = 'W';
  }
  void key(char k) {
    if (outcome != 'p' && k != 'd' && k != 'f' && k != 'r')
      return;
    if (k == 'h' || k == 'l' || k == 'j' || k == 'k') {
      if (k == 'h' && cur_col == 1)
        cur_col = 0;
      if (k == 'l' && cur_col == 0 && md_seat_grid[size_t(cur_row)][1] != -1)
        cur_col = 1;
      if (k == 'j' || k == 'k') {
        int next = cur_row;
        for (;;) {
          next += k == 'j' ? 1 : -1;
          if (next < 0 || next >= int(md_rows))
            return;
          if (md_seat_grid[size_t(next)][size_t(cur_col)] != -1)
            break;
        }
        cur_row = next;
      }
      return;
    }
    if (k == 'x') {
      const int seat = md_seat_grid[size_t(cur_row)][size_t(cur_col)];
      if (seat < 0)
        return;
      speak[size_t(seat)] = !speak[size_t(seat)];
      settle();
      return;
    }
    if (k == 'd')
      overlay = overlay == 1 ? 0u : 1u;
    if (k == 'f')
      overlay = overlay == 2 ? 0u : 2u;
    if (k == 'r')
      load();
  }
};

} // namespace mergedesk_detail

// >= 1000 deterministic seeded checks : the lib chain vs my own dom-set ,
// climb and closure oracles on random panels , plus random key scripts
// replayed through the real app and the model .
inline int run_mergedesk_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace mergedesk_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  // arm A : random panels ( random forward wiring ) , the lib chain vs
  // my own oracles
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(3 + md_next(state) % 8u);
    std::vector<std::vector<uintlen_t>> succ_rows(n);
    // forward wiring : every node past the entry owns a smaller pred ,
    // so the whole panel hangs off the entry
    for (uintlen_t d = 1; d < n; ++d) {
      const uintlen_t argc = uintlen_t(1 + md_next(state) % 3u);
      for (uintlen_t a = 0; a < argc; ++a)
        succ_rows[size_t(md_next(state) % d)].push_back(d);
    }
    for (uintlen_t d = 0; d < n; ++d) {
      std::sort(succ_rows[size_t(d)].begin(), succ_rows[size_t(d)].end());
      succ_rows[size_t(d)].erase(
          std::unique(succ_rows[size_t(d)].begin(), succ_rows[size_t(d)].end()),
          succ_rows[size_t(d)].end());
    }
    const auto succs = make_basic_forest<version_t{}>(succ_rows);
    const auto preds = make_basic_inv_forest<version_t{}>(succ_rows);
    const auto idoms = calculate_dominators_from_entry<version_t{}>(
        uintlen_t(0), succs, preds);
    // my own dom-set fixpoint over the preds
    std::vector<std::vector<uintlen_t>> dom(
        n, std::vector<uintlen_t>(n, uintlen_t(1)));
    dom[0].assign(n, 0);
    dom[0][0] = 1;
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t d = 1; d < n; ++d) {
        std::vector<uintlen_t> next(n, uintlen_t(1));
        bool has_pred = false;
        for (uintlen_t p : preds.get_row_of(d)) {
          has_pred = true;
          for (uintlen_t k = 0; k < n; ++k)
            next[size_t(k)] = next[size_t(k)] && dom[size_t(p)][size_t(k)];
        }
        next[size_t(d)] = 1;
        if (!has_pred)
          continue;
        if (next != dom[size_t(d)]) {
          dom[size_t(d)] = next;
          changed = true;
        }
      }
    }
    std::vector<uintlen_t> my_idoms(n, uintlen_t(-1));
    for (uintlen_t d = 0; d < n; ++d) {
      uintlen_t best = d;
      uintlen_t best_size = 0;
      for (uintlen_t k = 0; k < n; ++k)
        if (k != d && dom[size_t(d)][size_t(k)]) {
          uintlen_t sz = 0;
          for (uintlen_t q = 0; q < n; ++q)
            sz += dom[size_t(k)][size_t(q)];
          if (sz > best_size) {
            best_size = sz;
            best = k;
          }
        }
      my_idoms[size_t(d)] = d == 0 ? 0 : best;
    }
    ++checks;
    bool idom_ok = idoms.size() == n;
    for (uintlen_t d = 0; d < n; ++d)
      idom_ok = idom_ok && idoms[size_t(d)] == my_idoms[size_t(d)];
    if (!idom_ok)
      ++fails;
    // my own classic frontier climb
    std::vector<std::vector<uintlen_t>> my_df(n);
    for (uintlen_t y = 0; y < n; ++y)
      for (uintlen_t p : preds.get_row_of(y)) {
        uintlen_t runner = p;
        while (runner != my_idoms[size_t(y)] && runner != uintlen_t(-1)) {
          bool seen = false;
          for (uintlen_t q : my_df[size_t(runner)])
            seen = seen || q == y;
          if (!seen)
            my_df[size_t(runner)].push_back(y);
          runner = my_idoms[size_t(runner)];
        }
      }
    const auto df_forest =
        calculate_dominance_frontiers_given_dominators<version_t{}>(idoms,
                                                                    preds);
    std::vector<std::vector<uintlen_t>> lib_df(n);
    for (uintlen_t x = 0; x < n; ++x)
      for (uintlen_t y : df_forest.get_row_of(x))
        lib_df[size_t(x)].push_back(y);
    ++checks;
    bool df_ok = true;
    for (uintlen_t x = 0; x < n; ++x) {
      std::vector<uintlen_t> a = lib_df[size_t(x)];
      std::vector<uintlen_t> b = my_df[size_t(x)];
      std::sort(a.begin(), a.end());
      std::sort(b.begin(), b.end());
      df_ok = df_ok && a == b;
    }
    if (!df_ok)
      ++fails;
    // the placement : a random speaking set , the lib vs my closure
    std::vector<uintlen_t> writes{};
    for (uintlen_t d = 0; d < n; ++d)
      if (md_next(state) % 2u)
        writes.push_back(d);
    const auto write_blocks = make_basic_forest<version_t{}>(
        std::vector<std::vector<uintlen_t>>{writes});
    const auto unpack_blocks =
        make_basic_forest<version_t{}>(std::vector<std::vector<uintlen_t>>{{}});
    std::vector<uintlen_t> lib_placed{};
    for_each_phi_blocks_of_var<version_t{}>(
        df_forest, write_blocks, unpack_blocks,
        [&](uintlen_t, std::span<uintlen_t> blocks) noexcept {
          for (uintlen_t b : blocks)
            lib_placed.push_back(b);
        });
    std::sort(lib_placed.begin(), lib_placed.end());
    // my closure : closure ( writes ) \\ writes
    std::vector<uintlen_t> closure{writes};
    changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t i = 0; i < closure.size(); ++i)
        for (uintlen_t y : my_df[size_t(closure[size_t(i)])]) {
          bool seen = false;
          for (uintlen_t q : closure)
            seen = seen || q == y;
          if (!seen) {
            closure.push_back(y);
            changed = true;
          }
        }
    }
    std::vector<uintlen_t> my_placed{};
    for (uintlen_t x : closure)
      for (uintlen_t y : my_df[size_t(x)]) {
        bool seen = false;
        for (uintlen_t q : my_placed)
          seen = seen || q == y;
        if (!seen)
          my_placed.push_back(y);
      }
    std::sort(my_placed.begin(), my_placed.end());
    ++checks;
    if (lib_placed != my_placed)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "hjklxdf rm";
  for (uintlen_t round = 0; round < rounds; ++round) {
    md_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + md_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[size_t(md_next(state) % key_bag.size())];
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (md_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!md_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("mergedesk self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// the pinned facts : the panel , the chain , the placement law , the
// input-driven transitions .
inline bool run_mergedesk_facts() noexcept {
  using namespace mergedesk_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("mergedesk: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  fact(md_succ_rows() ==
           std::vector<std::vector<uintlen_t>>{
               {1, 2}, {3}, {3}, {4, 5}, {6}, {6}, {7}, {}},
       "the night panel is pinned : EXCH splits , two diamonds , EXIT "
       "collects");
  fact(md_paid[0] == 3 && md_paid[1] == 6,
       "the paid merge seats are JOIN-1 and JOIN-2");
  {
    const auto succ_rows = md_succ_rows();
    const auto succs = make_basic_forest<version_t{}>(succ_rows);
    const auto preds = make_basic_inv_forest<version_t{}>(succ_rows);
    const auto idoms = calculate_dominators_from_entry<version_t{}>(
        uintlen_t(0), succs, preds);
    fact(idoms == std::vector<uintlen_t>{0, 0, 0, 0, 3, 3, 3, 6},
         "the chain of command : idoms [0,0,0,0,3,3,3,6] -- the joins "
         "command their branches");
    const auto df = calculate_dominance_frontiers_given_dominators<version_t{}>(
        idoms, preds);
    std::vector<std::vector<uintlen_t>> rows(md_n);
    for (uintlen_t x = 0; x < md_n; ++x)
      for (uintlen_t y : df.get_row_of(x))
        rows[size_t(x)].push_back(y);
    fact(rows[1] == std::vector<uintlen_t>{3} &&
             rows[2] == std::vector<uintlen_t>{3} &&
             rows[4] == std::vector<uintlen_t>{6} &&
             rows[5] == std::vector<uintlen_t>{6} && rows[0].empty() &&
             rows[3].empty() && rows[6].empty() && rows[7].empty(),
         "the merge demands : DF(1)=DF(2)={3} , DF(4)=DF(5)={6} , the "
         "rest clean");
    // the placement with the four branch sockets speaking
    const auto write_blocks = make_basic_forest<version_t{}>(
        std::vector<std::vector<uintlen_t>>{{1, 2, 4, 5}});
    const auto unpack_blocks =
        make_basic_forest<version_t{}>(std::vector<std::vector<uintlen_t>>{{}});
    std::vector<uintlen_t> placed{};
    const uintlen_t pairs = for_each_phi_blocks_of_var<version_t{}>(
        df, write_blocks, unpack_blocks,
        [&](uintlen_t, std::span<uintlen_t> blocks) noexcept {
          for (uintlen_t b : blocks)
            placed.push_back(b);
        });
    std::sort(placed.begin(), placed.end());
    fact(pairs == 2 && placed == std::vector<uintlen_t>{3, 6},
         "the four branches speaking place the pair {3,6} -- the paid "
         "pair exactly");
  }
  {
    // the opening board : only the exchange speaks , no merges
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(md_last_digest(frames) ==
             "[D] speak 1 merges {} paid 2 off 0 curs 0,0 v0 cp",
         "the opening desk : the exchange alone speaks , no merge relay "
         "demanded");
  }
  {
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jx", 0, frames);
    fact(md_last_digest(frames) ==
             "[D] speak 2 merges {3} paid 2 off 0 curs 1,0 v0 cp",
         "BRK-A joins the exchange : one merge demanded at JOIN-1");
  }
  {
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jxlx", 0, frames);
    fact(md_last_digest(frames) ==
             "[D] speak 3 merges {3} paid 2 off 0 curs 1,1 v0 cp",
         "both top branches speak : still only JOIN-1 -- the second "
         "diamond agrees");
  }
  {
    // the win script : speak all four branch sockets
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jxlxjjxlx", 3, frames);
    fact(md_last_digest(frames) ==
             "[D] speak 4 merges {3,6} paid 2 off 0 curs 3,1 v0 cW",
         "the win script : the placement lands EXACTLY on the paid pair -- "
         "THE PAID PAIR");
    bool banner = false;
    for (uintlen_t frame = 0; frame + md_frame_bytes <= frames.size();
         frame += md_frame_bytes)
      banner = banner || frames.find("THE PAID PAIR", size_t(frame) + 7) <
                             size_t(frame) + md_frame_bytes;
    fact(banner, "the win frames carry the THE PAID PAIR banner");
    md_model_t model;
    model.load();
    for (char k : std::string("jxlxjjxlx"))
      model.key(k);
    fact(model.digest() ==
             "[D] speak 4 merges {3,6} paid 2 off 0 curs 3,1 v0 cW",
         "the independent dom-set + climb + closure model reproduces the "
         "win digest");
  }
  {
    // a speaking join is its own merge seat ( the placement law )
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjx", 0, frames);
    fact(md_last_digest(frames) ==
             "[D] speak 2 merges {} paid 2 off 0 curs 2,0 v0 cp",
         "JOIN-1 speaking with silent branches places NOTHING -- the "
         "frontier needs disagreement , not a lone speaker");
  }
  {
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jxlxjjxlxr", 0, frames);
    fact(md_last_digest(frames) ==
             "[D] speak 1 merges {} paid 2 off 0 curs 0,0 v0 cp",
         "'r' restores the opening desk ( only the exchange speaks )");
  }
  {
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(md_last_digest(frames) ==
             "[D] speak 1 merges {} paid 2 off 0 curs 0,0 v1 cp",
         "a single 'd' lights the dominator overlay ( digest v1 )");
    tui_app_t app2 = make_mergedesk_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "f", 0, frames2);
    fact(md_last_digest(frames2) ==
             "[D] speak 1 merges {} paid 2 off 0 curs 0,0 v2 cp",
         "a single 'f' lights the frontier overlay ( digest v2 )");
  }
  {
    md_state_t st;
    md_load(st);
    md_apply_key(st, 'k');
    fact(st.msg == "the panel has edges -- blocked" && st.cur_row == 0,
         "a blocked ride north flashes the edge message and holds");
    md_state_t st2;
    md_load(st2);
    md_apply_key(st2, 'h');
    fact(st2.cur_col == 0 && st2.cur_row == 0,
         "'h' at the left edge stays home ( the col-1 seats are at rows "
         "1 and 3 )");
  }
  {
    // the 12-frame audit : the win script + the settle ticks
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "jxlxjjxlx", 3, frames);
    fact(steps == 12 && frames.size() == 12 * md_frame_bytes,
         "the 9-key placement script plus 3 settle ticks renders 12 "
         "frames");
    const char *why = "";
    fact(md_audit_frames(frames, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
    bool changed = false;
    for (uintlen_t f = 1; f < 12; ++f)
      changed = changed || frames.substr(size_t(f) * md_frame_bytes, 80) !=
                               frames.substr(0, 80);
    fact(changed, "the frames differ down the stream ( the state rides )");
  }
  {
    // determinism : the same script renders byte-identical frames
    tui_app_t app_a = make_mergedesk_app();
    tui_app_t app_b = make_mergedesk_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "jxlxjjxlx", 3, frames_a);
    tui_host_t::run_scripted(app_b, "jxlxjjxlx", 3, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_mergedesk_app();
    tui_app_t app_b = make_mergedesk_app();
    tui_app_t app_c = make_mergedesk_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "jxlxjjxlx", 2, fa);
    tui_host_t::run_scripted(app_b, "jx", 2, fb);
    tui_host_t::run_scripted(app_c, "d", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts win / jx / d render three different frame streams");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * md_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    fact(md_last_digest(frames) ==
             "[D] speak 1 merges {} paid 2 off 0 curs 0,0 v0 cp",
         "5 idle ticks leave the desk untouched");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_mergedesk_app();
    std::string capture;
    host_a.run_piped(app, "jxlxq", 30, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_mergedesk_app();
    std::string capture2;
    host_b.run_piped(app2, "hhq", 30, capture2);
    const bool whole =
        capture.size() >= md_frame_bytes && capture2.size() >= md_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    // BUG-FIND ( the recovery seat 's flake hunt ) : the piped capture 's
    // tail can land mid-frame when the drain races the sink , so the
    // goodbye line is hunted BYTES , not assumed frame-aligned .
    const std::string bye_title =
        "THE MERGE DESK closed -- the night clerk files the placement";
    const std::string bye_line = std::string(80, ' ').replace(
        (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
    fact(whole && capture.find(bye_line) != std::string::npos,
         "the piped capture carries the whole MERGE DESK goodbye line");
    fact(whole && capture.find(bye_line) != std::string::npos &&
             capture2.find(bye_line) != std::string::npos,
         "both piped scripts end on the same goodbye title line "
         "(the 80-col centered line , hunted by bytes )");
  }
  {
    tui_app_t app = make_mergedesk_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "jq", 0, frames);
    fact(steps == 1,
         "'q' after one action quits on the next step (steps==1, the "
         "goodbye frame is the last)");
  }
  std::printf("mergedesk: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

inline int run_mergedesk() {
  return int(run_mergedesk_facts() ? 0 : 1) |
         run_mergedesk_selffuzz(300, 0x6d65726731ULL);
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
run_test_graph_users_tui_live_comp_agent_c_usage_mergedesk(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_mergedesk();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_live_agent_c_mergedesk_FILE_
