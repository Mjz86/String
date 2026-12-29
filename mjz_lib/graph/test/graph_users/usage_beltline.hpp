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
#ifndef MJZ_GRAPH_USERS_USAGE_BELTLINE_FILE_
#define MJZ_GRAPH_USERS_USAGE_BELTLINE_FILE_

/* UX-study file ( task "beltline" ) : a packaging line that runs a loop of
   6 stations, two product programs with per-lot ( per-iteration ) array
   accesses with AFFINE subscripts, against mjz::graph_ns 's dependence
   family, written by a FIRST-TIME user of the library ( no session
   context, only QUICKSTART.md + ALGO.md + the headers ) . Plain user code
   on purpose -- no macros, no main() .

   Question A -- the GCD direction test on affine subscripts ( the kernel
   gcd_dependence_impossible ) , Question B -- the minimal loop
   distribution ( calculate_dependence_distribution ) .

   All expectations below were hand-derived FIRST, before any library call
   was run ( a /tmp probe then confirmed them ; where the probe DISAGREED
   with the documented contract it is reported as a numbered worry, not
   patched -- hard rule ) .

   THE LINE : one loop over lots i = 0 .. N-1 ; the body has 6 stations
   s0..s5 . two product programs share the stations :

     P1 "twin belt" ( day shift ) :
       s0 ALIGN   : reads  pos[i+1]   ( belt state lookahead )
                    writes trace[i]   ( the lot 's trace note )
       s1 CHARGE  : writes feed[i]
       s2 PRESS-A : reads  feed[i] ; reads coat[i]
       s3 PRESS-B : writes trace[i]   ( overwrites s0's note )
                    writes slot[2i+1]
       s4 PAINT   : reads  slot[2i+6] ; writes coat[i+1]
       s5 SEAL    : writes pos[i]
     P2 "night batch" ( night shift ) :
       s1 CHARGE  : writes box[3i+1]
       s2 PRESS-A : writes tag[4i]
       s4 PAINT   : reads  box[6i+5]
       s5 SEAL    : reads  tag[6i+2]

   MY OWN GCD ARITHMETIC ( the kernel 's banner model : two accesses
   a . I + ca and b . I + cb of one array, one SHARED lot index I ;
   delta = cb - ca ; the streams " meet " when ( a - b ) . I = delta has
   an integer solution -- the kernel answers impossible == !meet ) :

     G1  feed[i]    ( s1 write ) vs feed[i]    ( s2 read  ) :
         ( 1 - 1 ) . i = 0 - 0  ->  0 = 0 , true EVERY lot -> the streams
         meet every lot : not provably disjoint -> carried candidate ,
         order s1 before s2 . kernel expects FALSE .
     G2  slot[2i+1] ( s3 write ) vs slot[2i+6] ( s4 read  ) :
         ( 2 - 2 ) . i = 6 - 1  ->  0 = 5 , never -> disjoint ( bonus :
         2i+1 is odd , 2i+6 even -- never equal for ANY i , j ) . kernel
         expects TRUE -> the two presses can take SEPARATE lanes .
     G3  box[3i+1]  ( s1 write ) vs box[6i+5]  ( s4 read  ) :
         ( 3 - 6 ) . i = 5 - 1  ->  -3i = 4  ->  i = -4/3 , no integer
         lot -> disjoint ( bonus : gcd ( 3 , 6 ) = 3 cannot divide 4 ,
         so no CROSS-lot solution exists either ) . kernel TRUE .
     G4  tag[4i]    ( s2 write ) vs tag[6i+2]  ( s5 read  ) :
         ( 4 - 6 ) . i = 2 - 0  ->  -2i = 2  ->  i = -1 , an integer
         OUTSIDE the lot window [ 0 , N ) -- the pure affine model
         ignores bounds , so the test stays conservative : not provably
         disjoint -> order s2 before s5 . kernel expects FALSE .
     G5  coat[i]    ( s2 read  ) vs coat[i+1]  ( s4 write ) :
         ( 1 - 1 ) . i = 1 - 0  ->  0 = 1 , never the same lot -> kernel
         TRUE ( same-lot disjoint ) . BUT the carry is CROSS-lot : s2
         reads coat[i] in lot i , which s4 wrote in lot i-1 ( s4 paints
         coat[(i-1)+1] ) -> a REAL loop-carried flow dependence with the
         LATER station feeding the EARLIER one -> the backward edge
         s4 -> s2 , the one dependence that can never be split across
         two loops . ( the kernel 's single shared index vector cannot
         see cross-lot carries -- the classic direction test uses TWO
         iteration variables . trail note / worry #2 . )

   MY STATEMENT-ORDER DEPENDENCE GRAPH ( x must happen before y ; hand-
   normalized, flow / anti / output / carried alike -- the banner says
   the client owns this normalization ) :

     s1 -> s2   flow on feed[i] ( G1 )                        forward
     s2 -> s5   flow on tag     ( G4 , conservative )         forward
     s0 -> s3   output on trace[i] ( the slot must carry s3 's
               value last -- s0 's note is overwritten )       forward
     s4 -> s2   carried flow on coat ( G5 , cross-lot )      BACKWARD

   rows ( row s = the statements s 's execution depends on ) :
     row0 : {}      row1 : {}      row2 : { 1 , 4 }
     row3 : { 0 }   row4 : {}      row5 : { 2 }

   MY OWN BACKWARD-EDGE SCAN : exactly one backward edge 4 -> 2 ( dep 4
   > statement 2 ) ; it forbids every cut strictly between s2 and s4 ,
   positions ( 2 , 4 ] = { 3 , 4 } ; allowed cuts { 1 , 2 , 5 } .
   THE MINIMAL LOOP DISTRIBUTION ( cut at every allowed position ,
   maximal split ) , hand-assigned BEFORE any call :

     lanes { s0 } | { s1 } | { s2 , s3 , s4 } | { s5 }
     segment ids [ 0 , 1 , 2 , 2 , 2 , 3 ]

   validity, by hand : the backward edge 's endpoints s2 , s4 share lane
   2 ; every forward edge crosses lanes forward ( lane order == station
   order ) ; every allowed cut { 1 , 2 , 5 } is a boundary .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble ( using namespace mjz + mjz::graph_ns ) is
       NOT enough for this family -- the dependence kernels live in
       mjz::graph_ns::opt_ns . g++ said so ( my first probe, before any
       line of this file compiled ) :
         error: 'calculate_dependence_distribution' was not declared
         in this scope; did you mean
         'mjz::graph_ns::opt_ns::calculate_dependence_distribution'?
       ( the same wall mailroute hit ; the warning exists in QUICKSTART
       prose but NOT in its two-line preamble code block . )
     * THE BIG ONE ( hit while hand-tracing the kernel source to predict
       its output BEFORE running it ) : calculate_dependence_distribution
       's final loop ( opt/dependence.hpp:108 ) increments segment_id AT
       forbidden cut positions :
           if (statement && cut_forbidden[statement]) segment_id++;
       -- the INVERSE of its own banner 's numbered contract ( point 1 :
       " every backward edge stays inside one segment " ) and of ALGO.md
       ( " segment ids assign by ascending non-forbidden cuts " ) . my
       hand-trace of the LITERAL code on my rows predicted
       [ 0 , 0 , 0 , 1 , 2 , 2 ] ( it cuts exactly at the forbidden 3 , 4
       and glues the allowed 1 , 2 , 5 -- splitting the carried pair
       s2 / s4 that the contract says must stay whole ) , and the probe
       confirmed it exactly . i do NOT patch the library ( hard rule ) :
       my own oracle below implements the documented rule and is the
       answer of record ; the kernel 's raw output is pinned against my
       hand-trace of its literal algorithm instead -- the divergence is
       worry #1 in the report .
       ( POST-ROUND RESOLUTION : the maintainer verified worry #1 by
       reading the kernel and CONCURS -- the final walk cut at the
       FORBIDDEN positions . the CUT-INVERSION fix landed in
       opt/dependence.hpp the same session ( the s17 fuzz oracle flipped
       with it ) , so the kernel now agrees with this file 's own oracle :
       the B4/B5 pins below were re-pointed at the corrected kernel , and
       the kernel 's answer IS the answer of record now . )
     * the GCD kernel 's model uses ONE shared lot index ( same-lot
       coincidence ) , not two iteration variables -- so it cannot see
       cross-lot carries like coat ( worry #2 ) ; i derived that backward
       edge by hand . */

#include "../../opt/dependence.hpp" // the dependence family: gcd + distribution

namespace beltline_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the first trail note above
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own oracle # 1 : hand GCD arithmetic ( my only ground truth ) ----
   the two stride vectors and the constant difference delta of MY OWN table
   above ; " meet " == some integer lot index solves ( a - b ) . I = delta .
   degenerate: all strides equal -> meet iff delta == 0 ; else gcd of the
   per-level stride differences must divide delta . ( exact for L = 1 , the
   beltline 's single loop ; for deeper nests the divisibility is necessary
   -- the same conservativeness the kernel 's banner owns . ) */
inline bool my_streams_meet_same_lot(const std::vector<int64_t> &strides_a,
                                     const std::vector<int64_t> &strides_b,
                                     int64_t delta) noexcept {
  int64_t gcd{};
  for (std::size_t level = 0; level < strides_a.size(); ++level)
    gcd = std::gcd(gcd, strides_a[level] - strides_b[level]);
  if (!gcd)
    return delta == 0;
  return delta % gcd == 0;
}

/* ---- my own oracle # 2 : my backward-edge scan of MY OWN rows -------
   row s holds the statements s 's execution depends on ; an entry dep > s
   is a carried/reordered dependence -- the later station must happen
   before the earlier one -- and is the only kind that forbids cuts . */
inline std::vector<std::pair<uintlen_t, uintlen_t>>
my_backward_edges(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  std::vector<std::pair<uintlen_t, uintlen_t>> back{};
  for (uintlen_t s = 0; s < rows.size(); ++s)
    for (uintlen_t dep : rows[s])
      if (dep > s)
        back.push_back({dep, s}); // ( dep , s ) : dep must happen before s
  return back;
}

/* ---- my own oracle # 3 : the documented distribution rule -----------
   a cut before statement s is FORBIDDEN iff a backward edge spans it
   ( dep > t with t < s <= dep ) ; the minimal distribution cuts at every
   ALLOWED position -- the maximal split that keeps every backward edge
   whole . ( this is what the banner 's numbered contract promises and
   what the kernel 's final loop inverts -- worry #1 . ) */
inline std::vector<uintlen_t>
my_lanes(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> lane(n, 0);
  uintlen_t id = 0;
  for (uintlen_t s = 1; s < n; ++s) {
    bool cut_allowed = true;
    for (uintlen_t t = 0; t < n && cut_allowed; ++t)
      for (uintlen_t dep : rows[t])
        if (dep > t && t < s && s <= dep) {
          cut_allowed = false; // a backward edge spans this cut
          break;
        }
    if (cut_allowed)
      ++id; // allowed cut -> a new lane starts at s ( maximal split )
    lane[s] = id;
  }
  return lane;
}

// "[0 1 2 2 2 3]" -- a lane-id row
inline std::string vec_str(const std::vector<uintlen_t> &v) {
  std::string s{"["};
  for (std::size_t i = 0; i < v.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(v[i]);
  }
  return s + "]";
}

inline int run_beltline() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== beltline: 6 stations, two product programs (first-time user "
              "of mjz::graph_ns) ===\n");

  /* ---- question A : the GCD direction test on affine subscripts -------
     five pairs from the two programs ; every verdict was hand-derived
     above ( the derivations are the pin texts ) and is checked against
     BOTH the kernel and my own std::gcd arithmetic . */
  std::printf("--- question A: does a loop-carried dependence exist? (gcd "
              "test) ---\n");
  {
    // G1 feed[i] vs feed[i] : carried candidate ( the must-stay-together
    // pair of the same-lot kind -- a real every-lot flow, order forced )
    const std::vector<int64_t> a{1}, b{1};
    const bool kernel = gcd_dependence_impossible(a, b, /*delta=*/0);
    const bool mine = my_streams_meet_same_lot(a, b, 0);
    pin(!kernel && mine,
        "G1 feed s1{1} vs s2{1} d=0: kernel false == hand '0 = 0 every lot' "
        "-- streams meet EVERY lot, a real flow: order s1 before s2");

    // G2 slot[2i+1] vs slot[2i+6] : INDEPENDENT ( split the presses )
    const std::vector<int64_t> c{2}, d{2};
    const bool kernel2 = gcd_dependence_impossible(c, d, 5);
    const bool mine2 = my_streams_meet_same_lot(c, d, 5);
    pin(kernel2 && !mine2,
        "G2 slot s3{2} vs s4{2} d=5: kernel true == hand '0 = 5 never' "
        "(equal strides, constant gap) -- INDEPENDENT: the presses can take "
        "SEPARATE lanes");

    // G3 box[3i+1] vs box[6i+5] : INDEPENDENT via a non-trivial gcd
    const std::vector<int64_t> e{3}, f{6};
    const bool kernel3 = gcd_dependence_impossible(e, f, 4);
    const bool mine3 = my_streams_meet_same_lot(e, f, 4);
    pin(kernel3 && !mine3,
        "G3 box s1{3} vs s4{6} d=4: kernel true == hand '-3i = 4 -> i = "
        "-4/3, no integer lot' (gcd 3 does not divide 4; no cross-lot fix "
        "either, gcd(3,6)=3) -- INDEPENDENT");

    // G4 tag[4i] vs tag[6i+2] : conservative carried ( bounds ignored )
    const std::vector<int64_t> h{4}, i_{6};
    const bool kernel4 = gcd_dependence_impossible(h, i_, 2);
    const bool mine4 = my_streams_meet_same_lot(h, i_, 2);
    pin(!kernel4 && mine4,
        "G4 tag s2{4} vs s5{6} d=2: kernel false == hand '-2i = 2 -> i = "
        "-1' -- an integer OUTSIDE the lot window: the pure affine model "
        "ignores bounds, so conservative: order s2 before s5");

    // G5 coat[i] vs coat[i+1] : same-lot disjoint, cross-lot carried
    const std::vector<int64_t> j_{1}, k_{1};
    const bool kernel5 = gcd_dependence_impossible(j_, k_, 1);
    const bool mine5 = my_streams_meet_same_lot(j_, k_, 1);
    pin(kernel5 && !mine5,
        "G5 coat s2{1} vs s4{1} d=1: kernel true == hand '0 = 1 never' "
        "same-lot -- but the carry is CROSS-lot (s2 reads coat[i] that s4 "
        "wrote in lot i-1): one shared index vector cannot see it, my hand "
        "analysis forces backward edge 4->2 (worry #2)");

    // the whole table at once : my arithmetic vs the kernel, five for five
    const std::vector<std::vector<int64_t>> A{{1}, {2}, {3}, {4}, {1}};
    const std::vector<std::vector<int64_t>> B{{1}, {2}, {6}, {6}, {1}};
    const std::vector<int64_t> D{0, 5, 4, 2, 1};
    bool agree = true;
    for (std::size_t p = 0; p < D.size(); ++p)
      agree = agree && (gcd_dependence_impossible(A[p], B[p], D[p]) !=
                        my_streams_meet_same_lot(A[p], B[p], D[p]));
    pin(agree,
        "A6 my own std::gcd arithmetic agrees with the kernel on all five "
        "pairs (2 independent, 3 not-provably-independent) -- my hand table "
        "is the ground truth here");
  }

  /* ---- question B : the statement-order graph + the distribution -----
     the rows are MY hand-normalized table ( see the banner ) : row s =
     the statements s 's execution depends on . the backward edge 4 -> 2
     ( the belt 's own state recurrence ) forbids the cuts { 3 , 4 } ;
     my lanes cut at the allowed { 1 , 2 , 5 } . */
  std::printf("--- question B: the minimal loop distribution (segments / "
              "lanes) ---\n");
  const std::vector<std::vector<uintlen_t>> rows{{}, {}, {1, 4}, {0}, {}, {2}};
  const g::traversal_result_t<> stmt_graph = g::make_basic_forest(rows);
  const std::vector<uintlen_t> kernel_segs =
      calculate_dependence_distribution(stmt_graph);
  const std::vector<uintlen_t> my_seg = my_lanes(rows);
  const std::vector<std::pair<uintlen_t, uintlen_t>> back =
      my_backward_edges(rows);
  {
    pin(stmt_graph.node_count() == 6 && stmt_graph.edge_count() == 4 &&
            stmt_graph.is_graph(),
        "B0 build: 6 stations as 6 statements, 4 order edges "
        "(rows {,,{1,4},{0},,{2}}), is_graph()");

    pin(back.size() == 1 && back[0].first == 4 && back[0].second == 2,
        "B1 my own backward-edge scan: exactly one backward edge 4->2 (s4's "
        "paint of lot i-1 feeds s2's press of lot i), forbidding the cuts "
        "{3,4} strictly between s2 and s4");

    const std::vector<uintlen_t> hand_lanes{0, 1, 2, 2, 2, 3};
    pin(my_seg.size() == hand_lanes.size() &&
            std::equal(my_seg.begin(), my_seg.end(), hand_lanes.begin()),
        "B2 my lanes == hand assignment [0,1,2,2,2,3]: "
        "{s0}|{s1}|{s2,s3,s4}|{s5} -- every allowed cut {1,2,5} used");

    // validity of MY lanes, from my own numbers ( no library here )
    std::vector<uintlen_t> boundaries{};
    for (uintlen_t s = 1; s < 6; ++s)
      if (my_seg[s] != my_seg[s - 1])
        boundaries.push_back(s);
    const std::vector<uintlen_t> allowed_cuts{1, 2, 5};
    pin(my_seg[2] == my_seg[4] && boundaries == allowed_cuts &&
            my_seg[0] <= my_seg[3] && my_seg[1] <= my_seg[2] &&
            my_seg[2] <= my_seg[5],
        "B3 my lanes are valid AND maximal: the carried pair s2,s4 shares a "
        "lane (backward edge whole), boundaries exactly at the allowed cuts "
        "{1,2,5}, every forward edge crosses lanes forward");

    const std::vector<uintlen_t> corrected_kernel{0, 1, 2, 2, 2, 3};
    pin(kernel_segs.size() == corrected_kernel.size() &&
            std::equal(kernel_segs.begin(), kernel_segs.end(),
                       corrected_kernel.begin()),
        "B4 the kernel's output == [0,1,2,2,2,3] == my lanes: the "
        "cut-inversion fix (post-round, worry #1) makes the kernel cut at "
        "the ALLOWED {1,2,5} and glue the forbidden {3,4} -- it now matches "
        "my oracle and my hand assignment");

    pin(kernel_segs.size() == 6 && kernel_segs[2] == kernel_segs[4] &&
            my_seg[2] == my_seg[4] &&
            std::equal(kernel_segs.begin(), kernel_segs.end(), my_seg.begin()),
        "B5 worry #1 RESOLVED: the kernel's own segments keep the carried "
        "pair whole (s2 and s4 share segment 2) and equal my oracle "
        "statement-for-statement -- its own banner point 1 now holds");

    pin(my_seg[3] == my_seg[4],
        "B6 the G2-independent pair s3/s4 still SHARES a lane (the belt "
        "recurrence glues {s2,s3,s4}): stream independence is necessary, "
        "not sufficient, for a split");

    std::printf("      my lanes    : %s  (answer of record: "
                "{s0}|{s1}|{s2,s3,s4}|{s5})\n",
                vec_str(my_seg).c_str());
    std::printf("      kernel segs : %s  (the cut-inversion fix landed -- "
                "worry #1 resolved, the kernel now agrees with my lanes)\n",
                vec_str(kernel_segs).c_str());
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace beltline_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_beltline() ( the gate 's shape ) --
// the same first-timer discovery mailroute recorded : sibling usage files
// tuck their entries into namespaces, so a bare run_beltline() in main()
// needs this lift .
using beltline_usage::run_beltline;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_beltline(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_beltline();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_BELTLINE_FILE_
