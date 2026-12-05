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

// the s42 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_use_lists_s42_use_lists_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_use_lists_s42_use_lists_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s42_use_lists(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s42]\n");
  {
    // 42. the use lists round : make_event_use_lists and
    //     make_phi_user_lists against the brute CSR — the event begin
    //     prefix , the block_of_ordinal / block_of_phi maps , the re-run
    //     rows with the -1 / out-of-range guards , and the phi user rows
    //     with the duplicated operands .
    {
      const uintlen_t un = uintlen_t(2 + g_div.mod(rng(), 10, seed));
      const uintlen_t phi_total = uintlen_t(1 + g_div.mod(rng(), un * 2, seed));
      // the phi ids are a dense partition : every id 0..phi_total-1 sits in
      // exactly one block row
      std::vector<uintlen_t> phi_ids(phi_total);
      for (uintlen_t i = 0; i < phi_total; ++i)
        phi_ids[i] = i;
      for (uintlen_t i = 0; i + 1 < phi_total; ++i) {
        const uintlen_t j =
            uintlen_t(i + g_div.mod(rng(), phi_total - i, seed));
        std::swap(phi_ids[i], phi_ids[j]);
      }
      std::vector<std::vector<uintlen_t>> phi_rows(un);
      for (uintlen_t i = 0; i < phi_total; ++i)
        phi_rows[uintlen_t(g_div.mod(rng(), un, seed))].push_back(phi_ids[i]);
      const auto phis_f = make_basic_forest<pi_version_v>(phi_rows);
      std::vector<std::vector<uintlen_t>> events_of_block(un);
      for (uintlen_t b = 0; b < un; ++b)
        events_of_block[b].resize(size_t(g_div.mod(rng(), 5, seed)));
      const uintlen_t src_total = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      // the pseudo random re-run key : -1 , in range and past the end
      auto rerun_of = [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
        const uint64_t h = (uint64_t(b) * 2654435761ull) ^
                           (uint64_t(e) * 40503ull) ^ (seed * 97ull);
        return uintlen_t(h % uint64_t(src_total + 4) - 1ull);
      };
      const auto lists = make_event_use_lists<pi_version_v>(
          phis_f, events_of_block, src_total,
          [&](uintlen_t b, uintlen_t e) noexcept { return rerun_of(b, e); });
      // the brute
      std::vector<uintlen_t> want_begin(un + 1, 0);
      {
        uintlen_t acc{};
        for (uintlen_t b = 0; b < un; ++b) {
          want_begin[b] = acc;
          acc += uintlen_t(events_of_block[b].size());
        }
        want_begin[un] = acc;
      }
      if (lists.event_begin != want_begin)
        fail("use-list-event-begin", seed);
      const uintlen_t total = want_begin[un];
      for (uintlen_t o = 0; o < total; ++o) {
        uintlen_t want_block = 0;
        while (want_block + 1 < un && want_begin[want_block + 1] <= o)
          want_block++;
        if (lists.block_of_ordinal[o] != want_block)
          fail("use-list-ordinal", seed);
      }
      // block_of_phi is keyed by the phi 's CSR edge id ( the row POSITION ,
      // the row content is ignored by the kernel )
      std::vector<uintlen_t> phi_begin(un + 1, 0);
      {
        uintlen_t acc{};
        for (uintlen_t b = 0; b < un; ++b) {
          phi_begin[b] = acc;
          acc += uintlen_t(phi_rows[b].size());
        }
        phi_begin[un] = acc;
      }
      for (uintlen_t k = 0; k < phi_total; ++k) {
        uintlen_t want_block = 0;
        while (want_block + 1 < un && phi_begin[want_block + 1] <= k)
          want_block++;
        if (lists.block_of_phi[k] != want_block)
          fail("use-list-phi-block", seed);
      }
      {
        std::vector<uintlen_t> want_row(src_total + 1, 0);
        for (uintlen_t b = 0; b < un; ++b)
          for (uintlen_t e = 0; e < uintlen_t(events_of_block[b].size()); ++e) {
            const uintlen_t s = rerun_of(b, e);
            if (s != uintlen_t(-1) && s < src_total)
              want_row[s + 1]++;
          }
        for (uintlen_t s = 0; s < src_total; ++s)
          want_row[s + 1] += want_row[s];
        if (lists.re_run_row != want_row)
          fail("use-list-rerun-row", seed);
        std::vector<uintlen_t> want_of(want_row[src_total], 0);
        std::vector<uintlen_t> fill(want_row.begin(), want_row.end() - 1);
        for (uintlen_t o = 0; o < total; ++o) {
          uintlen_t block = 0;
          while (block + 1 < un && want_begin[block + 1] <= o)
            block++;
          const uintlen_t s = rerun_of(block, o - want_begin[block]);
          if (s != uintlen_t(-1) && s < src_total)
            want_of[size_t(fill[s]++)] = o;
        }
        if (lists.re_run_of != want_of)
          fail("use-list-rerun-of", seed);
      }
      g_checks++;
      // the phi user lists
      std::vector<std::vector<uintlen_t>> pred_rows(un);
      for (uintlen_t b = 0; b < un; ++b) {
        const uintlen_t pc = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < pc; ++k)
          pred_rows[b].push_back(uintlen_t(g_div.mod(rng(), un, seed)));
      }
      const auto preds_f = make_basic_forest<pi_version_v>(pred_rows);
      auto operand_of = [&](uintlen_t phi, uintlen_t pe) noexcept -> uintlen_t {
        const uint64_t h = (uint64_t(phi) * 2246822519ull) ^
                           (uint64_t(pe) * 668265263ull) ^ (seed * 131ull);
        return uintlen_t(h % uint64_t(src_total + 4) - 1ull);
      };
      const auto [prow, pusers] = make_phi_user_lists<pi_version_v>(
          preds_f, phis_f, src_total,
          [&](uintlen_t phi, uintlen_t pe) noexcept {
            return operand_of(phi, pe);
          });
      // the callback receives the GLOBAL phi / pred edge ids ( the CSR
      // positions ) , not the row contents
      std::vector<uintlen_t> want_prow(src_total + 1, 0);
      for (uintlen_t b = 0; b < un; ++b)
        for (uintlen_t phi : phis_f.index_range()[b])
          for (uintlen_t pe : preds_f.index_range()[b]) {
            const uintlen_t op = operand_of(phi, pe);
            if (op != uintlen_t(-1) && op < src_total)
              want_prow[op + 1]++;
          }
      for (uintlen_t s = 0; s < src_total; ++s)
        want_prow[s + 1] += want_prow[s];
      if (prow != want_prow)
        fail("phi-users-row", seed);
      std::vector<uintlen_t> want_pusers(want_prow[src_total], 0);
      {
        std::vector<uintlen_t> fill(want_prow.begin(), want_prow.end() - 1);
        for (uintlen_t b = 0; b < un; ++b)
          for (uintlen_t phi : phis_f.index_range()[b])
            for (uintlen_t pe : preds_f.index_range()[b]) {
              const uintlen_t op = operand_of(phi, pe);
              if (op != uintlen_t(-1) && op < src_total)
                want_pusers[size_t(fill[op]++)] = phi;
            }
      }
      if (pusers != want_pusers)
        fail("phi-users-of", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
