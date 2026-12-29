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
/* usage_deploy.hpp -- first-time-user scenario riding graph/stated_query.hpp
 *
 * TASK "deploy": a 10-job deploy pipeline (fetch / build-core / build-ui /
 * test-unit / test-e2e / lint / image / stage / deploy-prod / notify) driven
 * through the author-recommended `basic_dependency_graph_t` (the event-list,
 * wave-driven facade over the bidirectional dependency engine).
 *
 * Every expected answer below was hand-derived on paper BEFORE coding, and is
 * cross-checked at run time against a naive in-degree oracle (own state rules
 * over the raw dependency rows).
 *
 * state-lattice mapping (hand-derived from the requires-clauses + banners):
 *   {current=pending, trigger=max}        : waiting (asleep)
 *   trigger latched to current (+ tag)    : ignited / running
 *   {current=max, trigger=max}            : complete ("latch forever success")
 *   {current=max, trigger=max-1=failed}    : unrecoverable ("latch forever
 * error")
 */
#ifndef MJZ_GRAPH_USERS_USAGE_DEPLOY_FILE_
#define MJZ_GRAPH_USERS_USAGE_DEPLOY_FILE_

#include "../../base.hpp" /* the documented no-op callback type lives here;
                              * stated_query.hpp's own chain never pulls it in */
#include "../../stated_query.hpp"

namespace deploy_demo {
using namespace mjz;           // scalars
using namespace mjz::graph_ns; // the graph family

/* the engine's handle + flags names live INSIDE the graph classes; re-expose
 * them here so the driver reads cleanly (base_node_id_t is the graph_ns one) */
using node_id_t = base_node_id_t<version_t{}>;
using flags_e = basic_dependency_graph_flags_e;

/* ---------------- check bookkeeping ---------------- */
inline uintlen_t checks_total_v = 0;
inline uintlen_t checks_failed_v = 0;

inline void check(bool ok, const char *what) noexcept {
  ++checks_total_v;
  if (!ok)
    ++checks_failed_v;
  std::printf("[%s] check %2u: %s\n", ok ? "PASS" : "FAIL",
              unsigned(checks_total_v), what);
}

/* ---------------- tiny comparison helpers ---------------- */
inline bool seq_is(std::span<const uintlen_t> got,
                   std::span<const uintlen_t> want) noexcept {
  if (got.size() != want.size())
    return false;
  for (uintlen_t k = 0; k < got.size(); ++k)
    if (got[k] != want[k])
      return false;
  return true;
}
inline bool same_ids(std::span<const uintlen_t> a,
                     std::span<const uintlen_t> b) noexcept {
  if (a.size() != b.size())
    return false;
  for (uintlen_t x : a) {
    bool found = false;
    for (uintlen_t y : b)
      found = found || (x == y);
    if (!found)
      return false;
  }
  return true;
}

/* ---------------- hardcoded scenario data ----------------
 *  0 fetch  1 build-core  2 build-ui  3 test-unit  4 test-e2e
 *  5 lint   6 image       7 stage     8 deploy-prod 9 notify        */
inline constexpr uintlen_t job_count_v = 10;
inline constexpr uintlen_t max_deps_v = 3;
inline constexpr uintlen_t deps_v[job_count_v][max_deps_v] = {
    {},        // fetch
    {0},       // build-core <- fetch
    {0},       // build-ui <- fetch
    {1},       // test-unit <- build-core
    {1, 2, 3}, // test-e2e <- build-core, build-ui, test-unit
    {0},       // lint <- fetch
    {1, 2, 5}, // image <- build-core, build-ui, lint
    {6},       // stage <- image
    {7, 4},    // deploy-prod <- stage, test-e2e
    {8},       // notify <- deploy-prod
};
inline constexpr uintlen_t deps_count_v[job_count_v] = {0, 1, 1, 1, 3,
                                                        1, 3, 1, 2, 1};
inline constexpr const char *job_name_v[job_count_v] = {
    "fetch", "build-core", "build-ui", "test-unit",   "test-e2e",
    "lint",  "image",      "stage",    "deploy-prod", "notify"};
/* the 14 edges in creation order; edge-slab order is what pins the
 * deterministic within-wave order (hand-derived) */
struct edge_s {
  uintlen_t dep;
  uintlen_t dependent;
};
inline constexpr edge_s edges_v[] = {
    {0, 1}, {0, 2},                 // fetch -> build-core, build-ui
    {1, 3}, {1, 4}, {2, 4}, {3, 4}, // core/ui/unit fan into test-e2e
    {0, 5},                         // fetch -> lint
    {1, 6}, {2, 6}, {5, 6},         // -> image
    {6, 7},                         // image -> stage
    {7, 8}, {4, 8},                 // stage, test-e2e -> deploy-prod
    {8, 9},                         // deploy-prod -> notify
};
inline constexpr uintlen_t edge_count_v = 14;

/* ---------------- job state space ---------------- */
enum class deploy_state_e : uint8_t {
  pending_v = 0,
  failed_v = 1,     /* == max_invalid_v - 1 : the error-latch trigger value */
  max_invalid_v = 2 /* the fatal / resolved boundary */
};
/* the documented ADL formatting hook (picked up by state_to_str_impl_) */
inline mjz::bstr_ns::static_string_view_t<version_t{}>
    state_to_str(deploy_state_e s) noexcept {
  switch (s) {
  case deploy_state_e::pending_v:
    return "pending";
  case deploy_state_e::failed_v:
    return "failed";
  case deploy_state_e::max_invalid_v:
    return "max_invalid";
  }
  return "unknown";
}
/* compile-time pin: the ADL hook is picked (string branch, not to_underlying)
 */
static_assert(std::is_same_v<decltype(state_to_str_impl_<version_t{}>(
                                 deploy_state_e::pending_v)),
                             mjz::bstr_ns::static_string_view_t<version_t{}>>,
              "ADL state_to_str hook must be found for deploy_state_e");

enum class outcome_e : uint8_t { succeed_v, fail_v, cancel_v };

/* ---------------- naive oracle (own rules over the raw rows) ----------------
 */
enum class res_e : uint8_t { pending_r, done_r, failed_r };
struct oracle_t {
  std::array<res_e, job_count_v> res{};
  std::array<bool, job_count_v> canceled{};

  bool is_done(uintlen_t i) const noexcept { return res[i] == res_e::done_r; }
  bool runnable(uintlen_t i) const noexcept {
    if (res[i] != res_e::pending_r)
      return false;
    for (uintlen_t k = 0; k < deps_count_v[i]; ++k)
      if (!is_done(deps_v[i][k]))
        return false;
    return true;
  }
  std::vector<uintlen_t> runnable_set() const noexcept {
    std::vector<uintlen_t> r;
    for (uintlen_t i = 0; i < job_count_v; ++i)
      if (runnable(i))
        r.push_back(i);
    return r;
  }
  bool blocked_memo(uintlen_t i,
                    std::array<bool, job_count_v> &seen) const noexcept {
    if (seen[i])
      return false; /* proven blocked earlier on this walk */
    seen[i] = true;
    if (res[i] != res_e::pending_r)
      return false;
    for (uintlen_t k = 0; k < deps_count_v[i]; ++k) {
      const uintlen_t d = deps_v[i][k];
      if (res[d] == res_e::failed_r)
        return true;
      if (blocked_memo(d, seen))
        return true;
    }
    return false;
  }
  bool blocked(uintlen_t i) const noexcept {
    std::array<bool, job_count_v> seen{};
    return blocked_memo(i, seen);
  }
  std::vector<uintlen_t> blocked_set() const noexcept {
    std::vector<uintlen_t> r;
    for (uintlen_t i = 0; i < job_count_v; ++i)
      if (blocked(i))
        r.push_back(i);
    return r;
  }
  void apply_outcome(uintlen_t i, outcome_e o) noexcept {
    if (o == outcome_e::fail_v)
      res[i] = res_e::failed_r;
    else {
      res[i] = res_e::done_r;
      canceled[i] = (o == outcome_e::cancel_v);
    }
  }
  /* in-degree simulation of a whole run: returns the wave sets */
  std::vector<std::vector<uintlen_t>>
  simulate(const std::array<outcome_e, job_count_v> &plan) const noexcept {
    oracle_t c{*this};
    std::vector<std::vector<uintlen_t>> waves;
    for (;;) {
      std::vector<uintlen_t> w = c.runnable_set();
      if (w.empty())
        break;
      for (uintlen_t i : w)
        c.apply_outcome(i, plan[i]);
      waves.push_back(std::move(w));
    }
    return waves;
  }
};

/* ---------------- the harness riding the engine ----------------
 * basic_dependency_graph_t is the author-recommended face outside mcc
 * (stated_query.hpp banner): it materializes an event_list per wave and
 * dispatches ignite / join / defuse (defuse in REVERSE ignite order). */
struct harness_t {
  using state_space_t =
      base_state_space_t<version_t{}, deploy_state_e::max_invalid_v>;
  using signal_t =
      previous_states_t<version_t{}, deploy_state_e::max_invalid_v>;
  using flags_t = basic_dependency_graph_flags_e;

  struct job_event_t; /* events carry (signal, harness*) */
  using graph_t = basic_dependency_graph_t<version_t{}, job_event_t,
                                           deploy_state_e::max_invalid_v>;

  struct job_event_t {
    signal_t prev{};
    harness_t *h{};
    job_event_t() noexcept = default;
    job_event_t(signal_t s, harness_t *hh) noexcept : prev(s), h(hh) {}
    void ignite(harness_t *) noexcept { h->on_ignite(prev); }
    void join(harness_t *) noexcept { h->on_join(prev); }
    void defuse(graph_t &gr, harness_t *) noexcept {
      h->on_defuse(gr, prev.id);
    }
  };

  graph_t g{};
  std::array<outcome_e, job_count_v> plan{};
  bool auto_propagate{true}; /* false: manual mode (no query_deps) */
  /* captured logs (a new wave opens whenever an ignite follows a defuse) */
  std::vector<std::vector<uintlen_t>> ignite_waves{}, join_waves{},
      defuse_waves{};
  uintlen_t last_kind{3}; /* 0 ignite, 1 join, 2 defuse, 3 none */
  std::array<bool, job_count_v> defuse_ret_ok{}, work_ran{};
  std::array<std::optional<deploy_state_e>, job_count_v> sig_f{}, sig_b{};

  bool build() noexcept {
    g.reserve(job_count_v, edge_count_v);
    /* trigger = max_invalid: a job fires when every dependency is complete */
    const state_space_t waiting{deploy_state_e::pending_v,
                                deploy_state_e::max_invalid_v};
    g.make_nodes_get_first(job_count_v, waiting, waiting);
    bool ok = true;
    for (const edge_s &e : edges_v)
      ok = ok && g.make_edge(node_id_t(e.dep), node_id_t(e.dependent));
    return ok;
  }
  void on_ignite(const signal_t &s) noexcept {
    if (last_kind != 0) { /* ignite after defuse/none -> new wave opened */
      ignite_waves.emplace_back();
      join_waves.emplace_back();
      defuse_waves.emplace_back();
    }
    last_kind = 0;
    ignite_waves.back().push_back(s.id.index());
    sig_f[s.id.index()] = s.forward;
    sig_b[s.id.index()] = s.backward;
  }
  void on_join(const signal_t &s) noexcept {
    last_kind = 1;
    join_waves.back().push_back(s.id.index());
  }
  void on_defuse(graph_t &gr, node_id_t id) noexcept {
    last_kind = 2;
    defuse_waves.back().push_back(id.index());
    const uintlen_t i = id.index();
    const bool fail_it = plan[i] == outcome_e::fail_v;
    const bool cancel_it = plan[i] == outcome_e::cancel_v;
    const state_space_t st = fail_it
                                 ? state_space_t{deploy_state_e::max_invalid_v,
                                                 deploy_state_e::failed_v}
                                 : gr.resolved_state_v;
    /* auto mode: full forward flags (defuse propagates to dependents).
     * manual mode: drop query_deps -- counters still update, but nothing
     * auto-ignites, so the driver alone chooses the next wave. */
    const flags_t fl =
        auto_propagate ? flags_t::forward
                       : flags_t{flags_t::forward_bit | flags_t::query_me_bit};
    defuse_ret_ok[i] = gr.defuse(id, st, fl);
    work_ran[i] = !cancel_it;
  }
  bool step() noexcept {
    harness_t *hh = this;
    return g.run_one(hh);
  }
  bool engine_runnable(uintlen_t i) const noexcept {
    return g.dependency(node_id_t(i), true).can_trigger();
  }
  std::vector<uintlen_t> engine_runnable_set() const noexcept {
    std::vector<uintlen_t> r;
    for (uintlen_t i = 0; i < job_count_v; ++i)
      if (engine_runnable(i))
        r.push_back(i);
    return r;
  }
  std::vector<uintlen_t> fail_view(flags_t fl) const noexcept {
    std::vector<uintlen_t> r;
    for (auto id : g.view_all_fail_ids(fl))
      r.push_back(id.index());
    return r;
  }
  void print_waves(const char *tag) const noexcept {
    std::printf("  %s:", tag);
    for (const auto &w : ignite_waves) {
      std::printf(" [");
      for (uintlen_t k = 0; k < w.size(); ++k)
        std::printf("%s%s", k ? " " : "", job_name_v[w[k]]);
      std::printf("]");
    }
    std::printf("\n");
  }
};

/* ================================================================ */
inline int run_deploy() noexcept {
  std::printf("=== stated_query deploy-pipeline orchestrator demo ===\n");

  /* ---------- scenario A: full auto pipeline, test-unit FAILS ----------
   * hand-derived waves (Kahn over the rows + edge-slab order):
   *   w1 [fetch]  w2 [build-core build-ui lint]
   *   w3 [test-unit image] -> test-unit FAILS, image completes
   *   w4 [stage] then quiescent; test-e2e / deploy-prod / notify blocked */
  harness_t A;
  A.auto_propagate = true;
  for (auto &o : A.plan)
    o = outcome_e::succeed_v;
  A.plan[3] = outcome_e::fail_v; /* test-unit */
  check(A.build(), "A: all 14 make_edge calls succeed");
  check(A.g.node_count() == job_count_v, "A: node_count() == 10");
  {
    uintlen_t fanout[job_count_v]{};
    for (const edge_s &e : edges_v)
      fanout[e.dep]++;
    bool ok = true;
    for (uintlen_t i = 0; i < job_count_v; ++i) {
      ok = ok && A.g.dependency(node_id_t(i), true).connection_count() ==
                     deps_count_v[i];
      ok = ok &&
           A.g.dependency(node_id_t(i), false).connection_count() == fanout[i];
    }
    check(ok, "A: per-node connection_count() matches deps/fanout rows");
  }
  {
    const uintlen_t want[] = {0};
    check(same_ids(A.engine_runnable_set(), std::span{want}),
          "A: initial runnable set == {fetch} (no unfinished dependencies)");
    oracle_t o{};
    check(same_ids(o.runnable_set(), std::span{want}),
          "A: oracle agrees on the initial runnable set");
  }
  {
    bool ok =
        state_to_str_impl_<version_t{}>(deploy_state_e::pending_v) ==
            mjz::bstr_ns::static_string_view_t<version_t{}>("pending") &&
        state_to_str_impl_<version_t{}>(deploy_state_e::failed_v) ==
            mjz::bstr_ns::static_string_view_t<version_t{}>("failed") &&
        state_to_str_impl_<version_t{}>(deploy_state_e::max_invalid_v) ==
            mjz::bstr_ns::static_string_view_t<version_t{}>("max_invalid");
    check(ok, "A: ADL state_to_str hook answers the three state names");
  }
  {
    auto [fseeds, bseeds, invalid] = A.g.seed_all_nodes(flags_e::forward);
    check(fseeds == 1 && bseeds == 0 && invalid == 0,
          "A: seed_all_nodes(forward) == (1 seed, 0 backward, 0 invalid)");
  }
  {
    harness_t *hh = &A;
    check(A.g.run_all(uintlen_t{100}, hh) == 96,
          "A: run_all(100) runs 4 waves -> returns 96");
  }
  A.print_waves("A ignite order");
  {
    const uintlen_t w1[] = {0}, w2[] = {1, 2, 5}, w3[] = {3, 6}, w4[] = {7};
    check(A.ignite_waves.size() == 4 &&
              seq_is(A.ignite_waves[0], std::span{w1}) &&
              seq_is(A.ignite_waves[1], std::span{w2}) &&
              seq_is(A.ignite_waves[2], std::span{w3}) &&
              seq_is(A.ignite_waves[3], std::span{w4}),
          "A: ignite order == [fetch][core,ui,lint][unit,image][stage]");
  }
  {
    /* defuse/join run in REVERSE ignite order (ignite_join_defuse_all_impl) */
    bool ok = A.defuse_waves.size() == 4 && A.join_waves.size() == 4;
    for (uintlen_t k = 0; ok && k < A.ignite_waves.size(); ++k) {
      std::vector<uintlen_t> rev(A.ignite_waves[k].rbegin(),
                                 A.ignite_waves[k].rend());
      ok = seq_is(A.defuse_waves[k], rev) && seq_is(A.join_waves[k], rev);
    }
    check(ok, "A: per wave, join+defuse order == reverse(ignite order)");
  }
  {
    std::array<outcome_e, job_count_v> plan{};
    for (auto &o : plan)
      o = outcome_e::succeed_v;
    plan[3] = outcome_e::fail_v;
    oracle_t o;
    const auto waves = o.simulate(plan);
    bool ok = waves.size() == A.ignite_waves.size();
    for (uintlen_t k = 0; ok && k < waves.size(); ++k)
      ok = same_ids(waves[k], A.ignite_waves[k]);
    check(ok, "A: oracle in-degree wave simulation == engine waves");
  }
  {
    bool ok = true;
    for (uintlen_t i : {0u, 1u, 2u, 5u, 6u, 7u})
      ok = ok && !A.g.is_unresolved(node_id_t(i), flags_e::forward);
    for (uintlen_t i : {3u, 4u, 8u, 9u})
      ok = ok && A.g.is_unresolved(node_id_t(i), flags_e::forward);
    check(ok,
          "A: completed {fetch,core,ui,lint,image,stage}; the rest unresolved");
  }
  {
    bool ok = true;
    for (uintlen_t i = 0; i < job_count_v; ++i)
      ok = ok && (A.g.is_unrecoverable(node_id_t(i)) == (i == 3));
    check(ok, "A: is_unrecoverable() is true ONLY for test-unit");
  }
  {
    const uintlen_t want[] = {3, 4, 8, 9};
    check(same_ids(A.fail_view(flags_e::forward), std::span{want}),
          "A: view_all_fail_ids(forward) == {unit,e2e,deploy-prod,notify}");
  }
  {
    const flags_e hard_only{flags_e::forward_bit | flags_e::query_me_bit |
                            flags_e::query_deps_bit};
    const uintlen_t want[] = {3};
    check(same_ids(A.fail_view(hard_only), std::span{want}),
          "A: fail view without unresolved_fail_bit == {test-unit} only");
  }
  {
    const auto &n = A.g.dependency(node_id_t(3), true);
    check(n.current == deploy_state_e::max_invalid_v &&
              n.trigger == deploy_state_e::failed_v,
          "A: failed node raw state == {current=max_invalid, trigger=failed}");
  }
  {
    const auto &n = A.g.dependency(node_id_t(0), true);
    check(n.current == deploy_state_e::max_invalid_v &&
              n.trigger == deploy_state_e::max_invalid_v,
          "A: completed node raw state == {current=max, trigger=max}");
  }
  {
    bool ok = true;
    for (uintlen_t i : {0u, 1u, 2u, 5u, 6u, 7u})
      ok = ok && A.defuse_ret_ok[i];
    ok = ok && !A.defuse_ret_ok[3];
    check(ok, "A: defuse returns true for every completed job, false for the "
              "failing one");
  }
  {
    const auto &e2e = A.g.dependency(node_id_t(4), true);
    const auto &dpl = A.g.dependency(node_id_t(8), true);
    const auto &ntf = A.g.dependency(node_id_t(9), true);
    check(e2e.active_connections == 2 && e2e.connection_count() == 3 &&
              dpl.active_connections == 1 && dpl.connection_count() == 2 &&
              ntf.active_connections == 0 && ntf.connection_count() == 1,
          "A: stalled in-degrees: test-e2e 2/3, deploy-prod 1/2, notify 0/1");
  }
  {
    oracle_t o;
    for (uintlen_t i : {0u, 1u, 2u, 5u, 6u, 7u})
      o.apply_outcome(i, outcome_e::succeed_v);
    o.apply_outcome(3, outcome_e::fail_v);
    const uintlen_t want[] = {4, 8, 9};
    check(same_ids(o.blocked_set(), std::span{want}) &&
              !A.g.is_unrecoverable(node_id_t(4)),
          "A: blocked set == {test-e2e, deploy-prod, notify} (blocked, NOT "
          "poisoned)");
  }
  {
    bool lint_early = false, unit_late = false;
    for (uintlen_t k = 0; k < A.ignite_waves.size(); ++k)
      for (uintlen_t i : A.ignite_waves[k]) {
        lint_early = lint_early || (i == 5 && k == 1);
        unit_late = unit_late || (i == 3 && k == 2);
      }
    check(lint_early && unit_late,
          "A: lint ran in wave 2, BEFORE test-unit's wave-3 failure");
  }
  {
    bool ok =
        A.sig_f[0].has_value() && *A.sig_f[0] == deploy_state_e::pending_v &&
        !A.sig_b[0].has_value() && A.sig_f[6].has_value() &&
        *A.sig_f[6] == deploy_state_e::pending_v && !A.sig_b[6].has_value();
    check(ok, "A: signals carry forward=optional(pending), backward=nullopt");
  }
  {
    bool ok = true;
    for (uintlen_t i : {0u, 1u, 2u, 3u, 5u, 6u, 7u})
      ok = ok && A.work_ran[i];
    for (uintlen_t i : {4u, 8u, 9u})
      ok = ok && !A.work_ran[i];
    check(ok, "A: exactly the 7 fired events ran work; blocked ones never did");
  }
  {
    harness_t *hh = &A;
    check(!A.g.run_one(hh) && !A.g.events_running(),
          "A: quiescent: run_one() == false, events_running() == false");
    check(!A.g.run_one_callback(graph_ns::dummy_lambda_t{}),
          "A: base callback face run_one_callback(no-op) == false (quiescent)");
    check(A.g.get_node(node_id_t(0)).has_value() &&
              !A.g.get_node(node_id_t(999)).has_value() &&
              !A.g.is_inbounds(node_id_t(999)),
          "A: bounds-checked get_node()/is_inbounds()");
  }

  /* ---------- scenario B: chosen order, the failure, and image's
   * cancellation -- manual mode (defuse drops query_deps, so nothing
   * auto-ignites and the driver alone picks each wave). ---------- */
  std::printf("--- scenario B: manual scheduling ---\n");
  harness_t B;
  B.auto_propagate = false;
  for (auto &o : B.plan)
    o = outcome_e::succeed_v;
  B.plan[3] = outcome_e::fail_v;   /* test-unit fails    */
  B.plan[6] = outcome_e::cancel_v; /* image is canceled */
  check(B.build(), "B: graph builds");
  oracle_t oB;
  {
    const uintlen_t want[] = {0};
    check(same_ids(B.engine_runnable_set(), std::span{want}) &&
              same_ids(oB.runnable_set(), std::span{want}),
          "B: initial runnable set == {fetch} (engine + oracle)");
  }
  {
    check(B.g.query_forward(node_id_t(0)),
          "B: query_forward(fetch) ignites the only root");
    check(!B.g.query_forward(node_id_t(0)),
          "B: a second query_forward(fetch) is rejected (already ignited)");
    check(B.step(), "B: wave 1 runs [fetch]");
    oB.apply_outcome(0, outcome_e::succeed_v);
    const uintlen_t w[] = {1, 2, 5};
    check(same_ids(B.engine_runnable_set(), std::span{w}) &&
              same_ids(oB.runnable_set(), std::span{w}),
          "B: after [fetch]: runnable == {build-core, build-ui, lint}");
  }
  {
    check(B.g.query_forward(node_id_t(1)) && B.step(),
          "B: chosen order -- wave 2 runs [build-core] only");
    oB.apply_outcome(1, outcome_e::succeed_v);
    const uintlen_t w[] = {2, 3, 5};
    check(
        same_ids(B.engine_runnable_set(), std::span{w}) &&
            same_ids(oB.runnable_set(), std::span{w}),
        "B: after [fetch,build-core]: runnable == {build-ui, test-unit, lint}");
    check(!B.g.query_forward(node_id_t(6)),
          "B: query_forward(image) == false (lint unfinished)");
    check(B.g.query_forward(node_id_t(2)) && B.step(),
          "B: chosen order -- wave 3 runs [build-ui] only");
    oB.apply_outcome(2, outcome_e::succeed_v);
    const uintlen_t w2[] = {3, 5};
    check(same_ids(B.engine_runnable_set(), std::span{w2}) &&
              same_ids(oB.runnable_set(), std::span{w2}),
          "B: after prefix [fetch,build-core,build-ui]: next runnable == "
          "{test-unit, lint}");
  }
  {
    check(B.g.query_forward(node_id_t(3)) && B.step(),
          "B: wave 4 runs [test-unit] and it FAILS");
    oB.apply_outcome(3, outcome_e::fail_v);
    check(!B.defuse_ret_ok[3], "B: the failing defuse() call returns false");
    const uintlen_t w[] = {5};
    check(same_ids(B.engine_runnable_set(), std::span{w}),
          "B: after the failure: runnable == {lint} -- lint STAYS runnable");
    check(B.g.dependency(node_id_t(5), true).can_trigger(),
          "B: can_trigger(lint) is still true");
    const auto &e2e = B.g.dependency(node_id_t(4), true);
    check(e2e.active_connections == 2 && e2e.connection_count() == 3 &&
              B.g.is_unresolved(node_id_t(4), flags_e::forward) &&
              !B.g.is_unrecoverable(node_id_t(4)) && !e2e.can_trigger(),
          "B: test-e2e blocked at 2/3 deps (unresolved, NOT unrecoverable)");
    check(!B.g.query_forward(node_id_t(8)) &&
              B.g.is_unresolved(node_id_t(9), flags_e::forward),
          "B: deploy-prod/notify transitively blocked (query_forward false)");
  }
  {
    check(B.g.query_forward(node_id_t(5)) && B.step(), "B: wave 5 runs [lint]");
    oB.apply_outcome(5, outcome_e::succeed_v);
    const uintlen_t w[] = {6};
    check(same_ids(B.engine_runnable_set(), std::span{w}),
          "B: after lint: runnable == {image} (not blocked by the failure)");
  }
  {
    /* CANCELLATION of image -- hand-simulated first:
     * (a) a never-ignited node cannot be defused (no passive trigger): the
     *     call returns false and changes NOTHING;
     * (b) an ignited-but-not-yet-run node also cannot be defused;
     * (c) the banner's "complete-cancellation": let the event fire, defuse
     *     to the resolved state WITHOUT doing the work -- the node becomes
     *     complete, so its dependents proceed (they are NOT blocked). */
    check(!B.g.defuse_forward(node_id_t(6)) &&
              !B.g.defuse_forward(
                  node_id_t(6),
                  harness_t::state_space_t{deploy_state_e::max_invalid_v,
                                           deploy_state_e::failed_v}) &&
              B.g.dependency(node_id_t(6), true).can_trigger() &&
              B.g.is_unresolved(node_id_t(6), flags_e::forward),
          "B cancel(a): pre-ignite defuse == false, node unchanged");
    check(B.g.query_forward(node_id_t(6)),
          "B cancel(b): query_forward(image) ignites it");
    check(!B.g.events_running(),
          "B cancel(b): quirk -- ignited-but-unrun is NOT 'events_running'");
    check(!B.g.defuse_forward(node_id_t(6)) &&
              !B.g.dependency(node_id_t(6), true).can_trigger() &&
              B.g.dependency(node_id_t(6), true).is_triggered(),
          "B cancel(b): pre-run defuse == false, node still ignited");
    check(B.step(), "B cancel(c): wave 6 runs [image] as a complete-cancel");
    oB.apply_outcome(6, outcome_e::cancel_v);
    check(B.defuse_ret_ok[6] && !B.work_ran[6] &&
              !B.g.is_unresolved(node_id_t(6), flags_e::forward) &&
              !B.g.is_unrecoverable(node_id_t(6)),
          "B cancel(c): image completes WITHOUT having run its work");
    check(
        B.g.dependency(node_id_t(7), true).active_connections == 1 &&
            B.g.dependency(node_id_t(7), true).connection_count() == 1 &&
            B.g.dependency(node_id_t(7), true).can_trigger(),
        "B cancel(c): stage's dependency is satisfied -- complete-cancellation "
        "does NOT block dependents (banner semantics verified)");
  }
  {
    check(B.g.query_forward(node_id_t(7)) && B.step(),
          "B: wave 7 runs [stage]");
    oB.apply_outcome(7, outcome_e::succeed_v);
    check(!B.g.query_forward(node_id_t(8)) && !B.g.query_forward(node_id_t(9)),
          "B: deploy-prod and notify can never ignite (blocked subtree)");
    const uintlen_t want[] = {3, 4, 8, 9};
    check(same_ids(B.fail_view(flags_e::forward), std::span{want}),
          "B: final fail view == {test-unit, test-e2e, deploy-prod, notify}");
    bool ok = true;
    for (uintlen_t i : {0u, 1u, 2u, 5u, 6u, 7u})
      ok = ok && !B.g.is_unresolved(node_id_t(i), flags_e::forward);
    for (uintlen_t i : {3u, 4u, 8u, 9u})
      ok = ok && B.g.is_unresolved(node_id_t(i), flags_e::forward);
    check(ok, "B: final completed set == {fetch,core,ui,lint,image,stage}");
    /* oracle: blocked (never-will-run) + failed must equal the engine's
     * fail view (the engine counts the failed node itself as unresolved) */
    std::vector<uintlen_t> oracle_fail = oB.blocked_set();
    oracle_fail.push_back(3);
    check(same_ids(oracle_fail, B.fail_view(flags_e::forward)),
          "B: oracle blocked{e2e,deploy,notify} + failed{unit} == engine "
          "fail view");
  }
  {
    harness_t *hh = &B;
    check(!B.g.run_one(hh) && !B.g.events_running(),
          "B: quiescent at the end (run_one == false)");
  }

  std::printf("RESULT: deploy orchestrator: %u checks, %u failed\n",
              unsigned(checks_total_v), unsigned(checks_failed_v));
  return int(checks_failed_v);
}
} // namespace deploy_demo

using deploy_demo::run_deploy;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_deploy(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_deploy();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_DEPLOY_FILE_
