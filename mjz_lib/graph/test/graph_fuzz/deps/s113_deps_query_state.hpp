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
SOFTWARE.*/

// s113_deps_query_state.hpp -- THE DEPS STATE MACHINE FAMILY : the whole
// bidirectional dependency graph of deps_query.hpp -- the base_state_space_t
// lattice + latches , the directed_state_space_t tags / decs / format bodies ,
// and basic_dependency_graph_base_t itself ( one public label -- every
// worklist member is public , so every one is driven DIRECT ) -- against
// plain-c++ mirrors over random dependency graphs :
// ( s113a ) state_to_str_impl_ -- the ADL-named states_e flavor vs the
//   enumerator names , the no-hook fallback ( fuzz_dst_e ) vs the raw
//   underlying , the garbage enum the "unknown" name , the base pv hook ;
// ( s113b ) the base lattice -- is_incomplete / is_triggered /
//   is_unrecoverable / is_asleep / refresh / error vs the mirror over drawn
//   ( current , trigger ) pairs , the beyond-cap garbage values included ;
// ( s113c ) the directed node -- can_trigger / dec_zero_in_degree / the
//   active-passive tags / get_passive_trigger / the two format bodies + the
//   make_resolution_query_impl_ micro ( the can-veto and the duplicate
//   face ) ;
// ( s113d ) the build -- make_nodes_get_first / make_nodes_impl /
//   make_node_temp_impl / make_edge_impl ( +impl2 ) / reserve_impl /
//   edge_reserve_impl / the accessors ( dependency , dependency_node ,
//   get_node , get_node_cref , is_inbounds , the junk ids n..n+4 + the
//   sentinel ) / the two range views vs my own adjacency / the format faces
//   vs built needles ;
// ( s113e ) the wave drive -- query_bidirectional seeds ,
//   run_resolution_queries + run_all_callback + events_running , the three
//   defuse faces + defuse_bimpl + defuse_resolution_impl1 riding the
//   callback -- the seed wave vs the no-parent-or-no-child mirror , the
//   wave count vs the max-rank mirror , full completion , then the poison
//   edge + the fail views ( is_unrecoverable_bimpl / is_unresolved_bimpl /
//   is_failed_bimpl / view_all_fail_ids + _bimpl ) vs the mirror boards ;
// ( s113f ) the two-node chain -- query_forward / query_backward , the
//   query_bimpl push micro , run_one_callback , defuse_forward /
//   defuse_backward , the passive_trigger previous states vs the
//   marked-direction mirror ;
// ( s113g ) the degenerates -- the empty graph ( the zero wave , the empty
//   views , the empty formats ) , the all-failed board ( nothing ever
//   fires ) , the cycle taint set , the self-edge refusal .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s113_deps_query_state_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s113_deps_query_state_FILE_

#include "../../../deps_query.hpp"
#include "../../../stated_query.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s113_deps_query_state(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s113]\n");

  // the family aliases ( fuzz_dst_e -- the campaign 's own client enum ,
  // the invalid cap 3 ) + the format helpers ( the copy owns the bytes --
  // the str faces return by value )
  using dst_e = fuzz_dst_e;
  using bstate_t = base_state_space_t<pi_version_v, dst_e::max_invalid_v>;
  using dstate_t = directed_state_space_t<pi_version_v, dst_e::max_invalid_v>;
  using graph_t =
      basic_dependency_graph_base_t<pi_version_v, dst_e::max_invalid_v>;
  using id_t = base_node_id_t<pi_version_v>;
  using flags_e = basic_dependency_graph_flags_e;
  constexpr uint64_t cap = uint64_t(dst_e::max_invalid_v);
  constexpr bstate_t asleep_sp = bstate_t{dst_e::s0, dst_e::s1};
  auto to_txt = [](const auto &s) noexcept {
    return std::string(s.data(), s.size());
  };
  auto count_sub = [](const std::string &s, const std::string &sub) noexcept {
    uintlen_t cnt = 0;
    std::string::size_type p = 0;
    while ((p = s.find(sub, p)) != std::string::npos) {
      ++cnt;
      p += sub.size();
    }
    return cnt;
  };

  // ( s113a ) state_to_str_impl_ : the named flavor , the fallback , the
  // garbage -- plus the base pv hook ( the same value the hook must give )
  {
    const states_ns::states_e named[5] = {
        states_ns::states_e::none, states_ns::states_e::AST_v,
        states_ns::states_e::type_check_v, states_ns::states_e::codegen_v,
        states_ns::states_e::eval_v};
    const char *names[5] = {"none", "AST_v", "type_check_v", "codegen_v",
                            "eval_v"};
    for (uintlen_t k = 0; k < 5; ++k) {
      auto got = state_to_str_impl_<pi_version_v>(named[k]);
      std::string_view sv(got.data(), got.size());
      if (sv != names[k])
        fail("deps-str-named", seed);
      g_checks++;
    }
    {
      auto got = state_to_str_impl_<pi_version_v>(states_ns::states_e(99));
      std::string_view sv(got.data(), got.size());
      if (sv != "unknown")
        fail("deps-str-garbage", seed);
      g_checks++;
    }
    for (uint64_t v = 0; v < 4; ++v) {
      if (uint64_t(state_to_str_impl_<pi_version_v>(dst_e(uint8_t(v)))) != v)
        fail("deps-str-fallback", seed);
      g_checks++;
    }
    const bstate_t pb{dst_e::s2, dst_e::s2};
    if (uint64_t(pb.basic_format_specs_formatted_pv_fn_(0)) != 2)
      fail("deps-base-pv-fn", seed);
    g_checks++;
  }

  // ( s113b ) the base lattice : the four predicates + refresh + error vs
  // the mirror over drawn pairs ( 0..4 -- the 4 is the beyond-cap garbage )
  {
    auto inc_m = [&](uint64_t cc, uint64_t tt) noexcept {
      return std::min(tt, cc) < cap;
    };
    auto trg_m = [&](uint64_t cc, uint64_t tt) noexcept {
      return tt <= cc && cc < cap;
    };
    auto unr_m = [&](uint64_t cc, uint64_t tt) noexcept {
      return (cap <= cc || cap < tt) && inc_m(cc, tt);
    };
    auto slp_m = [&](uint64_t cc, uint64_t tt) noexcept {
      return inc_m(cc, tt) && !trg_m(cc, tt) && !unr_m(cc, tt);
    };
    for (uintlen_t k = 0; k < 24; ++k) {
      const uint64_t cc = g_div.mod(rng(), 5, seed);
      const uint64_t tt = g_div.mod(rng(), 5, seed);
      const bstate_t me{dst_e(uint8_t(cc)), dst_e(uint8_t(tt))};
      if (me.is_incomplete() != inc_m(cc, tt))
        fail("base-inc", seed);
      if (me.is_triggered() != trg_m(cc, tt))
        fail("base-trg", seed);
      if (me.is_unrecoverable() != unr_m(cc, tt))
        fail("base-unrec", seed);
      if (me.is_asleep() != slp_m(cc, tt))
        fail("base-asleep", seed);
      g_checks += 4;
      // refresh : the unrecoverable keeps itself ; else the errored latch
      // when the provider went backward , the fresh otherwise
      const uint64_t fc = g_div.mod(rng(), 5, seed);
      const uint64_t ft = g_div.mod(rng(), 5, seed);
      const bstate_t fresh{dst_e(uint8_t(fc)), dst_e(uint8_t(ft))};
      bstate_t want = me;
      bool want_r = false;
      if (!unr_m(cc, tt)) {
        want = (fc < cc)
                   ? bstate_t{dst_e::max_invalid_v, dst_e(uint8_t(cap - 1))}
                   : fresh;
        want_r = !unr_m(uint64_t(want.current), uint64_t(want.trigger));
      }
      bstate_t got = me;
      const bool got_r = got.refresh(fresh);
      if (got_r != want_r)
        fail("base-refresh-ret", seed);
      if (uint64_t(got.current) != uint64_t(want.current) ||
          uint64_t(got.trigger) != uint64_t(want.trigger))
        fail("base-refresh-state", seed);
      g_checks += 2;
      // error : the latch -- current to the cap , trigger to the cap - 1
      bstate_t er = me;
      if (er.error(" the s113 seat drives the error latch "))
        fail("base-error-ret", seed);
      if (uint64_t(er.current) != cap || uint64_t(er.trigger) != cap - 1)
        fail("base-error-state", seed);
      g_checks += 2;
    }
  }

  // ( s113c ) the directed node : the tags , the decs , the formats + the
  // make_resolution_query_impl_ micro
  {
    dstate_t d{};
    d.current = dst_e::s0;
    d.trigger = dst_e::s1;
    // asleep-incomplete over an empty row : can trigger
    if (!d.can_trigger())
      fail("dir-can-fresh", seed);
    g_checks++;
    // the single dec overshoots the empty row ( the arrival count never
    // matches the zero row )
    if (d.dec_zero_in_degree())
      fail("dir-dec-empty", seed);
    if (d.active_connections != 1 || d.can_trigger())
      fail("dir-dec-count", seed);
    g_checks += 2;
    // the two-slot row : the second arrival unlocks
    dstate_t d2{};
    d2.current = dst_e::s0;
    d2.trigger = dst_e::s1;
    d2.m_connections_length = intlen_t(2);
    if (d2.can_trigger())
      fail("dir-can-waiting", seed);
    if (d2.dec_zero_in_degree())
      fail("dir-dec-first", seed);
    if (!d2.dec_zero_in_degree())
      fail("dir-dec-second", seed);
    if (d2.active_connections != 2)
      fail("dir-dec-count2", seed);
    g_checks += 4;
    // the tags : active , then passive , the optional
    d2.actively_trigger();
    if (!d2.is_actively_triggered())
      fail("dir-active-tag", seed);
    if (d2.is_passively_triggered())
      fail("dir-active-not-passive", seed);
    if (d2.get_passive_trigger().has_value())
      fail("dir-active-no-opt", seed);
    if (uint64_t(d2.trigger) != 0)
      fail("dir-active-trigger-current", seed);
    g_checks += 4;
    if (!d2.passively_trigger())
      fail("dir-passive-flip", seed);
    if (!d2.is_passively_triggered() || d2.is_actively_triggered())
      fail("dir-passive-tag", seed);
    {
      auto opt = d2.get_passive_trigger();
      if (!opt.has_value() || uint64_t(*opt) != 0)
        fail("dir-passive-opt", seed);
    }
    g_checks += 2;
    // the triggered node refuses the dec ( the latch )
    if (d2.dec_zero_in_degree())
      fail("dir-dec-veto", seed);
    if (d2.active_connections != uintlen_t(-2))
      fail("dir-dec-veto-state", seed);
    g_checks += 2;
    // the untagged node : the tag faces answer false ( the short-circuit
    // owns the asserts )
    if (d.is_actively_triggered() || d.is_passively_triggered())
      fail("dir-untagged", seed);
    g_checks++;
    // the make_resolution_query_impl_ micro : the plain mark + the
    // can-veto ( the write-back refused , the node unchanged )
    {
      graph_t h{};
      dstate_t dep{}, opp{};
      dep.current = dst_e::s0;
      dep.trigger = dst_e::s1;
      opp.current = dst_e::s0;
      opp.trigger = dst_e::s1;
      bool can = true;
      if (!h.make_resolution_query_impl_(can, dep, opp) || !can)
        fail("mrq-plain", seed);
      if (dep.active_connections != uintlen_t(-1) || uint64_t(dep.trigger) != 0)
        fail("mrq-marked", seed);
      g_checks += 2;
      dstate_t dep2{};
      dep2.current = dst_e::s0;
      dep2.trigger = dst_e::s1;
      bool can2 = false;
      if (h.make_resolution_query_impl_(can2, dep2, opp))
        fail("mrq-veto-ret", seed);
      if (dep2.active_connections != 0 || uint64_t(dep2.trigger) != 1)
        fail("mrq-veto-unchanged", seed);
      g_checks += 2;
    }
#if MJZ_FUZZ_UBSAN_
    std::printf("    ( skipped under ubsan : the lib 's constexpr format\n"
                "      machinery does not compile under gcc 's ubsan )\n");
#else
    // the format bodies : the prefix needle + the exact dot label + the pv
    // hook equality
    {
      dstate_t d3{};
      d3.current = dst_e::s1;
      d3.trigger = dst_e::s2;
      d3.active_connections = 1;
      d3.m_connections_length = intlen_t(2);
      const std::string txt =
          to_txt(d3.format_node_state_direct(std::span<const uintlen_t>{}));
      char needle[96];
      std::snprintf(needle, sizeof needle,
                    "current(%u),trigger(%u),active(%lld),needed(%llu),"
                    "connections(",
                    unsigned(1), unsigned(2), (long long)1,
                    (unsigned long long)2);
      if (txt.find(needle) != 0)
        fail("dir-fmt-direct-prefix", seed);
      g_checks++;
      const std::string txtd = to_txt(d3.format_node_state_direct_dot());
      if (txtd != "current:1\ntrigger:2\nactive:1\nneeded:2")
        fail("dir-fmt-dot-exact", seed);
      g_checks++;
      const std::string txtp =
          to_txt(d3.basic_format_specs_formatted_pv_fn_(0));
      if (txtp != txt)
        fail("dir-pv-fn", seed);
      g_checks++;
    }
#endif
  }

  // the board of the main graph ( shared by s113d + s113e )
  const uintlen_t nd = uintlen_t(2 + g_div.mod(rng(), 9, seed));
  const auto succs = make_acyclic_graph(rng, seed, nd, 3, 8);
  std::vector<uintlen_t> trig(nd), indeg(nd, 0), outdeg(nd, 0);
  uintlen_t total_edges = 0;
  for (uintlen_t u = 0; u < nd; ++u)
    for (uintlen_t v : succs[u]) {
      indeg[v]++;
      outdeg[u]++;
      total_edges++;
    }
  for (uintlen_t v = 0; v < nd; ++v)
    trig[v] = uintlen_t(1 + g_div.mod(rng(), 2, seed));
  graph_t gr{};
  std::vector<id_t> ids(nd);

  // ( s113d ) the build : nodes , edges , accessors , views , formats
  {
    for (uintlen_t v = 0; v < nd; ++v) {
      const bstate_t sp{dst_e::s0, dst_e(uint8_t(trig[v]))};
      ids[v] = gr.make_nodes_get_first(1, sp, sp);
      if (ids[v].index() != v)
        fail("build-first-id", seed);
      g_checks++;
    }
    // reserve_impl + edge_reserve_impl : the capacity contracts
    gr.reserve_impl(nd, nd * 2);
    if (gr.m.m_nodes.capacity() < 1 + nd ||
        gr.m.m_applied_list.capacity() < 1 + nd ||
        gr.m.m_connections_list.connections_list.capacity() <
            32 + 2 * (nd + 2 * nd))
      fail("build-reserve-impl", seed);
    g_checks++;
    gr.edge_reserve_impl(4);
    if (gr.m.m_connections_list.connections_list.capacity() <
        gr.m.m_connections_list.connections_list.size() + 2 * 4 + 2)
      fail("build-edge-reserve-impl", seed);
    g_checks++;
    // the edges : the impl face ( self edges refused by the caller board ,
    // the generator only draws u < v )
    for (uintlen_t u = 0; u < nd; ++u)
      for (uintlen_t v : succs[u]) {
        if (!gr.make_edge_impl(true, ids[u], ids[v], 0, 0))
          fail("build-edge-impl", seed);
        g_checks++;
      }
    // the accessors : the direction addresses , the states , the rows
    const graph_t &cgr = gr;
    for (uintlen_t v = 0; v < nd; ++v) {
      if (&gr.dependency(ids[v], true) != &gr.dependency_node(ids[v])[0] ||
          &gr.dependency(ids[v], false) != &gr.dependency_node(ids[v])[1])
        fail("build-dependency-address", seed);
      if (&cgr.dependency(ids[v], true) != &gr.dependency(ids[v], true) ||
          &cgr.dependency_node(ids[v])[1] != &gr.dependency(ids[v], false))
        fail("build-dependency-const", seed);
      g_checks++;
      if (gr.dependency(ids[v], true).current != dst_e::s0 ||
          uint64_t(gr.dependency(ids[v], true).trigger) != trig[v] ||
          gr.dependency(ids[v], true).active_connections != 0)
        fail("build-node-state", seed);
      g_checks++;
      if (gr.dependency(ids[v], true).connection_count() != indeg[v] ||
          gr.dependency(ids[v], false).connection_count() != outdeg[v])
        fail("build-row-counts", seed);
      g_checks++;
      auto gn = gr.get_node(ids[v]);
      auto cr = gr.get_node_cref(ids[v]);
      if (!gn.has_value() || !cr.has_value() ||
          (*gn).directions[0].current != dst_e::s0 ||
          uint64_t((*cr).directions[1].trigger) != trig[v])
        fail("build-get-node", seed);
      g_checks++;
      if (!gr.is_inbounds(ids[v]))
        fail("build-inbounds", seed);
      g_checks++;
    }
    // the junk ids : n .. n+4 + the sentinel
    for (uintlen_t j = 0; j < 5; ++j) {
      const id_t junk(nd + j);
      if (gr.is_inbounds(junk) || gr.get_node(junk).has_value() ||
          gr.get_node_cref(junk).has_value())
        fail("build-junk", seed);
      g_checks += 3;
    }
    {
      const id_t nonc(uint64_t(-1));
      if (gr.is_inbounds(nonc) || gr.get_node(nonc).has_value() ||
          gr.get_node_cref(nonc).has_value())
        fail("build-junk-sentinel", seed);
      g_checks++;
    }
    // make_nodes_impl + make_node_temp_impl : the triggered fresh errors
    // the temp , the waiting one lands as-is
    {
      graph_t hx{};
      const id_t k = hx.make_nodes_impl(2, bstate_t{dst_e::s2, dst_e::s1},
                                        bstate_t{dst_e::s0, dst_e::s1});
      if (k.index() != 0 || hx.node_count() != 2)
        fail("build-make-nodes-impl", seed);
      g_checks++;
      auto node = hx.get_node(k);
      if (!node.has_value() ||
          node->directions[0].current != dst_e::max_invalid_v ||
          uint64_t(node->directions[0].trigger) != cap - 1 ||
          node->directions[1].current != dst_e::s0 ||
          uint64_t(node->directions[1].trigger) != 1)
        fail("build-make-nodes-impl-fields", seed);
      g_checks++;
      const auto temp = hx.make_node_temp_impl(bstate_t{dst_e::s1, dst_e::s0},
                                               bstate_t{dst_e::s0, dst_e::s1});
      if (temp.directions[0].current != dst_e::max_invalid_v ||
          uint64_t(temp.directions[0].trigger) != cap - 1 ||
          temp.directions[1].current != dst_e::s0 ||
          uint64_t(temp.directions[1].trigger) != 1 ||
          temp.directions[0].active_connections != 0)
        fail("build-node-temp", seed);
      g_checks++;
    }
    // the range views vs my own dependent adjacency
    {
      std::vector<std::vector<uintlen_t>> mdep(nd);
      for (uintlen_t u = 0; u < nd; ++u)
        for (uintlen_t v : succs[u])
          mdep[u].push_back(v);
      uintlen_t ri = 0;
      for (const auto &row : gr.get_range_index_view()) {
        std::vector<uintlen_t> got(row.begin(), row.end());
        std::vector<uintlen_t> want(mdep[ri]);
        std::sort(got.begin(), got.end());
        std::sort(want.begin(), want.end());
        if (got != want)
          fail("build-range-index-view", seed);
        g_checks++;
        ri++;
      }
      if (ri != nd)
        fail("build-range-index-rows", seed);
      g_checks++;
      ri = 0;
      for (const auto &row : gr.get_range_id_view()) {
        std::vector<uintlen_t> got{};
        for (auto idc : row)
          got.push_back(idc.index());
        std::vector<uintlen_t> want(mdep[ri]);
        std::sort(got.begin(), got.end());
        std::sort(want.begin(), want.end());
        if (got != want)
          fail("build-range-id-view", seed);
        g_checks++;
        ri++;
      }
      // get_connections_view : the identity with the arena list
      auto cv = gr.get_connections_view();
      if (cv.data() != gr.m.m_connections_list.connections_list.data() ||
          cv.size() != gr.m.m_connections_list.connections_list.size())
        fail("build-connections-view", seed);
      g_checks++;
    }
#if !MJZ_FUZZ_UBSAN_
    // the graph format faces : the per-node needles , the state join , the
    // dot heads + the edge declarations , the pv hook equality
    for (uintlen_t v = 0; v < nd; ++v) {
      const std::string txt = to_txt(gr.format_node_state(ids[v]));
      char pre[32];
      std::snprintf(pre, sizeof pre, "[id(%llu),", (unsigned long long)v);
      if (txt.find(pre) != 0)
        fail("build-fmt-node-prefix", seed);
      g_checks++;
      char q1[32], q2[32];
      std::snprintf(q1, sizeof q1, "needed(%llu),",
                    (unsigned long long)indeg[v]);
      std::snprintf(q2, sizeof q2, "needed(%llu),",
                    (unsigned long long)outdeg[v]);
      const uintlen_t want_q = uintlen_t(indeg[v] == outdeg[v] ? 2 : 1);
      if (count_sub(txt, q1) != want_q || count_sub(txt, q2) != want_q)
        fail("build-fmt-node-blocks", seed);
      g_checks++;
      const std::string txtd = to_txt(gr.format_node_state_dot(ids[v]));
      char dpre[32];
      std::snprintf(dpre, sizeof dpre, "\"id:%llu\nforward:\n",
                    (unsigned long long)v);
      if (txtd.find(dpre) != 0)
        fail("build-fmt-node-dot-prefix", seed);
      g_checks++;
    }
    {
      const std::string txt = to_txt(gr.format_graph_state());
      if (count_sub(txt, "[id(") != nd ||
          count_sub(txt, "current(0),trigger(") != 2 * nd)
        fail("build-fmt-graph-state", seed);
      g_checks++;
      const std::string txtp =
          to_txt(gr.basic_format_specs_formatted_pv_fn_(0));
      if (txtp != txt)
        fail("build-graph-pv-fn", seed);
      g_checks++;
    }
    {
      const std::string txt = to_txt(gr.format_graph_dot());
      if (txt.find("digraph G {") != 0 || count_sub(txt, " -> ") != total_edges)
        fail("build-fmt-dot", seed);
      g_checks++;
      const std::string txt2 = to_txt(gr.format_graph_dot(
          mjz::bstr_ns::static_string_view_t<pi_version_v>("S113"),
          mjz::bstr_ns::static_string_view_t<pi_version_v>(
              "node [shape=box];")));
      if (txt2.find("digraph S113 {") != 0 ||
          txt2.find("node [shape=box];") == std::string::npos ||
          count_sub(txt2, " -> ") != total_edges)
        fail("build-fmt-dot-styled", seed);
      g_checks++;
    }
#endif
  }

  // ( s113e ) the wave drive : the query seeds , the wave faces , the
  // defuse faces + the impl bodies riding the callback
  {
    // the seeds : every node queried ( the isolated ones must answer )
    for (uintlen_t v = 0; v < nd; ++v) {
      const bool got = gr.query_bidirectional(ids[v]);
      if (!got && indeg[v] == 0 && outdeg[v] == 0)
        fail("drive-query-isolated", seed);
      g_checks++;
    }
    std::vector<uintlen_t> wave1{};
    uintlen_t ev_saw = 0, cb_calls = 0, processed = 0;
    auto drive_cb = [&](auto &&idr) noexcept {
      cb_calls++;
      ev_saw += uintlen_t(gr.events_running());
      for (auto idc : idr) {
        if (processed == 0) {
          // the defuse_bimpl pair ( the fwd + the bwd )
          (void)gr.defuse_bimpl(idc, gr.resolved_state_v, true, true, true);
          (void)gr.defuse_bimpl(idc, gr.resolved_state_v, false, true, true);
        } else if (processed == 1) {
          // the resolution impl body ( the tuple face )
          (void)gr.defuse_resolution_impl1(idc, tuple_t{true, true, true},
                                           gr.resolved_state_v);
          (void)gr.defuse_resolution_impl1(idc, tuple_t{false, true, true},
                                           gr.resolved_state_v);
        } else {
          (void)gr.defuse_bidirectional(idc, gr.resolved_state_v,
                                        gr.resolved_state_v);
        }
        processed++;
        if (cb_calls == 1)
          wave1.push_back(idc.index());
      }
    };
    // the first wave : the raw run face
    if (!gr.run_resolution_queries(drive_cb))
      fail("drive-first-wave-empty", seed);
    g_checks++;
    // the seed wave : the no-parent-or-no-child mirror
    std::vector<uint8_t> is_seed(nd, 0);
    for (uintlen_t v = 0; v < nd; ++v) {
      bool has_parent = false;
      for (uintlen_t u = 0; u < nd; ++u)
        for (uintlen_t w : succs[u])
          if (w == v)
            has_parent = true;
      is_seed[v] = uint8_t(!has_parent || succs[v].empty());
    }
    std::vector<uintlen_t> want1{};
    for (uintlen_t v = 0; v < nd; ++v)
      if (is_seed[v])
        want1.push_back(v);
    std::sort(wave1.begin(), wave1.end());
    if (wave1 != want1)
      fail("drive-seed-wave", seed);
    g_checks++;
    // the wave count : 1 + the max rank of the two directions ( the
    // longest dependency chain + the longest dependent chain )
    std::vector<uintlen_t> fr(nd, 0), br(nd, 0);
    {
      bool changed = true;
      while (changed) {
        changed = false;
        for (uintlen_t u = 0; u < nd; ++u)
          for (uintlen_t v : succs[u]) {
            if (fr[v] < fr[u] + 1) {
              fr[v] = fr[u] + 1;
              changed = true;
            }
            if (br[u] < br[v] + 1) {
              br[u] = br[v] + 1;
              changed = true;
            }
          }
      }
    }
    uintlen_t maxr = 0;
    for (uintlen_t v = 0; v < nd; ++v)
      maxr = std::max(maxr, std::max(fr[v], br[v]));
    const uintlen_t want_waves = maxr + 1;
    const uintlen_t limit = nd + 5;
    const uintlen_t rest = gr.run_all_callback(limit, drive_cb);
    const uintlen_t waves = 1 + (limit - rest);
    if (waves != want_waves)
      fail("drive-wave-count", seed);
    g_checks++;
    if (ev_saw != waves || cb_calls != waves + 1)
      fail("drive-events-running", seed);
    g_checks++;
    // the completion : everything resolved , nothing unrecoverable ,
    // quiescent
    for (uintlen_t v = 0; v < nd; ++v) {
      if (gr.is_unrecoverable_bimpl(ids[v], true, true))
        fail("drive-unrec", seed);
      if (gr.is_unresolved_bimpl(ids[v], true, true))
        fail("drive-unresolved", seed);
      g_checks += 2;
    }
    if (!gr.m.m_apply_list.empty() || !gr.m.m_applied_list.empty() ||
        gr.events_running())
      fail("drive-quiescent", seed);
    g_checks++;
    if (gr.run_all_callback(2, [&](auto &&) noexcept {}) != 2)
      fail("drive-rerun", seed);
    g_checks++;
    // the clean board : the resolved graph has no fail ids at all
    {
      uintlen_t seen = 0;
      for (auto idc : gr.view_all_fail_ids()) {
        (void)idc;
        seen++;
      }
      if (seen)
        fail("drive-fail-view-clean", seed);
      g_checks++;
    }
    // the poison : a fresh asleep dependency onto the resolved node 0 --
    // the premature edge refuses and taints the dependent 's forward
    std::vector<uint8_t> fu(nd, 0), bu(nd, 0), fi(nd, 0), bi(nd, 0);
    const id_t nid = gr.make_nodes_get_first(1, asleep_sp, asleep_sp);
    fu.push_back(0);
    bu.push_back(0);
    fi.push_back(1);
    bi.push_back(1);
    if (gr.make_edge_impl(true, nid, ids[0], 0, 0))
      fail("drive-poison-edge", seed);
    g_checks++;
    fu[0] = 1;
    fi[0] = 1;
    const uintlen_t tot = nd + 1;
    auto fail_m = [&](uintlen_t v, uint64_t fb, uint64_t bb,
                      uint64_t ub) noexcept {
      return bool((bb && bu[v]) || (fb && fu[v]) ||
                  (ub && ((bb && bi[v]) || (fb && fi[v]))));
    };
    for (uintlen_t v = 0; v < tot; ++v) {
      if (gr.is_unrecoverable_bimpl(id_t(v), true, true) !=
          bool(fu[v] || bu[v]))
        fail("drive-unrec-bimpl", seed);
      if (gr.is_unresolved_bimpl(id_t(v), true, true) != bool(fi[v] || bi[v]))
        fail("drive-unres-bimpl", seed);
      if (gr.is_failed_bimpl(id_t(v), true, true, false) !=
          bool(fu[v] || bu[v]))
        fail("drive-failed-bimpl", seed);
      if (gr.is_failed_bimpl(id_t(v), true, true, true) != fail_m(v, 1, 1, 1))
        fail("drive-failed-bimpl-u", seed);
      g_checks += 4;
    }
    auto collect = [&](auto view, std::vector<uintlen_t> &out) noexcept {
      for (auto idc : view)
        out.push_back(idc.index());
      std::sort(out.begin(), out.end());
    };
    {
      std::vector<uintlen_t> got{};
      collect(gr.view_all_fail_ids_bimpl(true, true, false), got);
      std::vector<uintlen_t> want{};
      for (uintlen_t v = 0; v < tot; ++v)
        if (fail_m(v, 1, 1, 0))
          want.push_back(v);
      if (got != want)
        fail("drive-fail-view-bimpl", seed);
      g_checks++;
    }
    {
      std::vector<uintlen_t> got{};
      collect(gr.view_all_fail_ids_bimpl(true, false, true), got);
      std::vector<uintlen_t> want{};
      for (uintlen_t v = 0; v < tot; ++v)
        if (fail_m(v, 1, 0, 1))
          want.push_back(v);
      if (got != want)
        fail("drive-fail-view-bimpl-fwd", seed);
      g_checks++;
    }
    {
      // the raw flag bits ( no unresolved_fail ) : the pure unrecoverable
      // view
      const flags_e pure = flags_e::forward_bit | flags_e::backward_bit;
      std::vector<uintlen_t> got{};
      collect(gr.view_all_fail_ids(pure), got);
      std::vector<uintlen_t> want{};
      for (uintlen_t v = 0; v < tot; ++v)
        if (fail_m(v, 1, 1, 0))
          want.push_back(v);
      if (got != want)
        fail("drive-fail-view-pure", seed);
      g_checks++;
    }
    {
      // the default bidirectional flags : the unresolved rides along
      std::vector<uintlen_t> got{};
      collect(gr.view_all_fail_ids(), got);
      std::vector<uintlen_t> want{};
      for (uintlen_t v = 0; v < tot; ++v)
        if (fail_m(v, 1, 1, 1))
          want.push_back(v);
      if (got != want)
        fail("drive-fail-view-default", seed);
      g_checks++;
    }
  }

  // ( s113f ) the two-node chain : the directional query faces ,
  // run_one_callback , the directional defuse faces + the previous states
  {
    graph_t gx{};
    std::vector<id_t> xids(2);
    xids[0] = gx.make_nodes_get_first(1, asleep_sp, asleep_sp);
    xids[1] = gx.make_nodes_get_first(1, asleep_sp, asleep_sp);
    // the make_edge_impl2 pair : the two half edges of one edge
    if (!gx.make_edge_impl2(true, xids[0], xids[1], 0) ||
        !gx.make_edge_impl2(false, xids[1], xids[0], 0))
      fail("chain-impl2-pair", seed);
    g_checks++;
    // the rows : b 's dependency row = [a] , a 's dependent row = [b]
    if (gx.dependency(xids[1], true).connection_count() != 1 ||
        gx.dependency(xids[0], false).connection_count() != 1 ||
        gx.dependency(xids[0], true).connection_count() != 0 ||
        gx.dependency(xids[1], false).connection_count() != 0)
      fail("chain-rows", seed);
    g_checks++;
    // the self edge : the impl refuses ( the dependent is the dependency )
    if (gx.make_edge_impl(true, xids[0], xids[0], 0, 0))
      fail("chain-self-edge", seed);
    g_checks++;
    // the seeds : query_forward on a ( no dependencies ) , query_backward
    // on b ( no dependents )
    if (!gx.query_forward(xids[0]))
      fail("chain-query-forward", seed);
    if (!gx.query_backward(xids[1]))
      fail("chain-query-backward", seed);
    g_checks += 2;
    // the query_bimpl micro : the waiting direction answers false and
    // never lands in the apply list
    if (gx.query_bimpl(xids[1], true))
      fail("chain-query-bimpl-waiting", seed);
    if (gx.m.m_apply_list.size() != 2)
      fail("chain-apply-list", seed);
    g_checks += 2;
    // the wave : run_one_callback + the previous states + the two
    // directional defuse faces ( the default resolved fresh )
    std::vector<uintlen_t> wave{};
    uintlen_t ev_saw = 0;
    if (!gx.run_one_callback([&](auto &&idr) noexcept {
          ev_saw += uintlen_t(gx.events_running());
          for (auto idc : idr) {
            wave.push_back(idc.index());
            const auto sig = gx.passive_trigger(idc);
            // the marked direction holds the option ( the trigger
            // collapsed to the current at ignite )
            const bool fwd_m = (idc == xids[0]);
            const bool bwd_m = (idc == xids[1]);
            if (bool(sig.forward.has_value()) != fwd_m ||
                bool(sig.backward.has_value()) != bwd_m)
              fail("chain-passive-trigger", seed);
            if (fwd_m &&
                (!sig.forward.has_value() || uint64_t(*sig.forward) != 0))
              fail("chain-passive-val-f", seed);
            if (bwd_m &&
                (!sig.backward.has_value() || uint64_t(*sig.backward) != 0))
              fail("chain-passive-val-b", seed);
            g_checks += 2;
            (void)gx.defuse_forward(idc);
            (void)gx.defuse_backward(idc);
          }
        }))
      fail("chain-run-one", seed);
    if (ev_saw != 1)
      fail("chain-events", seed);
    if (wave.size() != 2 || wave[0] != 0 || wave[1] != 1)
      fail("chain-wave-set", seed);
    g_checks += 2;
    // the drain : run_all_callback + the bidirectional defuse face --
    // the wave count mirror ( the chain ranks 1 , 0 -- 2 waves total )
    const uintlen_t rest = gx.run_all_callback(9, [&](auto &&idr) noexcept {
      for (auto idc : idr)
        (void)gx.defuse_bidirectional(idc, gx.resolved_state_v,
                                      gx.resolved_state_v);
    });
    if (9 - rest != 1)
      fail("chain-wave-count", seed);
    g_checks++;
    for (uintlen_t v = 0; v < 2; ++v) {
      if (gx.is_unresolved_bimpl(xids[v], true, true) ||
          gx.is_unrecoverable_bimpl(xids[v], true, true))
        fail("chain-complete", seed);
      g_checks++;
    }
    if (gx.run_all_callback(9, [](auto &&) noexcept {}) != 9)
      fail("chain-quiescent", seed);
    g_checks++;
  }

  // ( s113g ) the degenerates : the empty graph , the all-failed board ,
  // the cycle taint set
  {
    // the empty graph : the zero wave , the empty views , the empty
    // formats
    {
      graph_t eg{};
      const id_t z = eg.make_nodes_get_first(0, asleep_sp, asleep_sp);
      if (z.index() != 0 || eg.node_count() != 0)
        fail("empty-first-id", seed);
      g_checks++;
      if (eg.is_inbounds(id_t(0)) || eg.is_inbounds(id_t(1)))
        fail("empty-inbounds", seed);
      g_checks++;
      if (eg.get_node(id_t(0)).has_value() ||
          eg.get_node_cref(id_t(0)).has_value())
        fail("empty-get-node", seed);
      g_checks++;
      if (eg.events_running())
        fail("empty-events", seed);
      g_checks++;
      uintlen_t calls = 0;
      auto ecb = [&](auto &&) noexcept { calls++; };
      if (eg.run_resolution_queries(ecb))
        fail("empty-run-queries", seed);
      if (eg.run_one_callback(ecb))
        fail("empty-run-one", seed);
      if (eg.run_all_callback(3, ecb) != 3)
        fail("empty-run-all", seed);
      if (calls != 3)
        fail("empty-calls", seed);
      g_checks += 4;
      uintlen_t seen = 0;
      for (auto idc : eg.view_all_fail_ids()) {
        (void)idc;
        seen++;
      }
      uintlen_t rows = 0;
      for (const auto &row : eg.get_range_index_view()) {
        (void)row;
        rows++;
      }
      for (const auto &row : eg.get_range_id_view()) {
        (void)row;
        rows++;
      }
      if (seen || rows)
        fail("empty-views", seed);
      g_checks++;
#if !MJZ_FUZZ_UBSAN_
      const std::string txt = to_txt(eg.format_graph_state());
      if (txt.find("[id(") != std::string::npos)
        fail("empty-fmt-state", seed);
      const std::string txtd = to_txt(eg.format_graph_dot());
      if (txtd.find("digraph G {") != 0)
        fail("empty-fmt-dot", seed);
      const std::string txtp =
          to_txt(eg.basic_format_specs_formatted_pv_fn_(0));
      if (txtp != txt)
        fail("empty-graph-pv", seed);
      g_checks += 3;
#endif
    }
    // the all-failed board : the triggered fresh errors every node at
    // birth -- nothing ever fires
    {
      graph_t gaf{};
      const uintlen_t m = 4;
      const id_t f0 = gaf.make_nodes_get_first(
          m, bstate_t{dst_e::s1, dst_e::s0}, bstate_t{dst_e::s1, dst_e::s0});
      if (f0.index() != 0 || gaf.node_count() != m)
        fail("allfail-nodes", seed);
      g_checks++;
      for (uintlen_t v = 0; v < m; ++v) {
        if (!gaf.is_unrecoverable_bimpl(id_t(v), true, true) ||
            !gaf.is_failed_bimpl(id_t(v), true, true, false))
          fail("allfail-board", seed);
        g_checks++;
      }
      uintlen_t seen = 0;
      for (auto idc : gaf.view_all_fail_ids()) {
        (void)idc;
        seen++;
      }
      if (seen != m)
        fail("allfail-view", seed);
      g_checks++;
      for (uintlen_t v = 0; v < m; ++v)
        if (gaf.query_bidirectional(id_t(v)))
          fail("allfail-query", seed);
      if (!gaf.m.m_apply_list.empty())
        fail("allfail-apply-list", seed);
      g_checks++;
      if (gaf.run_all_callback(m + 5, [&](auto &&) noexcept {}) != m + 5)
        fail("allfail-run-all", seed);
      g_checks++;
      if (gaf.events_running())
        fail("allfail-events", seed);
      g_checks++;
    }
    // the cycle : the members + the downstream stay incomplete ( never
    // unrecoverable ) -- the dfs taint mirror
    {
      const uintlen_t nc = 7;
      std::vector<std::vector<uintlen_t>> csucc(nc);
      const uintlen_t clen = uintlen_t(2 + g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k + 1 < clen; ++k)
        csucc[k] = {k + 1};
      csucc[clen - 1] = {0};
      csucc[1].push_back(3);
      csucc[nc - 2] = {nc - 1};
      graph_t gc{};
      std::vector<id_t> cids(nc);
      for (uintlen_t v = 0; v < nc; ++v)
        cids[v] = gc.make_nodes_get_first(1, asleep_sp, asleep_sp);
      for (uintlen_t u = 0; u < nc; ++u)
        for (uintlen_t v : csucc[u])
          if (!gc.make_edge_impl(true, cids[u], cids[v], 0, 0))
            fail("cycle-edge", seed);
      g_checks++;
      for (uintlen_t v = 0; v < nc; ++v)
        (void)gc.query_bidirectional(cids[v]);
      (void)gc.run_all_callback(nc + 5, [&](auto &&idr) noexcept {
        for (auto idc : idr)
          (void)gc.defuse_bidirectional(idc, gc.resolved_state_v,
                                        gc.resolved_state_v);
      });
      std::vector<uint8_t> tainted(nc, 0);
      std::vector<uintlen_t> stack{};
      for (uintlen_t k = 0; k < clen; ++k)
        stack.push_back(k);
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        if (tainted[u])
          continue;
        tainted[u] = 1;
        for (uintlen_t v : csucc[u])
          stack.push_back(v);
      }
      for (uintlen_t v = 0; v < nc; ++v) {
        if (gc.is_unrecoverable_bimpl(cids[v], true, true))
          fail("cycle-unrec", seed);
        if (gc.is_unresolved_bimpl(cids[v], true, true) != bool(tainted[v]))
          fail("cycle-taint", seed);
        g_checks += 2;
      }
      {
        std::vector<uintlen_t> got{};
        for (auto idc : gc.view_all_fail_ids())
          got.push_back(idc.index());
        std::sort(got.begin(), got.end());
        std::vector<uintlen_t> want{};
        for (uintlen_t v = 0; v < nc; ++v)
          if (tainted[v])
            want.push_back(v);
        if (got != want)
          fail("cycle-fail-view", seed);
        g_checks++;
      }
      if (gc.run_all_callback(2, [&](auto &&) noexcept {}) != 2)
        fail("cycle-quiescent", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_deps_s113_deps_query_state(int argc,
                                                          char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s113_deps_query_state",
      [](fn::fuzz_state_t &st) { fn::s113_deps_query_state(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
