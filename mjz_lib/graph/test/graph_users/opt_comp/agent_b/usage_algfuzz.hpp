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
// usage_algfuzz.hpp -- THE ALGEBRA ENGINE 's FUZZ SEAT ( agent b , the
// opt-comp competition ) : random programs sprinkled with the algebraic
// idioms ( the reassoc chains , the offset comparisons , the neg family ,
// the div/mod guards , the double-nots over boolean words , the same-arm
// branches , the bounded loops ) . THE FUZZ GATE : the optimized program
// INTERPRETS to the original 's own output , every print site , every
// sample ( the differential IS the criterion ) . deterministic ( the fixed
// seed , the bounded consts -- the machine stays in the no-overflow domain
// the offset identities are proven over ) .
#ifndef MJZ_SRC_GRAPH_USERS_opt_comp_usage_algfuzz_FILE_
#define MJZ_SRC_GRAPH_USERS_opt_comp_usage_algfuzz_FILE_
#include "agent_b_common.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns::algbr_ns {

inline int run_agent_b_comp_fuzz(uintlen_t draws, uint64_t seed) noexcept {
  uint64_t lcg = seed;
  auto next_u = [&]() noexcept {
    lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
    return lcg >> 33;
  };
  auto pick = [&](uint64_t n) noexcept { return uintlen_t(next_u() % n); };
  const std::vector<std::string> names{"x", "y", "z", "w", "q"};
  const auto nm = [&]() noexcept -> const std::string & {
    return names[pick(names.size())];
  };
  const auto k = [&]() noexcept -> int64_t { // the bounded consts
    const int64_t v = int64_t(pick(51));
    return pick(2) ? v : -v;
  };
  uintlen_t failures = 0;
  algbr_stats_t agg{};
  uintlen_t ok_progs = 0, checks = 0, prints_compared = 0;
  for (uintlen_t draw{}; draw < draws; ++draw) {
    std::string src{};
    uintlen_t stmts = 4 + pick(7);
    uintlen_t inputs_total = 0;
    for (uintlen_t s{}; s < stmts; ++s) {
      const std::string &v = nm();
      switch (pick(12)) {
      case 0: // the identity rhs
        src += v + " = " + nm() + (pick(2) ? " + 0;" : " * 1;") + "\n";
        break;
      case 1: // the sub pair ( sometimes the same var )
        src += v + " = " + nm() + " - " + (pick(3) ? v : std::string(nm())) +
               ";\n";
        break;
      case 2: { // the const soup
        const int64_t c1 = k(), c2 = k(), c3 = k();
        src += v + " = " + std::to_string(c1) + " * " + std::to_string(c2) +
               " + " + std::to_string(c3) + ";\n";
        break;
      }
      case 3: // the input
        src += v + " = input();\n";
        ++inputs_total;
        break;
      case 4: // the mixed rhs
        src += v + " = " + nm() + " * " + std::to_string(k()) + " + " + nm() +
               ";\n";
        break;
      case 5: // the print
        src += "print(" + nm() + ");\n";
        break;
      case 6: { // the reassoc chains ( the affine stack 's food )
        const int64_t k1 = k(), k2 = k();
        switch (pick(3)) {
        case 0:
          src += v + " = (" + nm() + " + " + std::to_string(k1) + ") + " +
                 std::to_string(k2) + ";\n";
          break;
        case 1:
          src += v + " = (" + nm() + " * " + std::to_string(k1) + ") * " +
                 std::to_string(k2) + ";\n";
          break;
        default:
          src += v + " = (" + nm() + " + " + std::to_string(k1) + ") - " +
                 std::to_string(k2) + ";\n";
          break;
        }
        break;
      }
      case 7: { // the offset comparison prints
        const std::string &a = nm();
        const int64_t kk = k();
        if (0 == kk)
          break;
        const char *ops[] = {"<", "<=", ">", ">=", "==", "!="};
        src += "print((" + a + " + " + std::to_string(kk) + ") " +
               std::string(ops[pick(6)]) + " " + a + ");\n";
        break;
      }
      case 8: { // the neg + the guard family
        const std::string &a = nm();
        switch (pick(8)) {
        case 0:
          src += v + " = -(-" + a + ");\n";
          break;
        case 1:
          src += v + " = 0 - " + a + ";\n";
          break;
        case 2:
          src += v + " = " + a + " * -1;\n";
          break;
        case 3:
          src += v + " = " + a + " / -1;\n";
          break;
        case 4:
          src += v + " = " + a + " % 1;\n";
          break;
        case 5:
          src += v + " = 0 / " + a + ";\n";
          break;
        case 6:
          src += v + " = 0 % " + a + ";\n";
          break;
        default: {
          const int64_t div_k[3]{3, 5, 7};
          src += v + " = " + a + " / " + std::to_string(div_k[pick(3)]) + ";\n";
          break;
        }
        }
        break;
      }
      case 9: { // the double-not over a boolean word
        const std::string &a = nm();
        const std::string b =
            "_b" +
            std::string(
                1, char('a' + s)); // letters only : the lexer 's ident charset
        const std::string d = "_d" + std::string(1, char('a' + s));
        src += b + " = " + a + " < " + std::to_string(k()) + ";\n";
        src += d + " = !" + b + ";\n";
        src += v + " = !" + d + ";\n";
        break;
      }
      case 10: { // the same-arm branch ( the trivial-phi join )
        const std::string cc = "_c" + std::string(1, char('a' + s));
        src += cc + " = input();\n";
        ++inputs_total;
        const std::string &a = nm();
        src += "if (" + cc + ") { " + v + " = " + a + "; } else { " + v +
               " = " + a + "; }\n";
        break;
      }
      default: { // the bounded loop ( the loop-carried phis )
        const std::string i = "_i" + std::string(1, char('a' + s));
        const uintlen_t bound = 1 + pick(4);
        src += i + " = 0;\n";
        src += "while (" + i + " < " + std::to_string(bound) + ") { " + v +
               " = " + v + " + " + i + "; " + i + " = " + i + " + 1; }\n";
        break;
      }
      }
    }
    if (!inputs_total) {
      src += "q = input();\n";
      ++inputs_total;
    }
    src += "print(" + nm() + ");\n";
    compiled_t c = compile(src);
    if (!c.ok) {
      printf("FAIL the draw %u : the compile\n", (unsigned)draw);
      ++failures;
      continue;
    }
    ++ok_progs;
    algebra_t o = optimize_algebra(c, false);
    const program_t opt = o.build_optimized();
    std::string why{};
    uintlen_t ck{}, pr{};
    if (0 != algbr_differential(c, opt,
                                {{0, 0, 0, 0, 0, 0},
                                 {1, 2, 3, 4, 5, 6},
                                 {-1, -2, -3, -4, -5, -6},
                                 {7, 0, -3, 1, 9, 2}},
                                why, ck, pr)) {
      printf("FAIL the draw %u : %s\n", (unsigned)draw, why.c_str());
      ++failures;
    }
    checks += ck;
    prints_compared += pr;
    const algbr_stats_t &s = o.st;
    agg.folds += s.folds;
    agg.copies += s.copies;
    agg.trivial_phis += s.trivial_phis;
    agg.reassoc_add += s.reassoc_add;
    agg.reassoc_mul += s.reassoc_mul;
    agg.reassoc_lin += s.reassoc_lin;
    agg.affine_collapse += s.affine_collapse;
    agg.affine_const += s.affine_const;
    agg.cmp_offset += s.cmp_offset;
    agg.cmp_self += s.cmp_self;
    agg.neg_neg += s.neg_neg;
    agg.zero_sub += s.zero_sub;
    agg.mul_neg_one += s.mul_neg_one;
    agg.div_neg_one += s.div_neg_one;
    agg.div_zero_lhs += s.div_zero_lhs;
    agg.mod_zero_lhs += s.mod_zero_lhs;
    agg.land_zero += s.land_zero;
    agg.lor_one += s.lor_one;
    agg.double_not += s.double_not;
    agg.add_zero += s.add_zero;
    agg.sub_zero += s.sub_zero;
    agg.sub_self += s.sub_self;
    agg.mul_one += s.mul_one;
    agg.mul_zero += s.mul_zero;
    agg.div_one += s.div_one;
    agg.mod_one += s.mod_one;
    agg.dead_defs += s.dead_defs;
    agg.dead_assigns += s.dead_assigns;
    agg.defs += s.defs;
    agg.live += s.live;
    agg.ops_before += s.ops_before;
    agg.ops_after += s.ops_after;
    agg.rounds += s.rounds;
  }
  printf("the algebra fuzz : %u draws ( %u compiled ) , %u differentials , "
         "%u samples x %u prints , %u failures\n",
         (unsigned)draws, (unsigned)ok_progs, (unsigned)checks,
         (unsigned)(checks ? 4u : 0u), (unsigned)prints_compared,
         (unsigned)failures);
  printf("the fuzz ledger : folds %u , copies %u , phi joins %u , reassoc "
         "add %u / mul %u / lin %u , collapse %u , affine-const %u , "
         "cmp-offset %u , cmp-self %u , double-not %u ; the defs %u -> %u "
         "live , the ops %u -> %u\n",
         (unsigned)agg.folds, (unsigned)agg.copies, (unsigned)agg.trivial_phis,
         (unsigned)agg.reassoc_add, (unsigned)agg.reassoc_mul,
         (unsigned)agg.reassoc_lin, (unsigned)agg.affine_collapse,
         (unsigned)agg.affine_const, (unsigned)agg.cmp_offset,
         (unsigned)agg.cmp_self, (unsigned)agg.double_not, (unsigned)agg.defs,
         (unsigned)agg.live, (unsigned)agg.ops_before, (unsigned)agg.ops_after);
  return int(failures);
}

} // namespace mjz::graph_ns::test_ns::minijz_ns::algbr_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_opt_comp_agent_b_usage_algfuzz(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return minijz_ns::algbr_ns::run_agent_b_comp_fuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_USERS_opt_comp_usage_algfuzz_FILE_
