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
#ifndef MJZ_GRAPH_USERS_USAGE_GREENROOM_FILE_
#define MJZ_GRAPH_USERS_USAGE_GREENROOM_FILE_

/* UX-study file ( task "greenroom" ) : a film set 's gear across five
   scenes with mjz::graph_ns::opt_ns 's liveness family , written by a
   FIRST-TIME user of the library ( no session context , only
   QUICKSTART.md + ALGO.md + the liveness.hpp banner + one sibling
   example ) . Plain user code on purpose -- no macros , no main() .

   THE SCENARIO . One shooting day : five scenes ( blocks 0..4 in a
   linear chain 0->1->2->3->4 ) , five pieces of gear ( vars ) , and a
   shared locker whose slots two pieces of gear may share ONLY when
   they are never live -- needed on set -- at the same time . A scene
   is a row of sites : a site USES gear ( it must be on set now ) or
   CHECKS gear OUT ( a def : freshly issued from the locker , its live
   range STARTS after the def ) . Liveness walks the day BACKWARD :
   live_out(b) = the union of the successors ' live_in ; inside a
   scene the sites are scanned backward , a def KILLS , a use GENS .

   THE CAST ( var ids ) :
     0 CLAP  the clapperboard   entry def , used only in scene 1
     1 LANT  the hero lantern   entry def , used in EVERY scene
     2 FOG   the fog machine    def at site 1 ( scene 1 ) , used at site 2 (
   scene 2 ) , never again 3 MIST  the mist diffuser  def at site 5 ( scene 3 )
   , used at site 6 ( scene 4 ) , never again 4 BOOM  the boom mic       entry
   def , used scenes 1-4 ( not 5 ) ( entry defs = the gear already on set before
   the first site . )

   THE SHOOTING SCRIPT ( 10 sites , block ranges half-open ) :
     scene 1 ( 0..2 ) : s0 uses CLAP LANT BOOM ; s1 uses LANT , defs
       FOG ( checked out for scene 2 's fog effect )
     scene 2 ( 2..4 ) : s2 uses FOG LANT BOOM ; s3 uses LANT BOOM
     scene 3 ( 4..6 ) : s4 uses LANT BOOM ; s5 uses LANT , defs MIST
     scene 4 ( 6..8 ) : s6 uses MIST LANT BOOM ; s7 uses LANT
     scene 5 ( 8..10 ): s8 uses LANT ; s9 uses LANT and MIST -- but
       the MIST beat was CUT : skip_site[9] = 1 , the site is
       invisible to every reader ( the banner 's rule ) .

   HAND-DERIVED LIVENESS ( I walked MY OWN table backwards BEFORE any
   library call -- the descending sweep , scene 5 first . Round 1
   fixes everything on a linear chain ; round 2 changes nothing . ) :
     scene 5 : out {} -> s9 ( invisible ) ; s8 use LANT -> in {LANT}
     scene 4 : out {LANT} -> s7 use LANT ; s6 use MIST LANT BOOM -> in {LANT
   MIST BOOM} scene 3 : out {LANT MIST BOOM} -> s5 use LANT , def MIST ( kill
   backward ) ; s4 use LANT BOOM -> in {LANT BOOM} scene 2 : out {LANT BOOM} ->
   s3 use LANT BOOM ; s2 use FOG LANT BOOM -> in {LANT FOG BOOM} scene 1 : out
   {LANT FOG BOOM} -> s1 use LANT , def FOG ( kill backward ) ; s0 use CLAP LANT
   BOOM -> in {CLAP LANT BOOM} the pinned table ( live-in / live-out per scene )
   : scene 1 : in {CLAP LANT BOOM}   out {LANT FOG BOOM} scene 2 : in {LANT FOG
   BOOM}    out {LANT BOOM} scene 3 : in {LANT BOOM}        out {LANT MIST BOOM}
     scene 4 : in {LANT MIST BOOM}   out {LANT}
     scene 5 : in {LANT}             out {}  ( the day ends )
   ( the cut s9 keeps MIST out of scene 5 : an invisible site leaves
   no trace . )

   HAND-DERIVED INTERFERENCE ( my own pairwise table -- the oracle ) .
   The banner 's rules : two vars interfere when one is DEFINED at a
   site where the other is live ; entry defs additionally conflict
   with everything live INTO the entry scene AND pairwise with each
   other unconditionally ( the founding rule : an entry move that
   homes two of them together clobbers the sibling ) .
     entry phase ( live into scene 1 = {CLAP LANT BOOM} ) :
       CLAP-LANT , CLAP-BOOM , LANT-BOOM
     def sites :
       FOG 's def ( s1 ; live there {LANT FOG BOOM} ) -> FOG-LANT ,
         FOG-BOOM ( CLAP is already dead : its only use was s0 )
       MIST 's def ( s5 ; live there {LANT MIST BOOM} ) -> MIST-LANT
         , MIST-BOOM
   the expected CSR rows ( symmetric , duplicate-free , ASCENDING per
   row -- the catalog 's contract ) :
     0 CLAP -> [ 1 4 ]
     1 LANT -> [ 0 2 3 4 ]
     2 FOG  -> [ 1 4 ]
     3 MIST -> [ 1 4 ]
     4 BOOM -> [ 0 1 2 3 ]        ( 14 directed edges in total )

   THE LOCKER PLAN ( the complement of the interference ) : exactly 3
   of the 10 gear pairs may share a locker :
     FOG-MIST  ( the disjoint pair : FOG lives scenes 1-2 , MIST
                 scenes 3-4 -- never on set together )
     CLAP-FOG , CLAP-MIST ( CLAP is dead after scene 1 's take )
   and 7 pairs conflict ; LANT , live across ALL scenes , interferes
   with every other piece of gear -- it shares with nobody .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble does not reach this family : the
       liveness kernels ride mjz::graph_ns::opt_ns . g++ said so :
         error: 'calculate_block_liveness' was not declared in this
         scope; did you mean
         'mjz::graph_ns::opt_ns::calculate_block_liveness'?
     * none_v ( uintlen_t(-1) , " def = none " ) is named in the
       banner but NOWHERE does it say where it lives -- it rides
       opt/base.hpp . I first spelled uintlen_t(-1) in my probe ,
       then grepped for none_v .
     * block_liveness_t is a CHAR matrix ( vector<vector<char>> ) ,
       " the client 's own dense face " -- entries read as chars ,
       nonzero = live ( not bools , not a set API ) .
     * this family takes NO callbacks : the QUICKSTART 's
       callback-must-be-noexcept wall does not apply here -- two
       plain calls , no lambdas anywhere .
     * calculate_interference_rows takes NO successor rows : it
       reuses the liveness result ( the fixpoint IS the input ) , and
       it RETURNS the lib 's own CSR ( traversal_result_t ) :
       node_count() == n_vars , nodes_index BEGIN-only ( size ==
       node count ) , get_row_of(v) the row view .
     * skip_site is a mask over GLOBAL site ids ( not per scene ) :
       my cut beat s9 sits inside scene 5 's site range but the mask
       indexes the whole 10-site array .
     * max_rounds is a runaway guard with NO convergence flag
       returned -- fixpoint-vs-cap is unobservable from the result
       ( the banner admits exactly this weakness ) .
     * csr.hpp 's is_canon_graph(can_have_equal_edges) read INVERTED
       to me at first ( std::is_sorted 's comparator semantics
       tricked my eye ) ; a 3-line probe settled it : true tolerates
       duplicate targets , false demands strictly ascending rows --
       the name is honest . My rows are strictly ascending , both
       variants pass .
*/

#include "../../opt/liveness.hpp" // the liveness family ( opt_ns )

namespace greenroom_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the trail note above
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

// "CLAP" -- gear name for var id v
inline const char *gear_name(uintlen_t v) {
  static const char *const names[5] = {"CLAP", "LANT", "FOG", "MIST", "BOOM"};
  return v < 5 ? names[v] : "?";
}

// "{CLAP LANT BOOM}" -- a live set read out of the dense char matrix
inline std::string set_str(const std::vector<char> &row) {
  std::string s{"{"};
  bool first = true;
  for (uintlen_t v = 0; v < uintlen_t(row.size()); ++v)
    if (row[v]) {
      if (!first)
        s += ' ';
      first = false;
      s += gear_name(v);
    }
  return s + "}";
}

// the live var ids of one char row ( my own collector )
inline std::vector<uintlen_t> ids_of(const std::vector<char> &row) {
  std::vector<uintlen_t> out{};
  for (uintlen_t v = 0; v < uintlen_t(row.size()); ++v)
    if (row[v])
      out.push_back(v);
  return out;
}

// "[LANT BOOM]" -- one interference CSR row , by gear name
inline std::string row_str(const std::vector<uintlen_t> &row) {
  std::string s{"["};
  for (uintlen_t i = 0; i < uintlen_t(row.size()); ++i) {
    if (i)
      s += ' ';
    s += gear_name(row[i]);
  }
  return s + "]";
}

// one CSR row as ids ( get_row_of hands back a view : the forest is a
// named local here , so iterating the view is safe )
inline std::vector<uintlen_t> row_ids(const g::traversal_result_t<> &ig,
                                      uintlen_t v) {
  std::vector<uintlen_t> out{};
  for (uintlen_t t : ig.get_row_of(v))
    out.push_back(t);
  return out;
}

// my own membership test ( the oracle never asks the suspect )
inline bool has_id(const std::vector<uintlen_t> &xs, uintlen_t v) {
  for (uintlen_t x : xs)
    if (x == v)
      return true;
  return false;
}

inline int run_greenroom() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== greenroom: five scenes, five props, one shared locker "
              "(first-time user of mjz::graph_ns) ===\n");

  /* ---- the shooting script ( MY OWN tables , the whole input ) ---- */
  const std::vector<std::vector<uintlen_t>> succs{{1}, {2}, {3}, {4}, {}};
  const std::vector<std::pair<uintlen_t, uintlen_t>> scene_sites{
      {0, 2}, {2, 4}, {4, 6}, {6, 8}, {8, 10}};
  const std::vector<std::vector<uintlen_t>> site_args{
      {0, 1, 4}, {1},       {2, 1, 4}, {1, 4}, {1, 4},
      {1},       {3, 1, 4}, {1},       {1},    {1, 3}};
  const std::vector<uintlen_t> site_def{none_v, 2,      none_v, none_v, none_v,
                                        3,      none_v, none_v, none_v, none_v};
  const std::vector<char> site_skip{0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
  const uintlen_t n_vars = 5;
  const std::vector<uintlen_t> entry_defs{0, 1, 4}; // on set before site 0

  std::printf("--- the shooting script (5 scenes -> 10 sites) ---\n");
  std::printf("  scene 1 THE OLD BARN (0..2): s0 uses CLAP LANT BOOM; s1 uses "
              "LANT, checks out FOG\n");
  std::printf("  scene 2 THE FOGGY YARD (2..4): s2 uses FOG LANT BOOM; s3 uses "
              "LANT BOOM\n");
  std::printf("  scene 3 THE INTERROGATION ROOM (4..6): s4 uses LANT BOOM; s5 "
              "uses LANT, checks out MIST\n");
  std::printf(
      "  scene 4 THE REVEAL (6..8): s6 uses MIST LANT BOOM; s7 uses LANT\n");
  std::printf("  scene 5 DAWN ON THE ROOF (8..10): s8 uses LANT; s9 uses "
              "LANT+MIST (CUT: invisible site)\n");

  /* ---- kernel 1 : the backward sweep ---- */
  const block_liveness_t liv = calculate_block_liveness(
      succs, scene_sites, site_args, site_def, site_skip, n_vars, 16);

  std::printf("--- the backward sweep (live-in / live-out per scene) ---\n");
  for (uintlen_t b = 0; b < 5; ++b)
    std::printf("  scene %llu: live-in  %-24s live-out %s\n",
                (unsigned long long)(b + 1), set_str(liv.live_in[b]).c_str(),
                set_str(liv.live_out[b]).c_str());

  // S0 : the dense matrices are shaped nb x n_vars
  bool shape_ok = liv.live_in.size() == 5 && liv.live_out.size() == 5;
  for (uintlen_t b = 0; b < 5 && shape_ok; ++b)
    shape_ok = liv.live_in[b].size() == 5 && liv.live_out[b].size() == 5;
  pin(shape_ok, "S0 build: block_liveness_t is a 5x5 dense char matrix"
                " pair (live_in + live_out, 5 scenes x 5 gear)");

  // S1..S5 : the exact hand-derived live sets ( walked by ME , above )
  pin(ids_of(liv.live_in[0]) == std::vector<uintlen_t>{0, 1, 4} &&
          ids_of(liv.live_out[0]) == std::vector<uintlen_t>{1, 2, 4},
      "S1 scene 1 == hand: in {CLAP LANT BOOM} out {LANT FOG BOOM} (the"
      " backward walk kills FOG at s1, gens CLAP at s0)");
  pin(ids_of(liv.live_in[1]) == std::vector<uintlen_t>{1, 2, 4} &&
          ids_of(liv.live_out[1]) == std::vector<uintlen_t>{1, 4},
      "S2 scene 2 == hand: in {LANT FOG BOOM} out {LANT BOOM} (FOG's"
      " last use is s2)");
  pin(ids_of(liv.live_in[2]) == std::vector<uintlen_t>{1, 4} &&
          ids_of(liv.live_out[2]) == std::vector<uintlen_t>{1, 3, 4},
      "S3 scene 3 == hand: in {LANT BOOM} out {LANT MIST BOOM} (MIST"
      " checked out at s5, so it leaves in scene 4's live-in)");
  pin(ids_of(liv.live_in[3]) == std::vector<uintlen_t>{1, 3, 4} &&
          ids_of(liv.live_out[3]) == std::vector<uintlen_t>{1},
      "S4 scene 4 == hand: in {LANT MIST BOOM} out {LANT} (MIST and"
      " BOOM both dead after scene 4's takes)");
  pin(ids_of(liv.live_in[4]) == std::vector<uintlen_t>{1} &&
          ids_of(liv.live_out[4]) == std::vector<uintlen_t>{},
      "S5 scene 5 == hand: in {LANT} out {} (the day ends: nothing is"
      " live out of the last scene)");

  /* ---- the story extremes , pinned as single facts ---- */
  // X1 : CLAP , used only in scene 1 -- live into scene 1 , nowhere else
  bool clap_only = liv.live_in[0][0] != 0;
  for (uintlen_t b = 0; b < 5; ++b)
    clap_only = clap_only && !liv.live_out[b][0] && // never live-out
                (b == 0 || !liv.live_in[b][0]);     // never live-in later
  pin(clap_only, "X1 CLAP lives ONLY into scene 1 (its one use is s0):"
                 " back to the locker for the rest of the day");

  // X2 : LANT , live across ALL scenes ( the always-live extreme )
  bool lant_always = !liv.live_out[4][1]; // dead only out of the LAST scene
  for (uintlen_t b = 0; b < 5 && lant_always; ++b)
    lant_always = liv.live_in[b][1] && (b < 4 ? liv.live_out[b][1] : true);
  pin(lant_always, "X2 LANT is live across ALL five scenes (in every"
                   " live-in and every live-out but the last) -- the"
                   " always-live extreme, never back in the locker");

  // X3 : FOG -- live out of scene 1 / into scene 2 , nowhere else
  // ( trail note : my first compact of this scan clobbered its own live-in
  //   test with the live-out test a line later -- the gate 's [FAIL] diff
  //   caught MY oracle bug , the kernel was right . )
  bool fog_12 = liv.live_out[0][2] && !liv.live_in[0][2] && liv.live_in[1][2] &&
                !liv.live_out[1][2];
  for (uintlen_t b = 2; b < 5 && fog_12; ++b)
    fog_12 = !liv.live_in[b][2] && !liv.live_out[b][2];
  pin(fog_12, "X3 FOG lives scenes 1->2 only (def s1 kill, use s2 gen):"
              " dead before its checkout and after its last use");

  // X4 : MIST -- live out of scene 3 / into scene 4 , nowhere else ( the
  // cut s9 keeps it OUT of scene 5 : skip_site makes the site invisible )
  bool mist_34 = liv.live_out[2][3] && liv.live_in[3][3];
  for (uintlen_t b = 0; b < 5 && mist_34; ++b) {
    if (b != 2)
      mist_34 = !liv.live_out[b][3];
    if (b != 3)
      mist_34 = !liv.live_in[b][3];
  }
  pin(mist_34, "X4 MIST lives scenes 3->4 only; the CUT beat s9 (args"
               " {LANT MIST}, skip_site=1) keeps it dead in scene 5 --"
               " the invisible-site rule holds");

  // X5 : BOOM -- live scenes 1-4 , dead entering scene 5
  const bool boom_14 = liv.live_in[0][4] && liv.live_in[1][4] &&
                       liv.live_in[2][4] && liv.live_in[3][4] &&
                       !liv.live_in[4][4] && !liv.live_out[3][4];
  pin(boom_14, "X5 BOOM lives scenes 1-4 and is dead entering scene 5"
               "(last use s6): live_out[3] has no BOOM");

  /* ---- kernel 2 : the locker-conflict rows ---- */
  const auto ig = calculate_interference_rows(
      scene_sites, site_args, site_def, site_skip, liv, n_vars, 0, entry_defs);

  std::printf("--- the locker-conflict graph (interference rows) ---\n");
  std::vector<std::vector<uintlen_t>> rows_all{};
  for (uintlen_t v = 0; v < ig.node_count(); ++v) {
    rows_all.push_back(row_ids(ig, v));
    std::printf("  %-4s -> %s\n", gear_name(v), row_str(rows_all[v]).c_str());
  }

  pin(ig.node_count() == 5 && ig.edge_count() == 14 && ig.is_graph(),
      "I0 build: the interference CSR has 5 gear nodes, 14 directed"
      " edges (7 conflicting pairs x both directions), is_graph()");

  const std::vector<std::vector<uintlen_t>> hand_rows{
      {1, 4}, {0, 2, 3, 4}, {1, 4}, {1, 4}, {0, 1, 2, 3}};
  pin(rows_all == hand_rows,
      "I1 exact rows == my hand pairwise table: CLAP[1 4] LANT[0 2 3 4]"
      " FOG[1 4] MIST[1 4] BOOM[0 1 2 3]");

  // my own discipline scan : every row strictly ascending + duplicate-free
  bool asc_dupfree = true;
  for (uintlen_t v = 0; v < 5 && asc_dupfree; ++v)
    for (uintlen_t k = 1; k < uintlen_t(rows_all[v].size()); ++k)
      if (!(rows_all[v][k - 1] < rows_all[v][k]))
        asc_dupfree = false;
  pin(asc_dupfree, "I2 own scan: every row strictly ASCENDING and"
                   " duplicate-free (the catalog's CSR contract)");

  // my own symmetry scan : u in row(v) <=> v in row(u) , no self loops
  bool sym_selffree = true;
  for (uintlen_t v = 0; v < 5 && sym_selffree; ++v)
    for (uintlen_t u : rows_all[v])
      if (u == v)
        sym_selffree = false; // no self loop
      else if (!has_id(rows_all[u], v))
        sym_selffree = false; // the twin edge is missing
  pin(sym_selffree, "I3 own scan: rows are SYMMETRIC and self-loop-free"
                    " (exactly what a coloring kernel wants)");

  pin(ig.is_canon_graph(false),
      "I4 the lib's own strict checker agrees: is_canon_graph(false) =="
      " strictly-ascending sorted-unique rows");

  // the entry-defs founding rule : CLAP / LANT / BOOM pairwise conflict
  const bool entry_pairs = has_id(rows_all[0], 1) && has_id(rows_all[1], 0) &&
                           has_id(rows_all[0], 4) && has_id(rows_all[4], 0) &&
                           has_id(rows_all[1], 4) && has_id(rows_all[4], 1);
  pin(entry_pairs, "I5 the entry-defs pairwise rule fires: all three"
                   " on-set-before-scene-1 gear pairs conflict (CLAP-LANT,"
                   " CLAP-BOOM, LANT-BOOM -- the founding-bug rule)");

  /* ---- the locker plan ( the complement of the conflict graph ) ---- */
  std::vector<std::pair<uintlen_t, uintlen_t>> shareable{};
  for (uintlen_t a = 0; a < 5; ++a)
    for (uintlen_t b = a + 1; b < 5; ++b)
      if (!has_id(rows_all[a], b)) // rows are symmetric : one way is enough
        shareable.push_back({a, b});

  std::printf("--- the locker plan (non-interfering pairs share a slot) ---\n");
  std::printf("  FOG + MIST share one locker: FOG lives scenes 1-2, MIST "
              "scenes 3-4 -- never on set together\n");
  std::printf(
      "  CLAP can share with FOG or MIST (dead after scene 1's take)\n");
  std::printf("  LANT is live across ALL five scenes -- conflicts with "
              "everyone, shares with nobody\n");

  const bool fog_mist = !has_id(rows_all[2], 3) && !has_id(rows_all[3], 2);
  pin(fog_mist, "L1 the brief's disjoint pair: NO FOG-MIST edge either"
                " way -- they MUST share one locker");

  const std::vector<std::pair<uintlen_t, uintlen_t>> hand_shareable{
      {0, 2}, {0, 3}, {2, 3}};
  pin(shareable == hand_shareable,
      "L2 the full shareable set == hand table: exactly {CLAP-FOG,"
      " CLAP-MIST, FOG-MIST} -- 3 of the 10 gear pairs");

  pin(rows_all[1].size() == 4,
      "L3 LANT (always live) interferes with ALL four others: degree 4 =="
      " n_vars - 1 -- it shares a locker with nobody");

  pin(ig.edge_count() / 2 == 7 && shareable.size() == 3,
      "L4 the arithmetic closes: 7 conflicting pairs + 3 shareable =="
      " 10 gear pairs (edge_count 14 == 2 x 7, the symmetric count)");

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace greenroom_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_greenroom() ( the gate 's shape ) --
// the sibling usage files tuck their entries into namespaces , so a
// bare `run_greenroom()` in main() needs this lift .
using greenroom_usage::run_greenroom;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_greenroom(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_greenroom();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_GREENROOM_FILE_
