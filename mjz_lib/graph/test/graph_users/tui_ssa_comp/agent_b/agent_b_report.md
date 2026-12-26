# agent_b_report.md -- the ssa_comp entry ( the 4 projects + the bonus )

the brief : 4 interactive TUI games as self-contained headers in
`tui_ssa_comp/agent_b/` , the theme = the most creative use of the
graph lib + `mjz_lib/graph/opt/ssa_linear_analysis.hpp` , judged by
the `tui_comp/JUDGMENT.md` bar : mechanics ARE the kernel contracts ,
24x80 dual-pane frames audited in-run , ~20 pinned facts per project ,
>= 3'000 deterministic-LCG fuzz checks vs an INDEPENDENT brute oracle ,
TU gate 0-warning , aggregate TU green .

## the fleet

| # | game | the file | the mechanic ( one line ) | facts | fuzz |
|---|------|----------|--------------------------|-------|------|
| 1 | **ladderforge** | `usage_ladderforge.hpp` | the join-ladder duel hall : the LCG dealer deals two alloys , the smith calls the merged rung , the referee IS `def_t::join_op` -- the full 8x8 ruled matrix , the 6 family trials , the 12-def forge fire | 37 | 6'450 |
| 2 | **mirrormarch** | `usage_mirrormarch.hpp` | the dominator-woods caravan : 13 waypoints , two impure springs , and at EVERY step the mirror check re-runs `make()` vs `make_eager()` ( + the 5 thin faces ) -- the reflected words must match at every waypoint | 27 | 3'321 |
| 3 | **copypods** | `usage_copypods.hpp` | the copy-compression garden : graft pods on tendrils , the kernel's own copy pass compresses every chain ( the 1-arg contract , the 0/2-arg uninit , the degenerate 2-cycle -> depconst , the no-alias-targets-a-copy end state ) | 30 | 3'060 |
| 4 | **wordmine** | `usage_wordmine.hpp` | the staircase mine : dig the Omega(n^2) vein , the shift bill prices three crews -- the eager shovels ( measured m(m+1)/2 hops EXACT ) , the df walkie one-step climbs , and the crane = the NEW `make_eager_lift` face ( O(log^2) cells per band ) | 25 | 3'054 |

**totals : 119 pinned facts / 0 failed , 15'885 self-fuzz checks / 0
fails , 48 frames audited 24x80 ( 12 per game ) .**

## how the kernel contracts ARE the games

- ladderforge : every duel verdict is a `join_op` call ( 64 cells ,
  both orders , vs my independent ruled matrix ) ; the family trials
  are `is_in_class` / the six family predicates vs my literal op sets
  ( incl the unpredictable override for the impure ash + uninit ) ;
  the forge fire is ONE `make()` call whose 12 words are pinned as
  literals AND checked against the independent oracle .
- mirrormarch : the wood's idoms / depths / dominates are the CHK
  oracle differential ; the two-spring fork is the self-idom
  virtual-root seat ( the word keeps an invalid target -- the join
  floor is the whole entry family ) ; the twin-mix lifts scale+sum
  to linear AT the virtual root ; the dale-choose over an alias
  stays choose -- the triviallike absorption ; the mirror mechanic
  runs `make` + `make_eager` ( + levels / memo / loop / dp / df )
  per frame .
- copypods : `update_all_copy_targets` / `find_root_cpy_def` /
  `get_def_alias` / `get_aliased_target` ARE the grafting moves ;
  the pinned garden's op sweep is a NO-OP ( `total_update_count ==
  0` -- the copy pass did all the work ) , the compression
  end-state , the 2-cycle SCC , the const-impure classmate are the
  pinned seats .
- wordmine : the rungs' word-targets are ALL H1 ( the idom
  contract ) , the eager bill is the honest replica of
  `update_operation_egare` 's walk ( the same floor , the same cuts )
  and the lower-bound exhibit for the whole re-walk class ; the
  crane is the new face ( see complexity_bonus.md ) .

## the independent oracle ( the anti-self-referential rule )

`agent_b_bits_.hpp` carries my own : CHK iterative dominator fixpoint
over the users graph ( the entry set = the impures ONLY , the virtual
super-root ) ; the fold ( the copy 1-arg contract + the copy-target
extension + the non-visited class + the const->uninit rule ) ; the
classify ( the subgraph walk join , bitset marks ) ; the naive jacobi
sweep to the fixpoint . NOTHING in the oracle calls the kernel -- the
differential IS the game . every game's fuzz rides it ( 1'090 draws '
worth across the four fuzz loops + the 4'000-draw de-risk harness
before any game was written ) .

## the TU gates ( the judge re-runs these )

- per game : `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow -o tu_<name>
  tu_<name>.cpp` -- 0 warnings , exit 0 , facts + fuzz all green ;
- the aggregate : `tu_agent_b_all.cpp` -- all four headers in ONE
  translation unit , 0 warnings , exit 0 ( the guard-collision +
  self-containment proof for the folder ) ;
- the frames : `agent_b_frame_audit_` runs in `run_<name>()` per
  frame : exactly 24 lines x 80 visible columns each , plain ASCII
  ( every escape trivially CSI-complete ) , dual-pane 48 + 1 + 31 .

## the complexity bonus

see `complexity_bonus.md` ( in this folder ) . the short version :

1. **the new face** `agent_b_update_operation_egare_lift` +
   `agent_b_make_eager_lift_` ( `agent_b_lift_.hpp` ) : the df-band
   join equation on the idom tree -- binary lifting + HLD + one
   segment tree of `join_op` cells , O ( log^2 ) per band , O ( ( n +
   m_args ) log^2 n ) per sweep pass , landing words IDENTICAL to
   `make()` on 7'000+ differential checks ;
2. **the lower bound** : the staircase family -- the eager re-walk
   class pays m(m+1)/2 hops EXACTLY ( measured at m = 4,8,12,16,20,
   24,32,48,64 ) = Theta ( n^2 ) , the proof in the bonus file ;
   the df one-step climbs pay the same class ( measured 374 > the
   eager's 300 at m=24 ) ;
3. **the bills** : m=64 : 2080 eager hops vs 508 lift cells ( 4.1x
   and widening ) .

## the honest frictions

1. **join ( ash , alias ) = ash** : the alias absorption overrides
   the ash-bottom rule ( matrix cell (0,4) ) -- the ALGO ladder
   story needs the footnote .
2. the family predicates carry the **unpredictable override** : the
   impure ash + the uninit belong to no family but the ash class ,
   while const / depconst ashes ARE members of every family .
3. `immediate_dominators()` / `dominance_depth()` are non-const -- a
   const-view friction ( every read needs a copy ) .
4. the kernel `dominance_depth` = my depth + 1 ( the virtual-root
   offset ) -- only the OFFSET is pinnable , never the raw value .
5. my first lift face had a real bug ( the fold_up chain-hop broke at
   non-root chain heads , found by the 4'000-draw de-risk harness at
   draw 1010 -- 6/4'000 undershoots ) -- fixed and re-swept to 0 .

## the files

```
tui_ssa_comp/agent_b/
  agent_b_bits_.hpp        the shared kit : LCG , frames , facts , the independent oracle
  agent_b_lift_.hpp        the NEW lift face + the staircase family + the hop replica
  usage_ladderforge.hpp    game 1
  usage_mirrormarch.hpp    game 2
  usage_copypods.hpp       game 3
  usage_wordmine.hpp       game 4
  complexity_bonus.md      the lower-bound proof + the bills
  agent_b_report.md        this file
```

the commits on `sub/comp_b` : `2d04617` ( ladderforge ) , `0cecb68`
( mirrormarch ) , `72e16e6` ( copypods ) , `55a42b2` ( wordmine ) ,
+ the bonus + report commit .
