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
// menagerie_common.hpp -- THE MENAGERIE ARCADE 's shared substrate ( the
// round-two interactive fleet of agent_g ) : the pane builder ( the 24x80
// CSI-clean frame discipline ) , the LCG , the fact counter , the frame
// audit ( run_scripted + the keyed differential + the q-gate ) , and the
// SET-BASED DOMINATOR ground oracle ( the lattice brute the self-fuzz
// rides ) . every game header includes this ONE header and rides the
// tui_host faces through it .
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"

#ifndef MJZ_TUI_LIVE_agent_g_menagerie_common_FILE_
#define MJZ_TUI_LIVE_agent_g_menagerie_common_FILE_

namespace mjz::graph_ns::test_ns {
namespace menagerie_ns {

using mx_draft_t = def_linear_analysis_result_t<version_t{}>;
using mx_def_t = mx_draft_t::def_t;
using mx_op_t = mx_def_t::op_flag_e;
using mx_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t mx_frame_lines = 24;
inline constexpr uintlen_t mx_frame_cols = 80;
inline constexpr uintlen_t mx_frames = 12;
inline constexpr uintlen_t mx_settle = 1;

// the LCG ( the round-one fuzz line , deterministic per construction )
struct mx_lcg_t {
  uint64_t s{};
  explicit constexpr mx_lcg_t(uint64_t seed) noexcept : s(seed ? seed : 1) {}
  uintlen_t next() noexcept {
    s = s * 6364136223846793005ull + 1442695040888963407ull;
    return uintlen_t(s >> 33);
  }
};

inline void mx_pad(std::string &str, uintlen_t n) {
  if (str.size() > n)
    str.resize(n);
  while (str.size() < n)
    str += ' ';
}

// the pane : |46|31| = 80 visible columns + the newline .
inline void mx_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 46);
  std::string r = right.substr(0, 31);
  mx_pad(l, 46);
  mx_pad(r, 31);
  out += "|" + l + "|" + r + "|\n";
}

inline void mx_blank(std::string &out) { mx_pane("", "", out); }

// pad the frame to exactly 24 lines .
inline void mx_close_frame(std::string &out) {
  uintlen_t lines{};
  for (const char c : out)
    lines += uintlen_t(c == '\n');
  while (lines < mx_frame_lines) {
    mx_blank(out);
    ++lines;
  }
}

inline const char *mx_op_name(mx_op_t o) {
  switch (o) {
  case mx_op_t::impure_or_constlike_op:
    return "ASH";
  case mx_op_t::args_only_added_op:
    return "SUM";
  case mx_op_t::args_mult_by_consts_op:
    return "MUL";
  case mx_op_t::linear_transformation_op:
    return "LIN";
  case mx_op_t::value_alias_op:
    return "CPY";
  case mx_op_t::select_merge_op:
    return "SEL";
  case mx_op_t::mul_by_nonconst_op:
    return "POL";
  case mx_op_t::general_pure_function_op:
    return "SAGE";
  }
  return "???";
}

inline int mx_fact(bool ok, const char *game, const char *desc, int &total,
                   int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("%s: %s ... FAIL\n", game, desc);
  } else {
    std::printf("%s: %s ... PASS\n", game, desc);
  }
  return ok ? 0 : 1;
}

// one frame : starts with \x1b[2J , exactly 24 lines x 80 columns , CSI-clean
inline bool mx_frame_ok(const std::string &f) {
  if (f.size() < 4)
    return false;
  if (f.compare(0, 4, "\x1b[2J") != 0)
    return false;
  uintlen_t escs{};
  for (const char c : f)
    escs += uintlen_t(c == '\x1b');
  uintlen_t nls{};
  uintlen_t len{};
  bool line_bad{};
  for (uintlen_t i = 4; i < uintlen_t(f.size()); ++i) {
    const char c = f[size_t(i)];
    nls += uintlen_t(c == '\n');
    if (c == '\n') {
      if (len != mx_frame_cols)
        line_bad = true;
      len = 0;
    } else {
      ++len;
    }
  }
  return escs == 1 && nls == mx_frame_lines && !line_bad && len == 0;
}

inline void mx_split_frames(const std::string &stream,
                            std::vector<std::string> &out) {
  out.clear();
  uintlen_t pos{};
  for (;;) {
    const uintlen_t at = uintlen_t(stream.find("\x1b[2J", pos));
    if (at == uintlen_t(std::string::npos))
      break;
    const uintlen_t nxt = uintlen_t(stream.find("\x1b[2J", at + 1));
    const uintlen_t end =
        nxt == uintlen_t(std::string::npos) ? uintlen_t(stream.size()) : nxt;
    out.push_back(stream.substr(at, end - at));
    pos = end;
  }
}

// THE FRAME AUDIT : 12 frames via run_scripted ( the direct face ) , the
// shape gate ( 24x80 CSI-clean \x1b[2J-led ) , the tick gate ( no static
// picture ) , THE KEY GATE ( different key scripts -> different frame
// streams ) , and the q-gate ( the quit ends the loop early ) .
inline void mx_frame_audit(const char *game,
                           const std::function<tui_app_t()> &make_app,
                           const std::string &script_a,
                           const std::string &script_b, int &total,
                           int &failed) {
  {
    tui_app_t app = make_app();
    std::string stream{};
    const uintlen_t steps =
        tui_host_t::run_scripted(app, script_a, mx_settle, stream);
    std::vector<std::string> frames{};
    mx_split_frames(stream, frames);
    bool shape =
        steps == script_a.size() + mx_settle && frames.size() == mx_frames;
    for (const auto &f : frames)
      shape = shape && mx_frame_ok(f);
    mx_fact(shape, game,
            "the frame audit : 12 frames x 24x80 , CSI-clean , "
            "\\x1b[2J-led ( run_scripted )",
            total, failed);
    bool moves = frames.size() == mx_frames;
    for (uintlen_t i = 1; i < frames.size(); ++i)
      moves = moves || frames[size_t(i)] != frames[size_t(i - 1)];
    if (frames.size() > 1)
      moves = moves && frames.front() != frames.back();
    mx_fact(moves, game,
            "the tick gate : the frames move between keys ( no static "
            "picture )",
            total, failed);
    // THE KEY GATE : a different key script changes the frame stream
    tui_app_t app_b = make_app();
    std::string stream_b{};
    tui_host_t::run_scripted(app_b, script_b, mx_settle, stream_b);
    mx_fact(stream != stream_b, game,
            "THE KEY GATE : different key scripts -> different frame streams",
            total, failed);
  }
  {
    // the q-gate : the quit byte ends the loop , steps stop at the byte
    const std::string quit_script =
        script_a.substr(0, 2) + "q" + script_a.substr(2);
    tui_app_t app = make_app();
    std::string stream{};
    const uintlen_t steps =
        tui_host_t::run_scripted(app, quit_script, mx_settle, stream);
    mx_fact(steps == 2 && steps < quit_script.size(), game,
            "the q-gate : 'q' ends the game , run_scripted stops at 2 steps",
            total, failed);
  }
}

// the set-based dominator ground oracle ( the lattice brute the self-fuzz
// rides ) : dom(v) = {v} U INT dom(args) -- the textbook fixpoint , then
// the copy-target twin re-derived from it .
struct mx_ground_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<mx_def_t> seeds{};
  std::vector<uintlen_t> depth{};
  std::vector<mx_def_t> words{};

  void run() {
    const uintlen_t n = uintlen_t(rows.size());
    std::vector<std::vector<uintlen_t>> users(n);
    for (uintlen_t v = 0; v < n; ++v)
      for (const uintlen_t a : rows[size_t(v)])
        users[size_t(a)].push_back(v);
    std::vector<uintlen_t> roots{};
    for (uintlen_t e = 0; e < n; ++e)
      if (seeds[size_t(e)].is_impure())
        roots.push_back(e);
    std::vector<uint8_t> reach(n, 0);
    {
      std::vector<uintlen_t> q = roots;
      for (const auto r : roots)
        reach[size_t(r)] = 1;
      for (uintlen_t h{}; h < q.size(); ++h)
        for (const uintlen_t w : users[size_t(q[size_t(h)])])
          if (!reach[size_t(w)]) {
            reach[size_t(w)] = 1;
            q.push_back(w);
          }
    }
    std::vector<std::vector<uint8_t>> dom(n, std::vector<uint8_t>(n, 0));
    const std::vector<uint8_t> full(n, 1);
    for (const auto r : roots)
      dom[size_t(r)][size_t(r)] = 1;
    for (uintlen_t v = 0; v < n; ++v) {
      if (std::ranges::find(roots, v) != std::ranges::end(roots))
        continue;
      if (reach[size_t(v)])
        dom[size_t(v)] = full;
    }
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t v = 0; v < n; ++v) {
        if (!reach[size_t(v)] ||
            std::ranges::find(roots, v) != std::ranges::end(roots))
          continue;
        std::vector<uint8_t> acc(n, 1);
        bool first = true;
        for (const uintlen_t p : rows[size_t(v)]) {
          if (!reach[size_t(p)])
            continue;
          const std::vector<uint8_t> &pd = dom[size_t(p)];
          for (uintlen_t k = 0; k < n; ++k)
            acc[size_t(k)] =
                uint8_t(first ? pd[size_t(k)]
                              : uint8_t(acc[size_t(k)] & pd[size_t(k)]));
          first = false;
        }
        acc[size_t(v)] = 1;
        if (acc != dom[size_t(v)]) {
          dom[size_t(v)] = acc;
          changed = true;
        }
      }
    }
    std::vector<uintlen_t> idom(n, uintlen_t(-1));
    depth.assign(n, 0);
    // the roots ride depth 1 FIRST ( the index order must not leak -- a
    // root deep in the index order used to hand its descendants a stale
    // depth 0 : the round-one ground brute 's latent order bug , fired
    // here by roots off index 0 )
    for (const auto rt : roots)
      depth[size_t(rt)] = 1;
    for (uintlen_t v = 0; v < n; ++v) {
      if (!reach[size_t(v)])
        continue;
      if (std::ranges::find(roots, v) != std::ranges::end(roots))
        continue;
      uintlen_t best = uintlen_t(-1);
      uintlen_t bestsz = 0;
      for (uintlen_t u = 0; u < n; ++u) {
        if (u == v || !dom[size_t(v)][size_t(u)])
          continue;
        uintlen_t sz{};
        for (uintlen_t k = 0; k < n; ++k)
          sz += uintlen_t(dom[size_t(u)][size_t(k)]);
        if (sz > bestsz) {
          bestsz = sz;
          best = u;
        }
      }
      idom[size_t(v)] = best;
    }
    // the depths resolve to a FIXPOINT ( the idom tree may run ANY index
    // order -- the second half of the order bug : a descendant before its
    // idom used to read a stale depth )
    bool deep_changed = true;
    while (deep_changed) {
      deep_changed = false;
      for (uintlen_t v = 0; v < n; ++v) {
        if (!reach[size_t(v)])
          continue;
        if (std::ranges::find(roots, v) != std::ranges::end(roots))
          continue;
        const uintlen_t t = idom[size_t(v)];
        const uintlen_t nd = t == uintlen_t(-1) ? 1 : depth[size_t(t)] + 1;
        if (nd != depth[size_t(v)]) {
          depth[size_t(v)] = nd;
          deep_changed = true;
        }
      }
    }
    words = seeds;
    for (uintlen_t v = 0; v < n; ++v) {
      const mx_def_t old = seeds[size_t(v)];
      if (old.is_impure() || old.is_uninitialized())
        continue;
      const uintlen_t t = idom[size_t(v)];
      if (t == uintlen_t(-1)) {
        if (old.is_constlike())
          continue;
        words[size_t(v)] = mx_def_t::make_dependent_const();
        continue;
      }
      if (old.is_constlike()) {
        words[size_t(v)] = mx_def_t::make_uninitialized();
        continue;
      }
      words[size_t(v)] = mx_def_t::make_def(t, old.op());
    }
  }
};

} // namespace menagerie_ns
using menagerie_ns::mx_blank;
using menagerie_ns::mx_close_frame;
using menagerie_ns::mx_def_t;
using menagerie_ns::mx_draft_t;
using menagerie_ns::mx_fact;
using menagerie_ns::mx_forest_t;
using menagerie_ns::mx_frame_audit;
using menagerie_ns::mx_frame_ok;
using menagerie_ns::mx_frames;
using menagerie_ns::mx_ground_t;
using menagerie_ns::mx_lcg_t;
using menagerie_ns::mx_op_name;
using menagerie_ns::mx_op_t;
using menagerie_ns::mx_pad;
using menagerie_ns::mx_pane;
using menagerie_ns::mx_settle;
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_g_menagerie_common_FILE_
