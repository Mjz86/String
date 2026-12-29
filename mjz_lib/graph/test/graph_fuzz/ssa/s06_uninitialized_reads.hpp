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

// the s06 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s06_uninitialized_reads_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s06_uninitialized_reads_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
#include "../ssa/s04_rename.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s06_uninitialized_reads(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s6]\n");
  {
    // 6. uninitialized on some paths : no false positives , no misses
    //    ( the round-8 extension : all three report faces are recorded
    //    in full and checked against the rename capture , both
    //    directions -- the reads , the phi operands and the phi
    //    entries ) .
    {
      struct read_rec_t {
        uintlen_t source{}, event{}, block{}, var{};
      };
      struct operand_rec_t {
        uintlen_t phi{}, slot{}, succ_edge{}, pred_edge{}, from{}, to{}, var{};
      };
      struct entry_rec_t {
        uintlen_t phi{}, block{}, var{};
      };
      std::vector<read_rec_t> reads{};
      std::vector<operand_rec_t> operands{};
      std::vector<entry_rec_t> entries{};
      std::vector<uintlen_t> scratch{};
      const auto cnt = for_each_maybe_uninitialized_read<pi_version_v>(
          scratch, f.var_count, f.source_count, f.source_count, f.idoms_,
          f.dom_forest_, f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f,
          f.events,
          [&](uintlen_t source, uintlen_t event, uintlen_t block,
              uintlen_t var) noexcept {
            reads.push_back(read_rec_t{source, event, block, var});
          },
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge, uintlen_t slot,
              uintlen_t var) noexcept {
            operands.push_back(operand_rec_t{phi, slot, edge.succ_index,
                                             edge.pred_index, edge.from,
                                             edge.to, var});
          },
          [&](uintlen_t phi, uintlen_t block, uintlen_t var) noexcept {
            entries.push_back(entry_rec_t{phi, block, var});
          });
      // the return : the three faces together .
      if (cnt != reads.size() + operands.size() + entries.size())
        fail("uninit-count", seed);
      // THE READS : every report names a real reading event whose
      // rename reach is the none , the tuple faces agree with the
      // event program , and every none-reach read reports exactly
      // once ( the no-miss face ) .
      {
        std::vector<std::pair<uintlen_t, uintlen_t>> seen{};
        for (const auto &r : reads) {
          if (r.block >= f.events.size() || r.event >= f.events[r.block].size())
            fail("uninit-read-tuple", seed);
          const auto &ev = f.events[r.block][r.event];
          if (!ev.reads || ev.source != r.source || ev.var != r.var)
            fail("uninit-read-tuple", seed);
          const auto it = rr.read_reach.find({r.block, r.event});
          if (it != rr.read_reach.end() && it->second != uintlen_t(-1))
            fail("uninit-read-false-positive", seed);
          seen.push_back({r.block, r.event});
        }
        uintlen_t want = 0;
        for (const auto &kv : rr.read_reach)
          if (kv.second == uintlen_t(-1))
            ++want;
        if (seen.size() != want)
          fail("uninit-read-missed", seed);
        for (uintlen_t i = 0; i < seen.size(); ++i)
          for (uintlen_t j = i + 1; j < seen.size(); ++j)
            if (seen[i] == seen[j])
              fail("uninit-read-duplicate", seed);
        g_checks += uintlen_t(seen.size() + want + 3);
      }
      // THE PHI OPERANDS : every report 's edges agree with the
      // forests ( the succ edge 's from / to , the pred bijection ,
      // the phi rides the target 's own row with its var ) , the
      // reported ( phi , pred edge ) pairs are exactly the none-reach
      // operand captures .
      {
        std::vector<std::pair<uintlen_t, uintlen_t>> seen{};
        for (const auto &r : operands) {
          if (f.succ_to_pred[r.succ_edge] != r.pred_edge ||
              f.succs_f.get_edge_from(r.succ_edge) != r.from ||
              f.succs_f.get_edge_to(r.succ_edge) != r.to ||
              f.preds_f.get_edge_from(r.pred_edge) != r.to)
            fail("uninit-operand-edges", seed);
          if (r.var != f.phis_f.edges[r.phi])
            fail("uninit-operand-var", seed);
          bool in_row = false;
          for (uintlen_t row_phi : f.phis_f.index_range()[r.to])
            in_row = in_row || row_phi == r.phi;
          if (!in_row)
            fail("uninit-operand-row", seed);
          const auto it = rr.phi_operand.find({r.phi, r.pred_edge});
          if (it != rr.phi_operand.end() && it->second != uintlen_t(-1))
            fail("uninit-operand-false-positive", seed);
          seen.push_back({r.phi, r.pred_edge});
        }
        uintlen_t want = 0;
        for (const auto &kv : rr.phi_operand)
          if (kv.second == uintlen_t(-1))
            ++want;
        if (seen.size() != want)
          fail("uninit-operand-missed", seed);
        for (uintlen_t i = 0; i < seen.size(); ++i)
          for (uintlen_t j = i + 1; j < seen.size(); ++j)
            if (seen[i] == seen[j])
              fail("uninit-operand-duplicate", seed);
        g_checks += uintlen_t(seen.size() + want + 3);
      }
      // THE PHI ENTRIES : every report names a phi of the block it
      // rides with its var , and the reported phis are exactly the
      // none-reach entry captures .
      {
        std::vector<uintlen_t> seen{};
        for (const auto &r : entries) {
          if (r.var != f.phis_f.edges[r.phi])
            fail("uninit-entry-var", seed);
          bool in_row = false;
          for (uintlen_t row_phi : f.phis_f.index_range()[r.block])
            in_row = in_row || row_phi == r.phi;
          if (!in_row)
            fail("uninit-entry-row", seed);
          auto it = rr.phi_entry.find(r.phi);
          if (it == rr.phi_entry.end() || it->second != uintlen_t(-1))
            fail("uninit-entry-false-positive", seed);
          seen.push_back(r.phi);
        }
        uintlen_t want = 0;
        for (const auto &kv : rr.phi_entry)
          if (kv.second == uintlen_t(-1))
            ++want;
        if (seen.size() != want)
          fail("uninit-entry-missed", seed);
        for (uintlen_t i = 0; i < seen.size(); ++i)
          for (uintlen_t j = i + 1; j < seen.size(); ++j)
            if (seen[i] == seen[j])
              fail("uninit-entry-duplicate", seed);
        g_checks += uintlen_t(seen.size() + want + 3);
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
inline int run_test_graph_fuzz_ssa_s06_uninitialized_reads(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s06_uninitialized_reads", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s04_rename(st);                  // the s4 round 's filler : st.rr
        fn::s06_uninitialized_reads(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
