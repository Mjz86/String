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
// usage_recalc.hpp -- the "recalc" scenario for mjz graph/udeps_query.hpp (+
// base bdeps_query.hpp): a 12-cell spreadsheet recalc engine riding the
// unidirectional dependency nodes -- ready/active/passive masks + in_degree
// packed in one word, query/ defuse waves, error() poisoning, yield-to-retry,
// checked predicates.  Every expectation was hand-derived FIRST (see
// report_recalc.md); a naive fixpoint oracle and an independent Kahn simulation
// cross-check the engine at every step.
#ifndef MJZ_GRAPH_USERS_USAGE_RECALC_FILE_
#define MJZ_GRAPH_USERS_USAGE_RECALC_FILE_
#include "../../udeps_query.hpp"

namespace recalc_demo {
using namespace mjz;
using namespace mjz::graph_ns;

using graph_t = basic_uni_dependency_graph_base_t<version_t{}>;
using id_t = graph_t::node_id_t;

// ------------------------------------------------------------------- data --
// ids: 0:A1 1:B1 2:C1 3:A2 4:B2 5:C2 6:A3 7:B3 8:C3 9:A4 10:B4 11:C4
constexpr uintlen_t cell_count_v = 12;
constexpr std::array<const char *, cell_count_v> cell_names{
    "A1", "B1", "C1", "A2", "B2", "C2", "A3", "B3", "C3", "A4", "B4", "C4"};
enum class op_e : uint8_t { src_v, add2_v, add3_v, sub_v, mulc_v, divc_v };
struct formula_t {
  op_e op{};
  std::array<uintlen_t, 3> args{};
  int64_t lit{};
};
// A1=10*, A2=20, A3=30, A4=5 (sources, * = the edited slot); B1=A1+A2;
// B2=A1+A2+A3 (the D-total); C1=B2/2, C2=B2/3 (ratios over D-total);
// B3=B2*2, B4=B3+A4 (a chain); C3=C1+C2; C4=C3-B1
constexpr std::array<formula_t, cell_count_v> formulas{{
    {op_e::src_v, {}, 10},
    {op_e::add2_v, {0, 3}, 0},
    {op_e::divc_v, {4}, 2},
    {op_e::src_v, {}, 20},
    {op_e::add3_v, {0, 3, 6}, 0},
    {op_e::divc_v, {4}, 3},
    {op_e::src_v, {}, 30},
    {op_e::mulc_v, {4}, 2},
    {op_e::add2_v, {2, 5}, 0},
    {op_e::src_v, {}, 5},
    {op_e::add2_v, {7, 9}, 0},
    {op_e::sub_v, {8, 1}, 0},
}};
// (dependency, dependent) pairs in insertion order: the engine's per-provider
// fan-out order at defuse time is exactly this order.
constexpr std::array<std::array<uintlen_t, 2>, 14> edge_table{{
    {0, 1},
    {0, 4},
    {3, 1},
    {3, 4},
    {6, 4},
    {9, 10},
    {4, 7},
    {4, 2},
    {4, 5},
    {7, 10},
    {2, 8},
    {5, 8},
    {8, 11},
    {1, 11},
}};

using values_t = std::array<int64_t, cell_count_v>;
constexpr uintlen_t no_cell_v = uintlen_t(-1);

inline int64_t eval_formula(uintlen_t id, const values_t &v) noexcept {
  const formula_t &f = formulas[id];
  if (f.op == op_e::src_v)
    return v[id]; // sticky source slot
  if (f.op == op_e::add2_v)
    return v[f.args[0]] + v[f.args[1]];
  if (f.op == op_e::add3_v)
    return v[f.args[0]] + v[f.args[1]] + v[f.args[2]];
  if (f.op == op_e::sub_v)
    return v[f.args[0]] - v[f.args[1]];
  if (f.op == op_e::mulc_v)
    return v[f.args[0]] * f.lit;
  return v[f.args[0]] / f.lit; // divc_v
}

// Oracle #1: a naive recompute-everything evaluator (chaotic fixpoint, no graph
// logic).
inline values_t oracle_eval(int64_t a1_value) noexcept {
  values_t v{};
  v[0] = a1_value, v[3] = formulas[3].lit, v[6] = formulas[6].lit,
  v[9] = formulas[9].lit;
  for (int sweep = 0; sweep < int(cell_count_v); ++sweep)
    for (uintlen_t i = 0; i < cell_count_v; ++i)
      v[i] = eval_formula(i, v);
  return v;
}

// Oracle #2: my own Kahn-style simulation of the engine's state rules
// (in-degree counts only live providers; complete -> dec dependents, trigger on
// zero; sentinel dependents get poisoned, not triggered; error() latches
// sentinel + bumps degree; yield re-queues).
struct sim_t {
  std::array<uintlen_t, cell_count_v> deg{};
  std::array<uint8_t, cell_count_v>
      state{}; // 0 sent, 1 ready, 2 active, 3 passive
  std::array<std::vector<uintlen_t>, cell_count_v> out{};
  std::vector<std::vector<uintlen_t>> waves{};
  uintlen_t fail_cell{no_cell_v}, yield_cell{no_cell_v};
  bool yielded{false};

  void build(const std::array<bool, cell_count_v> &pre) noexcept {
    deg.fill(0), waves.clear(), yielded = false;
    for (auto &o : out)
      o.clear();
    for (uintlen_t i = 0; i < cell_count_v; ++i)
      state[i] = pre[i] ? uint8_t(0) : uint8_t(1);
    for (auto &e : edge_table) {
      out[e[0]].push_back(e[1]);
      if (!pre[e[0]] && !pre[e[1]])
        deg[e[1]]++;
    }
  }
  void run() noexcept {
    std::vector<uintlen_t> apply{};
    for (uintlen_t i = 0; i < cell_count_v; ++i)
      if (state[i] == 1 && deg[i] == 0) {
        state[i] = 2;
        apply.push_back(i);
      }
    while (!apply.empty()) {
      waves.push_back(apply);
      for (uintlen_t id : apply)
        state[id] = 3;
      std::vector<uintlen_t> next{};
      for (uintlen_t id : apply) {
        if (id ==
            fail_cell) { // error(): sentinel + degree bump -> unrecoverable
          if (!deg[id])
            deg[id] = 1;
          state[id] = 0;
          continue;
        }
        if (id == yield_cell &&
            !yielded) { // defuse(false, query_me=true): re-queue self
          yielded = true, state[id] = 2, next.push_back(id);
          continue;
        }
        state[id] = 0; // defuse(as_complete=true)
        for (uintlen_t d : out[id]) {
          if (state[d] == 0) { // "premature completion" poison, no trigger
            if (!deg[d])
              deg[d] = 1;
            continue;
          }
          deg[d]--;
          if (!deg[d] && state[d] == 1) {
            state[d] = 2;
            next.push_back(d);
          }
        }
      }
      apply = std::move(next);
    }
  }
};

// ---------------------------------------------------------------- harness --
struct harness_t {
  graph_t g{};
  values_t values{};
  std::array<int, cell_count_v> computes{};
  std::vector<std::vector<uintlen_t>> waves{};
  std::vector<uintlen_t> visits{}, run_rets{};
  uintlen_t run_all_rem{uintlen_t(-1)};
  int empty_waves{0}, wave_idx{-1}, fact_wave{-1};
  uintlen_t fail_cell{no_cell_v}, yield_cell{no_cell_v}, fact_cell{no_cell_v};
  bool yielded{false}, yield_defuse_ret{false}, edges_ok{true},
      snap_wave_ends{true};
  struct mid_facts_t { // state faces of fact_cell, read at fact_wave's end
                       // (mid-flight)
    bool valid{}, unresolved{}, complete{}, unrecoverable{}, failed{};
    uintlen_t deg{};
  } facts{};
  struct snap_req_t { // after: -1 = at wave entry, else after defusing that
                      // cell id
    int wave{}, after{};
    const char *label{};
  };
  std::vector<snap_req_t> snap_reqs{};
  std::vector<std::pair<std::string, std::string>> snaps{};

  id_t nid(uintlen_t i) const noexcept { return id_t(i); }
  void setup(std::array<int64_t, 4> s) noexcept {
    values.fill(0), computes.fill(0);
    values[0] = s[0], values[3] = s[1], values[6] = s[2], values[9] = s[3];
  }
  void build(const std::array<bool, cell_count_v> &pre) noexcept {
    g.make_nodes_get_first(cell_count_v, /*complete=*/false);
    for (uintlen_t i = 0; i < cell_count_v; ++i)
      if (pre[i])
        g.dependency(nid(i)).as_sentinel(); // untouched cells stay complete
    for (auto &e : edge_table)
      edges_ok &= g.make_edge(nid(e[0]), nid(e[1]));
  }
  std::string snap() const noexcept { // per-cell "name:STATE degree", ids 0..11
    const char cs[4]{'s', 'r', 'a', 'p'};
    std::string s{};
    for (uintlen_t i = 0; i < cell_count_v; ++i) {
      s += cell_names[i], s += ':', s += cs[g.dependency(nid(i)).state()];
      s += char('0' + g.dependency(nid(i)).in_degree()), s += ' ';
    }
    return s;
  }
  const std::string *find_snap(const char *label) const noexcept {
    for (auto &s : snaps)
      if (s.first == label)
        return &s.second;
    return nullptr;
  }
  template <class V> void on_wave(V &&ids) noexcept {
    wave_idx++;
    std::vector<uintlen_t> w{};
    for (id_t id : ids)
      w.push_back(id.index());
    waves.push_back(w);
    for (auto &r : snap_reqs)
      if (r.wave == wave_idx && r.after < 0)
        snaps.emplace_back(r.label, snap());
    if (w.empty()) {
      empty_waves++;
      return;
    }
    for (uintlen_t u : w) {
      visits.push_back(u);
      if (u == fail_cell) { // formula fails at eval time
        g.dependency(nid(u)).error("#REF! external source missing");
        continue; // visited but never defused
      }
      values[u] = eval_formula(u, values), computes[u]++;
      if (u == yield_cell && !yielded) { // dependency stale: yield, retry later
        yielded = true;
        yield_defuse_ret = g.defuse(nid(u), /*as_complete=*/false,
                                    /*query_me=*/true, /*query_deps=*/false);
      } else {
        (void)g.defuse(
            nid(u)); // (as_complete=true, query_me=false, query_deps=true)
      }
      for (auto &r : snap_reqs)
        if (r.wave == wave_idx && int(u) == r.after)
          snaps.emplace_back(r.label, snap());
    }
    if (snap_wave_ends) {
      char lab[16];
      std::snprintf(lab, sizeof(lab), "W%d-end", wave_idx);
      snaps.emplace_back(lab, snap());
    }
    if (fact_wave == wave_idx && fact_cell != no_cell_v) {
      facts.valid = true, facts.deg = g.dependency(nid(fact_cell)).in_degree();
      facts.unresolved = g.is_unresolved(nid(fact_cell));
      facts.complete = g.is_complete(nid(fact_cell));
      facts.unrecoverable = g.is_unrecoverable(nid(fact_cell));
      facts.failed = g.is_failed(nid(fact_cell));
    }
  }
  void run_waves(int max_waves) noexcept { // one run_one_callback per wave
    for (int i = 0; i < max_waves; ++i) {
      bool r =
          g.run_one_callback([this](auto &&ids) noexcept { on_wave(ids); });
      run_rets.push_back(r ? 1u : 0u);
      if (!r)
        break;
    }
  }
  void run_all(uintlen_t limit) noexcept {
    run_all_rem = g.run_all_callback(
        limit, [this](auto &&ids) noexcept { on_wave(ids); });
  }
  std::vector<std::vector<uintlen_t>> trim_waves() const noexcept {
    auto w =
        waves; // drop the trailing empty terminator wave for sim comparison
    if (!w.empty() && w.back().empty())
      w.pop_back();
    return w;
  }
  bool all_complete() const noexcept {
    bool ok = true;
    for (uintlen_t i = 0; i < cell_count_v; ++i)
      ok &= g.is_complete(nid(i));
    return ok;
  }
};

// One harness + one sim per phase, built the same way every time.
inline std::pair<harness_t, sim_t>
make_phase(std::array<int64_t, 4> srcs,
           const std::array<bool, cell_count_v> &pre,
           uintlen_t fail = no_cell_v, uintlen_t yield = no_cell_v) noexcept {
  harness_t h{};
  sim_t sim{};
  h.setup(srcs), h.build(pre);
  h.fail_cell = fail, h.yield_cell = yield;
  sim.build(pre), sim.fail_cell = fail, sim.yield_cell = yield, sim.run();
  return {std::move(h), std::move(sim)};
}

// Is `visits` a topological order of the live (non-pre-completed) subgraph?
inline bool is_topo_order(const std::vector<uintlen_t> &visits,
                          const std::array<bool, cell_count_v> &live) noexcept {
  std::array<int, cell_count_v> pos{};
  bool ok = !visits.empty();
  for (uintlen_t i = 0; i < visits.size(); ++i)
    pos[visits[i]] = int(i) + 1;
  for (auto &e : edge_table)
    if (live[e[0]] && live[e[1]])
      ok &= !!pos[e[0]] && !!pos[e[1]] && pos[e[0]] < pos[e[1]];
  return ok;
}

// ----------------------------------------------------------------- checks --
struct checks_t {
  int total{0}, failed{0};
  const char *label{};
  static std::string join_ids(const std::vector<uintlen_t> &v) noexcept {
    std::string s{};
    char buf[24];
    for (uintlen_t i = 0; i < v.size(); ++i) {
      if (i)
        s += ',';
      std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v[i]);
      s += buf;
    }
    return s;
  }
  void ok(bool cond, const std::string &what) noexcept {
    std::printf("[%s] %s #%03d %s\n", cond ? "PASS" : "FAIL", label, ++total,
                what.c_str());
    if (!cond)
      failed++;
  }
  void ok_i64(int64_t got, int64_t want, const std::string &what) noexcept {
    ok(got == want, what + " (got " + std::to_string(got) + ", want " +
                        std::to_string(want) + ")");
  }
  void ok_seq(const std::vector<uintlen_t> &got,
              const std::vector<uintlen_t> &want,
              const std::string &what) noexcept {
    ok(got == want,
       what + " (got [" + join_ids(got) + "], want [" + join_ids(want) + "])");
  }
  void ok_waves(const std::vector<std::vector<uintlen_t>> &got,
                const std::vector<std::vector<uintlen_t>> &want,
                const std::string &what) noexcept {
    std::string a{}, b{};
    for (auto &v : got)
      a += "[" + join_ids(v) + "]";
    for (auto &v : want)
      b += "[" + join_ids(v) + "]";
    ok(got == want, what + "\n        got  : " + a + "\n        want : " + b);
  }
  void ok_snap(const std::string *got, const std::string &want,
               const std::string &what) noexcept {
    ok(got && *got == want,
       what + "\n        got  : " + (got ? *got : "<missing>") +
           "\n        want : " + want);
  }
  void ok_vs_oracle(const harness_t &h, int64_t a1,
                    const std::string &what) noexcept {
    values_t want = oracle_eval(a1);
    bool okv = true;
    for (uintlen_t i = 0; i < cell_count_v; ++i)
      if (h.computes[i])
        okv &= h.values[i] == want[i];
    ok(okv, what);
  }
};

// Phase 1: initial full recalc, A1=10.  Hand-derived waves: [A1,A2,A3,A4]
// [B1,B2] [B3,C1,C2] [B4,C3] [C4] [].
inline void phase1_initial(checks_t &c) noexcept {
  c.label = "P1";
  std::array<bool, cell_count_v> pre{};
  auto [h, sim] = make_phase({10, 20, 30, 5}, pre);

  c.ok(h.edges_ok && h.g.node_count() == cell_count_v,
       "build: 14 make_edge calls all true, 12 nodes");
  bool deg_ok = true, trig_ok = true, all_ready = true, none_bad = true,
       once = true;
  const std::array<uintlen_t, cell_count_v> wd{0, 2, 1, 0, 3, 1,
                                               0, 1, 2, 0, 2, 2};
  for (uintlen_t i = 0; i < cell_count_v; ++i) {
    bool src = (i == 0 || i == 3 || i == 6 || i == 9);
    deg_ok &= h.g.dependency(h.nid(i)).in_degree() == wd[i];
    trig_ok &= h.g.dependency(h.nid(i)).can_trigger() == src;
    all_ready &= h.g.dependency(h.nid(i)).is_ready();
  }
  c.ok(deg_ok && h.g.dependency(h.nid(4)).node_in_degree_and_mask == 13 &&
           h.g.dependency(h.nid(8)).node_in_degree_and_mask == 9,
       "in-degrees B1:2 B2:3 B3:1 B4:2 C1:1 C2:1 C3:2 C4:2; packed words "
       "B2=3*4+1=13, C3=9");
  c.ok(trig_ok && all_ready, "initial ready set (no unfinished deps) = "
                             "{A1,A2,A3,A4}: every cell starts in the "
                             "ready MASK, can_trigger() = deg-0 AND ready, "
                             "only the 4 sources pass it");
  c.ok_i64(int64_t(h.g.seed_all_nodes()), 4,
           "seed_all_nodes == 4 (the four sources)");
  h.run_all(16);
  c.ok(h.run_all_rem == 11 && h.empty_waves == 1,
       "run_all_callback(16) == 11 (the 5 waves burn 5 of the limit, the "
       "terminating "
       "EMPTY wave burns none); the callback fires once with an empty span");
  c.ok_waves(h.waves, {{0, 3, 6, 9}, {1, 4}, {7, 2, 5}, {10, 8}, {11}, {}},
             "engine wave sequence (pinned)");
  c.ok_waves(h.trim_waves(), sim.waves,
             "engine waves == my independent Kahn simulation");
  c.ok_seq(h.visits, {0, 3, 6, 9, 1, 4, 7, 2, 5, 10, 8, 11},
           "engine visit order (the exact recompute order)");
  for (uintlen_t i = 0; i < cell_count_v; ++i)
    once &= h.computes[i] == 1;
  // none-unresolved is a POST-wave fact : a fresh never-run cell answers
  // is_unresolved() == true BY DESIGN ( nothing has resolved yet ) , so the
  // none_bad sample must ride AFTER the wave , not the build-time walk .
  for (uintlen_t i = 0; i < cell_count_v; ++i)
    none_bad &= !h.g.is_unresolved(h.nid(i)) && !h.g.is_unrecoverable(h.nid(i));
  c.ok(is_topo_order(h.visits, {{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}}),
       "the pinned visit order is a topological order of the formula DAG");
  c.ok(h.all_complete() && none_bad && !h.g.events_running() && once,
       "after the recalc wave every cell is_complete, none unresolved, each "
       "computed once");
  c.ok_vs_oracle(h, 10, "values vs naive oracle (A1=10)");
}

// Phase 2: edit A1: 10 -> 16.  A2,A3,A4 are untouched sources, pre-completed
// before the edges.  Affected closure of A1 = {A1,B1,B2,B3,B4,C1,C2,C3,C4} (9
// cells).
inline void phase2_edit(checks_t &c) noexcept {
  c.label = "P2";
  std::array<bool, cell_count_v> pre{};
  pre[3] = pre[6] = pre[9] = true; // A2, A3, A4 were never affected by the edit
  auto [h, sim] = make_phase({16, 20, 30, 5}, pre);

  c.ok(h.edges_ok && h.g.is_complete(h.nid(3)) && h.g.is_complete(h.nid(6)) &&
           h.g.is_complete(h.nid(9)) && !h.g.is_complete(h.nid(0)),
       "edit-build: all 14 edges accepted (from completed providers too: "
       "already-satisfied, no bump); A2/A3/A4 start complete, the edited A1 "
       "stays live");
  bool deg_ok = true;
  const std::array<uintlen_t, cell_count_v> wd{0, 1, 1, 0, 1, 1,
                                               0, 1, 2, 0, 1, 2};
  for (uintlen_t i = 0; i < cell_count_v; ++i)
    deg_ok &= h.g.dependency(h.nid(i)).in_degree() == wd[i];
  c.ok(deg_ok && h.g.dependency(h.nid(4)).node_in_degree_and_mask == 5 &&
           h.g.seed_all_nodes() == 1,
       "in-degrees only count LIVE providers: B2:1 (A1) not 3, B4:1 (B3) not "
       "2, C3:2, "
       "C4:2; packed word B2 = 1*4+1 = 5; seed_all_nodes == 1 (only the edited "
       "A1)");
  h.snap_reqs = {{1, -1, "W1-entry"}, {1, 1, "W1-after-B1"}};
  h.run_waves(8);
  c.ok_seq(
      h.run_rets, {1, 1, 1, 1, 1, 0},
      "per-wave run_one_callback returns: 5 true, then a false terminator");
  c.ok_waves(h.waves, {{0}, {1, 4}, {7, 2, 5}, {10, 8}, {11}, {}},
             "engine wave sequence after the edit (pinned)");
  c.ok_waves(h.trim_waves(), sim.waves,
             "engine waves == my Kahn simulation (edit)");
  c.ok_seq(h.visits, {0, 1, 4, 7, 2, 5, 10, 8, 11},
           "recompute order = exactly the affected closure of A1 (9 cells)");
  // the closure mask excludes ALL THREE pre-completed sources ( A2 , A3 ,
  // A4 = cells 3 , 6 , 9 ) -- the first draft forgot cell 6 and the
  // never-visited A3 tripped !!pos[6] inside the topo walk .
  c.ok(is_topo_order(h.visits, {{1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1}}),
       "the edit visit order is a topological order of the closure");
  c.ok(h.computes[3] == 0 && h.computes[6] == 0 && h.computes[9] == 0 &&
           h.all_complete(),
       "A2/A3/A4 never recomputed and complete throughout; all 12 cells "
       "complete again");
  c.ok_vs_oracle(h, 16, "post-edit values vs naive oracle (A1=16)");
  struct snap_exp_t {
    const char *label, *want, *what;
  };
  const std::array<snap_exp_t, 6> exp{{
      {"W0-end",
       "A1:s0 B1:a0 C1:r1 A2:s0 B2:a0 C2:r1 A3:s0 B3:r1 C3:r2 A4:s0 B4:r1 "
       "C4:r2 ",
       "mid-flight: after A1 completes, B1+B2 became triggerable and were "
       "auto-staged"},
      {"W1-entry",
       "A1:s0 B1:p0 C1:r1 A2:s0 B2:p0 C2:r1 A3:s0 B3:r1 C3:r2 A4:s0 B4:r1 "
       "C4:r2 ",
       "W1-entry: the wave runner flipped B1,B2 active->passive BEFORE the "
       "callback ran"},
      {"W1-after-B1",
       "A1:s0 B1:s0 C1:r1 A2:s0 B2:p0 C2:r1 A3:s0 B3:r1 C3:r2 A4:s0 B4:r1 "
       "C4:r1 ",
       "after run_one_callback's first cell (B1): B1 complete, B2 still "
       "passive, C4 2->1"},
      {"W1-end",
       "A1:s0 B1:s0 C1:a0 A2:s0 B2:s0 C2:a0 A3:s0 B3:a0 C3:r2 A4:s0 B4:r1 "
       "C4:r1 ",
       "W1-end: B3,C1,C2 actively-triggered (staged), B4/C3/C4 ready with "
       "pending degrees"},
      {"W2-end",
       "A1:s0 B1:s0 C1:s0 A2:s0 B2:s0 C2:s0 A3:s0 B3:s0 C3:a0 A4:s0 B4:a0 "
       "C4:r1 ",
       "W2-end: B4,C3 active; only C4 still waits (degree 1)"},
      {"W4-end",
       "A1:s0 B1:s0 C1:s0 A2:s0 B2:s0 C2:s0 A3:s0 B3:s0 C3:s0 A4:s0 B4:s0 "
       "C4:s0 ",
       "W4-end: every cell sentinel/complete -- the mask story ends clean"},
  }};
  for (auto &e : exp)
    c.ok_snap(h.find_snap(e.label), e.want, e.what);
  std::vector<std::vector<uintlen_t>>
      rows{}; // views over a NAMED graph (QUICKSTART
  for (auto &&row : h.g.get_range_id_view()) { // warns against temporaries)
    std::vector<uintlen_t> r{};
    for (id_t d : row)
      r.push_back(d.index());
    rows.push_back(std::move(r));
  }
  bool idx_ok = true;
  uintlen_t i = 0;
  for (auto &&row : h.g.get_range_index_view()) {
    if (i == 4)
      idx_ok = row.size() == 3 && row[0] == 7 && row[1] == 2 && row[2] == 5;
    ++i;
  }
  c.ok(rows[0] == std::vector<uintlen_t>({1, 4}) &&
           rows[4] == std::vector<uintlen_t>({7, 2, 5}) && idx_ok &&
           i == cell_count_v,
       "get_range_id_view / get_range_index_view: A1 row = [B1,B2], B2 row = "
       "[B3,C1,C2]");
}

// Phase 3: a yielded cell.  B3's dependency (B2's value) reads stale on its
// FIRST visit: defuse(as_complete=false, query_me=true, query_deps=false), then
// complete on retry.
inline void phase3_defuse_yield(checks_t &c) noexcept {
  c.label = "P3";
  std::array<bool, cell_count_v> pre{};
  auto [h, sim] =
      make_phase({10, 20, 30, 5}, pre, /*fail=*/no_cell_v, /*yield=*/7);
  h.fact_wave = 2,
  h.fact_cell = 10; // capture B4's state faces right after the yield
  (void)h.g.seed_all_nodes();

  h.run_waves(8);
  c.ok(h.yield_defuse_ret, "defuse(B3, as_complete=false, query_me=true, "
                           "query_deps=false) returns true "
                           "(yield accepted, B3 re-staged)");
  c.ok_waves(h.waves, {{0, 3, 6, 9}, {1, 4}, {7, 2, 5}, {7, 8}, {10, 11}, {}},
             "wave sequence with the yield: B3 re-appears in wave 3 (pinned)");
  c.ok_waves(h.trim_waves(), sim.waves,
             "engine waves == my Kahn simulation (yield)");
  c.ok_seq(h.visits, {0, 3, 6, 9, 1, 4, 7, 2, 5, 7, 8, 10, 11},
           "B3 visited twice: 13 total visits (pinned)");
  c.ok_snap(h.find_snap("W2-end"),
            "A1:s0 B1:s0 C1:s0 A2:s0 B2:s0 C2:s0 A3:s0 B3:a0 C3:a0 A4:s0 B4:r1 "
            "C4:r1 ",
            "post-yield masks: B3 re-staged (active), C3 active, B4 STILL "
            "ready/degree-1 waiting on B3");
  c.ok(h.facts.valid && h.facts.unresolved && !h.facts.complete &&
           !h.facts.unrecoverable && !h.facts.failed && h.facts.deg == 1,
       "the yielded cell's dependent (B4), read mid-flight via the state "
       "faces: merely "
       "unresolved, NOT failed, NOT unrecoverable -- it keeps waiting");
  c.ok(h.all_complete() && h.computes[7] == 2,
       "after the retry wave all 12 cells complete; B3 computed twice, same "
       "value");
  c.ok_vs_oracle(h, 10, "values vs oracle after the yield/retry round-trip");
}

// Phase 4: an error cell.  C1's external source fails at eval time:
// node.error() + no defuse.  Hand-derived: C1 unrecoverable; C3 (deg 1), C4
// (deg 1) merely unresolved; 9 done.
inline void phase4_error_cell(checks_t &c) noexcept {
  c.label = "P4";
  std::array<bool, cell_count_v> pre{};
  auto [h, sim] = make_phase({10, 20, 30, 5}, pre, /*fail=*/2);
  c.ok_i64(int64_t(h.g.seed_all_nodes()), 4, "full rebuild: 4 seeds");
  h.run_waves(8);
  c.ok_waves(h.waves, {{0, 3, 6, 9}, {1, 4}, {7, 2, 5}, {10}, {}},
             "wave sequence with the error (pinned): waves stop at B4, C3/C4 "
             "never run");
  c.ok_waves(h.trim_waves(), sim.waves,
             "engine waves == my Kahn simulation (error)");
  c.ok_seq(
      h.visits, {0, 3, 6, 9, 1, 4, 7, 2, 5, 10},
      "10 visits: the error cell C1 is visited (fails) but C3, C4 never are");
  c.ok(h.computes[2] == 0 && h.computes[8] == 0 && h.computes[11] == 0 &&
           h.all_complete() == false,
       "C1's formula never produced a value; C3, C4 never recomputed");
  c.ok(h.g.is_unrecoverable(h.nid(2)) && h.g.is_failed(h.nid(2)) &&
           !h.g.is_complete(h.nid(2)) && h.g.is_unresolved(h.nid(2)) &&
           h.g.dependency(h.nid(2)).node_in_degree_and_mask == 4,
       "the error cell C1: unrecoverable == failed, not complete; packed word "
       "sentinel(0) + error()-bumped degree 1 = 4");
  c.ok(h.g.dependency(h.nid(8)).in_degree() == 1 &&
           h.g.dependency(h.nid(11)).in_degree() == 1 &&
           !h.g.is_failed(h.nid(8)) && !h.g.is_failed(h.nid(11)) &&
           h.g.is_unresolved(h.nid(8)) && h.g.is_unresolved(h.nid(11)) &&
           h.g.is_failed(h.nid(8), true) && h.g.is_failed(h.nid(11), true),
       "downstream C3, C4 keep in-degree 1, are merely unresolved, NOT failed "
       "by default, "
       "but is_failed(unresolved_fail=true) sweeps them in");
  std::vector<uintlen_t> hard{}, soft{};
  for (id_t id : h.g.view_all_fail_ids(false))
    hard.push_back(id.index());
  for (id_t id : h.g.view_all_fail_ids(true))
    soft.push_back(id.index());
  c.ok(hard == std::vector<uintlen_t>({2}) &&
           soft == std::vector<uintlen_t>({2, 8, 11}),
       "view_all_fail_ids(false) = {C1}; view_all_fail_ids(true) = {C1, C3, "
       "C4}");
  int done = 0;
  for (uintlen_t i = 0; i < cell_count_v; ++i)
    done += h.g.is_complete(h.nid(i));
  c.ok_i64(done, 9, "exactly 9 cells complete");
  c.ok_vs_oracle(h, 10, "values of the computed cells vs oracle");
  c.ok_snap(
      h.find_snap("W2-end"),
      "A1:s0 B1:s0 C1:s1 A2:s0 B2:s0 C2:s0 A3:s0 B3:s0 C3:r1 A4:s0 B4:a0 "
      "C4:r1 ",
      "W2-end masks: C1 latched sentinel/degree-1 (unrecoverable), C3,C4 ready "
      "with stuck degree 1");
}

// Phase 5: the circular contract + edge-contract probes.
inline void phase5_cycle_and_edges(checks_t &c) noexcept {
  c.label = "P5";
  graph_t g{};
  id_t X = g.make_node(), Y = g.make_node(), Z = g.make_node();
  bool e_ok = g.make_edge(X, Y);
  e_ok &= g.make_edge(Y, X); // the deliberate circular pair
  e_ok &= g.make_edge(Y, Z);
  c.ok(e_ok && g.seed_all_nodes() == 0,
       "cycle: make_edge accepts the mutual pair (no build-time rejection) and "
       "seed_all_nodes == 0 -- nobody is ever triggerable");
  int empty_waves = 0;
  uintlen_t rem = g.run_all_callback(8, [&](auto &&ids) noexcept {
    if (!ids.size())
      empty_waves++;
  });
  c.ok(rem == 8 && empty_waves == 1,
       "cycle: run_all_callback(8) returns 8 (limit untouched); the callback "
       "ran once "
       "with an EMPTY wave, then the engine went quiet");
  c.ok(!g.is_complete(X) && !g.is_complete(Y) && !g.is_complete(Z) &&
           g.is_unresolved(X) && g.is_unresolved(Y) && g.is_unresolved(Z) &&
           !g.is_unrecoverable(X) && !g.is_unrecoverable(Y) &&
           !g.is_unrecoverable(Z) && !g.is_failed(Y),
       "circular contract: silently unresolved forever -- udeps has NO cycle "
       "detection "
       "or flag; keep sheets acyclic (use the scc/toposort family to find "
       "rings)");
  c.ok_i64(int64_t(g.run_all_callback(3, [](auto &&...) noexcept {})), 3,
           "run_all_callback(3, [](auto&&...) noexcept {}) == 3 (the "
           "documented no-op form)");
  const uintlen_t xword = g.dependency(X).node_in_degree_and_mask;
  c.ok(!g.make_edge(X, X) && g.dependency(X).node_in_degree_and_mask == xword,
       "self-loop make_edge(X, X) rejected (returns false), node word "
       "untouched");
  graph_t g2{};
  id_t P = g2.make_node(), Q = g2.make_node(), R = g2.make_node();
  g2.make_edge(P, Q);
  g2.query(P);
  auto defuse_all = [&](auto &&ids) noexcept {
    for (id_t id : ids)
      g2.defuse(id);
  };
  g2.run_one_callback(defuse_all);
  g2.run_one_callback(defuse_all);
  c.ok(g2.is_complete(P) && g2.is_complete(Q) && !g2.is_complete(R),
       "poison setup: P and Q complete, R still live");
  bool bad = g2.make_edge(R, P); // live provider -> completed dependent
  auto rn = g2.get_node(R);
  c.ok(!bad && g2.is_unrecoverable(P) && g2.is_failed(P) && !!rn &&
           rn->connection_count() == 1,
       "make_edge(live R -> completed P): returns false, poisons P as "
       "unrecoverable, and "
       "STILL stores the edge in R's slab");
  id_t oob{999};
  c.ok(!g2.query(oob) && !g2.defuse(oob) && !g2.is_complete(oob) &&
           g2.is_unrecoverable(oob) && g2.is_unresolved(oob) &&
           !g2.get_node(oob) && !g2.get_node_cref(oob),
       "checked faces on out-of-bounds ids: false/false/false, "
       "is_unrecoverable and "
       "is_unresolved true, optionals empty");
}

inline int run_recalc() noexcept {
  checks_t c{};
  std::printf("== recalc: 12-cell spreadsheet on graph/udeps_query.hpp ==\n");
  phase1_initial(c);
  phase2_edit(c);
  phase3_defuse_yield(c);
  phase4_error_cell(c);
  phase5_cycle_and_edges(c);
  std::printf("RESULT: %d/%d checks passed, %d failed\n", c.total - c.failed,
              c.total, c.failed);
  return c.failed;
}

} // namespace recalc_demo

using recalc_demo::run_recalc;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_recalc(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_recalc();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_RECALC_FILE_
