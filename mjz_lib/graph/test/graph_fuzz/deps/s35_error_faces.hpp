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

// the s35 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s35_error_faces_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_deps_s35_error_faces_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s35_error_faces(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s35]\n");
  {
    // 35. the deps family error faces : the directed node states ( the
    //     make_dependency contract paths ) , the directed graph 's self /
    //     out - of - bounds / reserved edges , the uni graph 's complete
    //     nodes and out - of - bounds guards , and the unsafe graph 's
    //     yield defuse .
    {
      using dst_e = fuzz_dst_e;
      using dstate_t =
          directed_state_space_t<pi_version_v, dst_e::max_invalid_v>;
      using bstate_t = dstate_t::base;
      // the make_dependency paths over crafted ( current , trigger ) .
      {
        dstate_t me{};
        bstate_t fresh{dst_e::max_invalid_v, dst_e::s0};
        if (me.make_dependency(fresh))
          fail("deps-fresh-unrecoverable", seed);
        dstate_t me2{};
        bstate_t done{dst_e::max_invalid_v, dst_e::max_invalid_v};
        if (!me2.make_dependency(done))
          fail("deps-fresh-complete", seed);
        dstate_t me3{};
        me3.current = dst_e::s2;
        bstate_t late{dst_e::s1, dst_e::s1};
        if (me3.make_dependency(late))
          fail("deps-premature-current", seed);
        dstate_t me4{};
        bstate_t ahead{dst_e::s1, dst_e::s1};
        if (!me4.make_dependency(ahead))
          fail("deps-fall-through", seed);
        g_checks++;
      }
      // the directed graph : the self edge , the out - of - bounds edges ,
      // the reserved ( extra later ) edge and the plain edge .
      {
        signal_dependency_graph_t<pi_version_v, dst_e::max_invalid_v> dg{};
        std::vector<base_node_id_t<pi_version_v>> ids(4);
        // the waiting state ( current < trigger ) : the node temp defuse
        // refuses a triggered fresh ( the make node contract ) .
        dg.make_nodes(std::span(ids), bstate_t{dst_e::s0, dst_e::s1},
                      bstate_t{dst_e::s0, dst_e::s1});
        if (dg.make_edge(ids[1], ids[1]))
          fail("deps-self-edge", seed);
        if (dg.make_edge(ids[0], base_node_id_t<pi_version_v>(99)))
          fail("deps-oob-child", seed);
        if (dg.make_edge(base_node_id_t<pi_version_v>(99), ids[0]))
          fail("deps-oob-parent", seed);
        if (!dg.make_edges(
                ids[0],
                std::span<const base_node_id_t<pi_version_v>>(&ids[1], 2)))
          fail("deps-reserved-edge", seed);
        if (!dg.make_edge(ids[0], ids[2]))
          fail("deps-plain-edge", seed);
        g_checks++;
      }
      // the uni graph : the complete node ( the sentinel temp ) , the out
      // - of - bounds guards and the incomplete mode defuse .
      {
        signal_uni_dependency_graph_t<pi_version_v> ug{};
        std::vector<base_node_id_t<pi_version_v>> ids(4);
        ug.make_nodes(std::span(ids));
        const auto done = ug.make_node(true);
        if (!ug.is_complete(done))
          fail("uni-complete-node", seed);
        const base_node_id_t<pi_version_v> bad(99);
        if (ug.query(bad))
          fail("uni-oob-query", seed);
        if (ug.defuse(bad))
          fail("uni-oob-defuse", seed);
        if (!ug.is_unrecoverable(bad))
          fail("uni-oob-unrecoverable", seed);
        if (ug.is_complete(bad))
          fail("uni-oob-complete", seed);
        ug.make_edge(ids[0], ids[1]);
        (void)ug.query(ids[0]);
        (void)ug.query(ids[1]);
        (void)ug.query(ids[2]);
        // the incomplete mode defuse fires inside the wave : the machinery
        // makes the node passive before the callback , the as_complete =
        // false defuse rides the early return .
        bool incomplete_defuse_ok = false;
        ug.run_all(1, [&](auto &&gg, auto id) noexcept {
          incomplete_defuse_ok |= bool(gg.defuse(id, false, false, true));
        });
        if (!incomplete_defuse_ok)
          fail("uni-defuse-incomplete-mode", seed);
        g_checks++;
      }
      // the unsafe graph : the yield defuse ( as_complete = false ) rides
      // the reversed base 's early return — the seed makes the nodes
      // passive , the wave callback yields one instead of freeing it ( the
      // contract : only passive nodes defuse ) .
      {
        signal_unsafe_uni_dependency_graph_t<pi_version_v> xg{};
        std::vector<base_node_id_t<pi_version_v>> ids(3);
        xg.make_nodes(std::span(ids));
        xg.make_edge(ids[0], ids[1]);
        xg.seed_all_nodes();
        xg.run_all(1, [&](auto &&gg, auto id) noexcept {
          gg.defuse_and_yield(id); // the ! as_complete branch
        });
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
inline int run_test_graph_fuzz_deps_s35_error_faces(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s35_error_faces",
      [](fn::fuzz_state_t &st) { fn::s35_error_faces(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
