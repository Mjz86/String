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

// the s09 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s09_dead_code_elimination_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_opt_s09_dead_code_elimination_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s09_dead_code_elimination(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s9]\n");
  {
    // 9. DCE against a reference liveness fixpoint
    {
      std::vector<uint8_t> live_source(size_t(f.source_count + f.phi_count()),
                                       0);
      std::vector<uint8_t> live_event(size_t(f.source_count), 0);
      std::vector<uint8_t> live_phi(size_t(f.phi_count()), 0);
      auto mark = [&](uintlen_t source) noexcept {
        if (source == uintlen_t(-1) || source >= f.source_count + f.phi_count())
          return;
        if (live_source[size_t(source)])
          return;
        live_source[size_t(source)] = 1;
      };
      bool changed = true;
      while (changed) {
        changed = false;
        for (uintlen_t b = 0; b < n; ++b) {
          for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
            const pi_event_t &ev = f.events[b][e];
            if (ev.op != op_print_v && !live_source[size_t(ev.source)])
              continue; // dead event : its reads keep nothing
            const uintlen_t before =
                live_source.size() + 0; // ( size is fixed )
            std::ignore = before;
            // becoming live
            if (!live_event[size_t(ev.source)]) {
              live_event[size_t(ev.source)] = 1;
              changed = true;
            }
            if (ev.reads)
              mark(f.read_reach_of(b, e));
          }
        }
        for (uintlen_t b = 0; b < n; ++b) {
          for (uintlen_t phi : f.phis_f.index_range()[b]) {
            if (!live_source[size_t(f.phi_source(phi))])
              continue;
            if (!live_phi[size_t(phi)]) {
              live_phi[size_t(phi)] = 1;
              changed = true;
            }
            for (uintlen_t pe : f.preds_f.index_range()[b])
              mark(f.phi_operand_of(phi, pe));
          }
        }
        // events become live when their write source is live
        for (uintlen_t s = 0; s < f.source_count; ++s) {
          if (!live_source[size_t(s)] || live_event[size_t(s)])
            continue;
          live_event[size_t(s)] = 1;
          changed = true;
        }
      }
      std::vector<uintlen_t> dead_events{};
      std::vector<uintlen_t> dead_phis{};
      std::vector<pair_t<uintlen_t, uintlen_t>> live_stream{};
      eliminate_dead_code<pi_version_v>(
          f.succs_f, f.preds_f, f.phis_f, f.events, f.source_count,
          [&](uintlen_t b, uintlen_t e) noexcept {
            return f.events[b][e].op == op_print_v;
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            return f.read_reach_of(b, e);
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            return f.events[b][e].writes ? uintlen_t(f.events[b][e].source)
                                         : uintlen_t(-1);
          },
          [&](uintlen_t phi, uintlen_t pe) noexcept {
            return f.phi_operand_of(phi, pe);
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            // compare by SOURCE id ( the interpreter 's value keys ) , not
            // the global event id .
            dead_events.push_back(f.events[b][e].source);
          },
          [&](uintlen_t, uintlen_t phi, uintlen_t) noexcept {
            dead_phis.push_back(phi);
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            live_stream.push_back({b, e});
          });
      for (uintlen_t s = 0; s < f.source_count; ++s) {
        const bool got_dead = std::find(dead_events.begin(), dead_events.end(),
                                        s) != dead_events.end();
        if (got_dead == bool(live_event[size_t(s)])) {
          fail("dce-liveness", seed);
          if (g_dump) {
            // find the event
            for (uintlen_t b = 0; b < n; ++b)
              for (uintlen_t e = 0; e < f.events[b].size(); ++e)
                if (f.events[b][e].source == s)
                  std::printf(
                      "  src %u : B%u e%u op %u var %u reads %d "
                      "reach %d ref-live %d\n",
                      unsigned(s), unsigned(b), unsigned(e),
                      unsigned(f.events[b][e].op), unsigned(f.events[b][e].var),
                      int(f.events[b][e].reads), int(f.read_reach_of(b, e)),
                      int(live_event[size_t(s)]));
          }
        }
        g_checks++;
      }
      for (uintlen_t phi = 0; phi < f.phi_count(); ++phi) {
        const bool got_dead = std::find(dead_phis.begin(), dead_phis.end(),
                                        phi) != dead_phis.end();
        if (got_dead == bool(live_phi[size_t(phi)]))
          fail("dce-phi-liveness", seed);
        g_checks++;
      }
      // the live / dead streams PARTITION the events : every event
      // fires exactly one of the two callbacks ( the total pins it ,
      // the sorted uniqueness pins no double firing )
      uintlen_t total_events = 0;
      for (uintlen_t b = 0; b < n; ++b)
        total_events += uintlen_t(f.events[b].size());
      if (live_stream.size() + dead_events.size() != total_events)
        fail("dce-stream-partition", seed);
      std::ranges::sort(
          live_stream, std::ranges::less{}, [&](auto &&p) noexcept {
            return pair_t<uintlen_t, uintlen_t>{p.first, p.second};
          });
      for (uintlen_t k = 1; k < live_stream.size(); ++k)
        if (live_stream[k - 1].first == live_stream[k].first &&
            live_stream[k - 1].second == live_stream[k].second)
          fail("dce-live-double-fire", seed);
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
inline int run_test_graph_fuzz_ssa_opt_s09_dead_code_elimination(int argc,
                                                                 char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s09_dead_code_elimination",
      [](fn::fuzz_state_t &st) { fn::s09_dead_code_elimination(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
