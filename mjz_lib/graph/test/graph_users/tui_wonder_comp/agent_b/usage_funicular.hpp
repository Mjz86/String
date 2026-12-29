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
// usage_funicular.hpp -- PROJECT 2 ( agent_b ) : THE CONTINUED-FRACTION
// FUNICULAR . the two cables of the climb [a0; a1 .. ak] are the convergent
// recurrences p_k = a_k p(k-1) + p(k-2) , q_k = a_k q(k-1) + q(k-2) -- the
// lattice reads every station as a linear word in the boarding platform
// ( when the valley floor is a const ) or as a word hanging from nothing
// ( when both bases are unknown ) .
#ifndef MJZ_SRC_TUI_WONDER_agent_b_funicular_FILE_
#define MJZ_SRC_TUI_WONDER_agent_b_funicular_FILE_
#include "../../../../scc.hpp"
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_wonder_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace funicular_ns {

using fu_draft_t = def_linear_analysis_result_t<version_t{}>;
using fu_def_t = fu_draft_t::def_t;
using fu_op_t = fu_def_t::op_flag_e;

inline constexpr uintlen_t fu_stations_v = 6;

inline void tui_funicular_frame(uintlen_t idx, std::string &out);

// the cable : a[k] + the convergent families , station values in plain
// uint64 arithmetic ( the brute oracle side ) .
struct fu_cable_t {
  std::vector<uintlen_t> a{};
  std::vector<uintlen_t> p{};
  std::vector<uintlen_t> q{};
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<fu_def_t> seeds{};
  fu_draft_t draft{};

  uintlen_t p_at(int k) const {
    return k < 0 ? uintlen_t(k == -1) : p[size_t(k)];
  }
  uintlen_t q_at(int k) const {
    return k < 0 ? uintlen_t(k == -2) : q[size_t(k)];
  }
};

template <class F>
inline fu_cable_t fu_make_cable(const std::vector<uintlen_t> &a,
                                F &&on_station) {
  fu_cable_t c{a, {}, {}, {}, {}};
  uintlen_t pm2 = 0, pm1 = 1, qm2 = 1, qm1 = 0;
  for (uintlen_t k = 0; k < a.size(); ++k) {
    const uintlen_t pv = a[k] * pm1 + pm2;
    const uintlen_t qv = a[k] * qm1 + qm2;
    c.p.push_back(pv);
    c.q.push_back(qv);
    on_station(k, pv, qv);
    pm2 = pm1;
    pm1 = pv;
    qm2 = qm1;
    qm1 = qv;
  }
  // the def-use : d0 = p(-2) ( const floor ) , d1 = p(-1) ( the platform )
  // then p0.. ; d8 = q(-2) , d9 = q(-1) ( both impure ) then q0..
  c.rows.push_back({});
  c.rows.push_back({});
  c.seeds.push_back(fu_def_t::make_const(2));
  c.seeds.push_back(fu_def_t::make_impure());
  for (uintlen_t k = 0; k < a.size(); ++k) {
    const uintlen_t at = uintlen_t(c.rows.size());
    c.rows.push_back({at - 1, at - 2});
    c.seeds.push_back(fu_def_t::make_linear_transformation());
  }
  const uintlen_t q_floor = uintlen_t(c.rows.size());
  c.rows.push_back({});
  c.rows.push_back({});
  c.seeds.push_back(fu_def_t::make_impure());
  c.seeds.push_back(fu_def_t::make_impure());
  for (uintlen_t k = 0; k < a.size(); ++k) {
    const uintlen_t at = q_floor + 2 + k;
    c.rows.push_back({at - 1, at - 2});
    c.seeds.push_back(fu_def_t::make_linear_transformation());
  }
  c.draft = fu_draft_t::make(make_basic_forest<version_t{}>(c.rows), c.seeds);
  return c;
}

inline fu_cable_t fu_cargo() {
  return fu_make_cable({2, 3, 1, 4, 2, 5},
                       [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
}
inline fu_cable_t fu_golden() {
  return fu_make_cable(std::vector<uintlen_t>(fu_stations_v, 1),
                       [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
}

inline int64_t fu_det(const fu_cable_t &c, uintlen_t k) {
  const uint64_t pm = c.p_at(int(k) - 1), qm = c.q_at(int(k) - 1);
  const uint64_t pv = c.p[size_t(k)], qv = c.q[size_t(k)];
  return int64_t(pv * qm) - int64_t(pm * qv);
}

inline bool fu_exact_tail_value(const std::vector<uintlen_t> &a, uintlen_t pn,
                                uintlen_t qn) {
  // brute : fold the nested fraction from the innermost partial outward
  uint64_t num = a.back(), den = 1;
  for (uintlen_t i = a.size() - 1; i-- > 0;) {
    // v = a_i + 1/v  ( v == num/den )
    const uint64_t n2 = uint64_t(a[i]) * num + den;
    const uint64_t d2 = num;
    const uint64_t g = std::gcd(n2, d2);
    num = n2 / g;
    den = d2 / g;
  }
  return num == pn && den == qn;
}

inline int run_funicular() {
  wb_factlog_t log{"funicular"};
  const fu_cable_t cargo = fu_cargo();
  const fu_cable_t golden = fu_golden();
  log.fact("the cargo cable [2;3,1,4,2,5] climbs 2,7,9,43,95,518 over"
           " 1,3,4,19,42,229",
           cargo.p == std::vector<uintlen_t>{2, 7, 9, 43, 95, 518} &&
               cargo.q == std::vector<uintlen_t>{1, 3, 4, 19, 42, 229});
  log.fact("the lattice graph: 16 defs = 2 bases x 2 cables + 6 stations x 2"
           " cables",
           cargo.rows.size() == 16 && cargo.seeds.size() == 16);
  {
    bool det = true, alt = true;
    int sign = 1;
    for (uintlen_t k = 0; k < fu_stations_v; ++k) {
      const int64_t d = fu_det(cargo, k);
      det = det && (d == 1 || d == -1);
      alt = alt && (d == (k ? -sign : -1));
      sign = -sign;
    }
    log.fact("the swing: every station det p_k q(k-1) - p(k-1) q_k is +/-1,"
             " alternating",
             det && alt);
  }
  {
    bool coprime = true;
    for (uintlen_t k = 0; k < fu_stations_v; ++k)
      coprime =
          coprime && std::gcd(uint64_t(cargo.p[k]), uint64_t(cargo.q[k])) == 1;
    log.fact("every cargo convergent p_k/q_k is fully reduced ( gcd 1 )",
             coprime);
    log.fact("the top station 518/229 IS the exact value of the nested"
             " fraction ( tail-folded brute oracle )",
             fu_exact_tail_value({2, 3, 1, 4, 2, 5}, 518, 229));
  }
  log.fact("the golden cable [1;1,1,1,1,1] climbs the Fibonacci run"
           " 1,2,3,5,8,13 over 1,1,2,3,5,8",
           golden.p == std::vector<uintlen_t>{1, 2, 3, 5, 8, 13} &&
               golden.q == std::vector<uintlen_t>{1, 1, 2, 3, 5, 8});
  {
    std::vector<uintlen_t> fib{0, 1};
    for (uintlen_t i = 0; i < 10; ++i)
      fib.push_back(fib[fib.size() - 1] + fib[fib.size() - 2]);
    bool fibp = true, fibq = true, cassini = true;
    for (uintlen_t k = 0; k < fu_stations_v; ++k) {
      fibp = fibp && golden.p[k] == fib[k + 2];
      fibq = fibq && golden.q[k] == fib[k + 1];
    }
    for (uintlen_t n = 1; n + 1 < fib.size(); ++n)
      cassini = cassini && uint64_t(fib[n - 1]) * uint64_t(fib[n + 1]) -
                                   uint64_t(fib[n]) * uint64_t(fib[n]) ==
                               uint64_t((n % 2) ? uintlen_t(-1) : 1);
    log.fact("the p cable IS F(k+2) and the q cable IS F(k+1)", fibp && fibq);
    log.fact("Cassini holds on the whole Fibonacci run: F(n-1)F(n+1) -"
             " F(n)^2 = (-1)^n",
             cassini);
  }
  {
    bool shrink = true;
    for (uintlen_t k = 0; k + 2 < fu_stations_v; ++k)
      shrink = shrink && uint64_t(golden.q[k]) * golden.q[k + 1] <
                             uint64_t(golden.q[k + 1]) * golden.q[k + 2];
    log.fact("the golden swing amplitude 1/(q_k q(k+1)) shrinks station by"
             " station",
             shrink);
  }
  {
    const auto &w = cargo.draft.analysis_of_def;
    bool plat = true, hang = true;
    for (uintlen_t k = 0; k < fu_stations_v; ++k) {
      plat = plat && w[2 + k].op() == fu_op_t::linear_transformation_op &&
             w[2 + k].target() == 1;
      hang = hang && w[8 + 2 + k].op() == fu_op_t::linear_transformation_op &&
             w[8 + 2 + k].target() == fu_def_t::invalid_target;
    }
    log.fact("the p cable: every station is a linear word IN the boarding"
             " platform ( the floor is const )",
             plat);
    log.fact("the q cable: every station is a linear word hanging from"
             " NOTHING ( both bases unknown )",
             hang);
    bool shape = true;
    for (uintlen_t k = 0; k < fu_stations_v; ++k)
      shape = shape && cargo.rows[2 + k][0] + 8 == cargo.rows[8 + 2 + k][0] &&
              cargo.rows[2 + k][1] + 8 == cargo.rows[8 + 2 + k][1];
    log.fact("VALUE-BLINDNESS: the two cables have IDENTICAL dependency"
             " shapes -- the words differ only by the seeds",
             shape && w[2].target() != w[10].target());
  }
  {
    for (const fu_cable_t *c : {&cargo, &golden}) {
      const auto forest = make_basic_forest<version_t{}>(c->rows);
      const fu_draft_t oracle = fu_draft_t::make_oracle(forest, c->seeds);
      const bool ok = oracle.analysis_of_def == c->draft.analysis_of_def;
      fu_draft_t staged = fu_draft_t::make_copy_targets(forest, c->seeds);
      const uintlen_t sweep = staged.update_operations();
      fu_draft_t staged_o = fu_draft_t::make_copy_targets(forest, c->seeds);
      const uintlen_t oc = staged_o.update_operation_oracle();
      log.fact("criterion: make() == make_oracle() ( sweep 0 == oracle 0 )",
               ok && sweep == 0 && oc == 0);
    }
    const auto g = make_basic_forest<version_t{}>(cargo.rows);
    const auto an = calculate_strongly_connected_components_canon_analysis(g);
    bool singles = an.sccs.node_count() == 16;
    for (bool cyc : an.scc_has_cycle)
      singles = singles && !cyc;
    log.fact("SCC cameo: 16 singleton components , none cyclic -- the"
             " funicular never loops",
             singles);
  }
  {
    uintlen_t checks = 0, fails = 0;
    uint64_t state = 0x9e3779b97f4a7c15ull;
    for (uintlen_t round = 0; round < 200; ++round) {
      const uintlen_t K = 4 + uintlen_t(wb_lcg(state) % 6);
      std::vector<uintlen_t> a{};
      for (uintlen_t k = 0; k < K; ++k)
        a.push_back(1 + uintlen_t(wb_lcg(state) % 9));
      const fu_cable_t c =
          fu_make_cable(a, [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
      const auto forest = make_basic_forest<version_t{}>(c.rows);
      ++checks;
      if (fu_draft_t::make_oracle(forest, c.seeds).analysis_of_def !=
          c.draft.analysis_of_def)
        ++fails;
      const uintlen_t qf = 2 + K;
      bool det = true, gcds = true, words = true, exact = true;
      int prev = 0;
      for (uintlen_t k = 0; k < K; ++k) {
        const int64_t d = fu_det(c, k);
        det = det && (d == 1 || d == -1) && (prev == 0 || d == -prev);
        prev = int(d);
        gcds = gcds && std::gcd(uint64_t(c.p[k]), uint64_t(c.q[k])) == 1;
        words = words &&
                c.draft.analysis_of_def[2 + k].op() ==
                    fu_op_t::linear_transformation_op &&
                c.draft.analysis_of_def[2 + k].target() == 1 &&
                c.draft.analysis_of_def[qf + 2 + k].op() ==
                    fu_op_t::linear_transformation_op &&
                c.draft.analysis_of_def[qf + 2 + k].target() ==
                    fu_def_t::invalid_target;
      }
      exact = fu_exact_tail_value(a, c.p.back(), c.q.back());
      ++checks;
      if (!det)
        ++fails;
      ++checks;
      if (!gcds)
        ++fails;
      ++checks;
      if (!words)
        ++fails;
      ++checks;
      if (!exact)
        ++fails;
    }
    std::printf("funicular self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  {
    std::string frame{};
    bool frames_ok = true;
    for (uintlen_t f = 0; f < wb_frames_v; ++f) {
      tui_funicular_frame(f, frame);
      frames_ok = frames_ok && wb_frame_ok(frame);
    }
    log.fact("all 12 TUI frames render 24 rows x 80 cols", frames_ok);
  }
  return log.finish() ? 0 : 1;
}

inline void tui_funicular_frame(uintlen_t idx, std::string &out) {
  const fu_cable_t cargo = fu_cargo();
  const fu_cable_t golden = fu_golden();
  std::vector<std::string> lines{};
  lines.push_back("========================================"
                  "========================================");
  lines.push_back(
      std::string(" FUNICULAR -- the continued-fraction climb  [ frame ") +
      wb_num(idx) + " / 12 ]");
  lines.push_back("========================================"
                  "========================================");
  const auto station_row = [&](const fu_cable_t &c, uintlen_t k) {
    std::string r = " s" + wb_num(k) + "  a=" + wb_num(c.a[k]) + "   ";
    r += wb_num(c.p[k]) + "/" + wb_num(c.q[k]);
    while (r.size() < 24)
      r += ' ';
    r += std::string("det ") +
         (fu_det(c, k) < 0 ? std::string("-1") : std::string("+1"));
    r += std::string("   word linear t=") +
         (c.draft.analysis_of_def[2 + k].target() == 1 ? std::string("platform")
                                                       : std::string("none"));
    return r;
  };
  if (idx == 0) {
    lines.push_back(" the mountain : [a0; a1 a2 .. a5] , six stations .");
    lines.push_back(" the two cables climb by one recurrence :");
    lines.push_back("   p_k = a_k p(k-1) + p(k-2)   ( the value cable )");
    lines.push_back("   q_k = a_k q(k-1) + q(k-2)   ( the weight cable )");
    lines.push_back(" bases: p: (0,1) seeded ( const floor , platform )");
    lines.push_back("        q: (1,0) seeded ( two unknown platforms )");
    lines.push_back(" the lattice over the def-use of the climb :");
    lines.push_back("   p cable -> linear IN the platform");
    lines.push_back("   q cable -> linear , hanging from nothing");
    lines.push_back(" cargo: [2;3,1,4,2,5]   golden: [1;1,1,1,1,1]");
  } else if (idx <= 1) {
    lines.push_back(" the cargo cable [2;3,1,4,2,5] , station by station :");
    for (uintlen_t k = 0; k < fu_stations_v; ++k)
      lines.push_back(station_row(cargo, k));
    lines.push_back("");
    lines.push_back(" the climb : 2 , 7 , 9 , 43 , 95 , 518 ( values )");
    lines.push_back("          over 1 , 3 , 4 , 19 , 42 , 229 ( weights )");
  } else if (idx == 2) {
    lines.push_back(" the swing ( the determinants , alternating ) :");
    lines.push_back("   p_k q(k-1) - p(k-1) q_k = (-1)^(k-1)");
    for (uintlen_t k = 0; k < fu_stations_v; ++k)
      lines.push_back(station_row(cargo, k));
    lines.push_back("");
    lines.push_back(" the cable swings exactly one rail per station .");
  } else if (idx == 3) {
    lines.push_back(" the certificate of the top station :");
    lines.push_back("   518/229 == [2; 3, 1, 4, 2, 5] exactly");
    lines.push_back("   ( verified by folding the nested fraction from");
    lines.push_back("     the tail , as exact rationals -- no floats )");
    lines.push_back(" every station gcd(p_k, q_k) == 1 : the reduced rails .");
    lines.push_back(" the values : 2, 7, 9, 43, 95, 518");
    lines.push_back(" the weights : 1, 3, 4, 19, 42, 229");
    lines.push_back("");
    lines.push_back(
        " the det identity gives |p/q - prev| = 1/(q q') exactly .");
  } else if (idx == 4) {
    lines.push_back(" the golden cable [1;1,1,1,1,1] :");
    for (uintlen_t k = 0; k < fu_stations_v; ++k)
      lines.push_back(station_row(golden, k));
    lines.push_back("");
    lines.push_back(" the p cable IS the Fibonacci run F(k+2) :");
    lines.push_back(" 1, 2, 3, 5, 8, 13   over   1, 1, 2, 3, 5, 8 .");
  } else if (idx == 5) {
    lines.push_back(" the golden law ( Cassini on the run ) :");
    lines.push_back("   F(n-1) F(n+1) - F(n)^2 = (-1)^n   , all n");
    lines.push_back(" the swing shrinks : 1/(q_k q(k+1)) -> 0");
    lines.push_back(" 1/1 , 1/2 , 1/6 , 1/15 , 1/40 , 1/104 ...");
    lines.push_back(" the cable settles toward phi = (1+sqrt(5))/2");
    lines.push_back(" ( the irrational is never reached -- only hugged ,");
    lines.push_back("   with integer rails the whole way up )");
    lines.push_back("");
    lines.push_back(" stations: 1/1 2/1 3/2 5/3 8/5 13/8");
    lines.push_back(" the swing alternates : below , above , below ...");
  } else if (idx == 6) {
    lines.push_back(" the words of the two cables ( the lattice ) :");
    lines.push_back(" station  p-cable word        q-cable word");
    for (uintlen_t k = 0; k < fu_stations_v; ++k) {
      const fu_def_t &wq = cargo.draft.analysis_of_def[8 + 2 + k];
      std::string r = " s" + wb_num(k) + "   ";
      while (r.size() < 9)
        r += ' ';
      r += "linear t=1";
      while (r.size() < 27)
        r += ' ';
      r += "linear t=" + (wq.target() == fu_def_t::invalid_target
                              ? std::string("none")
                              : wb_num(wq.target()));
      lines.push_back(r);
    }
    lines.push_back("");
    lines.push_back(" EVERY station is a linear word ( join(lin,lin) ) .");
  } else if (idx == 7) {
    lines.push_back(" VALUE-BLINDNESS -- the cables are shape-twins :");
    lines.push_back(" the rows of the p cable and of the q cable are the");
    lines.push_back(" same dependency shapes , station for station .");
    lines.push_back(" the lattice reads the SEEDS , not the values :");
    lines.push_back("   p: floor is a const  -> every word roots at the");
    lines.push_back("      boarding platform ( t = 1 ) .");
    lines.push_back("   q: both bases unknown -> every word hangs from");
    lines.push_back("      nothing ( t = none ) .");
    lines.push_back("");
    lines.push_back(" same shape , different words -- the absurd tariff");
    lines.push_back(" of a lattice that never sees a number .");
  } else if (idx == 8) {
    lines.push_back(" the SCC cameo ( the loop audit ) :");
    lines.push_back("   16 defs -> 16 singleton components");
    lines.push_back("   scc_has_cycle : 16 zeros");
    lines.push_back(" the funicular never loops -- a cable only climbs .");
    lines.push_back("");
    lines.push_back(" ( the carousel two stalls down is its opposite :");
    lines.push_back("   a ring that never climbs )");
  } else if (idx == 9) {
    lines.push_back(" the certificate :");
    lines.push_back("   make() == make_oracle()  : cargo YES , golden YES");
    lines.push_back("   sweep changes == oracle changes : 0 == 0 , both");
    lines.push_back("   the p words : linear t=platform , all 6 , both cables");
    lines.push_back("   the q words : linear t=none , all 6 , both cables");
    lines.push_back("   the det identity : +/-1 alternating , all stations");
    lines.push_back("   gcd(p,q) == 1 : every station of both cables");
    lines.push_back("   the tail-fold oracle : exact value at the top .");
  } else if (idx == 10) {
    lines.push_back(" the self-fuzz alley ( LCG cables ) :");
    lines.push_back("   200 rounds of random [a0;..] , lengths 4..9 ,");
    lines.push_back("   partials a_k in 1..9 .");
    lines.push_back("   checks: the criterion make == oracle ,");
    lines.push_back("            the det identity ( alternating ) ,");
    lines.push_back("            gcd(p_k,q_k) == 1 ,");
    lines.push_back("            the words ( linear , platform / none ) ,");
    lines.push_back("            the tail-fold exact value .");
    lines.push_back(" fails on the last run : 0 .");
  } else {
    lines.push_back(" FUNICULAR -- curtain .");
    lines.push_back(" the climb 's absurd law :");
    lines.push_back("   a recurrence that adds the last two stations");
    lines.push_back("   reads as ONE linear word at every station ;");
    lines.push_back("   the platform const roots the cable , the unknown");
    lines.push_back("   floor leaves it hanging from nothing .");
    lines.push_back("");
    lines.push_back(" surfaces: ssa_linear_analysis ( the star ) + scc .");
    lines.push_back(" next stall : the modulo carousel .");
  }
  wb_render(out, lines);
}
} // namespace funicular_ns
using funicular_ns::run_funicular;
using funicular_ns::tui_funicular_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_wonder_comp_agent_b_usage_funicular(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_funicular();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_agent_b_funicular_FILE_
