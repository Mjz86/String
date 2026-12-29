/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// the s27 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s27_dependency_graph_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s27_dependency_graph_family_FILE_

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

static void s27_dependency_graph_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s27]\n");
  {
    // 27. the dependency graph family ( deps_query.hpp , udeps_query.hpp ,
    //     rdeps_query.hpp , stated_query.hpp , bdeps_query.hpp ) : the uni
    //     graph 's Kahn waves ( the wave count is the DAG height + 1 ,
    //     everything completes ) , the cycle taint set stays incomplete with no
    //     unrecoverables , the three dynamic make_edge cases , the unsafe
    //     variant 's free list recycling rounds , the bidirectional signal
    //     graph 's seed set + convergence , and the event driven graph 's per
    //     wave event accounting ( every passively triggered id makes one event
    //     , every event ignites joins and defuses exactly once ) .
    {
      // (a) the uni graph : a random DAG ( edges only u -> v with u < v ,
      // duplicates allowed ) resolved by the all at once completion driver
      const uintlen_t n_a = uintlen_t(2 + g_div.mod(rng(), 9, seed));
      const auto succs_a = make_acyclic_graph(rng, seed, n_a, 3, 8);
      uintlen_t height_a = 0;
      {
        std::vector<uintlen_t> deg(n_a, 0), level(n_a, 0), stack{};
        for (uintlen_t u = 0; u < n_a; ++u)
          for (uintlen_t v : succs_a[u])
            deg[v]++;
        for (uintlen_t v = 0; v < n_a; ++v)
          if (!deg[v])
            stack.push_back(v);
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          height_a = std::max(height_a, level[u]);
          for (uintlen_t v : succs_a[u]) {
            level[v] = std::max(level[v], level[u] + 1);
            if (!--deg[v])
              stack.push_back(v);
          }
        }
      }
      {
        signal_uni_dependency_graph_t<pi_version_v> gr{};
        std::vector<base_node_id_t<pi_version_v>> ids(n_a);
        gr.make_nodes(std::span(ids));
        for (uintlen_t u = 0; u < n_a; ++u)
          for (uintlen_t v : succs_a[u])
            if (!gr.make_edge(ids[u], ids[v]))
              fail("uni-make-edge", seed);
        gr.seed_all_nodes();
        const uintlen_t limit = n_a + 5;
        const uintlen_t rest =
            gr.run_all(limit, [&gr](auto &&, auto id) noexcept {
              gr.defuse(id, true, false, true);
            });
        if (limit - rest != height_a + 1)
          fail("uni-wave-count", seed);
        g_checks++;
        for (uintlen_t v = 0; v < n_a; ++v) {
          if (!gr.is_complete(ids[v]))
            fail("uni-not-complete", seed);
          g_checks++;
        }
        // a re run has nothing left to do
        if (gr.run_all(limit, [&gr](auto &&, auto id) noexcept {
              gr.defuse(id, true, false, true);
            }) != limit)
          fail("uni-re-run-not-quiescent", seed);
        g_checks++;
      }
      // (b) the uni graph : a cycle taints everything downstream
      {
        const uintlen_t n_b = 7;
        std::vector<std::vector<uintlen_t>> succs_b(n_b);
        const uintlen_t clen = uintlen_t(2 + g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k + 1 < clen; ++k)
          succs_b[k] = {k + 1};       // 0 -> 1 -> ... -> clen-1
        succs_b[clen - 1] = {0};      // ... -> 0 ( the cycle )
        succs_b[1].push_back(3);      // the cycle reaches 3
        succs_b[n_b - 2] = {n_b - 1}; // an independent pair
        signal_uni_dependency_graph_t<pi_version_v> gr{};
        std::vector<base_node_id_t<pi_version_v>> ids(n_b);
        gr.make_nodes(std::span(ids));
        for (uintlen_t u = 0; u < n_b; ++u)
          for (uintlen_t v : succs_b[u])
            (void)gr.make_edge(ids[u], ids[v]);
        gr.seed_all_nodes();
        gr.run_all(n_b + 5, [&gr](auto &&, auto id) noexcept {
          gr.defuse(id, true, false, true);
        });
        std::vector<uint8_t> tainted(n_b, 0);
        std::vector<uintlen_t> stack{0, 1}; // the cycle members 0 and 1
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          if (tainted[u])
            continue;
          tainted[u] = 1;
          for (uintlen_t v : succs_b[u])
            stack.push_back(v);
        }
        for (uintlen_t v = 0; v < n_b; ++v) {
          if (gr.is_complete(ids[v]) == bool(tainted[v]))
            fail("uni-cycle-taint-set", seed);
          if (gr.is_unrecoverable(ids[v]))
            fail("uni-cycle-unrecoverable", seed);
          g_checks++;
        }
      }
      // (c) the uni graph : the three dynamic make_edge cases
      { // a completed dependency takes a fresh dependent with no wait
        {
          signal_uni_dependency_graph_t<pi_version_v> gr{};
          std::vector<base_node_id_t<pi_version_v>> ids(2);
          gr.make_nodes(std::span(ids));
          (void)gr.make_edge(ids[0], ids[1]);
          (void)gr.query(ids[0]);
          (void)gr.query(ids[1]);
          gr.run_all(9, [&gr](auto &&, auto id) noexcept {
            gr.defuse(id, true, false, true);
          });
          if (!gr.is_complete(ids[0]) || !gr.is_complete(ids[1]))
            fail("uni-dyn-pre", seed);
          const auto fresh = gr.make_node();
          if (!gr.make_edge(ids[0], fresh))
            fail("uni-dyn-case1-edge", seed);
          if (!gr.query(fresh))
            fail("uni-dyn-case1-query", seed);
          gr.run_all(9, [&gr](auto &&, auto id) noexcept {
            gr.defuse(id, true, false, true);
          });
          if (!gr.is_complete(fresh) || gr.is_unrecoverable(fresh))
            fail("uni-dyn-case1-complete", seed);
          g_checks++;
        }
        // an incomplete dependency to an incomplete ready dependent grows
        // the wait and still converges ( the dep is created after the first
        // wave so it is incomplete at edge time )
        {
          signal_uni_dependency_graph_t<pi_version_v> gr{};
          std::vector<base_node_id_t<pi_version_v>> ids(3);
          gr.make_nodes(std::span(ids));
          (void)gr.make_edge(ids[0], ids[1]); // a1 -> a2 -> b
          (void)gr.make_edge(ids[1], ids[2]);
          (void)gr.query(ids[0]);
          (void)gr.query(ids[1]);
          (void)gr.query(ids[2]);
          gr.run_all(1, [&gr](auto &&, auto id) noexcept {
            gr.defuse(id, true, false, true);
          }); // wave 1 : a1 completes
          if (!gr.is_complete(ids[0]))
            fail("uni-dyn-case2-wave1", seed);
          if (gr.is_complete(ids[2]))
            fail("uni-dyn-case2-pending", seed);
          const auto d = gr.make_node();
          if (!gr.make_edge(d, ids[2]))
            fail("uni-dyn-case2-edge", seed);
          if (!gr.query(d))
            fail("uni-dyn-case2-query", seed);
          gr.run_all(9, [&gr](auto &&, auto id) noexcept {
            gr.defuse(id, true, false, true);
          });
          if (!gr.is_complete(d) || !gr.is_complete(ids[2]))
            fail("uni-dyn-case2-complete", seed);
          if (gr.is_unrecoverable(ids[2]))
            fail("uni-dyn-case2-clean", seed);
          g_checks++;
        }
        // an incomplete dependency to a completed dependent fails the edge
        // and the dependent goes unrecoverable ; a self edge fails ; a
        // completed dependency to the completed dependent is inert
        {
          signal_uni_dependency_graph_t<pi_version_v> gr{};
          std::vector<base_node_id_t<pi_version_v>> ids(2);
          gr.make_nodes(std::span(ids));
          (void)gr.query(ids[0]);
          (void)gr.query(ids[1]);
          gr.run_all(9, [&gr](auto &&, auto id) noexcept {
            gr.defuse(id, true, false, true);
          });
          if (!gr.is_complete(ids[0]) || !gr.is_complete(ids[1]))
            fail("uni-dyn-pre3", seed);
          const auto fresh_dep = gr.make_node();
          if (gr.make_edge(fresh_dep, ids[0]))
            fail("uni-dyn-case3-edge-fails", seed);
          if (!gr.is_unrecoverable(ids[0]))
            fail("uni-dyn-case3-unrecoverable", seed);
          if (gr.make_edge(ids[1], ids[1]))
            fail("uni-self-edge-fails", seed);
          g_checks++;
        }
      }
      // (d) the unsafe variant : the free list recycling rounds
      {
        const uintlen_t n_d = uintlen_t(3 + g_div.mod(rng(), 8, seed));
        const auto succs_d = make_acyclic_graph(rng, seed, n_d, 3);
        signal_unsafe_uni_dependency_graph_t<pi_version_v> gr{};
        std::vector<base_node_id_t<pi_version_v>> ids(n_d);
        gr.make_nodes(std::span(ids));
        for (uintlen_t u = 0; u < n_d; ++u)
          for (uintlen_t v : succs_d[u])
            gr.make_edge(ids[u], ids[v]);
        gr.seed_all_nodes();
        gr.run_all(n_d + 5, [&gr](auto &&, auto id) noexcept {
          gr.defuse_and_free(id);
        });
        if (gr.node_count() != 0)
          fail("unsafe-round1-not-freed", seed);
        g_checks++;
        // round 2 : a fresh random DAG over the recycled pool
        const auto succs_e = make_acyclic_graph(rng, seed, n_d, 3);
        std::vector<base_node_id_t<pi_version_v>> ids2(n_d);
        gr.make_nodes(std::span(ids2));
        for (uintlen_t u = 0; u < n_d; ++u)
          for (uintlen_t v : succs_e[u])
            gr.make_edge(ids2[u], ids2[v]);
        gr.seed_all_nodes();
        gr.run_all(n_d + 5, [&gr](auto &&, auto id) noexcept {
          gr.defuse_and_free(id);
        });
        if (gr.node_count() != 0)
          fail("unsafe-round2-not-freed", seed);
        g_checks++;
      }
      // (e) the bidirectional signal graph ( scheduler.md 's protocol ) :
      // born asleep nodes , the all at once completion driver . the seed
      // wave is exactly the no parent or no child nodes , the machine
      // converges , nothing goes unrecoverable
      {
        const uintlen_t n_e = uintlen_t(2 + g_div.mod(rng(), 9, seed));
        const auto succs_f = make_acyclic_graph(rng, seed, n_e, 3);
        signal_dependency_graph_t<pi_version_v,
                                  states_ns::states_e::max_invalid_v>
            gr{};
        using bidir_id_t = base_node_id_t<pi_version_v>;
        using bidir_space_t =
            base_state_space_t<pi_version_v,
                               states_ns::states_e::max_invalid_v>;
        std::vector<bidir_id_t> ids(n_e);
        for (uintlen_t v = 0; v < n_e; ++v) {
          const auto trig =
              states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
          ids[v] = gr.make_node(bidir_space_t{states_ns::states_e::none, trig},
                                bidir_space_t{states_ns::states_e::none, trig});
        }
        for (uintlen_t u = 0; u < n_e; ++u)
          for (uintlen_t v : succs_f[u])
            if (!gr.make_edge(ids[u], ids[v]))
              fail("bidir-make-edge", seed);
        for (uintlen_t v = 0; v < n_e; ++v)
          (void)gr.query(ids[v], basic_dependency_graph_flags_e::bidirectional);
        const uintlen_t limit = n_e + 5;
        const uintlen_t rest = gr.run_all(
            limit,
            [&gr](auto &&,
                  const previous_states_t<pi_version_v,
                                          states_ns::states_e::max_invalid_v>
                      &sig) noexcept {
              gr.defuse(sig.id, gr.resolved_state_v,
                        basic_dependency_graph_flags_e::bidirectional);
            });
        if (limit - rest > limit)
          fail("bidir-wave-limit", seed);
        for (uintlen_t v = 0; v < n_e; ++v) {
          if (gr.is_unrecoverable(ids[v]))
            fail("bidir-unrecoverable", seed);
          if (gr.is_unresolved(ids[v],
                               basic_dependency_graph_flags_e::bidirectional))
            fail("bidir-not-complete", seed);
          g_checks++;
        }
        // the seed wave : a fresh graph run one wave at a time , the first
        // wave is exactly the no parent or no child nodes
        {
          signal_dependency_graph_t<pi_version_v,
                                    states_ns::states_e::max_invalid_v>
              gr2{};
          std::vector<bidir_id_t> ids2(n_e);
          for (uintlen_t v = 0; v < n_e; ++v) {
            const auto trig =
                states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
            ids2[v] =
                gr2.make_node(bidir_space_t{states_ns::states_e::none, trig},
                              bidir_space_t{states_ns::states_e::none, trig});
          }
          for (uintlen_t u = 0; u < n_e; ++u)
            for (uintlen_t v : succs_f[u])
              (void)gr2.make_edge(ids2[u], ids2[v]);
          std::vector<uint8_t> is_seed(n_e, 0);
          for (uintlen_t v = 0; v < n_e; ++v) {
            bool has_parent = false, has_child = false;
            for (uintlen_t u = 0; u < n_e; ++u)
              for (uintlen_t succ : succs_f[u])
                if (succ == v)
                  has_parent = true;
            has_child = !succs_f[v].empty();
            is_seed[v] = uint8_t(!has_parent || !has_child);
          }
          for (uintlen_t v = 0; v < n_e; ++v)
            (void)gr2.query(ids2[v],
                            basic_dependency_graph_flags_e::bidirectional);
          std::vector<bidir_id_t> first_wave{};
          (void)gr2.run_one(
              [&](auto &&,
                  const previous_states_t<pi_version_v,
                                          states_ns::states_e::max_invalid_v>
                      &sig) noexcept {
                first_wave.push_back(sig.id);
                gr2.defuse(sig.id, gr2.resolved_state_v,
                           basic_dependency_graph_flags_e::bidirectional);
              });
          std::vector<uint8_t> fired(n_e, 0);
          for (auto id : first_wave)
            fired[id.index()] = 1;
          for (uintlen_t v = 0; v < n_e; ++v)
            if (fired[v] != is_seed[v])
              fail("bidir-seed-set", seed);
          g_checks++;
        }
      }
      // (f) the event driven graph : every passively triggered id makes one
      // event , every event ignites , joins and defuses exactly once , and
      // the completing events converge the graph
      {
        const uintlen_t n_f = uintlen_t(2 + g_div.mod(rng(), 8, seed));
        const auto succs_g = make_acyclic_graph(rng, seed, n_f, 3);
        states_ns::stated_dependency_graph_t<pi_version_v, counted_event_t>
            gr{};
        using bidir_id_t = base_node_id_t<pi_version_v>;
        using bidir_space_t =
            base_state_space_t<pi_version_v,
                               states_ns::states_e::max_invalid_v>;
        std::vector<bidir_id_t> ids(n_f);
        for (uintlen_t v = 0; v < n_f; ++v) {
          const auto trig =
              states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
          ids[v] = gr.make_node(bidir_space_t{states_ns::states_e::none, trig},
                                bidir_space_t{states_ns::states_e::none, trig});
        }
        for (uintlen_t u = 0; u < n_f; ++u)
          for (uintlen_t v : succs_g[u])
            if (!gr.make_edge(ids[u], ids[v]))
              fail("event-make-edge", seed);
        for (uintlen_t v = 0; v < n_f; ++v)
          (void)gr.query(ids[v], basic_dependency_graph_flags_e::bidirectional);
        counted_event_t::created = counted_event_t::ignites =
            counted_event_t::joins = counted_event_t::defuses = 0;
        const uintlen_t limit = n_f + 5;
        const uintlen_t rest = gr.run_all(limit, uintlen_t(7));
        if (counted_event_t::created != counted_event_t::ignites ||
            counted_event_t::created != counted_event_t::joins ||
            counted_event_t::created != counted_event_t::defuses)
          fail("event-counting-mismatch", seed);
        if (counted_event_t::created < n_f)
          fail("event-not-every-node-fired", seed);
        if (limit - rest > limit)
          fail("event-wave-limit", seed);
        for (uintlen_t v = 0; v < n_f; ++v) {
          if (gr.is_unrecoverable(ids[v]))
            fail("event-unrecoverable", seed);
          if (gr.is_unresolved(ids[v],
                               basic_dependency_graph_flags_e::bidirectional))
            fail("event-not-complete", seed);
          g_checks++;
        }
      }
    } // namespace fuzz_ns

  } // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns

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
inline int run_test_graph_fuzz_deps_s27_dependency_graph_family(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s27_dependency_graph_family",
      [](fn::fuzz_state_t &st) { fn::s27_dependency_graph_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
