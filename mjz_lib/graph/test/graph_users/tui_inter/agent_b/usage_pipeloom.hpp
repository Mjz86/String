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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_pipeloom_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_pipeloom_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/schedule.hpp"
#include "../../../tui_host.hpp"

// LIVE COMPILER REPL project 2 -- PIPELOOM ( agent_b , the opt/schedule
// face ) : the step-the-pipeline console . nine compiler passes sit on a
// dependence chain ; every key mutates the LIVE pipeline ( toggle a pass ,
// bend a latency , widen a resource class , yank a feedback arc , cut a
// pass 's deps ) and the lib critical-path list scheduler
// ( calculate_critical_path_list_schedule ) re-runs over the rebuilt
// dependence graph -- the gantt bars , the makespan and the SCC-blocked
// set refresh on the same keystroke . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace pipeloom_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t pipeloom_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t pipeloom_np = 9;
inline constexpr uintlen_t pipeloom_nres = 3;

inline const char *const pipeloom_names[pipeloom_np] = {
    "sccp", "dom", "live", "ssaopt", "gvn", "dce", "sched", "regn", "emit"};
inline constexpr std::array<uintlen_t, pipeloom_np> pipeloom_lat{
    {3, 2, 2, 4, 3, 2, 5, 4, 1}};
inline constexpr std::array<std::array<uintlen_t, pipeloom_nres>, pipeloom_np>
    pipeloom_uses{{
        {{1, 0, 1}},
        {{1, 0, 0}},
        {{0, 1, 0}},
        {{1, 1, 1}},
        {{0, 1, 1}},
        {{1, 0, 0}},
        {{0, 0, 1}},
        {{0, 1, 1}},
        {{1, 0, 0}},
    }};
inline constexpr std::array<uintlen_t, 8> pipeloom_base_edges{
    {1, 0, 2, 0, 3, 1, 3, 2}}; // pairs user<-dep
inline constexpr std::array<uintlen_t, 18> pipeloom_base_edges2{
    {4, 3, 5, 3, 5, 4, 6, 4, 6, 5, 7, 5, 7, 6, 8, 6, 8, 7}};

inline void pipeloom_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string pipeloom_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct pipeloom_state_t {
  std::array<uintlen_t, pipeloom_np> lat{};
  std::array<unsigned char, pipeloom_np> enabled{};
  std::array<unsigned char, pipeloom_np> cut{}; // per-pass dep cut
  std::array<uintlen_t, pipeloom_nres> caps{{2, 1, 2}};
  bool yank{}; // the feedback arc emit->sccp ( a dependence cycle )
  uintlen_t cursor{};
  bool prio{}; // the overlay : priorities row vs the resource rows
  std::string msg{"every key re-looms the schedule"};
  bool quit{};
  uintlen_t tick{};

  void load_fresh() noexcept {
    lat = pipeloom_lat;
    enabled.fill(1);
    cut.fill(0);
    caps = {{2, 1, 2}};
    yank = false;
    cursor = 0;
    prio = false;
    msg = "every key re-looms the schedule";
    quit = false;
  }
};

// the LIVE dependence rows over the ENABLED passes ( compacted ids ) :
// a disabled pass re-routes its users straight to its deps ( bypass ) ,
// a cut pass waits for nobody , the yank arc closes emit->sccp into a
// cycle . returns orig[ i ] : compacted id -> original pass id .
inline std::vector<std::vector<uintlen_t>>
pipeloom_deps(const pipeloom_state_t &st,
              std::vector<uintlen_t> &orig) noexcept {
  orig.clear();
  for (uintlen_t p = 0; p < pipeloom_np; ++p)
    if (st.enabled[p])
      orig.push_back(p);
  const uintlen_t m = uintlen_t(orig.size());
  std::vector<uintlen_t> slot(pipeloom_np, uintlen_t(-1));
  for (uintlen_t i = 0; i < m; ++i)
    slot[orig[i]] = i;
  // transitive bypass : user depends on dep through any disabled chain
  std::vector<std::vector<char>> reach(m, std::vector<char>(m, 0));
  for (uintlen_t a = 0; a < m; ++a) {
    std::vector<uintlen_t> stack;
    const uintlen_t oa = orig[a];
    if (st.cut[oa])
      continue;
    for (uintlen_t step = 0; step < pipeloom_np; ++step) {
      // walk the base chain upward from the pass itself
      stack.clear();
      stack.push_back(oa);
      for (uintlen_t head = 0; head < stack.size(); ++head) {
        const uintlen_t node = stack[head];
        for (uintlen_t dep = 0; dep < pipeloom_np; ++dep) {
          // the base rows :
          // 1<-0 2<-0 3<-1,2 4<-3 5<-3,4 6<-4,5 7<-5,6 8<-6,7
          bool has = false;
          for (uintlen_t e = 0; e < 8; e += 2)
            if (pipeloom_base_edges[e] == node &&
                pipeloom_base_edges[e + 1] == dep)
              has = true;
          for (uintlen_t e = 0; e < 18; e += 2)
            if (pipeloom_base_edges2[e] == node &&
                pipeloom_base_edges2[e + 1] == dep)
              has = true;
          if (!has)
            continue;
          if (st.enabled[dep]) {
            const uintlen_t b = slot[dep];
            if (b != a)
              reach[a][b] = 1;
          } else {
            stack.push_back(dep); // climb through the disabled pass
          }
        }
      }
    }
  }
  std::vector<std::vector<uintlen_t>> rows(m);
  for (uintlen_t a = 0; a < m; ++a)
    for (uintlen_t b = 0; b < m; ++b)
      if (reach[a][b])
        rows[a].push_back(b);
  if (st.yank) {
    // the feedback arc : sccp waits for emit -- only when both live
    bool ok = false;
    uintlen_t a = 0;
    uintlen_t b = 0;
    for (uintlen_t i = 0; i < m; ++i) {
      if (orig[i] == 0) {
        a = i;
        ok = true;
      }
      if (orig[i] == 8)
        b = i;
    }
    if (ok) {
      bool present = false;
      for (uintlen_t d : rows[a])
        if (d == b)
          present = true;
      if (!present)
        rows[a].push_back(b);
    }
  }
  return rows;
}

// the lib call : the whole schedule over the live rows .
struct pipeloom_view_t {
  std::vector<uintlen_t> orig{};
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<uintlen_t> order{};
  std::vector<uintlen_t> start{};
  std::vector<uintlen_t> blocked{};
  uintlen_t makespan{};
  uintlen_t crit{}; // the critical path ( the entry priority )
};

inline void pipeloom_recompute(const pipeloom_state_t &st,
                               pipeloom_view_t &v) noexcept {
  v = pipeloom_view_t{};
  v.rows = pipeloom_deps(st, v.orig);
  const uintlen_t m = uintlen_t(v.orig.size());
  const traversal_result_t<> deps = make_basic_forest(v.rows);
  v.order.clear();
  v.blocked.clear();
  auto res = calculate_critical_path_list_schedule(
      deps, [&st, &v](uintlen_t i) noexcept { return st.lat[v.orig[i]]; },
      pipeloom_nres,
      [&v](uintlen_t i, uintlen_t r) noexcept {
        return pipeloom_uses[v.orig[i]][r];
      },
      [&st](uintlen_t r) noexcept { return st.caps[r]; },
      [&v](uintlen_t i, uintlen_t s) noexcept {
        v.order.push_back(i);
        if (v.start.size() < i + 1)
          v.start.resize(i + 1, uintlen_t(-1));
        v.start[i] = s;
      },
      [&v](uintlen_t i) noexcept { v.blocked.push_back(i); });
  v.makespan = std::get<2>(res);
  v.start.assign(m, uintlen_t(-1));
  const std::vector<uintlen_t> lib_starts = std::get<1>(res);
  for (uintlen_t i = 0; i < m && i < lib_starts.size(); ++i)
    v.start[i] = lib_starts[i];
  // the critical path : my own longest-path-to-leaf DP over the same
  // rows ( the scheduler 's internal priority at the ready source )
  std::vector<uintlen_t> pri(m, 0);
  std::vector<std::vector<uintlen_t>> users(m);
  std::vector<uintlen_t> indeg(m, 0);
  for (uintlen_t b = 0; b < m; ++b)
    for (uintlen_t d : v.rows[b]) {
      users[d].push_back(b);
      ++indeg[b];
    }
  std::vector<uintlen_t> topo;
  for (uintlen_t i = 0; i < m; ++i)
    if (!indeg[i])
      topo.push_back(i);
  for (uintlen_t head = 0; head < topo.size(); ++head)
    for (uintlen_t u : users[topo[head]])
      if (!--indeg[u])
        topo.push_back(u);
  for (uintlen_t idx = topo.size(); idx-- > 0;) {
    const uintlen_t n = topo[idx];
    uintlen_t below = 0;
    for (uintlen_t u : users[n])
      below = std::max(below, pri[u]);
    pri[n] = below + st.lat[v.orig[n]];
  }
  v.crit = 0;
  for (uintlen_t i = 0; i < m; ++i)
    if (v.start[i] != uintlen_t(-1))
      v.crit = std::max(v.crit, pri[i]);
}

inline std::string pipeloom_digest(const pipeloom_state_t &st,
                                   const pipeloom_view_t &v) noexcept {
  std::string out = "[D] m";
  out += std::to_string(unsigned(v.makespan));
  out += " k";
  uintlen_t live = 0;
  for (uintlen_t p = 0; p < pipeloom_np; ++p)
    live += st.enabled[p] ? 1u : 0u;
  out += std::to_string(unsigned(live));
  out += " u";
  out += std::to_string(unsigned(v.blocked.size()));
  out += " c";
  out += std::to_string(unsigned(st.caps[0]));
  out += std::to_string(unsigned(st.caps[1]));
  out += std::to_string(unsigned(st.caps[2]));
  out += " i";
  out += std::to_string(unsigned(st.cursor));
  out += " g";
  out += std::to_string(unsigned(st.prio ? 1u : 0u));
  out += " y";
  out += std::to_string(unsigned(st.yank ? 1u : 0u));
  out += " x";
  uintlen_t cuts = 0;
  for (uintlen_t p = 0; p < pipeloom_np; ++p)
    cuts += st.cut[p] ? 1u : 0u;
  out += std::to_string(unsigned(cuts));
  out += " f";
  if (v.order.empty())
    out += '-';
  else
    out += std::to_string(unsigned(v.orig[v.order[0]]));
  out += " e";
  if (v.order.empty())
    out += '-';
  else
    out += std::to_string(unsigned(v.orig[v.order[v.order.size() - 1]]));
  return out;
}

inline void pipeloom_apply_key(pipeloom_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key >= '1' && key <= '9') {
    const uintlen_t p = uintlen_t(key - '1');
    st.enabled[p] = st.enabled[p] ? 0u : 1u;
    st.msg =
        std::string("pass ") + pipeloom_names[p] +
        (st.enabled[p] ? " back on the loom" : " lifted off -- deps bypass");
    return;
  }
  if (key == '[' || key == ']') {
    st.cursor = (st.cursor + (key == ']' ? 1u : uintlen_t(pipeloom_np - 1))) %
                pipeloom_np;
    st.msg = std::string("cursor on ") + pipeloom_names[st.cursor];
    return;
  }
  if (key == '+' || key == '-') {
    uintlen_t &l = st.lat[st.cursor];
    if (key == '+') {
      if (l >= 9) {
        st.msg = "latency ceiling -- 9";
        return;
      }
      ++l;
    } else {
      if (l <= 1) {
        st.msg = "latency floor -- 1";
        return;
      }
      --l;
    }
    st.msg = std::string(pipeloom_names[st.cursor]) + " latency " +
             std::to_string(unsigned(l));
    return;
  }
  const uintlen_t res_of[6] = {0, 0, 1, 1, 2, 2};
  const char res_k[6] = {'a', 'A', 'm', 'M', 'c', 'C'};
  for (uintlen_t i = 0; i < 6; ++i)
    if (key == res_k[i]) {
      uintlen_t &cap = st.caps[res_of[i]];
      if (res_k[i] < 'a')
        cap = cap >= 3 ? 3u : cap + 1u;
      else
        cap = cap <= 1 ? 1u : cap - 1u;
      st.msg = std::string("resource ") +
               (res_of[i] == 0   ? "alu"
                : res_of[i] == 1 ? "mem"
                                 : "ctl") +
               " capacity " + std::to_string(unsigned(cap));
      return;
    }
  if (key == 'y') {
    st.yank = st.yank ? 0u : 1u;
    st.msg = st.yank ? "yank : emit feeds sccp -- the SCC filter wakes"
                     : "yank released -- the chain is a DAG again";
    return;
  }
  if (key == 'x') {
    st.cut[st.cursor] = st.cut[st.cursor] ? 0u : 1u;
    st.msg = std::string(pipeloom_names[st.cursor]) +
             (st.cut[st.cursor] ? " cut loose -- it waits for nobody"
                                : " deps restored");
    return;
  }
  if (key == 'r') {
    st.load_fresh();
    st.msg = "the loom resets -- nine passes , one chain";
    return;
  }
  if (key == 'g') {
    st.prio = !st.prio;
    st.msg =
        st.prio ? "overlay : the ready priorities" : "overlay : the gantt bars";
    return;
  }
}

inline void pipeloom_render(const pipeloom_state_t &st,
                            std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "PIPELOOM -- the live pass scheduler ";
  title += pulse[st.tick % 4];
  pipeloom_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  pipeloom_pad(" 1-9=toggle []=cursor +-=latency aAmMcC=capacity y=yank "
               "x=cut g=bar r=reset q=quit",
               out);
  pipeloom_view_t v;
  pipeloom_recompute(st, v);
  std::string hud = pipeloom_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " makespan {} blocked {} crit {} cursor {}">(),
      unsigned(v.makespan), unsigned(v.blocked.size()), unsigned(v.crit),
      unsigned(st.cursor)));
  pipeloom_pad(" " + hud, out);
  pipeloom_pad(" " + st.msg, out);
  const uintlen_t width = 40;
  std::string ruler = " t0";
  ruler.append(6, ' ');
  for (uintlen_t col = 10; col < width; col += 10)
    ruler +=
        "t" + std::to_string(unsigned(col * v.makespan / (width ? width : 1u)));
  pipeloom_pad(ruler, out);
  for (uintlen_t p = 0; p < pipeloom_np; ++p) {
    std::string line = " ";
    line += (st.cursor == p) ? '>' : ' ';
    line += pipeloom_names[p];
    while (line.size() < 11)
      line += ' ';
    line += st.enabled[p] ? '+' : '-';
    line += "L" + std::to_string(unsigned(st.lat[p]));
    for (uintlen_t r = 0; r < pipeloom_nres; ++r)
      if (pipeloom_uses[p][r])
        line += std::string(1, "amc"[r]);
    line += ' ';
    if (!st.enabled[p]) {
      line += "(off the loom)";
    } else {
      uintlen_t idx = uintlen_t(-1);
      for (uintlen_t i = 0; i < v.orig.size(); ++i)
        if (v.orig[i] == p)
          idx = i;
      bool blocked = false;
      for (uintlen_t b : v.blocked)
        if (b == idx)
          blocked = true;
      if (blocked) {
        line += "BLOCKED ( SCC cycle )";
      } else if (idx == uintlen_t(-1) || v.start.size() <= idx ||
                 v.start[idx] == uintlen_t(-1)) {
        line += "(unscheduled)";
      } else {
        std::string bar(width, '.');
        for (uintlen_t col = 0; col < width; ++col) {
          const uintlen_t t =
              v.makespan ? (col * v.makespan + width - 1) / width : col;
          if (v.start[idx] <= t && t < v.start[idx] + st.lat[p])
            bar[col] = '#';
        }
        line += bar;
        line += " t" + std::to_string(unsigned(v.start[idx]));
      }
    }
    pipeloom_pad(line, out);
  }
  std::string ov = st.prio ? " prios:" : " order:";
  if (st.prio) {
    for (uintlen_t i = 0; i < v.orig.size() && ov.size() < 76; ++i)
      ov += " " + std::string(pipeloom_names[v.orig[i]]) + "L" +
            std::to_string(unsigned(st.lat[v.orig[i]]));
  } else {
    for (uintlen_t i = 0; i < v.order.size() && ov.size() < 76; ++i)
      ov += " " + std::string(pipeloom_names[v.orig[v.order[i]]]);
  }
  pipeloom_pad(ov, out);
  std::string blk = " blocked:";
  if (v.blocked.empty())
    blk += " none -- the dep graph is a DAG";
  for (uintlen_t b : v.blocked)
    blk += " " + std::string(pipeloom_names[v.orig[b]]);
  pipeloom_pad(blk, out);
  std::string dep = " deps:";
  for (uintlen_t i = 0; i < v.orig.size() && dep.size() < 70; ++i)
    if (v.orig[i] == st.cursor) {
      bool any = false;
      for (uintlen_t d : v.rows[i]) {
        dep += " " + std::string(pipeloom_names[v.orig[d]]);
        any = true;
      }
      if (!any)
        dep += " none";
    }
  if (st.cursor >= pipeloom_np || !st.enabled[st.cursor])
    dep += " ( off )";
  pipeloom_pad(dep, out);
  pipeloom_pad(" " + pipeloom_digest(st, v), out);
  pipeloom_pad(" resources: a=alu m=mem c=ctl  L=latency  #=the pass runs",
               out);
  while (out.size() < pipeloom_frame_bytes)
    pipeloom_pad("", out);
  out.resize(pipeloom_frame_bytes);
}

} // namespace pipeloom_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_pipeloom_app() noexcept {
  pipeloom_detail::pipeloom_state_t st{};
  st.load_fresh();
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      pipeloom_detail::pipeloom_apply_key(st, key);
    ++st.tick;
    pipeloom_detail::pipeloom_render(st, io);
    if (st.quit) {
      const std::string bye_title = "PIPELOOM closed -- the chain holds";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace pipeloom_detail {

inline bool pipeloom_audit_frames(const std::string &frames,
                                  uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % pipeloom_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / pipeloom_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * pipeloom_frame_bytes, pipeloom_frame_bytes);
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

inline std::string pipeloom_last_digest(const std::string &frames) {
  if (frames.size() < pipeloom_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - pipeloom_frame_bytes, pipeloom_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t pipeloom_next(uint64_t &state) noexcept {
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
// the independent replay model ( the fuzz oracle ) : its own SCC
// ( brute reachability ) , its own priority DP , a plain sorted-vector
// ready list instead of the kernel 's heap -- the SAME documented
// semantics , zero shared code with the lib transition path .
struct pipeloom_model_t {
  std::vector<uintlen_t> orig{};
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<uintlen_t> order{};
  std::vector<uintlen_t> start{};
  std::vector<uintlen_t> blocked{};
  uintlen_t makespan{};
  std::vector<uintlen_t> caps{};
  std::vector<uintlen_t> lat{};

  void build(const std::vector<uintlen_t> &orig_in,
             const std::vector<std::vector<uintlen_t>> &rows_in,
             const std::vector<uintlen_t> &caps_in,
             const std::vector<uintlen_t> &lat_in) {
    orig = orig_in;
    rows = rows_in;
    caps = caps_in;
    lat = lat_in;
    const uintlen_t m = uintlen_t(orig.size());
    order.clear();
    blocked.clear();
    start.assign(m, uintlen_t(-1));
    makespan = 0;
    if (!m)
      return;
    // the brute SCC : u ~ v iff u reaches v and v reaches u ( warshall )
    std::vector<std::vector<char>> adj(m, std::vector<char>(m, 0));
    for (uintlen_t b = 0; b < m; ++b)
      for (uintlen_t d : rows[b])
        adj[d][b] = 1;
    for (uintlen_t k = 0; k < m; ++k)
      for (uintlen_t i = 0; i < m; ++i)
        if (adj[i][k])
          for (uintlen_t j = 0; j < m; ++j)
            if (adj[k][j])
              adj[i][j] = 1;
    std::vector<char> sched(m, 1);
    for (uintlen_t i = 0; i < m; ++i) {
      if (adj[i][i]) {
        sched[i] = 0;
      } else {
        for (uintlen_t j = 0; j < m; ++j)
          if (adj[i][j] && adj[j][i] && i != j)
            sched[i] = 0;
      }
    }
    for (uintlen_t i = 0; i < m; ++i)
      if (!sched[i])
        blocked.push_back(i);
    // the priorities : the longest latency path from the node DOWN to a
    // leaf , the leaves first -- bottom-up over the waiter edges , my
    // own walk of the SAME semantics the lib documents ( a node 's
    // priority is final exactly when its last waiter processed ) .
    std::vector<uintlen_t> pri(m, 0);
    std::vector<std::vector<uintlen_t>> users(m);
    for (uintlen_t b = 0; b < m; ++b)
      for (uintlen_t d : rows[b])
        if (sched[d] && sched[b])
          users[d].push_back(b);
    std::vector<uintlen_t> pend(m, 0);
    for (uintlen_t b = 0; b < m; ++b)
      if (sched[b])
        pend[b] = uintlen_t(users[b].size()); // the unprocessed waiters
    std::vector<uintlen_t> wave;
    for (uintlen_t i = 0; i < m; ++i)
      if (sched[i] && !pend[i])
        wave.push_back(i);
    for (uintlen_t head = 0; head < wave.size(); ++head) {
      const uintlen_t n = wave[head];
      uintlen_t below = 0;
      for (uintlen_t u : users[n])
        below = std::max(below, pri[u]);
      pri[n] = below + lat[n];
      for (uintlen_t d : rows[n])
        if (sched[d] && !--pend[d])
          wave.push_back(d);
    }
    // the ready list : a plain vector , best = ( pri desc , id asc )
    std::vector<uintlen_t> remaining(m, 0);
    for (uintlen_t b = 0; b < m; ++b)
      if (sched[b])
        for (uintlen_t d : rows[b])
          if (sched[d])
            ++remaining[b];
    std::vector<uintlen_t> ready;
    for (uintlen_t i = 0; i < m; ++i)
      if (sched[i] && !remaining[i])
        ready.push_back(i);
    std::vector<std::vector<uintlen_t>> free_by_class(pipeloom_nres);
    for (uintlen_t r = 0; r < pipeloom_nres; ++r)
      free_by_class[r].assign(caps[r], 0);
    std::vector<uintlen_t> scratch;
    while (!ready.empty()) {
      std::stable_sort(ready.begin(), ready.end(),
                       [&](uintlen_t a, uintlen_t b) {
                         return pri[a] > pri[b] || (pri[a] == pri[b] && a < b);
                       });
      const uintlen_t node = ready[0];
      ready.erase(ready.begin());
      uintlen_t t0 = 0;
      for (uintlen_t d : rows[node])
        if (sched[d] && start[d] != uintlen_t(-1))
          t0 = std::max(t0, start[d] + lat[d]);
      for (uintlen_t r = 0; r < pipeloom_nres; ++r) {
        if (!pipeloom_uses[orig[node]][r])
          continue;
        scratch = free_by_class[r];
        std::nth_element(scratch.begin(),
                         scratch.begin() +
                             intlen_t(pipeloom_uses[orig[node]][r] - 1),
                         scratch.end());
        t0 = std::max(t0, scratch[pipeloom_uses[orig[node]][r] - 1]);
      }
      for (uintlen_t r = 0; r < pipeloom_nres; ++r) {
        const uintlen_t use = pipeloom_uses[orig[node]][r];
        if (!use)
          continue;
        uintlen_t taken = 0;
        for (uintlen_t &free_t : free_by_class[r]) {
          if (taken == use)
            break;
          if (free_t <= t0) {
            free_t = t0 + lat[node];
            ++taken;
          }
        }
      }
      start[node] = t0;
      order.push_back(node);
      makespan = std::max(makespan, t0 + lat[node]);
      for (uintlen_t u : users[node])
        if (sched[u] && !--remaining[u])
          ready.push_back(u);
    }
  }
};

} // namespace pipeloom_detail

// >= 1000 deterministic seeded checks : the lib list scheduler vs the
// replay oracle ( exact order + starts + makespan + blocked set ) on
// random pipelines , plus the legality oracle , plus script replay .
inline int run_pipeloom_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace pipeloom_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round = 0; round < rounds; ++round) {
    pipeloom_state_t st;
    st.load_fresh();
    for (uintlen_t p = 0; p < pipeloom_np; ++p) {
      st.enabled[p] = static_cast<unsigned char>(
          (pipeloom_next(state) % 3u) != 0u ? 1u : 0u);
      st.lat[p] = uintlen_t(1 + pipeloom_next(state) % 9u);
      st.cut[p] = static_cast<unsigned char>(
          (pipeloom_next(state) % 4u) != 0u ? 0u : 1u);
    }
    st.yank = (pipeloom_next(state) % 2u) != 0u;
    for (uintlen_t r = 0; r < pipeloom_nres; ++r)
      st.caps[r] = uintlen_t(1 + pipeloom_next(state) % 3u);
    pipeloom_view_t v;
    pipeloom_recompute(st, v);
    std::sort(v.blocked.begin(), v.blocked.end());
    pipeloom_model_t m;
    std::vector<uintlen_t> lats(v.orig.size());
    for (uintlen_t i = 0; i < v.orig.size(); ++i)
      lats[i] = st.lat[v.orig[i]];
    m.build(v.orig, v.rows,
            std::vector<uintlen_t>(st.caps.begin(), st.caps.end()), lats);
    ++checks;
    if (m.makespan != v.makespan)
      ++fails;
    ++checks;
    if (m.order != v.order)
      ++fails;
    ++checks;
    if (m.blocked != v.blocked)
      ++fails;
    for (uintlen_t i = 0; i < v.orig.size(); ++i) {
      ++checks;
      if (m.start[i] != v.start[i])
        ++fails;
    }
    // the legality oracle : deps respected , resources legal , makespan
    // ( a BLOCKED dep never runs -- the lib filters it from the ready
    // count , so it constrains nobody )
    ++checks;
    bool legal = true;
    for (uintlen_t i = 0; i < v.orig.size(); ++i) {
      if (v.start[i] == uintlen_t(-1))
        continue;
      for (uintlen_t d : v.rows[i]) {
        if (v.start[d] == uintlen_t(-1))
          continue;
        if (v.start[d] + st.lat[v.orig[d]] > v.start[i])
          legal = false;
      }
      if (v.start[i] + st.lat[v.orig[i]] > v.makespan)
        legal = false;
    }
    for (uintlen_t t = 0; t < v.makespan && legal; ++t)
      for (uintlen_t r = 0; r < pipeloom_nres && legal; ++r) {
        uintlen_t load = 0;
        for (uintlen_t i = 0; i < v.orig.size(); ++i)
          if (v.start[i] != uintlen_t(-1) && v.start[i] <= t &&
              t < v.start[i] + st.lat[v.orig[i]])
            load += pipeloom_uses[v.orig[i]][r];
        if (load > st.caps[r])
          legal = false;
      }
    if (!legal)
      ++fails;
  }
  // script replay : the app vs the digest of a model that mirrors keys
  const std::string key_bag = "123456789[]+-aAmMcCyxgr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    std::string script;
    const uintlen_t len = uintlen_t(4 + pipeloom_next(state) % 22u);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(pipeloom_next(state) % key_bag.size())];
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    pipeloom_state_t st;
    st.load_fresh();
    for (char k : script)
      pipeloom_apply_key(st, k);
    pipeloom_view_t v;
    pipeloom_recompute(st, v);
    ++checks;
    if (pipeloom_last_digest(frames) != pipeloom_digest(st, v))
      ++fails;
    const char *why = "";
    ++checks;
    if (!pipeloom_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("pipeloom self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the scheduler contract on the
// hand shapes , and the input-driven transitions ( scripts drive frames ) .
inline bool run_pipeloom_facts() noexcept {
  using namespace pipeloom_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("pipeloom: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };
  {
    // the hand trace : the documented probe shape ( 4 nodes , 1 class )
    std::vector<std::vector<uintlen_t>> deps{{}, {0}, {0}, {1, 2}};
    const std::vector<uintlen_t> lat{3, 2, 4, 1};
    std::vector<uintlen_t> order;
    uintlen_t blocked = 0;
    auto res = calculate_critical_path_list_schedule(
        make_basic_forest(deps), [&](uintlen_t n) noexcept { return lat[n]; },
        uintlen_t(1),
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(1); },
        [](uintlen_t) noexcept { return uintlen_t(1); },
        [&](uintlen_t n, uintlen_t s) noexcept {
          order.push_back(n);
          std::ignore = s;
        },
        [&](uintlen_t) noexcept { ++blocked; });
    fact(std::get<2>(res) == 10 && blocked == 0 && order.size() == 4 &&
             order[0] == 0 && order[1] == 2 && order[2] == 1 && order[3] == 3,
         "hand trace : the lat-4 arm outruns the lat-2 arm ( 0 2 1 3 )");
    fact(std::get<1>(res)[2] == 3 && std::get<1>(res)[1] == 7 &&
             std::get<1>(res)[3] == 9,
         "hand trace : starts 0 3 7 9 -- the single unit serializes");
  }
  {
    // the SCC filter : a two-node cycle blocks both , the outsider runs
    std::vector<std::vector<uintlen_t>> deps{{1}, {0}, {}};
    std::vector<uintlen_t> order;
    uintlen_t blocked = 0;
    auto res = calculate_critical_path_list_schedule(
        make_basic_forest(deps),
        [](uintlen_t) noexcept { return uintlen_t(1); }, uintlen_t(0),
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); },
        [](uintlen_t) noexcept { return uintlen_t(0); },
        [&](uintlen_t n, uintlen_t s) noexcept {
          order.push_back(n);
          std::ignore = s;
        },
        [&](uintlen_t) noexcept { ++blocked; });
    fact(std::get<2>(res) == 1 && blocked == 2 && order.size() == 1,
         "the cycle pair leaves via on_unschedulable , the outsider runs");
  }
  {
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(pipeloom_last_digest(frames) == "[D] m24 k9 u0 c212 i0 g0 y0 x0 f0 e8",
         "the opening loom : nine passes , makespan 24 , scheduled 0..8");
  }
  {
    // toggles re-route the chain live
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "3", 1, frames);
    fact(pipeloom_last_digest(frames) == "[D] m24 k8 u0 c212 i0 g0 y0 x0 f0 e8",
         "'3' lifts ssaopt : its deps bypass , the makespan holds");
    tui_app_t app2 = make_pipeloom_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "1", 1, frames2);
    fact(pipeloom_last_digest(frames2) ==
             "[D] m21 k8 u0 c212 i0 g0 y0 x0 f1 e8",
         "'1' lifts sccp : dom leads the loom ( f1 ) and 21 wins");
    tui_app_t app3 = make_pipeloom_app();
    std::string frames3;
    tui_host_t::run_scripted(app3, "9", 1, frames3);
    fact(pipeloom_last_digest(frames3) ==
             "[D] m23 k8 u0 c212 i0 g0 y0 x0 f0 e7",
         "'9' lifts emit : regalloc ends the loom ( e7 )");
  }
  {
    // the latency keys bend the critical path
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]++++", 1, frames);
    fact(pipeloom_last_digest(frames) == "[D] m28 k9 u0 c212 i1 g0 y0 x0 f0 e8",
         "cursor to dom , four '+' : dom latency 6 lifts makespan to 28");
    tui_app_t app2 = make_pipeloom_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "]----", 1, frames2);
    fact(pipeloom_last_digest(frames2) ==
             "[D] m24 k9 u0 c212 i1 g0 y0 x0 f0 e8",
         "dom latency refuses to pass the floor -- the loom holds");
  }
  {
    // the capacity keys widen the resource classes
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "M", 1, frames);
    fact(pipeloom_last_digest(frames) == "[D] m24 k9 u0 c222 i0 g0 y0 x0 f0 e8",
         "'M' widens mem to 2 : the caps read c222 , the makespan holds");
    tui_app_t app2 = make_pipeloom_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "AAAM", 1, frames2);
    fact(pipeloom_last_digest(frames2) ==
             "[D] m24 k9 u0 c322 i0 g0 y0 x0 f0 e8",
         "'A' widens alu to the ceiling 3 , 'M' widens mem ( caps 322 )");
  }
  {
    // the yank arc : the whole chain becomes one SCC -- all blocked
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "y", 1, frames);
    fact(pipeloom_last_digest(frames) == "[D] m0 k9 u9 c212 i0 g0 y1 x0 f- e-",
         "'y' : emit feeds sccp , the SCC filter blocks all nine");
    const std::string frame = frames.substr(
        frames.size() - pipeloom_frame_bytes, pipeloom_frame_bytes);
    fact(frame.find("BLOCKED ( SCC cycle )") != std::string::npos,
         "the blocked passes render the BLOCKED tag");
    tui_app_t app2 = make_pipeloom_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "y1y", 1, frames2);
    fact(pipeloom_last_digest(frames2) ==
             "[D] m21 k8 u0 c212 i0 g0 y0 x0 f1 e8",
         "'y' again releases the cycle -- the arc needs both ends live");
  }
  {
    // the cut key isolates the cursor pass
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "]]x", 1, frames);
    fact(pipeloom_last_digest(frames) == "[D] m24 k9 u0 c212 i2 g0 y0 x1 f0 e8",
         "'x' cuts live loose : it waits for nobody , sccp keeps the tie");
    tui_app_t app2 = make_pipeloom_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "]]xx", 1, frames2);
    fact(pipeloom_last_digest(frames2) ==
             "[D] m24 k9 u0 c212 i2 g0 y0 x0 f0 e8",
         "'x' again restores the deps ( the opening makespan back )");
  }
  {
    // the overlay + reset
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, "g", 1, frames);
    fact(pipeloom_last_digest(frames) == "[D] m24 k9 u0 c212 i0 g1 y0 x0 f0 e8",
         "'g' flips the priorities overlay ( digest g1 )");
    const std::string frame = frames.substr(
        frames.size() - pipeloom_frame_bytes, pipeloom_frame_bytes);
    fact(frame.find(" prios: sccpL3 domL2 liveL2") != std::string::npos,
         "the overlay row lists the pass latencies");
    tui_app_t app2 = make_pipeloom_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "1y]]+++r", 1, frames2);
    fact(pipeloom_last_digest(frames2) ==
             "[D] m24 k9 u0 c212 i0 g0 y0 x0 f0 e8",
         "'r' resets the loom after four mutations");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_pipeloom_app();
    tui_app_t app_b = make_pipeloom_app();
    tui_app_t app_c = make_pipeloom_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "1", 2, fa);
    tui_host_t::run_scripted(app_b, "2", 2, fb);
    tui_host_t::run_scripted(app_c, "y", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts '1' / '2' / 'y' render three different streams");
    tui_app_t app_d = make_pipeloom_app();
    tui_app_t app_e = make_pipeloom_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "]", 2, fd);
    tui_host_t::run_scripted(app_e, "[", 2, fe);
    fact(fd != fe, "script ']' vs '[' differ ( the cursor lands elsewhere )");
    tui_app_t app_f = make_pipeloom_app();
    tui_app_t app_g = make_pipeloom_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "+", 2, ff);
    tui_host_t::run_scripted(app_g, "g", 2, fg);
    fact(ff != fg, "script '+' vs 'g' differ ( latency vs overlay )");
  }
  {
    // determinism + the frame audit
    tui_app_t app_a = make_pipeloom_app();
    tui_app_t app_b = make_pipeloom_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "3M]++y", 4, frames_a);
    tui_host_t::run_scripted(app_b, "3M]++y", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(pipeloom_audit_frames(
             frames_a, uintlen_t(std::string("3M]++y").size() + 4), why),
         "the 9-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // idle frames : the pulse turns , the digest holds
    tui_app_t app = make_pipeloom_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * pipeloom_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, pipeloom_frame_bytes);
    fact(first != frames.substr(3 * pipeloom_frame_bytes),
         "idle frames animate (the pulse char turns) but the digest holds");
    fact(pipeloom_last_digest(frames) == "[D] m24 k9 u0 c212 i0 g0 y0 x0 f0 e8",
         "5 idle ticks leave the state untouched");
  }
  {
    // the end-to-end piped face ( a fresh host per ride )
    tui_host_t host_a;
    tui_app_t app = make_pipeloom_app();
    std::string capture;
    host_a.run_piped(app, "1yq", 2, capture);
    tui_host_t host_b;
    tui_app_t app2 = make_pipeloom_app();
    std::string capture2;
    host_b.run_piped(app2, "q", 2, capture2);
    const bool whole = capture.size() >= pipeloom_frame_bytes &&
                       capture2.size() >= pipeloom_frame_bytes;
    fact(whole,
         "run_piped captures whole frames end-to-end (both queues live)");
    const std::string tail1 =
        whole ? capture.substr(capture.size() - pipeloom_frame_bytes)
              : std::string();
    const std::string tail2 =
        whole ? capture2.substr(capture2.size() - pipeloom_frame_bytes)
              : std::string();
    fact(whole && tail1.compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
             tail1.find("PIPELOOM closed") != std::string::npos,
         "the piped capture ends in the whole PIPELOOM goodbye frame");
    fact(whole && tail2.compare(0, 87, tail1, 0, 87) == 0,
         "both piped scripts end on the same goodbye title line");
  }
  std::printf("pipeloom: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_b_usage_pipeloom(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_pipeloom_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_b_pipeloom_FILE_
