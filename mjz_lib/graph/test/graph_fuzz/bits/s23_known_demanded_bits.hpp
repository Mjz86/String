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

// the s23 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_bits_s23_known_demanded_bits_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_bits_s23_known_demanded_bits_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

static void s23_known_demanded_bits(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s23]\n");
  {
    // 23. the known / demanded bits engines over the same program : the
    // known bits must be observed on random concrete paths , and masking the
    // non demanded bits of every read must not change any print .
    {
      const uintlen_t total = f.source_count + f.phi_count();
      std::vector<basic_known_bits_t<pi_version_v, 64>> known(
          total, basic_known_bits_t<pi_version_v, 64>{});
      run_known_bits_analysis<pi_version_v>(
          f.preds_f, f.phis_f, f.events, f.source_count,
          [&](uintlen_t b, uintlen_t e) noexcept {
            return f.read_reach_of(b, e);
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            const pi_event_t &ev = f.events[b][e];
            return ev.writes ? uintlen_t(ev.source) : uintlen_t(-1);
          },
          [&](uintlen_t phi, edge_id_t<pi_version_v> pred_arc) noexcept {
            return f.phi_operand_of(phi, pred_arc.index);
          },
          [&](uintlen_t b, uintlen_t e,
              auto kb) noexcept -> basic_known_bits_t<pi_version_v, 64> {
            const pi_event_t &ev = f.events[b][e];
            if (ev.op == op_const_v)
              return {uintN_t<pi_version_v, 64>(~ev.k),
                      uintN_t<pi_version_v, 64>(ev.k)};
            if (ev.op == op_add_v) {
              const uint64_t unknown =
                  ~(kb.zero.nth_word(0) | kb.one.nth_word(0));
              if (!unknown) {
                // fully known : the sum is fully known .
                const uint64_t v = kb.one.nth_word(0) + ev.k;
                return {uintN_t<pi_version_v, 64>(~v),
                        uintN_t<pi_version_v, 64>(v)};
              }
              const uintlen_t lowest_unknown =
                  uintlen_t(std::countr_zero(unknown));
              const uint64_t mask = (uint64_t(1) << lowest_unknown) - 1;
              const uint64_t low =
                  ((kb.one.nth_word(0) & mask) + (ev.k & mask)) & mask;
              return {uintN_t<pi_version_v, 64>(~low & mask),
                      uintN_t<pi_version_v, 64>(low)};
            }
            if (ev.op == op_copy_v)
              return kb;
            return {};
          },
          [&](uintlen_t s, auto kb) noexcept {
            if (s < total)
              known[s] = kb;
          });
      for (uintlen_t s = 0; s < total; ++s)
        if ((known[s].zero.nth_word(0) & known[s].one.nth_word(0)))
          fail("known-bits-conflict", seed);
      // the concrete paths : observed masks must contain the known masks . a
      // source only counts as observed when its defining block ran .
      std::vector<uint64_t> obs_one(total, 0);
      std::vector<uint8_t> seen_src(total, 0);
      std::vector<uint8_t> is_phi_src(total, 0);
      // the source ids are generation ordered ( the entries first ) , not
      // block ordered : the defining block comes from the events themselves .
      std::vector<uintlen_t> def_block_of(total, uintlen_t(-1));
      for (uintlen_t b = 0; b < f.node_count; ++b)
        for (const pi_event_t &ev : f.events[b])
          if (ev.source < total)
            def_block_of[ev.source] = b;
      for (uintlen_t b = 0; b < f.node_count; ++b)
        for (uintlen_t phi : f.phis_f.index_range()[b])
          if (f.source_count + phi < total) {
            def_block_of[f.source_count + phi] = b;
            is_phi_src[f.source_count + phi] = 1;
          }
      for (uintlen_t walk = 0; walk < 16; ++walk) {
        const uintlen_t entry =
            c.entries[g_div.mod(rng(), c.entries.size(), seed)];
        auto path = f.make_branching_path(
            entry,
            [&](uintlen_t, uintlen_t out) noexcept {
              return uintlen_t(g_div.mod(rng(), out, seed));
            },
            48);
        std::vector<std::pair<uintlen_t, uint64_t>> prints{};
        std::vector<uint64_t> values{};
        f.eval_ssa(path, prints, values);
        std::vector<uint8_t> ran(f.node_count, 0), entered(f.node_count, 0);
        for (uintlen_t i = 0; i < path.blocks.size(); ++i)
          if (path.blocks[i] < f.node_count) {
            ran[path.blocks[i]] = 1;
            if (path.in_edges[i] != uintlen_t(-1))
              entered[path.blocks[i]] = 1;
          }
        for (uintlen_t s = 0; s < total && s < values.size(); ++s) {
          const uintlen_t db = def_block_of[s];
          if (db == uintlen_t(-1))
            continue;
          if (is_phi_src[s] ? entered[db] : ran[db]) {
            seen_src[s] = 1;
            obs_one[s] |= values[s];
          }
        }
      }
      for (uintlen_t s = 0; s < total; ++s) {
        if (!seen_src[s])
          continue;
        // a claimed zero bit must never light up , a claimed one bit always .
        if ((known[s].zero.nth_word(0) & obs_one[s]) ||
            (known[s].one.nth_word(0) & ~obs_one[s]))
          fail("known-bits-unsound", seed);
        g_checks++;
      }
      // the demanded bits : masking the non demanded bits of every read must
      // not change any print .
      std::vector<uintN_t<pi_version_v, 64>> demanded(
          total, uintN_t<pi_version_v, 64>{});
      run_demanded_bits_analysis<pi_version_v>(
          f.preds_f, f.phis_f, f.events, f.source_count,
          [&](uintlen_t b, uintlen_t e) noexcept {
            return f.read_reach_of(b, e);
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            const pi_event_t &ev = f.events[b][e];
            return ev.writes ? uintlen_t(ev.source) : uintlen_t(-1);
          },
          [&](uintlen_t phi, edge_id_t<pi_version_v> pred_arc) noexcept {
            return f.phi_operand_of(phi, pred_arc.index);
          },
          [&](uintlen_t b, uintlen_t e, uintN_t<pi_version_v, 64> dr) noexcept
              -> uintN_t<pi_version_v, 64> {
            const pi_event_t &ev = f.events[b][e];
            if (!ev.writes)
              return uintN_t<pi_version_v, 64>(~uint64_t(0));
            if (ev.op == op_copy_v)
              return dr;
            if (ev.op == op_add_v) {
              const uint64_t raw = dr.nth_word(0) | ev.k;
              if (!raw)
                return uintN_t<pi_version_v, 64>{};
              // the carry chain : the result bit at the top demanded bit
              // depends on every read bit below it ( the low mask ) .
              const uint64_t mask = ~uint64_t(0) >> std::countl_zero(raw);
              return uintN_t<pi_version_v, 64>(dr.nth_word(0) | mask);
            }
            return uintN_t<pi_version_v, 64>{};
          },
          [&](uintlen_t s, uintN_t<pi_version_v, 64> dm) noexcept {
            if (s < total)
              demanded[s] = dm;
          });
      for (uintlen_t walk = 0; walk < 8; ++walk) {
        const uintlen_t entry =
            c.entries[g_div.mod(rng(), c.entries.size(), seed)];
        auto chooser = [&](uintlen_t, uintlen_t out) noexcept {
          return uintlen_t(g_div.mod(rng(), out, seed));
        };
        auto path = f.make_branching_path(entry, chooser, 48);
        std::vector<std::pair<uintlen_t, uint64_t>> prints{}, masked_prints{};
        std::vector<uint64_t> values{}, masked_values{};
        f.eval_ssa(path, prints, values);
        // the masked interpreter : reads keep only their demanded bits .
        masked_values.assign(values.size(), 0);
        const uint64_t pattern = rng();
        for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
          const uintlen_t block = path.blocks[i];
          const uintlen_t in_edge = path.in_edges[i];
          if (in_edge != uintlen_t(-1)) {
            const uintlen_t pred_edge = f.succ_to_pred[in_edge];
            for (uintlen_t phi : f.phis_f.index_range()[block]) {
              const uintlen_t reach = f.phi_operand_of(phi, pred_edge);
              uint64_t v = (reach == uintlen_t(-1)) ? 0 : masked_values[reach];
              const uint64_t dm = (reach == uintlen_t(-1) || reach >= total)
                                      ? ~uint64_t(0)
                                      : demanded[reach].nth_word(0);
              v = (v & dm) | (pattern & ~dm);
              masked_values[f.phi_source(phi)] = v;
            }
          }
          for (uintlen_t e = 0; e < f.events[block].size(); ++e) {
            const pi_event_t &ev = f.events[block][e];
            uint64_t read = 0;
            if (ev.reads) {
              const uintlen_t reach = f.read_reach_of(block, e);
              read = (reach == uintlen_t(-1)) ? 0 : masked_values[reach];
              const uint64_t dm = (reach == uintlen_t(-1) || reach >= total)
                                      ? ~uint64_t(0)
                                      : demanded[reach].nth_word(0);
              read = (read & dm) | (pattern & ~dm);
            }
            if (ev.op == op_print_v) {
              masked_prints.emplace_back(f.event_id(block, e), read);
              continue;
            }
            masked_values[ev.source] = pi_eval_event(ev, read);
          }
        }
        if (prints != masked_prints)
          fail("demanded-bits-semantic", seed);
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
inline int run_test_graph_fuzz_bits_s23_known_demanded_bits(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s23_known_demanded_bits",
      [](fn::fuzz_state_t &st) { fn::s23_known_demanded_bits(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
