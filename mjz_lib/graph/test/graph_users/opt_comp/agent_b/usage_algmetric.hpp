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
// usage_algmetric.hpp -- THE % - OF - DEFS SEAT ( the chat ask : " how much
// % of defs does B optimize " ) : the per-def decomposition of the algebra
// engine 's work over THREE corpora -- the eleven-demo fleet + the standing
// fuzz window ( the algfuzz idiom generator , 300 draws x the three seeds
// ) + THE BIG-PROGRAM fuzz ( the 30..59-stmt draws , 100 x 3 ) . per def
// the fate buckets : FOLDED ( the word became a constant -- the def 's
// value now rides a literal ) , REDIRECTED ( repl [ d ] != d -- the copy /
// identity / reassociation target , the uses read another def ) ,
// UNREFERENCED ( the true DCE death , dead + never redirected + never
// folded ) , SURVIVOR ( live + plain -- nothing changed ) . the % answers
// : the DEAD cut , the FOLD cut , the REDIRECT cut , the union ( every
// def whose fate B changed = entry - survivors ) , the per-draw spread (
// min / median / max ) , the ops cut + the dead assigns + the identity
// ledger 's fires per 100 defs . THE DIFFERENTIAL RIDES EVERY PROGRAM (
// the interpreted original == the interpreted optimized -- the criterion ,
// a fail is a seat failure never a stat ) . the driver TU : three lines
// in /tmp ( the absolute include , NO -I ) .
#ifndef MJZ_SRC_GRAPH_USERS_opt_comp_usage_algmetric_FILE_
#define MJZ_SRC_GRAPH_USERS_opt_comp_usage_algmetric_FILE_
#include "agent_b_common.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::test_ns::minijz_ns::algbr_ns {

// the per-def fate buckets ( the entry defs only -- the engine 's own mk
// words r the engine 's business , the source program 's defs r the ask )
struct algmt_buckets_t {
  uintlen_t entry{}, survivor{}, folded{}, redirected{}, unreferenced{},
      live_redirected{}, live_const{}, ops_before{}, ops_after{},
      dead_assigns{}, rounds{}, sweeps{}, fires{}, mks{}, programs{},
      prints_compared{}, samples{};
  algbr_stats_t ledger{};
};

// the decomposition over one optimized engine ( build_optimized run for
// the ops/assigns counts -- the def-level buckets ride the engine 's own
// vectors , all public )
inline void algmt_count(const algebra_t &o, algmt_buckets_t &b) noexcept {
  const uintlen_t n = o.st.defs;
  b.entry += n;
  b.mks +=
      uintlen_t(o.dg->defs.size()) > n ? uintlen_t(o.dg->defs.size()) - n : 0;
  b.programs++;
  b.ops_before += o.st.ops_before;
  b.ops_after += o.st.ops_after;
  b.dead_assigns += o.st.dead_assigns;
  b.rounds += o.st.rounds;
  b.sweeps += o.st.sweeps;
  b.ledger.folds += o.st.folds;
  b.ledger.add_zero += o.st.add_zero;
  b.ledger.sub_zero += o.st.sub_zero;
  b.ledger.sub_self += o.st.sub_self;
  b.ledger.mul_one += o.st.mul_one;
  b.ledger.mul_zero += o.st.mul_zero;
  b.ledger.div_one += o.st.div_one;
  b.ledger.mod_one += o.st.mod_one;
  b.ledger.neg_neg += o.st.neg_neg;
  b.ledger.cmp_self += o.st.cmp_self;
  b.ledger.zero_sub += o.st.zero_sub;
  b.ledger.mul_neg_one += o.st.mul_neg_one;
  b.ledger.div_neg_one += o.st.div_neg_one;
  b.ledger.mod_neg_one += o.st.mod_neg_one;
  b.ledger.div_zero_lhs += o.st.div_zero_lhs;
  b.ledger.mod_zero_lhs += o.st.mod_zero_lhs;
  b.ledger.land_zero += o.st.land_zero;
  b.ledger.lor_one += o.st.lor_one;
  b.ledger.double_not += o.st.double_not;
  b.ledger.cmp_offset += o.st.cmp_offset;
  b.ledger.affine_collapse += o.st.affine_collapse;
  b.ledger.affine_const += o.st.affine_const;
  b.ledger.reassoc_add += o.st.reassoc_add;
  b.ledger.reassoc_mul += o.st.reassoc_mul;
  b.ledger.reassoc_lin += o.st.reassoc_lin;
  b.ledger.trivial_phis += o.st.trivial_phis;
  b.ledger.copies += o.st.copies;
  b.fires += o.st.sum();
  for (uintlen_t d{}; d < n; ++d) {
    const bool lit = def_rec_t::ev_const == o.dg->defs[size_t(d)].eval;
    if (o.live[size_t(d)]) {
      if (o.has_const[size_t(d)] && !lit)
        ++b.live_const;
      else if (o.repl[size_t(d)] != d)
        ++b.live_redirected;
      else
        ++b.survivor;
      continue;
    }
    if (o.has_const[size_t(d)] && !lit)
      ++b.folded;
    else if (o.repl[size_t(d)] != d)
      ++b.redirected;
    else
      ++b.unreferenced;
  }
}

// the survivors of one engine ( the plain-live entry defs )
inline uintlen_t algmt_survivors(const algebra_t &o) noexcept;

// the sample pool ( the algbr_samples twin -- negatives + zero included ,
// the pairs { v , -v } )
inline std::vector<std::vector<int64_t>> algmt_samples() noexcept {
  const std::vector<int64_t> pool{0, 1, -1, 3, 7, -5};
  std::vector<std::vector<int64_t>> out{};
  for (int64_t v : pool)
    out.push_back({v, -v});
  return out;
}

// one program : compile , optimize , the decomposition , THE DIFFERENTIAL
// ( the criterion -- a fail is a failure ) . returns the failures , fills
// the buckets + the per-draw union % .
inline uintlen_t algmt_program(std::string_view src, algmt_buckets_t &b,
                               double &union_pct, const char *corpus = "",
                               uintlen_t draw = 0) noexcept {
  compiled_t c = compile(src);
  if (!c.ok) {
    printf("COMPILE-FAIL %s draw %u : the source follows\n", corpus,
           (unsigned)draw);
    fwrite(src.data(), 1, src.size(), stdout);
    printf("\n---\n");
    return 1;
  }
  algebra_t o = optimize_algebra(c, false);
  const program_t opt = o.build_optimized();
  algmt_count(o, b);
  std::string why{};
  uintlen_t checks{}, prints{};
  const uintlen_t bad =
      algbr_differential(c, opt, algmt_samples(), why, checks, prints);
  b.samples += checks;
  b.prints_compared += prints;
  union_pct = o.st.defs ? 100.0 * double(o.st.defs - algmt_survivors(o)) /
                              double(o.st.defs)
                        : 0.0;
  if (bad) {
    printf("FAIL %s draw %u : %s\n", corpus, (unsigned)draw, why.c_str());
    fwrite(src.data(), 1, src.size(), stdout);
    printf("\n---\n");
  }
  return bad;
}

// the survivors of one engine ( the plain-live entry defs )
inline uintlen_t algmt_survivors(const algebra_t &o) noexcept {
  uintlen_t s{};
  for (uintlen_t d{}; d < o.st.defs; ++d)
    if (o.live[size_t(d)] && o.repl[size_t(d)] == d &&
        !(o.has_const[size_t(d)] &&
          def_rec_t::ev_const != o.dg->defs[size_t(d)].eval))
      ++s;
  return s;
}

// the report over one corpus 's buckets + the per-draw spread
inline void algmt_report(const char *name, const algmt_buckets_t &b,
                         const std::vector<double> &spread_in) noexcept {
  const double n = double(b.entry ? b.entry : 1);
  std::vector<double> spread = spread_in;
  std::sort(spread.begin(), spread.end());
  const double med = spread.empty()
                         ? 0.0
                         : 0.5 * (spread[size_t(spread.size() / 2)] +
                                  spread[size_t((spread.size() - 1) / 2)]);
  printf("== %s ==\n", name);
  printf("   the defs : %u entry ( %u engine mks ) over %u programs ; the "
         "ops %u -> %u ( cut %.1f %% ) ; %u dead assigns ; %.1f rounds / "
         "%.1f sweeps per program\n",
         (unsigned)b.entry, (unsigned)b.mks, (unsigned)b.programs,
         (unsigned)b.ops_before, (unsigned)b.ops_after,
         b.ops_before
             ? 100.0 * double(b.ops_before - b.ops_after) / double(b.ops_before)
             : 0.0,
         (unsigned)b.dead_assigns,
         b.programs ? double(b.rounds) / double(b.programs) : 0.0,
         b.programs ? double(b.sweeps) / double(b.programs) : 0.0);
  printf("   the fate buckets ( the entry defs ) : FOLDED %u ( %.1f %% ) , "
         "REDIRECTED %u ( %.1f %% ) , UNREFERENCED %u ( %.1f %% ) , "
         "SURVIVORS %u ( %.1f %% ) ; live-const %u , live-redirected %u\n",
         (unsigned)b.folded, 100.0 * double(b.folded) / n,
         (unsigned)b.redirected, 100.0 * double(b.redirected) / n,
         (unsigned)b.unreferenced, 100.0 * double(b.unreferenced) / n,
         (unsigned)b.survivor, 100.0 * double(b.survivor) / n,
         (unsigned)b.live_const, (unsigned)b.live_redirected);
  printf("   THE ANSWER : B optimizes %.1f %% of the defs ( everything not "
         "a plain survivor -- the dead %u + the touched-but-alive ) ; the "
         "per-program spread %.1f %% .. %.1f %% ( median %.1f %% )\n",
         100.0 * double(b.entry - b.survivor) / n,
         (unsigned)(b.folded + b.redirected + b.unreferenced),
         spread.empty() ? 0.0 : spread.front(),
         spread.empty() ? 0.0 : spread.back(), med);
  printf("   the identity ledger : %.1f fires per 100 defs ( folds %u , copies "
         "%u , phi joins %u , the identity-catalog rest %u )\n\n",
         100.0 * double(b.fires) / n, (unsigned)b.ledger.folds,
         (unsigned)b.ledger.copies, (unsigned)b.ledger.trivial_phis,
         (unsigned)(b.fires - b.ledger.copies - b.ledger.trivial_phis));
}

inline int run_agent_b_metric() noexcept {
  uintlen_t failures = 0;

  // ------------------------------------------------------ the fleet corpus
  {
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
    algmt_buckets_t b{};
    std::vector<double> spread{};
    for (std::string_view src : fleet) {
      double pct{};
      failures += algmt_program(src, b, pct, "fleet", 0);
      spread.push_back(pct);
    }
    algmt_report("THE FLEET ( the eleven pinned demos )", b, spread);
  }

  // ------------------------------------------- the standing fuzz corpus
  // ( the algfuzz idiom generator : the same 12-case shape , seeded ) +
  // THE BIG-PROGRAM corpus ( 30..59 stmts ) -- the % on the small + the
  // big random programs
  const auto fuzz_corpus = [&](const char *name, uintlen_t draws, uint64_t seed,
                               uintlen_t stmt_lo, uintlen_t stmt_hi) noexcept {
    uint64_t lcg = seed;
    auto next_u = [&]() noexcept {
      lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
      return lcg >> 33;
    };
    auto pick = [&](uint64_t k) noexcept { return uintlen_t(next_u() % k); };
    const std::vector<std::string> names{"x", "y", "z", "w", "q"};
    const auto nm = [&]() noexcept -> const std::string & {
      return names[pick(names.size())];
    };
    const auto k = [&]() noexcept -> int64_t {
      const int64_t v = int64_t(pick(51));
      return pick(2) ? v : -v;
    };
    algmt_buckets_t b{};
    std::vector<double> spread{};
    for (uintlen_t draw{}; draw < draws; ++draw) {
      std::string src{};
      uintlen_t stmts = stmt_lo + pick(stmt_hi - stmt_lo + 1);
      uintlen_t inputs_total = 0;
      for (uintlen_t s{}; s < stmts; ++s) {
        const std::string &v = nm();
        switch (pick(12)) {
        case 0:
          src += v + " = " + nm() + (pick(2) ? " + 0;" : " * 1;") + "\n";
          break;
        case 1:
          src += v + " = " + nm() + " - " + (pick(3) ? v : std::string(nm())) +
                 ";\n";
          break;
        case 2: {
          const int64_t c1 = k(), c2 = k(), c3 = k();
          src += v + " = " + std::to_string(c1) + " * " + std::to_string(c2) +
                 " + " + std::to_string(c3) + ";\n";
          break;
        }
        case 3:
          src += v + " = input();\n";
          ++inputs_total;
          break;
        case 4:
          src += v + " = " + nm() + " * " + std::to_string(k()) + " + " + nm() +
                 ";\n";
          break;
        case 5:
          src += "print(" + nm() + ");\n";
          break;
        case 6: {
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
        case 7: {
          const std::string &a = nm();
          const int64_t kk = k();
          if (0 == kk)
            break;
          const char *ops[] = {"<", "<=", ">", ">=", "==", "!="};
          src += "print((" + a + " + " + std::to_string(kk) + ") " +
                 std::string(ops[pick(6)]) + " " + a + ");\n";
          break;
        }
        case 8: {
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
            src +=
                v + " = " + a + " / " + std::to_string(div_k[pick(3)]) + ";\n";
            break;
          }
          }
          break;
        }
        case 9: {
          const std::string &a = nm();
          const std::string bname = "_b" + std::string(1, char('a' + (s % 26)));
          const std::string dname = "_d" + std::string(1, char('a' + (s % 26)));
          src += bname + " = " + a + " < " + std::to_string(k()) + ";\n";
          src += dname + " = !" + bname + ";\n";
          src += v + " = !" + dname + ";\n";
          break;
        }
        case 10: {
          const std::string cc = "_c" + std::string(1, char('a' + (s % 26)));
          src += cc + " = input();\n";
          ++inputs_total;
          const std::string &a = nm();
          src += "if (" + cc + ") { " + v + " = " + a + "; } else { " + v +
                 " = " + a + "; }\n";
          break;
        }
        default: {
          const std::string i = "_i" + std::string(1, char('a' + (s % 26)));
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
      double pct{};
      failures += algmt_program(src, b, pct, name, draw);
      spread.push_back(pct);
    }
    algmt_report(name, b, spread);
  };

  fuzz_corpus("THE STANDING FUZZ ( the algfuzz idioms , 300 draws x seed 7 )",
              300, 7, 4, 10);
  fuzz_corpus("THE STANDING FUZZ ( the algfuzz idioms , 300 draws x seed 3 )",
              300, 3, 4, 10);
  fuzz_corpus("THE STANDING FUZZ ( the algfuzz idioms , 300 draws x seed 11 )",
              300, 11, 4, 10);
  fuzz_corpus("THE BIG PROGRAMS ( the same idioms , 100 draws x seed 21 )", 100,
              21, 30, 59);
  fuzz_corpus("THE BIG PROGRAMS ( the same idioms , 100 draws x seed 22 )", 100,
              22, 30, 59);

  printf("the %% - of - defs seat : %u failures ( the differential on every "
         "program )\n",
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
inline int run_test_graph_users_opt_comp_agent_b_usage_algmetric(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return minijz_ns::algbr_ns::run_agent_b_metric();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_USERS_opt_comp_usage_algmetric_FILE_
