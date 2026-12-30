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
// usage_clanmoot.hpp -- group_a / b1 : CLANMOOT , the pact-fire of the
// twelve hills . EVERY step rebuilds the real dsu over the standing pacts .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_clanmoot_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_clanmoot_FILE_
#include "../../../../dsu.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace clanmoot_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t cm_clans = 12, cm_pacts = 14, cm_embers = 40;
inline constexpr uintlen_t cm_frame_bytes = uintlen_t(7 + 24 * 81); // 24x80
inline constexpr uintlen_t cm_road_a[cm_pacts] = {0, 1, 2, 3,  4,  5, 6,
                                                  7, 8, 9, 10, 11, 0, 3};
inline constexpr uintlen_t cm_road_b[cm_pacts] = {1, 2, 3,  4,  5, 6, 7,
                                                  8, 9, 10, 11, 0, 5, 8};
inline char cm_name(uintlen_t u) noexcept {
  return char(u < 10 ? '0' + u : 'a' + u - 10);
}

struct cm_answer_t { // the fresh kernel 's own answer
  std::vector<uintlen_t> root{}, rank{};
  uintlen_t unions{}, kinships{}, largest{};
};
inline cm_answer_t cm_rebuild(bool elder, uintlen_t open) noexcept {
  std::vector<uintlen_t> store(cm_clans * (elder ? 2 : 1), 0);
  disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(store)};
  dsu.init(cm_clans);
  cm_answer_t ans{};
  for (uintlen_t e{}; e < cm_pacts; ++e)
    if ((open >> e) & 1u && dsu.find_and_unite_root(cm_road_a[e], cm_road_b[e]))
      ++ans.unions;
  ans.root.resize(cm_clans), ans.rank.resize(cm_clans);
  std::vector<uintlen_t> size(cm_clans, 0);
  for (uintlen_t u{}; u < cm_clans; ++u) {
    ans.root[u] = dsu.find_and_cache_root(u);
    ans.rank[u] = dsu.get_rank(u);
    ++size[ans.root[u]];
  }
  for (uintlen_t u{}; u < cm_clans; ++u)
    ans.kinships += size[u] != 0, ans.largest = std::max(ans.largest, size[u]);
  return ans;
}

struct cm_state_t {
  uintlen_t embers{cm_embers}, cursor{}, open{}, pacts{}, wasted{};
  bool quit{false};
  std::string msg{"swear the oaths -- one kinship before the fire dies"};
  char outcome() const noexcept {
    return cm_rebuild(true, open).kinships == 1 ? 'W' : embers == 0 ? 'L' : 'p';
  }
};

// the cursor 's first road ( in map order ) that crosses a kinship line
inline uintlen_t cm_road_target(uintlen_t cursor,
                                const cm_answer_t &ans) noexcept {
  for (uintlen_t e{}; e < cm_pacts; ++e)
    if (cm_road_a[e] == cursor || cm_road_b[e] == cursor) {
      const uintlen_t other =
          cm_road_a[e] == cursor ? cm_road_b[e] : cm_road_a[e];
      if (ans.root[other] != ans.root[cursor])
        return e;
    }
  return uintlen_t(-1);
}

inline void cm_apply_key(cm_state_t &st, char key) noexcept {
  const cm_answer_t ans = cm_rebuild(true, st.open);
  const uintlen_t road = cm_road_target(st.cursor, ans);
  switch (key) {
  case 'h':
  case 'l':
    st.cursor = (st.cursor + (key == 'l' ? 1 : cm_clans - 1)) % cm_clans;
    st.msg = key == 'l' ? "the cursor walks sunwise" : "widdershins";
    return;
  case 'u':
    if (st.outcome() != 'p')
      st.msg = "the moot is over -- 'r' relights the fire";
    else if (road == uintlen_t(-1)) {
      ++st.wasted; // no stranger road : the oath is wasted
      st.msg = "every road from here leads to kin -- walk the border";
    } else {
      ++st.pacts;
      st.open |= uintlen_t(1) << road;
      if (st.embers > 1)
        --st.embers; // the oath 's ember
      st.msg = std::string("the oath binds ") + cm_name(st.cursor) + " + " +
               cm_name(cm_road_a[road] == st.cursor ? cm_road_b[road]
                                                    : cm_road_a[road]);
    }
    return;
  case 'r':
    st = cm_state_t{};
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = "not a moot key -- h l u r q";
    return;
  }
}

inline void cm_pad(std::string &out, std::string line) noexcept {
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.'; // the printable discipline
  line.resize(std::min<uintlen_t>(uintlen_t(line.size()), 80u));
  line.append(80 - line.size(), ' ');
  (out += line) += '\n';
}

inline void cm_render(const cm_state_t &st, std::string &out) noexcept {
  out = "\x1b[2J\x1b[H";
  const cm_answer_t ans = cm_rebuild(true, st.open);
  const uintlen_t road = cm_road_target(st.cursor, ans);
  const uintlen_t target =
      road == uintlen_t(-1)
          ? st.cursor
          : (cm_road_a[road] == st.cursor ? cm_road_b[road] : cm_road_a[road]);
  cm_pad(out, "CLANMOOT -- the pact-fire of the twelve hills");
  cm_pad(out, " keys: h/l=walk  u=swear oath ( the oath 1 + the beat 1 )  "
              "r=reset  q=quit");
  std::string band(80, ' ');
  for (uintlen_t k{}; k < cm_clans; ++k) {
    band[2 + k * 6] = cm_name(k);
    band[3 + k * 6] = k == st.cursor ? '=' : ans.root[k] == k ? 'o' : '.';
  }
  cm_pad(out, band);
  cm_pad(out, " the ring: 0-9ab the hearths , = the cursor , o a kinship root");
  cm_pad(out, " cursor " + std::string(1, cm_name(st.cursor)) +
                  " | oath-road to " + std::string(1, cm_name(target)) +
                  " | embers " + std::to_string(unsigned(st.embers)) +
                  "/40 | oaths " + std::to_string(unsigned(st.pacts)) +
                  " | unions " + std::to_string(unsigned(ans.unions)) +
                  " | kinships " + std::to_string(unsigned(ans.kinships)) +
                  " | largest " + std::to_string(unsigned(ans.largest)));
  cm_pad(out, " the law : 'u' binds the first STRANGER down a road -- an oath "
              "step costs");
  cm_pad(out, " TWO embers ( the oath 's own + the beat 's gutter ) . unite "
              "all twelve .");
  if (st.outcome() == 'W')
    cm_pad(out, " THE KINSHIP IS ONE -- twelve hearths , one blood");
  else if (st.outcome() == 'L')
    cm_pad(out, " THE FIRE IS OUT -- the kinship scatters , 'r' relights it");
  else
    cm_pad(out, std::string(" note: ") + st.msg);
  cm_pad(out, std::string("[D] c") + cm_name(st.cursor) + " t" +
                  cm_name(target) + " e" + std::to_string(unsigned(st.embers)) +
                  " k" + std::to_string(unsigned(ans.kinships)) + " g" +
                  std::to_string(unsigned(ans.largest)) + " p" +
                  std::to_string(unsigned(st.pacts)) + " w" +
                  std::to_string(unsigned(st.wasted)) + " o" + st.outcome());
  while (out.size() < cm_frame_bytes)
    cm_pad(out, "");
  out.resize(cm_frame_bytes);
}

inline bool cm_audit_frames(const std::string &fr, uintlen_t expect,
                            const char *&why) noexcept {
  why = "";
  if (fr.size() % cm_frame_bytes || fr.size() / cm_frame_bytes != expect)
    return why = "not the expected count of whole 1951-byte frames", false;
  for (uintlen_t f{}, count = fr.size() / cm_frame_bytes; f < count; ++f) {
    const std::string one = fr.substr(f * cm_frame_bytes, cm_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0)
      return why = "a frame misses the clear-screen prefix", false;
    for (uintlen_t i = 7; i < one.size(); ++i) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(one[i]));
      if (b == 0x1bu || (b < 0x20u && b != '\n') ||
          ((i - 7) % 81 == 80) != (b == '\n'))
        return why = "a stray escape , control byte , or ragged line", false;
    }
  }
  return true;
}

inline std::string cm_last_digest(const std::string &frames) noexcept {
  if (frames.size() < cm_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - cm_frame_bytes, cm_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  return out.erase(out.find_last_not_of(' ') + 1);
}

inline uint64_t cm_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = s;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL; // splitmix-style mix
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace clanmoot_detail

inline tui_app_t make_clanmoot_app() noexcept {
  clanmoot_detail::cm_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      clanmoot_detail::cm_apply_key(st, key);
    if (st.outcome() == 'p' && st.embers)
      --st.embers; // the fire gutters
    clanmoot_detail::cm_render(st, io);
    if (st.quit) {
      const std::string bye = "CLANMOOT closed -- the fire banks";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace clanmoot_detail {

inline int cm_fact(bool ok, const char *d, int &t, int &f) {
  ++t, f += !ok;
  std::printf("clanmoot: %s ... %s\n", d, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_clanmoot_facts() noexcept {
  using namespace clanmoot_detail;
  int total = 0, failed = 0; // the census + the law + the pins + the audit
  {                          // the opening census
    const cm_answer_t ans = cm_rebuild(true, 0);
    bool census = ans.kinships == 12 && ans.largest == 1 && ans.unions == 0;
    for (uintlen_t u{}; u < cm_clans; ++u)
      census = census && ans.root[u] == u && ans.rank[u] == 0;
    cm_fact(census, "the census : 12 singleton kinships , every root rank 0",
            total, failed);
  }
  { // the two-vault rank law + the chords , straight over the kernel
    const uintlen_t ring = (uintlen_t(1) << 12) - 1; // all 12 ring roads open
    const cm_answer_t elder = cm_rebuild(true, ring),
                      frugal = cm_rebuild(false, ring);
    bool law = elder.kinships == 1 && elder.unions == 11 &&
               elder.rank[0] == 1 && frugal.kinships == 1 &&
               frugal.unions == 11;
    for (uintlen_t u{}; u < cm_clans; ++u)
      law = law && elder.root[u] == frugal.root[u] && frugal.rank[u] == 0;
    cm_fact(law,
            "the rank law : the closed ring = 11 unions , elder root 0 rank 1 "
            ", frugal ( n words ) same partition all rank 0",
            total, failed);
    const cm_answer_t chords = cm_rebuild(true, uintlen_t(3) << 12);
    cm_fact(chords.kinships == 10 && chords.largest == 2 && chords.unions == 2,
            "the chords alone : ( 0,5 ) + ( 3,8 ) leave 10 kinships of 2",
            total, failed);
  }
  { // the pinned scripts ( the expected digest is the fact 's own name )
    struct cm_pin_t {
      const char *s, *d;
      uintlen_t n;
    };
    const cm_pin_t pin[] = {
        {"u", "[D] c0 tb e38 k11 g2 p1 w0 op", 0},
        {"uuuu", "[D] c0 t0 e33 k9 g4 p3 w1 op", 0},
        {"hlr", "[D] c0 t1 e39 k12 g1 p0 w0 op", 0},
        {"", "[D] c0 t1 e0 k12 g1 p0 w0 oL", cm_embers},
        {"uuulululullululululu", "[D] c9 t9 e10 k1 g12 p11 w0 oW", 0}};
    for (const auto &row : pin) {
      tui_app_t app = make_clanmoot_app();
      std::string f;
      tui_host_t::run_scripted(app, row.s, row.n, f);
      cm_fact(cm_last_digest(f) == row.d, row.d, total, failed);
    }
  }
  { // determinism + THE FRAME AUDIT + the fresh-app quit
    tui_app_t a = make_clanmoot_app(), b = make_clanmoot_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "uuhlhlhu", 4, fa);
    tui_host_t::run_scripted(b, "uuhlhlhu", 4, fb);
    const char *why = "";
    cm_fact(fa == fb && cm_audit_frames(fa, 12, why),
            "determinism + frame audit : twice byte-identical , 24x80 clean",
            total, failed);
    tui_app_t c = make_clanmoot_app();
    std::string fc;
    cm_fact(tui_host_t::run_scripted(c, "hq", 0, fc) == 1,
            "the fresh-app 'hq' : one counted step , the quitting step not "
            "appended",
            total, failed);
  }
  std::printf("clanmoot facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// THE INDEPENDENT MODEL : plain arrays + a min-label sweep , no lib types .
struct cm_model_t {
  static constexpr uint64_t ma[14] = {0, 1, 2, 3,  4,  5, 6,
                                      7, 8, 9, 10, 11, 0, 3};
  static constexpr uint64_t mb[14] = {1, 2, 3,  4,  5, 6, 7,
                                      8, 9, 10, 11, 0, 5, 8};
  uint64_t open{}, cursor{}, embers{40}, pacts{}, wasted{};

  void comps(std::vector<uint64_t> &lab) const noexcept {
    lab.assign({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    for (uint64_t pass{}; pass < 12; ++pass)
      for (uint64_t e{}; e < 14; ++e)
        if ((open >> e) & 1u) {
          const uint64_t lo = std::min(lab[ma[e]], lab[mb[e]]);
          lab[ma[e]] = lo, lab[mb[e]] = lo;
        }
  }
  std::pair<uint64_t, uint64_t> census() const noexcept { // ( count , max )
    std::vector<uint64_t> lab;
    comps(lab);
    uint64_t seen[12]{}, n{}, best{};
    for (uint64_t l : lab)
      ++seen[l];
    for (uint64_t s : seen)
      n += s != 0, best = std::max(best, s);
    return {n, best};
  }
  char outcome() const noexcept {
    return census().first == 1 ? 'W' : embers == 0 ? 'L' : 'p';
  }
  int64_t road_of() const noexcept {
    std::vector<uint64_t> lab;
    comps(lab);
    for (uint64_t e{}; e < 14; ++e)
      if (ma[e] == cursor || mb[e] == cursor) {
        const uint64_t other = ma[e] == cursor ? mb[e] : ma[e];
        if (lab[other] != lab[cursor])
          return int64_t(e);
      }
    return -1;
  }
  static char name(uint64_t u) noexcept {
    return char(u < 10 ? '0' + u : 'a' + u - 10);
  }
  void step(char k) noexcept {
    const int64_t road = road_of();
    if (k == 'h')
      cursor = (cursor + 11) % 12; // widdershins
    else if (k == 'l')
      cursor = (cursor + 1) % 12; // sunwise
    else if (k == 'u' && outcome() == 'p') {
      if (road < 0)
        ++wasted;
      else {
        ++pacts;
        open |= uint64_t(1) << uint64_t(road);
        if (embers > 1)
          --embers;
      }
    } else if (k == 'r')
      open = cursor = pacts = wasted = 0, embers = 40; // the reset
    if (outcome() == 'p' && embers)
      --embers;
  }
  std::string digest() const noexcept {
    const int64_t road = road_of();
    const uint64_t target =
        road < 0 ? cursor
                 : (ma[uint64_t(road)] == cursor ? mb[uint64_t(road)]
                                                 : ma[uint64_t(road)]);
    const auto cg = census();
    return std::string("[D] c") + name(cursor) + " t" + name(target) + " e" +
           std::to_string(unsigned(embers)) + " k" +
           std::to_string(unsigned(cg.first)) + " g" +
           std::to_string(unsigned(cg.second)) + " p" +
           std::to_string(unsigned(pacts)) + " w" +
           std::to_string(unsigned(wasted)) + " o" + outcome();
  }
};

// arm A : random pact masks ( both vaults ) vs the min-label model ; arm B :
// random key scripts through the real app vs the model .
inline int run_clanmoot_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace clanmoot_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round{}; round < rounds; ++round) {
    const bool elder = (cm_next(state) & 1u) != 0;
    uintlen_t open{};
    for (uintlen_t e{}; e < cm_pacts; ++e)
      if (cm_next(state) & 1u)
        open |= uintlen_t(1) << e;
    const cm_answer_t ans = cm_rebuild(elder, open);
    const cm_model_t model{open, 0, 40, 0, 0};
    const auto cg = model.census();
    std::vector<uint64_t> lab;
    model.comps(lab); // the min-label classes
    ++checks;
    bool same = ans.kinships == cg.first && ans.largest == cg.second;
    for (uintlen_t u{}; u < cm_clans; ++u)
      for (uintlen_t v{}; v < cm_clans; ++v)
        same = same && (ans.root[u] == ans.root[v]) == (lab[u] == lab[v]) &&
               (elder || ans.rank[u] == 0);
    if (!same)
      ++fails;
  }
  const std::string key_bag = "hlur.";
  for (uintlen_t round{}; round < 400;
       ++round) { // arm B : the app vs the model
    cm_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + cm_next(state) % 25);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[uintlen_t(cm_next(state) % key_bag.size())];
    tui_app_t app = make_clanmoot_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k); // the model mirrors every key
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0); // the settle steps carry no key
    ++checks;
    if (cm_last_digest(frames) != model.digest())
      ++fails; // disagreements land here
    const char *why = "";
    ++checks;
    if (!cm_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("clanmoot self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace clanmoot_detail

inline int run_clanmoot() noexcept {
  return clanmoot_detail::run_clanmoot_facts() |
         clanmoot_detail::run_clanmoot_selffuzz(1200, 0x636c616e316d31ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_a_usage_clanmoot(int argc,
                                                           char **argv) {
  (void)argc, (void)argv;
  return clanmoot_detail::run_clanmoot_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_clanmoot_FILE_
