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

// the s08 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s08_constant_propagation_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s08_constant_propagation_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s08_constant_propagation(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s8]\n");
  {
    // 8. constant propagation soundness on branching paths
    {
      std::map<uintlen_t, const_prop_value_t> values{};
      std::map<uintlen_t, bool> block_exec{}, edge_exec_map{};
      run_constant_propagation<pi_version_v>(
          f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
          f.source_count, c.entries,
          [&](uintlen_t b, uintlen_t e) noexcept {
            return f.events[b][e].source;
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            return f.read_reach_of(b, e);
          },
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
            return f.phi_operand_of(phi, edge.pred_index);
          },
          [&](uintlen_t b, uintlen_t e, uintlen_t,
              const_prop_value_t read) noexcept -> const_prop_value_t {
            const pi_event_t &ev = f.events[b][e];
            switch (ev.op) {
            case op_const_v:
              return const_prop_value_t{const_prop_const_v, ev.k};
            case op_add_v:
              if (read.kind == const_prop_const_v)
                return const_prop_value_t{const_prop_const_v,
                                          read.value + ev.k};
              if (read.kind == const_prop_top_v)
                return const_prop_value_t{const_prop_top_v, 0};
              return const_prop_value_t{const_prop_over_v, 0};
            default:
              return read;
            }
          },
          [&](uintlen_t b, auto &&value_of_source) noexcept -> uintlen_t {
            const uintlen_t src = f.branch_source_of_block[b];
            if (src == uintlen_t(-1))
              return ~uintlen_t(0); // no branch : every out edge
            const const_prop_value_t v = value_of_source(src);
            // fold only the 2-way branches ( the interpreter folds those too
            // too ) ; a const condition on a wider branch leaves every out
            // edge executable , a top condition none ( until it settles ) .
            if (v.kind == const_prop_const_v) {
              if (std::ranges::size(f.succs_f.range()[b]) == 2)
                return uintlen_t(1) << (v.value & 1u);
              return ~uintlen_t(0);
            }
            return 0;
          },
          [&](uintlen_t s, const_prop_value_t v) noexcept { values[s] = v; },
          [&](uintlen_t b, bool x) noexcept { block_exec[b] = x; },
          [&](bi_edge_id_t<pi_version_v> edge, bool x) noexcept {
            edge_exec_map[edge.succ_index] = x;
          });
      for (uint32_t policy = 0; policy < 3; ++policy) {
        const auto path = f.make_branching_path(
            first_entry,
            [&](uintlen_t step, uintlen_t k) noexcept {
              return (policy * 5 + step) % k;
            },
            32);
        // only fully prop-executable paths are comparable ( the prop has
        // not resolved a top-valued branch , so its out edges stay dead
        // until the condition settles ) :
        bool fully_executable = true;
        for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
          if (!block_exec.count(path.blocks[i]) || !block_exec[path.blocks[i]])
            fully_executable = false;
          const uintlen_t out_edge = path.out_edges[i];
          if (out_edge != uintlen_t(-1) &&
              (!edge_exec_map.count(out_edge) || !edge_exec_map[out_edge]))
            fully_executable = false;
        }
        if (!fully_executable)
          continue;
        std::vector<std::pair<uintlen_t, uint64_t>> prints{};
        std::vector<uint64_t> vals{};
        f.eval_ssa(path, prints, vals);
        for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
          const uintlen_t block = path.blocks[i];
          for (const pi_event_t &ev : f.events[block]) {
            // print events do not store values in the interpreter ; their
            // read value is checked through the defining event instead .
            if (ev.op == op_print_v)
              continue;
            auto it = values.find(ev.source);
            if (it == values.end() || it->second.kind != const_prop_const_v)
              continue;
            if (vals[ev.source] != it->second.value) {
              fail("const-prop-soundness", seed);
              if (g_dump) {
                const uintlen_t block2 = path.blocks[i];
                std::printf("  source %u ( op %u var %u k %llu ) in B%u : "
                            "predicted %llu actual %llu\n",
                            unsigned(ev.source), unsigned(ev.op),
                            unsigned(ev.var), (unsigned long long)ev.k,
                            unsigned(block2),
                            (unsigned long long)it->second.value,
                            (unsigned long long)vals[ev.source]);
                if (ev.reads) {
                  const uintlen_t reach = f.read_reach_of(block2, 0);
                  std::ignore = reach;
                }
                // dump every event and its predicted/actual value
                std::printf("  all events (b , e , src , op , var , read-reach "
                            ", predicted) :\n");
                for (uintlen_t b = 0; b < n; ++b)
                  for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
                    const pi_event_t &ev2 = f.events[b][e];
                    auto it2 = values.find(ev2.source);
                    std::printf(
                        "   B%u e%u : src %u op %u var %u reads %d reach "
                        "%d pred %s\n",
                        unsigned(b), unsigned(e), unsigned(ev2.source),
                        unsigned(ev2.op), unsigned(ev2.var), int(ev2.reads),
                        int(f.read_reach_of(b, e)),
                        (it2 != values.end() &&
                                 it2->second.kind == const_prop_const_v
                             ? std::to_string(it2->second.value).c_str()
                             : "-"));
                  }
                std::printf("  phis :\n");
                for (uintlen_t b = 0; b < n; ++b) {
                  for (uintlen_t phi : f.phis_f.index_range()[b]) {
                    std::printf("   B%u phi%u var%u :", unsigned(b),
                                unsigned(phi), unsigned(f.phi_var(phi)));
                    for (uintlen_t pe : f.preds_f.index_range()[b])
                      std::printf(" [from B%u]=%d",
                                  unsigned(f.preds_f.edges[pe]),
                                  int(f.phi_operand_of(phi, pe)));
                    std::printf("\n");
                  }
                }
                std::printf("  path :");
                for (uintlen_t b : path.blocks)
                  std::printf(" %u", unsigned(b));
                std::printf("\n  entries :");
                for (uintlen_t e : c.entries)
                  std::printf(" %u", unsigned(e));
                std::printf("\n  succs :");
                for (uintlen_t b = 0; b < n; ++b) {
                  std::printf(" B%u:{", unsigned(b));
                  for (uintlen_t t : c.raw_succs[size_t(b)])
                    std::printf("%u,", unsigned(t));
                  std::printf("}");
                }
                std::printf("\n");
              }
            }
            g_checks++;
          }
        }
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
inline int run_test_graph_fuzz_ssa_opt_s08_constant_propagation(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s08_constant_propagation",
      [](fn::fuzz_state_t &st) { fn::s08_constant_propagation(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
