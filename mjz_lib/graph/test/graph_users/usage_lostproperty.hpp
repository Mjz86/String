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
#ifndef MJZ_GRAPH_USERS_USAGE_LOSTPROPERTY_FILE_
#define MJZ_GRAPH_USERS_USAGE_LOSTPROPERTY_FILE_

/* UX-study file ( task "lostproperty" ) : the airport lost-property desk
   relabeling its tags with mjz::graph_ns::opt_ns 's copy-closure family
   ( opt/escape.hpp ) , written by a FIRST-TIME user of the library ( no
   session context , only QUICKSTART.md + ALGO.md + the headers ) . Plain
   user code on purpose -- no macros , no main() .

   The desk ( all expectations hand-derived FIRST , below , before any
   library call was run -- the pins quote these derivations ) :

     Tags get COPIED ( tag B is a copy of tag A ) through chains : a
     clerk photographs a tag , the photo gets a new sticker , the sticker
     gets photocopied again ... Some items were finally HANDED BACK to
     their owners -- those items are the seeds , the live roots of the
     copy history . The question the desk asks : which CURRENT tags are
     still reachable from a handed-back item 's history ( the ESCAPED
     set -- copies still floating in the system ) , and which tags are
     orphaned ( nothing live ever copied them , nothing of theirs was
     ever copied by anything live ) .

   The kernel ( name + shape verified in opt/escape.hpp 's banner ) :
     calculate_copy_closure ( copy_src , copy_dst , seeds , n_vars )
   with copy_src/copy_dst the PARALLEL rows of the copy pairs ( pair i
   means " copy_dst[i] is a copy of copy_src[i] " ) . Per the banner ,
   the closure is " the seeds plus every var reachable from them through
   copy edges -- the same set a graph BFS from the seeds would collect "
   , the edges running src -> dst ( a copy is reachable FROM its source
   lineage , never the other way -- see the directionality pin L7 ) .
   The result is a 0/1 MASK over the n_vars tags ( a std::vector<char> ,
   not a set -- a first-timer surprise worth a trail note ) .

   The registry ( 10 tags , hand table -- derivations follow ) :
       0 SCARF     the scarf 's current tag        SEED ( handed back )
       1 SCARF-A   photocopy of tag 0
       2 SCARF-B   photocopy of tag 1
       3 UMBRELLA  the umbrella 's current tag    SEED ( handed back )
       4 TEDDY     the bear 's tag                 SEED ( handed back ;
                                                    NO copy pair ever
                                                    touches it )
       5 CASE-X    luggage claim tag X             CYCLE member
       6 CASE-Y    luggage claim tag Y             CYCLE member ( the
                                                    pair table carries
                                                    BOTH directions 5->6
                                                    and 6->5 )
       7 WALKIE    walkie-talkie tag               orphan chain head
       8 WALKIE-A  photocopy of tag 7              orphan dead end
       9 OLD-9     the scarf 's OLD tag           ANCESTOR of seed 0
                                                    ( one pair 9->0 :
                                                    the current tag 0
                                                    was copied FROM 9 )

   The copy-pair table ( 7 pairs , src -> dst , " dst is a copy of src " ) :
       p0 : 0 -> 1    the scarf tag photocopied
       p1 : 1 -> 2    ... and photocopied again
       p2 : 3 -> 5    the umbrella tag copied into claim tag X
       p3 : 5 -> 6    claim tag X copied into Y        <- cycle half
       p4 : 6 -> 5    claim tag Y copied back into X   <- cycle half
       p5 : 7 -> 8    the walkie tag copied once , then never again
       p6 : 9 -> 0    the scarf 's old tag copied INTO the current tag
   Seeds : { 0 , 3 , 4 } ( scarf , umbrella , teddy -- all handed back ) .

   HAND DERIVATION ( my own transitive walk over my own pair table ,
   done BEFORE the first library call ) -- the oracle for this file :
       start from seed 0 : reach 1 ( p0 ) , then 2 ( p1 )
       start from seed 3 : reach 5 ( p2 ) , then 6 ( p3 ) ;
         p4 leads back to 5 , already a member -- the cycle closes and
         the walk STOPS ( a visited set is the whole difference between
         a closure and an infinite loop )
       start from seed 4 : no pair mentions it -- the seed itself stays
     => ESCAPED  = { 0 , 1 , 2 , 3 , 4 , 5 , 6 }   ( 7 of 10 )
     => ORPHANED = { 7 , 8 , 9 }                   ( the complement )
   Tag 9 is the interesting one : 9 is the ANCESTOR of the live seed 0
   ( pair 9->0 ) , but the closure only follows src -> dst , so nothing
   ever reaches INTO 9 -- ancestors are not escaped , only descendants
   are . Tag 7 -> 8 is the required dead-end chain : an honest little
   chain , connected , and still 100% orphaned because nothing live ever
   touches it .

   Bonus face ( the second kernel in the file ) : scan_position_escapes
   ( args_of_site , arg_safe_of_site , alias ) -- the desk 's audit log .
   Each " inspection event " row lists the tags involved ; the parallel
   flag row marks per position 1 = " sealed / merely relayed " ( safe ,
   the tag was not observed ) and 0 = " read aloud " ( a human OBSERVED
   the tag -- the unsafe position of escape analysis ) . A missing flag
   row , or a missing flag , counts as UNSAFE : the analysis fails
   closed . Expected : an orphaned tag read aloud never fires ; an
   escaped tag read aloud fires ; an escaped tag sealed never fires ; a
   junk tag id is invisible .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble ( using namespace mjz +
       mjz::graph_ns ) is NOT enough for this family -- the escape
       kernels live in mjz::graph_ns::opt_ns ( the quickstart DOES
       warn about this one-namespace-deeper habit , which saved me a
       compile cycle -- but I ran the probe anyway to keep the honest
       error on record ) . g++ said :
         error: 'calculate_copy_closure' was not declared in this
         scope; did you mean
         'mjz::graph_ns::opt_ns::calculate_copy_closure'?
     * NO user callbacks in this family -- the two kernels take plain
       data rows only , so the quickstart 's famous noexcept wall never
       fired for me ( the closure kernel 's three lambdas are the
       library 's own , internal ) .
     * the closure answers a 0/1 MASK ( std::vector<char> of n_vars
       entries ) , not a set/list of members -- I expected a container
       of ids first and had to re-read the return type . Fine either
       way , but the banner never spells the return shape in words .
     * unlike the sibling usage_mailroute.hpp , I spell my own std
       includes ( <cstdio> / <string> / <vector> / <utility> ) -- the
       probes showed the lib chain pulls them transitively , but a
       first-timer should not have to bet on another header 's laundry
       list .
     * uintlen_t is uint64_t here -- printf wants %llu with a cast or
       -Wformat fires ( the mailroute report warned me ; they were
       right ) .
*/

#include "../../opt/escape.hpp" // the copy-closure family: escape faces

// std::printf
// std::string , std::to_string
// std::equal
// std::vector

namespace lostproperty_usage {

using namespace mjz::graph_ns::opt_ns; // see trail note #1
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- the registry : tag ids -> desk names + roles ( my own table ) ---- */
constexpr uintlen_t n_tags = 10;
constexpr uintlen_t seed_scarf = 0, seed_umbrella = 3, seed_teddy = 4;
constexpr uintlen_t tag_x = 5, tag_y = 6, tag_orphan_head = 7,
                    tag_orphan_tail = 8, tag_old = 9;
constexpr uintlen_t junk_tag = 9999; // a tag id that does not exist

inline const char *tag_name(uintlen_t v) {
  switch (v) {
  case 0:
    return "SCARF";
  case 1:
    return "SCARF-A";
  case 2:
    return "SCARF-B";
  case 3:
    return "UMBRELLA";
  case 4:
    return "TEDDY";
  case 5:
    return "CASE-X";
  case 6:
    return "CASE-Y";
  case 7:
    return "WALKIE";
  case 8:
    return "WALKIE-A";
  case 9:
    return "OLD-9";
  default:
    return "?";
  }
}

/* ---- the shared independent oracle ( my only ground truth ) ------------
   My own transitive walk over MY OWN pair table -- deliberately NOT the
   library 's face : mark the seeds , then walk the pairs forward ( src ->
   dst , " dst is a copy of src " ) until nothing new appears . Junk
   endpoints ( >= n_vars ) and junk seeds are skipped the way I , the desk
   clerk , would skip a sticker number that was never issued . */
inline std::vector<char> my_walk_closure(const std::vector<uintlen_t> &copy_src,
                                         const std::vector<uintlen_t> &copy_dst,
                                         const std::vector<uintlen_t> &seeds,
                                         uintlen_t n_vars) {
  std::vector<char> ali(n_vars, 0);
  std::vector<std::vector<uintlen_t>> next_of(n_vars);
  for (uintlen_t i = 0; i < copy_src.size() && i < copy_dst.size(); ++i)
    if (copy_src[i] < n_vars && copy_dst[i] < n_vars)
      next_of[copy_src[i]].push_back(copy_dst[i]);
  std::vector<uintlen_t> work{seeds};
  for (uintlen_t j = 0; j < work.size(); ++j) { // my own BFS queue
    const uintlen_t v = work[j];
    if (v >= n_vars || ali[v])
      continue;
    ali[v] = 1;
    for (uintlen_t w : next_of[v])
      if (!ali[w])
        work.push_back(w);
  }
  return ali;
}

// "0 1 2 3 4 5 6" -- the ids whose mask slot is set
inline std::string mask_str(const std::vector<char> &mask) {
  std::string s{};
  for (uintlen_t v = 0; v < mask.size(); ++v)
    if (mask[v]) {
      if (!s.empty())
        s += ' ';
      s += std::to_string(v);
    }
  return s.empty() ? "(empty)" : s;
}

inline int run_lostproperty() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== lostproperty: which tags still float after the hand-backs "
              "(first-time user of mjz::graph_ns::opt_ns) ===\n");

  /* ---- the desk 's own tables ( see the banner for the derivation ) ---- */
  const std::vector<uintlen_t> copy_src{
      seed_scarf, 1, seed_umbrella, tag_x, tag_y, tag_orphan_head, tag_old};
  const std::vector<uintlen_t> copy_dst{
      1, 2, tag_x, tag_y, tag_x, tag_orphan_tail, seed_scarf};
  const std::vector<uintlen_t> seeds{seed_scarf, seed_umbrella, seed_teddy};
  const char *pair_note[] = {"the scarf tag photocopied",
                             "... and photocopied again",
                             "umbrella tag copied into claim tag X",
                             "cycle half: X copied into Y",
                             "cycle half: Y copied back into X",
                             "orphan chain: copied once, then never again",
                             "ancestor edge: tag 0 copied FROM old tag 9"};

  std::printf("--- the registry: 10 tags, 7 copy pairs, 3 hand-backs ---\n");
  for (uintlen_t i = 0; i < copy_src.size(); ++i)
    std::printf("  p%llu: %2llu (%-8s) -> %2llu (%-8s)   %s\n",
                (unsigned long long)i, (unsigned long long)copy_src[i],
                tag_name(copy_src[i]), (unsigned long long)copy_dst[i],
                tag_name(copy_dst[i]), pair_note[i]);
  std::printf("  seeds (handed back):");
  for (uintlen_t s : seeds)
    std::printf(" %llu(%s)", (unsigned long long)s, tag_name(s));
  std::printf("\n");

  /* ---- the library call + my own walk , side by side ---------------- */
  const std::vector<char> escaped = calculate_copy_closure(
      copy_src, copy_dst, seeds, n_tags); // THE kernel under test
  const std::vector<char> hand = my_walk_closure(copy_src, copy_dst, seeds,
                                                 n_tags); // my oracle
  std::printf("  escaped (library): %s\n", mask_str(escaped).c_str());
  std::printf("  escaped (my walk): %s\n", mask_str(hand).c_str());
  std::printf("  orphaned        : %s\n",
              [&] {
                std::string s{};
                for (uintlen_t v = 0; v < escaped.size(); ++v)
                  if (!escaped[v]) {
                    if (!s.empty())
                      s += ' ';
                    s += std::to_string(v);
                  }
                return s;
              }()
                  .c_str());

  std::printf("--- the closure pins ( hand-derived BEFORE the call ) ---\n");
  {
    pin(escaped.size() == n_tags,
        "L0 build: the closure is a 10-slot 0/1 mask (n_vars slots, every "
        "value 0 or 1)");
    bool binary = true;
    for (char c : escaped)
      binary = binary && (c == 0 || c == 1);
    pin(binary, "L1 mask hygiene: every slot is exactly 0 or 1");

    const std::vector<char> derived{1, 1, 1, 1, 1, 1, 1, 0, 0, 0};
    pin(hand == derived,
        "L2 my own transitive walk over the pair table == the hand "
        "derivation {0,1,2,3,4,5,6} (oracle sanity)");
    pin(escaped == hand,
        "L3 library closure == my own walk (mask equality, the whole answer "
        "in one pin)");
    pin(escaped == derived,
        "L4 ESCAPED set == hand derivation {0,1,2,3,4,5,6}: 7 of 10 tags");

    uintlen_t ones = 0;
    for (char c : escaped)
      ones += (c != 0);
    pin(ones == 7, "L5 |escaped| == 7 (the count the clerk reports)");

    pin(escaped[0] && escaped[1] && escaped[2],
        "L6 the chain: the scarf lineage 0 -> 1 -> 2 is fully escaped (2 "
        "generations of photocopies)");
    pin(escaped[tag_x] && escaped[tag_y],
        "L7 the cycle: claim tags X=5 and Y=6 are BOTH escaped (pairs 5->6 "
        "AND 6->5 present; the closure terminates instead of looping)");
    pin(escaped[seed_teddy],
        "L8 an untouched seed stays a member: tag 4 (TEDDY, no copy pair "
        "touches it) is escaped -- a live root even with no copies");
    pin(!escaped[tag_old],
        "L9 directionality: OLD tag 9 (ancestor of seed 0, pair 9->0) is "
        "NOT escaped -- edges run src->dst only, ancestors never count");
    pin(!escaped[tag_orphan_head] && !escaped[tag_orphan_tail],
        "L10 the dead-end chain: walkie tags 7 -> 8 are connected but "
        "nowhere near a seed -- not escaped (the required orphan chain)");

    bool complement_ok = true;
    for (uintlen_t v = 0; v < n_tags; ++v)
      complement_ok =
          complement_ok && (escaped[v] == (v < 7 ? char(1) : char(0)));
    pin(complement_ok,
        "L11 ORPHANED == the complement == {7,8,9}: nothing else, no "
        "partials, no surprises");
  }

  std::printf("--- the degenerate days ( contracts from the banner ) ---\n");
  { // D1 : nobody was ever handed anything back
    const std::vector<uintlen_t> no_seeds{};
    const std::vector<char> none_ =
        calculate_copy_closure(copy_src, copy_dst, no_seeds, n_tags);
    bool all_zero = !none_.empty() && none_.size() == n_tags;
    for (char c : none_)
      all_zero = all_zero && (c == 0);
    pin(all_zero,
        "D1 empty seed row: the closure is empty (all 10 tags orphaned)");
  }
  { // D2 : one of the seed stickers is a typo beyond n_vars
    const std::vector<uintlen_t> typo_seeds{seed_scarf, junk_tag};
    const std::vector<char> typo =
        calculate_copy_closure(copy_src, copy_dst, typo_seeds, n_tags);
    pin(typo[0] && typo[1] && typo[2] && !typo[3] && !typo[4] && !typo[5] &&
            !typo[6] && !typo[7] && !typo[8] && !typo[9],
        "D2 junk seed 9999 (>= n_vars) skipped: closure of {0,9999} == "
        "closure of {0} == {0,1,2}");
  }
  { // D3 : pairs whose endpoints were never issued ( junk endpoints )
    const std::vector<uintlen_t> j_src{0, 0, 99, 1};
    const std::vector<uintlen_t> j_dst{3, 99, 1, 2};
    const std::vector<uintlen_t> j_seeds{0};
    const std::vector<char> junk =
        calculate_copy_closure(j_src, j_dst, j_seeds, 4);
    pin(junk.size() == 4 && junk[0] && junk[3] && !junk[1] && !junk[2],
        "D3 junk pair endpoints dropped: pairs (0,99),(99,1) vanish, closure "
        "of {0} is {0,3} -- no leak through junk, tags 1 and 2 stay orphaned");
  }

  /* ---- bonus : the audit log ( the second kernel , scan_position_escapes )
     " has any ESCAPED tag been observed at an unsafe position ? " -- rows
     are inspection events , flags mark sealed(1)/read-aloud(0) positions . */
  std::printf("--- the audit log: scan_position_escapes ( bonus face ) ---\n");
  { // S1 : an ordinary day -- nobody live was read aloud
    const std::vector<std::vector<uintlen_t>> events{{0, 8}, {2, 7}};
    const std::vector<std::vector<uintlen_t>> flags{{1, 0}, {1, 1}};
    const bool fired = scan_position_escapes(events, flags, escaped);
    pin(!fired,
        "S1 ordinary day: tag 0 (escaped) sealed + tag 8 (ORPHANED) read "
        "aloud + everything else sealed -> NO escape fires");
  }
  { // S2 : the compromised reading -- a live tag read aloud
    const std::vector<std::vector<uintlen_t>> events{{5, 8}};
    const std::vector<std::vector<uintlen_t>> flags{{0, 1}};
    const bool fired = scan_position_escapes(events, flags, escaped);
    pin(fired,
        "S2 compromised reading: claim tag X=5 (escaped, mid-cycle) read "
        "aloud at flag 0 -> an escape fires");
  }
  { // S3 : the ledger page whose flag column was lost ( fail closed )
    const std::vector<std::vector<uintlen_t>> events{{8}, {5}};
    const std::vector<std::vector<uintlen_t>> flags{{1}}; // row 1 MISSING
    const bool fired = scan_position_escapes(events, flags, escaped);
    pin(fired,
        "S3 fail closed: an event row with NO flag row counts all-unsafe -> "
        "tag 5 fires the scan");
  }
  { // S4 : the sealed vault + a sticker number that was never issued
    const std::vector<std::vector<uintlen_t>> events{{0, 1, 2, 3, 5, 6, 9},
                                                     {junk_tag}};
    const std::vector<std::vector<uintlen_t>> flags{{1, 1, 1, 1, 1, 1, 1}, {0}};
    const bool fired = scan_position_escapes(events, flags, escaped);
    pin(!fired,
        "S4 blind spots: every escaped tag SEALED (flag 1) + junk tag 999 "
        "read aloud -> invisible (junk operands never fire) -> NO escape");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace lostproperty_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_lostproperty() ( the gate 's shape ) --
// the same lift the sibling usage files need ( see mailroute 's own trail
// note about it ) .
using lostproperty_usage::run_lostproperty;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_lostproperty(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_lostproperty();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_LOSTPROPERTY_FILE_
