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
// usage_agent_a_fuzz.hpp -- THE CLASSICAL PIPELINE lane 's fuzz seat ( the
// oc_a seat ) : the random programs over the identity rhs patterns + the
// dead vars + the const soups + the inputs + the prints + the if / else +
// the bounded whiles -- the gates : the differential ( the interpreted
// original == the interpreted optimized , every print site , every sample )
// + THE CROSS-GATE ( calculate_live_defs == the reference BFS , every draw
// ) . deterministic ( the LCG seed pins the shapes ) .
#ifndef MJZ_SRC_GRAPH_TEST_GRAPH_USERS_opt_comp_agent_a_fuzz_FILE_
#define MJZ_SRC_GRAPH_TEST_GRAPH_USERS_opt_comp_agent_a_fuzz_FILE_
#include "usage_agent_a.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns {

inline int run_agent_a_comp_fuzz(uintlen_t draws, uint64_t seed) noexcept {
  uint64_t lcg = seed;
  auto next_u = [&]() noexcept {
    lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
    return lcg >> 33;
  };
  auto pick = [&](uint64_t n) noexcept { return uintlen_t(next_u() % n); };
  const std::vector<std::string> names{"x", "y", "z", "w", "q"};
  uintlen_t failures = 0;
  uintlen_t checks = 0;
  agent_a_gate_t gate{};
  for (uintlen_t draw{}; draw < draws; ++draw) {
    std::string src{};
    uintlen_t stmts = 4 + pick(5);
    uintlen_t inputs_total = 0;
    for (uintlen_t s{}; s < stmts; ++s) {
      const std::string &v = names[pick(names.size())];
      switch (pick(8)) {
      case 0: // the identity rhs
        src += v + " = " + names[pick(names.size())] +
               (pick(2) ? " + 0;" : " * 1;") + "\n";
        break;
      case 1: // the dead rhs
        src += v + " = " + names[pick(names.size())] + " - " +
               names[pick(names.size())] + ";\n";
        break;
      case 2: { // the const soup
        const int64_t k = int64_t(pick(20));
        src += v + " = " + std::to_string(k) + " * " +
               std::to_string(1 + pick(5)) + " + " + std::to_string(pick(9)) +
               ";\n";
        break;
      }
      case 3: // the input
        src += v + " = input();\n";
        ++inputs_total;
        break;
      case 4: // the mixed rhs
        src += v + " = " + names[pick(names.size())] + " * " +
               std::to_string(pick(4)) + " + " + names[pick(names.size())] +
               ";\n";
        break;
      case 5: // the print
        src += "print(" + names[pick(names.size())] + ");\n";
        break;
      case 6: // the if / else ( the join shapes )
        src += "if (" + names[pick(names.size())] + " > " +
               std::to_string(pick(5)) + ") { " + v + " = " +
               names[pick(names.size())] + "; } else { " + v + " = " +
               names[pick(names.size())] + "; }\n";
        break;
      default: // the bounded counter while
        src += "w = 0;\n" + v + " = 0;\nwhile (" + v + " < " +
               std::to_string(2 + pick(4)) + ") { " + v + " = " + v +
               " + 1; }\n";
        break;
      }
    }
    if (!inputs_total)
      src += "q = input();\n";
    src += "print(" + names[pick(names.size())] + ");\n";
    compiled_t c = compile(src);
    if (!c.ok) {
      printf("FAIL the draw %u : the compile\n", (unsigned)draw);
      ++failures;
      continue;
    }
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    std::string why{};
    const std::vector<std::vector<int64_t>> samples{
        {0, 0, 0}, {1, 2, 3}, {-1, 5, 2}, {7, 0, -3}};
    const bool diff_ok = optz_differential(c, opt, samples, why);
    checks += uintlen_t(diff_ok);
    if (!diff_ok) {
      printf("FAIL the draw %u : %s\n", (unsigned)draw, why.c_str());
      ++failures;
    }
    if (!agent_a_cross_gate(c, o, gate)) {
      printf("FAIL the draw %u : the cross-gate\n", (unsigned)draw);
      ++failures;
    }
  }
  printf("the fuzz : %u draws , %u differential checks , the cross-gate "
         "%u/%u , %u failures\n",
         (unsigned)draws, (unsigned)checks, (unsigned)gate.agrees,
         (unsigned)gate.facts, (unsigned)failures);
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
inline int
run_test_graph_users_opt_comp_agent_a_usage_agent_a_fuzz(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return minijz_ns::run_agent_a_comp_fuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_GRAPH_USERS_opt_comp_agent_a_fuzz_FILE_
