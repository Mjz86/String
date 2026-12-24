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
// UX test usage for mjz_lib/graph query headers (task 1-f).
// First-time-user style: only the headers themselves were read.
// All functions are inline; entry point: ux_queries().
#ifndef MJZ_UX_usage_queries_FILE_
#define MJZ_UX_usage_queries_FILE_

#include "../../../algo.hpp"
#include "../../../bdeps_query.hpp"
#include "../../../deps_query.hpp"
#include "../../../rdeps_query.hpp"
#include "../../../stated_query.hpp"
#include "../../../udeps_query.hpp"

// The state enum must live where ADL finds mjz::to_underlying
// (dependency_state_c).
namespace mjz {
namespace graph_ns {
enum class ux_state_e : uint8_t {
  fresh = 0,  // nothing done yet
  made = 1,   // one stage of work done
  done = 2,   // intermediate latch/complete stage
  invalid = 3 // max_invalid_state_v
};
} // namespace graph_ns
} // namespace mjz

// NOTE: the format_* faces of deps/udeps/rdeps could not be driven at all in
// this build: format_node_state_direct formats get_connections(...)
// (a std::span<const uintlen_t>) and is_formatted_c<span> is false, so the
// face fails to instantiate deep inside byte_str for ANY state enum (verified
// also with the library's own states_ns::states_e).

namespace ux_q {
using mjz::uintlen_t;
using mjz::graph_ns::ux_state_e;
inline constexpr mjz::version_t ux_ver_v{};

inline unsigned total_v = 0;
inline unsigned failed_v = 0;

inline void check(bool ok, const char *what) noexcept {
  ++total_v;
  if (ok) {
    std::printf("[PASS] check %u: %s\n", total_v, what);
  } else {
    ++failed_v;
    std::printf("[FAIL] check %u: %s\n", total_v, what);
  }
}

// ---------------------------------------------------------------- bdeps_query
inline void bdeps_node_id_faces() {
  using mjz::graph_ns::base_node_id_t;
  using id_t = base_node_id_t<ux_ver_v>;
  id_t def{};
  check(!def, "bdeps: default base_node_id_t is sentinel (falsy)");
  check(def.index() == id_t::sentinel_v,
        "bdeps: default id index == sentinel_v");
  id_t three{uintlen_t(3)};
  check(bool(three) && three.index() == 3,
        "bdeps: explicit ctor stores index, id is truthy");
  check(three == id_t{uintlen_t(3)} && !(three == def),
        "bdeps: node id equality");
  check((id_t{uintlen_t(1)} <=> id_t{uintlen_t(2)}) < 0,
        "bdeps: node id ordering via <=>");
}

inline void bdeps_edges_faces() {
  using mjz::graph_ns::base_edge_connections_list_t;
  using mjz::graph_ns::base_edges_ids_t;
  using clist_t = base_edge_connections_list_t<ux_ver_v>;
  using edges_t = base_edges_ids_t<ux_ver_v>;
  clist_t cl{};
  edges_t e{};
  check(e.connection_count() == 0 && e.has_implicit_capacity(),
        "bdeps: default base_edges_ids_t has 0 connections and implicit "
        "capacity");
  cl.edge_list_push_back(e, uintlen_t(7), uintlen_t(2));
  cl.edge_list_push_back(e, uintlen_t(8), uintlen_t(1));
  cl.edge_list_push_back(e, uintlen_t(9), uintlen_t(0));
  check(e.connection_count() == 3,
        "bdeps: three edge_list_push_back calls grow connection_count to 3");
  auto row = e.get_connections(cl);
  bool vals = row.size() == 3 && row[0] == 7 && row[1] == 8 && row[2] == 9;
  check(vals, "bdeps: get_connections returns pushed targets in order");
  check(e.get_capacity(cl) >= 3,
        "bdeps: get_capacity >= connection_count after pushes");
  cl.edge_reserve_all(4);
  check(cl.get_expected_edges_per_node() == 4,
        "bdeps: edge_reserve_all then get_expected_edges_per_node");
  cl.edge_list_delete(e);
  check(e.connection_count() == 0 && e.get_connections(cl).empty(),
        "bdeps: edge_list_delete empties the edge row");
  cl.reserve_edge_list(8);
  cl.reserve_connections_list(8);
  cl.clear();
  check(true, "bdeps: reserve_edge_list/reserve_connections_list/clear run");
}

// ---------------------------------------------------------------- deps_query
inline void deps_state_space_faces() {
  using mjz::graph_ns::base_state_space_t;
  using space_t = base_state_space_t<ux_ver_v, ux_state_e::invalid>;
  space_t asleep{ux_state_e::fresh, ux_state_e::made};
  check(asleep.is_incomplete() && !asleep.is_triggered() &&
            !asleep.is_unrecoverable() && asleep.is_asleep(),
        "deps: state {fresh,made} is incomplete + asleep, not triggered");
  space_t trig{ux_state_e::made, ux_state_e::made};
  check(trig.is_triggered() && trig.is_incomplete() &&
            !trig.is_unrecoverable() && !trig.is_asleep(),
        "deps: state {made,made} is the triggered latch");
  space_t fatal{ux_state_e::invalid, ux_state_e::made};
  check(fatal.is_unrecoverable() && fatal.is_incomplete() &&
            !fatal.is_triggered(),
        "deps: state {invalid,made} is unrecoverable (fatal)");
  space_t done{ux_state_e::invalid, ux_state_e::invalid};
  check(!done.is_incomplete() && !done.is_triggered() &&
            !done.is_unrecoverable() && !done.is_asleep(),
        "deps: resolved terminal {invalid,invalid} is fully inert");
  space_t over{ux_state_e(4), ux_state_e(4)};
  over.canonicalize();
  check(over == done,
        "deps: canonicalize clamps out-of-range state to resolved terminal");
  space_t me{ux_state_e::fresh, ux_state_e::made};
  bool ok = me.refresh(space_t{ux_state_e::made, ux_state_e::made});
  check(ok && me == trig, "deps: refresh advances current to provider state");
  space_t bad{ux_state_e::done, ux_state_e::done};
  ok = bad.refresh(space_t{ux_state_e::fresh, ux_state_e::made});
  check(!ok && bad.is_unrecoverable(),
        "deps: refresh with provider behind consumer errors out");
  space_t errr{ux_state_e::fresh, ux_state_e::made};
  errr.error("ux test");
  check(errr.is_unrecoverable(),
        "deps: error() poisons the state to unrecoverable");
}

inline void deps_directed_faces() {
  using mjz::graph_ns::directed_state_space_t;
  using dir_t = directed_state_space_t<ux_ver_v, ux_state_e::invalid>;
  using space_t =
      mjz::graph_ns::base_state_space_t<ux_ver_v, ux_state_e::invalid>;
  dir_t d{};
  d.current = ux_state_e::fresh;
  d.trigger = ux_state_e::made;
  check(d.can_trigger(),
        "deps: fresh directed node with no connections can trigger");
  d.actively_trigger();
  check(d.is_actively_triggered() && !d.is_passively_triggered(),
        "deps: actively_trigger latches the active tag");
  check(d.passively_trigger(),
        "deps: passively_trigger demotes active to passive");
  check(d.is_passively_triggered() && d.get_passive_trigger().has_value(),
        "deps: get_passive_trigger returns state after passive trigger");
  bool ok = d.defuse(space_t{ux_state_e::invalid, ux_state_e::invalid});
  check(ok && !d.is_incomplete(),
        "deps: directed defuse with resolved terminal state completes node");
  // make_dependency contract:
  dir_t provider{};
  provider.current = ux_state_e::fresh;
  provider.trigger = ux_state_e::made;
  dir_t consumer{};
  consumer.current = ux_state_e::done;
  consumer.trigger = ux_state_e::done;
  check(!consumer.make_dependency(provider),
        "deps: make_dependency rejects consumer-ahead-of-provider");
  check(consumer.is_unrecoverable(),
        "deps: rejected consumer latched to unrecoverable");
  dir_t c2{};
  c2.current = ux_state_e::fresh;
  c2.trigger = ux_state_e::made;
  check(c2.make_dependency(provider),
        "deps: make_dependency accepts incomplete provider behind trigger");
  check(c2.active_connections == 0,
        "deps: accepted pending edge keeps active_connections at 0");
  dir_t provider_done{};
  provider_done.current = ux_state_e::invalid;
  provider_done.trigger = ux_state_e::invalid;
  dir_t c3{};
  c3.current = ux_state_e::fresh;
  c3.trigger = ux_state_e::made;
  check(c3.make_dependency(provider_done),
        "deps: make_dependency accepts completed provider");
  check(
      c3.active_connections == 1,
      "deps: completed provider immediately counts toward active_connections");
}

inline void deps_graph_faces() {
  namespace gns = mjz::graph_ns;
  using graph_t =
      gns::basic_dependency_graph_base_t<ux_ver_v, ux_state_e::invalid>;
  using id_t = gns::base_node_id_t<ux_ver_v>;
  using space_t = gns::base_state_space_t<ux_ver_v, ux_state_e::invalid>;
  using flags_e = gns::basic_dependency_graph_flags_e;
  graph_t g{};
  check(g.node_count() == 0, "deps: fresh graph has node_count 0");
  auto [f0, b0, i0] = g.seed_all_nodes();
  check(f0 == 0 && b0 == 0 && i0 == 0,
        "deps: seed_all_nodes on empty graph returns {0,0,0} (empty dependency "
        "set)");
  check(!g.is_inbounds(id_t{uintlen_t(0)}),
        "deps: is_inbounds false for id on empty graph");
  check(!g.get_node(id_t{uintlen_t(0)}).has_value(),
        "deps: get_node on missing node returns nullopt");
  check(!g.get_node_cref(id_t{uintlen_t(0)}),
        "deps: get_node_cref on missing node is falsy");
  check(!g.query(id_t{uintlen_t(0)}, flags_e::forward),
        "deps: query on missing node fails");
  check(!g.defuse_forward(id_t{uintlen_t(0)}),
        "deps: defuse_forward on missing node fails");
  check(!g.make_edge(id_t{uintlen_t(0)}, id_t{uintlen_t(0)}),
        "deps: make_edge on empty graph fails");
  check(g.is_unrecoverable(id_t{uintlen_t(0)}),
        "deps: is_unrecoverable on missing node is true");
  space_t init{ux_state_e::fresh, ux_state_e::made};
  id_t A = g.make_node(init, init);
  id_t B = g.make_node(init, init);
  id_t C = g.make_node(init, init);
  check(g.node_count() == 3 && A.index() == 0 && B.index() == 1 &&
            C.index() == 2,
        "deps: make_node returns sequential ids");
  check(g.make_edge(A, B), "deps: make_edge(A,B) registers B-depends-on-A");
  check(g.make_edge(B, C), "deps: make_edge(B,C) registers C-depends-on-B");
  check(!g.make_edge(A, A), "deps: self-dependency edge is rejected");
  check(!g.make_edge(A, id_t{uintlen_t(99)}),
        "deps: make_edge to missing node fails");
  check(g.dependency(B, true).connection_count() == 1,
        "deps: dependency(B,forward) sees one connection");
  auto bconns = g.dependency(B, true).get_connections(g.get_connections_view());
  check(bconns.size() == 1 && bconns[0] == A.index(),
        "deps: B's forward connections list is [A]");
  // batch construction faces:
  graph_t g2{};
  id_t n[4]{};
  g2.make_nodes(std::span<id_t>(n), init, init);
  check(n[0].index() == 0 && n[3].index() == 3 && g2.node_count() == 4,
        "deps: make_nodes fills a span of ids");
  check(g2.make_nodes_get_first(2, init, init).index() == 4 &&
            g2.node_count() == 6,
        "deps: make_nodes_get_first returns first id of batch");
  graph_t g2b{};
  id_t m[4]{};
  g2b.make_nodes(std::span<id_t>(m), init, init);
  check(g2b.make_edges(m[0], std::span<const id_t>(m + 1, 0)),
        "deps: make_edges with empty span succeeds trivially");
  check(g2b.make_edges(m[0], std::span<const id_t>(m + 1, 3)),
        "deps: make_edges(dependency, span of dependents) batch");
  check(g2b.make_edges(std::span<const id_t>(m + 1, 2), m[3]),
        "deps: make_edges(span of dependencies, dependent) reverse batch");
  check(g2b.dependency(m[3], true).connection_count() == 3 &&
            g2b.dependency(m[1], false).connection_count() == 1,
        "deps: batch edges give m3 three dependencies, m1 one dependent");
  // main wave flow on A -> B -> C:
  check(g.query_forward(A), "deps: query_forward seeds the in-degree-0 node A");
  check(!g.query_forward(B),
        "deps: query_forward rejects B whose dependency is unresolved");
  unsigned fn_calls = 0, passive_hits = 0, ids_seen = 0;
  uintlen_t rem = g.run_all_callback(10, [&](auto &&id_view) noexcept {
    ++fn_calls;
    for (auto id : id_view) {
      ++ids_seen;
      auto ps = g.passive_trigger(id);
      passive_hits += ps.forward.has_value();
      g.defuse_forward(id);
    }
  });
  check(fn_calls == 4 && ids_seen == 3, "deps: wave callback runs 4 times (3 "
                                        "event waves + 1 empty) seeing 3 ids");
  check(
      passive_hits == 3,
      "deps: passive_trigger reports a forward signal per resolved wave node");
  check(rem == 7,
        "deps: run_all_callback returns remaining limit 7 after 3 waves");
  check(!g.is_unresolved(A, flags_e::forward) &&
            !g.is_unresolved(B, flags_e::forward) &&
            !g.is_unresolved(C, flags_e::forward),
        "deps: A,B,C all resolved in forward direction after waves");
  check(g.is_unresolved(A, flags_e::backward),
        "deps: backward direction stays unresolved (only forward was driven)");
  check(g.get_node(B)->directions[0].current == ux_state_e::invalid,
        "deps: get_node exposes resolved forward state (directions[0])");
  check(!g.events_running(), "deps: events_running false outside a wave");
  unsigned fails = 0;
  for (auto id : g.view_all_fail_ids(flags_e::forward))
    ++fails;
  check(fails == 0,
        "deps: view_all_fail_ids empty after full forward resolution");
  unsigned rr[3] = {}, ri = 0;
  for (auto &&row : g.get_range_id_view()) {
    for (auto id : row)
      ++rr[ri];
    ++ri;
  }
  check(rr[0] == 1 && rr[1] == 1 && rr[2] == 0,
        "deps: get_range_id_view rows (dependents) = [1,1,0]");
  // unresolved view before any resolution:
  graph_t g3{};
  id_t X = g3.make_node(init, init);
  id_t Y = g3.make_node(init, init);
  g3.make_edge(X, Y);
  unsigned fails2 = 0;
  for (auto id : g3.view_all_fail_ids(flags_e::forward))
    ++fails2;
  check(fails2 == 2, "deps: view_all_fail_ids lists both unresolved nodes");
  // bidirectional query on an isolated node:
  graph_t g5{};
  id_t iso = g5.make_node(init, init);
  check(
      g5.query_bidirectional(iso),
      "deps: query_bidirectional succeeds on isolated node (both directions)");
  // one-wave + mid-state defuse on P -> Q:
  graph_t g4{};
  id_t P = g4.make_node(init, init);
  id_t Q = g4.make_node(init, init);
  g4.make_edge(P, Q);
  g4.query_forward(P);
  bool ran = g4.run_one_callback([&](auto &&view) noexcept {
    for (auto id : view)
      g4.defuse(id, space_t{ux_state_e::done, ux_state_e::invalid},
                flags_e::forward);
  });
  check(ran, "deps: run_one_callback processes one wave and reports events");
  check(g4.get_node(P)->directions[0].current == ux_state_e::done &&
            g4.get_node(P)->directions[0].trigger == ux_state_e::done,
        "deps: mid-state defuse {done,invalid} re-triggers the node "
        "(trigger-freedom quirk)");
  check(g4.get_node(P)->directions[0].is_triggered(),
        "deps: mid-state defused node latches triggered "
        "(current==trigger==done)");
  check(g4.is_unresolved(P, flags_e::forward),
        "deps: mid-state defuse leaves node incomplete");
  bool ran2 = g4.run_one_callback([&](auto &&view) noexcept {
    for (auto id : view)
      g4.defuse_forward(id);
  });
  check(ran2 && !g4.is_unresolved(Q, flags_e::forward),
        "deps: dependent Q resolves in the next wave after mid-state defuse");
  graph_t gE{};
  check(!gE.run_one_callback([&](auto &&) noexcept {}),
        "deps: run_one_callback on empty graph returns false");
  g.reserve(4, 8);
  g.reserve_per_node(2);
  g.clear();
  check(g.node_count() == 0, "deps: clear resets node_count");
}

// ---------------------------------------------------------------- udeps_query
inline void udeps_faces() {
  namespace gns = mjz::graph_ns;
  using graph_t = gns::basic_uni_dependency_graph_base_t<ux_ver_v>;
  using id_t = gns::base_node_id_t<ux_ver_v>;
  graph_t g{};
  check(g.node_count() == 0, "udeps: fresh uni graph has node_count 0");
  check(g.seed_all_nodes() == 0, "udeps: empty graph seeds 0 nodes");
  id_t A = g.make_node();
  id_t B = g.make_node();
  id_t C = g.make_node();
  id_t D = g.make_node(true);
  check(D.index() == 3 && g.is_complete(D),
        "udeps: make_node(complete=true) makes a completed node");
  check(!g.query(D), "udeps: completed node cannot be queried");
  check(!g.make_edge(A, D), "udeps: edge into completed dependent is rejected "
                            "(premature completion)");
  check(g.is_unrecoverable(D),
        "udeps: failed edge poisons the completed dependent to unrecoverable");
  g.make_edge(A, B);
  g.make_edge(B, C);
  check(!g.make_edge(A, A), "udeps: self edge rejected");
  check(!g.make_edge(A, id_t{uintlen_t(99)}),
        "udeps: edge to missing node rejected");
  check(g.get_node(B)->in_degree() == 1,
        "udeps: get_node copy exposes in_degree 1 for B");
  check(!!g.get_node_cref(A), "udeps: get_node_cref on live node is truthy");
  check(g.is_unresolved(B) && !g.is_failed(B),
        "udeps: unrun node is unresolved but NOT failed (is_failed = fatal "
        "only)");
  check(g.query(A), "udeps: query seeds the zero-in-degree node A");
  check(!g.query(B), "udeps: query rejects node with pending dependency");
  check(!g.query(id_t{uintlen_t(99)}), "udeps: query on missing node fails");
  unsigned fn_calls = 0;
  uintlen_t rem = g.run_all_callback(10, [&](auto &&ids) noexcept {
    ++fn_calls;
    for (auto id : ids)
      g.defuse(id);
  });
  check(fn_calls == 4, "udeps: wave callback runs 4 times for 3-node chain");
  check(rem == 7, "udeps: run_all_callback returns remaining limit 7");
  check(g.is_complete(A) && g.is_complete(B) && g.is_complete(C),
        "udeps: all chain nodes complete after waves");
  check(!g.is_unresolved(A) && !g.is_failed(A),
        "udeps: no unresolved/failed chain nodes after resolution");
  unsigned fails = 0;
  for (auto id : g.view_all_fail_ids())
    ++fails;
  check(fails == 1, "udeps: view_all_fail_ids shows only the poisoned node D");
  auto arow = g.dependency(A).get_connections(g.get_connections_view());
  check(arow.size() == 2 && arow[0] == D.index() && arow[1] == B.index(),
        "udeps: A's connections list [D,B] (failed edge still registers, push "
        "order)");
  unsigned rows_sz[4] = {}, ri = 0;
  for (auto &&row : g.get_range_id_view()) {
    for (auto id : row)
      ++rows_sz[ri];
    ++ri;
  }
  check(rows_sz[0] == 2 && rows_sz[1] == 1 && rows_sz[2] == 0 &&
            rows_sz[3] == 0,
        "udeps: get_range_id_view rows (dependents per node) = [2,1,0,0]");
  check(!g.events_running(), "udeps: events_running false outside a wave");
  // batch construction and full resolution:
  graph_t g2{};
  id_t n[4]{};
  g2.make_nodes(std::span<id_t>(n));
  check(g2.make_edges(n[0], std::span<const id_t>(n + 1, 3)),
        "udeps: make_edges(dependency, span of dependents) batch");
  check(g2.make_edges(std::span<const id_t>(n + 1, 2), n[3]),
        "udeps: make_edges(span of dependencies, dependent) batch");
  check(g2.get_node(n[3])->in_degree() == 3 &&
            g2.get_node(n[2])->in_degree() == 1,
        "udeps: batch edges give n3 in-degree 3, n2 in-degree 1");
  g2.seed_all_nodes();
  uintlen_t rem2 = g2.run_all_callback(8, [&](auto &&ids) noexcept {
    for (auto id : ids)
      g2.defuse(id);
  });
  check(rem2 == 5 && g2.is_complete(n[0]) && g2.is_complete(n[3]),
        "udeps: batch graph resolves in 3 waves (limit 8 -> 5)");
  // reserve/clear:
  graph_t g3{};
  g3.reserve(4, 8);
  g3.reserve_per_node(2);
  (void)g3.make_node();
  check(true, "udeps: reserve/reserve_per_node usable before building");
  g3.clear();
  check(g3.node_count() == 0, "udeps: clear resets node_count");
}

// ---------------------------------------------------------------- rdeps_query
inline void rdeps_faces() {
  namespace gns = mjz::graph_ns;
  using graph_t = gns::basic_unsafe_uni_dependency_graph_base_t<ux_ver_v>;
  using id_t = gns::base_node_id_t<ux_ver_v>;
  graph_t g{};
  check(g.node_count() == 0 && g.node_size_limit() == 0,
        "rdeps: empty unsafe graph has live and slot counts 0");
  check(g.seed_all_nodes() == 0, "rdeps: empty graph seeds 0");
  id_t A = g.make_node();
  id_t B = g.make_node();
  id_t C = g.make_node();
  check(g.node_count() == 3 && g.node_size_limit() == 3,
        "rdeps: make_node grows live count and slot limit together");
  g.make_edge(A, B);
  g.make_edge(B, C);
  check(g.get_node(B).in_degree() == 1,
        "rdeps: get_node returns a copy exposing in_degree");
  check(g.query(A), "rdeps: query seeds the zero-in-degree node A");
  unsigned fn_calls = 0;
  uintlen_t rem = g.run_all_callback(10, [&](auto &&ids) noexcept {
    ++fn_calls;
    for (auto id : ids)
      g.defuse_and_free(id);
  });
  check(fn_calls == 4 && rem == 7,
        "rdeps: defuse_and_free waves: 4 callbacks, remaining limit 7");
  check(g.node_count() == 0 && g.node_size_limit() == 3,
        "rdeps: freed nodes recycle: live count 0, slot limit 3");
  check(!g.is_unresolved(A),
        "rdeps: freed node reports not-unresolved (complete sentinel)");
  id_t R = g.make_node();
  check(R.index() == 2 && g.node_count() == 1,
        "rdeps: make_node after frees recycles last freed id (2)");
  g.clear();
  check(g.node_count() == 0 && g.node_size_limit() == 0,
        "rdeps: clear resets live count and slot limit");
  // the "yield" quirk: defuse_and_yield re-triggers until the limit is spent:
  graph_t g2{};
  id_t Y = g2.make_node();
  g2.query(Y);
  unsigned spins = 0;
  uintlen_t rem2 = g2.run_all_callback(3, [&](auto &&ids) noexcept {
    ++spins;
    for (auto id : ids)
      g2.defuse_and_yield(id);
  });
  check(rem2 == 0 && spins == 3 && g2.node_count() == 1,
        "rdeps: defuse_and_yield re-triggers the node every wave until limit");
  check(g2.is_unresolved(Y), "rdeps: yielded node stays unresolved");
  g2.clear();
}

// ---------------------------------------------------------------- stated_query
struct ux_event_t {
  using signal_t =
      mjz::graph_ns::previous_states_t<mjz::version_t{},
                                       mjz::graph_ns::ux_state_e::invalid>;
  signal_t signal{};
  static inline unsigned ignite_v = 0;
  static inline unsigned join_v = 0;
  static inline unsigned defuse_v = 0;
  constexpr ux_event_t() noexcept = default;
  constexpr explicit ux_event_t(signal_t s) noexcept : signal{s} {}
  void ignite() noexcept { ++ignite_v; }
  void join() noexcept { ++join_v; }
  void defuse(auto &graph) noexcept {
    ++defuse_v;
    graph.defuse_forward(signal.id);
  }
};

struct ux_uni_event_t {
  using id_t = mjz::graph_ns::base_node_id_t<mjz::version_t{}>;
  id_t id{};
  static inline unsigned ignite_v = 0;
  static inline unsigned defuse_v = 0;
  constexpr ux_uni_event_t() noexcept = default;
  constexpr explicit ux_uni_event_t(id_t i) noexcept : id{i} {}
  void ignite() noexcept { ++ignite_v; }
  void join() noexcept {}
  void defuse(auto &graph) noexcept {
    ++defuse_v;
    graph.defuse(id);
  }
};

struct ux_uni_free_event_t {
  using id_t = mjz::graph_ns::base_node_id_t<mjz::version_t{}>;
  id_t id{};
  static inline unsigned ignite_v = 0;
  constexpr ux_uni_free_event_t() noexcept = default;
  constexpr explicit ux_uni_free_event_t(id_t i) noexcept : id{i} {}
  void ignite() noexcept { ++ignite_v; }
  void join() noexcept {}
  void defuse(auto &graph) noexcept { graph.defuse_and_free(id); }
};

struct ux_mcc_event_t {
  using signal_t = mjz::graph_ns::previous_states_t<
      mjz::version_t{}, mjz::graph_ns::states_ns::states_e::max_invalid_v>;
  signal_t signal{};
  static inline unsigned ignite_v = 0;
  constexpr ux_mcc_event_t() noexcept = default;
  constexpr explicit ux_mcc_event_t(signal_t s) noexcept : signal{s} {}
  void ignite() noexcept { ++ignite_v; }
  void join() noexcept {}
  void defuse(auto &graph) noexcept { graph.defuse_forward(signal.id); }
};

inline void stated_faces() {
  namespace gns = mjz::graph_ns;
  using id_t = gns::base_node_id_t<ux_ver_v>;
  using space_t = gns::base_state_space_t<ux_ver_v, ux_state_e::invalid>;
  using flags_e = gns::basic_dependency_graph_flags_e;
  space_t init{ux_state_e::fresh, ux_state_e::made};
  // basic_dependency_graph_t + event dispatch (ignite/join/defuse):
  using egraph_t =
      gns::basic_dependency_graph_t<ux_ver_v, ux_event_t, ux_state_e::invalid>;
  egraph_t g{};
  id_t A = g.make_node(init, init);
  id_t B = g.make_node(init, init);
  id_t C = g.make_node(init, init);
  g.make_edge(A, B);
  g.make_edge(B, C);
  g.query_forward(A);
  ux_event_t::ignite_v = 0;
  ux_event_t::join_v = 0;
  ux_event_t::defuse_v = 0;
  uintlen_t rem = g.run_all(10);
  check(rem == 7,
        "stated: basic_dependency_graph_t::run_all returns remaining 7");
  check(ux_event_t::ignite_v == 3 && ux_event_t::join_v == 3 &&
            ux_event_t::defuse_v == 3,
        "stated: ignite/join/defuse each fire once per wave node (3)");
  check(!g.is_unresolved(A, flags_e::forward) &&
            !g.is_unresolved(C, flags_e::forward),
        "stated: chain fully resolved forward through events");
  check(!g.run_one(),
        "stated: run_one on drained graph returns false (empty wave)");
  // run_one twice on a 2-node chain:
  egraph_t g2{};
  id_t P = g2.make_node(init, init);
  id_t Q = g2.make_node(init, init);
  g2.make_edge(P, Q);
  g2.query_forward(P);
  ux_event_t::ignite_v = 0;
  check(g2.run_one(), "stated: run_one processes the first wave");
  check(g2.run_one(), "stated: run_one processes the dependent wave");
  check(!g2.run_one(), "stated: run_one drains to false");
  check(ux_event_t::ignite_v == 2, "stated: run_one fired 2 events in total");
  // signal_dependency_graph_t:
  using sgraph_t =
      gns::signal_dependency_graph_t<ux_ver_v, ux_state_e::invalid>;
  sgraph_t sg{};
  id_t SP = sg.make_node(init, init);
  id_t SQ = sg.make_node(init, init);
  sg.make_edge(SP, SQ);
  sg.query_forward(SP);
  unsigned signals = 0;
  uintlen_t srem = sg.run_all(10, [&](auto &graph, auto signal) noexcept {
    ++signals;
    graph.defuse_forward(signal.id);
  });
  check(srem == 8 && signals == 2, "stated: signal graph run_all delivers 2 "
                                   "signals over 2 waves (limit 10 -> 8)");
  check(!sg.is_unresolved(SQ, flags_e::forward),
        "stated: signal graph resolves the dependent");
  // basic_uni_dependency_graph_t (event-driven uni graph):
  using ugraph_t = gns::basic_uni_dependency_graph_t<ux_ver_v, ux_uni_event_t>;
  ugraph_t ug{};
  id_t U = ug.make_node();
  id_t V = ug.make_node();
  ug.make_edge(U, V);
  ug.query(U);
  ux_uni_event_t::ignite_v = 0;
  ux_uni_event_t::defuse_v = 0;
  uintlen_t urem = ug.run_all(10);
  check(
      urem == 8 && ux_uni_event_t::ignite_v == 2 &&
          ux_uni_event_t::defuse_v == 2,
      "stated: uni event graph resolves 2-node chain (2 waves, limit 10 -> 8)");
  check(ug.is_complete(V), "stated: uni event graph completes the dependent");
  // signal_uni_dependency_graph_t:
  using sugraph_t = gns::signal_uni_dependency_graph_t<ux_ver_v>;
  sugraph_t sug{};
  id_t M = sug.make_node();
  id_t N = sug.make_node();
  sug.make_edge(M, N);
  sug.query(M);
  unsigned sig2 = 0;
  uintlen_t srem2 = sug.run_all(10, [&](auto &graph, auto node) noexcept {
    ++sig2;
    graph.defuse(node);
  });
  check(srem2 == 8 && sig2 == 2, "stated: signal uni graph run_all delivers 2 "
                                 "node signals (limit 10 -> 8)");
  check(sug.is_complete(N), "stated: signal uni graph completes the dependent");
  // basic_unsafe_uni_dependency_graph_t (event + recycling):
  using rugraph_t =
      gns::basic_unsafe_uni_dependency_graph_t<ux_ver_v, ux_uni_free_event_t>;
  rugraph_t rug{};
  id_t RA = rug.make_node();
  id_t RB = rug.make_node();
  rug.make_edge(RA, RB);
  rug.query(RA);
  ux_uni_free_event_t::ignite_v = 0;
  uintlen_t rrem = rug.run_all(10);
  check(rrem == 8 && ux_uni_free_event_t::ignite_v == 2,
        "stated: unsafe uni event graph runs 2 waves (limit 10 -> 8)");
  check(rug.node_count() == 0 && rug.node_size_limit() == 2,
        "stated: unsafe event graph frees (recycles) all nodes");
}

inline void stated_states_ns_faces() {
  namespace gns = mjz::graph_ns;
  namespace sns = gns::states_ns;
  using id_t = gns::base_node_id_t<ux_ver_v>;
  using flags_e = gns::basic_dependency_graph_flags_e;
  // MCC states graph:
  using mgraph_t = sns::stated_dependency_graph_t<ux_ver_v, ux_mcc_event_t>;
  using mspace_t =
      gns::base_state_space_t<ux_ver_v, sns::states_e::max_invalid_v>;
  mgraph_t mg{};
  mspace_t minit{sns::states_e::none, sns::states_e::AST_v};
  id_t MA = mg.make_node(minit, minit);
  id_t MB = mg.make_node(minit, minit);
  mg.make_edge(MA, MB);
  mg.query_forward(MA);
  ux_mcc_event_t::ignite_v = 0;
  uintlen_t mrem = mg.run_all(10);
  check(
      mrem == 8 && ux_mcc_event_t::ignite_v == 2,
      "stated: states_ns::stated_dependency_graph_t resolves MCC-state chain");
  check(!mg.is_unresolved(MB, flags_e::forward),
        "stated: MCC-state dependent resolved");
  // infinite-state graph (inf_states_e::invalid), driven via the signal face:
  using isig_t =
      gns::signal_dependency_graph_t<ux_ver_v, sns::inf_states_e::invalid>;
  using ispace_t =
      gns::base_state_space_t<ux_ver_v, sns::inf_states_e::invalid>;
  isig_t ig{};
  ispace_t iinit{sns::inf_states_e(0), sns::inf_states_e(1)};
  id_t IA = ig.make_node(iinit, iinit);
  id_t IB = ig.make_node(iinit, iinit);
  ig.make_edge(IA, IB);
  ig.query_forward(IA);
  unsigned isig = 0;
  uintlen_t irem = ig.run_all(10, [&](auto &graph, auto s) noexcept {
    ++isig;
    graph.defuse_forward(s.id);
  });
  check(irem == 8 && isig == 2, "stated: infinite-state (inf_states_e) signal "
                                "graph resolves 2-node chain");
}

inline void stated_str_faces() {
  namespace sns = mjz::graph_ns::states_ns;
  auto sv = sns::state_to_str(sns::states_e::AST_v);
  check(sv.size() == 5,
        "stated: state_to_str(states_e) names the state (\"AST_v\")");
  check(sns::state_to_str(sns::inf_states_e::invalid) == -1,
        "stated: state_to_str(inf_states_e) yields the int32 state value");
}

// ---------------------------------------------------------------- algo.hpp
inline void algo_faces() {
  namespace an = mjz::graph_ns;
  using forest_t = an::traversal_result_t<ux_ver_v>;
  std::vector<std::vector<uintlen_t>> rows{{1}, {2}, {0, 3}, {}};
  forest_t fg = an::make_basic_forest<ux_ver_v>(rows);
  check(fg.node_count() == 4 && fg.edge_count() == 4,
        "algo: make_basic_forest builds CSR forest (4 nodes, 4 edges)");
  check(fg.is_graph() && fg.invariant(),
        "algo: forest invariant/is_graph hold on cyclic graph");
  auto t2 = fg.get_toes_of(uintlen_t(2));
  check(t2.size() == 2 && t2[0] == 0 && t2[1] == 3,
        "algo: get_toes_of(2) = [0,3]");
  auto [from, to] = fg.get_edge_from_to(uintlen_t(2));
  check(from == 2 && to == 0, "algo: get_edge_from_to maps edge 2 to (2,0)");
  forest_t inv = fg.make_inv();
  auto i0 = inv.get_toes_of(uintlen_t(0));
  check(inv.node_count() == 4 && i0.size() == 1 && i0[0] == 2,
        "algo: make_inv: predecessors of 0 = [2]");
  auto eg = an::make_edgeless_graph<ux_ver_v>(3);
  check(eg.node_count() == 3 && eg.edge_count() == 0,
        "algo: make_edgeless_graph(3) is 3 nodes, 0 edges");
  // SCC:
  auto scc = an::calculate_strongly_connected_components<ux_ver_v>(fg);
  auto srange = scc.range();
  uintlen_t row0n = 0, row0first = 0, row1n = 0, r_i = 0;
  for (auto &&row : srange) {
    if (r_i == 0) {
      row0n = uintlen_t(std::ranges::distance(row));
      row0first = *std::ranges::begin(row);
    }
    if (r_i == 1)
      row1n = uintlen_t(std::ranges::distance(row));
    ++r_i;
  }
  check(r_i == 2 && row0n == 1 && row0first == 3,
        "algo: SCC row 0 is the singleton {3} (reverse topological order)");
  check(row1n == 3, "algo: SCC row 1 groups the 3-cycle {0,1,2}");
  auto [scc2, idx] =
      an::calculate_strongly_connected_components_with_index<ux_ver_v>(fg);
  check(idx.size() == 4 && idx[0] == idx[1] && idx[1] == idx[2] &&
            idx[3] != idx[0],
        "algo: scc_with_index maps cycle nodes into one SCC");
  // topological sort (acyclic):
  std::vector<std::vector<uintlen_t>> arows{{1}, {2}, {}};
  forest_t ag = an::make_basic_forest<ux_ver_v>(arows);
  auto [order, waves] =
      an::calculate_acyclic_graph_topological_sort_components<ux_ver_v>(ag);
  check(waves == 3 && order.size() == 3 && order[0] == 0 && order[1] == 1 &&
            order[2] == 2,
        "algo: toposort of chain 0->1->2 = [0,1,2] in 3 waves");
  // cycle detection (degenerate: cyclic graph):
  std::vector<std::vector<uintlen_t>> crows{{1}, {0}};
  forest_t cg = an::make_basic_forest<ux_ver_v>(crows);
  auto [corder, cwaves] =
      an::calculate_acyclic_graph_topological_sort_components<ux_ver_v>(cg);
  check(cwaves == 0 && corder.size() == 2 && corder[0] == uintlen_t(-1) &&
            corder[1] == uintlen_t(-1),
        "algo: toposort of cyclic graph emits -1 placeholders and 0 waves");
  // sequenced components over SCC forest:
  auto [sec, wc] = an::calculate_graph_sequenced_components<ux_ver_v>(scc, fg);
  check(wc == 2 && sec[0] == -1 && sec[3] == 2,
        "algo: sequenced components: cycle nodes negative wave, tail positive");
  // dominators (acyclic chain from entry 0):
  auto idoms = an::calculate_dominators_from_entry<ux_ver_v>(uintlen_t(0), ag,
                                                             ag.make_inv());
  check(idoms.size() == 3 && idoms[0] == 0 && idoms[1] == 0 && idoms[2] == 1,
        "algo: dominators of chain from entry 0 = [0,0,1]");
  // dijkstra:
  std::vector<std::vector<uintlen_t>> wrows{{1, 2}, {2}, {3}, {}};
  forest_t wg = an::make_basic_forest<ux_ver_v>(wrows);
  std::vector<uintlen_t> weights{1, 5, 1, 7};
  auto parents =
      an::calculate_shortest_positive_path<ux_ver_v>(uintlen_t(0), wg, weights);
  check(parents.size() == 4 && parents[0] == uintlen_t(-1) && parents[1] == 0 &&
            parents[2] == 1 && parents[3] == 2,
        "algo: dijkstra shortest-path parents [_,0,1,2]");
  auto dists =
      an::calculate_shortest_positive_path_entry_edge_distance<ux_ver_v>(
          uintlen_t(0), wg, weights);
  check(dists.size() == 8 && dists[0] == 0 && dists[1] == 1 && dists[2] == 2 &&
            dists[3] == 9,
        "algo: dijkstra distances [0,1,2,9] for weights {1,5,1,7}");
  // BFS levels:
  std::vector<uintlen_t> level(4, 0);
  std::vector<uintlen_t> orderbuf(4, 0);
  unsigned entries = 0, tree_edges = 0, visited_edges = 0;
  auto [maxlvl, visited] =
      an::calculate_breadth_first_levels_no_parent<ux_ver_v>(
          std::span<uintlen_t>(level), std::span<uintlen_t>(orderbuf), wg,
          std::views::iota(uintlen_t(0), uintlen_t(4)),
          [&](uintlen_t, uintlen_t) noexcept { ++entries; },
          [&](an::edge_id_t<ux_ver_v>) noexcept { ++tree_edges; },
          [&](an::edge_id_t<ux_ver_v>) noexcept { ++visited_edges; });
  check(maxlvl == 3 && visited == 4 && entries == 4,
        "algo: BFS from 0: max level 3, 4 nodes visited");
  check(tree_edges == 3 && visited_edges == 1,
        "algo: BFS tree edges 3, non-tree (already-visited) edges 1");
  check(level[0] == 1 && level[1] == 2 && level[2] == 2 && level[3] == 3,
        "algo: BFS level array [1,2,2,3]");
  // DSU:
  std::vector<uintlen_t> buf(6, 0);
  an::disjoint_set_union_t<ux_ver_v, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(buf)};
  dsu.init(3);
  bool u01 = dsu.find_and_unite_root(0, 1);
  bool u02 = dsu.find_and_unite_root(0, 1);
  check(u01 && !u02,
        "algo: DSU find_and_unite_root unites once, false on repeat");
  check(dsu.is_united(0, 1) && !dsu.is_united(0, 2),
        "algo: DSU is_united reflects unions");
  dsu.find_and_unite_root(1, 2);
  check(dsu.is_united(0, 2), "algo: DSU union is transitive");
  // the aggregate face defined in algo.hpp itself:
  auto big = an::calculate_too_much_t<ux_ver_v>::make(rows);
  check(
      big.immediate_dominators.size() == 4 &&
          big.immediate_dominators[0] == 0 &&
          big.immediate_dominators[1] == 1 &&
          big.immediate_dominators[2] == 2 && big.immediate_dominators[3] == 2,
      "algo: calculate_too_much_t::make idoms = [0,1,2,2] on cycle+tail graph");
  check(big.sequenced_components.first[0] == -1 &&
            big.sequenced_components.first[3] == 2 &&
            big.sequenced_components.second == 2,
        "algo: calculate_too_much_t::make sequenced components (waves 2)");
  check(big.edge_of_node.node_count() == 4 &&
            big.pred_of_node.get_toes_of(uintlen_t(1))[0] == 0,
        "algo: calculate_too_much_t::make keeps edge and predecessor forests");
  unsigned s0 = 0, s1 = 0, s_i = 0;
  auto scr = big.strongly_connected_components.range();
  for (auto &&row : scr) {
    if (s_i == 0)
      s0 = unsigned(std::ranges::distance(row));
    if (s_i == 1)
      for (auto node : row)
        ++s1;
    ++s_i;
  }
  check(
      big.strongly_connected_components.node_count() == 2 && s0 == 1 && s1 == 3,
      "algo: calculate_too_much_t::make SCCs: singleton first, 3-cycle second");
}

inline int ux_queries() {
  total_v = 0;
  failed_v = 0;
  bdeps_node_id_faces();
  bdeps_edges_faces();
  deps_state_space_faces();
  deps_directed_faces();
  deps_graph_faces();
  udeps_faces();
  rdeps_faces();
  stated_faces();
  stated_states_ns_faces();
  stated_str_faces();
  algo_faces();
  std::printf("ux_queries: %u/%u checks passed, %u failed\n",
              total_v - failed_v, total_v, failed_v);
  return int(failed_v);
}

} // namespace ux_q

// global entry point (the driver includes this header and calls ux_queries()).
inline int ux_queries() { return ux_q::ux_queries(); }

#endif // MJZ_UX_usage_queries_FILE_
