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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_ferrydeck_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_ferrydeck_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/flow.hpp"
#include "../../../tui_host.hpp"

// OPERATIONS DECK project 2 -- FERRYDECK ( agent_h , the flow face ) :
// a ferry routing board . the keyboard IS the harbor office : keys move
// vessels onto and off the cursor lane , close a lane outright , call a
// storm that trims every lane by one vessel -- and EVERY action re-runs the
// lib ' s dinic max-flow from scratch over the live lane capacities
// ( calculate_maximum_flow + calculate_st_min_cut : the residual arc-pair
// skeleton , the blocking-flow phases , the reachability read-off of the
// min cut ) so the sailed vessels , the max flow and the crossing lanes of
// the minimum cut re-answer live under the keys . close the three mainland
// lanes and the flow starves to whatever the back-channel carries . the
// app state rides the std::function ' s captures ( cause : the keys ;
// effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace ferrydeck_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t ferrydeck_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t ferrydeck_nodes = 9;
inline constexpr uintlen_t ferrydeck_source = 0;
inline constexpr uintlen_t ferrydeck_sink = 8;
inline constexpr uintlen_t ferrydeck_lanes = 14;
inline constexpr const char *ferrydeck_node_name[ferrydeck_nodes] = {
    "S", "A", "B", "C", "W", "X", "Y", "Z", "T"};
inline constexpr uintlen_t ferrydeck_lane_from[ferrydeck_lanes] = {
    0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 4, 5, 6, 7};
inline constexpr uintlen_t ferrydeck_lane_to[ferrydeck_lanes] = {
    1, 2, 3, 4, 5, 2, 5, 6, 6, 7, 8, 8, 8, 8};
inline constexpr uintlen_t ferrydeck_lane_cap[ferrydeck_lanes] = {
    5, 4, 3, 3, 2, 2, 3, 2, 3, 2, 4, 3, 3, 2};

inline void ferrydeck_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string ferrydeck_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct ferrydeck_state_t {
  std::array<uintlen_t, ferrydeck_lanes> cap{};
  uintlen_t cursor{0};
  bool storm{false};
  bool cut_view{false};
  std::string msg{"the lanes are open -- every key re-answers the flow"};
  bool quit{};
  uintlen_t tick{};
};

inline void ferrydeck_load(ferrydeck_state_t &st) noexcept {
  for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane)
    st.cap[lane] = ferrydeck_lane_cap[lane];
  st.cursor = 0;
  st.storm = false;
  st.cut_view = false;
  st.msg = "the lanes are open -- every key re-answers the flow";
  st.quit = false;
}

inline uintlen_t ferrydeck_lane_capacity(const ferrydeck_state_t &st,
                                         uintlen_t lane) noexcept {
  const uintlen_t base = st.cap[lane];
  if (!st.storm || base == 0)
    return base;
  return base - uintlen_t(1);
}

// the live recompute : the lib dinic + the st-min-cut over the CURRENT
// lane capacities . pure function of the state ( no mutation ) .
struct ferrydeck_view_t {
  uintlen_t flow{};
  std::vector<uintlen_t> edge_flow{};
  std::vector<char> cut_side{};
  uintlen_t cut_weight{};
  std::vector<uintlen_t> crossing{};
  uintlen_t vessels{};
  uintlen_t closed{};
};

inline void ferrydeck_recompute(const ferrydeck_state_t &st,
                                ferrydeck_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows(ferrydeck_nodes);
  for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane)
    rows[ferrydeck_lane_from[lane]].push_back(ferrydeck_lane_to[lane]);
  const auto forest = make_basic_forest(rows);
  std::vector<uintlen_t> caps(ferrydeck_lanes);
  for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane) {
    caps[lane] = ferrydeck_lane_capacity(st, lane);
    v.vessels += caps[lane];
    if (!caps[lane])
      ++v.closed;
  }
  const auto flow_res =
      calculate_maximum_flow(ferrydeck_source, ferrydeck_sink, forest, caps);
  const auto cut_res =
      calculate_st_min_cut(ferrydeck_source, ferrydeck_sink, forest, caps);
  v.flow = uintlen_t(flow_res.flow);
  v.edge_flow.clear();
  for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane)
    v.edge_flow.push_back(uintlen_t(flow_res.edge_flow[lane]));
  v.cut_side = flow_res.cut_side;
  v.cut_weight = uintlen_t(cut_res.weight);
  v.crossing = cut_res.cut_edges;
}

inline std::string ferrydeck_digest(const ferrydeck_state_t &st,
                                    const ferrydeck_view_t &v) noexcept {
  std::string out = "[D] f";
  out += std::to_string(unsigned(v.flow));
  out += " b";
  out += std::to_string(unsigned(v.vessels));
  out += " z";
  out += std::to_string(unsigned(v.closed));
  out += " k";
  out += std::to_string(unsigned(st.cursor));
  out += " s";
  out += std::to_string(unsigned(st.storm ? 1u : 0u));
  out += " m";
  out += std::to_string(unsigned(st.cut_view ? 1u : 0u));
  return out;
}

inline void ferrydeck_apply_key(ferrydeck_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'j') {
    st.cursor = (st.cursor + uintlen_t(1)) % ferrydeck_lanes;
    st.msg = "lane e" + std::to_string(unsigned(st.cursor)) +
             " under the "
             "cursor";
    return;
  }
  if (key == 'k') {
    st.cursor = (st.cursor + ferrydeck_lanes - uintlen_t(1)) % ferrydeck_lanes;
    st.msg = "lane e" + std::to_string(unsigned(st.cursor)) +
             " under the "
             "cursor";
    return;
  }
  if (key == '+') {
    ++st.cap[st.cursor];
    st.msg = "a vessel joins lane e" + std::to_string(unsigned(st.cursor)) +
             " ( cap " + std::to_string(unsigned(st.cap[st.cursor])) + " )";
    return;
  }
  if (key == '-') {
    if (st.cap[st.cursor]) {
      --st.cap[st.cursor];
      st.msg = "a vessel leaves lane e" + std::to_string(unsigned(st.cursor)) +
               " ( cap " + std::to_string(unsigned(st.cap[st.cursor])) + " )";
    } else {
      st.msg =
          "lane e" + std::to_string(unsigned(st.cursor)) + " is already bare";
    }
    return;
  }
  if (key == 'x') {
    if (st.cap[st.cursor]) {
      st.cap[st.cursor] = 0;
      st.msg = "lane e" + std::to_string(unsigned(st.cursor)) +
               " is closed -- no vessel sails it";
    } else {
      st.cap[st.cursor] = ferrydeck_lane_cap[st.cursor];
      st.msg = "lane e" + std::to_string(unsigned(st.cursor)) +
               " reopens at its charted capacity";
    }
    return;
  }
  if (key == 't') {
    st.storm = !st.storm;
    st.msg = st.storm ? "the storm season -- every lane loses one vessel"
                      : "the weather clears -- the lanes are whole again";
    return;
  }
  if (key == 'm') {
    st.cut_view = !st.cut_view;
    st.msg = st.cut_view ? "the cut view -- the crossing lanes of the min cut"
                         : "the flow view -- the vessels sailed per lane";
    return;
  }
  if (key == 'r') {
    ferrydeck_load(st);
    st.msg = "the chart resets -- the opening lanes";
    return;
  }
}

inline void ferrydeck_render(const ferrydeck_state_t &st,
                             std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "FERRYDECK -- ferry routing, the max flow re-answers ";
  title += pulse[st.tick % 4];
  ferrydeck_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                             title.size(), title),
                out);
  ferrydeck_pad(
      " keys: j/k=lane +/-=vessel x=close t=storm m=cut/flow r=reset q=quit",
      out);
  ferrydeck_view_t v;
  ferrydeck_recompute(st, v);
  std::string hud = ferrydeck_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " flow {} of {} vessels  lanes closed {}  cut weight {}  storm {}">(),
      unsigned(v.flow), unsigned(v.vessels), unsigned(v.closed),
      unsigned(v.cut_weight), unsigned(st.storm ? 1u : 0u)));
  ferrydeck_pad(" " + hud, out);
  ferrydeck_pad(std::string(" >> ") + st.msg, out);
  // the lane table : 14 rows , one per lane
  for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane) {
    const uintlen_t capacity = ferrydeck_lane_capacity(st, lane);
    const uintlen_t sailed = v.edge_flow[lane];
    std::string line = " ";
    line += lane == st.cursor ? '>' : ' ';
    line += "e" + std::to_string(unsigned(lane)) + " " +
            ferrydeck_node_name[ferrydeck_lane_from[lane]] + ">" +
            ferrydeck_node_name[ferrydeck_lane_to[lane]] + " cap ";
    line += std::string(2 - (capacity < 10 ? 1 : 2), ' ') +
            std::to_string(unsigned(capacity));
    line += " sail ";
    line += std::string(2 - (sailed < 10 ? 1 : 2), ' ') +
            std::to_string(unsigned(sailed));
    line += " ";
    const uintlen_t width = 34;
    for (uintlen_t col = 0; col < width; ++col) {
      if (col < capacity)
        line += col < sailed ? '#' : '.';
      else
        line += capacity ? ' ' : 'x';
    }
    if (st.cut_view) {
      bool crosses = false;
      for (uintlen_t cross : v.crossing)
        if (cross == lane)
          crosses = true;
      line += crosses ? " CUT" : "";
    }
    ferrydeck_pad(line, out);
  }
  {
    std::string line = " cut side:";
    for (uintlen_t node = 0; node < ferrydeck_nodes; ++node)
      if (v.cut_side[node])
        line += std::string(" ") + ferrydeck_node_name[node];
    ferrydeck_pad(line, out);
  }
  {
    std::string line = " crossing lanes:";
    if (v.crossing.empty()) {
      line += " (none -- every lane into T is the cut)";
    } else {
      for (uintlen_t idx = 0; idx < v.crossing.size(); ++idx) {
        line += " e" + std::to_string(unsigned(v.crossing[idx]));
        if (idx + uintlen_t(1) < v.crossing.size())
          line += ',';
      }
      line += "  (weight " + std::to_string(unsigned(v.cut_weight)) + ")";
    }
    ferrydeck_pad(line, out);
  }
  ferrydeck_pad(
      " storm trims every lane by one vessel ; a closed lane carries nothing",
      out);
  ferrydeck_pad(" legend: # sailed vessel . idle slot x closed lane CUT = "
                "min-cut crossing",
                out);
  ferrydeck_pad(" ops: '+'/'-' move a vessel onto/off the cursor lane , 'x' "
                "closes it",
                out);
  ferrydeck_pad(" " + ferrydeck_digest(st, v), out);
  while (out.size() < ferrydeck_frame_bytes)
    ferrydeck_pad("", out);
  out.resize(ferrydeck_frame_bytes);
}

} // namespace ferrydeck_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_ferrydeck_app() noexcept {
  ferrydeck_detail::ferrydeck_state_t st{};
  ferrydeck_detail::ferrydeck_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      ferrydeck_detail::ferrydeck_apply_key(st, key);
    ++st.tick;
    ferrydeck_detail::ferrydeck_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "FERRYDECK closed -- the harbor keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace ferrydeck_detail {

inline bool ferrydeck_audit_frames(const std::string &frames,
                                   uintlen_t expect_count,
                                   const char *&why) noexcept {
  why = "";
  if (frames.size() % ferrydeck_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / ferrydeck_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * ferrydeck_frame_bytes, ferrydeck_frame_bytes);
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

inline std::string ferrydeck_last_digest(const std::string &frames) noexcept {
  if (frames.size() < ferrydeck_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - ferrydeck_frame_bytes,
                                         ferrydeck_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t ferrydeck_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// ---------------------------------------------------------------------
// the independent network oracle ( the fuzz oracle ) : edmonds-karp on a
// hand-rolled residual adjacency , no shared code with the lib ' s dinic .
// answers the flow value and the reachable source side of the final
// residual ( the minimum cut 's own side ) .
struct ferrydeck_ek_t {
  uintlen_t flow{};
  std::vector<char> side{};
};

inline ferrydeck_ek_t ferrydeck_edmonds_karp(uintlen_t node_count,
                                             const std::vector<uintlen_t> &from,
                                             const std::vector<uintlen_t> &to,
                                             const std::vector<uintlen_t> &caps,
                                             uintlen_t source,
                                             uintlen_t sink) noexcept {
  ferrydeck_ek_t res{};
  res.side.assign(node_count, 0);
  const uintlen_t m = uintlen_t(caps.size());
  // arcs : 2i forward , 2i^1 back , flat lists per node
  std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> adj(node_count);
  for (uintlen_t e = 0; e < m; ++e) {
    adj[from[e]].push_back({to[e], uintlen_t(2) * e});
    adj[to[e]].push_back({from[e], uintlen_t(2) * e + uintlen_t(1)});
  }
  std::vector<uintlen_t> headroom(uintlen_t(2) * m);
  for (uintlen_t e = 0; e < m; ++e)
    headroom[uintlen_t(2) * e] = caps[e];
  for (;;) {
    std::vector<uintlen_t> parent_arc(node_count, uintlen_t(-1));
    std::vector<uintlen_t> queue;
    queue.push_back(source);
    parent_arc[source] = uintlen_t(-2);
    for (uintlen_t head = 0;
         head < queue.size() && parent_arc[sink] == uintlen_t(-1); ++head) {
      const uintlen_t node = queue[head];
      for (const std::pair<uintlen_t, uintlen_t> &arc : adj[node]) {
        if (!headroom[arc.second])
          continue;
        if (parent_arc[arc.first] != uintlen_t(-1))
          continue;
        parent_arc[arc.first] = arc.second;
        queue.push_back(arc.first);
      }
    }
    if (parent_arc[sink] == uintlen_t(-1))
      break;
    uintlen_t bottleneck = uintlen_t(-1);
    for (uintlen_t node = sink; node != source;) {
      const uintlen_t arc = parent_arc[node];
      if (headroom[arc] < bottleneck)
        bottleneck = headroom[arc];
      const uintlen_t tail = arc % uintlen_t(2) ? to[arc / uintlen_t(2)]
                                                : from[arc / uintlen_t(2)];
      node = tail;
    }
    for (uintlen_t node = sink; node != source;) {
      const uintlen_t arc = parent_arc[node];
      headroom[arc] -= bottleneck;
      headroom[arc ^ uintlen_t(1)] += bottleneck;
      const uintlen_t tail2 = arc % uintlen_t(2) ? to[arc / uintlen_t(2)]
                                                 : from[arc / uintlen_t(2)];
      node = tail2;
    }
    res.flow += bottleneck;
  }
  // the reachable side of the final residual = the min cut 's source side
  std::vector<uintlen_t> stack;
  stack.push_back(source);
  res.side[source] = 1;
  while (!stack.empty()) {
    const uintlen_t node = stack.back();
    stack.pop_back();
    for (const std::pair<uintlen_t, uintlen_t> &arc : adj[node]) {
      if (!headroom[arc.second] || res.side[arc.first])
        continue;
      res.side[arc.first] = 1;
      stack.push_back(arc.first);
    }
  }
  return res;
}

// the independent replay model : mirrors the app 's state machine but
// computes the flow with edmonds-karp above .
struct ferrydeck_model_t {
  std::array<uintlen_t, ferrydeck_lanes> cap{};
  uintlen_t cursor{0};
  bool storm{false};
  bool cut_view{false};

  void load() {
    for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane)
      cap[lane] = ferrydeck_lane_cap[lane];
    cursor = 0;
    storm = false;
    cut_view = false;
  }
  uintlen_t lane_capacity(uintlen_t lane) const {
    const uintlen_t base = cap[lane];
    if (!storm || base == 0)
      return base;
    return base - uintlen_t(1);
  }
  void key(char k) {
    if (k == 'j') {
      cursor = (cursor + uintlen_t(1)) % ferrydeck_lanes;
      return;
    }
    if (k == 'k') {
      cursor = (cursor + ferrydeck_lanes - uintlen_t(1)) % ferrydeck_lanes;
      return;
    }
    if (k == '+') {
      ++cap[cursor];
      return;
    }
    if (k == '-') {
      if (cap[cursor])
        --cap[cursor];
      return;
    }
    if (k == 'x') {
      cap[cursor] = cap[cursor] ? 0 : ferrydeck_lane_cap[cursor];
      return;
    }
    if (k == 't') {
      storm = !storm;
      return;
    }
    if (k == 'm') {
      cut_view = !cut_view;
      return;
    }
    if (k == 'r') {
      load();
      return;
    }
  }
  std::string digest() const {
    std::vector<uintlen_t> from(ferrydeck_lanes), to(ferrydeck_lanes),
        caps(ferrydeck_lanes);
    for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane) {
      from[lane] = ferrydeck_lane_from[lane];
      to[lane] = ferrydeck_lane_to[lane];
      caps[lane] = lane_capacity(lane);
    }
    const ferrydeck_ek_t ek = ferrydeck_edmonds_karp(
        ferrydeck_nodes, from, to, caps, ferrydeck_source, ferrydeck_sink);
    uintlen_t vessels{};
    uintlen_t closed{};
    for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane) {
      vessels += caps[lane];
      if (!caps[lane])
        ++closed;
    }
    std::string out = "[D] f";
    out += std::to_string(unsigned(ek.flow));
    out += " b";
    out += std::to_string(unsigned(vessels));
    out += " z";
    out += std::to_string(unsigned(closed));
    out += " k";
    out += std::to_string(unsigned(cursor));
    out += " s";
    out += std::to_string(unsigned(storm ? 1u : 0u));
    out += " m";
    out += std::to_string(unsigned(cut_view ? 1u : 0u));
    return out;
  }
};

} // namespace ferrydeck_detail

// >= 1000 deterministic seeded checks : the lib dinic vs the edmonds-karp
// oracle on random lane networks , plus random key scripts replayed
// through the real app and the independent model .
inline int run_ferrydeck_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace ferrydeck_detail;
  uint64_t state = seed ? seed : 0x666572723148ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  // arm A : random lane networks -- the lib dinic vs the edmonds-karp oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(4 + ferrydeck_next(state) % 9u);
    // the lanes are generated per tail so the row-major flattening IS the
    // lane id order ( the lib ' s edge id = the slot in the rows )
    std::vector<uintlen_t> per_tail(n, 0);
    uintlen_t m = 0;
    for (uintlen_t u = 0; u < n; ++u) {
      per_tail[u] = uintlen_t(ferrydeck_next(state) % 5u);
      m += per_tail[u];
    }
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uintlen_t> from(m), to(m), caps(m);
    uintlen_t e = 0;
    for (uintlen_t u = 0; u < n; ++u) {
      rows[u].reserve(per_tail[u]);
      for (uintlen_t pick = 0; pick < per_tail[u]; ++pick) {
        const uintlen_t v = uintlen_t(ferrydeck_next(state) % n);
        from[e] = u;
        to[e] = u == v ? (v + uintlen_t(1)) % n : v; // no self loops here
        caps[e] = uintlen_t(ferrydeck_next(state) % 10u);
        rows[u].push_back(to[e]);
        ++e;
      }
    }
    const uintlen_t source = 0;
    const uintlen_t sink = n - uintlen_t(1);
    const auto forest = make_basic_forest(rows);
    const auto res = calculate_maximum_flow(source, sink, forest, caps);
    const auto cut = calculate_st_min_cut(source, sink, forest, caps);
    const ferrydeck_ek_t ek =
        ferrydeck_edmonds_karp(n, from, to, caps, source, sink);
    ++checks;
    if (uintlen_t(res.flow) != ek.flow)
      ++fails;
    ++checks;
    if (uintlen_t(cut.weight) != uintlen_t(res.flow))
      ++fails;
    ++checks;
    if (res.cut_side != ek.side)
      ++fails;
    // conservation at every internal node + the bounds on every lane
    bool sane = true;
    for (uintlen_t node = 0; node < n; ++node) {
      uintlen_t in_flow{}, out_flow{};
      for (uintlen_t edge = 0; edge < m; ++edge) {
        if (uintlen_t(res.edge_flow[edge]) > caps[edge])
          sane = false;
        if (to[edge] == node)
          in_flow += uintlen_t(res.edge_flow[edge]);
        if (from[edge] == node)
          out_flow += uintlen_t(res.edge_flow[edge]);
      }
      if (node != source && node != sink && in_flow != out_flow)
        sane = false;
    }
    ++checks;
    if (!sane)
      ++fails;
    // every min-cut crossing lane is saturated
    bool saturated = true;
    for (uintlen_t idx = 0; idx < cut.cut_edges.size(); ++idx) {
      const uintlen_t cut_e = cut.cut_edges[idx];
      if (res.cut_side[from[cut_e]] && !res.cut_side[to[cut_e]] &&
          uintlen_t(res.edge_flow[cut_e]) != caps[cut_e])
        saturated = false;
    }
    ++checks;
    if (!saturated)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "jk+-xtmr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    ferrydeck_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + ferrydeck_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(ferrydeck_next(state) % key_bag.size())];
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (ferrydeck_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!ferrydeck_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("ferrydeck self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib flow 's answers , the
// input-driven transitions , the frame discipline .
inline bool run_ferrydeck_facts() noexcept {
  using namespace ferrydeck_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("ferrydeck: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  // the opening chart : the lib dinic 's pinned answer
  {
    ferrydeck_state_t st;
    ferrydeck_load(st);
    ferrydeck_view_t v;
    ferrydeck_recompute(st, v);
    fact(v.flow == 11 && v.cut_weight == 11 && v.vessels == 41 && v.closed == 0,
         "the opening chart carries 11 vessels at the min cut ( 41 berthed )");
    uintlen_t into_sink{};
    for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane)
      if (ferrydeck_lane_to[lane] == ferrydeck_sink)
        into_sink += v.edge_flow[lane];
    fact(into_sink == v.flow,
         "the lanes into T sum to the flow value ( the sink audit )");
    bool sane = true;
    for (uintlen_t node = 1; node + 1 < ferrydeck_nodes; ++node) {
      uintlen_t in_flow{}, out_flow{};
      for (uintlen_t lane = 0; lane < ferrydeck_lanes; ++lane) {
        if (ferrydeck_lane_to[lane] == node)
          in_flow += v.edge_flow[lane];
        if (ferrydeck_lane_from[lane] == node)
          out_flow += v.edge_flow[lane];
      }
      sane = sane && in_flow == out_flow;
    }
    fact(sane, "conservation holds at every pier and every stop");
    fact(v.cut_side[0] && !v.cut_side[ferrydeck_sink] &&
             uintlen_t(v.crossing.size()) >= 1,
         "the cut side holds the mainland and never the port T");
    bool saturated = true;
    for (uintlen_t lane : v.crossing)
      if (v.edge_flow[lane] != ferrydeck_lane_capacity(st, lane))
        saturated = false;
    fact(saturated, "every crossing lane of the min cut is saturated");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b41 z0 k0 s0 m0",
         "the opening digest : flow 11 over 41 berthed vessels");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "j", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b41 z0 k1 s0 m0",
         "a single 'j' : the cursor walks to lane e1");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjjjjjjjjjjjjjjjjjk", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b41 z0 k3 s0 m0",
         "eighteen 'j' and a 'k' : the cursor wraps to lane e3");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "+", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b42 z0 k0 s0 m0",
         "a '+' on the S>A lane : the flow holds 11 ( the cut sits deeper )");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "++++", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b45 z0 k0 s0 m0",
         "four '+' : the flow saturates at 11 , the berths grow to 45");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "-----", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f7 b36 z1 k0 s0 m0",
         "five '-' : the S>A lane narrows to zero , the flow drops to 7");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "------", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f7 b36 z1 k0 s0 m0",
         "a sixth '-' refuses -- the lane is already bare");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f7 b36 z1 k0 s0 m0",
         "an 'x' closes the S>A lane : the flow starves to 7");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xx", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b41 z0 k0 s0 m0",
         "a second 'x' reopens the lane -- the opening flow returns");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjxx", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b41 z0 k2 s0 m0",
         "closing the S>C lane ( e2 ) : the piers absorb it , the flow holds "
         "11");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "t", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f7 b27 z0 k0 s1 m0",
         "the storm trims every lane : the flow falls to 7");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tt", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b41 z0 k0 s0 m0",
         "a second 't' clears the weather -- the opening flow returns");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "m", 0, frames);
    fact(ferrydeck_last_digest(frames) == "[D] f11 b41 z0 k0 s0 m1",
         "a single 'm' flips the cut view flag ( m1 )");
  }
  {
    // the edmonds-karp oracle agrees with the dinic on the chart states
    ferrydeck_model_t model;
    model.load();
    fact(model.digest() == "[D] f11 b41 z0 k0 s0 m0",
         "the independent edmonds-karp answers the opening flow 11");
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjj+xt-", 0, frames);
    ferrydeck_model_t model2;
    model2.load();
    model2.key('j');
    model2.key('j');
    model2.key('j');
    model2.key('+');
    model2.key('x');
    model2.key('t');
    model2.key('-');
    fact(ferrydeck_last_digest(frames) == model2.digest(),
         "the oracle model reproduces the scripted digest");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_ferrydeck_app();
    tui_app_t app_b = make_ferrydeck_app();
    tui_app_t app_c = make_ferrydeck_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "x", 2, fa);
    tui_host_t::run_scripted(app_b, "+", 2, fb);
    tui_host_t::run_scripted(app_c, "t", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts x / + / t render three different frame streams");
    tui_app_t app_d = make_ferrydeck_app();
    tui_app_t app_e = make_ferrydeck_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "m", 2, fd);
    tui_host_t::run_scripted(app_e, "j", 2, fe);
    fact(fd != fe, "script m vs script j differ ( view vs cursor )");
    tui_app_t app_f = make_ferrydeck_app();
    tui_app_t app_g = make_ferrydeck_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "k", 2, ff);
    tui_host_t::run_scripted(app_g, "jjjjjjjjjjjjjj", 2, fg);
    fact(ff != fg, "script k vs script jjjjjjjjjjjjjj differ ( wrap )");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_ferrydeck_app();
    tui_app_t app_b = make_ferrydeck_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "jj+x-tm", 4, frames_a);
    tui_host_t::run_scripted(app_b, "jj+x-tm", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(ferrydeck_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * ferrydeck_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, ferrydeck_frame_bytes);
    fact(first != frames.substr(3 * ferrydeck_frame_bytes) &&
             ferrydeck_last_digest(frames) == ferrydeck_last_digest(first),
         "idle frames animate ( the pulse turns ) but the digest holds");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_ferrydeck_app();
    std::string capture;
    host_a.run_piped(app, "xq", 2, capture);
    const bool whole = capture.size() >= ferrydeck_frame_bytes;
    fact(whole && capture.substr(capture.size() - ferrydeck_frame_bytes)
                          .compare(0, 7, "\x1b[2J\x1b[H") == 0,
         "the piped capture ends in a whole frame ( both queues live )");
    const std::string tail =
        whole ? capture.substr(capture.size() - ferrydeck_frame_bytes)
              : std::string();
    fact(whole && tail.find("FERRYDECK closed") != std::string::npos,
         "the piped capture ends in the FERRYDECK goodbye frame");
    fact(whole && tail.find("flow 7") != std::string::npos,
         "the piped 'x' ride shows the starved flow 7 in the HUD");
  }
  {
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "tq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step ( the goodbye frame is the last )");
  }
  {
    // the lib 's direct contract on a scratch network : parallel lanes
    std::vector<std::vector<uintlen_t>> rows{{1, 1}, {2}, {}};
    const auto forest = make_basic_forest(rows);
    const auto res = calculate_maximum_flow(uintlen_t(0), uintlen_t(2), forest,
                                            std::vector<uintlen_t>{3, 1, 2});
    fact(uintlen_t(res.flow) == 2 &&
             uintlen_t(res.edge_flow[0]) + uintlen_t(res.edge_flow[1]) == 2 &&
             uintlen_t(res.edge_flow[2]) == 2,
         "parallel lanes feed the narrow lane : the flow is 2 , both split "
         "into node 1");
    const auto cut = calculate_st_min_cut(uintlen_t(0), uintlen_t(2), forest,
                                          std::vector<uintlen_t>{3, 1, 2});
    fact(uintlen_t(cut.weight) == 2 && cut.cut_edges.size() == 1 &&
             cut.cut_edges[0] == 2 && cut.source_side[0] && cut.source_side[1],
         "the min cut of the scratch network is the single narrow lane e2");
  }
  {
    // closing every lane out of the mainland starves the whole board
    tui_app_t app = make_ferrydeck_app();
    std::string frames;
    tui_host_t::run_scripted(app, "xjxjx", 0, frames);
    const std::string starved = ferrydeck_last_digest(frames);
    fact(starved == "[D] f0 b29 z3 k2 s0 m0",
         "closing all three mainland lanes : the flow starves to zero");
    tui_app_t app2 = make_ferrydeck_app();
    std::string frames2;
    tui_host_t::run_scripted(app2, "xjxjxr", 0, frames2);
    fact(ferrydeck_last_digest(frames2) == "[D] f11 b41 z0 k0 s0 m0",
         "'r' after the starvation restores the opening flow 11");
  }
  std::printf("ferrydeck: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_h_usage_ferrydeck(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_ferrydeck_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_ferrydeck_FILE_
