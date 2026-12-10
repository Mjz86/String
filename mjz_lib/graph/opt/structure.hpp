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

#ifndef MJZ_SRC_OPT_structure_FILE_
#define MJZ_SRC_OPT_structure_FILE_
#include "../dom.hpp"
#include "../loop.hpp"
#include "../search.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::opt_ns {
namespace structure_ns {
// the lib's own graph namespace, aliased the way the whole lib
// reaches across ( see region.hpp 's gns )
namespace gns = ::mjz::graph_ns;

// ---------------------------------------------------------------------------
// structure_ns: the CFG structure classification -- the SESE subgraph
// stack ( the post-dominance / dominance-frontier algorithm ) plus the
// loop form ladder and the if / else diamond
// ---------------------------------------------------------------------------
// THE CONTRACT. This is the structure analysis the minijzc C backend 's
// structured emitter walks ( its back/structurize.hpp + the construct walk
// in emit_c_impl.hpp -- the reference consumer ) , restated as lib kernels
// that work on nodes and edges only : which instr ends a block , which
// instrs are dead and where the test sits are IR questions and stay with
// the client ; the row shapes , the loop rows and the joins are CFG math
// and live here . The kernels :
//   * make_branch_face -- the raw-row branch face ( the first two
//     distinct valid targets , slot order ; junk = none_v /
//     past-the-end is not an edge ) ;
//   * calculate_loop_form -- the header 's form by the ladder below ,
//     over the caller 's natural-loop row ( loop.hpp 's own output ) ;
//   * calculate_if_form -- the guard 's diamond : the arm regions as
//     forward floods avoiding the join and the enclosing loop headers
//     ( the barrier ) , the overlap / wrap / terminal tests , and the
//     arm masks in client storage ;
//   * calculate_sese_structure -- THE STRUCTURALIZER CORE , the author 's
//     five-step non-SESE edge removal ( the spec block below ) : the
//     sorted removed-edge list ( the goto territory , every edge its OWN
//     flat CSR id ) , the cleaned SESE graph , the dominance and
//     post-dominance tables , the loop stack and the subgraph stack of
//     nesting SESE regions ;
// plus the assembly driver calculate_structure_plan : the SESE plan
// first ( the fix -- the structure COMES from the post-dominance and
// the dominance frontiers ) , then the form tables on top of it .
//
// THE SESE RULE ( the author 's spec ) . For a pair ( a , b ) : a
// dominates b AND b post-dominates a -- then a -> b is a FULLY
// STRUCTURED SUBGRAPH ( single entry , single exit ) and it goes on the
// SUBGRAPH STACK , nested . The pair scan is the post-dominance face :
// every node a with b = pdom ( a ) answers the dom half for free ( the
// join table IS the structure source ) , and every REMAINING edge a ->
// b with b pdom a answers pdom ( a ) = b ( an edge whose target
// post-dominates its source IS the source 's immediate post-dominator
// -- the edge pairs are the immediate pairs , subsumed but still
// scanned , deduped and fuzz-proven ) . What the tables cannot express
// -- the irreducible edges and the SESE violators -- is removed first
// and handed back as the goto list .
//
// THE FIVE STEPS ( the non-SESE edge removal , every edge by its OWN
// flat CSR id , the commit face , all the edge filtering THROUGH the
// kernel -- calculate_depth_first_intervals_given_both_dominance_
// intervals , search.hpp : the walk reads the CSR rows and every
// callback answers ( from , edge , to , structured ) , no manual
// per-edge loops , no get_edge_from binary searches , the caller-
// scratch discipline : ONE walk buffer re-zeroed between the rounds )
// :
//   1. remove and log ( the sorted removed list ) all irreducible
//      edges from the func entry : the kernel runs entry-first ( the
//      never-reached nodes ride as secondary roots in id order , the
//      s41 face , so their edges are classified too ) over the
//      FULL graph 's dominance and post-dominance intervals and
//      every back edge whose flag answers false -- the target does
//      not dominate its source , the second entry -- is removed ;
//   2. identify dominance and post-dominance : both recomputed on
//      the step-1-cleaned rows ( the removals change them -- THE
//      RECOMPUTATION IS THE POINT : removing the irreducibles only
//      GROWS the dominance ( they are cycle edges , no entry path
//      rides them , so edges the first tables called cross can
//      answer a dom b on the cleaned tables -- one-shot removal
//      over-removes , more gotos than needed ) and the post-
//      dominance moves outright ( a row emptied by step 1 IS a new
//      exit , the join faces change ) ; the post-dominators root at
//      the cleaned exit rows ( the goto re-attaches it , the tables
//      answer the cleaned graph 's truth ) ;
//   3. identify the natural loops -- the loop stack : loop.hpp 's
//      rows over the cleaned preds and the step-2 intervals , plus the
//      header nesting ( the loop.hpp nesting kernel ) ;
//   4. remove and log all edges that violate the SESE condition -- the
//      CROSS edges , the kernel re-run over the CLEANED rows with the
//      step-2 tables . An edge a -> b is structured iff it answers at
//      least ONE of the three dom / pdom relations :
//        * a dom b -- the FORWARD edge ( a chain step , a branch arm ,
//          a loop body entry : the selection and the iteration
//          constructs own exactly these -- the boehm-jacopini basis ) ;
//        * b dom a -- the BACK edge ( the natural-loop closure ) ;
//        * b pdom a -- the JOIN edge ( an arm returning to its merge
//          , the ipdom edge ) .
//      An edge answering NONE is a cross edge -- no SESE pair , no
//      loop closure , no merge can own it ( the a dom b so b must
//      pdom a rule 's strongest violators : the edge ties the middles
//      of two unrelated regions ) -- and it is the goto territory ;
//   5. the outputs : the stack of nesting structures ( the SESE
//      regions , outermost first , each with its parent region and its
//      member row ) and the cleaned SESE graph ( the node set
//      unchanged , the valid slots minus the removed ids , the id
//      trace back to the input slots ) .
// The removed list is SORTED ascending , every entry an input-graph flat
// slot id , with a parallel reason row ( step-1 irreducible vs step-4
// SESE violator ) -- the two removal masks walk their rows in flat id
// order and MERGE ( the traces are monotone , the ids pairwise
// distinct across the rounds : one pass , no sort , no copies ) --
// the client re-adds exactly these as gotos after the structural
// analysis .
//
// THE LOOP FORM LADDER ( first match wins ; each form is an exact claim
// about control flow , the same claims the emitter 's ladder makes ) :
//   rotated_do    -- the single back edge 's latch IS the header branch
//     's stay arm : the test closes the header , the other arm leaves
//     ( the dead-latch deadness question is the client 's ) ;
//   bottom_tested_do -- the single back edge closes the LATCH , the
//     latch 's own branch testing the back edge , and the latch is the
//     layout-last member of the loop ;
//   guarded       -- one branch arm stays inside the loop , one leaves ,
//     and the stay arm IS the body 's first layout member ( the while
//     vs for split -- does the header hold anything before the test --
//     is IR knowledge : the client splits it ) ;
//   catch_all_for -- the header has a loop row but no exact form fits
//     ( multi back edges , internal-branch headers , unguarded loops ) :
//     the restarts route as continue , the exits as break / goto .
//   none          -- the caller passed an empty row ( not a header , or
//     an irreducible cycle : no row exists for those at all ) .
//
// THE IF FORM LADDER : the guard 's two arms flood forward avoiding the
// join ( the immediate post-dominator , dom.hpp 's own output , passed as
// a param ) and the barrier ( the enclosing loop headers -- a jump to an
// enclosing header is the loop 's own restart , not part of either arm ) .
// none on : fewer than two distinct arms ( a jump , not an if ) , no
// join ( the arms never re-join ) , the arms re-converge before the join
// , the guard is its own successor ( a wrap-around ) , or both arms are
// empty ( both jump straight to the join -- a plain jump pair ) .
// terminal_then / terminal_else : that arm 's region is CLOSED -- no
// valid edge leaves it ( every path returns or stays inside ) -- so the
// other arm is the construct 's continuation and no join is needed ;
// then_only / else_only : the empty arm 's fall ( the client must still
// gate that the construct 's next text IS the join -- a layout question )
// ; diamond : both arms real and disjoint , re-joining at the join .
// The dead diamond ( both arms one block whose only edge is the join ,
// everything inside dead ) is the CLIENT 's deadness question on top of
// the arm0_single / arm1_single skeleton flags this answers .
//
// THEORY. The emitter never rewrites the CFG -- it restructures text ,
// so every construct is only a claim the tables prove : a back edge is
// u -> h with h dominating u ( that is what made the natural-loop row )
// , an if / else re-joins at the immediate post-dominator ( that is its
// definition ) , the loop members are exactly the blocks a construct may
// claim , and whatever the tables cannot express stays on the goto /
// label fallback . The three miscompile classes the emitter 's fuzz
// caught are baked into the CONTRACT here as answers , not emissions :
// a half-emitted construct cannot exist in a table face , the banned
// header of the do-while walks is the caller 's walk state , and every
// implicit-fall gate ( the empty arm 's continuation ) is answered
// before the client writes a single line .
//
// JUNK DISCIPLINE. The classifier kernels carry their own guards ( rows
// are raw : any arity , none_v and past-the-end slots are not edges ,
// the two-tier rule ) ; the driver packs a clean CSR for the delegated
// dominator / loop / post-dominator kernels ( they hold the clean-rows
// contract -- the delegation would meet the junk first ) . The SESE
// driver packs the clean CSR with the id trace ( every cleaned edge id
// maps back to its input slot id ) so the removed list stays in the
// INPUT graph 's id space , junk slots excluded ( they are not edges ) .
// Determinism : every walk scans rows in slot order and blocks in id
// order ; the answers depend only on the rows .
struct branch_face_t {
  uintlen_t arm0{none_v}, arm1{none_v}; // the two arms , slot order
  uintlen_t n_valid{};                  // the distinct valid count , 0..2
};
// THE RAW-ROW BRANCH FACE . The first two DISTINCT VALID targets in
// slot order ( junk -- none_v / past-the-end -- is not an edge ) .
// n_valid caps at 2 : 0 = an exit row , 1 = a jump , 2 = a two-arm
// branch ( an arity > 2 row arms on its first two distinct targets --
// the defined raw-rows policy , mirroring the Cbr face the emitter
// sees ) .
MJZ_CX_FN branch_face_t make_branch_face(const auto &row,
                                         uintlen_t node_count) noexcept {
  branch_face_t f{};
  for (const auto &slot : row) {
    const uintlen_t v = uintlen_t(slot);
    if (v >= node_count)
      continue; // junk ( none_v is always past-the-end )
    if (!f.n_valid) {
      f.arm0 = v;
      f.n_valid = 1;
      continue;
    }
    if (v == f.arm0)
      continue; // a parallel arc of the first arm
    f.arm1 = v;
    f.n_valid = 2;
    break; // the third distinct target changes nothing ( the cap )
  }
  return f;
}

enum class loop_form_e : uint8_t {
  none_v = 0,         // not a header ( no natural-loop row )
  rotated_do_v,       // the test closes the header , the latch is dead
  bottom_tested_do_v, // the single back edge closes the latch
  guarded_v,          // one arm stays ( == the body entry ) , one leaves
  catch_all_for_v,    // no exact form : the goto / continue routing
};

struct loop_form_t {
  loop_form_e kind{loop_form_e::none_v};
  uintlen_t nback{};          // the back-edge census ( member rows -> h )
  uintlen_t latch{none_v};    // the single back-edge source ( nback == 1 )
  uintlen_t stay{none_v};     // the guarded form 's in-loop arm
  uintlen_t exit_arm{none_v}; // the leaving arm ( all but catch_all )
};

// THE LOOP FORM LADDER over one natural-loop row . natural_loop_row is
// the caller 's row ( loop.hpp 's face : the header first , then the
// members -- the kernel never re-derives it , an irreducible cycle has
// no row at all ) . layout_pos maps block -> its layout position ( a
// short mask reads none_v : unplaced -- the forms that need a position
// fall to catch_all when it is missing ) . The row is trusted to be the
// true natural loop of its first entry ; the row scan is the membership
// test ( the row IS the loop ) .
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN loop_form_t calculate_loop_form(
    const gns::basic_forest_t<version_v, R> &succs_of_node,
    const auto &natural_loop_row, const auto &layout_pos) noexcept {
  loop_form_t f{};
  const uintlen_t nb = succs_of_node.node_count();
  auto rows = succs_of_node.range();
  if (std::ranges::empty(natural_loop_row))
    return f; // not a header ( or an irreducible cycle : no row )
  const uintlen_t h = uintlen_t(*std::ranges::begin(natural_loop_row));
  if (h >= nb)
    return f; // a junk header id : no claim
  const auto in_loop = [&](uintlen_t x) noexcept {
    for (const auto &member : natural_loop_row)
      if (uintlen_t(member) == x)
        return true;
    return false;
  };
  const auto pos_of = [&](uintlen_t x) noexcept {
    return x < uintlen_t(layout_pos.size()) ? uintlen_t(layout_pos[x]) : none_v;
  };
  // the back-edge census : members ( != the header ) with a valid slot
  // into the header -- the row 's own definition , read back off the
  // raw rows ( junk slots are not edges )
  for (const auto &member : natural_loop_row) {
    const uintlen_t u = uintlen_t(member);
    if (u == h || u >= nb)
      continue;
    for (uintlen_t slot : rows[u]) {
      if (slot >= nb)
        continue;
      if (slot != h)
        continue;
      ++f.nback;
      f.latch = u;
      break;
    }
  }
  const branch_face_t face = make_branch_face(rows[h], nb);
  // ---- the rotated do : the latch IS the header branch 's stay arm --
  if (f.nback == 1 && face.n_valid == 2 &&
      (face.arm0 == f.latch || face.arm1 == f.latch)) {
    const uintlen_t other = face.arm0 == f.latch ? face.arm1 : face.arm0;
    if (other != h && !in_loop(other)) {
      f.kind = loop_form_e::rotated_do_v;
      f.exit_arm = other;
      return f;
    }
  }
  // ---- the bottom-tested do : the latch 's branch closes on the ----
  // header and the latch is the layout-last member
  if (f.nback == 1 && f.latch < nb) {
    const branch_face_t latch_face = make_branch_face(rows[f.latch], nb);
    if (latch_face.n_valid == 2 &&
        (latch_face.arm0 == h || latch_face.arm1 == h)) {
      const uintlen_t other =
          latch_face.arm0 == h ? latch_face.arm1 : latch_face.arm0;
      const uintlen_t lp = pos_of(f.latch);
      bool last = lp != none_v;
      for (const auto &member : natural_loop_row) {
        const uintlen_t x = uintlen_t(member);
        if (x == f.latch || x >= nb)
          continue;
        const uintlen_t p = pos_of(x);
        if (p == none_v || p <= lp)
          continue; // unplaced members make no claim
        last = false;
        break;
      }
      if (last && other != h && !in_loop(other)) {
        f.kind = loop_form_e::bottom_tested_do_v;
        f.exit_arm = other;
        return f;
      }
    }
  }
  // ---- the guarded loop : one arm stays ( and is the body 's first --
  // layout member ) , one leaves -- the while / for split is IR
  if (face.n_valid == 2) {
    const bool in0 = in_loop(face.arm0), in1 = in_loop(face.arm1);
    if (in0 != in1) { // exactly one arm stays
      const uintlen_t stay = in0 ? face.arm0 : face.arm1;
      const uintlen_t other = in0 ? face.arm1 : face.arm0;
      const uintlen_t sp = pos_of(stay);
      if (stay != h && other != h && !in_loop(other) && sp != none_v) {
        bool first = true; // no body member placed before the stay arm
        for (const auto &member : natural_loop_row) {
          const uintlen_t x = uintlen_t(member);
          if (x == h || x == stay || x >= nb)
            continue;
          const uintlen_t p = pos_of(x);
          if (p == none_v || sp <= p)
            continue;
          first = false;
          break;
        }
        if (first) {
          f.kind = loop_form_e::guarded_v;
          f.stay = stay;
          f.exit_arm = other;
          return f;
        }
      }
    }
  }
  // ---- the catch-all : the header has a row but no exact form . The
  // restarts route as continue , the exits as break / goto -- the exits
  // are many here , exit_arm answers none_v by contract
  f.kind = loop_form_e::catch_all_for_v;
  f.exit_arm = none_v;
  return f;
}

enum class if_form_e : uint8_t {
  none_v = 0,      // a jump pair / no join / overlap / a wrap-around
  diamond_v,       // both arms real and disjoint , re-joining at the join
  then_only_v,     // the else arm is empty ( the implicit fall )
  else_only_v,     // the then arm is empty
  terminal_then_v, // the then region is closed : no join is needed
  terminal_else_v, // the else region is closed
};

struct if_form_t {
  if_form_e kind{if_form_e::none_v};
  uintlen_t join{none_v}; // the immediate post-dominator , the param echo
  branch_face_t face{};   // the guard 's raw-row branch face
  uintlen_t n_arm0{}, n_arm1{};
  bool arm0_terminal{}, arm1_terminal{};
  bool arm0_single{}, arm1_single{};
};

// THE IF / ELSE DIAMOND over one guard . join is the guard 's immediate
// post-dominator ( dom.hpp 's output , passed as a param -- none_v =
// the arms never re-join ) ; barrier is the enclosing loop headers ( a
// short mask reads as no barrier ) . uninit_arm0 / uninit_arm1 are
// node_count-sized client storage : the kernel clears then fills both
// ( the degenerate answers carry empty masks ) . The arm flood is the
// region.hpp cut math -- forward reach that never enters the join or a
// barrier node ; junk slots are not edges .
template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN if_form_t
calculate_if_form(const gns::basic_forest_t<version_v, R> &succs_of_node,
                  uintlen_t guard, uintlen_t join, const auto &barrier,
                  auto &&uninit_arm0, auto &&uninit_arm1) noexcept {
  if_form_t f{};
  f.join = join;
  const uintlen_t nb = succs_of_node.node_count();
  auto rows = succs_of_node.range();
  for (uintlen_t b : succs_of_node.node_index_range()) {
    uninit_arm0[b] = char(0);
    uninit_arm1[b] = char(0);
  }
  if (guard >= nb)
    return f;
  f.face = make_branch_face(rows[guard], nb);
  if (f.face.n_valid != 2)
    return f; // an exit row or a jump : not an if
  if (join >= nb || join == guard)
    return f; // no join , or the arms join at the guard itself
  const auto in_bar = [&](uintlen_t x) noexcept {
    return x < uintlen_t(barrier.size()) && bool(barrier[x]);
  };
  // the two arm floods over ONE shared work stack ( the loop.hpp
  // work-stack face ; determinism : the row slot order )
  std::vector<uintlen_t> stack{};
  auto flood = [&](auto &&arm, uintlen_t start) noexcept -> uintlen_t {
    if (start == join || start >= nb || in_bar(start))
      return 0; // the arm begins at the join / a barrier : it is empty
    arm[start] = 1;
    stack.clear();
    stack.push_back(start);
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      for (uintlen_t slot : rows[x]) {
        if (slot >= nb)
          continue; // junk
        if (slot == join || in_bar(slot))
          continue; // the cut : nothing past the join / the barrier
        if (arm[slot])
          continue;
        arm[slot] = 1;
        stack.push_back(slot);
      }
    }
    return uintlen_t(std::ranges::count(arm, char(1)));
  };
  f.n_arm0 = flood(uninit_arm0, f.face.arm0);
  f.n_arm1 = flood(uninit_arm1, f.face.arm1);
  if (uninit_arm0[guard] || uninit_arm1[guard])
    return f; // a wrap-around made the guard its own successor
  for (uintlen_t b : succs_of_node.node_index_range())
    if (uninit_arm0[b] && uninit_arm1[b])
      return f; // the arms re-converge before the join
  if (!f.n_arm0 && !f.n_arm1)
    return f; // both arms jump straight to the join : a plain jump
  // the closed-region test ( the terminal arm ) : no valid edge
  // leaves the arm -- every path returns or stays inside
  auto terminal = [&](auto &&arm, uintlen_t n) noexcept {
    if (!n)
      return false; // an empty arm is NOT terminal ( it is nothing )
    for (uintlen_t x : succs_of_node.node_index_range()) {
      if (!arm[x])
        continue;
      for (uintlen_t slot : rows[x]) {
        if (slot >= nb)
          continue; // junk
        if (!arm[slot])
          return false; // an edge leaves the arm
      }
    }
    return true;
  };
  // the dead-diamond skeleton : ONE member and every valid edge of it
  // is the join ( the deadness of what is inside is the client 's )
  auto single = [&](auto &&arm, uintlen_t n) noexcept {
    if (n != 1)
      return false;
    for (uintlen_t x : succs_of_node.node_index_range()) {
      if (!arm[x])
        continue;
      for (uintlen_t slot : rows[x])
        if (slot < nb && slot != join)
          return false;
      return true;
    }
    return false;
  };
  f.arm0_terminal = terminal(uninit_arm0, f.n_arm0);
  f.arm1_terminal = terminal(uninit_arm1, f.n_arm1);
  f.arm0_single = single(uninit_arm0, f.n_arm0);
  f.arm1_single = single(uninit_arm1, f.n_arm1);
  if (f.arm0_terminal) {
    f.kind = if_form_e::terminal_then_v;
    return f;
  }
  if (f.arm1_terminal) {
    f.kind = if_form_e::terminal_else_v;
    return f;
  }
  if (f.n_arm0 && f.n_arm1) {
    f.kind = if_form_e::diamond_v;
    return f;
  }
  f.kind = f.n_arm0 ? if_form_e::then_only_v : if_form_e::else_only_v;
  return f;
}

// ---------------------------------------------------------------------------
// the SESE structure plan : the five-step non-SESE edge removal
// ---------------------------------------------------------------------------
// THE STRUCTURALIZER CORE. Every step below is the author 's spec
// verbatim , every removed edge is its OWN input-graph flat CSR id ( the
// commit face ) , and the outputs are exactly the five answers : the
// sorted removed list ( the goto territory ) , the dominance and
// post-dominance tables ( step 2 , on the step-1-cleaned rows -- the
// tables answer the CLEANED graph 's truth ) , the loop stack ( step 3 )
// , the nesting structure stack ( the SESE regions of the subgraph
// stack , outermost first with the parent links ) and the cleaned SESE
// graph with its id trace . The kind row is ADVISORY ( chain / if /
// loop ) : the tables are the truth , the kind only names the shape
// the client will usually emit .
enum class region_kind_e : uint8_t {
  none_v = 0,
  chain_v, // entry -> exit , no branch inside , no cycle
  if_v,    // the entry branches into the region ( the merge region )
  loop_v,  // a whole natural-loop row lives inside the region
};

struct sese_region_t {
  uintlen_t entry{none_v}, exit{none_v}; // the SESE pair ( a , b )
  region_kind_e kind{region_kind_e::none_v};
  uintlen_t n_members{};
  uintlen_t parent{none_v}; // the smallest region strictly containing it
};

template <version_t version_v> struct sese_structure_t {
  // THE SORTED REMOVED LIST ( steps 1 + 4 ) -- input-graph flat slot
  // ids , ascending , with the parallel reason row ( 1 = the step-1
  // irreducible round , 0 = the step-4 SESE violator round ) .
  std::vector<uintlen_t> removed_edges{};
  std::vector<uint8_t> removed_is_irreducible{};
  // THE CLEANED SESE GRAPH ( step 5 ) : the node set unchanged , the
  // valid slots minus the removed ids ; cleaned_edge_of [ clean id ]
  // traces back to the input slot id .
  gns::treversal_result_t<version_v> cleaned{};
  std::vector<uintlen_t> cleaned_edge_of{};
  // THE TABLES ( step 2 ) -- on the step-1-cleaned rows : dominance
  // intervals , immediate post-dominators ( none_v = reaches no exit )
  // and the post-dominator intervals ( the region member test ) .
  std::vector<uintlen_t> interval_begin{}, interval_end{};
  std::vector<uintlen_t> pdom{};
  std::vector<uintlen_t> pdom_interval_begin{}, pdom_interval_end{};
  // THE LOOP STACK ( step 3 ) : the natural-loop rows ( dense , an
  // empty row = not a header ) plus the header nesting .
  gns::treversal_result_t<version_v> loops{};
  std::vector<uintlen_t> inner_loop_of_node{};
  std::vector<uintlen_t> outer_loop_of_loop{};
  std::vector<uintlen_t> nest_of_loop{};
  // THE FRONTIERS : the dominance frontiers and the post-dominance
  // frontiers of the step-1-cleaned graph ( the merge map -- the
  // structure source the author 's direction names ) .
  gns::treversal_result_t<version_v> frontiers{};
  gns::treversal_result_t<version_v> post_frontiers{};
  // THE SUBGRAPH STACK ( step 5 ) : the SESE regions , outermost
  // first ( the biggest member row at index 0 ) ; pop it back to front
  // for the innermost-first emission walk . The members ride the
  // region_members rows ( ascending ) .
  std::vector<sese_region_t> regions{};
  gns::treversal_result_t<version_v> region_members{};
  MJZ_CX_FN bool dominates(uintlen_t dom, uintlen_t sub) const noexcept {
    if (dom >= interval_begin.size() || sub >= interval_end.size())
      return false;
    if (!interval_begin[dom] || !interval_begin[sub])
      return false; // unreachable-from-entry : no dominance claim
    return interval_begin[dom] <= interval_begin[sub] &&
           interval_end[sub] <= interval_end[dom];
  }
  MJZ_CX_FN bool post_dominates(uintlen_t dom, uintlen_t sub) const noexcept {
    if (dom >= pdom_interval_begin.size() || sub >= pdom_interval_end.size())
      return false;
    if (!pdom_interval_begin[dom] || !pdom_interval_begin[sub])
      return false; // reaches no exit : no post-dominance claim
    return pdom_interval_begin[dom] <= pdom_interval_begin[sub] &&
           pdom_interval_end[sub] <= pdom_interval_end[dom];
  }
  MJZ_CX_FN bool is_header(uintlen_t node) const noexcept {
    return node < uintlen_t(loops.node_count()) &&
           !std::ranges::empty(loops.range()[node]);
  }
};

template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN sese_structure_t<version_v>
calculate_sese_structure(const gns::basic_forest_t<version_v, R> &succs_of_node,
                         uintlen_t entry_node) noexcept {
  sese_structure_t<version_v> sese{};
  const uintlen_t nb = succs_of_node.node_count();
  if (!nb || entry_node >= nb)
    return sese;
  auto raw_rows = succs_of_node.range();
  auto in_eids = succs_of_node.edge_range();
  // ---- the step-0 pack : the clean CSR over the VALID slots with the
  // id trace ( succs1 , edge1_of [ succs1 id ] = the input slot id )
  gns::treversal_result_t<version_v> succs1{};
  std::vector<uintlen_t> edge1_of{};
  {
    succs1.nodes_index.assign(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t slot : raw_rows[b])
        if (slot < nb)
          ++succs1.nodes_index[b];
    uintlen_t total = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t len = succs1.nodes_index[b];
      succs1.nodes_index[b] = total;
      total += len;
    }
    succs1.edges.assign(total, 0);
    edge1_of.assign(total, 0);
    std::vector<uintlen_t> fill = succs1.nodes_index;
    for (uintlen_t b = 0; b < nb; ++b)
      for (auto in_eid : in_eids[b]) {
        if (in_eid.to >= nb)
          continue; // junk : not an edge ( but it owns its id slot )
        succs1.edges[fill[b]] = in_eid.to;
        edge1_of[fill[b]] = in_eid.index;
        ++fill[b];
      }
  }
  // ---- the shared walk scratch ( the kernel 's caller-scratch face
  // : ONE buffer , the three rows the walk owns -- the DFS begin /
  // end / parent -- re-zeroed between the rounds , no per-round
  // allocations ) and the entry-first visit order both rounds walk
  // ( the never-reached nodes ride as secondary roots in id order ) .
  std::vector<uintlen_t> walk_scratch(size_t(3) * size_t(nb), 0);
  auto walk_begin = std::span(walk_scratch).subspan(0, nb);
  auto walk_end = std::span(walk_scratch).subspan(nb, nb);
  auto walk_parent = std::span(walk_scratch).subspan(2 * size_t(nb), nb);
  auto zero_walk = [&]() noexcept {
    std::ranges::fill(walk_begin, uintlen_t(0));
    std::ranges::fill(walk_end, uintlen_t(0));
  };
  std::vector<uintlen_t> order;
  order.reserve(nb);
  order.push_back(entry_node);
  for (uintlen_t b = 0; b < nb; ++b)
    if (b != entry_node)
      order.push_back(b);
  // ---- step 1 : remove and log all irreducible edges from the func
  // entry . THE KERNEL ROUND : the walk over the FULL graph 's rows
  // , the full-graph dominance AND post-dominance intervals feeding
  // it ( the back-edge flag reads only the dominance -- the loop-back
  // vs irreducible-back split -- but the intervals are the honest
  // full-graph ones , no lie in the API ) , and every back edge the
  // flag answers false is removed by its OWN succs1 id straight off
  // the CSR callback .
  std::vector<char> removed1(succs1.edge_count(), 0);
  {
    const auto preds1 = succs1.make_inv(nb);
    const auto idom1 = gns::calculate_dominators_from_entry<version_v>(
        entry_node, succs1, preds1);
    const auto forest1 =
        gns::make_dominator_forest_given_dominators<version_v>(idom1);
    const auto pd1 = [&]() noexcept {
      std::vector<uintlen_t> exits{};
      for (uintlen_t b = 0; b < nb; ++b)
        if (std::ranges::empty(succs1.range()[b]))
          exits.push_back(b); // a row with no valid slot : an exit
      std::vector<uintlen_t> pd(nb, none_v);
      if (!exits.empty()) {
        const auto raw_pd =
            gns::calculate_post_dominators_from_exits<version_v>(
                std::span<const uintlen_t>(exits), succs1);
        for (uintlen_t b = 0; b < nb && b < uintlen_t(raw_pd.size()); ++b)
          pd[b] = raw_pd[b] < nb ? raw_pd[b] : none_v;
      }
      return pd;
    }();
    const auto pforest1 =
        gns::make_dominator_forest_given_dominators<version_v>(pd1);
    std::vector<uintlen_t> interval_scratch(size_t(4) * size_t(nb), 0);
    auto dom_begin = std::span(interval_scratch).subspan(0, nb);
    auto dom_end = std::span(interval_scratch).subspan(nb, nb);
    auto pdom_begin = std::span(interval_scratch).subspan(2 * size_t(nb), nb);
    auto pdom_end = std::span(interval_scratch).subspan(3 * size_t(nb), nb);
    std::ignore =
        gns::calculate_dominance_intervals_given_dominators_and_forest<
            version_v>(dom_begin, dom_end, forest1, idom1,
                       std::views::iota(uintlen_t(), nb));
    std::ignore =
        gns::calculate_dominance_intervals_given_dominators_and_forest<
            version_v>(pdom_begin, pdom_end, pforest1, pd1,
                       std::views::iota(uintlen_t(), nb));
    std::ignore =
        gns::calculate_depth_first_intervals_given_both_dominance_intervals<
            version_v>(
            dom_begin, dom_end, pdom_begin, pdom_end, walk_begin, walk_end,
            walk_parent, succs1, std::span<const uintlen_t>(order),
            [](auto &&...) noexcept {}, // entry
            [](auto &&...) noexcept {}, // tree : not step 1 's
            [&](gns::edge_id_t<version_v> edge_id, bool structured) noexcept {
              if (!structured)
                removed1[edge_id.index] =
                    1; // the irreducible back edge : a goto
            },
            [](auto &&...) noexcept {},  // cross : not step 1 's
            [](auto &&...) noexcept {},  // forward : not step 1 's
            [](auto &&...) noexcept {}); // exit
  }
  // ---- the step-1-cleaned graph ( succs2 , edge2_of traces to the
  // input ids ) -- packed BY ROWS : the row owns its `from` for
  // free , no get_edge_from binary search walks , the CSR discipline .
  gns::treversal_result_t<version_v> succs2{};
  std::vector<uintlen_t> edge2_of{};
  {
    auto eids1 = succs1.edge_range();
    succs2.nodes_index.assign(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b) {
      uintlen_t keep = 0;
      for (auto e : eids1[b])
        if (!removed1[e.index])
          ++keep;
      succs2.nodes_index[b] = keep;
    }
    uintlen_t total = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t len = succs2.nodes_index[b];
      succs2.nodes_index[b] = total;
      total += len;
    }
    succs2.edges.assign(total, 0);
    edge2_of.assign(total, 0);
    std::vector<uintlen_t> fill = succs2.nodes_index;
    for (uintlen_t b = 0; b < nb; ++b)
      for (auto e : eids1[b]) {
        if (removed1[e.index])
          continue;
        succs2.edges[fill[b]] = e.to;
        edge2_of[fill[b]] = edge1_of[e.index];
        ++fill[b];
      }
  }
  const auto preds2 = succs2.make_inv(nb);
  // ---- step 2 : identify dominance and post-dominance ( on the
  // step-1-cleaned rows )
  const auto idom2 = gns::calculate_dominators_from_entry<version_v>(
      entry_node, succs2, preds2);
  const auto forest2 =
      gns::make_dominator_forest_given_dominators<version_v>(idom2);
  {
    auto iv = gns::calculate_dominance_intervals_given_dominators_and_forest<
        version_v>(forest2, idom2);
    sese.interval_begin = std::move(iv.first);
    sese.interval_end = std::move(iv.second);
  }
  {
    // the cleaned exits : the rows with no valid slot left
    std::vector<uintlen_t> exits{};
    for (uintlen_t b = 0; b < nb; ++b)
      if (std::ranges::empty(succs2.range()[b]))
        exits.push_back(b);
    sese.pdom.assign(nb, none_v);
    if (!exits.empty()) {
      const auto pd = gns::calculate_post_dominators_from_exits<version_v>(
          std::span<const uintlen_t>(exits), succs2);
      for (uintlen_t b = 0; b < nb && b < uintlen_t(pd.size()); ++b)
        sese.pdom[b] = pd[b] < nb ? pd[b] : none_v;
    }
    const auto pforest =
        gns::make_dominator_forest_given_dominators<version_v>(sese.pdom);
    auto piv = gns::calculate_dominance_intervals_given_dominators_and_forest<
        version_v>(pforest, sese.pdom);
    sese.pdom_interval_begin = std::move(piv.first);
    sese.pdom_interval_end = std::move(piv.second);
  }
  // ---- step 3 : identify the natural loops -- the loop stack
  sese.loops =
      gns::calculate_natural_loops_with_header_given_dominance_intervals<
          version_v>(sese.interval_begin, sese.interval_end, preds2, true);
  sese.inner_loop_of_node.assign(nb, none_v);
  sese.outer_loop_of_loop.assign(nb, none_v);
  sese.nest_of_loop.assign(nb, 0);
  gns::calculate_nesting_of_natural_loop_headers<version_v>(
      sese.loops, sese.inner_loop_of_node, sese.outer_loop_of_loop,
      sese.nest_of_loop);
  // the frontiers ( the merge map ) on the same cleaned graph
  sese.frontiers =
      gns::calculate_dominance_frontiers_given_dominators<version_v>(idom2,
                                                                     preds2);
  sese.post_frontiers =
      gns::calculate_post_dominance_frontiers_given_post_dominators<version_v>(
          sese.pdom, succs2);
  // ---- step 4 : remove and log all edges that violate the SESE
  // condition -- the CROSS edges . THE KERNEL ROUND : the same walk
  // re-run over the CLEANED rows with the step-2 tables ( the
  // recomputation IS the point -- the banner 's step-2 ruling ) and
  // every edge -- tree , back , cross or forward -- answers its
  // structured flag straight off the CSR ; a false flag is a cross
  // edge ( a goto ) . After step 1 every back edge is a loop back (
  // the flag answers true ) ; the uniform four-class read keeps the
  // round honest anyway .
  std::vector<char> removed4(succs2.edge_count(), 0);
  {
    zero_walk();
    const auto mark_cross = [&](gns::edge_id_t<version_v> edge_id,
                                bool structured) noexcept {
      if (!structured)
        removed4[edge_id.index] = 1; // the cross edge : a goto
    };
    std::ignore =
        gns::calculate_depth_first_intervals_given_both_dominance_intervals<
            version_v>(
            sese.interval_begin, sese.interval_end, sese.pdom_interval_begin,
            sese.pdom_interval_end, walk_begin, walk_end, walk_parent, succs2,
            std::span<const uintlen_t>(order),
            [](auto &&...) noexcept {},  // entry
            mark_cross,                  // tree
            mark_cross,                  // back
            mark_cross,                  // cross
            mark_cross,                  // forward
            [](auto &&...) noexcept {}); // exit
  }
  // ---- the sorted removed list ( the input ids , ascending , with
  // the reason row ) -- the two masks walked in ROW order ( = the
  // flat id order , both traces monotone ) and MERGED : one pass ,
  // no sort , no copies ( the ids are pairwise distinct across the
  // rounds : a round-1 edge is not in succs2 at all ) .
  {
    // the id rows alone ( the targets never enter the merge -- the
    // row order IS the flat id order , both traces monotone )
    auto ids1 = succs1.index_range();
    auto ids2 = succs2.index_range();
    // the two cursors : each parks on the next removed edge of its
    // mask , in row order
    uintlen_t b1 = 0, k1 = 0, b2 = 0, k2 = 0;
    uintlen_t id1 = none_v, id2 = none_v;
    auto next1 = [&]() noexcept -> bool {
      for (; b1 < nb; ++b1, k1 = 0)
        for (; k1 < uintlen_t(std::ranges::size(ids1[b1])); ++k1)
          if (removed1[ids1[b1][k1]]) {
            id1 = edge1_of[ids1[b1][k1]];
            return true;
          }
      return false;
    };
    auto next2 = [&]() noexcept -> bool {
      for (; b2 < nb; ++b2, k2 = 0)
        for (; k2 < uintlen_t(std::ranges::size(ids2[b2])); ++k2)
          if (removed4[ids2[b2][k2]]) {
            id2 = edge2_of[ids2[b2][k2]];
            return true;
          }
      return false;
    };
    bool has1 = next1(), has2 = next2();
    while (has1 || has2) {
      if (has2 && (!has1 || id2 < id1)) {
        sese.removed_edges.push_back(id2);
        sese.removed_is_irreducible.push_back(0); // the step-4 violator
        ++k2;
        has2 = next2();
        continue;
      }
      sese.removed_edges.push_back(id1);
      sese.removed_is_irreducible.push_back(1); // the step-1 irreducible
      ++k1;
      has1 = next1();
    }
  }
  // ---- step 5 : the cleaned SESE graph ( the final rows + trace )
  // -- packed BY ROWS too ( no get_edge_from walk )
  {
    auto eids2 = succs2.edge_range();
    sese.cleaned.nodes_index.assign(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b) {
      uintlen_t keep = 0;
      for (auto e : eids2[b])
        if (!removed4[e.index])
          ++keep;
      sese.cleaned.nodes_index[b] = keep;
    }
    uintlen_t total = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t len = sese.cleaned.nodes_index[b];
      sese.cleaned.nodes_index[b] = total;
      total += len;
    }
    sese.cleaned.edges.assign(total, 0);
    sese.cleaned_edge_of.assign(total, 0);
    std::vector<uintlen_t> fill = sese.cleaned.nodes_index;
    for (uintlen_t b = 0; b < nb; ++b)
      for (auto e : eids2[b]) {
        if (removed4[e.index])
          continue;
        sese.cleaned.edges[fill[b]] = e.to;
        sese.cleaned_edge_of[fill[b]] = edge2_of[e.index];
        ++fill[b];
      }
  }
  // ---- step 5 ( the stack ) : the subgraph stack of nesting SESE
  // regions . The candidate pairs : every node a with b = pdom ( a )
  // ( the post-dominance face -- the join table IS the structure
  // source ) , plus every remaining edge a -> b with dom ( a , b )
  // and pdom ( b , a ) ( the literal core rule , subsumed by the
  // immediate pairs but scanned anyway , deduped ) . The members :
  // every x with a dom x and b pdom x ( both interval containments )
  // -- the entry , the exit , the arms and the bodies between them .
  {
    std::vector<std::array<uintlen_t, 2>> pairs{};
    for (uintlen_t a = 0; a < nb; ++a) {
      const uintlen_t b = sese.pdom[a];
      if (b == none_v || b == a || !sese.dominates(a, b))
        continue;
      pairs.push_back({a, b});
    }
    {
      auto clean_rows = sese.cleaned.range();
      for (uintlen_t a = 0; a < nb; ++a)
        for (uintlen_t b : clean_rows[a])
          if (sese.dominates(a, b) && sese.post_dominates(b, a))
            pairs.push_back({a, b}); // subsumed , deduped below
    }
    std::sort(pairs.begin(), pairs.end());
    pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
    auto loop_rows = sese.loops.range();
    // THE MEMBER SCAN ( the ledger 's honest cost , fixed ) : the
    // candidate set of ( a , b ) is a 's DOM SUBTREE -- the dom-preorder
    // entry times [ ib [ a ] , ie [ a ] ] form ONE contiguous run -- so
    // the walk rides the node-at-entry-time table ( built once , one
    // 2nb row ) and pays the subtree sizes instead of a whole-graph
    // sweep per pair ( the old O ( pairs x nb ) face ) . the members
    // still ascend ( each row sorts , the same rows the emission and
    // the oracle read ) .
    std::vector<uintlen_t> node_at_entry{};
    {
      node_at_entry.assign(2 * nb + 2, none_v);
      for (uintlen_t x = 0; x < nb; ++x)
        if (sese.interval_begin[x])
          node_at_entry[sese.interval_begin[x]] = x;
    }
    struct built_region_t {
      uintlen_t entry{}, exit{}, n{};
      region_kind_e kind{region_kind_e::none_v};
      std::vector<uintlen_t> members{};
    };
    std::vector<built_region_t> built{};
    for (auto &&[a, b] : pairs) {
      built_region_t r{};
      r.entry = a;
      r.exit = b;
      for (uintlen_t v = sese.interval_begin[a]; v <= sese.interval_end[a];
           ++v) {
        const uintlen_t x = node_at_entry[v];
        if (x == none_v || !sese.post_dominates(b, x))
          continue;
        r.members.push_back(x);
      }
      std::sort(r.members.begin(), r.members.end());
      if (r.members.empty())
        continue;
      r.n = uintlen_t(r.members.size());
      // the advisory kind : the entry IS a loop header -> the loop
      // region ( the while ) ; else the entry branching into the
      // region -> the if / merge region ; else the chain . A loop
      // nested DEEPER inside does not make the region a loop -- the
      // aa13 diamond wrapping the rotated loop answers if_v , its
      // loop rides the LOOP stack
      r.kind = region_kind_e::chain_v;
      if (!std::ranges::empty(loop_rows[a]))
        r.kind = region_kind_e::loop_v;
      else {
        uintlen_t distinct = 0;
        uintlen_t first = none_v;
        for (uintlen_t slot : raw_rows[a]) {
          if (slot >= nb)
            continue;
          if (!std::binary_search(r.members.begin(), r.members.end(), slot))
            continue;
          if (!distinct) {
            first = slot;
            distinct = 1;
          } else if (slot != first)
            distinct = 2;
        }
        if (distinct == 2)
          r.kind = region_kind_e::if_v;
      }
      built.push_back(std::move(r));
    }
    // the stack order : outermost first ( the member count desc ,
    // the ( entry , exit ) tiebreak ) ; the parent = the smallest
    // strictly-containing region
    std::stable_sort(
        built.begin(), built.end(),
        [](const built_region_t &x, const built_region_t &y) noexcept {
          if (x.n != y.n)
            return x.n > y.n;
          if (x.entry != y.entry)
            return x.entry < y.entry;
          return x.exit < y.exit;
        });
    const uintlen_t nr = uintlen_t(built.size());
    // THE PARENT SCAN ( the ledger 's honest cost , fixed ) : the
    // containment is the ENDPOINT TEST -- members ( a2 , b2 ) ⊆
    // members ( a1 , b1 ) iff a1 dom a2 AND b1 pdom b2 ( the OUTER
    // exit post-dominates the INNER exit ) : dominance and
    // post-dominance are transitive and the inner entry / exit are
    // themselves members of both rows . two O ( 1 ) interval tests
    // replace the old linear member-merge walk per candidate pair .
    sese.regions.assign(nr, sese_region_t{});
    sese.region_members.nodes_index.assign(nr, 0);
    uintlen_t total = 0;
    for (uintlen_t i = 0; i < nr; ++i) {
      sese.region_members.nodes_index[i] = total;
      total += built[i].n;
    }
    sese.region_members.edges.assign(total, 0);
    for (uintlen_t i = 0; i < nr; ++i) {
      sese.regions[i].entry = built[i].entry;
      sese.regions[i].exit = built[i].exit;
      sese.regions[i].kind = built[i].kind;
      sese.regions[i].n_members = built[i].n;
      sese.regions[i].parent = none_v;
      std::copy(built[i].members.begin(), built[i].members.end(),
                sese.region_members.edges.begin() +
                    intlen_t(sese.region_members.nodes_index[i]));
      // the parent : the first ( smallest , outermost-first order )
      // region strictly containing this one -- the endpoint test ,
      // no member walks
      for (uintlen_t j = 0; j < i; ++j) {
        if (built[j].n <= built[i].n)
          continue;
        if (!sese.dominates(built[j].entry, built[i].entry) ||
            !sese.post_dominates(built[j].exit, built[i].exit))
          continue;
        sese.regions[i].parent = j;
        break;
      }
    }
  }
  return sese;
}

// ---------------------------------------------------------------------------
// the assembly driver : the whole structure plan off the raw rows
// ---------------------------------------------------------------------------
// THE FIX : the structure comes from the SESE plan first -- the
// five-step removal answers the tables ( the dominance and the
// post-dominance of the step-1-cleaned graph , the loop stack , the
// subgraph stack , the sorted removed list ) , and the form tables
// ride on top of it : the loop forms over the SESE loop rows ( the
// census still reads the RAW rows -- the removal never touches a
// natural-loop back edge , so the ladder 's own reads stay true ) ,
// the if forms over the RAW two-arm guards with the SESE join table
// ( the step-2 pdom ) and the SESE loop rows as the barrier , the
// irreducible mask over the removed irreducible edges . NOTE the
// semantic shift : plan.interval_* is now the CLEANED graph 's
// dominance ( identical on reducible graphs , the SESE truth on the
// partial ones ) . layout_order is the client 's emission order ( the
// blocks in the order they will be written ) ; unlisted blocks answer
// unplaced and the position-needing forms fall to catch_all .
template <version_t version_v> struct structure_plan_t {
  sese_structure_t<version_v> sese{};
  std::vector<uintlen_t> interval_begin{}, interval_end{};
  gns::treversal_result_t<version_v> loops{};
  std::vector<uintlen_t> pdom{};
  std::vector<uintlen_t> layout_pos{};
  std::vector<loop_form_t> loop_form_of{};
  std::vector<if_form_t> if_form_of{};
  std::vector<char> irreducible{};
  MJZ_CX_FN bool dominates(uintlen_t dom, uintlen_t sub) const noexcept {
    if (dom >= interval_begin.size() || sub >= interval_end.size())
      return false;
    if (!interval_begin[dom] || !interval_begin[sub])
      return false; // unreachable-from-entry : no dominance claim
    return interval_begin[dom] <= interval_begin[sub] &&
           interval_end[sub] <= interval_end[dom];
  }
  MJZ_CX_FN bool is_header(uintlen_t node) const noexcept {
    return node < uintlen_t(loops.node_count()) &&
           !std::ranges::empty(loops.range()[node]);
  }
};

template <version_t version_v, class R = std::span<const uintlen_t>>
MJZ_CX_FN structure_plan_t<version_v>
calculate_structure_plan(const gns::basic_forest_t<version_v, R> &succs_of_node,
                         uintlen_t entry_node,
                         const auto &layout_order) noexcept {
  structure_plan_t<version_v> plan{};
  const uintlen_t nb = succs_of_node.node_count();
  if (!nb)
    return plan;
  auto raw_rows = succs_of_node.range();
  // the SESE plan first -- the fix ( the structure from the
  // post-dominance and the dominance frontiers )
  plan.sese = calculate_sese_structure<version_v>(succs_of_node, entry_node);
  plan.interval_begin = plan.sese.interval_begin;
  plan.interval_end = plan.sese.interval_end;
  plan.loops = plan.sese.loops;
  plan.pdom = plan.sese.pdom;
  // the layout positions ( the emission order , none_v = unplaced )
  plan.layout_pos.assign(nb, none_v);
  {
    uintlen_t at = 0;
    for (const auto &order_slot : layout_order) {
      const uintlen_t b = uintlen_t(order_slot);
      if (b >= nb || plan.layout_pos[b] != none_v)
        continue; // junk / a duplicate entry : not the layout 's claim
      plan.layout_pos[b] = at++;
    }
  }
  // the loop forms : one row per header ( the SESE loop rows , the
  // census reading the RAW rows )
  plan.loop_form_of.assign(nb, loop_form_t{});
  {
    auto loop_rows = plan.loops.range();
    for (uintlen_t h = 0; h < nb; ++h)
      if (!std::ranges::empty(loop_rows[h]))
        plan.loop_form_of[h] = calculate_loop_form<version_v>(
            succs_of_node, loop_rows[h], plan.layout_pos);
  }
  // the if forms : every two-arm guard ( the RAW face ) with the SESE
  // join table , the barrier = the enclosing loop headers
  plan.if_form_of.assign(nb, if_form_t{});
  {
    gns::treversal_result_t<version_v> enclosing{}; // block -> headers
    enclosing.nodes_index.assign(nb + 1, 0);
    {
      auto loop_rows = plan.loops.range();
      for (uintlen_t h = 0; h < nb; ++h)
        for (const auto &member : loop_rows[h])
          if (uintlen_t(member) < nb)
            ++enclosing.nodes_index[uintlen_t(member) + 1];
      for (uintlen_t b = 0; b < nb; ++b)
        enclosing.nodes_index[b + 1] += enclosing.nodes_index[b];
      enclosing.edges.assign(enclosing.nodes_index[nb], 0);
      std::vector<uintlen_t> fill = enclosing.nodes_index;
      for (uintlen_t h = 0; h < nb; ++h)
        for (const auto &member : loop_rows[h])
          if (uintlen_t(member) < nb)
            enclosing.edges[fill[uintlen_t(member)]++] = h;
    }
    std::vector<char> barrier(nb, 0);
    std::vector<char> arm0(nb, 0), arm1(nb, 0);
    auto enclosing_rows = enclosing.range();
    for (uintlen_t b = 0; b < nb; ++b) {
      if (make_branch_face(raw_rows[b], nb).n_valid != 2)
        continue; // only a two-arm guard is an if
      for (uintlen_t h : enclosing_rows[b])
        if (h < nb)
          barrier[h] = 1;
      plan.if_form_of[b] = calculate_if_form<version_v>(
          succs_of_node, b, plan.pdom[b], barrier, arm0, arm1);
      for (uintlen_t h : enclosing_rows[b])
        if (h < nb)
          barrier[h] = 0; // reset for the next guard
    }
  }
  // the irreducible mask : the step-1 removed edges ' endpoints ( the
  // blocks of the cycles no loop row covers -- the goto territory ) ,
  // read BY ROW ( the row owns its `from` for free -- no get_edge_from
  // binary searches ; the removed list is sorted ascending , the
  // membership + reason ride one lower_bound over the parallel rows )
  plan.irreducible.assign(nb, 0);
  {
    auto raw_eids = succs_of_node.edge_range();
    for (uintlen_t b = 0; b < nb; ++b)
      for (auto in_eid : raw_eids[b]) {
        const auto it =
            std::lower_bound(plan.sese.removed_edges.begin(),
                             plan.sese.removed_edges.end(), in_eid.index);
        if (it == plan.sese.removed_edges.end() || *it != in_eid.index)
          continue; // not a removed edge
        if (!plan.sese.removed_is_irreducible[uintlen_t(
                it - plan.sese.removed_edges.begin())])
          continue; // a step-4 cross edge : not the irreducible face
        plan.irreducible[b] = 1;
        if (in_eid.to < nb)
          plan.irreducible[in_eid.to] = 1;
      }
  }
  return plan;
}

}; // namespace structure_ns
} // namespace mjz::opt_ns
#endif // MJZ_SRC_OPT_structure_FILE_
