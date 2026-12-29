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
#ifndef MJZ_GRAPH_USERS_USAGE_DETOURMAP_FILE_
#define MJZ_GRAPH_USERS_USAGE_DETOURMAP_FILE_

/* UX-study file ( task "detourmap" ) : parade day -- some streets close ,
   the city needs the detour map -- with mjz::graph_ns::opt_ns 's region
   family ( calculate_skip_region / calculate_loop_member_flags /
   calculate_dead_node_remap ) , written by a FIRST-TIME user of the
   library ( no session context , only QUICKSTART.md + ALGO.md + the
   headers ) . Plain user code on purpose -- no macros , no main() .

   The street grid ( 9 blocks , 9 one-way streets + 1 torn map entry ,
   drawn on paper FIRST -- every expectation below was hand-derived
   BEFORE any library call was run ; the pins quote these derivations ) :

       0 (DEPOT) -----> 4 (NORTH DETOUR) -----> 6 (FAR END)
          |                 ^    \
          v                 |     \-- none_v   (a TORN entry: junk)
       5 (SOUTH DETOUR) ----+------> 7 (LIVE SPUR)
         ( 5 -> 4 and 5 -> 7 )

       the CLOSED PARADE LOOP :  1 --> 2 --> 3 --> 1
                                    ( header 1 , body {2,3} )
                                    |
                                    v
                                    8 (DEAD SPUR: fed ONLY by block 2)

   Hand-derivations ( mine , before running anything ) :
     * reachable from the depot with the loop {1,2,3} closed :
         0 -> 4 -> 6 ; 0 -> 5 -> 4 ( again ) ; 0 -> 5 -> 7
         => reachable = { 0 , 4 , 5 , 6 , 7 }   mask [1 0 0 0 1 1 1 1 0]
         ( nothing steps INTO a closed block , and 8 's only in-street is
           2 -> 8 , so 8 dies with the loop ) .
     * in-loop = { 1 , 2 , 3 } ( header forced in , body row {2,3} )
         mask [0 1 1 1 0 0 0 0 0] .
     * dead ( complement of the flood ) = { 1 , 2 , 3 , 8 } : the closed
       loop plus the starved spur 8 .
     * the compaction map : survivors renumber in ascending source order
         0->0 , 4->1 , 5->2 , 6->3 , 7->4 ; dead -> none_v ; count 5 .
         the compacted streets : depot'{1',2'} , north'{3'} ,
         south'{1',4'} , far'{} , spur'{} .
     * bonus : if the parade loop swallowed the depot ITSELF ( seed = a
       closed block ) , no seed ever enters -- the whole map dies
       ( all-zero mask , the empty-entries early-out ) .

   The oracle is MY OWN BFS over MY OWN successor table with the closed
   set removed -- the ground-truth reachable mask , compared byte-for-byte
   against calculate_skip_region 's answer .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble ( using namespace mjz + mjz::graph_ns )
       is NOT enough for this family -- the kernels live in
       mjz::graph_ns::opt_ns . QUICKSTART 's 40 lines DO warn about the
       one-deeper namespace , I just wrote the preamble from muscle
       memory before re-reading it ; g++ said so :
         error: 'calculate_skip_region' was not declared in this scope;
         did you mean 'mjz::graph_ns::opt_ns::calculate_skip_region'?
     * the seeds argument is ` const auto & ` -- a braced {0} literal
       does NOT deduce ; it must be a real range :
         error: no matching function for call to
         'calculate_skip_region(std::vector<std::vector<long unsigned
         int> >&, <brace-enclosed initializer list>, std::vector<char>&)'
         note: couldn't deduce template parameter 'auto:155'
     * ALGO.md 's line anchors drifted : it cites the three kernels at
       lines 58 / 136 / 163 , the header has them at 56 / 126 / 154 .
     * the region family takes RAW successor rows ( no CSR build on my
       side , no callback , no noexcept wall ) -- junk targets and
       none_v holes are tolerated and filtered INSIDE the kernel . the
       ONLY face-to-face wall was the two compile errors above .
     * the banner 's " the flood 's own seed may sit on a skipped
       block " sentence reads ambiguously against the code : the code
       DROPS a skip-marked seed ( it never enters , mask stays empty )
       -- pinned as the bonus fact below .
*/

#include "../../opt/region.hpp" // the region family: skip flood + loop
                                // mask + dead-node remap

namespace detourmap_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the trail note above
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own BFS oracle ( the only ground truth I trust ) ----------
   a plain queue BFS over MY successor table : seeds that are out of
   range or closed are never marked , a closed or junk target is never
   stepped into -- exactly the paper derivation , zero library code . */
inline std::vector<char>
my_bfs_mask(const std::vector<std::vector<uintlen_t>> &rows,
            const std::vector<uintlen_t> &seeds,
            const std::vector<char> &closed) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<char> reach(n, 0);
  std::vector<uintlen_t> queue{};
  for (const uintlen_t s : seeds)
    if (s < n && !closed[s] && !reach[s]) {
      reach[s] = 1;
      queue.push_back(s);
    }
  for (uintlen_t qi = 0; qi < queue.size(); ++qi) {
    const uintlen_t u = queue[qi];
    for (const uintlen_t v : rows[u])
      if (v < n && !closed[v] && !reach[v]) {
        reach[v] = 1;
        queue.push_back(v);
      }
  }
  return reach;
}

// "[1 0 0 0 1 1 1 1 0]" -- a 0/1 mask over all blocks
inline std::string mask_str(const std::vector<char> &m) {
  std::string s{"["};
  for (uintlen_t b = 0; b < uintlen_t(m.size()); ++b) {
    if (b)
      s += ' ';
    s += m[b] ? '1' : '0';
  }
  return s + "]";
}

// the block names for the readable demo
inline const char *block_name(const uintlen_t b) {
  switch (b) {
  case 0:
    return "DEPOT";
  case 1:
    return "PARADE-LOOP header";
  case 2:
    return "PARADE-LOOP body";
  case 3:
    return "PARADE-LOOP body";
  case 4:
    return "NORTH DETOUR";
  case 5:
    return "SOUTH DETOUR";
  case 6:
    return "FAR END";
  case 7:
    return "LIVE SPUR";
  case 8:
    return "DEAD SPUR";
  default:
    return "?";
  }
}

inline int run_detourmap() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== detourmap: parade day, the compacted detour map "
              "(first-time user of mjz::graph_ns) ===\n");

  /* ---- the street grid : 9 blocks , 9 one-way streets + 1 torn entry
     rows are RAW successor rows ( the family 's own contract -- no CSR
     build on my side ) :
        row 0 ( depot )  : {4,5}
        row 1 ( loop hdr ): {2}          row 2 ( loop body ): {3,8}
        row 3 ( loop body): {1}          row 4 ( north )    : {6, none_v}
        row 5 ( south )  : {4,7}         rows 6,7,8        : {}
     the closed set : {1,2,3} ( the parade loop ) . the seeds : {0} . */
  std::printf("--- the street grid: 9 blocks, the parade loop closes "
              "{1,2,3} ---\n");
  const std::vector<std::vector<uintlen_t>> rows{
      {4, 5},      // 0 depot
      {2},         // 1 loop header
      {3, 8},      // 2 loop body ( feeds the dead spur 8 )
      {1},         // 3 loop body ( back street to the header )
      {6, none_v}, // 4 north detour (+ the torn junk entry)
      {4, 7},      // 5 south detour
      {},          // 6 far end
      {},          // 7 live spur
      {}};         // 8 dead spur ( fed only by block 2 )
  const std::vector<char> closed{0, 1, 1, 1, 0, 0, 0, 0, 0};
  const std::vector<uintlen_t> seeds{0}; // the depot

  // my own row scan ( sanity : what I wrote is what I meant )
  {
    uintlen_t entries = 0;
    for (const auto &row : rows)
      entries += uintlen_t(row.size());
    pin(rows.size() == 9 && entries == 10 && rows[4].size() == 2 &&
            rows[4][1] == none_v,
        "D0 build: 9 blocks, 10 successor entries = 9 one-way streets + "
        "1 torn none_v entry in block 4's row (own scan of my rows)");
  }

  // the oracle : MY OWN BFS over MY adjacency, closed set removed
  const std::vector<char> oracle = my_bfs_mask(rows, seeds, closed);
  const std::vector<uintlen_t> hand_reachable{0, 4, 5, 6, 7};
  {
    bool matches = oracle.size() == 9;
    for (uintlen_t b = 0; b < uintlen_t(oracle.size()); ++b)
      matches = matches &&
                oracle[b] ==
                    char(std::find(hand_reachable.begin(), hand_reachable.end(),
                                   b) != hand_reachable.end());
    pin(matches, "D1 oracle: my own BFS (closed {1,2,3} removed) marks exactly "
                 "{0,4,5,6,7} -- the ground-truth reachable mask");
    std::printf("      my BFS oracle : %s\n", mask_str(oracle).c_str());
  }

  /* ---- kernel 1 : calculate_skip_region -- the skip-mask flood -------
     the contract ( read off the header banner ) : from every entry seed
     , walk the successor rows and mark every block reachable WITHOUT
     crossing a skipped block ; rows are RAW ( junk tolerated ) . my
     derivation says exactly [1 0 0 0 1 1 1 1 0] . */
  std::printf("--- who is still reachable from the depot? "
              "(calculate_skip_region) ---\n");
  const std::vector<char> reach = calculate_skip_region(rows, seeds, closed);
  {
    pin(reach == oracle,
        "D2 the flood answers my oracle byte-for-byte (9-entry mask, "
        "library vs my own BFS)");
    const std::vector<char> hand_mask{1, 0, 0, 0, 1, 1, 1, 1, 0};
    pin(reach == hand_mask,
        "D3 exact mask == hand derivation [1 0 0 0 1 1 1 1 0]: reachable "
        "= {0,4,5,6,7}, the closed loop {1,2,3} and the starved spur 8 "
        "are all cut off");
    pin(reach[4] && reach[6],
        "D4 the torn none_v entry in block 4's row is not stepped into "
        "(junk tolerated: block 6 still reached, nothing out of range)");
    pin(reach[0],
        "D5 the depot itself survives its own flood (the entry seed is "
        "marked)");
    std::printf("      library flood : %s\n", mask_str(reach).c_str());
  }

  /* ---- kernel 2 : calculate_loop_member_flags -- the in-loop mask ----
     the contract : the member row is the body WITHOUT the header ( the
     lib 's natural-loop row ) plus the header id ; the header is a
     member even when the row is empty . the parade loop 1->2->3->1 :
     header 1 , body row {2,3} -> in_loop = {1,2,3} . */
  std::printf("--- the in-loop mask (header 1, body row {2,3}) ---\n");
  const std::vector<char> in_loop =
      calculate_loop_member_flags(9, 1, std::vector<uintlen_t>{2, 3});
  {
    const std::vector<char> hand_loop{0, 1, 1, 1, 0, 0, 0, 0, 0};
    pin(in_loop == hand_loop,
        "D6 in-loop mask == hand derivation [0 1 1 1 0 0 0 0 0]: header "
        "1 flagged though the body row excludes it (the "
        "header-even-when-excluded rule)");
    pin(in_loop[2] && !reach[2],
        "D7 required inclusion: block 2 is INSIDE the closed loop -- "
        "loop-flagged AND unreachable from the depot");
    pin(!reach[8] && !in_loop[8] && !closed[8],
        "D8 required inclusion: block 8 is the fully dead spur -- not "
        "reachable, not in the loop, not closed (its only in-street is "
        "2->8, so nothing reaches it once the loop closes)");
    bool dead_ok = true;
    for (uintlen_t b = 0; b < 9; ++b)
      dead_ok =
          dead_ok && (!reach[b] == (b == 1 || b == 2 || b == 3 || b == 8));
    pin(dead_ok, "D9 the dead set (complement of the flood) == {1,2,3,8}: the "
                 "closed loop plus the starved spur");
    std::printf("      in-loop mask  : %s\n", mask_str(in_loop).c_str());
  }

  /* ---- kernel 3 : calculate_dead_node_remap -- the compaction map ----
     the contract : survivors -> dense ids in ASCENDING source order ,
     dead -> none_v ; the count is the remapped universe 's size ; the
     CALLER owns the rewrites ( which record carries a node id is my
     knowledge ) . survivors = the reachable mask , so 0->0 , 4->1 ,
     5->2 , 6->3 , 7->4 ; 1,2,3,8 -> none_v ; count 5 . */
  std::printf("--- the compaction: dead blocks drop, survivors renumber "
              "(calculate_dead_node_remap) ---\n");
  const auto [remap, alive] = calculate_dead_node_remap(reach);
  {
    const std::vector<uintlen_t> hand_remap{0, none_v, none_v, none_v, 1,
                                            2, 3,      4,      none_v};
    pin(remap == hand_remap && alive == 5,
        "D10 remap == hand derivation [0,-1,-1,-1,1,2,3,4,-1] with count "
        "5: survivors {0,4,5,6,7} renumber in ascending source order");
    pin(none_v == uintlen_t(-1) && remap[1] == none_v && remap[2] == none_v &&
            remap[3] == none_v && remap[8] == none_v,
        "D11 every dead block maps to none_v == uintlen_t(-1): the "
        "closed loop {1,2,3} and the starved spur 8 all drop");
  }
  for (uintlen_t b = 0; b < 9; ++b)
    std::printf("      block %llu (%-19s) -> %s\n", (unsigned long long)b,
                block_name(b),
                remap[b] == none_v
                    ? "DEAD (none_v)"
                    : ("survivor #" + std::to_string(remap[b])).c_str());

  // the caller-owned rewrite : apply remap to the survivors' rows myself
  {
    std::vector<std::vector<uintlen_t>> compacted(alive);
    for (uintlen_t b = 0; b < uintlen_t(rows.size()); ++b)
      if (remap[b] != none_v)
        for (const uintlen_t t : rows[b])
          if (t < uintlen_t(rows.size()) && remap[t] != none_v)
            compacted[remap[b]].push_back(remap[t]);
    const std::vector<std::vector<uintlen_t>> hand_compacted{
        {1, 2}, // 0' depot -> north' , south'
        {3},    // 1' north -> far'
        {1, 4}, // 2' south -> north' (again) , live spur'
        {},     // 3' far end
        {}};    // 4' live spur
    bool in_range = true;
    for (uintlen_t b = 0; b < uintlen_t(compacted.size()); ++b)
      for (const uintlen_t t : compacted[b])
        in_range = in_range && t < alive;
    pin(compacted == hand_compacted && in_range,
        "D12 the caller-owned rewrite lands: the compacted map is "
        "depot'{1',2'}, north'{3'}, south'{1',4'}, far'{}, spur'{} -- "
        "every retargeted id < 5, the torn/closed/dead targets dropped");
    std::printf("      compacted map ( %llu blocks ) : depot'{1',2'} "
                "north'{3'} south'{1',4'} far'{} spur'{}\n",
                (unsigned long long)alive);
  }

  /* ---- bonus : the parade swallows the depot itself -------------------
     seed = block 1 , a CLOSED block : per the code the seed never enters
     ( the banner 's seed-on-skip sentence reads ambiguous against this )
     -- the empty-entries early-out answers the all-dead map . */
  std::printf("--- bonus: if the parade loop swallowed the depot itself "
              "---\n");
  {
    const std::vector<char> dead_map =
        calculate_skip_region(rows, std::vector<uintlen_t>{1}, closed);
    bool all_zero = true;
    for (const char c : dead_map)
      all_zero = all_zero && !c;
    pin(all_zero && dead_map.size() == 9,
        "D13 (bonus) a closed seed floods nothing: all-zero mask -- the "
        "whole map dies (skip-marked seeds never enter the walk)");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace detourmap_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_detourmap() ( the gate 's shape ) --
// the same first-timer discovery mailroute 's trail note records : a
// bare run_detourmap() in main() does not see the namespaced entry
// without the lift .
using detourmap_usage::run_detourmap;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_detourmap(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_detourmap();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_DETOURMAP_FILE_
