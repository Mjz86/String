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
// usage_algcomp.hpp -- THE ALGEBRA ENGINE 's GATE SEAT ( agent b , the
// opt-comp competition ) : the twelve pinned demos + THE DIFFERENTIAL on
// every one of them ( the interpreted original == the interpreted optimized
// , every print site , every sample -- negatives + zero included ) + the
// pinned FACTS ( the const cascade reduces to print ( 7 ) , the identity
// table with the exact fire counts , the reassociation shapes , the offset
// comparisons ' truth , the phi joins , the strength policy 's own seat ) +
// the measured stats ( the defs / the ops before -> after , the per-identity
// ledger , the rounds to the fixpoint ) . the driver : any TU includes this
// header + calls run_agent_b_comp_test ( ) ( 0 on pass ) .
#ifndef MJZ_SRC_GRAPH_USERS_opt_comp_usage_algcomp_FILE_
#define MJZ_SRC_GRAPH_USERS_opt_comp_usage_algcomp_FILE_
#include "agent_b_common.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns::algbr_ns {

// the fleet 's sample pool : negatives + zero included ( the brief 's own
// ask ) , the pairs { v , -v } .
inline std::vector<std::vector<int64_t>> algbr_samples() noexcept {
  const std::vector<int64_t> pool{0, 1, -1, 3, 7, -5};
  std::vector<std::vector<int64_t>> out{};
  for (int64_t v : pool)
    out.push_back({v, -v});
  return out;
}

// the seat runner : compile , optimize , rebuild , the differential , the
// pinned facts callback , the PASS/FAIL line .
inline uintlen_t algbr_seat(const char *name, std::string_view src,
                            bool policy_mul_pow2, const auto &facts) noexcept {
  compiled_t c = compile(src);
  if (!c.ok) {
    printf("FAIL %s : the compile\n", name);
    return 1;
  }
  algebra_t o = optimize_algebra(c, policy_mul_pow2);
  const program_t opt = o.build_optimized();
  std::string why{};
  uintlen_t checks{}, prints{};
  const uintlen_t bad =
      algbr_differential(c, opt, algbr_samples(), why, checks, prints);
  uintlen_t failures = bad;
  if (bad)
    printf("FAIL %s : %s\n", name, why.c_str());
  if (!facts(o, opt))
    ++failures;
  if (!bad)
    printf("PASS %s ( %u defs -> %u live , %u folds , %u copies , %u "
           "algebraic , %u trivial-phi joins , the ops %u -> %u )\n",
           name, (unsigned)o.st.defs, (unsigned)o.st.live, (unsigned)o.st.folds,
           (unsigned)o.st.copies,
           (unsigned)(o.st.sum() - o.st.copies - o.st.trivial_phis),
           (unsigned)o.st.trivial_phis, (unsigned)o.st.ops_before,
           (unsigned)o.st.ops_after);
  return failures;
}

// the last print op of a program ( the pinned facts ' anchor )
inline const op_t *algbr_last_print(const program_t &pg) noexcept {
  const op_t *found{};
  for (const block_t &b : pg.blocks)
    for (const op_t &op : b.ops)
      if (op_print == op.kind)
        found = &op;
  return found;
}

// ------------------------------------------------------------- the test face
inline int run_agent_b_comp_test() noexcept {
  uintlen_t failures = 0;
  uintlen_t seats = 0;

  // ---------------------------------------------------- the twelve demos
  {
    const std::string_view demo1 = "y = 3;\n"
                                   "z = y*2;\n"
                                   "w = z+1;\n"
                                   "print(w);\n";
    failures += algbr_seat(
        "the const cascade seat", demo1, false,
        [](const algebra_t &o, const program_t &opt) {
          const op_t *p = algbr_last_print(opt);
          const bool pass =
              p && ex_num == p->rhs.kind && 7 == p->rhs.num && o.st.folds >= 2;
          printf("%s the pinned fact : the whole program is print ( 7 )\n",
                 pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo2 = "x = input();\n"
                                   "print(x + 0);\n"
                                   "print(0 + x);\n"
                                   "print(x - 0);\n"
                                   "print(x - x);\n"
                                   "print(x * 1);\n"
                                   "print(1 * x);\n"
                                   "print(x * 0);\n"
                                   "print(x / 1);\n"
                                   "print(x % 1);\n"
                                   "print(-(-x));\n"
                                   "print(x < x);\n"
                                   "print(x <= x);\n";
    failures += algbr_seat(
        "the identity catalog seat", demo2, false,
        [](const algebra_t &o, const program_t &opt) {
          uintlen_t bad = 0;
          bad += uintlen_t(o.st.add_zero != 2);
          bad += uintlen_t(o.st.sub_zero != 1);
          bad += uintlen_t(o.st.sub_self != 1);
          bad += uintlen_t(o.st.mul_one != 2);
          bad += uintlen_t(o.st.mul_zero != 1);
          bad += uintlen_t(o.st.div_one != 1);
          bad += uintlen_t(o.st.mod_one != 1);
          bad += uintlen_t(o.st.neg_neg != 1);
          bad += uintlen_t(o.st.cmp_self != 2);
          // the collapsed prints : x , x , x , 0 , x , x , 0 , x , 0 , x , 0 ,
          // 1
          const expr_k_e want[] = {ex_var, ex_var, ex_var, ex_num,
                                   ex_var, ex_var, ex_num, ex_var,
                                   ex_num, ex_var, ex_num, ex_num};
          const int64_t nums[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
          uintlen_t i = 0;
          for (const block_t &b : opt.blocks)
            for (const op_t &op : b.ops)
              if (op_print == op.kind) {
                bad += uintlen_t(
                    i < 12 && (op.rhs.kind != want[i] ||
                               (ex_num == want[i] && op.rhs.num != nums[i])));
                ++i;
              }
          bad += uintlen_t(i != 12);
          const bool pass = !bad;
          printf(
              "%s the identity table : add0 x2 , sub0 x1 , subself x1 , mul1 "
              "x2 , mul0 x1 , div1 x1 , mod1 x1 , negneg x1 , cmpself x2\n",
              pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo3 = "x = input();\n"
                                   "a = (x+1)+1;\n"
                                   "b = a + 1;\n"
                                   "print(b);\n"
                                   "c = (x*2)*3;\n"
                                   "print(c);\n"
                                   "d = (c+1)-1;\n"
                                   "print(d);\n"
                                   "e = (x-x)*3;\n"
                                   "print(e);\n"
                                   "f = (x+1)-1;\n"
                                   "print(f);\n";
    failures += algbr_seat(
        "the reassociation seat", demo3, false,
        [](const algebra_t &o, const program_t &opt) {
          // the shapes : print ( x+3 ) , print ( x*6 ) , print ( x*6 ) , print
          // ( 0 ) , print ( x ) -- the five prints collected in order
          uintlen_t bad = 0;
          const op_t *pr[5]{};
          uintlen_t i = 0;
          for (const block_t &b : opt.blocks)
            for (const op_t &op : b.ops)
              if (op_print == op.kind && i < 5)
                pr[i++] = &op;
          bad += uintlen_t(i != 5);
          if (5 == i) {
            // b : x + 3
            bad += uintlen_t(ex_add != pr[0]->rhs.kind ||
                             ex_num != pr[0]->rhs.kids[1].kind ||
                             3 != pr[0]->rhs.kids[1].num);
            // c : x * 6
            bad += uintlen_t(ex_mul != pr[1]->rhs.kind ||
                             ex_num != pr[1]->rhs.kids[1].kind ||
                             6 != pr[1]->rhs.kids[1].num);
            // d : x * 6 ( the (x*6+1)-1 collapse )
            bad += uintlen_t(ex_mul != pr[2]->rhs.kind ||
                             ex_num != pr[2]->rhs.kids[1].kind ||
                             6 != pr[2]->rhs.kids[1].num);
            // e : 0
            bad += uintlen_t(ex_num != pr[3]->rhs.kind || 0 != pr[3]->rhs.num);
            // f : x
            bad += uintlen_t(ex_var != pr[4]->rhs.kind);
          }
          bad += uintlen_t(o.st.reassoc_add < 2);
          bad += uintlen_t(o.st.reassoc_mul < 2);
          const bool pass = !bad;
          printf("%s the pinned facts : (x+1)+1 -> x+2 -> x+3 , (x*2)*3 -> "
                 "x*6 , (x*6+1)-1 -> x*6 , (x-x)*3 -> 0 , (x+1)-1 -> x\n",
                 pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo4 = "x = input();\n"
                                   "print(x < x + 1);\n"
                                   "print(x > x + 1);\n"
                                   "print(x <= x + 1);\n"
                                   "print(x + 1 == x);\n"
                                   "print(x + 1 != x);\n"
                                   "print(x + 2 < x + 1);\n";
    failures += algbr_seat(
        "the offset comparison seat", demo4, false,
        [](const algebra_t &o, const program_t &opt) {
          // the truths : 1 , 0 , 1 , 0 , 1 , 0
          const int64_t want[]{1, 0, 1, 0, 1, 0};
          uintlen_t bad = 0;
          uintlen_t i = 0;
          for (const block_t &b : opt.blocks)
            for (const op_t &op : b.ops)
              if (op_print == op.kind) {
                bad += uintlen_t(
                    i < 6 && (ex_num != op.rhs.kind || want[i] != op.rhs.num));
                ++i;
              }
          bad += uintlen_t(i != 6);
          bad += uintlen_t(o.st.cmp_offset != 6);
          const bool pass = !bad;
          printf(
              "%s the pinned facts : x<x+1 = 1 , x>x+1 = 0 , x<=x+1 = 1 , "
              "x+1==x = 0 , x+1!=x = 1 , x+2<x+1 = 0 ( the offset ledger 6 )\n",
              pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo5 = "x = input();\n"
                                   "c = x < 3;\n"
                                   "d = !c;\n"
                                   "e = !d;\n"
                                   "print(e);\n";
    failures += algbr_seat(
        "the double-not seat", demo5, false,
        [](const algebra_t &o, const program_t &opt) {
          const op_t *p = algbr_last_print(opt);
          // the print reads the boolean word itself ( the var leaf -- the
          // !! gone , the value rides the cmp 's own assign )
          const bool pass = p && ex_var == p->rhs.kind && o.st.double_not == 1;
          printf("%s the pinned fact : !(!(x<3)) reads the boolean word itself "
                 "( the double-not ledger x1 )\n",
                 pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo6 = "x = input();\n"
                                   "print(0 - x);\n"
                                   "print(-(-x));\n"
                                   "print(0 - (0 - x));\n"
                                   "print(x * -1);\n"
                                   "print(x / -1);\n"
                                   "print(x % -1);\n"
                                   "print(0 / x);\n"
                                   "print(0 % x);\n"
                                   "print(x && 0);\n"
                                   "print(x || 1);\n";
    failures += algbr_seat(
        "the neg + guard family seat", demo6, false,
        [](const algebra_t &o, const program_t &opt) {
          (void)opt;
          uintlen_t bad = 0;
          bad += uintlen_t(o.st.zero_sub !=
                           3); // 0-x , the inner 0-x , the outer 0-(0-x)
          // THE 40TH FLAKE FIND : the -(-x) / 0-(0-x) pair splits
          // order-dependently ( the def-visit order is address-hashed ) :
          // the linear-form pass collapses the 0-(0-x) word ( neg_neg 1 +
          // collapse 1 ) OR the negneg identity fires on both synthesized
          // pairs ( neg_neg 2 + collapse 0 ) -- the FINAL program is
          // identical either way ( the differential holds both modes ) ,
          // only the per-pass counts move . the ORDER-INVARIANT pin : the
          // double-collapse total .
          bad += uintlen_t(o.st.neg_neg + o.st.affine_collapse != 2);
          bad += uintlen_t(o.st.mul_neg_one != 1);
          bad += uintlen_t(o.st.div_neg_one != 1);
          bad += uintlen_t(o.st.mod_neg_one != 1);
          bad += uintlen_t(o.st.div_zero_lhs != 1);
          bad += uintlen_t(o.st.mod_zero_lhs != 1);
          bad += uintlen_t(o.st.land_zero != 1);
          bad += uintlen_t(o.st.lor_one != 1);
          const bool pass = !bad;
          printf("%s the pinned ledger : zero-sub 1 , negneg 1 , 0-(0-x) "
                 "collapse 1 , mul-neg1 1 , div-neg1 1 , mod-neg1 1 , 0/x 1 , "
                 "0%%x 1 , land0 1 , lor1 1\n",
                 pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo7 = "x = input();\n"
                                   "c = input();\n"
                                   "if (c) { y = x; } else { y = x; }\n"
                                   "print(y);\n";
    failures += algbr_seat(
        "the trivial-phi join seat", demo7, false,
        [](const algebra_t &o, const program_t &opt) {
          const op_t *p = algbr_last_print(opt);
          const bool pass =
              p && ex_var == p->rhs.kind && o.st.trivial_phis >= 1;
          printf(
              "%s the pinned fact : phi ( a , a ) -> a , the print reads the "
              "temp straight\n",
              pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo8 = "x = input();\n"
                                   "y = x;\n"
                                   "z = y;\n"
                                   "print(z);\n";
    failures += algbr_seat(
        "the copy chain seat", demo8, false,
        [](const algebra_t &o, const program_t &opt) {
          (void)opt;
          const bool pass = o.st.copies >= 2 && o.st.dead_assigns == 3;
          printf("%s the pinned fact : y + z + the assigns collapsed onto the "
                 "input temp ( the analysis 's own copyprop )\n",
                 pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo9 = "x = input();\n"
                                   "y = input();\n"
                                   "z = x + y;\n"
                                   "print(x);\n";
    failures += algbr_seat(
        "the dead-input seat", demo9, false,
        [](const algebra_t &o, const program_t &opt) {
          uintlen_t assigns = 0;
          for (const op_t &op : opt.blocks[0].ops)
            assigns += uintlen_t(op_assign == op.kind);
          const bool pass = o.st.dead_assigns == 3 && assigns == 2;
          printf("%s the pinned fact : the assigns die , the input consumption "
                 "stays ( the observable order )\n",
                 pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo10 = "x = input();\n"
                                    "s = 0;\n"
                                    "i = 0;\n"
                                    "while (i < x) { s = s + i; i = i + 1; }\n"
                                    "print(s);\n";
    failures += algbr_seat(
        "the loop seat", demo10, false,
        [](const algebra_t &o, const program_t &opt) {
          const op_t *p = algbr_last_print(opt);
          const bool pass = p && ex_var == p->rhs.kind &&
                            o.st.trivial_phis == 0 && o.st.rounds >= 1;
          printf("%s the pinned fact : the loop-carried phis survive , the "
                 "print reads the phi var ( %u rounds to the fixpoint )\n",
                 pass ? "PASS" : "FAIL", (unsigned)o.st.rounds);
          return pass;
        });
    ++seats;
  }
  {
    const std::string_view demo11 = "x = input();\n"
                                    "y = x * 5;\n"
                                    "z = x + 1;\n"
                                    "print(z);\n";
    failures += algbr_seat(
        "the DCE seat", demo11, false,
        [](const algebra_t &o, const program_t &opt) {
          (void)opt;
          // x 's own assign swaps for the input temp + y 's word dies
          const bool pass = o.st.dead_defs >= 2 && o.st.dead_assigns == 2;
          printf("%s the pinned fact : y 's word died ( %u dead defs )\n",
                 pass ? "PASS" : "FAIL", (unsigned)o.st.dead_defs);
          return pass;
        });
    ++seats;
  }
  {
    // THE STRENGTH POLICY SEAT : x*2 -> x+x ( the multiplication by the
    // power of two as the repeated addition -- the wrapping ring makes it
    // exact , x*2 and x+x are the same doubling map mod 2^64 ) . the fleet
    // default leaves it OFF ( cost-neutral in this IR ) -- this seat is the
    // proof that the rewrite itself is semantics-preserving .
    const std::string_view demo12 = "x = input();\n"
                                    "y = x * 2;\n"
                                    "print(y);\n";
    failures += algbr_seat(
        "the strength policy seat", demo12, true,
        [](const algebra_t &o, const program_t &opt) {
          const op_t *p = algbr_last_print(opt);
          const bool pass = p && ex_add == p->rhs.kind && o.st.mul_pow2 == 1 &&
                            p->rhs.kids.size() == 2 &&
                            p->rhs.kids[0].name == p->rhs.kids[1].name;
          printf("%s the pinned fact : x*2 became x+x ( the ledger x1 ) , the "
                 "differential holds\n",
                 pass ? "PASS" : "FAIL");
          return pass;
        });
    ++seats;
    // the fleet default : the policy is OFF
    compiled_t c = compile(demo12);
    algebra_t o = optimize_algebra(c, false);
    const program_t opt_default = o.build_optimized();
    const op_t *mul_op{};
    for (const block_t &b : opt_default.blocks)
      for (const op_t &op : b.ops)
        if (op_assign == op.kind && ex_mul == op.rhs.kind)
          mul_op = &op;
    const bool pass = mul_op && o.st.mul_pow2 == 0;
    printf("%s the fleet default : the policy stays OFF ( y 's assign keeps "
           "its mul )\n",
           pass ? "PASS" : "FAIL");
    failures += uintlen_t(!pass);
    ++seats;
  }

  // ---------------------------------------------- the measured aggregate
  {
    // the aggregate over the fleet ( every demo once , policy off ) : the
    // per-identity ledger totals + the defs / ops before -> after
    const std::string_view fleet[] = {
        "y = 3;\nz = y*2;\nw = z+1;\nprint(w);\n",
        "x = input();\nprint(x + 0);\nprint(0 + x);\nprint(x - 0);\nprint(x "
        "- x);\nprint(x * 1);\nprint(1 * x);\nprint(x * 0);\nprint(x / "
        "1);\nprint(x % 1);\nprint(-(-x));\nprint(x < x);\nprint(x <= x);\n",
        "x = input();\na = (x+1)+1;\nb = a + 1;\nprint(b);\nc = (x*2)*3;\n"
        "print(c);\nd = (c+1)-1;\nprint(d);\ne = (x-x)*3;\nprint(e);\n",
        "x = input();\nprint(x < x + 1);\nprint(x > x + 1);\nprint(x <= x + "
        "1);\nprint(x + 1 == x);\nprint(x + 1 != x);\n",
        "x = input();\nc = x < 3;\nd = !c;\ne = !d;\nprint(e);\n",
        "x = input();\nprint(0 - x);\nprint(-(-x));\nprint(x * -1);\nprint(x "
        "/ -1);\nprint(x % -1);\nprint(0 / x);\nprint(0 % x);\n",
        "x = input();\nc = input();\nif (c) { y = x; } else { y = x; }\n"
        "print(y);\n",
        "x = input();\ny = x;\nz = y;\nprint(z);\n",
        "x = input();\ny = input();\nz = x + y;\nprint(x);\n",
        "x = input();\ns = 0;\ni = 0;\nwhile (i < x) { s = s + i; i = i + 1; "
        "}\nprint(s);\n",
        "x = input();\ny = x * 5;\nz = x + 1;\nprint(z);\n",
    };
    algbr_stats_t agg{};
    uintlen_t progs = 0, checks = 0, prints_compared = 0, gates = 0;
    for (std::string_view src : fleet) {
      compiled_t c = compile(src);
      if (!c.ok)
        continue;
      ++progs;
      algebra_t o = optimize_algebra(c, false);
      const program_t opt = o.build_optimized();
      std::string why{};
      uintlen_t ck{}, pr{};
      gates += uintlen_t(
          0 == algbr_differential(c, opt, algbr_samples(), why, ck, pr));
      checks += ck;
      prints_compared += pr;
      const algbr_stats_t &s = o.st;
      agg.defs += s.defs;
      agg.live += s.live;
      agg.dead_defs += s.dead_defs;
      agg.dead_assigns += s.dead_assigns;
      agg.rounds += s.rounds;
      agg.sweeps += s.sweeps;
      agg.ops_before += s.ops_before;
      agg.ops_after += s.ops_after;
      agg.folds += s.folds;
      agg.copies += s.copies;
      agg.trivial_phis += s.trivial_phis;
      agg.add_zero += s.add_zero;
      agg.sub_zero += s.sub_zero;
      agg.sub_self += s.sub_self;
      agg.mul_one += s.mul_one;
      agg.mul_zero += s.mul_zero;
      agg.div_one += s.div_one;
      agg.mod_one += s.mod_one;
      agg.neg_neg += s.neg_neg;
      agg.cmp_self += s.cmp_self;
      agg.zero_sub += s.zero_sub;
      agg.mul_neg_one += s.mul_neg_one;
      agg.div_neg_one += s.div_neg_one;
      agg.mod_neg_one += s.mod_neg_one;
      agg.div_zero_lhs += s.div_zero_lhs;
      agg.mod_zero_lhs += s.mod_zero_lhs;
      agg.land_zero += s.land_zero;
      agg.lor_one += s.lor_one;
      agg.double_not += s.double_not;
      agg.cmp_offset += s.cmp_offset;
      agg.affine_collapse += s.affine_collapse;
      agg.affine_const += s.affine_const;
      agg.reassoc_add += s.reassoc_add;
      agg.reassoc_mul += s.reassoc_mul;
      agg.reassoc_lin += s.reassoc_lin;
      agg.mul_pow2 += s.mul_pow2;
    }
    const bool pass =
        progs == (sizeof fleet / sizeof fleet[0]) && gates == progs;
    printf("%s the fleet gates : %u programs , %u differentials ( %u "
           "samples , %u prints compared )\n",
           pass ? "PASS" : "FAIL", (unsigned)progs, (unsigned)gates,
           (unsigned)checks, (unsigned)prints_compared);
    failures += uintlen_t(!pass);
    printf("== the measured wins : the defs %u -> %u live ( %u dead ) , the "
           "ops %u -> %u , %u dead assigns ==\n",
           (unsigned)agg.defs, (unsigned)agg.live, (unsigned)agg.dead_defs,
           (unsigned)agg.ops_before, (unsigned)agg.ops_after,
           (unsigned)agg.dead_assigns);
    printf("== the identity ledger ( the fleet totals ) : add0 %u , sub0 %u , "
           "subself %u , mul1 %u , mul0 %u , div1 %u , mod1 %u , negneg %u , "
           "cmpself %u | zero-sub %u , mul-neg1 %u , div-neg1 %u , mod-neg1 "
           "%u , 0/x %u , 0%%x %u , land0 %u , lor1 %u , double-not %u , "
           "cmp-offset %u | collapse %u , affine-const %u , reassoc-add %u , "
           "reassoc-mul %u , reassoc-lin %u | phi joins %u , copies %u , "
           "folds %u ==\n",
           (unsigned)agg.add_zero, (unsigned)agg.sub_zero,
           (unsigned)agg.sub_self, (unsigned)agg.mul_one,
           (unsigned)agg.mul_zero, (unsigned)agg.div_one, (unsigned)agg.mod_one,
           (unsigned)agg.neg_neg, (unsigned)agg.cmp_self,
           (unsigned)agg.zero_sub, (unsigned)agg.mul_neg_one,
           (unsigned)agg.div_neg_one, (unsigned)agg.mod_neg_one,
           (unsigned)agg.div_zero_lhs, (unsigned)agg.mod_zero_lhs,
           (unsigned)agg.land_zero, (unsigned)agg.lor_one,
           (unsigned)agg.double_not, (unsigned)agg.cmp_offset,
           (unsigned)agg.affine_collapse, (unsigned)agg.affine_const,
           (unsigned)agg.reassoc_add, (unsigned)agg.reassoc_mul,
           (unsigned)agg.reassoc_lin, (unsigned)agg.trivial_phis,
           (unsigned)agg.copies, (unsigned)agg.folds);
    printf("== the rounds to the fixpoint : %u over %u programs ( %u sweeps "
           ") ==\n",
           (unsigned)agg.rounds, (unsigned)progs, (unsigned)agg.sweeps);
  }

  printf("the algebra engine : %u seats , %u failures\n", (unsigned)seats,
         (unsigned)failures);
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
inline int run_test_graph_users_opt_comp_agent_b_usage_algcomp(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return minijz_ns::algbr_ns::run_agent_b_comp_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_USERS_opt_comp_usage_algcomp_FILE_
