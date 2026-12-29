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
// usage_agent_a.hpp -- THE CLASSICAL PIPELINE lane ( the oc_a seat , the
// optimizing-compiler competition ) . the lane 's three incarnations died of
// the context window ( the design notes live at the seat 's context.md ) ,
// so the fleet landed lean per the 64dcd9e direct-authoring precedent : the
// pipeline rides the parent 's optz engine ( the linear-analysis sweep IS the
// copyprop + the const fold + the algebraic peephole + the DCE + the rebuilt
// optimized program + the differential ) + THE LANE 'S OWN CROSS-GATE -- the
// library 's ssa_live.hpp calculate_live_defs kernel checked against a
// hand-rolled BFS closure on every program : the kernel live set must equal
// the reference mark-sweep EXACTLY ( the roots = the print sites + the cond
// sites + EVERY input def -- the consumption-order discipline ) . the gate :
// run_agent_a_comp_test ( ) 0 on pass ( the seven-seat fleet + the
// differential + the cross-gate + the pinned forms ) .
#ifndef MJZ_SRC_GRAPH_TEST_GRAPH_USERS_opt_comp_agent_a_FILE_
#define MJZ_SRC_GRAPH_TEST_GRAPH_USERS_opt_comp_agent_a_FILE_
#include "../../../minijz_compiler.hpp"
#include "../../../optz_compiler.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns {

// ---------------------------------------------------- the library cross-gate
// THE CLASSICAL PIPELINE 's own seat : ssa_live.hpp 's calculate_live_defs
// ( the iterated-dominance-frontier closure face ) is the library kernel the
// pipeline ANSWERS TO -- its live set must equal a plain BFS closure over
// the same roots + the same rows , every program , every draw .
struct agent_a_gate_t {
  uintlen_t facts{};   // the programs cross-gated
  uintlen_t agrees{};  // the exact-agreement count
  uintlen_t live_of{}; // the last live count
};

inline bool agent_a_cross_gate(const compiled_t &c, const optz_t &o,
                               agent_a_gate_t &g) noexcept {
  (void)o; // the gate reads the def graph alone ( the post-pass state )
  const def_graph_t &dg = c.dg;
  std::vector<uintlen_t> roots{};
  for (const def_graph_t::site_t &s : dg.sites)
    roots.push_back(s.def);
  for (const def_graph_t::site_t &s : dg.cond_sites)
    roots.push_back(s.def);
  for (uintlen_t d{}; d < dg.defs.size(); ++d)
    if (def_rec_t::ev_input == dg.defs[d].eval)
      roots.push_back(d);
  // the library 's own closure face
  const auto forest = make_basic_forest<version_v>(dg.rows);
  const std::vector<uintlen_t> lib_live = calculate_live_defs<version_v>(
      forest, std::span<const uintlen_t>(roots.data(), roots.size()));
  // the reference : the plain BFS over the same rows + roots
  std::vector<uint8_t> mark(dg.defs.size(), 0);
  std::vector<uintlen_t> stack = roots;
  for (uintlen_t r : roots)
    mark[r] = 1;
  for (uintlen_t i{}; i < stack.size(); ++i)
    for (uintlen_t a : dg.rows[stack[i]])
      if (!mark[a]) {
        mark[a] = 1;
        stack.push_back(a);
      }
  uintlen_t ref_count{};
  for (uint8_t m : mark)
    ref_count += uintlen_t(!!m);
  g.facts++;
  g.live_of = ref_count;
  if (lib_live.size() != ref_count) {
    printf("FAIL the cross-gate : the library %u != the reference %u\n",
           (unsigned)lib_live.size(), (unsigned)ref_count);
    return false;
  }
  for (uintlen_t d : lib_live)
    if (!mark[d]) {
      printf("FAIL the cross-gate : the library 's live d%u not marked\n",
             (unsigned)d);
      return false;
    }
  g.agrees++;
  return true;
}

// ------------------------------------------------------------- the test face

inline int run_agent_a_comp_test() noexcept {
  struct demo_t {
    std::string_view src;
    const char *name;
  };
  const demo_t demos[] = {
      {"y = 3;\nz = y*2;\nw = z+1;\nprint(w);\n", "the const cascade seat"},
      {"x = input();\nprint(x + 0);\nprint(0 * x);\nprint(x - x);\nprint(1 "
       "* x);\nprint(x / 1);\n",
       "the algebraic identities seat"},
      {"x = input();\ny = x;\nz = y;\nprint(z);\n", "the copy chain seat"},
      {"x = input();\nc = input();\nif (c) { y = x; } else { y = x; "
       "}\nprint(y);\n",
       "the trivial-phi join seat"},
      {"x = input();\ny = input();\nz = x + y;\nprint(x);\n",
       "the dead input seat"},
      {"x = input();\ns = 0;\ni = 0;\nwhile (i < x) { s = s + i; i = i + 1; "
       "}\nprint(s);\n",
       "the loop seat"},
      {"x = input();\ny = x*2 + 3;\nq = 4*5;\nprint(y);\nprint(q);\n",
       "the mixed seat"},
  };
  const std::vector<int64_t> sample_pool{0, 1, -1, 3, 7, -5};
  std::vector<std::vector<int64_t>> samples{};
  for (int64_t v : sample_pool)
    samples.push_back({v, -v});
  uintlen_t failures = 0;
  agent_a_gate_t gate{};
  for (const demo_t &demo : demos) {
    compiled_t c = compile(demo.src);
    if (!c.ok) {
      printf("FAIL %s : the compile\n", demo.name);
      ++failures;
      continue;
    }
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    std::string why{};
    const bool cross = agent_a_cross_gate(c, o, gate);
    if (!cross || !optz_differential(c, opt, samples, why)) {
      printf("FAIL %s : %s\n", demo.name, cross ? why.c_str() : "the gate");
      ++failures;
    } else {
      printf("PASS %s ( %u defs -> %u live , the library cross-gate %u/%u "
             ")\n",
             demo.name, (unsigned)o.st.defs, (unsigned)o.st.live,
             (unsigned)gate.agrees, (unsigned)gate.facts);
    }
  }
  // the pinned forms ( the classical pipeline 's exact answers )
  {
    compiled_t c = compile(demos[0].src);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const bool pass = 1 == opt.blocks[0].ops.size() &&
                      op_print == opt.blocks[0].ops[0].kind &&
                      ex_num == opt.blocks[0].ops[0].rhs.kind &&
                      7 == opt.blocks[0].ops[0].rhs.num;
    printf("%s the pinned cascade : print ( 7 )\n", pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demos[1].src);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const bool pass = 5 == o.st.algebraic &&
                      ex_var == opt.blocks[0].ops[1].rhs.kind &&
                      ex_num == opt.blocks[0].ops[2].rhs.kind &&
                      0 == opt.blocks[0].ops[2].rhs.num;
    printf("%s the pinned identities : +0/*0/-self collapsed\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demos[2].src);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    const bool pass = o.st.copies >= 2 && o.st.dead_assigns == 3 &&
                      2 == opt.blocks[0].ops.size();
    printf("%s the pinned copy chain : t = input ( ) ; print ( t )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  {
    compiled_t c = compile(demos[4].src);
    optz_t o = optimize(c);
    const program_t opt = o.build_optimized();
    uintlen_t assigns = 0;
    for (const op_t &op : opt.blocks[0].ops)
      assigns += uintlen_t(op_assign == op.kind);
    const bool pass = o.st.dead_assigns == 3 && assigns == 2 &&
                      ex_var == opt.blocks[0].ops.back().rhs.kind;
    printf("%s the pinned dead input : the consumption stays\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
  }
  printf("the cross-gate : %u programs , %u exact agreements\n",
         (unsigned)gate.facts, (unsigned)gate.agrees);
  failures += uintlen_t(gate.facts != gate.agrees);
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
inline int run_test_graph_users_opt_comp_agent_a_usage_agent_a(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return minijz_ns::run_agent_a_comp_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_GRAPH_USERS_opt_comp_agent_a_FILE_
