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

// the s37 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s37_completion_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s37_completion_round_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s37_completion_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s37]\n");
  {
    // 37. the deps family completion round : the directed graph 's crafted
    //     state edges ( the premature completion through the graph , the
    //     out - of - bounds faces , the unrecoverable defuse ) , the uni
    //     graph 's unrecoverable defuse + edge guards , and the connection
    //     allocator 's explicit capacity round ( the stored - capacity pop
    //     and the list growth ) .
    {
      using dst_e = fuzz_dst_e;
      using dstate_t =
          directed_state_space_t<pi_version_v, dst_e::max_invalid_v>;
      using bstate_t = dstate_t::base;
      using id_t = base_node_id_t<pi_version_v>;
      // the directed graph : per - node crafted states .
      {
        signal_dependency_graph_t<pi_version_v, dst_e::max_invalid_v> dg{};
        // a ( waiting ) , b ( ahead ) : the premature edge a -> b is
        // refused through the graph face ( the impl2 false propagation ) .
        const id_t a = dg.make_node(bstate_t{dst_e::s0, dst_e::s1},
                                    bstate_t{dst_e::s0, dst_e::s1});
        const id_t b = dg.make_node(bstate_t{dst_e::s2, dst_e::s2},
                                    bstate_t{dst_e::s2, dst_e::s2});
        if (dg.make_edge(a, b))
          fail("deps-graph-premature-edge", seed);
        // the batch with a bad child mid - way is refused whole .
        const id_t kids[2] = {b, id_t(99)};
        if (dg.make_edges(a, std::span<const id_t>(kids, 2)))
          fail("deps-graph-batch-oob", seed);
        // the out - of - bounds faces : query , defuse , is_unrecoverable ,
        // is_failed and the batch parent all answer the contract .
        const id_t bad(99);
        if (dg.query(bad, basic_dependency_graph_flags_e::forward))
          fail("deps-query-oob", seed);
        if (dg.defuse(bad, bstate_t{}, basic_dependency_graph_flags_e::forward))
          fail("deps-defuse-oob", seed);
        if (!dg.is_unrecoverable(bad))
          fail("deps-unrecoverable-oob", seed);
        if (!dg.is_failed(bad))
          fail("deps-failed-oob", seed);
        {
          // the batch with an out - of - bounds PARENT is refused whole .
          const id_t ok[1] = {b};
          if (dg.make_edges(bad, std::span<const id_t>(ok, 1)))
            fail("deps-batch-oob-parent", seed);
        }
        // the failed / unresolved faces on the tainted node : the impl
        // bodies walk both directions of the node state .
        if (!dg.is_failed(b))
          fail("deps-tainted-failed", seed);
        (void)dg.is_unresolved(b);
        // the defuse of the tainted node : the resolution impl sees the
        // unrecoverable node state , the poisoned fresh state , both
        // directions of the face .
        if (dg.defuse(b, bstate_t{dst_e::max_invalid_v, dst_e::s0},
                      basic_dependency_graph_flags_e::forward))
          fail("deps-tainted-defuse", seed);
        (void)dg.defuse(a, bstate_t{dst_e::max_invalid_v, dst_e::s0},
                        basic_dependency_graph_flags_e::forward);
        g_checks++;
      }
      // the uni graph : the unrecoverable defuse + the edge guards .
      {
        signal_uni_dependency_graph_t<pi_version_v> ug{};
        std::vector<id_t> ids(3);
        ug.make_nodes(std::span(ids));
        const id_t bad(99);
        if (ug.make_edge(ids[0], bad) || ug.make_edge(bad, ids[0]))
          fail("uni-edge-oob", seed);
        // the premature completion : the incomplete dep into the completed
        // dependent taints it unrecoverable ( the probe ' s dyn case 3 ) .
        (void)ug.query(ids[0]);
        (void)ug.query(ids[1]);
        ug.run_all(9, [&](auto &&gg, auto id) noexcept {
          (void)gg.defuse(id, true, false, true);
        });
        const id_t fresh = ug.make_node();
        if (ug.make_edge(fresh, ids[0]))
          fail("uni-premature", seed);
        if (!ug.is_unrecoverable(ids[0]))
          fail("uni-premature-taint", seed);
        // the defuse of an unrecoverable node is refused .
        if (ug.defuse(ids[0], true, false, true))
          fail("uni-unrecoverable-defuse", seed);
        g_checks++;
      }
      // the connection allocator ' s explicit capacity round : the white
      // box drive — the explicit - field slots answer negative indices ,
      // the deallocation recycles them ( the stored - capacity pop ) and
      // the list growth fires the reserve path .
      {
        base_edge_connections_list_t<pi_version_v> list{};
        std::vector<intlen_t> slots{};
        std::vector<uintlen_t> caps{};
        // allocate explicit - capacity slots ( the capacity is an in / out
        // argument — the non power of two sizes store their field ) .
        for (uintlen_t round = 0; round < 4; round++) {
          uintlen_t capacity = uintlen_t(3 + round);
          const intlen_t index = list.allocate_connections(capacity, false);
          if (index >= 0)
            fail("bdeps-explicit-cap-negative-index", seed);
          // the field cell sits inside the list ( the explicit capacity
          // query reads it ) .
          if (uintlen_t(~index) >= list.connections_list.size())
            fail("bdeps-explicit-cap-field-inbounds", seed);
          base_edges_ids_t<pi_version_v> ids{};
          ids.m_connections_begin_index = ~index;
          ids.m_connections_length = intlen_t(capacity);
          const uintlen_t got_cap = ids.get_capacity(list.connections_list);
          if (got_cap + 1 < capacity) // the field carries cap or cap - 1
            fail("bdeps-get-capacity-field", seed);
          slots.push_back(index);
          caps.push_back(capacity);
          g_checks++;
        }
        // the deallocation : the slots with their capacities go to the
        // free list ( the push side of the recycle ) .
        for (uintlen_t round = 0; round < 4; round++)
          list.deallocate_connections(slots[round], caps[round] + 1);
        // the growth : the reserve walks the list growth path .
        list.reserve_edge_list(64);
        // the recycle : a non power of two capacity slot is pushed to the
        // LOWER bucket , a smaller allocation pops it back ( the stored
        // capacity pop — the negative index with the capacity field ) .
        {
          uintlen_t big = 5;
          const intlen_t pushed = list.allocate_connections(big, false);
          if (pushed >= 0)
            fail("bdeps-big-alloc-negative", seed);
          list.deallocate_connections(pushed, big);
          uintlen_t small = 2;
          const intlen_t popped = list.allocate_connections(small, false);
          if (popped >= 0)
            fail("bdeps-pop-negative-index", seed);
          list.deallocate_connections(popped, small);
        }
        g_checks++;
      }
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
inline int run_test_graph_fuzz_deps_s37_completion_round(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s37_completion_round",
      [](fn::fuzz_state_t &st) { fn::s37_completion_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
