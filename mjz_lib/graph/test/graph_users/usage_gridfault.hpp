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
#ifndef MJZ_GRAPH_USERS_USAGE_GRIDFAULT_FILE_
#define MJZ_GRAPH_USERS_USAGE_GRIDFAULT_FILE_

/* UX-study file ( task "gridfault" , graph family dom.hpp ) : a city
   power-grid audit , written by a FIRST-TIME user of the library ( no
   session context ; only QUICKSTART.md + ALGO.md + the header itself ) .
   Plain user code on purpose -- no macros , no main() , nothing printed
   by run_gridfault() ( the TUI frame below renders the scenario ) .

   SCENARIO . Substation SUB feeds districts over directed lines . A
   pole whose failure cuts power to a neighborhood is exactly a
   ( strict ) dominator of that neighborhood : every path from the
   entry crosses it . One district chain hangs off a single bridge
   line , a ring feeds a harbor district twice , one district hangs
   off a single ring pole , and one island district is deliberately
   disconnected ( the unreachable contract ) .

   THE GRID ( invented FIRST -- every fact below was derived BY HAND
   before any library call ran ; a /tmp path-enumeration oracle of my
   own double-checked the tables before they were pinned ) :
     0 SUB  1 BRIDGE  2 OLDTOWN  3 MILL  4 RINGN  5 RINGS
     6 HARBOR  7 CAMPUS  8 ISLAND  9 PORT
     lines ( u -> v ) :
       0->1  ( substation feeds the bridge )
       1->2  2->3                       the bridge chain ( ONE line )
       3->7  6->7                        CAMPUS has two long feeds
       0->4  0->5  4->5  5->4            the ring , two substation feeds
       4->6  5->6                        HARBOR fed by BOTH ring poles
       4->9                              PORT 's only line : RINGN 's drop
     ( 8 ISLAND : no lines at all -- the dead node )
   => 10 nodes , 12 arcs .

   HAND DERIVATION 1 -- single-entry idoms ( entry = SUB 0 ) .
   Walk every path set from 0 and intersect :
     idom ( 0 ) = 0        ( the entry is its own parent -- header writes
                             immediate_dominators[entry]=entry at line 85 )
     idom ( 1 ) = 0   BRIDGE 's only pred is SUB
     idom ( 2 ) = 1   every path to OLDTOWN crosses BRIDGE
     idom ( 3 ) = 2   ...and OLDTOWN 's pole
     idom ( 4 ) = 0   preds { 0 , 5 } -- the ring closes the second feed ,
                      so no ring pole dominates the other ; common = SUB
     idom ( 5 ) = 0   preds { 0 , 4 } , same ring argument
     idom ( 6 ) = 0   preds { 4 , 5 } : the two ring feeds share only SUB
     idom ( 7 ) = 0   preds { 3 , 6 } : feed A = 0-1-2-3-7 ,
                      feed B = 0-(4|5)-6-7 ; common = SUB only
     idom ( 8 ) = none_v   ( uintlen_t ( -1 ) : the catalog + the arena
                      init both say unreached nodes KEEP the sentinel )
     idom ( 9 ) = 4   PORT 's only pred is RINGN
   full strict-dominator sets ( chain minus self ) :
     0:{}  1:{0}  2:{0,1}  3:{0,1,2}  4:{0}  5:{0}  6:{0}  7:{0}  8:{}
     9:{0,4}
   HAND DERIVATION 2 -- the audit answers .
     districts with a single point of failure pole :
       OLDTOWN ( 2 ) : chain 2<-1<-0 , pole SPOF = BRIDGE
       MILL ( 3 )    : chain 3<-2<-1<-0 , pole SPOFs = BRIDGE + OLDTOWN
       PORT ( 9 )    : chain 9<-4<-0 , pole SPOF = RINGN
     districts with NO pole SPOF ( only the substation itself ) :
       HARBOR ( 6 ) and CAMPUS ( 7 ) : idom = SUB directly .
     where each SPOF pole appears in the dominator lists ( exactly ) :
       BRIDGE ( 1 ) strictly dominates { 2 , 3 } and nothing else ;
       OLDTOWN ( 2 ) strictly dominates { 3 } ;
       RINGN ( 4 ) strictly dominates { 9 } ;
       RINGS ( 5 ) , HARBOR , CAMPUS , MILL , ISLAND dominate nothing .
     dominator forest ( children rows , parent array minus self / none ,
       built in node order so each row lists children ascending ) :
       0 : { 1 , 4 , 5 , 6 , 7 }   1 : { 2 }   2 : { 3 }   4 : { 9 }
       3,5,6,7,8,9 : {}      => 10 nodes , 8 edges ; ISLAND has no parent
       ( none ) and never appears as a child .
   HAND DERIVATION 3 -- the multi-entry storm drill ( entries { 0 , 5 } :
     the mobile generator hooks in at RINGS ) . The from-entries face
     adds a SYNTHETIC ROOT = node_count ( 10 ) with arcs to the entries
     , runs the kernel , rewrites idom==root to SELF , truncates to 10 .
   Intersecting paths from { root , 0 , 5 } :
     idom = 0 0 1 2 4 5 6 7 none 4
     nodes 4,5,6,7 are dominated ONLY by the virtual root -- after the
     rewrite each answers idom == itself ( its own dominator-forest
     root ) ; the bridge chain keeps every SPOF ; PORT still answers
     to RINGN ; ISLAND keeps none_v . Drill forest : children 0:{1} ,
     1:{2} , 2:{3} , 4:{9} -> 10 nodes , 4 edges .
     sanity : entries { 0 } alone must reproduce the single-entry
     table verbatim ( root rewrite makes SUB its own idom again ) .

   FACTS PINNED BELOW ( every one checked against the kernels at run
   time ; run_gridfault returns the FAILED count ) : graph shape +
   inverse rows , all 10 idoms , the 6 chosen chains , all 10 strict
   sets , all 10 pole rosters , the forest ( counts + every children
   row ) , the single-entry-equivalence of from_entries{0} , all 10
   drill idoms , the drill self-root roster {0,4,5,6,7} , the drill
   forest rows , the unreachable -1 contract ( twice ) , and pure-run
   determinism ( each kernel run twice , results compared ) .

   First-timer trail notes ( kept where they were hit ) :
     * ALGO.md greps cleanly for "dom.hpp" and names every face with
       line numbers -- the catalog carried me ; the header itself has
       ZERO comment banners ( the catalog is the only doc ) .
     * the dominator family is NOT callback-driven -- dom.hpp takes
       plain ( edge , pred ) forests . No noexcept-lambda arity wall
       here ( unlike the QUICKSTART 's general warning ) .
     * the by-ref / by-value overload pair : calculate_dominators_from_
       entry ( ret& , entry , ... ) vs ( entry , ... ) -> vector -- the
       4-arg one APPENDS ( and carves its 8-words-per-node arena out of
       the caller 's vector -- ret grows to 8n then shrinks back ) .
     * the arena trick is invisible to me ( good ) but the debug-only
       asserts mean junk rows are MY responsibility : is_graph() is
       the only guard I get in release , so I called it first .
     * make_inv() row order : preds come out in ascending SOURCE order
       ( the builder scans rows in node order ) -- I pinned that
       instead of assuming sorted-ness .
     * none_v lives in graph/opt/base.hpp , one namespace deeper --
       the third preamble line is what reaches it ( QUICKSTART is
       right about this ) . BUT : the preamble is NOT self-sufficient
       -- with only dom.hpp included , the line
       "using namespace mjz::graph_ns::opt_ns;" dies with :
       error: 'opt_ns' is not a namespace-name
       ( the namespace is DECLARED by the opt headers , not by the
       graph umbrella ; so I include ../../opt/base.hpp to spell the
       sentinel , exactly where the QUICKSTART says it lives ) .
     * the deprecated calculate_dominators_given_sorted_sccs_from_entry
       carries MJZ_DEPRECATED_R ; my -Wall build never warned because I
       simply never called it -- I only noticed reading the header .
     * my own arithmetic slips while pinning ( the gates caught both ) :
       I first wrote children(4)={} in the audit-forest table ( the 9
       belongs under RINGN ) , and I "derived" 3 drill-forest edges
       where the four parent entries 1,2,3,9 plainly make 4 -- the
       FAILED gates flagged exactly those two facts . that is what
       pins are FOR .
     * uintlen_t is 64-bit here ; -Wsign-conversion made me cast every
       loop bound I wrote against .size() -- my own noise , not lib 's .
*/

#include "../../dom.hpp"      /* calculate_dominators_from_entry ,
                            calculate_dominators_from_entries ,
                            make_dominator_forest_given_dominators */
#include "../../opt/base.hpp" /* none_v -- the sentinel the dom
                                   contracts speak in ( see the trail
                                   note above : the namespace itself
                                   rides this include ) */

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

namespace gridfault_usage {

/* ---- my hand tables ( the only ground truth ) ---- */
inline const std::vector<std::vector<uintlen_t>> k_gf_succ = {
    {1, 4, 5}, // 0 SUB   -> BRIDGE , RINGN , RINGS
    {2},       // 1 BRIDGE -> OLDTOWN ( the single line )
    {3},       // 2 OLDTOWN -> MILL
    {7},       // 3 MILL -> CAMPUS
    {5, 6, 9}, // 4 RINGN -> RINGS , HARBOR , PORT
    {4, 6},    // 5 RINGS -> RINGN , HARBOR ( the ring )
    {7},       // 6 HARBOR -> CAMPUS
    {},        // 7 CAMPUS
    {},        // 8 ISLAND ( dead )
    {}};       // 9 PORT
inline const std::vector<std::vector<uintlen_t>> k_gf_preds = {
    {}, {0}, {1}, {2}, {0, 5}, {0, 4}, {4, 5}, {3, 6}, {}, {4}};
inline const std::vector<uintlen_t> k_gf_idoms = {0, 0, 1, 2,      0,
                                                  0, 0, 0, none_v, 4};
inline const std::vector<std::vector<uintlen_t>> k_gf_strict = {
    {}, {0}, {0, 1}, {0, 1, 2}, {0}, {0}, {0}, {0}, {}, {0, 4}};
inline const std::vector<std::vector<uintlen_t>> k_gf_roster = {
    {1, 2, 3, 4, 5, 6, 7, 9}, // 0 SUB dominates all reachable others
    {2, 3},                   // 1 BRIDGE
    {3},                      // 2 OLDTOWN
    {},                       // 3 MILL
    {9},                      // 4 RINGN
    {},                       // 5 RINGS
    {},                       // 6 HARBOR
    {},                       // 7 CAMPUS
    {},                       // 8 ISLAND
    {}};                      // 9 PORT
inline const std::vector<std::vector<uintlen_t>> k_gf_children = {
    {1, 4, 5, 6, 7}, {2}, {3}, {}, {9}, {}, {}, {}, {}, {}};
inline const std::vector<std::vector<uintlen_t>> k_gf_chains = {
    {2, 1, 0},    // OLDTOWN
    {3, 2, 1, 0}, // MILL
    {9, 4, 0},    // PORT
    {6, 0},       // HARBOR
    {7, 0},       // CAMPUS
    {8}};         // ISLAND ( dead : stops at itself , no parent )
inline const std::vector<uintlen_t> k_gf_drill_idoms = {0, 0, 1, 2,      4,
                                                        5, 6, 7, none_v, 4};
inline const std::vector<std::vector<uintlen_t>> k_gf_drill_children = {
    {1}, {2}, {3}, {}, {9}, {}, {}, {}, {}, {}};
inline const std::vector<uintlen_t> k_gf_drill_roots = {0, 4, 5, 6, 7};
inline constexpr uintlen_t k_gf_nodes = 10;
inline int g_gf_checks = 0; // total pinned facts of the last run

/* ---- tiny helpers ( mine ) ---- */
inline void gf_check(bool ok, int &fails) noexcept {
  ++g_gf_checks;
  if (!ok)
    ++fails;
}
inline bool gf_eq(const std::vector<uintlen_t> &a,
                  const std::vector<uintlen_t> &b) noexcept {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin());
}
inline std::vector<uintlen_t> gf_row(const traversal_result_t<> &f,
                                     uintlen_t i) {
  auto r = f.get_row_of(i);
  return std::vector<uintlen_t>(r.begin(), r.end());
}
/* idom chain climbed from v : v , idom(v) , ... , entry ; stops at the
   entry self-parent or at the none sentinel ( dead node ) */
inline std::vector<uintlen_t> gf_chain(const std::vector<uintlen_t> &idoms,
                                       uintlen_t v) {
  std::vector<uintlen_t> ch{v};
  for (;;) {
    const uintlen_t p = idoms.at(ch.back());
    if (p == none_v || p == ch.back())
      break;
    ch.push_back(p);
  }
  return ch;
}
inline std::vector<uintlen_t> gf_sorted(std::vector<uintlen_t> v) {
  std::sort(v.begin(), v.end());
  return v;
}

/* ---- the TUI face : 10 frames , 24 lines x 80 cols each ---- */
inline constexpr const char *gf_c_reset = "\x1b[0m";
inline constexpr const char *gf_c_entry = "\x1b[93m"; // bright yellow
inline constexpr const char *gf_c_spof = "\x1b[91m";  // bright red
inline constexpr const char *gf_c_risk = "\x1b[31m";  // red (at risk)
inline constexpr const char *gf_c_safe = "\x1b[92m";  // bright green
inline constexpr const char *gf_c_ring = "\x1b[96m";  // bright cyan
inline constexpr const char *gf_c_dead = "\x1b[90m";  // gray
inline constexpr const char *gf_c_title = "\x1b[97m"; // bright white
inline constexpr const char *gf_c_note = "\x1b[33m";  // yellow text

inline constexpr const char *k_gf_tok[k_gf_nodes] = {
    "[ SUB 0 ]",    "[ BRIDGE 1 ]", "[ OLDTOWN 2 ]", "[ MILL 3 ]",
    "[ RINGN 4 ]",  "[ RINGS 5 ]",  "[ HARBOR 6 ]",  "[ CAMPUS 7 ]",
    "[ ISLAND 8 ]", "[ PORT 9 ]"};
/* the physical map ( hand-drawn , every arc drawn exactly once ) */
inline constexpr const char *k_gf_map[13] = {
    "                         [ SUB 0 ]",
    "                     /       |       \\",
    "                v            v              v",
    "         [ BRIDGE 1 ]   [ RINGN 4 ]<==>[ RINGS 5 ]",
    "              |            |    \\       |",
    "              |            |     \\      |",
    "              v            v      \\     v",
    "  [ OLDTOWN 2 ]   [ PORT 9 ]   [ HARBOR 6 ]",
    "        |                                |",
    "        v                                v",
    "  [ MILL 3 ]------------------------>[ CAMPUS 7 ]",
    "",
    "  [ ISLAND 8 ]  dead node: no lines in or out"};

/* pad to EXACTLY 80 visible columns ( ANSI SGR runs do not count ) */
inline void gf_put(std::string &out, const std::string &content) {
  std::string line;
  uintlen_t visible = 0;
  bool in_esc = false, esc_used = false, truncated = false;
  for (char ch : content) {
    if (in_esc) {
      line += ch;
      if (ch == 'm')
        in_esc = false;
      continue;
    }
    if (ch == '\x1b') {
      line += ch;
      in_esc = true;
      esc_used = true;
      continue;
    }
    if (visible >= uintlen_t(80)) {
      truncated = true;
      break;
    }
    line += ch;
    ++visible;
  }
  if (truncated && esc_used)
    line += gf_c_reset;
  out += line;
  for (; visible < uintlen_t(80); ++visible)
    out += ' ';
  out += '\n';
}
/* wrap every node token of one map line with its frame color */
inline std::string gf_map_line(uintlen_t row, const char *const *colors) {
  const std::string base{k_gf_map[row]};
  std::string r;
  for (std::size_t i = 0; i < base.size();) {
    bool matched = false;
    for (uintlen_t t = 0; t < k_gf_nodes; ++t) {
      const std::string tok{k_gf_tok[t]};
      if (base.compare(i, tok.size(), tok) == 0) {
        if (colors[t])
          r += std::string(colors[t]) + tok + gf_c_reset;
        else
          r += tok;
        i += tok.size();
        matched = true;
        break;
      }
    }
    if (!matched) {
      r += base[i];
      ++i;
    }
  }
  return r;
}
inline std::string gf_cell(const char *color, const std::string &txt) {
  return std::string(color) + txt + gf_c_reset;
}
} // namespace gridfault_usage
/* forward decl : the TUI 's PASS frame calls the live audit */
inline int run_gridfault();

/* ---- the 10-frame TUI walk of the same scenario ---- */
inline void tui_gridfault_frame(uintlen_t frame, std::string &out) {
  using namespace gridfault_usage;
  const uintlen_t f = frame % uintlen_t(10);
  /* the PASS frame re-runs the live audit ONCE for its badge */
  const int live_fails = (f == 9) ? run_gridfault() : -1;
  const char *colors[k_gf_nodes] = {};
  const char *subtitle = "";
  const char *panel[7] = {"", "", "", "", "", "", ""};

  switch (f) {
  case 0: /* the starting picture */
    colors[0] = gf_c_entry;
    colors[8] = gf_c_dead;
    subtitle =
        "frame 0 : the city grid -- 10 nodes , 12 directed lines , entry = SUB";
    panel[0] = " the audit question : which poles , if they fail ,";
    panel[1] = " cut power to a whole district ?";
    panel[2] = " answer = the DOMINATORS of that district :";
    panel[3] = " every path from the entry SUB crosses them .";
    panel[4] = " derived by hand FIRST , kernel answers pinned in";
    panel[5] = " run_gridfault() ( 0 failures = exit code 0 ) .";
    panel[6] = " walking the dominator tree next ...";
    break;
  case 1: /* the bridge chain */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    subtitle =
        "step 1 -- the BRIDGE : one line feeds OLDTOWN -> MILL ( idoms 1,2,3 )";
    panel[0] = " dominator tree , step 1 -- the bridge chain :";
    panel[1] = "   SUB 0";
    panel[2] = "   +- BRIDGE 1 ....... SPOF ( bright red )";
    panel[3] = "       +- OLDTOWN 2 ... SPOF of MILL ( red )";
    panel[4] = "           +- MILL 3";
    panel[5] = " derived : every path SUB->OLDTOWN and SUB->MILL";
    panel[6] = " crosses BRIDGE . idoms : 2<-1<-0 , 3<-2<-1<-0 .";
    break;
  case 2: /* the ring */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_ring;
    colors[5] = gf_c_ring;
    subtitle = "step 2 -- the RING : two substation feeds , RINGN <=> RINGS ( "
               "idoms 4,5 )";
    panel[0] = " step 2 -- the ring ( two feeds ) :";
    panel[1] = "   SUB 0";
    panel[2] = "   +- BRIDGE 1 -> OLDTOWN 2 -> MILL 3";
    panel[3] = "   +- RINGN 4 <==> RINGS 5 ( both cyan )";
    panel[4] = " derived : each ring pole is reachable the other";
    panel[5] = " way round the ring , so neither dominates the";
    panel[6] = " other : idom ( 4 ) = idom ( 5 ) = SUB only .";
    break;
  case 3: /* HARBOR */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_ring;
    colors[5] = gf_c_ring;
    colors[6] = gf_c_safe;
    subtitle = "step 3 -- HARBOR : fed only through the ring , but TWICE ( "
               "idom 6 = 0 )";
    panel[0] = " step 3 -- HARBOR 6 ( fed only via the ring ) :";
    panel[1] = "   SUB 0  +- RINGN 4 , RINGS 5";
    panel[2] = "   +- HARBOR 6 ( green : no SPOF pole )";
    panel[3] = " derived : paths SUB->RINGN->HARBOR and";
    panel[4] = " SUB->RINGS->HARBOR share only SUB itself .";
    panel[5] = " idom ( HARBOR ) = SUB => NO single point of";
    panel[6] = " failure pole . ( pinned : strict set { 0 } )";
    break;
  case 4: /* CAMPUS */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_ring;
    colors[5] = gf_c_ring;
    colors[6] = gf_c_safe;
    colors[7] = gf_c_safe;
    subtitle = "step 4 -- CAMPUS : two long feeds ( via MILL and via HARBOR ) "
               "-> idom 7 = 0";
    panel[0] = " step 4 -- CAMPUS 7 ( two long feeds ) :";
    panel[1] = "   feed A : SUB->BRIDGE->OLDTOWN->MILL->CAMPUS";
    panel[2] = "   feed B : SUB->( RINGN | RINGS )->HARBOR->CAMPUS";
    panel[3] = " derived : the feeds share only SUB => idom = SUB ,";
    panel[4] = " NO SPOF pole . the bridge chain does NOT reach";
    panel[5] = " far enough to own CAMPUS ( strict set { 0 } ) .";
    panel[6] = " green : audited , safe from any single pole .";
    break;
  case 5: /* PORT */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_spof;
    colors[5] = gf_c_ring;
    colors[6] = gf_c_safe;
    colors[7] = gf_c_safe;
    colors[9] = gf_c_risk;
    subtitle = "step 5 -- PORT : its only line is RINGN 's drop ( idom 9 = 4 )";
    panel[0] = " step 5 -- PORT 9 ( one line off the ring ) :";
    panel[1] = "   +- RINGN 4 ( turns bright red : a SPOF )";
    panel[2] = "       +- PORT 9";
    panel[3] = " derived : PORT 's only pred is RINGN , so every";
    panel[4] = " path crosses it : idom ( PORT ) = RINGN . the";
    panel[5] = " ring saves HARBOR but NOT PORT -- one drop ,";
    panel[6] = " one single point of failure ( strict { 0 , 4 } ) .";
    break;
  case 6: /* ISLAND */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_spof;
    colors[5] = gf_c_ring;
    colors[6] = gf_c_safe;
    colors[7] = gf_c_safe;
    colors[8] = gf_c_dead;
    colors[9] = gf_c_risk;
    subtitle = "step 6 -- ISLAND : no lines in or out -> idom = none ( "
               "uintlen_t(-1) )";
    panel[0] = " step 6 -- ISLAND 8 ( off-grid district ) :";
    panel[1] = "   derived : no line enters ISLAND , ever .";
    panel[2] = "   header contract : unreached nodes keep the";
    panel[3] = "   uintlen_t ( -1 ) sentinel -- not SUB , not self .";
    panel[4] = "   the forest predicate drops idom == none :";
    panel[5] = "   ISLAND is a lone root with an empty row ,";
    panel[6] = "   and never appears as anyone 's child .";
    break;
  case 7: /* the storm drill */
    colors[0] = gf_c_entry;
    colors[5] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_ring;
    colors[6] = gf_c_safe;
    colors[7] = gf_c_safe;
    colors[8] = gf_c_dead;
    colors[9] = gf_c_risk;
    subtitle = "step 7 -- STORM DRILL : the mobile generator hooks in at RINGS "
               "( entry { 0 , 5 } )";
    panel[0] = " drill ( calculate_dominators_from_entries { 0 , 5 } ) :";
    panel[1] = "   the face adds a synthetic root = node_count ( 10 ) ,";
    panel[2] = "   runs the kernel , rewrites idom==root to SELF .";
    panel[3] = " derived + verified : RINGN , RINGS , HARBOR , CAMPUS";
    panel[4] = "   become their OWN roots ( no dominator at all ) ;";
    panel[5] = "   the bridge chain keeps every SPOF ; PORT still";
    panel[6] = "   answers to RINGN ; ISLAND still answers none_v .";
    break;
  case 8: /* the full tree */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_spof;
    colors[5] = gf_c_ring;
    colors[6] = gf_c_safe;
    colors[7] = gf_c_safe;
    colors[8] = gf_c_dead;
    colors[9] = gf_c_risk;
    subtitle = "step 8 -- the full dominator tree + the SPOF audit ( all hand "
               "facts pinned )";
    panel[0] = " full dominator tree ( single entry SUB ) :";
    panel[1] = "   SUB 0";
    panel[2] = "   +- BRIDGE 1  [ SPOF : OLDTOWN , MILL ]";
    panel[3] = "   |   +- OLDTOWN 2 [ SPOF : MILL ] -> MILL 3";
    panel[4] = "   +- RINGN 4  [ SPOF : PORT ] -> PORT 9";
    panel[5] = "   +- RINGS 5";
    panel[6] = "   +- HARBOR 6 ( no SPOF )  +- CAMPUS 7 ( no SPOF )";
    break;
  default: /* the PASS frame */
    colors[0] = gf_c_entry;
    colors[1] = gf_c_spof;
    colors[2] = gf_c_spof;
    colors[3] = gf_c_risk;
    colors[4] = gf_c_spof;
    colors[5] = gf_c_ring;
    colors[6] = gf_c_safe;
    colors[7] = gf_c_safe;
    colors[8] = gf_c_dead;
    colors[9] = gf_c_risk;
    subtitle = "final -- the verified audit : every derived fact checked "
               "against dom.hpp";
    {
      /* the badge is LIVE : it re-runs the audit and reports its verdict */
      panel[0] = " audit complete -- the pinned verdict :";
      panel[1] = "   SPOF poles : BRIDGE , OLDTOWN , RINGN .";
      panel[2] = "   safe districts : HARBOR , CAMPUS ( idom = SUB ) .";
      panel[3] = "   unreachable ISLAND : idom = none_v , lone root .";
      panel[4] = "   storm drill : ring+harbor+campus lose all their";
      panel[5] = "   dominators ; the bridge chain keeps every SPOF .";
      panel[6] =
          live_fails == 0
              ? "   \x1b[92mevery hand-derived fact matched the kernels "
                ".\x1b[0m"
              : "   \x1b[91mmismatches found -- see run_gridfault() .\x1b[0m";
    }
    break;
  }

  /* line 0 : title bar */
  gf_put(out, std::string(gf_c_title) +
                  "=== GRIDFAULT : city power-grid dominator audit === frame " +
                  std::to_string(f) + "/10 ===" + gf_c_reset);
  /* line 1 : subtitle */
  gf_put(out, std::string(gf_c_note) + subtitle + gf_c_reset);
  /* lines 2..14 : the map , node boxes colored per frame */
  for (uintlen_t m = 0; m < 13; ++m)
    gf_put(out, gf_map_line(m, colors));
  /* line 15 : separator */
  gf_put(out,
         "----------------------------------------------------------------");
  /* lines 16..22 : the panel */
  for (uintlen_t p = 0; p < 7; ++p)
    gf_put(out, std::string(panel[p]));
  /* line 23 : footer ( fixed text : the frame function must stay a
     pure function of the frame index -- no global state in it ) */
  std::string foot = " dom.hpp : from_entry + from_entries + dominator_forest "
                     "| the gridfault audit";
  if (f == 9) {
    foot = live_fails == 0
               ? "\x1b[92m[ PASS ] all facts verified , 0 failures\x1b[0m"
               : "\x1b[91m[ FAIL ] mismatch count : " +
                     std::to_string(live_fails) + "\x1b[0m";
  }
  gf_put(out, foot);
}

/* the audit itself : every hand fact vs the kernels ; returns FAILED
   count ( 0 = all verified ) */
inline int run_gridfault() {
  using namespace gridfault_usage;
  int fails = 0;
  g_gf_checks = 0;

  /* fixed data , built once -- no randomness , no time , no locale */
  traversal_result_t<> g = make_basic_forest(k_gf_succ);
  traversal_result_t<> preds = g.make_inv();

  /* 1. the grid is what I invented ( rows verbatim , inverse rows in
     ascending-source order , the shape checks ) */
  gf_check(g.is_graph(), fails);
  gf_check(g.node_count() == k_gf_nodes, fails);
  gf_check(g.edge_count() == uintlen_t(12), fails);
  for (uintlen_t i = 0; i < k_gf_nodes; ++i) {
    gf_check(gf_eq(gf_row(g, i), k_gf_succ[i]), fails);
    gf_check(gf_eq(gf_row(preds, i), k_gf_preds[i]), fails);
  }

  /* 2. single-entry idoms ( the main audit ) */
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry(uintlen_t(0), g, preds);
  for (uintlen_t v = 0; v < k_gf_nodes; ++v)
    gf_check(idoms[v] == k_gf_idoms[v], fails);

  /* 3. the idom-parent chains of the chosen districts */
  gf_check(gf_eq(gf_chain(idoms, 2), k_gf_chains[0]), fails); // OLDTOWN
  gf_check(gf_eq(gf_chain(idoms, 3), k_gf_chains[1]), fails); // MILL
  gf_check(gf_eq(gf_chain(idoms, 9), k_gf_chains[2]), fails); // PORT
  gf_check(gf_eq(gf_chain(idoms, 6), k_gf_chains[3]), fails); // HARBOR
  gf_check(gf_eq(gf_chain(idoms, 7), k_gf_chains[4]), fails); // CAMPUS
  gf_check(gf_eq(gf_chain(idoms, 8), k_gf_chains[5]), fails); // ISLAND

  /* 4. every strict-dominator set ( chain minus self , as a set ) */
  for (uintlen_t v = 0; v < k_gf_nodes; ++v) {
    std::vector<uintlen_t> ch = gf_chain(idoms, v);
    ch.erase(ch.begin());
    gf_check(gf_eq(gf_sorted(ch), k_gf_strict[v]), fails);
  }

  /* 5. the pole rosters : pole p appears in the dominator lists of
     exactly the derived nodes */
  for (uintlen_t p = 0; p < k_gf_nodes; ++p) {
    std::vector<uintlen_t> roster;
    for (uintlen_t v = 0; v < k_gf_nodes; ++v) {
      std::vector<uintlen_t> ch = gf_chain(idoms, v);
      ch.erase(ch.begin());
      if (std::find(ch.begin(), ch.end(), p) != ch.end())
        roster.push_back(v);
    }
    gf_check(gf_eq(roster, k_gf_roster[p]), fails);
  }

  /* 6. the dominator forest ( children rows + counts ) */
  const traversal_result_t<> forest =
      make_dominator_forest_given_dominators(idoms);
  gf_check(forest.node_count() == k_gf_nodes, fails);
  gf_check(forest.edge_count() == uintlen_t(8), fails);
  for (uintlen_t i = 0; i < k_gf_nodes; ++i)
    gf_check(gf_eq(gf_row(forest, i), k_gf_children[i]), fails);

  /* 7. from_entries with the single entry reproduces the audit
     verbatim ( the root rewrite makes SUB its own idom again ) */
  const std::vector<uintlen_t> idoms_e = calculate_dominators_from_entries(
      std::vector<uintlen_t>{uintlen_t(0)}, g);
  gf_check(gf_eq(idoms_e, idoms), fails);

  /* 8. the storm drill : entries { SUB , RINGS } */
  const std::vector<uintlen_t> drill = calculate_dominators_from_entries(
      std::vector<uintlen_t>{uintlen_t(0), uintlen_t(5)}, g);
  for (uintlen_t v = 0; v < k_gf_nodes; ++v)
    gf_check(drill[v] == k_gf_drill_idoms[v], fails);
  std::vector<uintlen_t> drill_roots;
  for (uintlen_t v = 0; v < k_gf_nodes; ++v)
    if (drill[v] == v)
      drill_roots.push_back(v);
  gf_check(gf_eq(drill_roots, k_gf_drill_roots), fails);
  const traversal_result_t<> drill_forest =
      make_dominator_forest_given_dominators(drill);
  gf_check(drill_forest.node_count() == k_gf_nodes, fails);
  gf_check(drill_forest.edge_count() == uintlen_t(4), fails);
  for (uintlen_t i = 0; i < k_gf_nodes; ++i)
    gf_check(gf_eq(gf_row(drill_forest, i), k_gf_drill_children[i]), fails);

  /* 9. the unreachable contract ( pinned by name , both faces ) */
  gf_check(idoms[k_gf_nodes - 2] == none_v, fails);
  gf_check(drill[k_gf_nodes - 2] == none_v, fails);

  /* 10. pure-run determinism : same input , same bytes out */
  const std::vector<uintlen_t> idoms2 =
      calculate_dominators_from_entry(uintlen_t(0), g, preds);
  const std::vector<uintlen_t> drill2 = calculate_dominators_from_entries(
      std::vector<uintlen_t>{uintlen_t(0), uintlen_t(5)}, g);
  gf_check(gf_eq(idoms2, idoms), fails);
  gf_check(gf_eq(drill2, drill), fails);

  return fails;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_gridfault(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_gridfault();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_GRIDFAULT_FILE_
