/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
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
// usage_lowering.hpp -- the out-of-SSA "lowering" pass of a tiny JIT ,
// riding graph/ssa_destruct.hpp : resolve_parallel_copies , destroy_ssa
// , calculate_edge_splits , calculate_edge_split_graph .
// scenario : a 6-block CFG ( diamond + loop back-edge ) whose phis are
// already lowered to per-edge parallel copies . every expected answer
// below was hand-derived on paper BEFORE the code ran :
//   - chain a1<-a0 , a2<-a1 : the engine emits the far end first (
//     a2<-a1 then a1<-a0 ) ; the naive pair order corrupts a2 .
//   - swap a1<-a2 , a2<-a1 : one temp , save / unwind / restore .
//   - 3-rotation : one temp , P+1 moves .
//   - destroy_ssa : exactly ONE critical edge ( the back edge e6 ) ,
//     11 copies , 1 temp ; e5 is the single-pred phi home that stays
//     silent in the critical gate but IS split by the conservative plan .
// oracle : snapshot-parallel simulation vs the engine's sequential
// program , plus my own cycle decomposition ( moves = kept pairs +
// cycles , temps = cycles ) .
#ifndef MJZ_GRAPH_USERS_USAGE_LOWERING_FILE_
#define MJZ_GRAPH_USERS_USAGE_LOWERING_FILE_
#include "../../ssa_destruct.hpp"
namespace lowering_demo {
using namespace mjz;
using namespace mjz::graph_ns;
inline constexpr version_t ver{};

// ---- check machinery ----
struct checker_t {
  uintlen_t total{}, fails{};
  void ok(const char *label, bool cond) noexcept {
    ++total;
    std::printf("[%s] #%-3llu %s\n", cond ? "PASS" : "FAIL",
                (unsigned long long)total, label);
    if (!cond)
      ++fails;
  }
  void eq(const char *label, uint64_t want, uint64_t got) noexcept {
    ++total;
    const bool hit = want == got;
    if (hit)
      std::printf("[PASS] #%-3llu %s = %llu\n", (unsigned long long)total,
                  label, (unsigned long long)got);
    else {
      std::printf("[FAIL] #%-3llu %s : want %llu got %llu\n",
                  (unsigned long long)total, label, (unsigned long long)want,
                  (unsigned long long)got);
      ++fails;
    }
  }
};

// ---- the tiny JIT 's data ----
// slots : 0=a 1=b 2=c ( entry ) , 3=t ( B1 ) , 4=u ( B2 ) , 5=w ( B4 ) ,
// 8=x 9=y 10=z ( loop-head phis at B3 ) , 11=v ( B5 's single-pred
// unpack phi ) . the client mints temps from 12 .
inline constexpr uintlen_t slot_a = 0, slot_b = 1, slot_c = 2;
inline constexpr uintlen_t slot_t = 3, slot_u = 4, slot_w = 5;
inline constexpr uintlen_t slot_x = 8, slot_y = 9, slot_z = 10, slot_v = 11;
inline constexpr uintlen_t first_temp = 12, npos = uintlen_t(-1);
// phis : 0=x(8) 1=y(9) 2=z(10) at B3 ; 3=v(11) at B5 .
// succ edges : e2 = B1->B3 , e3 = B2->B3 , e5 = B4->B5 , e6 = B4->B3 .
inline constexpr uintlen_t operand_table_[4][7] = {
    {npos, npos, slot_t, slot_u, npos, npos, slot_y}, // phi 0 ( x )
    {npos, npos, slot_b, slot_b, npos, npos, slot_x}, // phi 1 ( y )
    {npos, npos, slot_c, slot_c, npos, npos, slot_w}, // phi 2 ( z )
    {npos, npos, npos, npos, npos, slot_w, npos}};    // phi 3 ( v )
inline constexpr uintlen_t operand_of(uintlen_t phi, uintlen_t e) noexcept {
  return operand_table_[phi][e];
}
inline constexpr uintlen_t phi_slot_of(uintlen_t phi) noexcept {
  return slot_x + phi;
}
//   e0:B0->B1  e1:B0->B2  e2:B1->B3  e3:B2->B3  e4:B3->B4
//   e5:B4->B5  e6:B4->B3 ( the loop back edge )
inline const std::vector<std::vector<uintlen_t>> &succ_rows() noexcept {
  static const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3},    {3},
                                                        {4},    {5, 3}, {}};
  return rows;
}

// ---- oracle : parallel-copy semantics ----
using vals_t = std::vector<uint64_t>;
struct move_t {
  uintlen_t dst{}, src{};
};
inline std::vector<move_t> mlist(std::initializer_list<move_t> l) noexcept {
  return std::vector<move_t>(l);
}
inline void apply_snapshot(const std::vector<move_t> &pairs,
                           vals_t &v) noexcept {
  const vals_t snap = v; // ALL sources read from the snapshot
  for (const move_t &m : pairs)
    v[m.dst] = snap[m.src];
}
inline void apply_sequential(const std::vector<move_t> &moves,
                             vals_t &v) noexcept {
  for (const move_t &m : moves)
    v[m.dst] = v[m.src];
}
inline vals_t oracle_of(const std::vector<move_t> &pairs,
                        const vals_t &v) noexcept {
  vals_t o = v;
  apply_snapshot(pairs, o);
  return o;
}
// only the pair dst slots carry the contract ( engine temps are
// scratch , their values may legitimately differ ) .
inline bool same_dst_values(const std::vector<move_t> &pairs, const vals_t &a,
                            const vals_t &b) noexcept {
  for (const move_t &m : pairs)
    if (a[m.dst] != b[m.dst])
      return false;
  return true;
}
// 512 slots covers every var and every minted temp id in this demo .
inline vals_t make_vals(uint64_t seed) noexcept {
  vals_t v(512, 0);
  for (uint64_t i = 0; i < v.size(); ++i)
    v[size_t(i)] = seed + i * 7;
  return v;
}
inline bool same_moves(const std::vector<move_t> &a,
                       const std::vector<move_t> &b) noexcept {
  if (a.size() != b.size())
    return false;
  for (uintlen_t i = 0; i < a.size(); ++i)
    if (a[i].dst != b[i].dst || a[i].src != b[i].src)
      return false;
  return true;
}
// a CSR row is a lazy view : compare it against a plain list .
inline bool row_is(const traversal_result_t<ver> &g, uintlen_t node,
                   std::initializer_list<uintlen_t> want) noexcept {
  auto row = g.get_row_of(node);
  if (uintlen_t(std::ranges::distance(row)) != want.size())
    return false;
  auto it = row.begin();
  for (uintlen_t w : want)
    if (*it++ != w)
      return false;
  return true;
}
// my own cycle decomposition of the copy graph ( dst reads src ) :
// a functional walk with 3 colors .
inline uintlen_t count_copy_cycles(const std::vector<move_t> &pairs) noexcept {
  std::vector<uintlen_t> vars{};
  for (const move_t &m : pairs)
    vars.insert(vars.end(), {m.dst, m.src});
  std::ranges::sort(vars);
  vars.erase(std::unique(vars.begin(), vars.end()), vars.end());
  const uintlen_t n = uintlen_t(vars.size());
  std::vector<intlen_t> succ(n, -1);
  for (const move_t &m : pairs)
    succ[uintlen_t(std::ranges::lower_bound(vars, m.dst) - vars.begin())] =
        intlen_t(std::ranges::lower_bound(vars, m.src) - vars.begin());
  std::vector<uint8_t> color(n, 0);
  uintlen_t cycles = 0;
  for (uintlen_t start = 0; start < n; ++start) {
    if (color[start])
      continue;
    std::vector<uintlen_t> path{};
    uintlen_t u = start;
    for (;;) {
      if (color[u] == 1) { // back onto this walk : a fresh cycle
        ++cycles;
        break;
      }
      if (color[u] == 2 || succ[u] < 0)
        break;
      color[u] = 1, path.push_back(u), u = uintlen_t(succ[u]);
    }
    for (uintlen_t w : path)
      color[w] = 2;
  }
  return cycles;
}

// ---- resolver harness ----
struct resolver_run_t {
  std::vector<move_t> moves{};
  std::vector<std::vector<uintlen_t>> temp_cycles{};
  std::vector<std::vector<uintlen_t>> elided_cycles{};
  uintlen_t ret{};
};
template <class D, class S>
resolver_run_t run_resolver(uintlen_t pair_count, const D &get_dst,
                            const S &get_src, uintlen_t temp_base) noexcept {
  resolver_run_t r{};
  r.ret = resolve_parallel_copies<ver>(
      pair_count, get_dst, get_src,
      [&r, temp_base](auto &&cycle_vars) noexcept {
        r.temp_cycles.emplace_back();
        for (uintlen_t v : cycle_vars)
          r.temp_cycles.back().push_back(v);
        return temp_base + uintlen_t(r.temp_cycles.size() - 1);
      },
      [&r](edge_id_t<ver> arc, uintlen_t) noexcept {
        r.moves.push_back(move_t{arc.to, arc.from}); // ( dst , src )
      },
      [&r](auto &&cycle_vars) noexcept {
        // the -1 tell : the ELIDED cycle -- no temp , the escape pair
        // doubles as the save .
        r.elided_cycles.emplace_back();
        for (uintlen_t v : cycle_vars)
          r.elided_cycles.back().push_back(v);
      });
  return r;
}

// ---- part A : the resolver faces ----
inline void part_a_chains_swaps(checker_t &ck) noexcept {
  { // A1-A5 : the chain a1<-a0 , a2<-a1 ( NO cycle ) .
    const resolver_run_t r = run_resolver(
        2, [](uintlen_t i) noexcept { return i + 1; }, // dst : a1 , a2
        [](uintlen_t i) noexcept { return i; },        // src : a0 , a1
        100);
    ck.eq("A1 chain : emitted move count", 2, r.ret);
    ck.ok("A2 chain : order = far end first ( a2<-a1 then a1<-a0 )",
          same_moves(r.moves, mlist({{2, 1}, {1, 0}})));
    ck.eq("A3 chain : zero temps", 0, uint64_t(r.temp_cycles.size()));
    const std::vector<move_t> pr = mlist({{1, 0}, {2, 1}});
    vals_t engine = make_vals(0);
    engine[0] = 10, engine[1] = 20, engine[2] = 30; // a0 a1 a2
    const vals_t want = oracle_of(pr, engine);
    apply_sequential(r.moves, engine);
    ck.ok("A4 chain : engine program == parallel snapshot oracle",
          same_dst_values(pr, engine, want));
    ck.eq("A4 chain : a1 final", 10, engine[1]);
    ck.eq("A4 chain : a2 final", 20, engine[2]);
    vals_t naive{10, 20, 30};    // the naive pair order corrupts a2 :
    apply_sequential(pr, naive); // a1<-a0 first overwrites a1 with 10
    ck.eq("A5 chain : naive order leaves a2 = 10 ( corrupted )", 10, naive[2]);
    ck.ok("A5 chain : naive != oracle ( the order matters )", naive[2] != 20);
  }
  { // A6-A10 : the swap a1<-a2 , a2<-a1 ( a 2-cycle ) .
    const resolver_run_t r = run_resolver(
        2, [](uintlen_t i) noexcept { return i + 1; }, // dst : a1 , a2
        [](uintlen_t i) noexcept { return 2 - i; },    // src : a2 , a1
        100);
    ck.eq("A6 swap : emitted move count ( P+1 )", 3, r.ret);
    ck.ok("A7 swap : save / unwind / restore = (T<-a2)(a2<-a1)(a1<-T)",
          same_moves(r.moves, mlist({{100, 2}, {2, 1}, {1, 100}})));
    ck.eq("A8 swap : one temp minted", 1, uint64_t(r.temp_cycles.size()));
    ck.ok("A8 swap : the temp spans the cycle vars [ a2 , a1 ]",
          r.temp_cycles.size() == 1 &&
              r.temp_cycles[0] == std::vector<uintlen_t>{2, 1});
    const std::vector<move_t> pr = mlist({{1, 2}, {2, 1}});
    vals_t engine = make_vals(0);
    engine[1] = 111, engine[2] = 222;
    const vals_t want = oracle_of(pr, engine);
    apply_sequential(r.moves, engine);
    ck.ok("A9 swap : engine == snapshot oracle ( on the dst slots )",
          same_dst_values(pr, engine, want));
    ck.eq("A10 swap : a1 final", 222, engine[1]);
    ck.eq("A10 swap : a2 final", 111, engine[2]);
  }
  { // A11-A15 : the 3-way rotation a1<-a2 , a2<-a3 , a3<-a1 .
    static constexpr uintlen_t rot_src[3] = {2, 3, 1};
    const resolver_run_t r = run_resolver(
        3, [](uintlen_t i) noexcept { return i + 1; },
        [](uintlen_t i) noexcept { return rot_src[i]; }, 200);
    ck.eq("A11 rotation : emitted move count ( P+1 )", 4, r.ret);
    ck.ok("A12 rotation : (T<-a2)(a2<-a3)(a3<-a1)(a1<-T)",
          same_moves(r.moves, mlist({{200, 2}, {2, 3}, {3, 1}, {1, 200}})));
    ck.eq("A13 rotation : one temp", 1, uint64_t(r.temp_cycles.size()));
    ck.ok("A13 rotation : temp cycle vars [ a2 , a3 , a1 ]",
          r.temp_cycles.size() == 1 &&
              r.temp_cycles[0] == std::vector<uintlen_t>{2, 3, 1});
    const std::vector<move_t> pr = mlist({{1, 2}, {2, 3}, {3, 1}});
    vals_t engine = make_vals(0);
    engine[1] = 1000, engine[2] = 2000, engine[3] = 3000;
    const vals_t want = oracle_of(pr, engine);
    apply_sequential(r.moves, engine);
    ck.ok("A14 rotation : engine == snapshot oracle ( on the dst slots )",
          same_dst_values(pr, engine, want));
    ck.eq("A15 rotation : a1 final", 2000, engine[1]);
    ck.eq("A15 rotation : a2 final", 3000, engine[2]);
    ck.eq("A15 rotation : a3 final", 1000, engine[3]);
  }
}

// ---- part A2 : the deterministic battery ----
inline void part_a_battery(checker_t &ck) noexcept {
  struct case_t {
    const char *name;
    std::vector<move_t> pairs;
    uintlen_t temp_base;
  };
  const std::vector<case_t> sets{
      {"two chains + a lone copy", {{5, 3}, {6, 5}, {8, 7}, {9, 0}}, 300},
      {"swap + a side copy", {{1, 2}, {2, 1}, {3, 0}}, 301},
      {"cycle var feeds an extra reader", {{1, 2}, {2, 1}, {3, 1}}, 302},
      {"4-cycle", {{1, 2}, {2, 3}, {3, 4}, {4, 1}}, 303},
      {"duplicate sources", {{1, 0}, {2, 0}, {3, 2}}, 304},
      {"self copy dropped + chain", {{4, 4}, {7, 6}, {8, 7}}, 305},
      {"swap nested in a chain", {{1, 2}, {2, 1}, {6, 1}, {7, 6}}, 306}};
  for (const case_t &cs : sets) {
    // the engine drops a<-a outright ( the keep filter ) : the cycle
    // formula rides the KEPT pairs only .
    std::vector<move_t> kept{};
    for (const move_t &m : cs.pairs)
      if (m.dst != m.src)
        kept.push_back(m);
    const resolver_run_t r = run_resolver(
        uintlen_t(cs.pairs.size()),
        [&cs](uintlen_t i) noexcept { return cs.pairs[i].dst; },
        [&cs](uintlen_t i) noexcept { return cs.pairs[i].src; }, cs.temp_base);
    const uintlen_t cycles = count_copy_cycles(kept);
    const std::string b = std::string("B0 battery '") + cs.name + "' : ";
    // the elision-aware law : the way-out-free cycles mint ( a save
    // move each ) , the escape-bearing cycles elide ( no temp , the
    // escape pair doubles as the save ) -- moves == kept + the mints .
    ck.eq((b + "moves == kept pairs + minted temps").c_str(),
          uint64_t(kept.size() + r.temp_cycles.size()),
          uint64_t(r.moves.size()));
    ck.eq((b + "temps + elisions == cycles").c_str(), uint64_t(cycles),
          uint64_t(r.temp_cycles.size() + r.elided_cycles.size()));
    vals_t engine = make_vals(100);
    const vals_t want = oracle_of(cs.pairs, engine);
    apply_sequential(r.moves, engine);
    ck.ok((b + "engine == oracle on the dst slots").c_str(),
          same_dst_values(cs.pairs, engine, want));
    ck.eq((b + "return == moves").c_str(), uint64_t(r.moves.size()),
          uint64_t(r.ret));
    if (b.find("self copy") != std::string::npos) {
      ck.eq("B1 battery : the a<-a self copy is silently dropped", 2,
            uint64_t(r.moves.size()));
      bool touches_self = false;
      for (const move_t &m : r.moves)
        touches_self = touches_self || m.dst == 4 || m.src == 4;
      ck.ok("B1 battery : no emitted move touches the self-copy slot",
            !touches_self);
    }
  }
}

// ---- the destructed-program record ----
struct copy_rec_t {
  uintlen_t dst{}, src{}, succ_edge{}, phi{}, var{}, seq{};
};
struct destruct_run_t {
  std::vector<copy_rec_t> copies{};
  std::vector<bi_edge_id_t<ver>> critical{}, temp_edges{};
  std::vector<uintlen_t> temps{};
  std::vector<std::vector<uintlen_t>> temp_cycles{};
  std::vector<std::array<uintlen_t, 3>> removed{};
  pair_t<uintlen_t, uintlen_t> ret{};
  std::vector<std::vector<move_t>> edge_copies{};
};

// ---- the run ----
inline int run_lowering() noexcept {
  checker_t ck{};
  part_a_chains_swaps(ck);
  part_a_battery(ck);
  // the forests :
  const traversal_result_t<ver> succs_f = make_basic_forest<ver>(succ_rows());
  const auto [preds_f, bij] = succs_f.make_inv_bij(succs_f.node_count(), false);
  const std::vector<std::vector<uintlen_t>> phi_rows{
      {}, {}, {}, {slot_x, slot_y, slot_z}, {}, {slot_v}};
  const traversal_result_t<ver> phis_f = make_basic_forest<ver>(phi_rows);
  // D : has_many_valid_indices , the gates ' own face :
  ck.ok("D1 gate : {5,3} is many-valid ( the fan-out row )",
        has_many_valid_indices<ver>(std::vector<uintlen_t>{5, 3}));
  ck.ok("D2 gate : duplicate targets {3,3} are NOT many-valid",
        !has_many_valid_indices<ver>(std::vector<uintlen_t>{3, 3}));
  ck.ok("D3 gate : a single target is not many-valid",
        !has_many_valid_indices<ver>(std::vector<uintlen_t>{3}));
  ck.ok("D4 gate : junk (-1) entries are skipped",
        !has_many_valid_indices<ver>(std::vector<uintlen_t>{3, npos}));
  ck.ok("D5 gate : {9,3,9} : a duplicate never counts twice",
        has_many_valid_indices<ver>(std::vector<uintlen_t>{9, 3, 9}));
  // B : destroy_ssa over the whole CFG :
  destruct_run_t dr{};
  dr.edge_copies.resize(succs_f.edge_count());
  dr.ret = destroy_ssa<ver>(
      succs_f, preds_f, bij, phis_f,
      /*phi_operand_source_of*/
      [](uintlen_t phi, bi_edge_id_t<ver> e) noexcept {
        return operand_of(phi, e.succ_index);
      },
      /*phi_source_of*/
      [](uintlen_t phi) noexcept { return phi_slot_of(phi); },
      /*critical_edge_callback*/
      [&dr](bi_edge_id_t<ver> e) noexcept { dr.critical.push_back(e); },
      /*copy_callback*/
      [&dr](uintlen_t dst, uintlen_t src, bi_edge_id_t<ver> e, uintlen_t phi,
            uintlen_t var, uintlen_t seq) noexcept {
        dr.copies.push_back(copy_rec_t{dst, src, e.succ_index, phi, var, seq});
        dr.edge_copies[e.succ_index].push_back(move_t{dst, src});
      },
      /*temp_callback*/
      [&dr](bi_edge_id_t<ver> e, auto &&cyc, uintlen_t) noexcept -> uintlen_t {
        dr.temp_edges.push_back(e), dr.temp_cycles.emplace_back();
        for (uintlen_t v : cyc)
          dr.temp_cycles.back().push_back(v);
        dr.temps.push_back(first_temp + uintlen_t(dr.temps.size()));
        return dr.temps.back();
      },
      /*remove_phi_callback*/
      [&dr](uintlen_t phi, uintlen_t block, uintlen_t var) noexcept {
        dr.removed.push_back({phi, block, var});
      });
  ck.eq("B1 destroy_ssa : copy count", 11, uint64_t(dr.ret.first));
  ck.eq("B1 destroy_ssa : temp count", 1, uint64_t(dr.ret.second));
  ck.eq("B2 destroy_ssa : the minted temp id", first_temp,
        uint64_t(dr.temps.size() == 1 ? dr.temps[0] : 0));
  ck.ok("B2 destroy_ssa : the temp spans the swap cycle [ y , x ]",
        dr.temp_cycles.size() == 1 &&
            dr.temp_cycles[0] == std::vector<uintlen_t>{slot_y, slot_x});
  ck.ok("B2 destroy_ssa : the temp was minted on the back edge e6",
        dr.temp_edges.size() == 1 && dr.temp_edges[0].succ_index == 6 &&
            dr.temp_edges[0].pred_index == 4 && dr.temp_edges[0].from == 4 &&
            dr.temp_edges[0].to == 3);
  // the flat copy record , fully pinned ( hand-derived ) :
  const std::vector<copy_rec_t> want_copies{
      {9, 1, 2, 1, 9, 0},   {10, 2, 2, 2, 10, 1}, {8, 3, 2, 0, 8, 2},
      {9, 1, 3, 1, 9, 3},   {10, 2, 3, 2, 10, 4}, {8, 4, 3, 0, 8, 5},
      {11, 5, 5, 3, 11, 6}, {10, 5, 6, 2, 10, 7}, {12, 9, 6, npos, npos, 8},
      {9, 8, 6, 1, 9, 9},   {8, 12, 6, 0, 8, 10}};
  bool flat_same = dr.copies.size() == want_copies.size();
  for (uintlen_t i = 0; flat_same && i < want_copies.size(); ++i) {
    const copy_rec_t &w = want_copies[i], &g = dr.copies[i];
    flat_same = w.dst == g.dst && w.src == g.src &&
                w.succ_edge == g.succ_edge && w.phi == g.phi &&
                w.var == g.var && w.seq == g.seq;
  }
  ck.ok("B3 destroy_ssa : the full flat copy record ( dst , src , edge , phi , "
        "var , seq )",
        flat_same);
  // per-edge sequential programs :
  ck.ok("B4 e2 program : ( y<-b )( z<-c )( x<-t ) -- consumers first",
        same_moves(dr.edge_copies[2], mlist({{9, 1}, {10, 2}, {8, 3}})));
  ck.ok("B4 e3 program : ( y<-b )( z<-c )( x<-u )",
        same_moves(dr.edge_copies[3], mlist({{9, 1}, {10, 2}, {8, 4}})));
  ck.ok("B4 e5 program : the unpack copy ( v<-w )",
        same_moves(dr.edge_copies[5], mlist({{11, 5}})));
  ck.ok("B4 e6 program : ( z<-w )( T<-y )( y<-x )( x<-T )",
        same_moves(dr.edge_copies[6],
                   mlist({{10, 5}, {12, 9}, {9, 8}, {8, 12}})));
  ck.ok("B4 e0/e1/e4 : no copies on phi-less edges",
        dr.edge_copies[0].empty() && dr.edge_copies[1].empty() &&
            dr.edge_copies[4].empty());
  // per-edge oracle : engine program == parallel snapshot ; and my
  // cycle count cross-check ( moves = P + cycles ) .
  {
    const std::vector<std::vector<move_t>> want_raw{
        {}, {},        {{8, 3}, {9, 1}, {10, 2}}, {{8, 4}, {9, 1}, {10, 2}},
        {}, {{11, 5}}, {{8, 9}, {9, 8}, {10, 5}}, {}};
    for (uintlen_t e = 0; e < want_raw.size(); ++e) {
      if (want_raw[e].empty())
        continue;
      vals_t engine = make_vals(50);
      const vals_t want = oracle_of(want_raw[e], engine);
      apply_sequential(dr.edge_copies[e], engine);
      const std::string l = std::string("edge e") + std::to_string(e);
      ck.ok(("B5 " + l + " : engine program == snapshot oracle on dst slots")
                .c_str(),
            same_dst_values(want_raw[e], engine, want));
      ck.eq(("B6 " + l + " : moves == P + my cycle count").c_str(),
            uint64_t(want_raw[e].size() + count_copy_cycles(want_raw[e])),
            uint64_t(dr.edge_copies[e].size()));
    }
  }
  // the critical gate : ONLY the back edge e6 is critical ( e5 's
  // target B5 is a single-pred phi home -> silent in the gate ) .
  ck.eq("B7 destroy_ssa : exactly one critical edge reported", 1,
        uint64_t(dr.critical.size()));
  ck.ok("B7 destroy_ssa : the critical edge is e6 = B4->B3",
        dr.critical.size() == 1 && dr.critical[0].succ_index == 6 &&
            dr.critical[0].pred_index == 4 && dr.critical[0].from == 4 &&
            dr.critical[0].to == 3);
  ck.ok("B8 destroy_ssa : removed phis ( phi , block , var ) in row order",
        dr.removed == std::vector<std::array<uintlen_t, 3>>{
                          {0, 3, 8}, {1, 3, 9}, {2, 3, 10}, {3, 5, 11}});

  // C : the critical-edge split plan + the split graph :
  {
    std::vector<pair_t<uintlen_t, uintlen_t>> splits{};
    std::vector<uintlen_t> plains{};
    const uintlen_t new_count = calculate_edge_splits<ver>(
        succs_f, // phi homes : B3 ( the loop head ) and B5 ( unpack )
        std::vector<bool>{false, false, false, true, false, true},
        [&splits](edge_id_t<ver> id, uintlen_t node) noexcept {
          splits.push_back({id.index, node});
        },
        [&plains](edge_id_t<ver> id) noexcept { plains.push_back(id.index); });
    ck.eq("C1 splits : new node count ( 6 + 2 )", 8, uint64_t(new_count));
    ck.ok("C2 splits : exactly e5 and e6 split , minting nodes 6 and 7",
          splits == std::vector<pair_t<uintlen_t, uintlen_t>>{{5, 6}, {6, 7}});
    ck.ok("C3 splits : the other five edges pass through untouched",
          plains == std::vector<uintlen_t>{0, 1, 2, 3, 4});
    ck.ok(
        "C4 the asymmetry : e5 is split by the plan but NOT reported critical "
        "by destroy_ssa ( the single-pred phi home )",
        splits.size() == 2 && splits[0].first == 5 && dr.critical.size() == 1 &&
            dr.critical[0].succ_index == 6);
  }
  {
    std::vector<std::array<uintlen_t, 3>> cb{};
    const traversal_result_t<ver> split_g = calculate_edge_split_graph<ver>(
        succs_f, // phi homes : B3 ( the loop head ) and B5 ( unpack )
        std::vector<bool>{false, false, false, true, false, true},
        [&cb](edge_id_t<ver> id, uintlen_t node, uintlen_t edge) noexcept {
          cb.push_back({id.index, node, edge});
        },
        [](edge_id_t<ver>) noexcept {});
    ck.eq("C5 split graph : node count", 8, uint64_t(split_g.node_count()));
    ck.eq("C5 split graph : edge count ( 7 + 2 )", 9,
          uint64_t(split_g.edge_count()));
    ck.ok("C6 split graph : the split callbacks ( e5 -> n6 , new edge 7 ) ( e6 "
          "-> n7 , new edge 8 )",
          cb == std::vector<std::array<uintlen_t, 3>>{{5, 6, 7}, {6, 7, 8}});
    ck.ok("C7 split graph : B4 now jumps to the fresh split nodes [6,7]",
          row_is(split_g, 4, {6, 7}));
    ck.ok("C7 split graph : fresh node 6 falls through to B5 [5]",
          row_is(split_g, 6, {5}));
    ck.ok("C7 split graph : fresh node 7 loops back into B3 [3]",
          row_is(split_g, 7, {3}));
    ck.ok("C8 split graph : the untouched rows survive verbatim",
          row_is(split_g, 0, {1, 2}) && row_is(split_g, 1, {3}) &&
              row_is(split_g, 2, {3}) && row_is(split_g, 3, {4}) &&
              row_is(split_g, 5, {}));
    ck.ok("C9 split graph : the result is a well-formed graph",
          split_g.is_graph());
  }

  // E : end-to-end , SSA interpreter vs destructed interpreter :
  struct policy_t {
    uintlen_t branch{}; // 0 = then ( e0 ) , 1 = else ( e1 )
    uintlen_t iters{};  // loop trips before exiting at B4
  };
  const auto walk = [&](bool ssa_mode, const policy_t &p,
                        std::vector<uint64_t> &tr) noexcept {
    vals_t v(32, 0);
    uintlen_t cur = 0, iters_left = p.iters;
    for (uintlen_t step = 0; step < 32; ++step) {
      switch (cur) { // the tiny JIT 's block bodies :
      case 0:        // entry : a=5 b=6 c=7
        v[slot_a] = 5, v[slot_b] = 6, v[slot_c] = 7;
        tr.insert(tr.end(), {0, v[slot_a], v[slot_b], v[slot_c]});
        break;
      case 1: // then : t = a+1
        v[slot_t] = v[slot_a] + 1, tr.insert(tr.end(), {1, v[slot_t]});
        break;
      case 2: // else : u = a+2
        v[slot_u] = v[slot_a] + 2, tr.insert(tr.end(), {2, v[slot_u]});
        break;
      case 3: // loop head : observe x y z
        tr.insert(tr.end(), {3, v[slot_x], v[slot_y], v[slot_z]});
        break;
      case 4: // latch : w = z+1 , observe x y z w
        v[slot_w] = v[slot_z] + 1;
        tr.insert(tr.end(), {4, v[slot_x], v[slot_y], v[slot_z], v[slot_w]});
        break;
      default: // exit : observe v
        tr.insert(tr.end(), {5, v[slot_v]});
        break;
      }
      const std::vector<uintlen_t> &row = succ_rows()[cur];
      if (row.empty())
        break;
      const uintlen_t pos = (cur == 0)   ? p.branch
                            : (cur == 4) ? ((iters_left-- > 0) ? 1 : 0)
                                         : 0;
      const uintlen_t e = uintlen_t(succs_f.basic_index_range()[cur].i) + pos;
      const uintlen_t next = row[pos];
      if (ssa_mode) { // entering a join : phis read the OLD values
        if (next == 3 || next == 5) {
          const vals_t snap = v;
          for (uintlen_t phi : phis_f.index_range()[next])
            v[phi_slot_of(phi)] = snap[operand_of(phi, e)];
        }
      } else { // leaving over edge e : the sequential copy program
        apply_sequential(dr.edge_copies[e], v);
      }
      cur = next;
    }
  };
  uintlen_t path_id = 0;
  for (uintlen_t branch = 0; branch < 2; ++branch)
    for (uintlen_t iters = 0; iters < 4; ++iters) {
      const policy_t p{branch, iters};
      std::vector<uint64_t> tr_ssa{}, tr_dst{};
      walk(true, p, tr_ssa), walk(false, p, tr_dst);
      ck.ok((std::string("E1 path b") + std::to_string(branch) + "/i" +
             std::to_string(iters) + " : SSA form == destructed form")
                .c_str(),
            tr_ssa == tr_dst);
      if (path_id == 0) { // branch=0 , iters=0 : hand-derived
        ck.eq("E2 path b0/i0 : final v == 8", 8, tr_dst.back());
        ck.eq("E2 path b0/i0 : transcript length ( 4+2+4+5+2 )", 17,
              uint64_t(tr_dst.size()));
      }
      if (path_id == 1) // one trip through the swap loop
        ck.eq("E3 path b0/i1 : final v == 9", 9, tr_dst.back());
      if (path_id == 4) // the else arm : x comes from u = a+2
        ck.eq("E4 path b1/i0 : final v == 8", 8, tr_dst.back());
      ++path_id;
    }
  std::printf("RESULT: lowering_demo %llu checks , %llu failed\n",
              (unsigned long long)ck.total, (unsigned long long)ck.fails);
  return int(ck.fails);
}
} // namespace lowering_demo

using lowering_demo::run_lowering;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_lowering(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_lowering();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_LOWERING_FILE_
