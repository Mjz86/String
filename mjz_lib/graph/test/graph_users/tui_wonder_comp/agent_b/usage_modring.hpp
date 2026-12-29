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
SOFTWARE.*/
// usage_modring.hpp -- PROJECT 3 ( agent_b ) : THE MODULO CAROUSEL . the
// seats spin by k mod m : the SCC family sees gcd(m,k) rings , the lattice
// sees one flattened queue of additive words -- and the closed loop still
// terminates . the mixed-seat carousel adds trades : + , x , copies .
#ifndef MJZ_SRC_TUI_WONDER_agent_b_modring_FILE_
#define MJZ_SRC_TUI_WONDER_agent_b_modring_FILE_
#include "../../../../scc.hpp"
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_wonder_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace modring_ns {

using mr_draft_t = def_linear_analysis_result_t<version_t{}>;
using mr_def_t = mr_draft_t::def_t;
using mr_op_t = mr_def_t::op_flag_e;

inline constexpr uintlen_t mr_m_v = 12;
inline constexpr uintlen_t mr_k_v = 8;

inline void tui_modring_frame(uintlen_t idx, std::string &out);

// the carousel : succ[i] = (i+k) mod m , scc rings + brute orbits
struct mr_carousel_t {
  uintlen_t m{}, k{}, g{}, rings{};
  std::vector<std::vector<uintlen_t>> succ{};
  std::vector<std::vector<uintlen_t>> rows{}; // seat i reads seat i-1 ( wrap )
  std::vector<mr_def_t> seeds{};
  mr_draft_t draft{};
  std::vector<uintlen_t> ring_of_seat{};
  scc_analysis_t<version_t{}> scc{};
};

template <class F>
inline mr_carousel_t mr_make(uintlen_t m, uintlen_t k, F &&on_ring) {
  mr_carousel_t c{};
  c.m = m;
  c.k = k;
  c.g = uintlen_t(std::gcd(uint64_t(m), uint64_t(k)));
  c.succ.assign(m, {});
  for (uintlen_t i = 0; i < m; ++i)
    c.succ[i] = {(i + k) % m};
  for (uintlen_t r = 0; r < c.g; ++r) {
    std::vector<uintlen_t> orbit{};
    uintlen_t at = r;
    do {
      orbit.push_back(at);
      at = (at + k) % m;
    } while (at != r);
    std::sort(orbit.begin(), orbit.end());
    on_ring(r, orbit);
  }
  c.ring_of_seat.assign(m, 0);
  for (uintlen_t r = 0; r < c.g; ++r) {
    uintlen_t at = r;
    do {
      c.ring_of_seat[at] = r;
      at = (at + k) % m;
    } while (at != r);
  }
  c.rows.assign(m, {});
  for (uintlen_t i = 0; i < m; ++i)
    c.rows[i] = {(i + m - 1) % m};
  c.seeds.assign(m, mr_def_t::make_args_only_added());
  c.seeds[0] = mr_def_t::make_impure();
  c.draft = mr_draft_t::make(make_basic_forest<version_t{}>(c.rows), c.seeds);
  c.scc = calculate_strongly_connected_components_canon_analysis(
      make_basic_forest<version_t{}>(c.succ));
  c.rings = c.scc.sccs.node_count();
  return c;
}

inline mr_carousel_t mr_carousel() {
  return mr_make(mr_m_v, mr_k_v,
                 [](uintlen_t, const std::vector<uintlen_t> &) noexcept {});
}

// the mixed-seat carousel : + , x , a copy , + , x-nonconst
inline std::vector<std::vector<uintlen_t>> mr_mixed_rows() {
  return {{}, {0}, {1}, {2}, {3}, {4}};
}
inline std::vector<mr_def_t> mr_mixed_seeds() {
  return {mr_def_t::make_impure(),
          mr_def_t::make_args_only_added(),
          mr_def_t::make_args_mult_by_consts(),
          mr_def_t::make_value_alias(2),
          mr_def_t::make_args_only_added(),
          mr_def_t::make_polynomial()};
}

inline int run_modring() {
  wb_factlog_t log{"modring"};
  const mr_carousel_t c = mr_carousel();
  const uintlen_t m = mr_m_v;
  log.fact("the carousel: m=12 seats spinning k=8 ( mod 12 )",
           c.m == 12 && c.k == 8);
  log.fact("SCC sees gcd(m,k) = 4 rings", c.rings == 4 && c.rings == c.g);
  {
    bool size3 = true;
    for (uintlen_t r = 0; r < c.rings; ++r)
      size3 = size3 && c.scc.sccs.get_row_of(r).size() == 3;
    log.fact("every ring holds m/gcd = 3 seats", size3);
  }
  {
    bool contents = true;
    for (uintlen_t r = 0; r < c.rings; ++r) {
      std::vector<uintlen_t> members(c.scc.sccs.get_row_of(r).begin(),
                                     c.scc.sccs.get_row_of(r).end());
      std::sort(members.begin(), members.end());
      std::vector<uintlen_t> want{};
      for (uintlen_t x = r; x < m; x += 4)
        want.push_back(x);
      contents = contents && members == want;
    }
    log.fact("ring r is exactly the residues == r ( mod 4 ) -- the brute"
             " orbit agrees",
             contents);
  }
  {
    bool cyc = true;
    for (bool b : c.scc.scc_has_cycle)
      cyc = cyc && b;
    log.fact("all 4 scc_has_cycle bits are set ( every ring really loops )",
             cyc && c.scc.scc_has_cycle.size() == 4);
  }
  {
    // the partition : every seat sits in exactly one ring
    std::vector<uintlen_t> seen(m, 0);
    for (uintlen_t r = 0; r < c.rings; ++r)
      for (uintlen_t v : c.scc.sccs.get_row_of(r))
        seen[v]++;
    bool part = true;
    for (uintlen_t v = 0; v < m; ++v)
      part = part && seen[v] == 1;
    log.fact("the 4 rings partition the 12 seats exactly once each", part);
  }
  {
    const mr_carousel_t one = mr_make(
        12, 5, [](uintlen_t, const std::vector<uintlen_t> &) noexcept {});
    log.fact("a spin of k=5 ( gcd 1 ) winds all 12 seats into ONE ring",
             one.rings == 1 && one.scc.sccs.get_row_of(0).size() == 12);
  }
  {
    const auto &w = c.draft.analysis_of_def;
    bool queue = true;
    for (uintlen_t i = 1; i < m; ++i)
      queue = queue && w[i].op() == mr_op_t::args_only_added_op &&
              w[i].target() == (i + m - 1) % m;
    log.fact("the lattice flattens the ring into a queue : every seat is"
             " added IN its predecessor",
             queue);
    log.fact("seat 0 ( the boarder ) is the one impure word", w[0].is_impure());
    log.fact("SCC sees rings ; the lattice sees a queue ; the seats cannot"
             " tell",
             c.rings == 4 && queue);
  }
  {
    const auto forest = make_basic_forest<version_t{}>(c.rows);
    const mr_draft_t oracle = mr_draft_t::make_oracle(forest, c.seeds);
    log.fact("the carousel CLOSES ITS OWN LOOP ( the wrap edge rides the"
             " rows ) and the analysis still lands : make == oracle",
             oracle.analysis_of_def == c.draft.analysis_of_def);
    mr_draft_t staged = mr_draft_t::make_copy_targets(forest, c.seeds);
    const uintlen_t sweep = staged.update_operations();
    mr_draft_t staged_o = mr_draft_t::make_copy_targets(forest, c.seeds);
    const uintlen_t oc = staged_o.update_operation_oracle();
    log.fact("the sweep prices ZERO changes on the closed loop ( the lattice"
             " bits only climb )",
             sweep == 0 && oc == 0);
    const auto inv = forest.make_inv();
    log.fact("CSR: 12 nodes , 12 edges , the inverse row of seat 11 holds"
             " seat 0 -- the wrap edge is visible",
             forest.is_graph() && forest.edge_count() == 12 &&
                 inv.get_row_of(11).size() == 1 && inv.get_row_of(11)[0] == 0);
  }
  {
    const auto rows = mr_mixed_rows();
    const auto seeds = mr_mixed_seeds();
    const mr_draft_t mix =
        mr_draft_t::make(make_basic_forest<version_t{}>(rows), seeds);
    const auto &w = mix.analysis_of_def;
    log.fact("the mixed carousel: the +2 seat is added in the boarder",
             w[1].op() == mr_op_t::args_only_added_op && w[1].target() == 0);
    log.fact("the x3 seat is mult-by-consts in the +2 seat",
             w[2].op() == mr_op_t::args_mult_by_consts_op &&
                 w[2].target() == 1);
    log.fact("the copy seat is an alias of the x3 seat",
             w[3].is_alias() && w[3].target() == 2);
    log.fact("THE COPY-SKIP LAW: the seat reading copy+boarder is added IN"
             " THE SOURCE ( t=2 ) , not the copy",
             w[4].op() == mr_op_t::args_only_added_op && w[4].target() == 2);
    log.fact("the nonconst product seat is polynomial in the sum seat",
             w[5].op() == mr_op_t::mul_by_nonconst_op && w[5].target() == 4);
    log.fact(
        "criterion: make == oracle on the mixed carousel",
        mr_draft_t::make_oracle(make_basic_forest<version_t{}>(rows), seeds)
                .analysis_of_def == w);
  }
  {
    uintlen_t checks = 0, fails = 0;
    uint64_t state = 0x51ed270b9ac11d33ull;
    for (uintlen_t round = 0; round < 130; ++round) {
      const uintlen_t m2 = 4 + uintlen_t(wb_lcg(state) % 21);
      const uintlen_t k2 = 1 + uintlen_t(wb_lcg(state) % (m2 - 1));
      const mr_carousel_t r = mr_make(
          m2, k2, [](uintlen_t, const std::vector<uintlen_t> &) noexcept {});
      ++checks;
      if (r.rings != uintlen_t(std::gcd(uint64_t(m2), uint64_t(k2))))
        ++fails;
      bool orbits = true, parts = true, cyc = true;
      std::vector<uintlen_t> seen(m2, 0);
      for (uintlen_t comp = 0; comp < r.rings; ++comp) {
        std::vector<uintlen_t> members(r.scc.sccs.get_row_of(comp).begin(),
                                       r.scc.sccs.get_row_of(comp).end());
        std::sort(members.begin(), members.end());
        std::vector<uintlen_t> want{};
        uintlen_t at = members.front();
        do {
          want.push_back(at);
          at = (at + k2) % m2;
        } while (at != members.front());
        std::sort(want.begin(), want.end());
        orbits = orbits && members == want;
        for (uintlen_t v : members)
          seen[v]++;
        cyc = cyc && r.scc.scc_has_cycle[comp];
      }
      for (uintlen_t v = 0; v < m2; ++v)
        parts = parts && seen[v] == 1;
      ++checks;
      if (!orbits)
        ++fails;
      ++checks;
      if (!parts)
        ++fails;
      ++checks;
      if (!cyc)
        ++fails;
      const auto &w = r.draft.analysis_of_def;
      bool queue = true;
      for (uintlen_t i = 1; i < m2; ++i)
        queue = queue && w[i].op() == mr_op_t::args_only_added_op &&
                w[i].target() == (i + m2 - 1) % m2;
      ++checks;
      if (!queue || !w[0].is_impure())
        ++fails;
      ++checks;
      if (mr_draft_t::make_oracle(make_basic_forest<version_t{}>(r.rows),
                                  r.seeds)
              .analysis_of_def != w)
        ++fails;
    }
    std::printf("modring self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  {
    std::string frame{};
    bool frames_ok = true;
    for (uintlen_t f = 0; f < wb_frames_v; ++f) {
      tui_modring_frame(f, frame);
      frames_ok = frames_ok && wb_frame_ok(frame);
    }
    log.fact("all 12 TUI frames render 24 rows x 80 cols", frames_ok);
  }
  return log.finish() ? 0 : 1;
}

inline void tui_modring_frame(uintlen_t idx, std::string &out) {
  const mr_carousel_t c = mr_carousel();
  std::vector<std::string> lines{};
  lines.push_back("****************************************"
                  "***************************************");
  lines.push_back(std::string(" MODRING -- the modulo carousel  [ frame ") +
                  wb_num(idx) + " / 12 ]");
  lines.push_back("****************************************"
                  "***************************************");
  const auto ring_char = [](uintlen_t seat) {
    return char('A' + int(seat % 4));
  };
  const auto draw_carousel = [&](uintlen_t spins) {
    // seat position p holds occupant (p - spins*k) mod 12
    const auto occ = [&](uintlen_t p) {
      return (p + mr_m_v - (spins * mr_k_v) % mr_m_v) % mr_m_v;
    };
    const auto seat_box = [&](uintlen_t p) {
      std::string r = " ";
      r += ring_char(p);
      r += wb_num(occ(p)) + " ";
      while (r.size() < 6)
        r += ' ';
      return r;
    };
    std::string top{};
    for (uintlen_t p = 0; p < 4; ++p)
      top += seat_box(p);
    lines.push_back("        " + top);
    lines.push_back("   " + seat_box(11) + "                          " +
                    seat_box(4));
    lines.push_back("   " + seat_box(10) + "   THE MODULO CAROUSEL      " +
                    seat_box(5));
    lines.push_back("   " + seat_box(9) + "   m=12  spin k=8  g=gcd=4   " +
                    seat_box(6));
    std::string bot{};
    for (uintlen_t p = 8; p < 12; ++p)
      bot += seat_box(p);
    lines.push_back("        " + bot);
  };
  if (idx == 0) {
    draw_carousel(0);
    lines.push_back("");
    lines.push_back(" A/B/C/D = the four rings ( seat mod 4 ) .");
    lines.push_back(" every spin moves each seat +8 ( mod 12 ) .");
    lines.push_back(" SCC sees 4 rings of 3 ; the lattice sees a queue .");
  } else if (idx >= 1 && idx <= 3) {
    draw_carousel(idx);
    lines.push_back("");
    lines.push_back(std::string(" after spin #") + wb_num(idx) +
                    " : the occupants advanced +8 mod 12 .");
    lines.push_back(" 0 -> 8 -> 4 -> 0 : the A-ring walks its orbit .");
    lines.push_back(" each ring is a closed orbit ( scc_has_cycle ) .");
  } else if (idx == 4) {
    lines.push_back(" the k=5 carousel ( gcd(12,5) = 1 ) :");
    lines.push_back(" ONE ring of all 12 seats -- the whole floor");
    lines.push_back(" is a single loop : 0,5,10,3,8,1,6,11,4,9,2,7 .");
    lines.push_back("");
    lines.push_back(" ring count = gcd(m,k) ; ring size = m/gcd .");
    lines.push_back(" k=8 : 4 rings of 3 .   k=5 : 1 ring of 12 .");
    lines.push_back(" k=6 : 6 rings of 2 .   k=4 : 4 rings of 3 .");
  } else if (idx == 5) {
    lines.push_back(" the lattice 's view ( the def-use ):");
    lines.push_back("   seat i reads seat i-1 ( the whole queue , and");
    lines.push_back("   THE WRAP EDGE TOO : seat 0 reads seat 11 ) .");
    lines.push_back(" every seat 's word :");
    lines.push_back("   added , target = its predecessor ( i-1 mod 12 )");
    lines.push_back(" seat 0 ( the boarder ) : impure .");
    lines.push_back("");
    lines.push_back(" SCC sees rings ; the lattice sees a queue ;");
    lines.push_back(" the seats themselves cannot tell the difference .");
  } else if (idx == 6) {
    lines.push_back(" THE CLOSED LOOP still terminates :");
    lines.push_back("   the wrap edge rides the rows , the carousel");
    lines.push_back("   is its own customer -- and the fixpoint lands .");
    lines.push_back("   the lattice bits only climb ( 8 bits per seat ) ,");
    lines.push_back("   so the loop can never spin the analysis forever .");
    lines.push_back("");
    lines.push_back(" make() == make_oracle() on the ring : YES .");
    lines.push_back(" the sweep prices ZERO changes on the closed loop .");
  } else if (idx == 7) {
    lines.push_back(" the mixed-seat carousel ( six trades ):");
    lines.push_back("  seat 1 = boarder + 2      -> added  t=0");
    lines.push_back("  seat 2 = 3 * seat 1       -> mult   t=1");
    lines.push_back("  seat 3 = copy of seat 2   -> alias  t=2");
    lines.push_back("  seat 4 = seat 3 + seat 1 -> added  t=2  <<");
    lines.push_back("  seat 5 = seat 4 * boarder-> poly   t=4");
    lines.push_back("");
    lines.push_back(" THE COPY-SKIP LAW : seat 4 's word says");
    lines.push_back(" \" added in seat 2 \" -- the copy stall is");
    lines.push_back(" invisible , the word reads the SOURCE .");
  } else if (idx == 8) {
    lines.push_back(" the SCC certificate :");
    lines.push_back("   components : 4   ( gcd(12,8) )");
    lines.push_back("   ring A : { 0 8 4 }");
    lines.push_back("   ring B : { 1 9 5 }");
    lines.push_back("   ring C : { 2 10 6 }");
    lines.push_back("   ring D : { 3 11 7 }");
    lines.push_back("   every scc_has_cycle bit set ; the partition");
    lines.push_back("   covers each seat exactly once .");
    lines.push_back("   rings = residues mod 4 ( the brute orbits ) .");
  } else if (idx == 9) {
    lines.push_back(" the certificate :");
    lines.push_back("   ring count == gcd(m,k)         : 4 == 4");
    lines.push_back("   ring size  == m/gcd           : 3 == 3");
    lines.push_back("   the rings partition the seats : YES");
    lines.push_back("   the closed-loop criterion      : YES");
    lines.push_back("   the queue words ( added , i-1 ): all 12");
    lines.push_back("   the mixed carousel words       : pinned 5");
    lines.push_back("   the copy-skip law              : t=2 , YES");
  } else if (idx == 10) {
    lines.push_back(" the self-fuzz alley ( LCG carousels ):");
    lines.push_back("   130 rounds of random m in 4..24 , k in 1..m-1 .");
    lines.push_back("   checks: ring count == gcd(m,k) ,");
    lines.push_back("            ring contents == brute orbits ,");
    lines.push_back("            the ring partition covers all ,");
    lines.push_back("            all scc_has_cycle bits ,");
    lines.push_back("            the queue words + the criterion ,");
    lines.push_back("            the closed loop landing .");
    lines.push_back(" fails on the last run : 0 .");
  } else {
    lines.push_back(" MODRING -- curtain .");
    lines.push_back(" the carousel 's absurd law :");
    lines.push_back("   the SCC counts the loops , the lattice");
    lines.push_back("   unrolls them into a queue of added words ;");
    lines.push_back("   the closed loop still terminates because");
    lines.push_back("   the lattice bits only ever climb .");
    lines.push_back("");
    lines.push_back(" surfaces: ssa_linear_analysis ( the star ) + scc .");
    lines.push_back(" next stall : the prime-sieve shooting gallery .");
  }
  wb_render(out, lines);
}
} // namespace modring_ns
using modring_ns::run_modring;
using modring_ns::tui_modring_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_wonder_comp_agent_b_usage_modring(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_modring();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_agent_b_modring_FILE_
