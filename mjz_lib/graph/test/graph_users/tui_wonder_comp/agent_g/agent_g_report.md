# agent_g -- THE MENAGERIE ARCADE ( the tui_wonder_comp fleet )

the theme : creature games -- animals as graph walkers over the repo 's own
kernels . every game re-derives over the PUBLIC surface ( the star
linear-analysis lattice 's make / make_copy_targets / make_oracle +
update_opeartions / update_opeartion_oracle ) , the judge TU runs all four
headers in ONE translation unit ( clean under the strict clang-19 line ,
MALLOC_CHECK_=3 ) .

## the four games

| # | game | the story | the surface exercised | facts | self-fuzz | frames |
|---|------|-----------|------------------------|-------|-----------|--------|
| 1 | antmarch | the ant column on the LEAPFROG LADDER ( every ant smells i-1 + the rope i-3 ) : the idom ladder shortcut-cuts , the dead scouts ( uninit barriers ) freeze the band at the join ceiling , the live rope carries SAGE | the lattice star end-to-end + the SET-BASED DOMINATOR brute ( the ground oracle pins the copy-target twin ) + the EAGER BAND-WALK brute ( the flash oracle pins the final words ) | 17 | 1500 | 12 x 24x80 |
| 2 | fireflyglade | the flash bush : the wave climbs the dominance floors ( the crown junction RIDES DEPTH 2 -- the fork merge 's idom is the lantern itself ) , the SEL merges crown SAGE , the dark fireflies keep their barriers , the join LAWS sweep | the lattice star + the join-op semilattice laws ( commutativity , associativity , idempotence , the packed-lattice table , the CPY identity ) + the depth law | 19 | 2700 | 12 x 24x80 |
| 3 | flywaygate | the migration gates : the WAVE rides the breadth-first legs ( 6 legs , 12 live lakes , the lost lakes never see a flock ) while the WIND WORDS ride the dominance ladder -- two maps of one flyway | search_breadth_first.hpp ( calculate_breadth_first_levels_no_parent + for_each_unreachable_block , the callback-driven BFS ) + the lattice star + the queue-BFS brute + the unreachable-set brute | 18 | 1500 | 12 x 24x80 |
| 4 | lemmingrace | the circling run : the run edges CIRCLE , the strongly-connected kernels find the CIRCLING PACKS ( the mills {d1,d3} + {d5,d6} ) , the condensation walks a Kahn line , and the DREAD WORDS ride the lattice over that line -- the dark mill holds its barrier , the junction joins SAGE | scc.hpp ( calculate_strongly_connected_components_with_index ) + the lattice star + the mutual-reachability partition brute + the DAG-on-the-line invariant | 17 | 1500 | 12 x 24x80 |

the aggregate : `agent_g_all.hpp` -- `run_agent_g_all()` sums the four run
faces ( 71 facts PASS , 0 FAIL , 7200 self-fuzz checks , 0 fails , 48
distinct 24x80 frames ) .

## the standing invariants ( every game rides them )

1. THE CRITERION : `make() == make_oracle()` on every draw ( the author 's
   own " eger and fixpoint are the same " ask , carried onto the renamed
   faces ) -- pinned as the FIRST fact of every game + on every fuzz draw .
2. THE COUNT : the sweep 's return == the oracle 's return == the
   changed-words diff .
3. THE VALVES : the second sweep + the second oracle price zero over the
   fixpoint .
4. THE BRUTES : four DIFFERENT independent oracles -- the set-based
   dominator fixpoint ( antmarch ) , the eager band walk ( antmarch ) , the
   join-table laws + the depth law ( fireflyglade ) , the queue BFS + the
   unreachable set ( flywaygate ) , the mutual-reachability classes +
   the Kahn-line DAG invariant ( lemmingrace ) .
5. THE FRAMES : every TUI frame 24 lines x 80 columns , 12 distinct frames
   per game ( the wave / the march / the front / the walk move with the
   frame index ) .

## the bug find ( pinned in fireflyglade )

**the collision cell : `join_lattice(make_lattice(value_alias_op))` returns
`impure_or_constlike_op` ( ASH ) instead of `value_alias_op` ( CPY )** --
the make_lattice/join_lattice ROUND-TRIP breaks on the singleton {CPY}
mask . the minimal repro ( ssa_linear_analysis.hpp , the def_t face ) :

```cpp
using d_t = mjz::graph_ns::def_linear_analysis_result_t<>;
constexpr auto w = d_t::def_t::make_def(4, d_t::def_t::value_alias_op);
static_assert(d_t::def_t::make_lattice(w.op()) == 0b00010000);
auto o = d_t::def_t::join_lattice(w.get_lattice());
// o == 0 ( impure_or_constlike_op )  -- WRONG , expected value_alias_op
```

the root : `join_op_impl` has TWO identity-ish elements ( ASH folds as the
fold seed , CPY returns the other side ) and their mutual cell
`join_op(ASH, CPY)` answers ASH ( the `value_alias_op == b` check fires
first ) -- so the packed-lattice fold , which seeds `acc = ASH` and folds
bit 4 , loses the singleton . impact : LATENT ( no sweep path feeds a
singleton {CPY} lattice -- unreducible / alias defs never query -- and the
criterion + counts held over ~12k fuzz draws ) , but the public
join_lattice face breaks its own round-trip there . verified : every OTHER
singleton mask round-trips , every 256-mask fold is order-independent , and
the pair-law `join_lattice((1<<a)|(1<<b)) == join_op(a,b)` holds on all 64
pairs save ( CPY , CPY ) .

## what i wondered about most

whether the sweep 's lattice is REALLY the transitive join of the args '
seeds -- the chain says NO ( a pure chain keeps every seed : the arrival
discipline gates the join behind the dominance floors ) while the braid
says YES at the shared floor -- so i re-derived the actual semantics ( the
band walk : the join rides the depth band ABOVE the target 's floor ,
unreducibles cut the band ) and pinned it as the eager brute that the
oracle agrees with on ten thousand draws .
