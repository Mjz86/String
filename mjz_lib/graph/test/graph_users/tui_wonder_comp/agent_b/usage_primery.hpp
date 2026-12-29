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
// usage_primery.hpp -- PROJECT 4 ( agent_b ) : THE PRIME-SIEVE SHOOTING
// GALLERY . the shooters 2,3,5 knock the composites of 2..30 along their
// lanes ; the death chains n -> n/spf(n) root at the primes ; the lattice
// reads every composite as mult-by-consts in its cofactor -- the word IS
// the smallest-prime factorization -- while the Goldbach twin stalls read
// the SAME numbers as orphan sums over two atoms .
#ifndef MJZ_SRC_TUI_WONDER_agent_b_primery_FILE_
#define MJZ_SRC_TUI_WONDER_agent_b_primery_FILE_
#include "../../../../search_breadth_first.hpp"
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_wonder_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace primery_ns {

using pr_draft_t = def_linear_analysis_result_t<version_t{}>;
using pr_def_t = pr_draft_t::def_t;
using pr_op_t = pr_def_t::op_flag_e;

inline constexpr uintlen_t pr_N_v = 30;

inline void tui_primery_frame(uintlen_t idx, std::string &out);

struct pr_gallery_t {
  std::vector<uintlen_t> spf{};
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<pr_def_t> seeds{};
  std::vector<uintlen_t> twin_of{}; // even n -> def index of its twin stall
  pr_draft_t draft{};
  uintlen_t primes{}, composites{}, twins{}, shots{};
  std::vector<std::vector<uintlen_t>> lanes{};
  std::vector<uintlen_t> level{};
  uintlen_t max_level{};
};

inline bool pr_is_prime(uintlen_t n) {
  if (n < 2)
    return false;
  for (uintlen_t d = 2; d * d <= n; ++d)
    if (n % d == 0)
      return false;
  return true;
}

template <class F>
inline pr_gallery_t pr_make_gallery(uintlen_t N, F &&on_shot) {
  pr_gallery_t g{};
  g.spf.assign(N + 1, 0);
  for (uintlen_t p = 2; p <= N; ++p)
    if (!g.spf[p])
      for (uintlen_t q = p; q <= N; q += p)
        if (!g.spf[q])
          g.spf[q] = p;
  for (uintlen_t p = 2; p * p <= N; ++p) {
    if (g.spf[p] != p)
      continue; // only the primes shoot
    std::vector<uintlen_t> lane{};
    for (uintlen_t q = p * p; q <= N; q += p) {
      lane.push_back(q);
      ++g.shots;
      on_shot(p, q);
    }
    g.lanes.push_back(lane);
  }
  g.rows.assign(N + 1, {});
  g.seeds.assign(N + 1, pr_def_t{});
  for (uintlen_t n = 2; n <= N; ++n) {
    if (g.spf[n] == n) {
      ++g.primes;
      g.seeds[n] = pr_def_t::make_impure();
    } else {
      ++g.composites;
      g.rows[n] = {n / g.spf[n]};
      g.seeds[n] = pr_def_t::make_args_mult_by_consts();
    }
  }
  g.twin_of.assign(N + 1, uintlen_t(-1));
  for (uintlen_t n = 4; n <= N; n += 2) {
    uintlen_t p = 2;
    for (; p <= n / 2; ++p)
      if (pr_is_prime(p) && pr_is_prime(n - p))
        break;
    g.twin_of[n] = uintlen_t(g.rows.size());
    g.rows.push_back({p, n - p});
    g.seeds.push_back(pr_def_t::make_args_only_added());
    ++g.twins;
  }
  g.draft = pr_draft_t::make(make_basic_forest<version_t{}>(g.rows), g.seeds);
  return g;
}

inline pr_gallery_t pr_gallery() {
  return pr_make_gallery(pr_N_v, [](uintlen_t, uintlen_t) noexcept {});
}

inline uintlen_t pr_omega(uintlen_t n) {
  uintlen_t w = 0, x = n;
  for (uintlen_t d = 2; d * d <= x; ++d)
    while (x % d == 0) {
      x /= d;
      ++w;
    }
  return w + uintlen_t(x > 1);
}

inline void pr_calc_levels(pr_gallery_t &g) {
  const uintlen_t sz = uintlen_t(g.rows.size());
  std::vector<std::vector<uintlen_t>> users(sz);
  for (uintlen_t n = 2; n <= pr_N_v; ++n)
    for (uintlen_t a : g.rows[n])
      users[a].push_back(n);
  for (uintlen_t n = 4; n <= pr_N_v; n += 2)
    if (g.twin_of[n] != uintlen_t(-1))
      for (uintlen_t a : g.rows[size_t(g.twin_of[n])])
        users[a].push_back(g.twin_of[n]);
  const auto ug = make_basic_forest<version_t{}>(users);
  g.level.assign(sz, 0);
  std::vector<uintlen_t> order(sz, 0), parent(sz, 0), primes{};
  for (uintlen_t n = 2; n <= pr_N_v; ++n)
    if (g.spf[n] == n)
      primes.push_back(n);
  const auto bfs = calculate_breadth_first_levels_and_parent(
      std::span(g.level), std::span(order), std::span(parent), ug,
      std::span(primes), [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {});
  g.max_level = bfs.first;
}

inline int run_primery() {
  wb_factlog_t log{"primery"};
  pr_gallery_t g = pr_gallery();
  pr_calc_levels(g);
  const auto &words = g.draft.analysis_of_def;
  log.fact("the wall of 2..30: 10 primes ( impure atoms ) and 19 composites",
           g.primes == 10 && g.composites == 19);
  log.fact("3 shooters ( 2,3,5 ) fire 24 shots : lanes 14 + 8 + 2",
           g.shots == 24 && g.lanes.size() == 3 && g.lanes[0].size() == 14 &&
               g.lanes[1].size() == 8 && g.lanes[2].size() == 2);
  log.fact("the first shooter to reach a composite is its smallest prime:"
           " spf(9)=3 spf(25)=5 spf(27)=3",
           g.spf[9] == 3 && g.spf[25] == 5 && g.spf[27] == 3);
  {
    bool ledger = true;
    for (uintlen_t n = 4; n <= pr_N_v; ++n) {
      if (g.spf[n] == n)
        continue;
      const pr_def_t &w = words[n];
      ledger = ledger && w.op() == pr_op_t::args_mult_by_consts_op &&
               w.target() == n / g.spf[n] && n == g.spf[n] * w.target();
    }
    log.fact("THE LEDGER: every composite reads mult-by-consts IN its"
             " cofactor , and n == spf(n) * target -- the lattice word IS"
             " the smallest-prime factorization",
             ledger);
    log.fact("the gallery 's whole composite wall is ONE multiplicative"
             " class ; only the atoms differ",
             words[4].op() == pr_op_t::args_mult_by_consts_op &&
                 words[30].op() == pr_op_t::args_mult_by_consts_op);
  }
  {
    const auto forest = make_basic_forest<version_t{}>(g.rows);
    const pr_draft_t oracle = pr_draft_t::make_oracle(forest, g.seeds);
    log.fact("criterion: make() == make_oracle() on the whole 45-def gallery",
             oracle.analysis_of_def == words);
    pr_draft_t staged = pr_draft_t::make_copy_targets(forest, g.seeds);
    const uintlen_t sweep = staged.update_operations();
    pr_draft_t staged_o = pr_draft_t::make_copy_targets(forest, g.seeds);
    const uintlen_t oc = staged_o.update_operation_oracle();
    log.fact("the sweep prices ZERO changes and agrees with the oracle",
             sweep == 0 && oc == 0);
    log.fact("the death chains are clean: 45 nodes , 19 chain edges + 28"
             " twin edges = 47",
             forest.is_graph() && forest.edge_count() == 47 &&
                 forest.node_count() == 45);
  }
  {
    bool sums = true, twins_word = true;
    for (uintlen_t n = 4; n <= pr_N_v; n += 2) {
      const auto &row = g.rows[size_t(g.twin_of[n])];
      sums = sums && row[0] + row[1] == n && pr_is_prime(row[0]) &&
             pr_is_prime(row[1]);
      const pr_def_t &w = words[size_t(g.twin_of[n])];
      twins_word = twins_word && w.op() == pr_op_t::args_only_added_op &&
                   w.target() ==
                       ((n == 4 || n == 6) ? row[0] : pr_def_t::invalid_target);
    }
    log.fact("14 Goldbach twin stalls : every even 4..30 splits as p + (n-p)"
             " with both halves prime",
             g.twins == 14 && sums);
    log.fact("the twins of 4 ( 2+2 ) and 6 ( 3+3 ) lean on ONE atom twice ;"
             " the other 12 lean on TWO atoms -- no single root",
             twins_word);
    log.fact(
        "THE DUALITY: 10 reads { mult , t=5 } ( 10 = 2*5 ) at the sieve"
        " stall and { added , t=none } ( 10 = 3+7 ) at the twin stall"
        " -- the bazaar has no single truth",
        words[10].op() == pr_op_t::args_mult_by_consts_op &&
            words[10].target() == 5 &&
            words[size_t(g.twin_of[10])].op() == pr_op_t::args_only_added_op &&
            words[size_t(g.twin_of[10])].target() == pr_def_t::invalid_target);
  }
  {
    bool waves = true;
    for (uintlen_t n = 2; n <= pr_N_v; ++n)
      waves = waves && g.level[n] == pr_omega(n);
    log.fact("the BFS echo waves over the death forest count Omega(n)"
             " exactly ( primes wave 1 )",
             waves && g.max_level == 4);
    uintlen_t c1 = 0, c2 = 0, c3 = 0, c4 = 0;
    for (uintlen_t n = 2; n <= pr_N_v; ++n) {
      c1 += g.level[n] == 1;
      c2 += g.level[n] == 2;
      c3 += g.level[n] == 3;
      c4 += g.level[n] == 4;
    }
    log.fact("the waves hold 10 / 10 / 7 / 2 seats ( the wall by prime"
             " multiplicity )",
             c1 == 10 && c2 == 10 && c3 == 7 && c4 == 2);
  }
  {
    uintlen_t checks = 0, fails = 0;
    uint64_t state = 0xb1d2e3f45a6b7c8dull;
    for (uintlen_t round = 0; round < 90; ++round) {
      const uintlen_t N = 20 + uintlen_t(wb_lcg(state) % 71);
      pr_gallery_t gg =
          pr_make_gallery(N, [](uintlen_t, uintlen_t) noexcept {});
      const auto forest = make_basic_forest<version_t{}>(gg.rows);
      ++checks;
      if (pr_draft_t::make_oracle(forest, gg.seeds).analysis_of_def !=
          gg.draft.analysis_of_def)
        ++fails;
      bool ledger = true, twin_ok = true;
      for (uintlen_t n = 2; n <= N; ++n) {
        if (gg.spf[n] == n) {
          ledger = ledger && gg.draft.analysis_of_def[n].is_impure();
          continue;
        }
        const pr_def_t &w = gg.draft.analysis_of_def[n];
        ledger = ledger && w.op() == pr_op_t::args_mult_by_consts_op &&
                 w.target() == n / gg.spf[n] && n == gg.spf[n] * w.target();
      }
      for (uintlen_t n = 4; n <= N; n += 2) {
        const auto &row = gg.rows[size_t(gg.twin_of[n])];
        twin_ok = twin_ok && row[0] + row[1] == n && pr_is_prime(row[0]) &&
                  pr_is_prime(row[1]) &&
                  gg.draft.analysis_of_def[size_t(gg.twin_of[n])].op() ==
                      pr_op_t::args_only_added_op;
      }
      ++checks;
      if (!ledger)
        ++fails;
      ++checks;
      if (!twin_ok)
        ++fails;
    }
    // the Goldbach brute ( independent trial division )
    for (uintlen_t round = 0; round < 60; ++round) {
      const uintlen_t n = 4 + 2 * uintlen_t(wb_lcg(state) % 1999);
      bool found = false;
      for (uintlen_t p = 2; p <= n / 2 && !found; ++p)
        found = pr_is_prime(p) && pr_is_prime(n - p);
      ++checks;
      if (!found)
        ++fails;
    }
    std::printf("primery self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  {
    std::string frame{};
    bool frames_ok = true;
    for (uintlen_t f = 0; f < wb_frames_v; ++f) {
      tui_primery_frame(f, frame);
      frames_ok = frames_ok && wb_frame_ok(frame);
    }
    log.fact("all 12 TUI frames render 24 rows x 80 cols", frames_ok);
  }
  return log.finish() ? 0 : 1;
}

inline void tui_primery_frame(uintlen_t idx, std::string &out) {
  pr_gallery_t g = pr_gallery();
  pr_calc_levels(g);
  const auto &words = g.draft.analysis_of_def;
  std::vector<std::string> lines{};
  lines.push_back("#=======================================#"
                  "======================================#");
  lines.push_back(
      std::string(" PRIMERY -- the prime-sieve shooting gallery  [ frame ") +
      wb_num(idx) + " / 12 ]");
  lines.push_back("#=======================================#"
                  "======================================#");
  const auto wall = [&](uintlen_t stage) {
    // stage 0 : intact ; 1 : after shooter 2 ; 2 : + shooter 3 ; 3 : + 5
    uintlen_t row_no = 0;
    std::string r{};
    for (uintlen_t n = 2; n <= pr_N_v; ++n) {
      const bool prime = g.spf[n] == n;
      const bool struck = !prime && ((stage >= 1 && g.spf[n] == 2) ||
                                     (stage >= 2 && g.spf[n] == 3) ||
                                     (stage >= 3 && g.spf[n] >= 5));
      std::string cell = "  ";
      if (prime)
        cell = wb_num(n) + " ";
      else if (struck)
        cell = std::string("x") + (n < 10 ? " " : "");
      else
        cell = wb_num(n) + " ";
      while (cell.size() < 4)
        cell += ' ';
      r += cell;
      if (++row_no % 7 == 0) {
        lines.push_back(r);
        r = "";
      }
    }
    if (!r.empty())
      lines.push_back(r);
  };
  if (idx == 0) {
    lines.push_back(" the wall stands intact ( 2..30 ):");
    wall(0);
    lines.push_back("");
    lines.push_back(" three shooters wait : 2 , 3 , 5 ( p*p <= 30 ) .");
    lines.push_back(" every composite falls to its SMALLEST prime .");
    lines.push_back(" the death chains n -> n/spf(n) root at the atoms .");
    lines.push_back(" the lattice reads the ledger -- see frame 5 .");
  } else if (idx <= 3) {
    const char *who[] = {"", "shooter 2 fires ( 14 shots )",
                         "shooter 3 fires ( 8 shots )",
                         "shooter 5 fires ( 2 shots )"};
    lines.push_back(std::string(" ") + who[idx] + " :");
    wall(idx);
    lines.push_back("");
    lines.push_back(idx == 3
                        ? " the survivors are the ten primes ."
                        : " the evens fall first , then the 3-multiples ...");
    if (idx == 3)
      lines.push_back(" 2 3 5 7 11 13 17 19 23 29 -- all impure atoms .");
  } else if (idx == 4) {
    lines.push_back(" the death chains ( n -> n / spf(n) ) :");
    const uintlen_t show[]{30, 28, 27, 24, 20, 18, 16, 12, 10, 8};
    for (uintlen_t n : show) {
      std::string r = "  " + wb_num(n);
      uintlen_t x = n;
      while (g.spf[x] != x) {
        x = x / g.spf[x];
        r += " -> " + wb_num(x);
      }
      lines.push_back(r.substr(0, 78));
    }
    lines.push_back(" every chain roots at a prime ; no chain loops .");
  } else if (idx == 5) {
    lines.push_back(" THE LEDGER -- the lattice reads factorizations :");
    lines.push_back("  n     word   target    n == spf * target");
    const uintlen_t show[]{4, 6, 9, 10, 15, 16, 21, 25, 27, 30};
    for (uintlen_t n : show) {
      std::string r = "  " + wb_num(n);
      while (r.size() < 6)
        r += ' ';
      r += "mult    ";
      r += wb_num(words[n].target()) + "        ";
      r += (n == g.spf[n] * words[n].target()) ? "YES" : "NO";
      lines.push_back(r);
    }
    lines.push_back(" every composite : mult-by-consts in its cofactor .");
  } else if (idx == 6) {
    lines.push_back(" the Goldbach twin stalls ( the even wall ):");
    for (uintlen_t n = 4; n <= pr_N_v; n += 2) {
      const auto &row = g.rows[size_t(g.twin_of[n])];
      std::string r =
          "  " + wb_num(n) + " = " + wb_num(row[0]) + " + " + wb_num(row[1]);
      while (r.size() < 24)
        r += ' ';
      r += "word added t=" +
           (words[size_t(g.twin_of[n])].target() == pr_def_t::invalid_target
                ? std::string("none")
                : wb_num(words[size_t(g.twin_of[n])].target()));
      lines.push_back(r);
    }
    lines.push_back(" 4 ( 2+2 ) and 6 ( 3+3 ) lean on one atom twice .");
  } else if (idx == 7) {
    lines.push_back(" THE DUALITY -- one number , two stalls :");
    lines.push_back("  at the sieve stall :  10 = 2 * 5");
    lines.push_back("   word : { mult , t = 5 }");
    lines.push_back("  at the twin stall  :  10 = 3 + 7");
    lines.push_back("   word : { added , t = none }");
    lines.push_back("");
    lines.push_back(" both are true ; the lattice certifies both ;");
    lines.push_back(" the bazaar has no single truth for a number .");
    lines.push_back(" the atoms alone stay impure -- unpriceable .");
  } else if (idx == 8) {
    lines.push_back(" the BFS echo waves ( over the users forest ) :");
    lines.push_back("  wave 1 : the 10 primes ( the atoms )");
    lines.push_back("  wave 2 : 10 composites with Omega = 2");
    lines.push_back("  wave 3 : 7 composites with Omega = 3");
    lines.push_back("  wave 4 : 2 composites with Omega = 4 ( 16 , 24 )");
    lines.push_back("");
    lines.push_back(" the wave number of n IS Omega(n) -- the depth");
    lines.push_back(" of the shot is the prime multiplicity .");
  } else if (idx == 9) {
    lines.push_back(" the certificate :");
    lines.push_back("   make() == make_oracle()  : the 45-def gallery YES");
    lines.push_back("   sweep changes == oracle changes : 0 == 0");
    lines.push_back("   the ledger : n == spf(n) * target , all 19");
    lines.push_back("   the twins : p + (n-p) == n , all 14 evens");
    lines.push_back("   the waves : level(n) == Omega(n) , all 29");
    lines.push_back("   CSR : 45 nodes , 47 edges , clean graph");
  } else if (idx == 10) {
    lines.push_back(" the self-fuzz alley ( LCG galleries ):");
    lines.push_back("   90 rounds of walls up to 90 :");
    lines.push_back("     the criterion make == oracle ,");
    lines.push_back("     the ledger ( mult , target = cofactor ) ,");
    lines.push_back("     the primes impure , the twins added .");
    lines.push_back("   60 rounds of the Goldbach brute : random evens");
    lines.push_back("     below 4002 -- every one splits p + q .");
    lines.push_back(" fails on the last run : 0 .");
  } else {
    lines.push_back(" PRIMERY -- curtain .");
    lines.push_back(" the gallery 's absurd law :");
    lines.push_back("   the lattice word of a composite IS its");
    lines.push_back("   smallest-prime split ; the same number at");
    lines.push_back("   the twin stall is an orphan sum over two");
    lines.push_back("   atoms -- and the bazaar lets both stand .");
    lines.push_back("");
    lines.push_back(" surfaces: ssa_linear_analysis ( the star ) + csr +");
    lines.push_back(" search_breadth_first ( the echo waves ) .");
    lines.push_back(" THE ABSURD ARITHMETIC BAZAAR closes for the night .");
  }
  wb_render(out, lines);
}
} // namespace primery_ns
using primery_ns::run_primery;
using primery_ns::tui_primery_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_wonder_comp_agent_b_usage_primery(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_primery();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_agent_b_primery_FILE_
