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
SOFTWARE.*/
// usage_liegelord.hpp -- GROUP C / buddy 1 , game 1 : LIEGELORD , the oath
// ledger . eight castles , one capital , twelve candidate roads ; EVERY
// step re-runs calculate_dominators_from_entry ( dom_dominators.hpp )
// over the live CSR -- the liege = the immediate dominator . hl a g r q .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_usage_liegelord_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_usage_liegelord_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace liegelord_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t lg_nodes = 8;     // 0 = A the capital .. 7 = H
inline constexpr uintlen_t lg_cand_n = 12;   // the twelve candidate roads
inline constexpr uintlen_t lg_budget = 9;    // the ledger holds nine roads
inline constexpr uintlen_t lg_move_cap = 24; // the winter deadline
inline constexpr uintlen_t lg_none = uintlen_t(-1),
                           lg_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uint32_t lg_open_mask = 0x53u; // the dawn roads 0 , 1 , 4 , 6
inline constexpr uintlen_t lg_arc_u[lg_cand_n] = {0, 0, 0, 0, 1, 2,
                                                  2, 3, 3, 4, 1, 4};
inline constexpr uintlen_t lg_arc_v[lg_cand_n] = {1, 2, 3, 4, 5, 5,
                                                  6, 6, 7, 7, 2, 3};
inline constexpr uintlen_t lg_seat_col[lg_nodes] = {39, 10, 26, 50,
                                                    66, 18, 38, 58};
inline constexpr uintlen_t lg_seat_row[lg_nodes] = {0, 1, 1, 1, 1, 2, 2, 2};
inline constexpr char lg_name[lg_nodes] = {'A', 'B', 'C', 'D',
                                           'E', 'F', 'G', 'H'};

inline uintlen_t lg_built_n(uint32_t mask) noexcept {
  uintlen_t n{};
  for (uintlen_t r{}; r < lg_cand_n; ++r)
    n += uintlen_t((mask >> r) & 1u);
  return n;
}
inline std::vector<std::vector<uintlen_t>> lg_rows_of(uint32_t mask) noexcept {
  std::vector<std::vector<uintlen_t>> rows(lg_nodes);
  for (uintlen_t r{}; r < lg_cand_n; ++r)
    if ((mask >> r) & 1u)
      rows[size_t(lg_arc_u[r])].push_back(lg_arc_v[r]);
  return rows;
}
// THE LIVE KERNEL : the fresh LT dominators over the live CSR .
inline std::vector<uintlen_t> lg_idoms_of(uint32_t mask) noexcept {
  auto edges = make_basic_forest<version_t{}>(lg_rows_of(mask));
  auto preds = edges.make_inv();
  return calculate_dominators_from_entry<version_t{}>(uintlen_t(0), edges,
                                                      preds);
}
inline void lg_stats(const std::vector<uintlen_t> &id, uintlen_t &realm,
                     uintlen_t &oaths, uintlen_t &depth) noexcept {
  realm = oaths = depth = 0;
  for (uintlen_t v{}; v < lg_nodes; ++v) {
    if (id[size_t(v)] == lg_none)
      continue;
    ++realm;
    if (v && id[size_t(v)] == 0)
      ++oaths;
    uintlen_t u = v, d{};
    while (id[size_t(u)] != u && d <= lg_nodes) {
      u = id[size_t(u)];
      ++d;
    }
    if (d > depth)
      depth = d;
  }
}
inline char lg_outcome_of(uintlen_t realm, uintlen_t oaths,
                          uintlen_t moves) noexcept {
  if (realm == lg_nodes && oaths >= 5)
    return 'W';
  return moves > lg_move_cap ? 'L' : 'p';
}
inline std::string lg_digest_text(uintlen_t cursor, uintlen_t built,
                                  uintlen_t realm, uintlen_t oaths,
                                  uintlen_t depth, uintlen_t moves,
                                  char oc) noexcept {
  return "[D] c" + std::to_string(unsigned(cursor)) + " n" +
         std::to_string(unsigned(built)) + " k" +
         std::to_string(unsigned(lg_budget - built)) + " R" +
         std::to_string(unsigned(realm)) + " o" +
         std::to_string(unsigned(oaths)) + " d" +
         std::to_string(unsigned(depth)) + " v" +
         std::to_string(unsigned(moves)) + " x" + std::string(1, oc);
}
struct lg_state_t {
  uintlen_t cursor{}, moves{}, tick{};
  uint32_t mask{lg_open_mask};
  bool pane{false}, quit{false};
  std::string msg{"swear the realm -- five direct oaths"};
  char outcome() const noexcept {
    uintlen_t realm{}, oaths{}, depth{};
    lg_stats(lg_idoms_of(mask), realm, oaths, depth);
    return lg_outcome_of(realm, oaths, moves);
  }
};
inline void lg_load(lg_state_t &st) noexcept {
  st.cursor = st.moves = st.tick = 0;
  st.mask = lg_open_mask;
  st.pane = st.quit = false;
}
inline void lg_apply_key(lg_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'l':
    st.cursor = (st.cursor + (key == 'l' ? 1 : lg_cand_n - 1)) % lg_cand_n;
    return;
  case 'a': {
    if (st.outcome() != 'p') {
      st.msg = "the realm is settled -- 'r' resets";
      return;
    }
    const uint32_t bit = uint32_t(1u << st.cursor);
    if (st.mask & bit) {
      st.mask &= ~bit;
      ++st.moves;
      st.msg = "razed";
    } else if (lg_built_n(st.mask) < lg_budget) {
      st.mask |= bit;
      ++st.moves;
      st.msg = "built";
    } else
      st.msg = "the ledger is full -- raze a road first";
    return;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg = "the pane flips";
    return;
  case 'r':
    lg_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = (key == '.' || key == ' ')
                 ? "the court waits"
                 : std::string("the key '") + key +
                       "' is not in the ledger -- try hl a g r q";
  }
}
inline void lg_pad(std::string &out, std::string text) noexcept {
  for (char &c : text)
    if (c < 32 || c > 126)
      c = '.';
  if (text.size() > 80)
    text.resize(80);
  text.append(80 - text.size(), ' ');
  out += text;
  out += '\n';
}
inline void lg_render(const lg_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::vector<uintlen_t> id = lg_idoms_of(st.mask); // THE FRESH KERNEL
  uintlen_t realm{}, oaths{}, depth{};
  lg_stats(id, realm, oaths, depth);
  const uintlen_t built = lg_built_n(st.mask);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string t = "LIEGELORD -- the oath ledger ";
  t += pulse[st.tick % 4];
  lg_pad(out, std::string(80, ' ').replace((80 - t.size()) / 2, t.size(), t));
  lg_pad(out, " keys: h/l=road cursor a=build/raze g=idom pane r=reset q=quit  "
              "[X]=sworn (X)=unsworn");
  lg_pad(out, "");
  for (uintlen_t row{}; row < 3; ++row) { // the realm , one line per bank
    std::string line(80, ' ');
    for (uintlen_t v{}; v < lg_nodes; ++v) {
      if (lg_seat_row[v] != row)
        continue;
      const uintlen_t col = lg_seat_col[v];
      line[col - 1] = id[size_t(v)] != lg_none ? '[' : '(';
      line[col] = lg_name[v];
      line[col + 1] = id[size_t(v)] != lg_none ? ']' : ')';
    }
    lg_pad(out, line);
  }
  lg_pad(out, "");
  for (uintlen_t row{}; row < 6; ++row) { // the road ledger , two columns
    std::string line;
    for (uintlen_t col{}; col < 2; ++col) {
      const uintlen_t r = row + col * 6;
      line += (col ? "   " : " ") + std::string(st.cursor == r ? "*" : " ") +
              char('a' + r) + ' ' + lg_name[lg_arc_u[r]] + '>' +
              lg_name[lg_arc_v[r]] + ((st.mask >> r) & 1u ? " BUILT" : " ----");
    }
    lg_pad(out, line);
  }
  lg_pad(out, "");
  lg_pad(out, " roads " + std::to_string(unsigned(built)) + "/" +
                  std::to_string(unsigned(lg_budget)) + " free " +
                  std::to_string(unsigned(lg_budget - built)) + " | realm " +
                  std::to_string(unsigned(realm)) + "/8 | oaths " +
                  std::to_string(unsigned(oaths)) + " | depth " +
                  std::to_string(unsigned(depth)) + " | moves " +
                  std::to_string(unsigned(st.moves)) + "/" +
                  std::to_string(unsigned(lg_move_cap)) + " | cursor " +
                  std::string(1, char('a' + st.cursor)) + " " +
                  lg_name[lg_arc_u[st.cursor]] + ">" +
                  lg_name[lg_arc_v[st.cursor]]);
  lg_pad(out, "");
  if (st.pane) {
    std::string q = " pane idoms:";
    for (uintlen_t v{}; v < lg_nodes; ++v)
      q += std::string(" ") + lg_name[v] + ':' +
           (id[size_t(v)] == lg_none ? std::string("-")
                                     : std::string(1, lg_name[id[size_t(v)]]));
    lg_pad(out, q);
    lg_pad(
        out,
        " the kernel: calculate_dominators_from_entry ( dom_dominators.hpp )");
  } else
    lg_pad(out, " law: the liege is the last lord every capital road must "
                "cross -- the idom .");
  const char oc = st.outcome();
  if (oc == 'W')
    lg_pad(out,
           " THE REALM IS SWORN -- every castle holds the capital 's peace");
  else if (oc == 'L')
    lg_pad(out,
           " THE WINTER CAME -- the ledger closed unfinished , 'r' resets");
  else
    lg_pad(out, " note: " + st.msg);
  lg_pad(out, lg_digest_text(st.cursor, built, realm, oaths, depth, st.moves,
                             st.outcome()));
  while (out.size() < lg_frame_bytes)
    lg_pad(out, "");
  out.resize(lg_frame_bytes);
}
inline bool lg_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % lg_frame_bytes != 0) {
    why = "not whole 1951-byte frames";
    return false;
  }
  if (frames.size() / lg_frame_bytes != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame{}; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(frame * lg_frame_bytes, lg_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu || (byte < 0x20u && byte != uintlen_t('\n'))) {
        why = "a stray control byte";
        return false;
      }
    }
    for (uintlen_t row{}; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}
inline std::string lg_last_digest(const std::string &frames) noexcept {
  if (frames.size() < lg_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - lg_frame_bytes, lg_frame_bytes);
  const uintlen_t hit = last.find(
      "\n[D] "); // line-start : the map 's [D] castle bracket is mid-row
  if (hit == std::string::npos)
    return "";
  const uintlen_t end =
      last.find('\n', hit + 1); // the digest line spans [ hit+1 , end )
  std::string out = last.substr(
      hit + 1, end == std::string::npos ? std::string::npos : end - hit - 1);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t lg_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the dominator DEFINITION , brute force -- u
// dominates v iff cutting u strands v ; the idom is the chain bottom .
struct lg_model_t {
  static bool m_reach(const std::vector<std::vector<uintlen_t>> &rows,
                      uintlen_t entry, uintlen_t target,
                      uintlen_t cut) noexcept {
    if (target == cut || entry == cut)
      return false;
    std::vector<char> seen(rows.size(), 0);
    std::vector<uintlen_t> q{entry};
    seen[size_t(entry)] = 1;
    while (!q.empty()) {
      const uintlen_t u = q.back();
      q.pop_back();
      if (u == target)
        return true;
      for (uintlen_t w : rows[size_t(u)])
        if (w < rows.size() && w != cut && !seen[size_t(w)]) {
          seen[size_t(w)] = 1;
          q.push_back(w);
        }
    }
    return false;
  }
  static std::vector<uintlen_t>
  m_idoms(const std::vector<std::vector<uintlen_t>> &rows,
          uintlen_t entry) noexcept {
    const uintlen_t n = uintlen_t(rows.size());
    std::vector<uintlen_t> id(n, lg_none);
    if (!n)
      return id;
    id[size_t(entry)] = entry;
    for (uintlen_t v{}; v < n; ++v) {
      if (v == entry || !m_reach(rows, entry, v, n))
        continue;
      std::vector<uintlen_t> sdom;
      for (uintlen_t u{}; u < n; ++u)
        if (u != v && u != entry && m_reach(rows, entry, u, n) &&
            !m_reach(rows, entry, v, u))
          sdom.push_back(u);
      uintlen_t best = entry;
      for (uintlen_t u : sdom) { // the idom : the dom every other strands
        bool bottom = true;
        for (uintlen_t w : sdom)
          bottom = bottom && (w == u || !m_reach(rows, entry, u, w));
        if (bottom) {
          best = u;
          break;
        }
      }
      id[size_t(v)] = best;
    }
    return id;
  }
};
// the game-side model : the same rules , its own definition-borne answers .
struct lg_game_model_t {
  uintlen_t cursor{}, moves{};
  uint32_t mask{lg_open_mask};
  char outcome() const noexcept {
    uintlen_t realm{}, oaths{}, depth{};
    lg_stats(lg_model_t::m_idoms(lg_rows_of(mask), uintlen_t(0)), realm, oaths,
             depth);
    return lg_outcome_of(realm, oaths, moves);
  }
  void step(char k) noexcept {
    if (k == 'h')
      cursor = (cursor + lg_cand_n - 1) % lg_cand_n;
    else if (k == 'l')
      cursor = (cursor + 1) % lg_cand_n;
    else if (k == 'a') {
      if (outcome() == 'p') {
        const uint32_t bit = uint32_t(1u << cursor);
        if (mask & bit) {
          mask &= ~bit;
          ++moves;
        } else if (lg_built_n(mask) < lg_budget) {
          mask |= bit;
          ++moves;
        }
      }
    } else if (k == 'r') {
      cursor = 0;
      mask = lg_open_mask;
      moves = 0;
    }
  }
  std::string digest() const noexcept {
    uintlen_t realm{}, oaths{}, depth{};
    lg_stats(lg_model_t::m_idoms(lg_rows_of(mask), uintlen_t(0)), realm, oaths,
             depth);
    return lg_digest_text(cursor, lg_built_n(mask), realm, oaths, depth, moves,
                          outcome());
  }
};
} // namespace liegelord_detail

inline tui_app_t make_liegelord_app() noexcept {
  liegelord_detail::lg_state_t st{};
  liegelord_detail::lg_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      liegelord_detail::lg_apply_key(st, key);
    ++st.tick;
    liegelord_detail::lg_render(st, io);
    if (st.quit) {
      const std::string bye = "LIEGELORD closed -- the court rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace liegelord_detail {
inline void lg_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("liegelord: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
}
inline int run_liegelord_facts() noexcept {
  using namespace liegelord_detail;
  int total = 0, failed = 0;
  tui_app_t app = make_liegelord_app();
  std::string frames;
  lg_fact(lg_idoms_of(0x53u) == std::vector<uintlen_t>(
                                    {0, 0, 0, lg_none, lg_none, 1, 2, lg_none}),
          "the dawn idoms : B:A C:A F:B G:C , D E H unsworn ( -1 )", total,
          failed);
  lg_fact(lg_idoms_of(0x73u) == std::vector<uintlen_t>(
                                    {0, 0, 0, lg_none, lg_none, 0, 2, lg_none}),
          "THE CONVERGENCE : road f ( C>F ) built , F 's paths via B and C "
          "meet -- F oaths DIRECT to A",
          total, failed);
  app = make_liegelord_app(); // the 12-key win : build roads c , d , f , i
  tui_host_t::run_scripted(app, "llalallallla", 0, frames);
  lg_fact(lg_last_digest(frames) == "[D] c8 n8 k1 R8 o5 d2 v4 xW" &&
              frames.find("THE REALM IS SWORN") != std::string::npos,
          "the 12-key win : realm 8 , five direct oaths , the banner rides",
          total, failed);
  app =
      make_liegelord_app(); // the full ledger : nine roads , the refused tenth
  tui_host_t::run_scripted(app, "llalallallalalla", 0, frames);
  lg_fact(
      lg_last_digest(frames) == "[D] c10 n9 k0 R8 o6 d2 v5 xW",
      "the 16-key ledger : nine roads , the tenth 'a' refused ( won already )",
      total, failed);
  app = make_liegelord_app(); // the pane : the kernel 's own name , no ledger
                              // state
  tui_host_t::run_scripted(app, "g", 0, frames);
  const std::string last =
      frames.substr(frames.size() - lg_frame_bytes, lg_frame_bytes);
  lg_fact(last.find("pane idoms:") != std::string::npos &&
              last.find("calculate_dominators_from_entry") !=
                  std::string::npos &&
              lg_last_digest(frames) == "[D] c0 n4 k5 R5 o2 d2 v0 xp",
          "a single 'g' lifts the idom pane ( the kernel 's own name )", total,
          failed);
  tui_app_t app_a = make_liegelord_app(),
            app_b = make_liegelord_app(); // determinism
  std::string fa, fb;
  tui_host_t::run_scripted(app_a, "llagar", 0, fa);
  tui_host_t::run_scripted(app_b, "llagar", 0, fb);
  lg_fact(fa == fb, "the same script twice renders byte-identical streams",
          total, failed);
  const char *why = ""; // THE 10-KEY FRAME AUDIT
  app = make_liegelord_app();
  tui_host_t::run_scripted(app, "llahllahll", 2, frames);
  lg_fact(lg_audit_frames(frames, 12, why),
          "THE 10-KEY FRAME AUDIT : 12 clean frames ( 24x80 )", total, failed);
  app = make_liegelord_app(); // THE GROUP_B LESSON : the quit returns BEFORE
                              // the append
  lg_fact(tui_host_t::run_scripted(app, "q", 0, frames) == 0 && frames.empty(),
          "the fresh-app lone 'q' : 0 steps , an EMPTY stream ( goodbye rides "
          "run_piped only )",
          total, failed);
  app = make_liegelord_app();
  lg_fact(tui_host_t::run_scripted(app, "lq", 0, frames) == 1 &&
              frames.size() == lg_frame_bytes,
          "'lq' scripted : the 'l' frame lands , the 'q' frame is dropped",
          total, failed);
  tui_host_t host;
  app = make_liegelord_app();
  std::string capture;
  host.run_piped(app, "lq", 30, capture);
  lg_fact(capture.find("LIEGELORD closed") != std::string::npos &&
              capture.size() >= lg_frame_bytes,
          "the piped capture ends in the whole LIEGELORD goodbye frame", total,
          failed);
  std::printf("liegelord facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 checks vs the independent model : A the realm masks , A2 the junk
// probe , B scripts .
inline int run_liegelord_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace liegelord_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 600;
  for (uintlen_t round{}; round < rounds; ++round) { // A : the realm masks
    const uint32_t mask = uint32_t(lg_next(state) & 0xFFFu);
    ++checks;
    if (lg_idoms_of(mask) !=
        lg_model_t::m_idoms(lg_rows_of(mask), uintlen_t(0)))
      ++fails;
  }
  { // A2 : the kernel 's documented junk tolerance ( junk ids skipped )
    const uintlen_t j = uintlen_t(-1);
    std::vector<std::vector<uintlen_t>> srows{{1, 2, 9}, {5, j}, {6}, {},
                                              {},        {},     {},  {}};
    // the junk seat 's REAL edges stay consistent with srows ( node 5 's
    // pred is 1 , not 0 -- the kernel honors the preds forest it is
    // given , so a mismatched pair would test nothing about the junk ) .
    std::vector<std::vector<uintlen_t>> prows{{}, {0}, {0}, {9},
                                              {}, {1}, {2}, {j}};
    auto ef = make_basic_forest<version_t{}>(srows),
         pf = make_basic_forest<version_t{}>(prows);
    std::vector<uintlen_t> ret;
    calculate_dominators_from_entry<version_t{}>(ret, uintlen_t(0), ef, pf);
    ++checks;
    if (ret != lg_model_t::m_idoms(lg_rows_of(0x53u), uintlen_t(0)) ||
        ret.size() != lg_nodes)
      ++fails;
  }
  const std::string key_bag = "hlagr."; // no 'q' : the audit count stays sane
  for (uintlen_t round{}; round < 400; ++round) { // B : scripts vs the model
    lg_game_model_t model;
    std::string script;
    for (uintlen_t idx{}, len = uintlen_t(6 + lg_next(state) % 25); idx < len;
         ++idx)
      script += key_bag[size_t(lg_next(state) % key_bag.size())];
    tui_app_t app = make_liegelord_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    ++checks;
    if (lg_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!lg_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("liegelord self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace liegelord_detail
inline int run_liegelord() noexcept {
  return liegelord_detail::run_liegelord_facts() |
         liegelord_detail::run_liegelord_selffuzz(600, 0x6c696567656c6f72ULL);
}
} // namespace mjz::graph_ns::test_ns
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_c_usage_liegelord(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return liegelord_detail::run_liegelord_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_usage_liegelord_FILE_
