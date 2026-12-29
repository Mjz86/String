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
// monster_fuzz.hpp -- THE FUZZ FACE ( the oc_c seat 's crown ) : the
// adversarial program generator x the differential . every draw assembles
// chunks out of THE TRAP CATALOG -- the dead inputs ( the consumption
// order still matters ) , the bounded loop-carried phis ( the per-iteration
// input consumption included ) , the equal-arms joins ( phi ( a , a ) ) ,
// the unequal-arms joins ( the surviving splits ) , the deep const
// cascades , the div / mod guards ( the 0 and the 1 divisors , x / x , x %
// x , 0 / x ) , the uninit reads ( the never-assigned ghosts ) , the
// same-arg comparisons , the copy chains , the neg chains , the random
// pure trees -- and the draw 's FIRST chunk rides a rotating schedule (
// draw % families ) so every family is hit in force , deterministically .
// the gate : the optimized program INTERPRETS to the original 's own
// output ( every print site 's count + value + ordinal ) + the input
// CURSOR equality ( the consumption order ) , over 6 samples per draw --
// the all-zeros / all-ones / all-negatives / 3 random draws over the edge
// pool { 0 , 1 , -1 , 2 , -2 , 7 , -7 , 1000000 , -1000000 , 3 , -3 } .
// the loop trips r const-bounded ( 1..5 ) : the interpreter 's own
// 100000-step cliff is a semantic hazard a fair differential never rides .
// the exact check counts r ledgered + printed .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_opt_comp_agent_c_monster_fuzz_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_opt_comp_agent_c_monster_fuzz_FILE_
#include "monster_compiler.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns {

// ------------------------------------------------- the adversarial catalog

enum monster_trap_e : uint8_t {
  mt_dead_input,   // the dead input ( ) whose consumption still counts
  mt_loop_carried, // the bounded loop + the carried phis
  mt_join_equal,   // phi ( a , a ) -- the trivial join
  mt_join_unequal, // the split arms -- the phi survives
  mt_cascade,      // the deep const cascade
  mt_divmod,       // the div / mod guards ( 0 , 1 , x , x )
  mt_uninit,       // the reads-before-defs ( the ghosts )
  mt_cmp_self,     // the same-arg comparisons
  mt_copy_chain,   // the alias chains
  mt_neg_chain,    // the unary neg cascade
  mt_mixed_tree,   // the random pure trees
  mt_trap_count,
};

inline const char *monster_trap_name(uintlen_t t) noexcept {
  switch (t) {
  case mt_dead_input:
    return "dead inputs";
  case mt_loop_carried:
    return "loop-carried phis";
  case mt_join_equal:
    return "equal-arm joins";
  case mt_join_unequal:
    return "unequal-arm joins";
  case mt_cascade:
    return "const cascades";
  case mt_divmod:
    return "div / mod guards";
  case mt_uninit:
    return "uninit reads";
  case mt_cmp_self:
    return "same-arg cmps";
  case mt_copy_chain:
    return "copy chains";
  case mt_neg_chain:
    return "neg chains";
  default:
    return "mixed trees";
  }
}

inline int run_agent_c_fuzz(uintlen_t draws, uint64_t seed,
                            monster_fuzz_report_t *rep) noexcept {
  uint64_t lcg = seed;
  const auto next_u = [&]() noexcept {
    lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
    return lcg >> 33;
  };
  const auto pick = [&](uint64_t n) noexcept {
    return uintlen_t(next_u() % n);
  };
  const std::vector<std::string> vars{"a", "b", "c", "d", "e", "f"};
  // the ghosts : NEVER assigned in any draw -- every read is a
  // read-before-def ( the uninit word , the honest 0 )
  const std::vector<std::string> ghosts{"u", "w", "g", "k"};
  const std::vector<int64_t> small_consts{0, 1, 2, 3, 5, 7, -1, -2, -3, 10};
  const std::vector<int64_t> div_pool{0, 1, 2, 3, 7, -1, -3};
  const std::vector<int64_t> edges{0,  1,       -1,       2, -2, 7,
                                   -7, 1000000, -1000000, 3, -3};
  uintlen_t failures = 0;
  monster_ledger_t ledger{};
  uintlen_t trap_hits[mt_trap_count]{};
  // the fuzz 's own measured wins
  uintlen_t defs_total{}, live_total{}, ops_before_total{}, ops_after_total{},
      dead_assigns_total{}, folds_total{}, copies_total{}, algebraic_total{},
      phis_total{}, cse_total{}, rounds_total{}, sweeps_total{};
  for (uintlen_t draw{}; draw < draws; ++draw) {
    std::string src{};
    uintlen_t inputs_total = 0;
    const auto var = [&]() noexcept -> const std::string & {
      return vars[pick(vars.size())];
    };
    const auto ghost = [&]() noexcept -> const std::string & {
      return ghosts[pick(ghosts.size())];
    };
    const auto num = [&]() noexcept -> std::string {
      return std::to_string(small_consts[pick(small_consts.size())]);
    };
    const auto dvs = [&]() noexcept -> std::string {
      return std::to_string(div_pool[pick(div_pool.size())]);
    };
    // the mixed pure tree : the vars / the consts / the rare input ( )
    // leaves , the + - * / % ops , the comparisons , the unary neg
    const auto gen_tree = [&](auto &&tself,
                              uintlen_t depth) noexcept -> std::string {
      if (!depth || pick(4) < 2) {
        switch (pick(9)) {
        case 0:
        case 1:
        case 2:
          return var();
        case 3:
          ++inputs_total;
          return "input()";
        default:
          return num();
        }
      }
      switch (pick(9)) {
      case 0:
        return "( " + tself(tself, depth - 1) + " + " +
               tself(tself, depth - 1) + " )";
      case 1:
        return "( " + tself(tself, depth - 1) + " - " +
               tself(tself, depth - 1) + " )";
      case 2:
        return "( " + tself(tself, depth - 1) + " * " +
               tself(tself, depth - 1) + " )";
      case 3:
        return "( " + tself(tself, depth - 1) + " / " + dvs() + " )";
      case 4:
        return "( " + tself(tself, depth - 1) + " % " + dvs() + " )";
      case 5:
        return "( - ( " + tself(tself, depth - 1) + " ) )";
      case 6:
        return "( " + tself(tself, depth - 1) + " < " +
               tself(tself, depth - 1) + " )";
      case 7:
        return "( " + tself(tself, depth - 1) +
               " == " + tself(tself, depth - 1) + " )";
      default:
        return "( " + tself(tself, depth - 1) +
               " != " + tself(tself, depth - 1) + " )";
      }
    };
    // the chunk assembly : the draw 's rotating family rides FIRST (
    // every family in force ) , the rest r random
    const uintlen_t chunks = 3 + pick(5);
    for (uintlen_t ch{}; ch <= chunks; ++ch) {
      const uintlen_t trap = ch ? pick(mt_trap_count) : (draw % mt_trap_count);
      ++trap_hits[trap];
      const std::string &v = var();
      const std::string &x = var();
      switch (trap) {
      case mt_dead_input: {
        src += v + " = input();\n";
        ++inputs_total;
        if (pick(2))
          src += var() + " = " + v + " + 0;\n"; // the dead use
        break;
      }
      case mt_loop_carried: {
        const uintlen_t bound = 1 + pick(4);
        src += "s = 0;\ni = 0;\n";
        if (pick(2)) {
          src += "t = input();\n";
          ++inputs_total;
        }
        src += "while (i < " + std::to_string(bound) +
               ") { s = s + i; i = i + 1; ";
        if (pick(2)) { // the per-iteration consumption ( the carried phi )
          src += "s = s + input(); ";
          ++inputs_total;
        }
        if (pick(3))
          src += "print(s); ";
        src += "}\n";
        if (pick(2))
          src += "print(s);\n";
        break;
      }
      case mt_join_equal: {
        src += x + " = input();\nc = input();\n";
        inputs_total += 2;
        // the equal bodies : the bare copy ( the alias join ) or the
        // shared arithmetic ( the cse join -- the arms ' writes all die ,
        // the use inlines the ONE surviving body ) or the per-arm input
        // ( the phi survives , the carriers ride the temps )
        std::string body = x;
        switch (pick(4)) {
        case 1:
          body = x + " + " + num();
          break;
        case 2:
          body = x + " * " + num();
          break;
        case 3:
          body = "input()";
          ++inputs_total;
          break;
        default:
          break;
        }
        src += "if (c) { " + v + " = " + body + "; } else { " + v + " = " +
               body + "; }\n";
        if (pick(2))
          src += "print(" + v + ");\n";
        break;
      }
      case mt_join_unequal: {
        src += "if (" + x + ") { " + v + " = " + x + " + 1; } else { " + v +
               " = " + x + " - 2; }\n";
        if (pick(3))
          src += "print(" + v + ");\n";
        break;
      }
      case mt_cascade: {
        src += v + " = " + num() + ";\n";
        const uintlen_t steps = 3 + pick(5);
        for (uintlen_t st{}; st < steps; ++st) {
          switch (pick(5)) {
          case 0:
            src += v + " = " + v + " + " + num() + ";\n";
            break;
          case 1:
            src += v + " = " + v + " - " + num() + ";\n";
            break;
          case 2:
            src += v + " = " + v + " * " + num() + ";\n";
            break;
          case 3:
            src += v + " = " + v + " / " + dvs() + ";\n";
            break;
          default:
            src += v + " = " + v + " % " + dvs() + ";\n";
            break;
          }
        }
        if (pick(2))
          src += "print(" + v + ");\n";
        break;
      }
      case mt_divmod: {
        switch (pick(8)) {
        case 0:
          src += v + " = " + x + " / " + dvs() + ";\n";
          break;
        case 1:
          src += v + " = " + x + " % " + dvs() + ";\n";
          break;
        case 2: // THE TRAP : x / x is never 1 ( the x = 0 guard )
          src += v + " = " + x + " / " + x + ";\n";
          break;
        case 3:
          src += v + " = " + x + " % " + x + ";\n";
          break;
        case 4:
          src += v + " = 0 / " + x + ";\n";
          break;
        case 5:
          src += v + " = 0 % " + x + ";\n";
          break;
        case 6:
          src +=
              v + " = ( " + x + " / " + x + " ) + ( " + x + " % " + x + " );\n";
          break;
        default:
          src += v + " = " + x + " % 1;\n";
          break;
        }
        if (pick(2))
          src += "print(" + v + ");\n";
        break;
      }
      case mt_uninit: {
        src += "print(" + ghost() + ");\n";
        if (pick(2))
          src += "print(" + ghost() + " + " + num() + ");\n";
        break;
      }
      case mt_cmp_self: {
        const char *ops[] = {"<", "<=", "==", "!=", ">=", ">"};
        const char *op = ops[pick(6)];
        src += v + " = ( " + x + " " + op + " " + x + " );\n";
        if (pick(2))
          src += "print(( " + x + " == " + x + " ) + ( " + x + " < " + x +
                 " ));\n";
        break;
      }
      case mt_copy_chain: {
        const std::string &from = var();
        const std::string &l1 = var();
        const std::string &l2 = var();
        const std::string &l3 = var();
        src += l1 + " = " + from + ";\n";
        src += l2 + " = " + l1 + ";\n";
        src += l3 + " = " + l2 + ";\n";
        if (pick(2))
          src += "print(" + l3 + ");\n";
        break;
      }
      case mt_neg_chain: {
        const uintlen_t negs = 2 + pick(4);
        std::string e = x;
        for (uintlen_t n_i{}; n_i < negs; ++n_i)
          e = "- ( " + e + " )";
        src += v + " = " + e + ";\n";
        if (pick(2))
          src += "print(" + v + ");\n";
        break;
      }
      default: { // mt_mixed_tree
        const std::string e = gen_tree(gen_tree, 2 + pick(3));
        switch (pick(3)) {
        case 0:
          src += v + " = " + e + ";\n";
          break;
        case 1:
          src += "print(" + e + ");\n";
          break;
        default:
          src += "if (" + e + ") { " + v + " = " + num() + "; }\n";
          break;
        }
        break;
      }
      }
    }
    if (!inputs_total)
      src += "a = input();\n";        // at least one impure root per draw
    src += "print(" + var() + ");\n"; // the guaranteed witness
    const compiled_t c = compile(src);
    if (!c.ok) {
      // the generator 's grammar is total : a parse fail is a bug of MY
      // seat , never the language 's
      printf("FAIL the draw %u : the compile ( a generator bug )\n",
             (unsigned)draw);
      printf("---- the draw 's source ----\n%s-----------------------------"
             "---\n",
             src.c_str());
      ++failures;
      continue;
    }
    monster_t m = monster_optimize(c);
    const program_t opt = m.emit_optimized();
    defs_total += m.st.defs;
    live_total += m.st.live;
    ops_before_total += m.st.ops_before;
    ops_after_total += m.st.ops_after;
    dead_assigns_total += m.st.dead_assigns;
    folds_total += m.st.folds;
    copies_total += m.st.copies;
    algebraic_total += m.st.algebraic;
    phis_total += m.st.trivial_phis;
    cse_total += m.st.cse_hits;
    rounds_total += m.st.rounds;
    sweeps_total += m.st.sweeps;
    // the samples : the all-zeros / all-ones / all-negatives + 3 random
    // draws over the edge pool
    const uintlen_t k = c.dg.input_count;
    std::vector<std::vector<int64_t>> samples{};
    samples.push_back(std::vector<int64_t>(k, 0));
    samples.push_back(std::vector<int64_t>(k, 1));
    samples.push_back(std::vector<int64_t>(k, -1));
    for (uintlen_t r_i{}; r_i < 3; ++r_i) {
      std::vector<int64_t> smp(k);
      for (uintlen_t i{}; i < k; ++i)
        smp[i] = edges[pick(edges.size())];
      samples.push_back(std::move(smp));
    }
    std::string why{};
    if (!monster_differential(c, opt, samples, why, &ledger)) {
      printf("FAIL the draw %u ( seed %#llx ) : %s\n", (unsigned)draw,
             (unsigned long long)seed, why.c_str());
      printf("---- the draw 's source ----\n%s-----------------------------"
             "---\n",
             src.c_str());
      printf("---- the samples ----\n");
      for (const std::vector<int64_t> &smp : samples) {
        for (int64_t v : smp)
          printf("%lld ", (long long)v);
        printf("\n");
      }
      ++failures;
    }
  }
  printf("== the fuzz face : %u draws ( seed %#llx ) , %u failures ==\n",
         (unsigned)draws, (unsigned long long)seed, (unsigned)failures);
  printf("== the checks : %u sample runs , %u count checks , %u site checks "
         ", %u cursor checks ==\n",
         (unsigned)ledger.sample_runs, (unsigned)ledger.count_checks,
         (unsigned)ledger.site_checks, (unsigned)ledger.cursor_checks);
  printf("== the trap catalog :");
  for (uintlen_t t{}; t < mt_trap_count; ++t)
    printf(" %s x%u", monster_trap_name(t), (unsigned)trap_hits[t]);
  printf(" ==\n");
  printf("== the fuzz 's measured wins : %u defs -> %u live , %u ops -> %u ops "
         ", %u dead assigns ; %u folds , %u copies , %u algebraic , %u phi "
         "joins , %u cse over %u rounds ==\n",
         (unsigned)defs_total, (unsigned)live_total, (unsigned)ops_before_total,
         (unsigned)ops_after_total, (unsigned)dead_assigns_total,
         (unsigned)folds_total, (unsigned)copies_total,
         (unsigned)algebraic_total, (unsigned)phis_total, (unsigned)cse_total,
         (unsigned)rounds_total);
  if (rep) {
    rep->draws = draws;
    rep->ledger = ledger;
    for (uintlen_t t{}; t < mt_trap_count; ++t)
      rep->trap_hits[t] = trap_hits[t];
    rep->failures = failures;
    rep->defs = defs_total;
    rep->live = live_total;
    rep->ops_before = ops_before_total;
    rep->ops_after = ops_after_total;
    rep->dead_assigns = dead_assigns_total;
    rep->folds = folds_total;
    rep->copies = copies_total;
    rep->algebraic = algebraic_total;
    rep->trivial_phis = phis_total;
    rep->cse_hits = cse_total;
    rep->rounds = rounds_total;
    rep->sweeps = sweeps_total;
  }
  return int(failures);
}

} // namespace mjz::graph_ns::test_ns::minijz_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_opt_comp_agent_c_monster_fuzz(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 , nullptr ) = the entry 's own defaults ( the
  // rounds count + the golden seed + no report sink ) .
  return minijz_ns::run_agent_c_fuzz(0, 0, nullptr);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_opt_comp_agent_c_monster_fuzz_FILE_
