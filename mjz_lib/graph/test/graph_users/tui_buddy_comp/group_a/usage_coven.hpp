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
// usage_coven.hpp -- group_a / b2 : COVEN , the canal city 's secret
// society . each night marks three quarters + the inquisitor 's quarter ;
// carve/collapse the one-way alleys until the marked three share ONE body
// while the inquisitor sits outside it , then 'b' tolls the bell -- the FRESH
// with_index partition re-bodies the city EVERY step . five nights wins .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_coven_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_coven_FILE_
#include "../../../../scc_components.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace coven_detail {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr uintlen_t cvn_nodes = 10;
inline constexpr uintlen_t cvn_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t cvn_veils = 6;
inline constexpr uintlen_t cvn_nights = 5;
// the opening city ( rings 2-3-4-5 + 6-7-8-9 , spine 0->1->2 , bridge 3->7 ) +
// the night schedule .
inline constexpr uintlen_t cvn_of[12] = {0, 1, 2, 3, 4, 5, 0, 6, 7, 8, 9, 3};
inline constexpr uintlen_t cvn_ot[12] = {1, 2, 3, 4, 5, 2, 6, 7, 8, 9, 6, 7};
inline constexpr uintlen_t cvn_mc[cvn_nights * 3] = {0, 2, 6, 4, 8, 1, 3, 5,
                                                     9, 7, 2, 4, 1, 8, 5};
inline constexpr uintlen_t cvn_mi[cvn_nights] = {1, 9, 0, 6, 3};

// THE LIVE KERNEL : the fresh with_index partition over the live alleys .
struct cvn_answer_t {
  uintlen_t alleys{}, bodies{}, spread{}, night{};
  bool apart{};
  std::vector<uintlen_t> id{};
};

inline cvn_answer_t cvn_consult(const bool (&alleys)[cvn_nodes][cvn_nodes],
                                uintlen_t nights) noexcept {
  std::vector<std::vector<uintlen_t>> rows(cvn_nodes);
  cvn_answer_t a{};
  for (uintlen_t x{}; x < cvn_nodes; ++x)
    for (uintlen_t y{}; y < cvn_nodes; ++y)
      if (alleys[x][y]) {
        rows[size_t(x)].push_back(y);
        a.alleys++;
      }
  const auto pr = calculate_strongly_connected_components_with_index(
      make_basic_forest<version_t{}>(rows));
  a.id = pr.second;
  a.bodies = pr.first.node_count();
  const uintlen_t ni = a.night = nights % cvn_nights;
  const uintlen_t c0 = cvn_mc[ni * 3], c1 = cvn_mc[ni * 3 + 1],
                  c2 = cvn_mc[ni * 3 + 2];
  const bool e01 = a.id[c0] == a.id[c1], e02 = a.id[c0] == a.id[c2],
             e12 = a.id[c1] == a.id[c2];
  a.spread = (e01 && e02) ? 1 : ((e01 || e02 || e12) ? 2 : 3);
  const uintlen_t iq = cvn_mi[ni];
  a.apart =
      a.id[iq] != a.id[c0] && a.id[iq] != a.id[c1] && a.id[iq] != a.id[c2];
  return a;
}

inline void cvn_open_alleys(bool (&alleys)[cvn_nodes][cvn_nodes]) noexcept {
  for (auto &row : alleys)
    for (auto &a : row)
      a = false;
  for (uintlen_t e{}; e < 12; ++e)
    alleys[cvn_of[e]][cvn_ot[e]] = true;
}

struct cvn_state_t {
  uintlen_t near_{}, far_{}, nights{}, doubts{}, veils{cvn_veils}, tick{};
  bool pane{}, quit{};
  bool alleys[cvn_nodes][cvn_nodes]{};
  std::string msg{"the coven waits -- shape the city before the bell"};
  char outcome() const noexcept {
    return nights >= cvn_nights ? 'W' : (doubts >= 3 ? 'L' : 'p');
  }
};

inline void cvn_apply_key(cvn_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
  case 'l':
    st.near_ = (st.near_ + (key == 'l' ? 1 : cvn_nodes - 1)) % cvn_nodes;
    st.msg = "the cursor walks";
    return;
  case 'j':
  case 'k':
    st.far_ = (st.far_ + (key == 'k' ? 1 : cvn_nodes - 1)) % cvn_nodes;
    st.msg = "the cursor walks";
    return;
  case 'a':
  case 'x': {
    const bool carve = key == 'a';
    if (st.outcome() != 'p')
      st.msg = "the inquisition is over -- 'r' resets";
    else if (st.near_ == st.far_)
      st.msg = "an alley needs two different ends";
    else if (st.alleys[st.near_][st.far_] == carve)
      st.msg =
          carve ? "that alley is already carved" : "no such alley to collapse";
    else if (!st.veils)
      st.msg = "the night 's veils are spent";
    else {
      st.alleys[st.near_][st.far_] = carve;
      --st.veils;
      st.msg = carve ? "CARVED -- a new dark alley"
                     : "COLLAPSED -- the alley is dust";
    }
    return;
  }
  case 'b': {
    if (st.outcome() != 'p') {
      st.msg = "the inquisition is over -- 'r' resets";
      return;
    }
    const cvn_answer_t a = cvn_consult(st.alleys, st.nights);
    if (a.spread == 1 && a.apart) {
      ++st.nights;
      st.veils = cvn_veils;
      st.msg = "THE BELL TOLLS TRUE -- the night is the coven 's";
    } else {
      ++st.doubts;
      st.msg = a.spread != 1
                   ? "the bell tolls false -- the marked three stand apart"
                   : "the bell tolls false -- the inquisitor walks among them";
    }
    return;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg = st.pane ? "the census is open ( the live partition )"
                     : "the census is closed";
    return;
  case 'r':
    st = cvn_state_t{};
    cvn_open_alleys(st.alleys);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key + "' is not in the city";
    return;
  }
}

inline void cvn_pad(std::string &out, const std::string &text) noexcept {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  (out += line.append(80 - line.size(), ' ')) += '\n';
}

inline void cvn_render(const cvn_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const cvn_answer_t a = cvn_consult(st.alleys, st.nights);
  const uintlen_t ni = a.night;
  char b[96];
  cvn_pad(out, std::string(80, ' ').replace(
                   19, 41, "COVEN -- the canal city 's secret society"));
  cvn_pad(out, "");
  cvn_pad(out, " keys: h/l near end j/k far end a carve x collapse b toll the "
               "bell g pane r reset q quit");
  cvn_pad(out, "");
  {
    std::string band(80, ' ');
    const uintlen_t m0 = cvn_mc[ni * 3], m1 = cvn_mc[ni * 3 + 1],
                    m2 = cvn_mc[ni * 3 + 2];
    for (uintlen_t x{}; x < cvn_nodes; ++x) {
      band[size_t(2 + x * 7)] = char('0' + x);
      band[size_t(3 + x * 7)] = st.near_ == x ? 'N' : ' ';
      band[size_t(4 + x * 7)] = st.far_ == x ? 'F' : ' ';
      band[size_t(5 + x * 7)] = (m0 == x || m1 == x || m2 == x) ? 'c' : ' ';
      band[size_t(6 + x * 7)] = cvn_mi[ni] == x ? 'I' : ' ';
    }
    cvn_pad(out, band);
  }
  cvn_pad(out, " the city: 0..9 quarters , N/F the cursor ends , c the marked "
               ", I the inquisitor");
  cvn_pad(out, "");
  std::snprintf(b, sizeof b,
                " night %u : the marked %u %u %u , the inquisitor %u ( b tolls "
                "the bell )",
                unsigned(ni), unsigned(cvn_mc[ni * 3]),
                unsigned(cvn_mc[ni * 3 + 1]), unsigned(cvn_mc[ni * 3 + 2]),
                unsigned(cvn_mi[ni]));
  cvn_pad(out, b);
  std::snprintf(b, sizeof b,
                " the builder: alley %u -> %u ( a carves , x collapses )",
                unsigned(st.near_), unsigned(st.far_));
  cvn_pad(out, b);
  cvn_pad(out, "");
  std::snprintf(b, sizeof b,
                " quarters 10 | alleys %u | bodies %u ( the live partition )",
                unsigned(a.alleys), unsigned(a.bodies));
  cvn_pad(out, b);
  std::snprintf(b, sizeof b,
                " spread %u ( 1 = fused ) | inquisitor %s | veils %u | nights "
                "%u/5 | doubts %u/3 | tick %u",
                unsigned(a.spread), a.apart ? "apart" : "AMONG THEM",
                unsigned(st.veils), unsigned(st.nights), unsigned(st.doubts),
                unsigned(st.tick));
  cvn_pad(out, b);
  cvn_pad(out, "");
  if (st.pane) {
    std::string ids = " ids:";
    for (uintlen_t x{}; x < cvn_nodes; ++x)
      ids += " " + std::to_string(unsigned(a.id[size_t(x)]));
    cvn_pad(out, ids);
    cvn_pad(out,
            " the kernel: calculate_strongly_connected_components_with_index");
  } else {
    cvn_pad(out, " the coven 's law: one body = mutual reach ; cut the "
                 "inquisitor 's cycles ,");
    cvn_pad(out, " fuse the marked three , then toll the bell .");
  }
  cvn_pad(out, "");
  if (st.outcome() == 'W')
    cvn_pad(out, " THE COVEN ENDURES -- five nights , the city is theirs");
  else if (st.outcome() == 'L')
    cvn_pad(out, " THE INQUISITION PREVAILS -- three false bells , 'r' resets");
  else
    cvn_pad(out, " note: " + st.msg);
  std::snprintf(b, sizeof b, "[D] n%u s%u i%u a%u c%u v%u w%u d%u o%c t%u",
                unsigned(a.night), unsigned(a.spread), a.apart ? 1u : 0u,
                unsigned(a.alleys), unsigned(a.bodies), unsigned(st.veils),
                unsigned(st.nights), unsigned(st.doubts), st.outcome(),
                unsigned(st.tick));
  cvn_pad(out, b);
  while (out.size() < cvn_frame_bytes)
    cvn_pad(out, "");
  out.resize(cvn_frame_bytes);
}

inline bool cvn_audit_frames(const std::string &frames, uintlen_t expect_count,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % cvn_frame_bytes != 0 ||
      frames.size() / cvn_frame_bytes != expect_count) {
    why = "not the expected count of 1951-byte frames";
    return false;
  }
  for (uintlen_t frame = 0; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(uintlen_t(frame) * cvn_frame_bytes, cvn_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t i = 7; i < one.size(); ++i) {
      const unsigned byte = static_cast<unsigned char>(one[size_t(i)]);
      if (byte == 0x1bu || (byte < 0x20u && byte != '\n')) {
        why = "a stray byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[size_t(7 + row * 81 + 80)] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
  }
  return true;
}

inline std::string cvn_last_digest(const std::string &frames) noexcept {
  if (frames.size() < cvn_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - cvn_frame_bytes, cvn_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t cvn_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace coven_detail

// the app face : the closure 's captures ARE the night 's state .
inline tui_app_t make_coven_app() noexcept {
  coven_detail::cvn_state_t st{};
  coven_detail::cvn_open_alleys(st.alleys);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      coven_detail::cvn_apply_key(st, key);
    ++st.tick;
    coven_detail::cvn_render(st, io);
    if (st.quit) {
      io.replace(uintlen_t(7), 80,
                 std::string(80, ' ').replace(
                     24, 32, "COVEN closed -- the candles rest"));
      return false;
    }
    return true;
  };
  return app;
}

namespace coven_detail {

inline int cvn_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += ok ? 0 : 1;
  std::printf("coven: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

// a script pin : the fresh app runs the script + settles , the last digest
// must match + the frames audit clean + the optional needle shows .
inline void cvn_pin(const char *desc, const char *script, uintlen_t settle,
                    const char *want, const char *needle, int &total,
                    int &failed) {
  tui_app_t app = make_coven_app();
  std::string frames;
  tui_host_t::run_scripted(app, std::string(script), settle, frames);
  const char *why = "";
  const bool ok =
      cvn_last_digest(frames) == want &&
      cvn_audit_frames(frames, uintlen_t(std::string(script).size() + settle),
                       why) &&
      (!needle || frames.find(needle) != std::string::npos);
  cvn_fact(ok, desc, total, failed);
}

inline int run_coven_facts() noexcept {
  int total = 0, failed = 0;
  {
    bool alleys[cvn_nodes][cvn_nodes];
    cvn_open_alleys(alleys);
    const cvn_answer_t a = cvn_consult(alleys, 0);
    const bool law =
        a.id[2] == a.id[3] && a.id[3] == a.id[4] && a.id[4] == a.id[5] &&
        a.id[6] == a.id[7] && a.id[7] == a.id[8] && a.id[8] == a.id[9] &&
        a.id[0] != a.id[1] && a.id[1] != a.id[2] && a.id[2] != a.id[6];
    cvn_fact(law && a.alleys == 12 && a.bodies == 4 && a.spread == 3 && a.apart,
             "the opening partition : 12 alleys , 4 bodies { 2 3 4 5 } + { 6 7 "
             "8 9 } + 0 + 1 , the marked"
             " three apart , the inquisitor outside",
             total, failed);
  }
  cvn_pin("the opening frame : 4 bodies over 12 alleys , spread 3", "", 1,
          "[D] n0 s3 i1 a12 c4 v6 w0 d0 op t1", nullptr, total, failed);
  cvn_pin("carving 9->0 : ONE body ( fused but the inquisitor among them )",
          "llllllllla", 0, "[D] n0 s1 i0 a13 c1 v5 w0 d0 op t10", nullptr,
          total, failed);
  cvn_pin("collapsing 5->2 : seven bodies , the marked scattered", "lllllkkx",
          0, "[D] n0 s3 i1 a11 c7 v5 w0 d0 op t8", nullptr, total, failed);
  cvn_pin("the night-0 win : cut 0->1 , bridge 6->2 + 9->0 , toll TRUE",
          "kxllllllkallljjab", 0, "[D] n1 s2 i0 a13 c2 v6 w1 d0 op t17",
          "THE BELL TOLLS TRUE", total, failed);
  cvn_pin("three false bells : the inquisition prevails", "bbb", 0,
          "[D] n0 s3 i1 a12 c4 v6 w0 d3 oL t3", "THE INQUISITION PREVAILS",
          total, failed);
  cvn_pin("a single 'g' lifts the census pane ( the kernel named on frame )",
          "g", 0, "[D] n0 s3 i1 a12 c4 v6 w0 d0 op t1",
          "calculate_strongly_connected_components_with_index", total, failed);
  cvn_pin("THE FRAME AUDIT : 10 keys + 2 settles audit clean ( the trailing "
          "'r' resets )",
          "hklabgxxkr", 2, "[D] n0 s3 i1 a12 c4 v6 w0 d0 op t3", nullptr, total,
          failed);
  {
    tui_app_t app_a = make_coven_app();
    tui_app_t app_b = make_coven_app();
    std::string fa, fb;
    tui_host_t::run_scripted(app_a, "laxbng.", 2, fa);
    tui_host_t::run_scripted(app_b, "laxbng.", 2, fb);
    cvn_fact(fa == fb, "the same script twice renders byte-identical streams",
             total, failed);
  }
  {
    tui_app_t app = make_coven_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "bq", 0, frames);
    tui_host_t host;
    tui_app_t app2 = make_coven_app();
    std::string capture;
    host.run_piped(app2, "bq", 30, capture);
    cvn_fact(
        steps == 1 && capture.find("COVEN closed") != std::string::npos,
        "the fresh app quits on 'q' ( the goodbye shows via the piped face )",
        total, failed);
  }
  std::printf("coven facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// THE SELF-FUZZ ( the bug hunt ) : random cities -- the kernel 's partition
// vs the independent mutual-reachability model ( partition equality + body
// count ) + the reverse-topo row law ( cross alley u->v : id [ u ] > id [ v ] )
// .
inline bool cvn_reach(const std::vector<std::vector<uintlen_t>> &rows,
                      uintlen_t n, uintlen_t s, uintlen_t t) noexcept {
  std::vector<uint8_t> seen(n, 0);
  std::vector<uintlen_t> que{s};
  seen[s] = 1;
  for (uintlen_t qi{}; qi < que.size(); ++qi) {
    const uintlen_t x = que[qi];
    if (x == t)
      return true;
    for (uintlen_t y : rows[size_t(x)])
      if (!seen[y]) {
        seen[y] = 1;
        que.push_back(y);
      }
  }
  return s == t;
}

inline int run_coven_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks{}, fails{};
  const uintlen_t rounds = iters ? uintlen_t(iters) : 400;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(cvn_next(state) % 9);
    const uintlen_t pct = uintlen_t(6 + cvn_next(state) % 30);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t x{}; x < n; ++x)
      for (uintlen_t y{}; y < n; ++y)
        if (x != y && uintlen_t(cvn_next(state) % 100) < pct)
          rows[size_t(x)].push_back(y);
    // the model : each quarter 's body = the smallest quarter mutually
    // reachable with it ( the model 's own BFS -- the scc definition ) .
    std::vector<uintlen_t> root(n);
    for (uintlen_t x{}; x < n; ++x) {
      root[size_t(x)] = x;
      for (uintlen_t y{}; y < x; ++y)
        if (cvn_reach(rows, n, x, y) && cvn_reach(rows, n, y, x)) {
          root[size_t(x)] = root[size_t(y)];
          break;
        }
    }
    uintlen_t mc{};
    std::vector<uint8_t> mark(n, 0);
    for (uintlen_t x{}; x < n; ++x)
      if (!mark[size_t(root[size_t(x)])]++)
        mc++;
    const auto pr = calculate_strongly_connected_components_with_index(
        make_basic_forest<version_t{}>(rows));
    const std::vector<uintlen_t> &id = pr.second;
    ++checks;
    if (pr.first.node_count() != mc) {
      ++fails;
      std::printf("coven FIND: body count kernel %u kosaraju %u\n",
                  unsigned(pr.first.node_count()), unsigned(mc));
    }
    ++checks;
    bool same = true;
    for (uintlen_t x{}; x < n; ++x)
      for (uintlen_t y{}; y < n; ++y)
        same = same && ((id[size_t(x)] == id[size_t(y)]) ==
                        (root[size_t(x)] == root[size_t(y)]));
    if (!same) {
      ++fails;
      std::printf(
          "coven FIND: partition disagrees with the mutual-reach model\n");
    }
    ++checks;
    bool law = true;
    for (uintlen_t x{}; x < n; ++x)
      for (uintlen_t y : rows[size_t(x)])
        law = law &&
              (id[size_t(x)] == id[size_t(y)] || id[size_t(x)] > id[size_t(y)]);
    if (!law) {
      ++fails;
      std::printf(
          "coven FIND: a cross alley breaks the reverse-topological row law\n");
    }
  }
  std::printf("coven self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace coven_detail

inline int run_coven() noexcept {
  return coven_detail::run_coven_facts() |
         coven_detail::run_coven_selffuzz(400, 0x636f76656e3131ULL);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) , over the run entry .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_a_usage_coven(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return coven_detail::run_coven_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_coven_FILE_
