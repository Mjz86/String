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
// usage_shardbench.hpp -- FOUNDRY project 3 : THE SHARD BENCH ( the
// dsu.hpp seat ) . a shattered billet lies on the assay bench -- 16
// shards , live seams between them . the keys move the tongs ( hjkl ) ,
// 'w' welds / unwelds the seam EAST of the tongs , 'v' the seam SOUTH ,
// and 'x' cracks a shard out of the bench -- every keystroke re-unites
// the seams through the lib 's disjoint_set_union_t and the blooms (
// the connected components ) re-cluster on the very next frame : cause :
// the keys ; effect : the bloom letters + the ledger .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_shardbench_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_shardbench_FILE_
#include "../../../../dsu.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace shardbench_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t sb_rows = 4;
inline constexpr uintlen_t sb_cols = 4;
inline constexpr uintlen_t sb_shards = sb_rows * sb_cols;
inline constexpr uintlen_t sb_frame_bytes = uintlen_t(7 + 24 * 81);

inline uintlen_t sb_node(uintlen_t r, uintlen_t c) noexcept {
  return r * sb_cols + c;
}

struct sb_state_t {
  uintlen_t cr{};
  uintlen_t cc{};
  bool weld_e[sb_rows][sb_cols]{}; // seam EAST of ( r , c )
  bool weld_s[sb_rows][sb_cols]{}; // seam SOUTH of ( r , c )
  bool dead[sb_rows][sb_cols]{};
  uintlen_t tick{};
  bool quit{};
  std::string msg{"weld the seams -- the blooms re-cluster"};
};

inline void sb_reset(sb_state_t &st) noexcept {
  st.cr = 0;
  st.cc = 0;
  for (uintlen_t r{}; r < sb_rows; ++r)
    for (uintlen_t c{}; c < sb_cols; ++c) {
      st.weld_e[r][c] = false;
      st.weld_s[r][c] = false;
      st.dead[r][c] = false;
    }
  // the shattered billet : a 3-shard bloom on the roof row + a 3-shard
  // bloom around the south-east corner , the rest singles .
  st.weld_e[0][0] = true;
  st.weld_e[0][1] = true;
  st.weld_s[2][2] = true;
  st.weld_e[2][2] = true;
  st.msg = "the bench resets -- 12 blooms over 16 shards";
}

// the live union : the lib dsu over the live seams .
struct sb_view_t {
  std::vector<uintlen_t> root{};
  std::vector<uintlen_t> size_of{}; // per ROOT
  std::vector<uintlen_t> letter{};  // per shard ( A .. ) , dead = -1
  uintlen_t blooms{};
  uintlen_t live{};
  uintlen_t dead_count{};
  uintlen_t welds{};
  uintlen_t biggest{};
  uintlen_t root_of_live{};
};

inline void sb_recompute(const sb_state_t &st, sb_view_t &v) noexcept {
  std::vector<uintlen_t> store(2 * sb_shards);
  disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(store)};
  dsu.init(sb_shards);
  v.welds = 0;
  for (uintlen_t r{}; r < sb_rows; ++r)
    for (uintlen_t c{}; c < sb_cols; ++c) {
      const uintlen_t a = sb_node(r, c);
      if (st.weld_e[r][c] && c + 1 < sb_cols && !st.dead[r][c] &&
          !st.dead[r][c + 1]) {
        dsu.find_and_unite_root(a, sb_node(r, c + 1));
        ++v.welds;
      }
      if (st.weld_s[r][c] && r + 1 < sb_rows && !st.dead[r][c] &&
          !st.dead[r + 1][c]) {
        dsu.find_and_unite_root(a, sb_node(r + 1, c));
        ++v.welds;
      }
    }
  v.root.assign(sb_shards, uintlen_t(-1));
  v.size_of.assign(sb_shards, 0);
  v.letter.assign(sb_shards, uintlen_t(-1));
  v.live = 0;
  v.dead_count = 0;
  v.blooms = 0;
  v.biggest = 0;
  uintlen_t next_letter = 0;
  for (uintlen_t r{}; r < sb_rows; ++r)
    for (uintlen_t c{}; c < sb_cols; ++c) {
      const uintlen_t shard = sb_node(r, c);
      if (st.dead[r][c]) {
        ++v.dead_count;
        continue;
      }
      ++v.live;
      const uintlen_t root = dsu.find_and_cache_root(shard);
      v.root[size_t(shard)] = root;
      if (v.size_of[size_t(root)] == 0) {
        ++v.blooms;
        v.letter[size_t(shard)] = next_letter++;
      }
      ++v.size_of[size_t(root)];
    }
  // the letter per shard : the letter of the root 's FIRST live member .
  for (uintlen_t r{}; r < sb_rows; ++r)
    for (uintlen_t c{}; c < sb_cols; ++c) {
      const uintlen_t shard = sb_node(r, c);
      if (st.dead[r][c])
        continue;
      const uintlen_t root = v.root[size_t(shard)];
      for (uintlen_t p{}; p < shard; ++p)
        if (!st.dead[p / sb_cols][p % sb_cols] && v.root[size_t(p)] == root) {
          v.letter[size_t(shard)] = v.letter[size_t(p)];
          break;
        }
    }
  for (uintlen_t r{}; r < sb_rows; ++r)
    for (uintlen_t c{}; c < sb_cols; ++c)
      if (!st.dead[r][c] &&
          v.size_of[size_t(v.root[size_t(sb_node(r, c))])] > v.biggest)
        v.biggest = v.size_of[size_t(v.root[size_t(sb_node(r, c))])];
  v.root_of_live = st.dead[st.cr][st.cc]
                       ? uintlen_t(-1)
                       : v.root[size_t(sb_node(st.cr, st.cc))];
}

inline void sb_apply_key(sb_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the tongs rest -- the bench keeps its blooms";
    return;
  }
  switch (key) {
  case 'h':
    if (st.cc == 0) {
      st.msg = "the tongs rest on the west edge";
      return;
    }
    --st.cc;
    st.msg = "the tongs step west";
    return;
  case 'l':
    if (st.cc + 1 == sb_cols) {
      st.msg = "the tongs rest on the east edge";
      return;
    }
    ++st.cc;
    st.msg = "the tongs step east";
    return;
  case 'k':
    if (st.cr == 0) {
      st.msg = "the tongs rest on the north edge";
      return;
    }
    --st.cr;
    st.msg = "the tongs step north";
    return;
  case 'j':
    if (st.cr + 1 == sb_rows) {
      st.msg = "the tongs rest on the south edge";
      return;
    }
    ++st.cr;
    st.msg = "the tongs step south";
    return;
  case 'w':
    if (st.cc + 1 == sb_cols) {
      st.msg = "no seam east of the tongs";
      return;
    }
    st.weld_e[st.cr][st.cc] = !st.weld_e[st.cr][st.cc];
    st.msg = st.weld_e[st.cr][st.cc]
                 ? "the east seam welds -- the blooms unite"
                 : "the east seam splits -- the blooms part";
    return;
  case 'v':
    if (st.cr + 1 == sb_rows) {
      st.msg = "no seam south of the tongs";
      return;
    }
    st.weld_s[st.cr][st.cc] = !st.weld_s[st.cr][st.cc];
    st.msg = st.weld_s[st.cr][st.cc]
                 ? "the south seam welds -- the blooms unite"
                 : "the south seam splits -- the blooms part";
    return;
  case 'x':
    st.dead[st.cr][st.cc] = !st.dead[st.cr][st.cc];
    st.msg = st.dead[st.cr][st.cc] ? "the shard cracks out of the bench"
                                   : "the shard sets back on the bench";
    return;
  case '0':
    sb_reset(st);
    return;
  default:
    return; // unknown keys : no state , no flash
  }
}

inline void sb_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

inline std::string sb_digest(const sb_state_t &st,
                             const sb_view_t &v) noexcept {
  std::string out = "[D] r";
  out += std::to_string(st.cr);
  out += "c";
  out += std::to_string(st.cc);
  out += " B";
  out += std::to_string(v.blooms);
  out += " M";
  out += std::to_string(v.biggest);
  out += " l";
  out += std::to_string(v.live);
  out += " w";
  out += std::to_string(v.welds);
  out += " x";
  out += std::to_string(v.dead_count);
  return out;
}

inline void sb_render(sb_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  sb_view_t v;
  sb_recompute(st, v);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "SHARDBENCH -- the billet 's blooms ";
  title += pulse[st.tick % 4];
  sb_pad(title, out);
  sb_pad(" keys: hjkl=tongs  w=weld east  v=weld south  x=crack shard  "
         "0=reset  q=quit",
         out);
  {
    char buf[96];
    std::snprintf(buf, sizeof buf,
                  " tongs r%uc%u   blooms %u   biggest %u   live %u   welded "
                  "seams %u   cracked %u   tick %u",
                  unsigned(st.cr), unsigned(st.cc), unsigned(v.blooms),
                  unsigned(v.biggest), unsigned(v.live), unsigned(v.welds),
                  unsigned(v.dead_count), unsigned(st.tick));
    sb_pad(std::string(" ") + buf, out);
  }
  sb_pad(" >> " + st.msg, out);
  // the bench : 5-char cells , '=' the welded east seam , '|' the south .
  for (uintlen_t r{}; r < sb_rows; ++r) {
    std::string line = " r" + std::to_string(r) + "|";
    for (uintlen_t c{}; c < sb_cols; ++c) {
      const uintlen_t shard = sb_node(r, c);
      const bool cursor = r == st.cr && c == st.cc;
      std::string cell = "  ";
      if (st.dead[r][c])
        cell += "x";
      else if (v.letter[size_t(shard)] != uintlen_t(-1))
        cell += char('A' + char(v.letter[size_t(shard)] % 26));
      else
        cell += "?";
      cell += "  ";
      if (cursor) {
        cell[0] = '[';
        cell[4] = ']';
      }
      line += cell;
      if (c + 1 < sb_cols)
        line +=
            st.weld_e[r][c] && !st.dead[r][c] && !st.dead[r][c + 1] ? "=" : " ";
    }
    sb_pad(line, out);
    if (r + 1 < sb_rows) {
      std::string seam = "   |";
      seam.append(4 + 4 * 6 - 4, ' ');
      for (uintlen_t c{}; c < sb_cols; ++c) {
        const uintlen_t pos = 4 + c * 6 + 2;
        const char mark =
            st.weld_s[r][c] && !st.dead[r][c] && !st.dead[r + 1][c] ? '|' : ' ';
        seam.replace(pos, 1, 1, mark);
      }
      sb_pad(seam, out);
    }
  }
  sb_pad(" legend: [A] the tongs  A.. the bloom letters  = welded east  | "
         "welded south  x cracked",
         out);
  sb_pad(std::string(" the blooms : ") + std::to_string(v.blooms) +
             " components over " + std::to_string(v.live) +
             " live shards -- the biggest weighs " + std::to_string(v.biggest) +
             " shards",
         out);
  {
    std::string gauge = "blooms [";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += i < v.blooms ? '#' : '.';
    gauge += "]";
    sb_pad(" " + gauge, out);
  }
  sb_pad(" the kernel : disjoint_set_union_t -- find_and_unite_root over "
         "the live seams",
         out);
  sb_pad(" " + sb_digest(st, v), out);
  while (out.size() < sb_frame_bytes)
    sb_pad("", out);
  out.resize(sb_frame_bytes);
}

} // namespace shardbench_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_shardbench_app() noexcept {
  shardbench_detail::sb_state_t st{};
  shardbench_detail::sb_reset(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      shardbench_detail::sb_apply_key(st, key);
    ++st.tick;
    shardbench_detail::sb_render(st, io);
    if (st.quit) {
      const std::string bye = "SHARDBENCH closed -- the blooms keep their "
                              "letters ";
      io.replace(uintlen_t(7), 80, bye + std::string(80 - bye.size(), ' '));
      return false;
    }
    return true;
  };
  return app;
}

namespace shardbench_detail {

inline bool sb_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % sb_frame_bytes != 0) {
    why = "the frame stream is not whole 1951-byte frames";
    return false;
  }
  const uintlen_t count = uintlen_t(frames.size() / sb_frame_bytes);
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one =
        frames.substr(size_t(frame) * sb_frame_bytes, sb_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 columns";
        return false;
      }
  }
  return true;
}

inline std::string sb_last_digest(const std::string &frames) noexcept {
  if (frames.size() < sb_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - sb_frame_bytes, sb_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

// the independent brute : a plain BFS component sweep over the live seams
// -- no lib faces , just the queue walk .
inline std::vector<uintlen_t> sb_brute_comp(const sb_state_t &st) noexcept {
  std::vector<uintlen_t> comp(sb_shards, uintlen_t(-1));
  std::vector<uintlen_t> adj(sb_shards, 0u);
  std::vector<std::vector<uintlen_t>> g(sb_shards);
  for (uintlen_t r{}; r < sb_rows; ++r)
    for (uintlen_t c{}; c < sb_cols; ++c) {
      if (st.dead[r][c])
        continue;
      const uintlen_t a = sb_node(r, c);
      if (st.weld_e[r][c] && c + 1 < sb_cols && !st.dead[r][c + 1]) {
        g[size_t(a)].push_back(sb_node(r, c + 1));
        g[size_t(sb_node(r, c + 1))].push_back(a);
      }
      if (st.weld_s[r][c] && r + 1 < sb_rows && !st.dead[r + 1][c]) {
        g[size_t(a)].push_back(sb_node(r + 1, c));
        g[size_t(sb_node(r + 1, c))].push_back(a);
      }
    }
  uintlen_t next_comp = 0;
  for (uintlen_t s{}; s < sb_shards; ++s) {
    if (comp[size_t(s)] != uintlen_t(-1))
      continue;
    std::vector<uintlen_t> queue{s};
    comp[size_t(s)] = next_comp;
    for (uintlen_t qi{}; qi < queue.size(); ++qi) {
      const uintlen_t u = queue[size_t(qi)];
      for (uintlen_t nbr : g[size_t(u)])
        if (comp[size_t(nbr)] == uintlen_t(-1)) {
          comp[size_t(nbr)] = next_comp;
          queue.push_back(nbr);
        }
    }
    ++next_comp;
  }
  return comp;
}

inline bool sb_partition_agrees(const sb_state_t &st,
                                const sb_view_t &v) noexcept {
  const std::vector<uintlen_t> brute = sb_brute_comp(st);
  // rebuild a fresh lib dsu for the pairwise is_united oracle .
  std::vector<uintlen_t> store(2 * sb_shards);
  disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(store)};
  dsu.init(sb_shards);
  for (uintlen_t r{}; r < sb_rows; ++r)
    for (uintlen_t c{}; c < sb_cols; ++c) {
      const uintlen_t a = sb_node(r, c);
      if (st.weld_e[r][c] && c + 1 < sb_cols && !st.dead[r][c] &&
          !st.dead[r][c + 1])
        dsu.find_and_unite_root(a, sb_node(r, c + 1));
      if (st.weld_s[r][c] && r + 1 < sb_rows && !st.dead[r][c] &&
          !st.dead[r + 1][c])
        dsu.find_and_unite_root(a, sb_node(r + 1, c));
    }
  for (uintlen_t a{}; a < sb_shards; ++a) {
    for (uintlen_t b{}; b < sb_shards; ++b) {
      if (st.dead[a / sb_cols][a % sb_cols] ||
          st.dead[b / sb_cols][b % sb_cols])
        continue;
      if (dsu.is_united(a, b) != (brute[size_t(a)] == brute[size_t(b)]))
        return false;
    }
    if (!st.dead[a / sb_cols][a % sb_cols] &&
        dsu.find_and_cache_root(a) != v.root[size_t(a)])
      return false;
  }
  // the bloom sizes : the lib 's size_of vs the brute 's class sizes .
  std::vector<uintlen_t> brute_size(sb_shards, 0);
  for (uintlen_t s{}; s < sb_shards; ++s)
    if (!st.dead[s / sb_cols][s % sb_cols])
      ++brute_size[size_t(brute[size_t(s)])];
  uintlen_t brute_biggest = 0;
  uintlen_t brute_blooms = 0;
  for (uintlen_t s{}; s < sb_shards; ++s)
    if (brute_size[size_t(s)]) {
      ++brute_blooms;
      brute_biggest = std::max(brute_biggest, brute_size[size_t(s)]);
    }
  return brute_blooms == v.blooms && brute_biggest == v.biggest;
}

inline int sb_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("shardbench: %s ... FAIL\n", desc);
  } else {
    std::printf("shardbench: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_shardbench() {
  int total = 0;
  int failed = 0;
  sb_state_t st{};
  sb_reset(st);
  sb_view_t v;
  sb_recompute(st, v);

  // the pinned bench : the two 3-shard blooms + 10 singles .
  sb_fact(v.blooms == 12 && v.live == 16 && v.dead_count == 0,
          "the initial bench : 12 blooms over 16 live shards", total, failed);
  sb_fact(v.welds == 4 && v.biggest == 3,
          "the initial bench pins 4 welded seams + a 3-shard biggest bloom",
          total, failed);
  sb_fact(sb_partition_agrees(st, v),
          "the lib dsu partition == the brute BFS partition", total, failed);

  // the dsu 's own laws : unite idempotence + root stability .
  {
    std::vector<uintlen_t> store(2 * sb_shards);
    disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
        std::span<uintlen_t>(store)};
    dsu.init(sb_shards);
    const bool first = dsu.find_and_unite_root(0, 1);
    const bool second = dsu.find_and_unite_root(0, 1);
    sb_fact(first && !second && dsu.is_united(0, 1),
            "find_and_unite_root is idempotent ( true then false )", total,
            failed);
    sb_fact(dsu.find_and_cache_root(0) == dsu.find_and_cache_root(1) &&
                dsu.get_range_size() == sb_shards && dsu.has_ranks(),
            "the united pair answers one root + the ranked init holds", total,
            failed);
  }

  // the weld cause-and-effect : welding ( 0 , 2 ) east folds the roof row
  // into one 4-shard bloom .
  {
    sb_state_t t{};
    sb_reset(t);
    t.weld_e[0][2] = true;
    sb_view_t w;
    sb_recompute(t, w);
    sb_fact(w.blooms == 11 && w.biggest == 4,
            "the east weld at ( 0,2 ) folds the roof row : 11 blooms , "
            "biggest 4",
            total, failed);
    sb_fact(w.letter[sb_node(0, 0)] == w.letter[sb_node(0, 3)] &&
                w.letter[sb_node(0, 0)] == 0,
            "the whole roof row answers one letter ( A )", total, failed);
    sb_fact(sb_partition_agrees(t, w),
            "the lib partition still agrees with the brute on the welded "
            "bench",
            total, failed);
  }
  // the crack cause-and-effect : cracking ( 2 , 2 ) dissolves the south
  // bloom into singles .
  {
    sb_state_t t{};
    sb_reset(t);
    t.dead[2][2] = true;
    sb_view_t w;
    sb_recompute(t, w);
    sb_fact(w.live == 15 && w.dead_count == 1 && w.blooms == 13,
            "cracking ( 2,2 ) : 15 live shards + 13 blooms ( the south "
            "bloom dissolves into 2 singles )",
            total, failed);
    sb_fact(w.biggest == 3, "the roof bloom keeps the 3-shard biggest", total,
            failed);
  }

  // the interactivity gate : the frames CHANGE under the keys .
  {
    tui_app_t app_a = make_shardbench_app();
    tui_app_t app_b = make_shardbench_app();
    std::string fa{}, fb{};
    tui_host_t::run_scripted(app_a, "llw", 0, fa);
    tui_host_t::run_scripted(app_b, "llx", 0, fb);
    sb_fact(fa != fb,
            "a weld key apart from a crack key answers different "
            "frames",
            total, failed);
    const std::string da = sb_last_digest(fa);
    const std::string db = sb_last_digest(fb);
    sb_fact(da.find("B11") != std::string::npos &&
                db.find("x1") != std::string::npos,
            "the weld script ends at 11 blooms + the crack script at 1 "
            "cracked shard",
            total, failed);
  }
  {
    tui_app_t app = make_shardbench_app();
    std::string f0{}, f1{};
    tui_host_t::run_scripted(app, "", 1, f0);
    tui_host_t::run_scripted(app, "w", 0, f1);
    sb_fact(f0 != f1,
            "the weld key changes the frame ( one key , one "
            "re-cluster )",
            total, failed);
  }

  // the frame audit : 12 frames , 24x80 , CSI-clean .
  {
    tui_app_t app = make_shardbench_app();
    std::string frames{};
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "llwjjvwx", 4, frames);
    const char *why = "";
    sb_fact(steps == 12 && sb_audit_frames(frames, 12, why),
            "the 12-frame audit ( 24x80 , clear-screen , CSI-clean )", total,
            failed);
    if (steps != 12 || !sb_audit_frames(frames, 12, why))
      std::printf("shardbench: audit why: %s ( steps %u )\n", why,
                  unsigned(steps));
    const std::string dig = sb_last_digest(frames);
    sb_fact(dig.find("l15") != std::string::npos,
            "the last frame pins the 15 live shards ( one cracked )", total,
            failed);
  }

  // the self-fuzz : LCG benches -- random key scripts vs the state model
  // + the lib dsu vs the brute BFS partition + the frame law .
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x736861726473ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      std::string script;
      const uintlen_t n = 4 + uintlen_t(next() % 12);
      for (uintlen_t i{}; i < n; ++i) {
        static const char pool[8] = {'h', 'j', 'k', 'l', 'w', 'v', 'x', 'q'};
        script += pool[next() % 8];
      }
      sb_state_t model{};
      sb_reset(model);
      uintlen_t applied{};
      for (char key : script) {
        if (key == 'q')
          break;
        sb_apply_key(model, key);
        ++applied;
      }
      tui_app_t app = make_shardbench_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 0, frames);
      // arm A : the frame law ( count + 24x80 + CSI-clean ) .
      const char *why = "";
      ++checks;
      if (!sb_audit_frames(frames, applied, why))
        ++fails;
      // arm B : the app 's last digest vs the model 's fields .
      const std::string dig = sb_last_digest(frames);
      sb_view_t w;
      sb_recompute(model, w);
      const std::string want = sb_digest(model, w);
      ++checks;
      if (applied && dig != want)
        ++fails;
      // arm C : the lib dsu vs the brute BFS partition .
      ++checks;
      if (!sb_partition_agrees(model, w))
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("shardbench: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

} // namespace shardbench_detail

using shardbench_detail::run_shardbench;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_f_usage_shardbench(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_shardbench();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_live_comp_agent_f_shardbench_FILE_
