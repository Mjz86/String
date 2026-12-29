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
// SSA destruction test : edge specific phi copies + critical edge handling +
// parallel copy resolution + phi removal + duplicate edges + exceptional
// edge classes , all verified semantically by running the SSA form and the
// destructed form along the same paths .
//
// the cfg :
//   B0 -----> B1 <------+
//    |        |          | ( loop back edge )
//    v        v          |
//   B2 -----> B3 --------+
//    |        |
//    v        v
//   B4 -----> B5
//   B6 ( unreachable ) -> B0
//
// vars : v0 written B0,B1(,B6) ; v1 written B0,B2 ; v2 written B3 ;
//        v3 written B4 ( so reading v3 via B5's B3-in-edge is uninit on a
//        path ; v3's first read inside B4 itself is also uninit ) .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/ssa_destruct_test.cpp : the program body is verbatim ; only the include
// paths moved and the file 's main ( ) became run_ssa_destruct_test_impl ( )
// inside ssa_destruct_test_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_ssa_destruct_test(
//   )  ( returns 0 on pass ) .
// uses the shared ssa_pipeline.hpp harness from the same directory .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_ssa_destruct_test_FILE_
#define MJZ_SRC_GRAPH_TEST_ssa_destruct_test_FILE_

#include "ssa_pipeline.hpp"

namespace mjz::graph_ns::test_ns {
namespace ssa_destruct_test_detail_ns {

using namespace pi_ns;

static int fails = 0;
#define MJZ_TEST_SSA_DESTRUCT_CHECK(cond)                                      \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL %s : %d\n", #cond, __LINE__);                          \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

static pi_func_t make_func() { return make_default_pi_func(); }

static bool run_destruction_tests() {
  pi_func_t f = make_func();
  // ---- structural : the phi placement ----
  // ( the unreachable B6's frontier B0 gets a spurious-but-harmless v0 phi ;
  //   that is the documented input driven behavior : run
  //   eliminate_unreachable_blocks first if that is not wanted . )
  // B1:{v0,v1,v2} B3:{v0,v1,v2} B5:{v0,v1,v2,v3} B0:{v0} .
  MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_count() == 11);
  {
    std::vector<std::pair<uintlen_t, uintlen_t>> got{};
    for (uintlen_t b = 0; b < f.node_count; ++b)
      for (uintlen_t phi : f.phis_f.index_range()[b])
        got.emplace_back(b, f.phi_var(phi));
    const std::vector<std::pair<uintlen_t, uintlen_t>> want{
        {0, 0}, {1, 0}, {1, 1}, {1, 2}, {3, 0}, {3, 1},
        {3, 2}, {5, 0}, {5, 1}, {5, 2}, {5, 3}};
    MJZ_TEST_SSA_DESTRUCT_CHECK(got == want);
  }
  // ---- structural : exact edge -> phi operand correspondence ----
  // every ( phi , in-edge ) fires exactly once through rename_ssa and has
  // an operand , duplicate edges included ( none in this cfg yet ) .
  for (const auto &[key, count] : f.slot_fire_count)
    MJZ_TEST_SSA_DESTRUCT_CHECK(count == 1);
  for (uintlen_t b = 0; b < f.node_count; ++b) {
    for (uintlen_t phi : f.phis_f.index_range()[b]) {
      for (uintlen_t pe : f.preds_f.index_range()[b]) {
        // unreachable pred blocks never rename : their edges carry no
        // operand ( consistent with the dominator tree walk ) .
        const uintlen_t from = f.preds_f.edges[pe];
        if (f.idoms_[from] == uintlen_t(-1))
          continue;
        MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_operand.count({phi, pe}) == 1);
      }
    }
  }
  // ---- structural : hand checked operands ( global pred edge ids ) ----
  {
    // B1's phi1 ( v0 ) : from B0 = source 0 , from B3 = phi4 ( B3's v0 phi )
    const uintlen_t b1_from_b0 =
        uintlen_t(f.preds_f.basic_index_range()[1].i) + 0;
    const uintlen_t b1_from_b3 =
        uintlen_t(f.preds_f.basic_index_range()[1].i) + 1;
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.preds_f.edges[b1_from_b0] == 0);
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.preds_f.edges[b1_from_b3] == 3);
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_operand_of(1, b1_from_b0) == 0);
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_operand_of(1, b1_from_b3) ==
                                f.phi_source(4));
    // B3's phi4 ( v0 ) : from B1 = source 2 , from B2 = source 0
    const uintlen_t b3_from_b1 =
        uintlen_t(f.preds_f.basic_index_range()[3].i) + 0;
    const uintlen_t b3_from_b2 =
        uintlen_t(f.preds_f.basic_index_range()[3].i) + 1;
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.preds_f.edges[b3_from_b1] == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.preds_f.edges[b3_from_b2] == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_operand_of(4, b3_from_b1) == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_operand_of(4, b3_from_b2) == 0);
    // B5's phi10 ( v3 ) : from B3 = undefined , from B4 = source 7
    const uintlen_t b5_from_b3 =
        uintlen_t(f.preds_f.basic_index_range()[5].i) + 0;
    const uintlen_t b5_from_b4 =
        uintlen_t(f.preds_f.basic_index_range()[5].i) + 1;
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_operand_of(10, b5_from_b3) ==
                                uintlen_t(-1));
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.phi_operand_of(10, b5_from_b4) == 7);
  }
  // ---- uninitialized on some paths ----
  {
    std::vector<std::array<uintlen_t, 4>> reports{};
    std::vector<uintlen_t> scratch{};
    uintlen_t n = for_each_maybe_uninitialized_read<pi_version_v>(
        scratch, f.var_count, f.source_count, f.source_count, f.idoms_,
        f.dom_forest_, f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
        /*on_uninitialized_read (source , event , block , var)*/
        [&](uintlen_t source, uintlen_t event, uintlen_t block,
            uintlen_t) noexcept {
          reports.push_back({0, source, event, block});
        },
        /*on_uninitialized_phi_operand (phi , edge , slot , var) : the
           bi arc 's from / to are the pred block / the phi 's block*/
        [&](uintlen_t, bi_edge_id_t<pi_version_v> edge, uintlen_t,
            uintlen_t var) noexcept {
          reports.push_back({1, edge.from, edge.to, var});
        },
        /*on_uninitialized_phi_entry (phi , block , var)*/
        [&](uintlen_t phi, uintlen_t block, uintlen_t var) noexcept {
          reports.push_back({2, phi, block, var});
        });
    MJZ_TEST_SSA_DESTRUCT_CHECK(n == reports.size());
    auto has = [&](uintlen_t kind, uintlen_t a, uintlen_t b,
                   uintlen_t c) noexcept {
      return std::any_of(
          reports.begin(), reports.end(), [&](const auto &r) noexcept {
            return r[0] == kind && r[1] == a && r[2] == b && r[3] == c;
          });
    };
    // the read inside B4 ( event 7 = source 7 ) reads v3 before any def :
    MJZ_TEST_SSA_DESTRUCT_CHECK(has(0, 7, 0, 4));
    // v3's phi at B5 fed by the B3 in-edge is undefined on that path :
    MJZ_TEST_SSA_DESTRUCT_CHECK(has(1, 3, 5, 3));
    // v2's phi at B5 fed by the B4 in-edge is undefined on that path :
    MJZ_TEST_SSA_DESTRUCT_CHECK(has(1, 4, 5, 2));
    // v2's phi at B1 has no reaching def on its own entry ( var 2 at B1 ) :
    MJZ_TEST_SSA_DESTRUCT_CHECK(has(2, 3, 1, 2));
  }
  // ---- destruction ----
  const auto edge_copies = f.destroy();
  // critical edge : B2 -> B3 ( B2 has 2 succs , B3 has 2 preds ) carries
  // the copies of B3's three phis ( v0 , v1 , v2 ) .
  {
    const uintlen_t b2_b3_edge =
        uintlen_t(f.succs_f.basic_index_range()[2].i) + 0;
    MJZ_TEST_SSA_DESTRUCT_CHECK(f.succs_f.edges[b2_b3_edge] == 3);
    MJZ_TEST_SSA_DESTRUCT_CHECK(edge_copies[b2_b3_edge].size() == 3);
  }
  // ---- semantic : SSA form == destructed form on many paths ----
  std::vector<std::pair<uintlen_t, uint64_t>> ssa_prints, dst_prints;
  std::vector<uint64_t> ssa_values, dst_values;
  uintlen_t paths = 0;
  for (uintlen_t policy = 0; policy < 3; ++policy) {
    for (uintlen_t steps = 2; steps <= 64; steps += 3) {
      const auto path = f.make_path(
          0,
          [&](uintlen_t step, uintlen_t n) noexcept {
            return (policy * 7 + step * 3 + steps) % n;
          },
          steps);
      ssa_prints.clear();
      dst_prints.clear();
      f.eval_ssa(path, ssa_prints, ssa_values);
      f.eval_destructed(path, edge_copies, dst_prints, dst_values);
      MJZ_TEST_SSA_DESTRUCT_CHECK(ssa_prints == dst_prints);
      MJZ_TEST_SSA_DESTRUCT_CHECK(std::equal(
          ssa_values.begin(), ssa_values.begin() + int64_t(f.source_count),
          dst_values.begin()));
      paths++;
    }
  }
  std::printf("  destruction paths checked: %u\n", unsigned(paths));
  // ---- duplicate edges ----
  {
    pi_func_t g = make_func();
    g.succs[0].push_back(1); // a parallel B0 -> B1 edge
    g.build();
    for (const auto &[key, count] : g.slot_fire_count)
      MJZ_TEST_SSA_DESTRUCT_CHECK(count == 1);
    const uintlen_t b1_pred_count =
        uintlen_t(std::ranges::size(g.preds_f.range()[1]));
    MJZ_TEST_SSA_DESTRUCT_CHECK(b1_pred_count == 3); // B0 , B0-dup , B3
    for (uintlen_t phi : g.phis_f.index_range()[1]) {
      uintlen_t operands = 0;
      uintlen_t operand_count = 0;
      for (uintlen_t pe : g.preds_f.index_range()[1])
        operand_count += uintlen_t(g.phi_operand.count({phi, pe}));
      operands = operand_count;
      MJZ_TEST_SSA_DESTRUCT_CHECK(operands ==
                                  3); // one operand per parallel edge
    }
    // both parallel B0->B1 edges carry the phi copies of B1 ( iterate B0's
    // out edges by GLOBAL succ edge id , the row values are targets ) :
    const auto copies = g.destroy();
    uintlen_t edges_with_copies = 0;
    for (uintlen_t se : g.succs_f.index_range()[0])
      if (!copies[se].empty())
        edges_with_copies++;
    MJZ_TEST_SSA_DESTRUCT_CHECK(edges_with_copies == 2);
    // semantic equivalence with the duplicate edge present :
    for (uintlen_t policy = 0; policy < 3; ++policy) {
      const auto path = g.make_path(
          0,
          [&](uintlen_t step, uintlen_t n) noexcept {
            return (policy + step) % n;
          },
          37);
      g.eval_ssa(path, ssa_prints, ssa_values);
      g.eval_destructed(path, copies, dst_prints, dst_values);
      MJZ_TEST_SSA_DESTRUCT_CHECK(ssa_prints == dst_prints);
      MJZ_TEST_SSA_DESTRUCT_CHECK(std::equal(
          ssa_values.begin(), ssa_values.begin() + int64_t(g.source_count),
          dst_values.begin()));
    }
  }
  // ---- exceptional edge classes ----
  {
    pi_func_t g = make_func();
    // class 1 on the B3 -> B1 loop back edge ( an "unwind" path ) .
    g.class_count_v = 2;
    g.edge_class_of = [](uintlen_t from, uintlen_t to) noexcept {
      return (from == 3 && to == 1) ? 1u : 0u;
    };
    g.build();
    MJZ_TEST_SSA_DESTRUCT_CHECK(g.grouped_.has_value());
    // every block's pred row is ordered class 0 then class 1 :
    for (uintlen_t b = 0; b < g.node_count; ++b) {
      uintlen_t prev_class = 0;
      for (uintlen_t pe : g.preds_f.index_range()[b]) {
        const uintlen_t from = g.preds_f.edges[pe];
        const uintlen_t cls = g.edge_class_of(from, b);
        MJZ_TEST_SSA_DESTRUCT_CHECK(cls >= prev_class);
        prev_class = cls;
      }
    }
    // the grouped bijection is a bijection : succ edge -> unique pred edge
    {
      std::vector<uintlen_t> seen(g.preds_f.edge_count(), 0);
      for (uintlen_t se = 0; se < g.succs_f.edge_count(); ++se) {
        const uintlen_t pe = g.succ_to_pred[se];
        MJZ_TEST_SSA_DESTRUCT_CHECK(pe < g.preds_f.edge_count());
        MJZ_TEST_SSA_DESTRUCT_CHECK(seen[pe] == 0);
        seen[pe] = 1;
      }
    }
    // slot correspondence stays exact through the grouped run :
    for (const auto &[key, count] : g.slot_fire_count)
      MJZ_TEST_SSA_DESTRUCT_CHECK(count == 1);
    // class aware pred slots are GLOBAL edge ids : B0's single class 0 pred
    // occupies slot 0 , so B1's class 0 row starts at 1 and its class 1 row
    // at 2 . the lib's edge_class_grouped_t members : class_start is
    // [block * class_count + class] , slot_in_class/class_of_slot take the
    // GLOBAL grouped edge id .
    const uintlen_t c0 = g.grouped_->class_start[1 * 2 + 0];
    const uintlen_t c1 = g.grouped_->class_start[1 * 2 + 1];
    MJZ_TEST_SSA_DESTRUCT_CHECK(c0 == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(c1 == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(g.grouped_->class_of_slot(c0 + 0) == 0);
    MJZ_TEST_SSA_DESTRUCT_CHECK(g.grouped_->class_of_slot(c1 + 0) == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(g.grouped_->slot_in_class(c0 + 0, 0) == 0);
    MJZ_TEST_SSA_DESTRUCT_CHECK(g.grouped_->slot_in_class(c1 + 0, 1) == 0);
    // semantics survive the grouped rename + destruction :
    const auto copies = g.destroy();
    for (uintlen_t policy = 0; policy < 3; ++policy) {
      const auto path = g.make_path(
          0,
          [&](uintlen_t step, uintlen_t n) noexcept {
            return (policy + step) % n;
          },
          37);
      g.eval_ssa(path, ssa_prints, ssa_values);
      g.eval_destructed(path, copies, dst_prints, dst_values);
      MJZ_TEST_SSA_DESTRUCT_CHECK(ssa_prints == dst_prints);
      MJZ_TEST_SSA_DESTRUCT_CHECK(std::equal(
          ssa_values.begin(), ssa_values.begin() + int64_t(g.source_count),
          dst_values.begin()));
    }
  }
  return fails == 0;
}

// ---- the resolver face : resolve_parallel_copies on the deterministic
// shapes ( the SCC walk 's own order : the condensation topological ,
// the pairs sorted by source , one temp per cyclic component ) and the
// split plan face ( calculate_edge_splits ) .
static bool run_resolver_tests() {
  // the chain : the condensation is topological , sources first .
  {
    std::vector<pair_t<uintlen_t, uintlen_t>> moves{};
    const uintlen_t n = resolve_parallel_copies<pi_version_v>(
        3, [](uintlen_t i) noexcept { return i; },
        [](uintlen_t i) noexcept { return i + 1; },
        [](auto &&) noexcept { return uintlen_t(100); },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.push_back(pair_t<uintlen_t, uintlen_t>{arc.to, arc.from});
        },
        [](auto &&) noexcept {});
    MJZ_TEST_SSA_DESTRUCT_CHECK(n == 3);
    MJZ_TEST_SSA_DESTRUCT_CHECK(
        (moves ==
         std::vector<pair_t<uintlen_t, uintlen_t>>{{0, 1}, {1, 2}, {2, 3}}));
  }
  // the swap cycle : the temp save , the unwind , one break .
  {
    std::vector<pair_t<uintlen_t, uintlen_t>> moves{};
    uintlen_t temps = 0;
    resolve_parallel_copies<pi_version_v>(
        2, [](uintlen_t i) noexcept { return 1 - i; },
        [](uintlen_t i) noexcept { return i; },
        [&](auto &&) noexcept { return 100 + temps++; },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.push_back(pair_t<uintlen_t, uintlen_t>{arc.to, arc.from});
        },
        [](auto &&) noexcept {});
    MJZ_TEST_SSA_DESTRUCT_CHECK(temps == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK((
        moves ==
        std::vector<pair_t<uintlen_t, uintlen_t>>{{100, 1}, {1, 0}, {0, 100}}));
  }
  // the swap cycle THROUGH destroy_ssa ( the round-8 save-path fix ,
  // ported to the API break 's own location face ) : two phis of one
  // join swap their slots along every pred edge -- the client 's mint
  // answers one temp per edge , the copy callback 's save row answers
  // the NONE phi and the NONE var ( the old adapter indexed
  // phis[none] , out of bounds -- the save path is unreachable through
  // strict rename programs , live for coalescing clients ) , and the
  // restore reads the temp back into the phi 's own slot .
  {
    // B0 -> B1 , B1 -> B1 ( the self loop ) : both edges enter B1 ,
    // both phis live at B1 , the operands swap their slots .
    const std::vector<std::vector<uintlen_t>> succs{{1}, {1}};
    const auto succs_f = make_basic_forest<pi_version_v>(succs);
    auto [preds_f, bij] = succs_f.make_inv_bij(2, false);
    const std::vector<std::vector<uintlen_t>> phis{{}, {0, 1}};
    const auto phis_f = make_basic_forest<pi_version_v>(phis);
    const uintlen_t source_count = 1;
    const uintlen_t first_temp = source_count * 2 + phis_f.edge_count();
    struct copy_rec_t {
      uintlen_t dst{}, src{}, succ_edge{}, phi{}, var{}, seq{};
    };
    std::vector<copy_rec_t> copies{};
    std::vector<uintlen_t> temps{};
    std::vector<pair_t<uintlen_t, uintlen_t>> removed{};
    const auto [copy_count, temps_end] = destroy_ssa<pi_version_v>(
        succs_f, preds_f, bij, phis_f,
        /*phi_operand_source_of*/
        [&](uintlen_t phi, bi_edge_id_t<pi_version_v>) noexcept {
          return source_count + (phi == 0 ? 1 : 0);
        },
        /*phi_source_of*/
        [&](uintlen_t phi) noexcept { return source_count + phi; },
        /*critical_edge_callback*/
        [](bi_edge_id_t<pi_version_v>) noexcept {},
        /*copy_callback*/
        [&](uintlen_t dst, uintlen_t src, bi_edge_id_t<pi_version_v> edge,
            uintlen_t phi, uintlen_t var, uintlen_t seq) noexcept {
          copies.push_back(
              copy_rec_t{dst, src, edge.succ_index, phi, var, seq});
        },
        /*temp_callback*/
        [&](bi_edge_id_t<pi_version_v>, auto &&,
            uintlen_t) noexcept -> uintlen_t {
          // the client 's mint : the old kernel id space , sequential
          // from the first free slot .
          temps.push_back(first_temp + uintlen_t(temps.size()));
          return temps.back();
        },
        /*remove_phi_callback*/
        [&](uintlen_t phi, uintlen_t block, uintlen_t var) noexcept {
          removed.push_back(pair_t<uintlen_t, uintlen_t>{phi, block});
          MJZ_TEST_SSA_DESTRUCT_CHECK(var == phis_f.edges[phi]);
        });
    // one temp per entering edge ( two edges ) , three moves each .
    MJZ_TEST_SSA_DESTRUCT_CHECK(temps.size() == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(temps[0] == first_temp &&
                                temps[1] == first_temp + 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(temps_end == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(copies.size() == 6);
    MJZ_TEST_SSA_DESTRUCT_CHECK(copy_count == 6);
    uintlen_t seq = 0, saves = 0, restores = 0, plains = 0;
    for (const auto &r : copies) {
      MJZ_TEST_SSA_DESTRUCT_CHECK(r.seq == seq++);
      MJZ_TEST_SSA_DESTRUCT_CHECK(r.succ_edge < 2);
      if (r.phi == uintlen_t(-1)) {
        // THE SAVE FACE : the none phi , the none var , the temp 's
        // own dst , a real src .
        MJZ_TEST_SSA_DESTRUCT_CHECK(r.var == uintlen_t(-1));
        MJZ_TEST_SSA_DESTRUCT_CHECK(r.dst == first_temp ||
                                    r.dst == first_temp + 1);
        MJZ_TEST_SSA_DESTRUCT_CHECK(r.src != uintlen_t(-1));
        saves++;
        continue;
      }
      MJZ_TEST_SSA_DESTRUCT_CHECK(r.phi < 2);
      MJZ_TEST_SSA_DESTRUCT_CHECK(r.var == phis_f.edges[r.phi]);
      MJZ_TEST_SSA_DESTRUCT_CHECK(r.dst == source_count + r.phi);
      const bool reads_other = r.src == source_count + (1 - r.phi);
      const bool reads_temp = r.src == first_temp || r.src == first_temp + 1;
      MJZ_TEST_SSA_DESTRUCT_CHECK(reads_other != reads_temp);
      reads_temp ? restores++ : plains++;
    }
    MJZ_TEST_SSA_DESTRUCT_CHECK(saves == 2 && restores == 2 && plains == 2);
    // both phis removed , at their block .
    MJZ_TEST_SSA_DESTRUCT_CHECK(removed.size() == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(removed[0].first == 0 &&
                                removed[0].second == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(removed[1].first == 1 &&
                                removed[1].second == 1);
  }
  // the undef face : the none source rides as an ordinary location , the
  // client materializes it ( here : the pair passes through verbatim ) .
  {
    std::vector<pair_t<uintlen_t, uintlen_t>> moves{};
    resolve_parallel_copies<pi_version_v>(
        2,
        [&](uintlen_t i) noexcept {
          return i == 0 ? uintlen_t(3) : uintlen_t(4);
        },
        [&](uintlen_t i) noexcept {
          return i == 0 ? uintlen_t(-1) : uintlen_t(5);
        },
        [](auto &&) noexcept { return uintlen_t(100); },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.push_back(pair_t<uintlen_t, uintlen_t>{arc.to, arc.from});
        },
        [](auto &&) noexcept {});
    MJZ_TEST_SSA_DESTRUCT_CHECK((
        moves ==
        std::vector<pair_t<uintlen_t, uintlen_t>>{{4, 5}, {3, uintlen_t(-1)}}));
  }
  // the self copies drop at the graph face ( src == dest ) .
  {
    std::vector<pair_t<uintlen_t, uintlen_t>> moves{};
    const uintlen_t n = resolve_parallel_copies<pi_version_v>(
        2, [](uintlen_t i) noexcept { return i; },
        [](uintlen_t i) noexcept { return i; },
        [](auto &&) noexcept { return uintlen_t(100); },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.push_back(pair_t<uintlen_t, uintlen_t>{arc.to, arc.from});
        },
        [](auto &&) noexcept {});
    MJZ_TEST_SSA_DESTRUCT_CHECK(n == 0 && moves.empty());
  }
  // THE TEMP-ELISION FACE ( the rework round ) : a cycle member whose
  // value escapes to an OUT-OF-CYCLE destination needs no minted temp
  // -- the escaping pair doubles as the save ( emitted verbatim , the
  // dst-uniqueness keeps it unclobbered ) , the restores read the
  // escapee 's slot . the pinned board : the { 4 , 6 } cycle , 4 's
  // value escapes to 2 -- one elision , zero mints , 5 moves ( the
  // classic would pay 6 : a save into a minted temp ) .
  {
    const std::vector<uintlen_t> dst{6, 2, 4, 3, 7, 1};
    const std::vector<uintlen_t> src{4, 4, 6, 7, 7, 7};
    std::vector<pair_t<uintlen_t, uintlen_t>> moves{};
    uintlen_t mints = 0, elisions = 0;
    const uintlen_t n = resolve_parallel_copies<pi_version_v>(
        uintlen_t(dst.size()),
        [&](uintlen_t i) noexcept { return dst[size_t(i)]; },
        [&](uintlen_t i) noexcept { return src[size_t(i)]; },
        [&](auto &&) noexcept { return 9000 + mints++; },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.push_back(pair_t<uintlen_t, uintlen_t>{arc.to, arc.from});
        },
        [&](auto &&) noexcept { elisions++; });
    MJZ_TEST_SSA_DESTRUCT_CHECK(n == 5 && mints == 0 && elisions == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(
        (moves == std::vector<pair_t<uintlen_t, uintlen_t>>{
                      {2, 4}, {4, 6}, {6, 2}, {1, 7}, {3, 7}}));
  }
  // the elision differential : the random injective-dst boards ( the
  // contract the debug assert states -- each dst written at most once )
  // vs the naive parallel model ( sample every source , then write
  // every dest ) , the move-count law ( moves == the non-self pairs +
  // the minted temps : every elided cycle saves its save-move ) , and
  // the no-way-out twin stays classic ( a swap with no escapee mints ) .
  {
    uint64_t s = 0xC0FFEE12345;
    uintlen_t elided_boards = 0, minted_boards = 0;
    const auto next = [&]() noexcept {
      s ^= s << 13;
      s ^= s >> 7;
      s ^= s << 17;
      return s;
    };
    for (uintlen_t board = 0; board < 2000; ++board) {
      const uintlen_t locs = 2 + uintlen_t(next() % 7);
      const uintlen_t pairs = 1 + uintlen_t(next() % uint64_t(locs));
      std::vector<uintlen_t> perm((size_t(locs)));
      for (uintlen_t i = 0; i < locs; ++i)
        perm[size_t(i)] = i;
      for (uintlen_t i = 0; i + 1 < locs; ++i)
        std::swap(perm[size_t(i)],
                  perm[size_t(i + uintlen_t(next() % uint64_t(locs - i)))]);
      std::vector<uintlen_t> d((size_t(pairs))), c((size_t(pairs)));
      for (uintlen_t i = 0; i < pairs; ++i) {
        d[size_t(i)] = perm[size_t(i)];
        c[size_t(i)] = uintlen_t(next() % uint64_t(locs));
      }
      std::vector<uint64_t> val((size_t(locs + 8)));
      for (uintlen_t i = 0; i < locs; ++i)
        val[size_t(i)] = uint64_t(i) + 1;
      std::vector<uint64_t> want(val.begin(),
                                 val.begin() + std::ptrdiff_t(locs));
      for (uintlen_t i = 0; i < pairs; ++i)
        want[size_t(d[size_t(i)])] = uint64_t(c[size_t(i)]) + 1;
      std::vector<pair_t<uintlen_t, uintlen_t>> moves{};
      uintlen_t mints = 0, elisions = 0, nonself = 0;
      resolve_parallel_copies<pi_version_v>(
          pairs, [&](uintlen_t i) noexcept { return d[size_t(i)]; },
          [&](uintlen_t i) noexcept { return c[size_t(i)]; },
          [&](auto &&) noexcept { return locs + mints++; },
          [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
            moves.push_back(pair_t<uintlen_t, uintlen_t>{arc.to, arc.from});
          },
          [&](auto &&) noexcept { elisions++; });
      for (uintlen_t i = 0; i < pairs; ++i)
        nonself += uintlen_t(d[size_t(i)] != c[size_t(i)]);
      MJZ_TEST_SSA_DESTRUCT_CHECK(uintlen_t(moves.size()) == nonself + mints);
      for (const auto &m : moves)
        val[size_t(m.first)] = val[size_t(m.second)];
      MJZ_TEST_SSA_DESTRUCT_CHECK(
          std::equal(want.begin(), want.end(), val.begin()));
      elided_boards += elisions != 0;
      minted_boards += mints != 0;
    }
    MJZ_TEST_SSA_DESTRUCT_CHECK(elided_boards != 0 && minted_boards != 0);
  }
  // the no-way-out swap stays classic : { a <- b , b <- a } -- both
  // dsts inside the cycle , the mint fires , the temp save + restore .
  {
    std::vector<pair_t<uintlen_t, uintlen_t>> moves{};
    uintlen_t temps = 0;
    resolve_parallel_copies<pi_version_v>(
        2, [](uintlen_t i) noexcept { return 1 - i; },
        [](uintlen_t i) noexcept { return i; },
        [&](auto &&) noexcept { return 100 + temps++; },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          moves.push_back(pair_t<uintlen_t, uintlen_t>{arc.to, arc.from});
        },
        [](auto &&) noexcept {});
    MJZ_TEST_SSA_DESTRUCT_CHECK(temps == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(moves.size() == 3);
  }
  // the split plan : the fan-out + the phi gate ( the callback face --
  // every edge reports once : the split edges through
  // edge_split_node_mapping with their fresh node id , the rest
  // through edge_node_mapping ; the return the next fresh node id ) .
  {
    const auto rows = make_basic_forest<pi_version_v>(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {2}, {}});
    const std::vector<uint8_t> has_phi{0, 0, 1};
    std::vector<pair_t<uintlen_t, uintlen_t>> got{}; // ( edge_i , fresh )
    std::vector<uintlen_t> plain{};                  // the kept edges
    const uintlen_t next = calculate_edge_splits<pi_version_v>(
        rows, has_phi,
        [&](edge_id_t<pi_version_v> edge_id, uintlen_t fresh) noexcept {
          got.push_back(pair_t<uintlen_t, uintlen_t>{edge_id.index, fresh});
          MJZ_TEST_SSA_DESTRUCT_CHECK(edge_id.from == 0 && edge_id.to == 2);
        },
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          plain.push_back(edge_id.index);
          if (edge_id.index == 0)
            MJZ_TEST_SSA_DESTRUCT_CHECK(edge_id.from == 0 && edge_id.to == 1);
          if (edge_id.index == 2)
            MJZ_TEST_SSA_DESTRUCT_CHECK(edge_id.from == 1 && edge_id.to == 2);
        });
    // node 0 fans to two distinct targets ; only the B2 arm carries a
    // phi ( edge 1 : 0 -> 2 ) , the first fresh id is the node count .
    // every other edge reports through the plain face .
    MJZ_TEST_SSA_DESTRUCT_CHECK(next == 4 && got.size() == 1);
    MJZ_TEST_SSA_DESTRUCT_CHECK(got[0].first == 1 && got[0].second == 3);
    MJZ_TEST_SSA_DESTRUCT_CHECK(plain.size() == 2 && plain[0] == 0 &&
                                plain[1] == 2);
    // the all-arms-one-target pred never splits ( one distinct valid
    // index -- has_many_valid_indices says no ) : both edges report
    // through the plain face , no fresh id is minted .
    const auto same = make_basic_forest<pi_version_v>(
        std::vector<std::vector<uintlen_t>>{{1, 1}, {}});
    uintlen_t calls{};
    uintlen_t plain_calls{};
    const uintlen_t next2 = calculate_edge_splits<pi_version_v>(
        same, std::vector<uint8_t>{1, 1},
        [&](edge_id_t<pi_version_v>, uintlen_t) noexcept { ++calls; },
        [&](edge_id_t<pi_version_v>) noexcept { ++plain_calls; });
    MJZ_TEST_SSA_DESTRUCT_CHECK(calls == 0 && next2 == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(plain_calls == 2);
  }
  // the split graph : the plan applied -- the split edge retargeted to
  // its fresh block ( the edge keeps its id ) , the fresh block a
  // single-edge row appended at the end , everything else verbatim .
  {
    const auto rows = make_basic_forest<pi_version_v>(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {2}, {}});
    const std::vector<uint8_t> has_phi{0, 0, 1};
    std::vector<pair_t<uintlen_t, uintlen_t>> got{}; // ( fresh , new_edge )
    uintlen_t plain_calls{};
    const auto split_g = calculate_edge_split_graph<pi_version_v>(
        rows, has_phi,
        [&](edge_id_t<pi_version_v> edge_id, uintlen_t fresh,
            uintlen_t new_edge) noexcept {
          got.push_back(pair_t<uintlen_t, uintlen_t>{fresh, new_edge});
          MJZ_TEST_SSA_DESTRUCT_CHECK(edge_id.from == 0 && edge_id.to == 2);
        },
        [&](edge_id_t<pi_version_v>) noexcept { ++plain_calls; });
    // B0 fans to two distinct targets and B2 holds the phi : edge 1
    // splits , fresh node 3 rides the tail as new edge 3 , edge 1
    // retargets to the fresh node , edges 0 and 2 pass through .
    MJZ_TEST_SSA_DESTRUCT_CHECK(split_g.node_count() == 4);
    MJZ_TEST_SSA_DESTRUCT_CHECK(split_g.edge_count() == 4);
    MJZ_TEST_SSA_DESTRUCT_CHECK(got.size() == 1 && plain_calls == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(got[0].first == 3 && got[0].second == 3);
    // the rows : B0 -> { B1 , fresh } , B1 -> { B2 } , B2 -> { } ,
    // fresh -> { B2 } .
    const auto out_rows = split_g.range();
    std::vector<uintlen_t> r0{}, r1{}, r2{}, r3{};
    for (uintlen_t t : out_rows[0])
      r0.push_back(t);
    for (uintlen_t t : out_rows[1])
      r1.push_back(t);
    for (uintlen_t t : out_rows[2])
      r2.push_back(t);
    for (uintlen_t t : out_rows[3])
      r3.push_back(t);
    MJZ_TEST_SSA_DESTRUCT_CHECK((r0 == std::vector<uintlen_t>{1, 3}));
    MJZ_TEST_SSA_DESTRUCT_CHECK((r1 == std::vector<uintlen_t>{2}));
    MJZ_TEST_SSA_DESTRUCT_CHECK(r2.empty());
    MJZ_TEST_SSA_DESTRUCT_CHECK((r3 == std::vector<uintlen_t>{2}));
    // the no-split graph comes back verbatim .
    const auto same = make_basic_forest<pi_version_v>(
        std::vector<std::vector<uintlen_t>>{{1, 1}, {}});
    const auto same_g = calculate_edge_split_graph<pi_version_v>(
        same, std::vector<uint8_t>{1, 1},
        [](edge_id_t<pi_version_v>, uintlen_t, uintlen_t) noexcept {},
        [](edge_id_t<pi_version_v>) noexcept {});
    MJZ_TEST_SSA_DESTRUCT_CHECK(same_g.node_count() == 2);
    MJZ_TEST_SSA_DESTRUCT_CHECK(same_g.edge_count() == 2);
    const auto same_rows = same_g.range();
    std::vector<uintlen_t> s0{}, s1{};
    for (uintlen_t t : same_rows[0])
      s0.push_back(t);
    for (uintlen_t t : same_rows[1])
      s1.push_back(t);
    MJZ_TEST_SSA_DESTRUCT_CHECK((s0 == std::vector<uintlen_t>{1, 1}));
    MJZ_TEST_SSA_DESTRUCT_CHECK(s1.empty());
  }
  return fails == 0;
}

inline int run_ssa_destruct_test_impl() {
  fails = 0;
  const bool ok = run_destruction_tests() && run_resolver_tests();
  std::printf("ssa destruction test : %s\n", ok ? "PASSED" : "FAILED");
  return ok ? 0 : 1;
}

} // namespace ssa_destruct_test_detail_ns

inline int run_ssa_destruct_test() {
  return ssa_destruct_test_detail_ns::run_ssa_destruct_test_impl();
}

} // namespace mjz::graph_ns::test_ns

#undef MJZ_TEST_SSA_DESTRUCT_CHECK

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_ssa_destruct_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_ssa_destruct_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_ssa_destruct_test_FILE_
