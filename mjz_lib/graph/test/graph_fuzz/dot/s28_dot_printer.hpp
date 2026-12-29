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

// the s28 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dot_s28_dot_printer_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dot_s28_dot_printer_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s28_dot_printer(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s28]\n");
  {
#if MJZ_FUZZ_UBSAN_
    std::printf("    ( skipped under ubsan : the lib 's constexpr format\n"
                "      machinery does not compile under gcc 's ubsan )\n");
#else
    // 28. the dot printer : the styled and the plain variants print every
    //     node declaration and every edge exactly once , and the printed
    //     edge multiset round trips back to the graph 's edge multiset .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 1, 10, 3);
      const uintlen_t nc = g.n;
      // the styled variant with explicit names
      std::vector<uintlen_t> names(nc);
      for (uintlen_t v = 0; v < nc; ++v)
        names[v] = v;
      auto parse_dot = [&](const auto &str,
                           std::vector<std::pair<uintlen_t, uintlen_t>> &edges,
                           std::vector<uintlen_t> &nodes) noexcept {
        const char *p = str.data();
        const char *const e = p + str.size();
        while (p < e) {
          // a line of the shape  "A -> B;"  or  "A;"
          const char *semi = p;
          while (semi < e && *semi != ';' && *semi != '\n')
            semi++;
          if (semi >= e)
            break;
          const char *arrow = p;
          while (arrow < semi && !(arrow[0] == ' ' && arrow[1] == '-' &&
                                   arrow[2] == '>' && arrow[3] == ' '))
            arrow++;
          auto is_numeric = [](const char *b, const char *be) noexcept {
            bool any = false;
            for (; b < be; ++b) {
              if (*b >= '0' && *b <= '9')
                any = true;
              else if (*b == ' ' || *b == '\t' || *b == '\r')
                continue;
              else
                return false;
            }
            return any;
          };
          auto parse_upto = [](const char *b, const char *be) -> uintlen_t {
            uintlen_t r = 0;
            for (; b < be; ++b)
              if (*b >= '0' && *b <= '9')
                r = r * 10u + uintlen_t(*b - '0');
            return r;
          };
          if (arrow < semi) {
            if (is_numeric(p, arrow) && is_numeric(arrow + 4, semi))
              edges.emplace_back(parse_upto(p, arrow),
                                 parse_upto(arrow + 4, semi));
          } else if (semi > p && is_numeric(p, semi)) {
            const uintlen_t v = parse_upto(p, semi);
            if (v < nc)
              nodes.push_back(v);
          }
          p = semi + 1;
        }
      };
      {
        auto s = directed_graph_to_dot_styled<pi_version_v>(g.succs_f, names);
        std::vector<std::pair<uintlen_t, uintlen_t>> edges{};
        std::vector<uintlen_t> nodes{};
        parse_dot(s, edges, nodes);
        std::vector<std::pair<uintlen_t, uintlen_t>> want{};
        std::vector<uintlen_t> want_nodes(nc);
        for (uintlen_t v = 0; v < nc; ++v) {
          want_nodes[v] = v;
          for (uintlen_t succ : g.succs[v])
            want.emplace_back(v, succ);
        }
        std::ranges::sort(edges);
        std::ranges::sort(want);
        if (edges != want)
          fail("dot-styled-edge-roundtrip", seed);
        std::ranges::sort(nodes);
        if (nodes != want_nodes)
          fail("dot-styled-node-roundtrip", seed);
        g_checks++;
      }
      {
        auto s = directed_graph_to_dot<pi_version_v>(g.succs_f);
        std::vector<std::pair<uintlen_t, uintlen_t>> edges{};
        std::vector<uintlen_t> nodes{};
        parse_dot(s, edges, nodes);
        std::vector<std::pair<uintlen_t, uintlen_t>> want{};
        for (uintlen_t v = 0; v < nc; ++v)
          for (uintlen_t succ : g.succs[v])
            want.emplace_back(v, succ);
        std::ranges::sort(edges);
        std::ranges::sort(want);
        if (edges != want)
          fail("dot-plain-edge-roundtrip", seed);
        g_checks++;
      }
    }
#endif // !MJZ_FUZZ_UBSAN_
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
inline int run_test_graph_fuzz_dot_s28_dot_printer(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s28_dot_printer",
      [](fn::fuzz_state_t &st) { fn::s28_dot_printer(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
