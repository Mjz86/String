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
#ifndef MJZ_GRAPH_USERS_USAGE_TWINMENU_FILE_
#define MJZ_GRAPH_USERS_USAGE_TWINMENU_FILE_

/* UX-study file ( task "twinmenu" ) : a restaurant group's recipe corpus
   deduplicated with mjz::graph_ns 's equi family ( refine_by_keys ) ,
   written by a FIRST-TIME user of the library ( no session context , only
   QUICKSTART.md + ALGO.md + the headers ) . Plain user code on purpose --
   no macros , no main() .

   The scenario : ten dishes across the group 's outlets , each dish a
   SEQUENCE of prep steps ; a step is either plain text ( "chop basil" )
   or a SUB-RECIPE reference ( "fold in dish g" -- a sauce that is itself
   a dish of the corpus ) . Every reference targets a STRICTLY LOWER dish
   id , so the reference graph is a DAG and every dish bottoms out into
   plain steps . Dedupe = identical dishes fold into one class .

   The " identical " policy is MINE ( the kernel 's keys are opaque ) :
   serialize the step sequence into one uint64 with MY OWN 6-line FNV-1a --
   plain step -> tag 0x01 + text ; reference slot -> tag 0x02 + slot value .
   The slot value is where the ROUNDS live : raw = the referenced dish 's
   own id ( the direct policy ) ; wildcard = the byte '*' ( the SEED round 's
   unknown slot ) ; rep = the CURRENT representative of the referenced
   dish 's class -- the re-serialization the banner prescribes ( a dish
   keyed on its REPRESENTATIVE , not its own raw reference ) .

   Hand derivation ( written BEFORE any library call was run -- every pin
   below quotes these lines ) :

     corpus ( ids fixed ; [n] marks the reference slot ) :
        0 sauce_herby@oldtown    : chop basil / blend oil / simmer 20min
        1 sauce_herby@airport    : chop basil / blend oil / simmer 20min
        2 sauce_herby@riverview  : chop basil / blend oil / simmer 25min
        3 pasta_pesto@oldtown    : boil salted water / drain / fold-in[0] /
   plate 4 pasta_pesto@airport    : boil salted water / drain / fold-in[1] /
   plate 5 pasta_pomodoro@oldtown: boil salted water / drain / fold-in[2] /
   plate 6 soup_day@oldtown      : simmer stock / add bread / grill top 7
   soup_day@airport      : simmer stock / add bread / grill top 8
   plate_pasta@oldtown   : arrange warm / serve[3] / garnish 9
   plate_pasta@airport   : arrange warm / serve[4] / garnish ( 10 dishes , 33
   steps , 5 reference slots . )

     GROUND TRUTH ( my own oracle , no library ) : group by direct equality
     of the CANONICAL step string ( references inlined recursively ) :
     {0,1} {2} {3,4} {5} {6,7} {8,9} -> 6 classes , oracle rep [0 0 2 3 3
     5 6 6 8 8] ( head = lowest id ) . The near-identical dishes that must
     NEVER fold : 2 ( one text step differs : simmer 25min ) and 5 ( one
     reference target differs : the wrong sauce ) .

     RAW own-key grouping ( slot = raw id ) : 8 classes -- key(0)==key(1)
     and key(6)==key(7) ( the PLAIN twins fold directly ) , but
     key(3)!=key(4) and key(8)!=key(9) ( their slots differ : 0-vs-1 ,
     3-vs-4 ) -- the direct policy can NEVER fold the two reference-
     mediated twin pairs . Those folds must arrive INDIRECTLY , through the
     rep chain -- the banner 's " keyed on the representative " subtlety :
     3 folds with its twin 4 only because the sauce twins 0 , 1
     ( identical BY STEPS ) folded first ; deeper , 8 and 9 fold because
     3 , 4 folded , which folded because 0 , 1 folded .

     ROUND TRACE ( the drive : seed keys WILDCARDED at every ref slot ;
     after every round , re-serialize every ref slot as the CURRENT rep
     of its target ; repeat until a round changes nothing ) :
        sweep 1 ( wildcarded seed ) : equal-key runs {0,1} {3,4,5} {6,7}
            {8,9} -> rep [0 0 2 3 3 3 6 6 8 8] , changed = YES ( the
            wildcard PROPOSES 5 into 3 's class -- a proposal , not a
            committed fold ) .
        sweep 2 ( re-serialized ) : slot(3)=rep(0)=0 , slot(4)=rep(1)=0
            ( 1 folded into 0 -- the rep chain ) , slot(5)=rep(2)=2 ( 2
            never folds ) , slot(8)=rep(3)=3 , slot(9)=rep(4)=3 ( 4
            folded into 3 ) -> key(3)==key(4) , key(8)==key(9) , key(5)
            now DIFFERS -> rep [0 0 2 3 3 5 6 6 8 8] , changed = YES --
            the SPLIT of 5 is the verification face doing real work .
        sweep 3 : reps unchanged -> keys identical -> changed = NO . 3
            sweeps to the verified fixpoint ( 2 changing + 1 quiet ) .
        FINAL : rep == oracle vector , 6 classes , reps 0 2 3 5 6 8 .

   First-timer trail notes ( kept where they were hit ) :
     * my first PROBE compile died on MY aggregate-init order ( step_t
       members declared is_ref-first , my initializers written
       text-first ) :
         error: no matching function for call to
         'std::vector<probe_ns::dish_t>::vector(<brace-enclosed
         initializer list>)'
       plus a page of candidate notes -- MY bug , not the library 's ;
       member order fixed and recorded .
     * the kernel is ONE round -- the caller drives the loop . the equi
       banner 's protocol sentence ( " the caller seeds with wildcarded
       keys , then re-serializes with the CURRENT representatives until
       a round changes nothing " ) is dense : ~20 minutes and a
       whiteboard to commit to the seed / re-serialize shape pinned
       above , and NO worked usage example existed for this kernel ( I
       checked the graph_users siblings -- first user of it ) .
     * the keys span must COVER [0 , n) : the kernel indexes keys[f] for
       every candidate with NO size check ( documented in-banner ,
       unchecked in code -- trust in the caller is total ) .
     * uintlen_t is uint64_t : print via std::to_string / %s to dodge
       the -Wformat dance the mailroute sibling hit .
     * my own hand count said 34 steps ; the corpus actually carries 33 --
       an off-by-one in MY arithmetic that my own C0 pin caught on the
       first gate run ( fixed and recorded for honesty ) .
*/

#include "../../opt/equi.hpp" // the equi family: refine_by_keys

namespace twinmenu_usage {

using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz
using namespace mjz::graph_ns::opt_ns; // the equi kernel lives ONE deeper

/* ---- the corpus model ( my own data , no library types ) -------------
   a step is plain text or a sub-recipe reference to another dish ;
   every reference targets a strictly lower id ( the DAG invariant ) . */
struct step_t {
  std::string text;   // plain text ( is_ref == false )
  uintlen_t target{}; // referenced dish id ( is_ref == true )
  bool is_ref{false};
};

struct dish_t {
  std::string name; // outlet-tagged name -- NOT part of the identity policy
  std::vector<step_t> steps;
};

/* ---- my own serialization policy : a 6-line FNV-1a ------------------ */
inline uint64_t fnv1a(const std::string &bytes) noexcept {
  uint64_t h = 1469598103934665603ULL; // the FNV-1a offset basis
  for (char c : bytes) {
    h ^= uint64_t(uint8_t(c)); // the byte value , never sign-extended
    h *= 1099511628211ULL;     // the FNV-1a prime
  }
  return h;
}

/* the slot value of a reference step , per the round protocol :
   raw = the target 's own id ( the direct policy )
   wildcard = '*' ( the seed round 's unknown slot )
   rep = the CURRENT representative of the target 's class ( the
         re-serialization the equi banner prescribes ) */
enum class slot_mode_t { raw, wildcard, rep };

inline uint64_t dish_key(const std::vector<dish_t> &corpus, uintlen_t f,
                         const std::vector<uintlen_t> &rep, slot_mode_t mode) {
  std::string bytes{};
  for (const step_t &st : corpus[f].steps) {
    if (!st.is_ref) {
      bytes += '\x01';
      bytes += st.text;
      bytes += '\n';
    } else if (mode == slot_mode_t::wildcard) {
      bytes += '\x02';
      bytes += '*';
    } else {
      const uint64_t id = (mode == slot_mode_t::raw) ? uint64_t(st.target)
                                                     : uint64_t(rep[st.target]);
      bytes += '\x02';
      for (int b = 7; b >= 0; --b)
        bytes += char((id >> (8 * b)) & 0xFF);
    }
  }
  return fnv1a(bytes);
}

/* ---- my oracle : grouping by direct equality of the canonical step
   string ( references inlined recursively -- my own code , no library ) */
inline std::string canon_of(const std::vector<dish_t> &corpus, uintlen_t f) {
  std::string s{};
  for (const step_t &st : corpus[f].steps) {
    if (!st.is_ref) {
      s += st.text;
      s += ';';
    } else {
      s += '{';
      s += canon_of(corpus, st.target); // target < f : the DAG bottoms out
      s += '}';
    }
  }
  return s;
}

inline std::vector<uintlen_t> oracle_rep(const std::vector<dish_t> &corpus) {
  const uintlen_t n = uintlen_t(corpus.size());
  std::vector<std::string> canon(n);
  for (uintlen_t f = 0; f < n; ++f)
    canon[f] = canon_of(corpus, f);
  std::vector<uintlen_t> rep(n);
  for (uintlen_t f = 0; f < n; ++f)
    for (uintlen_t g = 0; g <= f; ++g)
      if (canon[g] == canon[f]) {
        rep[f] = g; // the lowest id with an equal canonical string
        break;
      }
  return rep;
}

/* "[0 0 2 3 3 5 6 6 8 8]" -- a rep vector as text */
inline std::string rep_str(const std::vector<uintlen_t> &rep) {
  std::string s{"["};
  for (uintlen_t i = 0; i < rep.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(rep[i]);
  }
  return s + "]";
}

/* "chop basil > fold-in[0] > plate" -- a dish's steps as text */
inline std::string steps_str(const std::vector<step_t> &steps) {
  std::string s{};
  for (uintlen_t i = 0; i < steps.size(); ++i) {
    if (i)
      s += " > ";
    if (steps[i].is_ref)
      s += "fold-in[" + std::to_string(steps[i].target) + "]";
    else
      s += steps[i].text;
  }
  return s;
}

/* "{0 1} {2} {3 4} ..." -- the classes a rep vector implies */
inline std::string classes_str(const std::vector<uintlen_t> &rep) {
  const uintlen_t n = uintlen_t(rep.size());
  std::string s{};
  uintlen_t printed = 0;
  for (uintlen_t h = 0; h < n; ++h) {
    if (rep[h] != h)
      continue; // only class heads start a group
    if (printed++)
      s += ' ';
    s += '{';
    for (uintlen_t f = h, c = 0; f < n; ++f)
      if (rep[f] == h) {
        if (c++)
          s += ' ';
        s += std::to_string(f);
      }
    s += '}';
  }
  return s;
}

/* how many distinct values a small uint64 vector holds ( my own scan ) */
inline uintlen_t distinct_count(const std::vector<uint64_t> &v) {
  uintlen_t d = 0;
  for (uintlen_t i = 0; i < v.size(); ++i) {
    bool first = true;
    for (uintlen_t j = 0; j < i; ++j)
      first = first && v[j] != v[i];
    d += uintlen_t(first);
  }
  return d;
}

inline int run_twinmenu() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== twinmenu: one recipe corpus, ten dishes, the fold to six "
              "(first-time user of mjz::graph_ns) ===\n");

  /* ---- the corpus ( hand-designed , refs to strictly lower ids ) ------ */
  const std::vector<dish_t> corpus{
      {{"sauce_herby@oldtown"},
       {{"chop basil", 0, false},
        {"blend oil", 0, false},
        {"simmer 20min", 0, false}}},
      {{"sauce_herby@airport"},
       {{"chop basil", 0, false},
        {"blend oil", 0, false},
        {"simmer 20min", 0, false}}},
      {{"sauce_herby@riverview"},
       {{"chop basil", 0, false},
        {"blend oil", 0, false},
        {"simmer 25min", 0, false}}},
      {{"pasta_pesto@oldtown"},
       {{"boil salted water", 0, false},
        {"drain pasta", 0, false},
        {"", 0, true},
        {"plate", 0, false}}},
      {{"pasta_pesto@airport"},
       {{"boil salted water", 0, false},
        {"drain pasta", 0, false},
        {"", 1, true},
        {"plate", 0, false}}},
      {{"pasta_pomodoro@oldtown"},
       {{"boil salted water", 0, false},
        {"drain pasta", 0, false},
        {"", 2, true},
        {"plate", 0, false}}},
      {{"soup_day@oldtown"},
       {{"simmer stock", 0, false},
        {"add bread", 0, false},
        {"grill top", 0, false}}},
      {{"soup_day@airport"},
       {{"simmer stock", 0, false},
        {"add bread", 0, false},
        {"grill top", 0, false}}},
      {{"plate_pasta@oldtown"},
       {{"arrange warm", 0, false}, {"", 3, true}, {"garnish", 0, false}}},
      {{"plate_pasta@airport"},
       {{"arrange warm", 0, false}, {"", 4, true}, {"garnish", 0, false}}}};

  const uintlen_t n = uintlen_t(corpus.size());
  uintlen_t steps_total = 0, refs_total = 0;
  bool dag_ok = true; // every ref targets a strictly lower id
  for (uintlen_t f = 0; f < n; ++f) {
    steps_total += uintlen_t(corpus[f].steps.size());
    for (const step_t &st : corpus[f].steps) {
      refs_total += uintlen_t(st.is_ref);
      if (st.is_ref)
        dag_ok = dag_ok && st.target < f;
    }
  }

  std::printf("corpus: 10 dishes / %u steps / %u sub-recipe refs\n",
              unsigned(steps_total), unsigned(refs_total));
  for (uintlen_t f = 0; f < n; ++f)
    std::printf("  %u %-24s: %s\n", unsigned(f), corpus[f].name.c_str(),
                steps_str(corpus[f].steps).c_str());

  pin(n == 10 && steps_total == 33 && refs_total == 5 && dag_ok,
      "C0 build: 10 dishes, 33 steps, 5 ref slots, every ref targets a "
      "lower id (the ref DAG bottoms out)");

  /* ---- the oracle ( my ground truth , no library ) -------------------- */
  const std::vector<uintlen_t> oracle = oracle_rep(corpus);
  const std::vector<uintlen_t> oracle_hand{0, 0, 2, 3, 3, 5, 6, 6, 8, 8};
  uintlen_t oracle_classes = 0;
  for (uintlen_t h = 0; h < n; ++h)
    oracle_classes += uintlen_t(oracle[h] == h);
  std::printf("\n--- oracle: my own grouping by canonical step-string equality "
              "---\n  classes: %s   rep = %s\n",
              classes_str(oracle).c_str(), rep_str(oracle).c_str());
  pin(oracle == oracle_hand && oracle_classes == 6,
      "O1 oracle: canonical grouping = {0,1} {2} {3,4} {5} {6,7} {8,9} "
      "(6 classes, rep [0 0 2 3 3 5 6 6 8 8] -- hand-derived above)");

  /* ---- the raw own-key policy : what a DIRECT fold could ever reach --- */
  std::vector<uintlen_t> identity(n);
  for (uintlen_t f = 0; f < n; ++f)
    identity[f] = f;
  std::vector<uint64_t> rawk(n);
  for (uintlen_t f = 0; f < n; ++f)
    rawk[f] = dish_key(corpus, f, identity, slot_mode_t::raw);
  pin(distinct_count(rawk) == 8 && rawk[0] == rawk[1] && rawk[6] == rawk[7],
      "K1 raw own keys: 8 distinct -- only the PLAIN twins {0,1} and {6,7} "
      "match directly");
  pin(rawk[3] != rawk[4] && rawk[8] != rawk[9],
      "K2 the ref-mediated twins differ on OWN keys (slots 0-vs-1 and "
      "3-vs-4): {3,4} and {8,9} can NEVER fold directly");

  /* ---- the drive : seed wildcarded , re-serialize with current reps --- */
  std::printf("\n--- the drive (seed: wildcarded ref slots; re-serialize: "
              "slots = CURRENT reps) ---\n");
  std::vector<uintlen_t> rep(n);
  for (uintlen_t f = 0; f < n; ++f)
    rep[f] = f; // the identity seed map
  std::vector<uint64_t> keys(n);
  for (uintlen_t f = 0; f < n; ++f)
    keys[f] = dish_key(corpus, f, rep, slot_mode_t::wildcard);
  pin(keys[3] == keys[4] && keys[4] == keys[5] && keys[8] == keys[9] &&
          keys[0] == keys[1],
      "S1 the WILDCARDED seed keys: {3,4,5} share one key (the coarse "
      "proposal), {8,9} and {0,1} match, 2 stays unique");

  const std::vector<char> cand(n, 1); // all 10 dishes are dedupe candidates
  const uintlen_t round_cap = 8;      // the banner's "round cap declines" face

  std::vector<std::vector<uintlen_t>> rep_trace{};
  std::vector<bool> changed_trace{};
  uintlen_t sweeps = 0;
  bool changed = true;
  while (changed && sweeps < round_cap) {
    ++sweeps;
    changed = refine_by_keys(std::span<const uint64_t>(keys), cand, rep);
    changed_trace.push_back(changed);
    rep_trace.push_back(rep);
    std::printf("sweep %u: changed=%s   rep = %s\n", unsigned(sweeps),
                changed ? "YES" : "NO ", rep_str(rep).c_str());
    // the re-serialization : every ref slot reads the CURRENT rep of its
    // target -- a dish keyed on the REPRESENTATIVE , not its own reference
    for (uintlen_t f = 0; f < n; ++f)
      keys[f] = dish_key(corpus, f, rep, slot_mode_t::rep);
  }

  /* ---- the round trace , pinned against the hand derivation ----------- */
  const std::vector<uintlen_t> round1_hand{0, 0, 2, 3, 3, 3, 6, 6, 8, 8};
  const std::vector<uintlen_t> round2_hand{0, 0, 2, 3, 3, 5, 6, 6, 8, 8};
  pin(sweeps >= 2 && changed_trace[0] && rep_trace[0] == round1_hand,
      "R1 sweep 1 (wildcard seed): changed = YES, rep [0 0 2 3 3 3 6 6 8 8] "
      "== hand trace -- the wildcard PROPOSES 5 inside 3's class (heads are "
      "the lowest ids: rep-of-first-equal)");

  {
    // what the re-serialization did with ROUND 1's reps ( hand-checked ) :
    // slot(3)=rep(0)=0 , slot(4)=rep(1)=0 , slot(5)=rep(2)=2 ,
    // slot(8)=rep(3)=3 , slot(9)=rep(4)=3 -- the rep chain at work
    const std::vector<uintlen_t> slots{rep_trace[0][0], rep_trace[0][1],
                                       rep_trace[0][2], rep_trace[0][3],
                                       rep_trace[0][4]};
    std::vector<uint64_t> keys2(n);
    for (uintlen_t f = 0; f < n; ++f)
      keys2[f] = dish_key(corpus, f, rep_trace[0], slot_mode_t::rep);
    pin(slots == std::vector<uintlen_t>({0, 0, 2, 3, 3}) &&
            keys2[3] == keys2[4] && keys2[3] != keys2[5] &&
            keys2[8] == keys2[9],
        "R2 sweep 2 keys (re-serialized via reps): slot 3->rep(0)=0, "
        "4->rep(1)=0 (the rep chain! 1 folded into 0), 5->rep(2)=2, "
        "8->rep(3)=3, 9->rep(4)=3 -> key(3)==key(4) != key(5), "
        "key(8)==key(9)");
  }
  pin(sweeps == 3 && changed_trace.size() == 3 && changed_trace[0] &&
          changed_trace[1] && !changed_trace[2] && rep_trace[1] == round2_hand,
      "R3 sweep 2: changed = YES (the SPLIT of 5), rep [0 0 2 3 3 5 6 6 8 8]; "
      "sweep 3 changed = NO -- converged in exactly 3 sweeps (2 changing + 1 "
      "quiet), round cap 8 never reached");

  pin(rep == round2_hand,
      "F1 final rep == hand-derived [0 0 2 3 3 5 6 6 8 8] (the fixpoint the "
      "fold commits at)");
  pin(rep == oracle,
      "F2 final rep == my oracle, dish by dish (the kernel's fold matches the "
      "ground-truth string-equality grouping)");

  uintlen_t classes = 0;
  for (uintlen_t h = 0; h < n; ++h)
    classes += uintlen_t(rep[h] == h);
  pin(classes == 6,
      "F3 dedupe: 10 dishes fold to 6 kept recipes; class heads {0,2,3,5,6,8}");

  pin(rep[2] == 2 && rep[5] == 5,
      "F4 the near-identical dishes NEVER fold: 2 (one text step differs) and "
      "5 (one ref target differs) stay singleton at the fixpoint");

  pin(rep[4] == 3 && rawk[3] != rawk[4] && rep[9] == 8 && rawk[8] != rawk[9],
      "F5 the INDIRECT folds: 4 joins 3's class and 9 joins 8's class "
      "although their OWN raw keys differ -- each fold arrived through the "
      "rep chain (9's fold rode 4's fold, which rode 1's fold)");

  {
    // the idempotence face: one more round over the fixpoint keys is quiet
    std::vector<uintlen_t> rep2 = rep;
    const bool ch = refine_by_keys(std::span<const uint64_t>(keys), cand, rep2);
    pin(!ch && rep2 == rep,
        "I6 idempotence: one extra refine over the fixpoint keys answers "
        "changed = NO with the map unchanged");
  }

  {
    // serialization honesty: the 6 distinct canonical forms give exactly 6
    // distinct fixpoint keys ( no FNV-1a collision in this corpus )
    std::vector<uint64_t> fk(n);
    for (uintlen_t f = 0; f < n; ++f)
      fk[f] = dish_key(corpus, f, rep, slot_mode_t::rep);
    pin(distinct_count(fk) == 6,
        "H7 serialization honesty: 6 ground-truth classes give exactly 6 "
        "distinct fixpoint keys (my FNV-1a is injective on this corpus)");
  }

  std::printf("\nfinal classes (6): %s\n", classes_str(rep).c_str());
  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace twinmenu_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_twinmenu() ( the gate 's shape ) --
// same lift as the mailroute sibling .
using twinmenu_usage::run_twinmenu;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_twinmenu(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_twinmenu();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_TWINMENU_FILE_
