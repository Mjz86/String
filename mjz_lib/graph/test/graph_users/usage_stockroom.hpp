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
#ifndef MJZ_GRAPH_USERS_USAGE_STOCKROOM_FILE_
#define MJZ_GRAPH_USERS_USAGE_STOCKROOM_FILE_

/* UX-study file ( task "stockroom" ) : a warehouse of 8 stock lines
   ( vars ) and 6 pick stations ( sites ) -- which stations are actually
   LIVE ( reachable from the live order through the def/use bipartite
   graph ) , the rest being dead stock motion -- with the mark-sweep
   kernel calculate_live_sites , written by a FIRST-TIME user of the
   library ( no session context , only QUICKSTART.md + ALGO.md + the
   headers ) . Plain user code on purpose -- no macros , no main() .

   The tables ( ALL expectations hand-derived FIRST , below , BEFORE any
   library call was run -- the pins quote these derivations ) :

     stock lines ( vars , 8 ) :            defined by
       v0 PARCEL      the finished parcel    s1 PACK
       v1 LABEL       the printed label      s2 LABEL
       v2 INK         external supplier      none_v ( no station )
       v3 BOX         external supplier      none_v
       v4 ORPHAN-OUT  s5 ORPHAN 's output    consumed by nobody
       v5 VICTIM-OUT  s3 VICTIM 's output    consumed by nobody
       v6 STALE-OUT   s4 STALE 's output     consumed only by s3
       v7 TAG         external supplier      none_v

     stations ( sites , 6 ) :
       s0 ORDER   ( ROOT -- the live order desk ) consumes { v0 }
       s1 PACK    consumes { v1 , v3 }  , defines v0
       s2 LABEL   consumes { v2 }       , defines v1
       s3 VICTIM  consumes { v6 }       , defines v5
       s4 STALE   consumes { v1 }       , defines v6
       s5 ORPHAN  consumes { v7 }       , defines v4

   THE HAND WALK ( my own BFS over MY OWN bipartite table , the oracle ,
   run by hand before the library was ever called ) :
       mark s0 ( the root )                      queue : [ s0 ]
       pop s0 : args { v0 }       def ( v0 ) = s1      -> mark s1
       pop s1 : args { v1 , v3 }  def ( v1 ) = s2      -> mark s2
                                   def ( v3 ) = none_v -> skip
       pop s2 : args { v2 }       def ( v2 ) = none_v  -> skip
       queue drains . LIVE = { s0 , s1 , s2 }  DEAD = { s3 , s4 , s5 }
     expected mask : [ 1 , 1 , 1 , 0 , 0 , 0 ]

   the three designed subtleties ( hand-derived , pinned below ) :
   * TRANSITIVITY : s2 LABEL is live only THROUGH s1 PACK -- it is no
     root , and no root consumes its label v1 ( v1 's consumers are
     s1 and s4 ; only the live-but-not-root s1 counts ) . Two hops
     upstream of the order : root s0 - v0 - s1 - v1 - s2 .
   * THE DEAD FEEDER ( the classic mark-sweep subtlety ) : s3 VICTIM 's
     feeder is s4 STALE , itself DEAD . The material-flow path from
     the live world into s3 is s2 - v1 - s4 - v6 - s3 -- every such
     path runs THROUGH the dead station s4 . Is s3 live or dead ? The
     upstream reachability walk never pops s4 ( no live site consumes
     v6 , whose only consumer is the dead s3 ) and nothing consumes
     s3 's own v5 at all , so s3 is never marked : DEAD . Being fed ,
     even fed through a live line ( s4 is fed by the LIVE v1 whose
     definer s2 is live ) , does not make a station live -- liveness
     flows consumer -> producer only , never producer -> consumer .
   * ORPHAN : s5 consumes only the external tag line v7 ( none_v ) and
     produces v4 that no station consumes -- nothing touches it , dead .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble ( using namespace mjz +
       mjz::graph_ns ) is NOT enough for this family : the kernel AND
       the none_v sentinel BOTH live one namespace deeper ,
       mjz::graph_ns::opt_ns . g++ said so , twice :
         error: 'none_v' was not declared in this scope; did you mean
         'mjz::graph_ns::opt_ns::none_v'?
         error: 'calculate_live_sites' was not declared in this scope;
         did you mean 'mjz::graph_ns::opt_ns::calculate_live_sites'?
     * roots must be a NAMED range , not a braced list : the kernel
       takes ` const auto & ` per argument and g++ cannot deduce a
       parameter from `{ 0 } ` :
         error: no matching function for call to 'calculate_live_sites(
         ..., <brace-enclosed initializer list>)'
         note: couldn't deduce template parameter 'auto:136'
     * this kernel takes NO callback at all ( the quickstart 's
       noexcept wall never fired here ) and needs no CSR builder --
       plain vector tables in , a char mask out .
*/

#include "../../opt/mark.hpp" // the mark-sweep liveness family

// std::equal
// std::printf
// std::string, std::to_string
// the tables

namespace stockroom_usage {

using namespace mjz::graph_ns::opt_ns; // the kernel + none_v (see trail)
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own BFS over MY OWN bipartite table ( the only ground truth ) --
   an independent spelling of the same fixpoint : mark the roots , then a
   marked site 's operands pull in the site that DEFINES each operand .
   junk var ids , none_v / junk defs , and junk roots are skipped the
   same way the kernel 's contract says they are . ` order ` records the
   sequence my queue marked sites in ( the hand walk above ) . */
struct walk_result_t {
  std::vector<char> live{};       // the mask over the 6 sites
  std::vector<uintlen_t> order{}; // the order the queue marked sites
};

inline walk_result_t
my_live_bfs(const std::vector<uintlen_t> &def_of_var,
            const std::vector<std::vector<uintlen_t>> &args_of_site,
            const std::vector<uintlen_t> &roots) {
  const uintlen_t n_vars = uintlen_t(def_of_var.size());
  const uintlen_t n_sites = uintlen_t(args_of_site.size());
  walk_result_t r{};
  r.live.assign(args_of_site.size(), 0);
  std::vector<uintlen_t> queue{};
  for (const uintlen_t s : roots)
    if (s < n_sites && !r.live[std::size_t(s)]) {
      r.live[std::size_t(s)] = 1;
      r.order.push_back(s);
      queue.push_back(s);
    }
  for (std::size_t head = 0; head < queue.size(); ++head) {
    const uintlen_t s = queue[head];
    for (const uintlen_t v : args_of_site[std::size_t(s)]) {
      if (v >= n_vars)
        continue; // junk var ids skipped
      const uintlen_t d = def_of_var[std::size_t(v)];
      if (d == none_v || d >= n_sites)
        continue; // external / junk defs skipped
      if (!r.live[std::size_t(d)]) {
        r.live[std::size_t(d)] = 1;
        r.order.push_back(d);
        queue.push_back(d);
      }
    }
  }
  return r;
}

// "[1 1 1 0 0 0]" -- a live mask over sites
inline std::string mask_str(const std::vector<char> &mask) {
  std::string s{"["};
  for (std::size_t i = 0; i < mask.size(); ++i) {
    if (i)
      s += ' ';
    s += mask[i] ? '1' : '0';
  }
  return s + "]";
}

// "ORDER(root)", "PACK", ... -- the 6 stations by site id ( my naming )
inline const char *station_name(uintlen_t s) {
  switch (s) {
  case 0:
    return "ORDER(root)";
  case 1:
    return "PACK";
  case 2:
    return "LABEL";
  case 3:
    return "VICTIM";
  case 4:
    return "STALE";
  default:
    return "ORPHAN";
  }
}

// the sites whose args rows list var v ( MY OWN scan of MY rows )
inline std::vector<uintlen_t>
consumers_of(const std::vector<std::vector<uintlen_t>> &args_of_site,
             uintlen_t v) {
  std::vector<uintlen_t> cs{};
  for (std::size_t s = 0; s < args_of_site.size(); ++s)
    for (const uintlen_t w : args_of_site[s])
      if (w == v)
        cs.push_back(uintlen_t(s));
  return cs;
}

inline int run_stockroom() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== stockroom: 8 stock lines, 6 pick stations, one live "
              "order (first-time user of mjz::graph_ns) ===\n");

  /* ---- the tables ( hand-derived FIRST , derivations in the banner )
     def_of_var [ v0 v1 v2 v3 v4 v5 v6 v7 ] = [ s1 s2 -- -- s5 s3 s4 -- ]
     ( -- = none_v , the external supplier lines INK / BOX / TAG ) .
     args rows : ORDER { v0 }  PACK { v1 v3 }  LABEL { v2 }
                 VICTIM { v6 }  STALE { v1 }   ORPHAN { v7 } . */
  const std::vector<uintlen_t> def_of_var{1, 2, none_v, none_v,
                                          5, 3, 4,      none_v};
  const std::vector<std::vector<uintlen_t>> args_of_site{{0}, {1, 3}, {2},
                                                         {6}, {1},    {7}};
  const std::vector<uintlen_t> roots{0};

  std::printf("--- the bipartite tables (hand-derived before any call) "
              "---\n");
  std::printf("    def_of_var : v0..v7 -> [s1 s2 -- -- s5 s3 s4 --] "
              "(-- = none_v, external)\n");
  std::printf("    args rows  : ORDER{v0}  PACK{v1,v3}  LABEL{v2}  "
              "VICTIM{v6}  STALE{v1}  ORPHAN{v7}\n");
  std::printf("    roots      : {ORDER} (the live order desk)\n");

  /* ---- my own walk first : the oracle ( an independent spelling ) ---- */
  const walk_result_t mine = my_live_bfs(def_of_var, args_of_site, roots);
  std::printf("--- my own BFS over my own table (the oracle) ---\n");
  std::printf("    marked order: ORDER -> PACK -> LABEL, queue drains\n");

  pin(def_of_var.size() == 8 && args_of_site.size() == 6 && roots.size() == 1,
      "T0 tables hold: 8 stock lines, 6 stations, 1 root (the order desk)");

  const std::vector<uintlen_t> hand_order{0, 1, 2};
  pin(mine.order.size() == hand_order.size() &&
          std::equal(mine.order.begin(), mine.order.end(), hand_order.begin()),
      "T1 hand walk holds: my BFS marks exactly ORDER -> PACK -> LABEL "
      "(external none_v lines never queue a site)");

  bool oracle_set_ok = true;
  for (std::size_t s = 0; s < mine.live.size(); ++s)
    oracle_set_ok = oracle_set_ok && ((mine.live[s] != 0) == (s < 3));
  pin(oracle_set_ok,
      "T2 oracle mask: live = {ORDER, PACK, LABEL}, dead = {VICTIM, "
      "STALE, ORPHAN} (hand-derived split)");

  /* ---- the library call : the mark sweep ---------------------------- */
  const std::vector<char> live =
      calculate_live_sites(def_of_var, args_of_site, roots);
  std::printf("--- the library's mark sweep ---\n");
  std::printf("    live mask : %s\n", mask_str(live).c_str());
  std::printf("    LIVE      :");
  for (std::size_t s = 0; s < live.size(); ++s)
    if (live[s])
      std::printf(" %s", station_name(uintlen_t(s)));
  std::printf("\n    DEAD      :");
  for (std::size_t s = 0; s < live.size(); ++s)
    if (!live[s])
      std::printf(" %s", station_name(uintlen_t(s)));
  std::printf("\n");

  pin(live.size() == args_of_site.size(),
      "L0 the mask covers exactly the 6 sites (n_sites entries)");

  bool lib_set_ok = true;
  for (std::size_t s = 0; s < live.size(); ++s)
    lib_set_ok = lib_set_ok && ((live[s] != 0) == (s < 3));
  pin(lib_set_ok, "L1 library live set == {ORDER, PACK, LABEL}: sites 0-2 "
                  "marked, 3-5 unmarked -- the pinned live/dead split");

  pin(live == mine.live,
      "L2 library mask == my independent BFS mask, entry for entry");

  /* ---- the designed subtleties ( derivations in the banner ) ------- */
  std::printf("--- the designed subtleties ---\n");

  // TRANSITIVITY : v1 's consumers are exactly { s1 PACK , s4 STALE } ,
  // no root among them , yet the definer s2 LABEL is live .
  const std::vector<uintlen_t> label_users =
      consumers_of(args_of_site, uintlen_t(1));
  const std::vector<uintlen_t> hand_label_users{1, 4};
  bool root_consumes_label = false;
  for (const uintlen_t s : label_users)
    for (const uintlen_t r : roots)
      root_consumes_label = root_consumes_label || (s == r);
  pin(label_users == hand_label_users && !root_consumes_label && live[2] != 0,
      "S1 transitivity: LABEL is live though no root consumes v1 -- its "
      "only live consumer is PACK (live but NOT a root): live only "
      "THROUGH PACK, two hops upstream of the order");

  // THE REVERSE FACE : STALE is FED by the live label line v1 , dead .
  pin(def_of_var[std::size_t(1)] == 2 && live[2] != 0 && live[4] == 0,
      "S2 the reverse face: STALE is fed by the LIVE label line v1 (its "
      "definer, site 2 LABEL, is live) yet stays dead -- a live feeder "
      "does not make its consumer live; liveness flows consumer -> "
      "producer only");

  // THE CLASSIC SUBTLETY : VICTIM 's feeder is dead -> reachability says
  // DEAD ( the walk never pops STALE , and nobody consumes v5 at all ) .
  pin(def_of_var[std::size_t(6)] == 4 && live[4] == 0 && live[3] == 0,
      "S3 THE SUBTLETY: VICTIM's feeder is STALE (dead) -- every "
      "material-flow path from the live world into VICTIM runs through "
      "that dead station; hand-derived reachability answer: DEAD "
      "(live[3] == 0), fed-by-dead does not make you live");

  pin(consumers_of(args_of_site, uintlen_t(5)).empty() && live[3] == 0,
      "S4 VICTIM's own output v5 is consumed by NOBODY -- the "
      "no-live-consumer rule: used-by-nobody beats fed-from-anywhere");

  pin(consumers_of(args_of_site, uintlen_t(4)).empty() &&
          def_of_var[std::size_t(7)] == none_v && live[5] == 0,
      "S5 ORPHAN is isolated: it consumes only the external tag v7 "
      "(none_v) and produces v4 no station consumes -- nothing touches "
      "it: dead");

  uintlen_t n_live = 0, n_dead = 0;
  for (std::size_t s = 0; s < live.size(); ++s)
    if (live[s])
      ++n_live;
    else
      ++n_dead;
  pin(n_live == 3 && n_dead == 3,
      "S6 the dead stock motion is exactly 3 stations (VICTIM, STALE, "
      "ORPHAN): 3 live / 3 dead");

  /* ---- the junk replay : duplicates , junk ids , reordered rows -----
     the catalog 's contract : args rows tolerate ANY order , duplicates
     and out-of-range entries ; junk roots are skipped ; the fixpoint is
     a pure function of the tables ( order-independence ) . */
  std::printf("--- the junk replay (dups, junk ids, shuffled rows) ---\n");
  const std::vector<std::vector<uintlen_t>> args_junk{
      {0, 0}, {3, 1, 1}, {2}, {6, uintlen_t(9999)}, {1}, {7}};
  const std::vector<uintlen_t> roots_junk{0, uintlen_t(9999)};
  const std::vector<char> live_junk =
      calculate_live_sites(def_of_var, args_junk, roots_junk);
  std::printf("    live mask : %s (identical)\n", mask_str(live_junk).c_str());

  pin(live_junk == live,
      "J1 junk replay answers the IDENTICAL mask: duplicated args, a "
      "junk var id, a junk root id, and reordered rows change nothing "
      "(order-independence + junk skipped, as the catalog promises)");

  const walk_result_t mine_junk =
      my_live_bfs(def_of_var, args_junk, roots_junk);
  pin(mine_junk.live == live_junk,
      "J2 my oracle agrees with the library on the junk tables too "
      "(differential replay)");

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace stockroom_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_stockroom() ( the gate 's shape ) --
// copied from the mailroute sibling 's discovery .
using stockroom_usage::run_stockroom;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_stockroom(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_stockroom();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_STOCKROOM_FILE_
