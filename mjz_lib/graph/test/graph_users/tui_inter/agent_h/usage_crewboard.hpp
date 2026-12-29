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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_crewboard_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_crewboard_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/schedule.hpp"
#include "../../../tui_host.hpp"

// OPERATIONS DECK project 1 -- CREWBOARD ( agent_h , the schedule face ) :
// a crew dispatcher . the keyboard IS the yard office : keys add jobs to the
// roster , stretch a job ' s latency , toggle wait-pairs , hire/fire hands
// and cranes -- and EVERY action re-runs the lib ' s critical-path LIST
// scheduler from scratch ( calculate_critical_path_list_schedule : the scc
// filter for dependence-cycle jobs , the reverse-kahn critical-path
// priorities , the binary-heap ready list , the flat unit arena with the
// nth_element free-time probe ) so the whole start/finish/makespan table and
// the critical chain re-answer live under the keys . make a dependence
// cycle and the scc filter turns those jobs STUCK on the spot ; fire a hand
// and the makespan stretches . the app state rides the std::function ' s
// captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace crewboard_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t crewboard_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t crewboard_base_jobs = 10;
inline constexpr uintlen_t crewboard_template_jobs = 4;
inline constexpr uintlen_t crewboard_max_jobs =
    crewboard_base_jobs + crewboard_template_jobs;

struct crewboard_job_t {
  std::string name{};
  uintlen_t lat{};
  std::vector<uintlen_t> deps{};
  uintlen_t hands{};
  uintlen_t crane{};
};

inline constexpr const char *crewboard_template_name[crewboard_template_jobs] =
    {"pant", "flag", "carg", "dock"};
inline constexpr uintlen_t crewboard_template_lat[crewboard_template_jobs] = {
    3, 1, 4, 2};
inline constexpr uintlen_t crewboard_template_hands[crewboard_template_jobs] = {
    1, 1, 2, 1};
inline constexpr uintlen_t crewboard_template_crane[crewboard_template_jobs] = {
    0, 0, 1, 0};
inline constexpr uintlen_t crewboard_template_deps[crewboard_template_jobs][1] =
    {{8}, {crewboard_max_jobs}, {2}, {6}};
// the sentinel { crewboard_max_jobs } marks the empty wait set ( a brace
// init of { } inside the array would read as { 0 } ) -- the loader drops it .

struct crewboard_state_t {
  std::vector<crewboard_job_t> jobs{};
  uintlen_t hands_cap{3};
  uintlen_t crane_cap{1};
  uintlen_t cursor{0};
  uintlen_t added{0};
  bool gantt{false};
  std::string msg{"the board is live -- every key re-answers the schedule"};
  bool quit{};
  uintlen_t tick{};
};

inline void crewboard_load(crewboard_state_t &st) noexcept {
  st.jobs.clear();
  const char *names[crewboard_base_jobs] = {"load", "fuel",  "pack", "mast",
                                            "deck", "spars", "rigg", "sign",
                                            "chck", "vend"};
  const uintlen_t lats[crewboard_base_jobs] = {3, 2, 4, 5, 3, 2, 6, 1, 2, 1};
  const uintlen_t handss[crewboard_base_jobs] = {2, 1, 2, 1, 2, 1, 2, 1, 2, 1};
  const uintlen_t cranes[crewboard_base_jobs] = {0, 0, 0, 1, 0, 1, 1, 0, 0, 0};
  const uintlen_t dep_count[crewboard_base_jobs] = {0, 0, 2, 0, 1,
                                                    1, 2, 1, 2, 0};
  const uintlen_t dep_list[crewboard_base_jobs][2] = {
      {crewboard_max_jobs, crewboard_max_jobs},
      {crewboard_max_jobs, crewboard_max_jobs},
      {0, 1},
      {crewboard_max_jobs, crewboard_max_jobs},
      {3, crewboard_max_jobs},
      {3, crewboard_max_jobs},
      {4, 5},
      {2, crewboard_max_jobs},
      {6, 7},
      {crewboard_max_jobs, crewboard_max_jobs}};
  for (uintlen_t idx = 0; idx < crewboard_base_jobs; ++idx) {
    crewboard_job_t job{};
    job.name = names[idx];
    job.lat = lats[idx];
    job.hands = handss[idx];
    job.crane = cranes[idx];
    for (uintlen_t d = 0; d < dep_count[idx]; ++d)
      if (dep_list[idx][d] < crewboard_max_jobs)
        job.deps.push_back(dep_list[idx][d]);
    st.jobs.push_back(job);
  }
  st.hands_cap = 3;
  st.crane_cap = 1;
  st.cursor = 0;
  st.added = 0;
  st.gantt = false;
  st.msg = "the board is live -- every key re-answers the schedule";
  st.quit = false;
}

inline uintlen_t
crewboard_max_hands_need(const crewboard_state_t &st) noexcept {
  uintlen_t need{};
  for (const crewboard_job_t &job : st.jobs)
    if (job.hands > need)
      need = job.hands;
  return need;
}

inline uintlen_t
crewboard_max_crane_need(const crewboard_state_t &st) noexcept {
  uintlen_t need{};
  for (const crewboard_job_t &job : st.jobs)
    if (job.crane > need)
      need = job.crane;
  return need;
}

inline void crewboard_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string crewboard_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

// the live recompute : the lib ' s critical-path list scheduler over the
// CURRENT roster . pure function of the state ( no mutation ) .
struct crewboard_view_t {
  std::vector<uintlen_t> order{};
  std::vector<uintlen_t> start{};
  uintlen_t makespan{};
  std::vector<uintlen_t> unsched{};
};

inline void crewboard_recompute(const crewboard_state_t &st,
                                crewboard_view_t &v) noexcept {
  const uintlen_t n = uintlen_t(st.jobs.size());
  v.order.clear();
  v.start.clear();
  v.unsched.clear();
  v.makespan = 0;
  if (!n)
    return;
  std::vector<std::vector<uintlen_t>> rows(n);
  for (uintlen_t job = 0; job < n; ++job)
    rows[job] = st.jobs[job].deps;
  const auto forest = make_basic_forest(rows);
  auto res = calculate_critical_path_list_schedule(
      forest, [&st](uintlen_t node) noexcept { return st.jobs[node].lat; },
      uintlen_t(2),
      [&st](uintlen_t node, uintlen_t seat) noexcept {
        return seat == 0 ? st.jobs[node].hands : st.jobs[node].crane;
      },
      [&st](uintlen_t seat) noexcept {
        return seat == 0 ? st.hands_cap : st.crane_cap;
      },
      [](uintlen_t, uintlen_t) noexcept {},
      [&v](uintlen_t node) noexcept { v.unsched.push_back(node); });
  v.order = std::move(std::get<0>(res));
  v.start = std::move(std::get<1>(res));
  v.makespan = std::get<2>(res);
}

inline std::string crewboard_digest(const crewboard_state_t &st,
                                    const crewboard_view_t &v) noexcept {
  uintlen_t start_sum{};
  for (uintlen_t idx = 0; idx < v.order.size(); ++idx)
    start_sum += v.start[v.order[idx]];
  uintlen_t order_sum{};
  for (uintlen_t idx = 0; idx < v.order.size(); ++idx)
    order_sum += (v.order[idx] + uintlen_t(1)) * (idx + uintlen_t(1));
  std::string out = "[D] n";
  out += std::to_string(unsigned(st.jobs.size()));
  out += " m";
  out += std::to_string(unsigned(v.makespan));
  out += " s";
  out += std::to_string(unsigned(v.order.size()));
  out += " u";
  out += std::to_string(unsigned(v.unsched.size()));
  out += " w";
  out += std::to_string(unsigned(start_sum));
  out += " x";
  out += std::to_string(unsigned(order_sum));
  out += " h";
  out += std::to_string(unsigned(st.hands_cap));
  out += " c";
  out += std::to_string(unsigned(st.crane_cap));
  out += " k";
  out += std::to_string(unsigned(st.cursor));
  out += " a";
  out += std::to_string(unsigned(st.added));
  out += " g";
  out += std::to_string(unsigned(st.gantt ? 1u : 0u));
  return out;
}

inline bool crewboard_dep_has(const crewboard_job_t &job,
                              uintlen_t dep) noexcept {
  for (uintlen_t have : job.deps)
    if (have == dep)
      return true;
  return false;
}

inline uintlen_t crewboard_dep_index(const crewboard_job_t &job,
                                     uintlen_t dep) noexcept {
  for (uintlen_t idx = 0; idx < job.deps.size(); ++idx)
    if (job.deps[idx] == dep)
      return idx;
  return uintlen_t(job.deps.size());
}

inline void crewboard_apply_key(crewboard_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  const uintlen_t n = uintlen_t(st.jobs.size());
  if (key == 'j') {
    st.cursor = (st.cursor + uintlen_t(1)) % n;
    st.msg = "cursor -> J" + std::to_string(unsigned(st.cursor));
    return;
  }
  if (key == 'k') {
    st.cursor = (st.cursor + n - uintlen_t(1)) % n;
    st.msg = "cursor -> J" + std::to_string(unsigned(st.cursor));
    return;
  }
  if (key == '+') {
    ++st.jobs[st.cursor].lat;
    st.msg = "J" + std::to_string(unsigned(st.cursor)) + " stretches to " +
             std::to_string(unsigned(st.jobs[st.cursor].lat)) + " cycles";
    return;
  }
  if (key == '-') {
    if (st.jobs[st.cursor].lat > 1) {
      --st.jobs[st.cursor].lat;
      st.msg = "J" + std::to_string(unsigned(st.cursor)) + " tightens to " +
               std::to_string(unsigned(st.jobs[st.cursor].lat)) + " cycles";
    } else {
      st.msg = "a job never takes zero cycles";
    }
    return;
  }
  if (key == 'e') {
    const uintlen_t other = (st.cursor + uintlen_t(1)) % n;
    crewboard_job_t &job = st.jobs[st.cursor];
    if (crewboard_dep_has(job, other)) {
      job.deps.erase(job.deps.begin() + std::vector<uintlen_t>::difference_type(
                                            crewboard_dep_index(job, other)));
      st.msg = "J" + std::to_string(unsigned(st.cursor)) + " no longer waits";
    } else {
      job.deps.push_back(other);
      std::ranges::sort(job.deps);
      st.msg = "J" + std::to_string(unsigned(st.cursor)) + " waits for J" +
               std::to_string(unsigned(other));
    }
    return;
  }
  if (key == 'a') {
    if (st.added >= crewboard_template_jobs) {
      st.msg = "the template roster is spent";
      return;
    }
    crewboard_job_t job{};
    job.name = crewboard_template_name[st.added];
    job.lat = crewboard_template_lat[st.added];
    job.hands = crewboard_template_hands[st.added];
    job.crane = crewboard_template_crane[st.added];
    if (crewboard_template_deps[st.added][0] != crewboard_max_jobs)
      job.deps.push_back(crewboard_template_deps[st.added][0]);
    st.jobs.push_back(job);
    ++st.added;
    st.msg = job.name + " joins the board as J" +
             std::to_string(unsigned(st.jobs.size() - uintlen_t(1)));
    return;
  }
  if (key == 'u') {
    ++st.hands_cap;
    st.msg = "a hand is hired -- " + std::to_string(unsigned(st.hands_cap)) +
             " on the floor";
    return;
  }
  if (key == 'f') {
    if (st.hands_cap > crewboard_max_hands_need(st)) {
      --st.hands_cap;
      st.msg = "a hand is let go -- " + std::to_string(unsigned(st.hands_cap)) +
               " on the floor";
    } else {
      st.msg = "the live jobs already need every hand";
    }
    return;
  }
  if (key == 'c') {
    ++st.crane_cap;
    st.msg = "a crane swings in -- " + std::to_string(unsigned(st.crane_cap)) +
             " rigged";
    return;
  }
  if (key == 'v') {
    if (st.crane_cap > crewboard_max_crane_need(st)) {
      --st.crane_cap;
      st.msg = "a crane swings out -- " +
               std::to_string(unsigned(st.crane_cap)) + " rigged";
    } else {
      st.msg = "a job already needs every crane";
    }
    return;
  }
  if (key == 'g') {
    st.gantt = !st.gantt;
    st.msg = st.gantt ? "the gantt bars -- the schedule as a timeline"
                      : "the wait table -- the schedule as a roster";
    return;
  }
  if (key == 'r') {
    crewboard_load(st);
    st.msg = "the yard resets -- the opening roster";
    return;
  }
}

inline void crewboard_render(const crewboard_state_t &st,
                             std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "CREWBOARD -- dispatch ops, the critical path ";
  title += pulse[st.tick % 4];
  crewboard_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                             title.size(), title),
                out);
  crewboard_pad(
      " keys: j/k=cur +/-=cycle e=pair a=add u/f=hands c/v=crane g=view "
      "r=reset q=quit",
      out);
  crewboard_view_t v;
  crewboard_recompute(st, v);
  std::string hud = crewboard_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " jobs {}/{}  sched {}  stuck {}  makespan {}  hands {}  crane {}">(),
      unsigned(st.jobs.size()), unsigned(crewboard_max_jobs),
      unsigned(v.order.size()), unsigned(v.unsched.size()),
      unsigned(v.makespan), unsigned(st.hands_cap), unsigned(st.crane_cap)));
  crewboard_pad(" " + hud, out);
  crewboard_pad(std::string(" >> ") + st.msg, out);
  // the critical chain : from the lowest-id job that finishes the makespan ,
  // walk the binding dep ( the greatest finish that equals the start ,
  // ties by the lowest id ) -- display-only logic , pure of the lib call .
  std::vector<uintlen_t> chain{};
  {
    uintlen_t head = crewboard_max_jobs;
    for (uintlen_t node = 0; node < st.jobs.size(); ++node) {
      const uintlen_t slot =
          node < v.start.size() ? v.start[node] : uintlen_t(0);
      if (slot == uintlen_t(-1))
        continue;
      if (st.jobs[node].lat + slot == v.makespan) {
        head = node;
        break;
      }
    }
    std::vector<char> seen(st.jobs.size(), 0);
    while (head < st.jobs.size() && !seen[head]) {
      seen[head] = 1;
      chain.push_back(head);
      const uintlen_t start = v.start[head];
      uintlen_t next = crewboard_max_jobs;
      for (uintlen_t dep : st.jobs[head].deps) {
        if (dep >= st.jobs.size() || v.start[dep] == uintlen_t(-1))
          continue;
        if (v.start[dep] + st.jobs[dep].lat != start)
          continue;
        if (next == crewboard_max_jobs || dep < next)
          next = dep;
      }
      head = next;
    }
  }
  std::vector<char> on_chain(st.jobs.size(), 0);
  for (uintlen_t node : chain)
    on_chain[node] = 1;
  // the table strip : 14 slots , one row per job
  for (uintlen_t row = 0; row < crewboard_max_jobs; ++row) {
    if (row >= st.jobs.size()) {
      crewboard_pad("", out);
      continue;
    }
    const crewboard_job_t &job = st.jobs[row];
    const bool stuck =
        row < v.start.size() ? v.start[row] == uintlen_t(-1) : false;
    std::string line = " ";
    line += row == st.cursor ? '>' : ' ';
    line += on_chain[row] ? '*' : ' ';
    line += "J" + std::to_string(unsigned(row)) + " " + job.name + " lat " +
            std::to_string(unsigned(job.lat)) + " h" +
            std::to_string(unsigned(job.hands)) + " c" +
            std::to_string(unsigned(job.crane));
    if (st.gantt) {
      line += "  ";
      const uintlen_t scale =
          uintlen_t(1) +
          (v.makespan > 60 ? (v.makespan - uintlen_t(1)) / 60 : 0);
      const uintlen_t span = 40;
      uintlen_t pos = 0;
      if (!stuck && row < v.start.size()) {
        const uintlen_t begin = v.start[row] / scale;
        const uintlen_t width =
            job.lat / scale > 0 ? job.lat / scale : uintlen_t(1);
        while (pos < begin && pos < span) {
          line += ' ';
          ++pos;
        }
        while (pos < begin + width && pos < span) {
          line += on_chain[row] ? '#' : '=';
          ++pos;
        }
      }
      while (pos < span) {
        line += ' ';
        ++pos;
      }
      if (stuck)
        line += " STUCK";
      else
        line += " " + std::to_string(unsigned(v.start[row])) + "-" +
                std::to_string(unsigned(v.start[row] + job.lat));
    } else {
      line += " wait ";
      if (job.deps.empty()) {
        line += "-";
      } else {
        for (uintlen_t d = 0; d < job.deps.size(); ++d) {
          if (d)
            line += ',';
          line += "J" + std::to_string(unsigned(job.deps[d]));
        }
      }
      if (stuck)
        line += "  STUCK";
      else
        line += "  run " + std::to_string(unsigned(v.start[row])) + "-" +
                std::to_string(unsigned(v.start[row] + job.lat));
    }
    crewboard_pad(line, out);
  }
  if (!v.unsched.empty()) {
    std::string line = " STUCK (dependence cycle):";
    for (uintlen_t idx = 0; idx < v.unsched.size(); ++idx) {
      line += " J" + std::to_string(unsigned(v.unsched[idx]));
      if (idx + 1 < v.unsched.size())
        line += ',';
    }
    crewboard_pad(line, out);
  } else {
    crewboard_pad(" clean: no dependence cycle holds a job", out);
  }
  {
    std::string line = " chain:";
    if (chain.empty()) {
      line += " (nothing scheduled)";
    } else {
      for (uintlen_t idx = 0; idx < chain.size(); ++idx) {
        if (idx)
          line += " ->";
        line += " J" + std::to_string(unsigned(chain[idx]));
      }
      line += "  (fin " + std::to_string(unsigned(v.makespan)) + ")";
    }
    crewboard_pad(line, out);
  }
  crewboard_pad(" hands " + std::to_string(unsigned(st.hands_cap)) +
                    " unit(s), crane " +
                    std::to_string(unsigned(st.crane_cap)) +
                    " -- 'u/f' hire/let-go a hand, 'c/v' swing a crane",
                out);
  crewboard_pad(
      " legend: > cursor  * critical chain  STUCK = scc-filtered  # chain "
      "bar",
      out);
  crewboard_pad(" ops note: '+'/'-' stretch the selected job, 'e' toggles "
                "the wait pair",
                out);
  crewboard_pad(" " + crewboard_digest(st, v), out);
  while (out.size() < crewboard_frame_bytes)
    crewboard_pad("", out);
  out.resize(crewboard_frame_bytes);
}

} // namespace crewboard_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_crewboard_app() noexcept {
  crewboard_detail::crewboard_state_t st{};
  crewboard_detail::crewboard_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      crewboard_detail::crewboard_apply_key(st, key);
    ++st.tick;
    crewboard_detail::crewboard_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "CREWBOARD closed -- the yard keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace crewboard_detail {

inline bool crewboard_audit_frames(const std::string &frames,
                                   uintlen_t expect_count,
                                   const char *&why) noexcept {
  why = "";
  if (frames.size() % crewboard_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / crewboard_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * crewboard_frame_bytes, crewboard_frame_bytes);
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

inline std::string crewboard_last_digest(const std::string &frames) noexcept {
  if (frames.size() < crewboard_frame_bytes)
    return "";
  const std::string last = frames.substr(frames.size() - crewboard_frame_bytes,
                                         crewboard_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t crewboard_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// ---------------------------------------------------------------------
// the independent scheduler ( the fuzz oracle ) : a hand-rolled list
// scheduler , no shared code with the lib path -- reachability cycle
// detection instead of the scc filter , a relaxation pass instead of
// reverse-kahn priorities , a linear scan instead of the binary heap ,
// a full sort instead of nth_element . same contract , different code .
struct crewboard_oracle_t {
  std::vector<uintlen_t> order{};
  std::vector<uintlen_t> start{};
  uintlen_t makespan{};
  std::vector<uintlen_t> unsched{};
};

inline crewboard_oracle_t
crewboard_oracle_schedule(const std::vector<std::vector<uintlen_t>> &deps,
                          const std::vector<uintlen_t> &lat,
                          const std::vector<uintlen_t> &hands_use,
                          const std::vector<uintlen_t> &crane_use,
                          uintlen_t hands_cap, uintlen_t crane_cap) noexcept {
  crewboard_oracle_t res{};
  const uintlen_t n = uintlen_t(deps.size());
  res.start.assign(n, uintlen_t(-1));
  if (!n)
    return res;
  // users[ i ] lists the nodes that wait for i
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t node = 0; node < n; ++node)
    for (uintlen_t dep : deps[node])
      users[dep].push_back(node);
  // cycle detection : node i is stuck iff i reaches itself through a dep edge
  std::vector<char> stuck(n, 0);
  for (uintlen_t node = 0; node < n; ++node) {
    std::vector<char> reach(n, 0);
    std::vector<uintlen_t> stack;
    for (uintlen_t dep : deps[node]) {
      reach[dep] = 1;
      stack.push_back(dep);
    }
    while (!stack.empty()) {
      const uintlen_t cur = stack.back();
      stack.pop_back();
      for (uintlen_t dep : deps[cur])
        if (!reach[dep]) {
          reach[dep] = 1;
          stack.push_back(dep);
        }
    }
    stuck[node] = reach[node];
  }
  for (uintlen_t node = 0; node < n; ++node)
    if (stuck[node])
      res.unsched.push_back(node);
  // priorities by relaxation : the longest latency chain upward through the
  // schedulable users ( the fixpoint is unique on the acyclic part )
  std::vector<uintlen_t> priority(n, 0);
  for (uintlen_t round = 0; round <= n; ++round) {
    for (uintlen_t node = 0; node < n; ++node) {
      if (stuck[node])
        continue;
      uintlen_t below{};
      for (uintlen_t user : users[node])
        if (!stuck[user] && priority[user] > below)
          below = priority[user];
      priority[node] = below + lat[node];
    }
  }
  // the flat unit arenas ( hands then cranes ) , one row per class
  std::vector<uintlen_t> hand_free(hands_cap, 0);
  std::vector<uintlen_t> crane_free(crane_cap, 0);
  std::vector<uintlen_t> remaining(n, 0);
  for (uintlen_t node = 0; node < n; ++node)
    if (!stuck[node])
      for (uintlen_t dep : deps[node])
        if (!stuck[dep])
          ++remaining[node];
  std::vector<char> done(n, 0);
  for (;;) {
    // the linear scan : the greatest priority , ties by the lowest id
    uintlen_t pick = n;
    for (uintlen_t node = 0; node < n; ++node) {
      if (done[node] || remaining[node] || stuck[node])
        continue;
      if (pick == n || priority[node] > priority[pick])
        pick = node;
    }
    if (pick == n)
      break;
    done[pick] = 1;
    uintlen_t begin{};
    for (uintlen_t dep : deps[pick])
      if (!stuck[dep] && res.start[dep] != uintlen_t(-1)) {
        const uintlen_t fin = res.start[dep] + lat[dep];
        if (fin > begin)
          begin = fin;
      }
    std::vector<uintlen_t> sorted{};
    if (hands_use[pick]) {
      sorted = hand_free;
      std::ranges::sort(sorted);
      if (begin < sorted[hands_use[pick] - uintlen_t(1)])
        begin = sorted[hands_use[pick] - uintlen_t(1)];
    }
    if (crane_use[pick]) {
      sorted = crane_free;
      std::ranges::sort(sorted);
      if (begin < sorted[crane_use[pick] - uintlen_t(1)])
        begin = sorted[crane_use[pick] - uintlen_t(1)];
    }
    uintlen_t taken{};
    for (uintlen_t &free_slot : hand_free) {
      if (taken == hands_use[pick])
        break;
      if (free_slot <= begin) {
        free_slot = begin + lat[pick];
        ++taken;
      }
    }
    taken = 0;
    for (uintlen_t &free_slot : crane_free) {
      if (taken == crane_use[pick])
        break;
      if (free_slot <= begin) {
        free_slot = begin + lat[pick];
        ++taken;
      }
    }
    res.start[pick] = begin;
    res.order.push_back(pick);
    if (begin + lat[pick] > res.makespan)
      res.makespan = begin + lat[pick];
    for (uintlen_t user : users[pick])
      if (!stuck[user] && remaining[user])
        --remaining[user];
  }
  return res;
}

// the independent replay model ( the fuzz oracle 's driver ) : mirrors the
// app 's state machine but computes the schedule with the oracle above .
struct crewboard_model_t {
  std::vector<std::vector<uintlen_t>> deps{};
  std::vector<uintlen_t> lat{};
  std::vector<uintlen_t> hands{};
  std::vector<uintlen_t> crane{};
  uintlen_t hands_cap{3};
  uintlen_t crane_cap{1};
  uintlen_t cursor{0};
  uintlen_t added{0};
  bool gantt{false};

  void load() {
    const uintlen_t lats[crewboard_base_jobs] = {3, 2, 4, 5, 3, 2, 6, 1, 2, 1};
    const uintlen_t handss[crewboard_base_jobs] = {2, 1, 2, 1, 2,
                                                   1, 2, 1, 2, 1};
    const uintlen_t cranes[crewboard_base_jobs] = {0, 0, 0, 1, 0,
                                                   1, 1, 0, 0, 0};
    const uintlen_t dep_count[crewboard_base_jobs] = {0, 0, 2, 0, 1,
                                                      1, 2, 1, 2, 0};
    const uintlen_t dep_list[crewboard_base_jobs][2] = {
        {crewboard_max_jobs, crewboard_max_jobs},
        {crewboard_max_jobs, crewboard_max_jobs},
        {0, 1},
        {crewboard_max_jobs, crewboard_max_jobs},
        {3, crewboard_max_jobs},
        {3, crewboard_max_jobs},
        {4, 5},
        {2, crewboard_max_jobs},
        {6, 7},
        {crewboard_max_jobs, crewboard_max_jobs}};
    deps.assign(crewboard_base_jobs, {});
    lat.assign(crewboard_base_jobs, 0);
    hands.assign(crewboard_base_jobs, 0);
    crane.assign(crewboard_base_jobs, 0);
    for (uintlen_t idx = 0; idx < crewboard_base_jobs; ++idx) {
      lat[idx] = lats[idx];
      hands[idx] = handss[idx];
      crane[idx] = cranes[idx];
      for (uintlen_t d = 0; d < dep_count[idx]; ++d)
        if (dep_list[idx][d] < crewboard_max_jobs)
          deps[idx].push_back(dep_list[idx][d]);
    }
    hands_cap = 3;
    crane_cap = 1;
    cursor = 0;
    added = 0;
    gantt = false;
  }
  uintlen_t max_need(uintlen_t seat) const {
    uintlen_t need{};
    for (uintlen_t idx = 0; idx < lat.size(); ++idx) {
      const uintlen_t use = seat ? crane[idx] : hands[idx];
      if (use > need)
        need = use;
    }
    return need;
  }
  void key(char k) {
    const uintlen_t n = uintlen_t(lat.size());
    if (k == 'j') {
      cursor = (cursor + uintlen_t(1)) % n;
      return;
    }
    if (k == 'k') {
      cursor = (cursor + n - uintlen_t(1)) % n;
      return;
    }
    if (k == '+') {
      ++lat[cursor];
      return;
    }
    if (k == '-') {
      if (lat[cursor] > 1)
        --lat[cursor];
      return;
    }
    if (k == 'e') {
      const uintlen_t other = (cursor + uintlen_t(1)) % n;
      std::vector<uintlen_t> &row = deps[cursor];
      bool found = false;
      for (uintlen_t idx = 0; idx < row.size(); ++idx)
        if (row[idx] == other) {
          row.erase(row.begin() + std::vector<uintlen_t>::difference_type(idx));
          found = true;
          break;
        }
      if (!found) {
        row.push_back(other);
        std::ranges::sort(row);
      }
      return;
    }
    if (k == 'a') {
      if (added >= crewboard_template_jobs)
        return;
      lat.push_back(crewboard_template_lat[added]);
      hands.push_back(crewboard_template_hands[added]);
      crane.push_back(crewboard_template_crane[added]);
      deps.push_back({});
      if (crewboard_template_deps[added][0] != crewboard_max_jobs)
        deps.back().push_back(crewboard_template_deps[added][0]);
      ++added;
      return;
    }
    if (k == 'u') {
      ++hands_cap;
      return;
    }
    if (k == 'f') {
      if (hands_cap > max_need(uintlen_t(0)))
        --hands_cap;
      return;
    }
    if (k == 'c') {
      ++crane_cap;
      return;
    }
    if (k == 'v') {
      if (crane_cap > max_need(uintlen_t(1)))
        --crane_cap;
      return;
    }
    if (k == 'g') {
      gantt = !gantt;
      return;
    }
    if (k == 'r') {
      load();
      return;
    }
  }
  std::string digest() const {
    const crewboard_oracle_t res = crewboard_oracle_schedule(
        deps, lat, hands, crane, hands_cap, crane_cap);
    uintlen_t start_sum{};
    for (uintlen_t idx = 0; idx < res.order.size(); ++idx)
      start_sum += res.start[res.order[idx]];
    uintlen_t order_sum{};
    for (uintlen_t idx = 0; idx < res.order.size(); ++idx)
      order_sum += (res.order[idx] + uintlen_t(1)) * (idx + uintlen_t(1));
    std::string out = "[D] n";
    out += std::to_string(unsigned(lat.size()));
    out += " m";
    out += std::to_string(unsigned(res.makespan));
    out += " s";
    out += std::to_string(unsigned(res.order.size()));
    out += " u";
    out += std::to_string(unsigned(res.unsched.size()));
    out += " w";
    out += std::to_string(unsigned(start_sum));
    out += " x";
    out += std::to_string(unsigned(order_sum));
    out += " h";
    out += std::to_string(unsigned(hands_cap));
    out += " c";
    out += std::to_string(unsigned(crane_cap));
    out += " k";
    out += std::to_string(unsigned(cursor));
    out += " a";
    out += std::to_string(unsigned(added));
    out += " g";
    out += std::to_string(unsigned(gantt ? 1u : 0u));
    return out;
  }
};

} // namespace crewboard_detail

// >= 1000 deterministic seeded checks : the lib list scheduler vs the
// hand-rolled oracle on random rosters , plus random key scripts replayed
// through the real app and the independent model .
inline int run_crewboard_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace crewboard_detail;
  uint64_t state = seed ? seed : 0x637265773148ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  // arm A : random rosters -- the lib vs the oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t n = uintlen_t(4 + crewboard_next(state) % 37u);
    const uintlen_t hands_cap = uintlen_t(1 + crewboard_next(state) % 4u);
    const uintlen_t crane_cap = uintlen_t(1 + crewboard_next(state) % 3u);
    std::vector<std::vector<uintlen_t>> deps(n);
    std::vector<uintlen_t> lat(n), hands(n), crane(n);
    for (uintlen_t node = 0; node < n; ++node) {
      const uintlen_t picks = uintlen_t(crewboard_next(state) % 4u);
      for (uintlen_t pick = 0; pick < picks; ++pick) {
        const uintlen_t dep =
            uintlen_t(crewboard_next(state) % n); // self loops legal
        bool dup = false;
        for (uintlen_t have : deps[node])
          if (have == dep)
            dup = true;
        if (!dup)
          deps[node].push_back(dep);
      }
      std::ranges::sort(deps[node]);
      lat[node] = uintlen_t(crewboard_next(state) % 10u);
      hands[node] = uintlen_t(crewboard_next(state) %
                              uintlen_t(hands_cap + uintlen_t(1)));
      crane[node] = uintlen_t(crewboard_next(state) %
                              uintlen_t(crane_cap + uintlen_t(1)));
    }
    const auto forest = make_basic_forest(deps);
    std::vector<uintlen_t> lib_unsched;
    auto res = calculate_critical_path_list_schedule(
        forest, [&lat](uintlen_t node) noexcept { return lat[node]; },
        uintlen_t(2),
        [&hands, &crane](uintlen_t node, uintlen_t seat) noexcept {
          return seat ? crane[node] : hands[node];
        },
        [&hands_cap, &crane_cap](uintlen_t seat) noexcept {
          return seat ? crane_cap : hands_cap;
        },
        [](uintlen_t, uintlen_t) noexcept {},
        [&lib_unsched](uintlen_t node) noexcept {
          lib_unsched.push_back(node);
        });
    const crewboard_oracle_t got = crewboard_oracle_schedule(
        deps, lat, hands, crane, hands_cap, crane_cap);
    ++checks;
    if (std::get<0>(res) != got.order)
      ++fails;
    ++checks;
    if (std::get<1>(res) != got.start)
      ++fails;
    ++checks;
    if (std::get<2>(res) != got.makespan)
      ++fails;
    ++checks;
    if (lib_unsched != got.unsched)
      ++fails;
    ++checks;
    if (std::get<0>(res).size() + lib_unsched.size() != n)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "ajk+-eufcvgr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    crewboard_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + crewboard_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(crewboard_next(state) % key_bag.size())];
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (crewboard_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!crewboard_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("crewboard self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib scheduler ' s answers , the
// input-driven transitions , the frame discipline .
inline bool run_crewboard_facts() noexcept {
  using namespace crewboard_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("crewboard: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  // the lib scheduler on the opening roster ( the hand-derived pins )
  {
    crewboard_state_t st;
    crewboard_load(st);
    crewboard_view_t v;
    crewboard_recompute(st, v);
    std::string order = "order:";
    for (uintlen_t node : v.order)
      order += " J" + std::to_string(unsigned(node));
    fact(v.makespan == 24 && v.order.size() == 10 && v.unsched.empty(),
         "the opening roster schedules all 10 jobs at makespan 24");
    fact(order == "order: J3 J4 J0 J5 J1 J6 J2 J7 J8 J9",
         "the opening order follows the critical-path priorities");
    fact(v.start[3] == 0 && v.start[4] == 5 && v.start[0] == 8 &&
             v.start[9] == 9 && v.start[8] == 22,
         "the opening starts : J3 at 0 , J4 at 5 , J0 at 8 , J9 at 9 , J8 at "
         "22");
  }
  // the digest pins
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m24 s10 u0 w105 x359 h3 c1 k0 a0 g0",
         "the opening digest : makespan 24 , start-sum 105 , order-sum 359");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "+", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m21 s10 u0 w85 x363 h3 c1 k0 a0 g0",
         "a single '+' : J0 stretches to 4 and the critical path re-packs "
         "( makespan 21 )");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "j", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m24 s10 u0 w105 x359 h3 c1 k1 a0 g0",
         "a single 'j' : the cursor walks to J1 , the schedule holds");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjje", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m16 s8 u2 w45 x253 h3 c1 k3 a0 g0",
         "the wait pair on J3<->J4 : the scc filter sticks both ( u2 )");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjjee", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m24 s10 u0 w105 x359 h3 c1 k3 a0 g0",
         "pressing 'e' again lifts the pair -- the opening schedule returns");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "f", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m27 s10 u0 w140 x359 h2 c1 k0 a0 g0",
         "firing a hand ( 3 -> 2 ) stretches the makespan to 27");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "u", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m16 s10 u0 w64 x359 h4 c1 k0 a0 g0",
         "hiring a hand ( 3 -> 4 ) relaxes the board to makespan 16");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n11 m27 s11 u0 w129 x479 h3 c1 k0 a1 g0",
         "one 'a' : 'pant' joins behind J8 and extends the makespan to 27");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "aaaa", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n14 m29 s14 u0 w227 x976 h3 c1 k0 a4 g0",
         "four 'a' : the full template roster lands ( 14 jobs , makespan 29 )");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "aaaaa", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n14 m29 s14 u0 w227 x976 h3 c1 k0 a4 g0",
         "a fifth 'a' changes nothing -- the template roster is spent");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "g", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m24 s10 u0 w105 x359 h3 c1 k0 a0 g1",
         "a single 'g' flips the gantt view flag ( g1 )");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjkk", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m24 s10 u0 w105 x359 h3 c1 k0 a0 g0",
         "'jjkk' walks the cursor down and back -- the digest returns");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "-", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m23 s10 u0 w101 x354 h3 c1 k0 a0 g0",
         "a '-' tightens J0 to 2 cycles -- the makespan drops to 23");
  }
  {
    // the fire floor : every hand is needed
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ff", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m27 s10 u0 w140 x359 h2 c1 k0 a0 g0",
         "the second 'f' refuses -- the live jobs already need 2 hands");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "------", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m22 s10 u0 w97 x353 h3 c1 k0 a0 g0",
         "six '-' : the latency floors at 1 cycle ( a job never takes zero )");
  }
  {
    // the crane floor
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "v", 0, frames);
    fact(crewboard_last_digest(frames) ==
             "[D] n10 m24 s10 u0 w105 x359 h3 c1 k0 a0 g0",
         "a 'v' with 1 crane refuses -- a job already needs the crane");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "+ffaj", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(crewboard_last_digest(frames2) ==
             "[D] n10 m24 s10 u0 w105 x359 h3 c1 k0 a0 g0",
         "'r' after five actions restores the opening digest");
  }
  {
    // the oracle agrees with the lib on the opening board and beyond
    crewboard_model_t model;
    model.load();
    const std::string model_digest = model.digest();
    tui_app_t app = make_crewboard_app();
    std::string frames;
    tui_host_t::run_scripted(app, "a+ejfu", 0, frames);
    crewboard_model_t model2;
    model2.load();
    model2.key('a');
    model2.key('+');
    model2.key('e');
    model2.key('j');
    model2.key('f');
    model2.key('u');
    fact(model_digest == "[D] n10 m24 s10 u0 w105 x359 h3 c1 k0 a0 g0" &&
             crewboard_last_digest(frames) == model2.digest(),
         "the independent scheduler reproduces the lib digests ( open and "
         "scripted )");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_crewboard_app();
    tui_app_t app_b = make_crewboard_app();
    tui_app_t app_c = make_crewboard_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "u", 2, fa);
    tui_host_t::run_scripted(app_b, "f", 2, fb);
    tui_host_t::run_scripted(app_c, "g", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts u / f / g render three different frame streams");
    tui_app_t app_d = make_crewboard_app();
    tui_app_t app_e = make_crewboard_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "a", 2, fd);
    tui_host_t::run_scripted(app_e, "jjje", 2, fe);
    fact(fd != fe, "script a vs script jjje differ ( roster vs cycle )");
    tui_app_t app_f = make_crewboard_app();
    tui_app_t app_g = make_crewboard_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "j", 2, ff);
    tui_host_t::run_scripted(app_g, "k", 2, fg);
    fact(ff != fg, "script j vs script k differ ( the cursor wraps up )");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_crewboard_app();
    tui_app_t app_b = make_crewboard_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "a+eufcvg", 4, frames_a);
    tui_host_t::run_scripted(app_b, "a+eufcvg", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(crewboard_audit_frames(frames_a, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_crewboard_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * crewboard_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, crewboard_frame_bytes);
    fact(first != frames.substr(3 * crewboard_frame_bytes) &&
             crewboard_last_digest(frames) == crewboard_last_digest(first),
         "idle frames animate ( the pulse turns ) but the digest holds");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_crewboard_app();
    std::string capture;
    host_a.run_piped(app, "uq", 2, capture);
    const bool whole = capture.size() >= crewboard_frame_bytes;
    fact(whole && capture.substr(capture.size() - crewboard_frame_bytes)
                          .compare(0, 7, "\x1b[2J\x1b[H") == 0,
         "the piped capture ends in a whole frame ( both queues live )");
    const std::string tail =
        whole ? capture.substr(capture.size() - crewboard_frame_bytes)
              : std::string();
    fact(whole && tail.find("CREWBOARD closed") != std::string::npos,
         "the piped capture ends in the CREWBOARD goodbye frame");
    fact(whole && tail.find("m16") != std::string::npos,
         "the piped 'u' ride shows the hired-hand makespan 16");
  }
  {
    tui_app_t app = make_crewboard_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "jq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step ( the goodbye frame is the last )");
  }
  {
    // the lib ' s direct contract on a cycle-heavy scratch roster
    std::vector<std::vector<uintlen_t>> rows{{1}, {2}, {0}, {0}};
    std::vector<uintlen_t> lat{1, 2, 3, 4};
    std::vector<uintlen_t> hands{1, 0, 0, 1};
    std::vector<uintlen_t> crane{0, 0, 0, 0};
    const auto forest = make_basic_forest(rows);
    std::vector<uintlen_t> stuck;
    auto res = calculate_critical_path_list_schedule(
        forest, [&lat](uintlen_t node) noexcept { return lat[node]; },
        uintlen_t(1),
        [&hands](uintlen_t node, uintlen_t) noexcept { return hands[node]; },
        [](uintlen_t) noexcept { return uintlen_t(2); },
        [](uintlen_t, uintlen_t) noexcept {},
        [&stuck](uintlen_t node) noexcept { stuck.push_back(node); });
    fact(stuck == std::vector<uintlen_t>{0, 1, 2} &&
             std::get<0>(res) == std::vector<uintlen_t>{3} &&
             std::get<1>(res) ==
                 std::vector<uintlen_t>{uintlen_t(-1), uintlen_t(-1),
                                        uintlen_t(-1), uintlen_t(0)},
         "a 3-cycle sticks exactly its members ; the free node starts at 0");
  }
  std::printf("crewboard: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_h_usage_crewboard(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_crewboard_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_crewboard_FILE_
