# agent_f_report.md -- THE FOUNDRY AND ASSAY OFFICE

the theme seat : the material engines -- alloy crucibles , assay
furnaces , temper schedules , the machinery of melting , testing and
proving metal . four games , one aggregate , every one over the repo 's
own graph kernels with an INDEPENDENT brute oracle , pinned facts , a
deterministic LCG self-fuzz , and 12 frames x 24 lines x 80 columns of
watchable story .

## the four games

| # | game | what it does | facts | fuzz checks |
|---|------|--------------|------|-------------|
| 1 | **cruciblefire** | the alloy crucible : 12 charges melt over a def-use DAG , the star lattice grades every charge ( FIRE / BRASS / BELL / TOOL / POUR / MELD / WILD / BLACK ) , the barriers ( the fire , the pig iron , the void charge ) block the bands | 18 | 1,200 ( + a 12,000-check one-off stress lane , 0 fails ) |
| 2 | **cupelbeads** | the assay cupel : the SCC kernels coalesce the strongly connected specks into BEADS ( the noble metal ) , the acyclic specks stay single ( the litharge soaks the cupel ) , the condensation DAG is the drainer , the class list is the draw order ( reverse topological ) | 15 | 900 |
| 3 | **temperrack** | the temper rack : the natural-loop kernels read the back edges as temper cycles ( the outer 5-blade cycle rides the nested inner 2-blade one inside it , the twin rides alone ) , the nesting kernel stacks them | 15 | 900 |
| 4 | **quenchwave** | the quench tank : the hot ingot plunges and the breadth-first kernel ripples the rack -- every band one BFS level ( the wave front ) , every wet slot keeps its tree runner , the cross edges are the eddies | 12 | 900 |

**totals : 60 facts + 3,900 self-fuzz checks + 48 frames ( 12 x 24 x 80
per game ) , 0 fails** -- every binary under MALLOC_CHECK_=3 on the
strict clang-19 lane , and the one-TU judge ( all four headers + the
aggregate in ONE translation unit + the 48-frame audit ) exits 0 .

## the surfaces used

- **cruciblefire** : `ssa_linear_analysis.hpp` -- THE STAR . `make` /
  `make_copy_targets` / `make_oracle` + `update_opeartions` /
  `update_opeartion_oracle` ( the criterion make()==make_oracle() , the
  count law sweep==oracle==diff==3 , the valves ) , `def_t` 's lattice
  words , `join_op` , `dominance_depth` .
- **cupelbeads** : `scc.hpp` -> `scc_analysis.hpp` (
  `calculate_strongly_connected_components_canon_analysis` : the class
  rows , `scc_indices_of_node` , `scc_has_cycle` , `dag_of_sccs` ,
  `partial_node_order` / `compare_fn` ) + `scc_components.hpp` .
- **temperrack** : `dom.hpp` ( `calculate_dominators_from_entry` ,
  `make_dominator_forest_given_dominators` ) + `loop.hpp` (
  `calculate_natural_loops_with_header_given_dominance_intervals` ,
  `calculate_nesting_of_natural_loop_headers` ) + the interval kernel (
  `calculate_dominance_intervals_given_dominators_and_forest` ,
  `calculate_depth_given_immediate_dominators` ) .
- **quenchwave** : `search.hpp` -> `search_breadth_first.hpp` (
  `calculate_breadth_first_levels_and_parent` with the three callbacks
  -- the entry / tree-edge / visited-edge seats ) .

## the independent brutes ( one per game )

1. **cruciblefire** : a naive closure fixpoint -- for every live charge
   join the whole closure below its floor ( gated by the depth of the
   target ) , iterate until the melt stills . no levels , no packed
   lattices , no worklist order . agrees with `make ( )` on every draw
   ( including the 12,000-check stress lane ) .
2. **cupelbeads** : an iterative Kosaraju -- the finish order on the
   flow graph , then the pred-side forests , compared as partitions AND
   as the cross-edge condensation pairs .
3. **temperrack** : Cooper-Harvey-Kennedy idoms ( the rpo + pred
   intersections , iterated ) + the classic natural loops ( the reverse
   reach that avoids the header , unioned per header ) + the containment
   nesting .
4. **quenchwave** : a plain queue BFS with the same every-slot-a-root
   visit rule -- the bands , the parents , the runner counts .

## the frames ( the watchable story )

- **cruciblefire** : the twelve-hour melt -- the charge floor ledger ,
  the heat gauge , the pour meter , the molten / solid / frozen seats ,
  the ladle marker riding the rows , the assay stamp at the end .
- **cupelbeads** : the cupellation -- the muffle climbs , the class
  roster draws seat by seat , the cupel art lights the beads ( O ) and
  the specks ( . ) as they are drawn , the hallmark 925 at the end .
- **temperrack** : the temper schedule -- the soak clock , the cycle
  rows spin their blades ( the > marker rides the cycle one blade per
  frame ) , the hardness gauge climbs with the soak , the TEMPERED
  stamps land .
- **quenchwave** : the quench -- the plunge at band 1 , the wave front
  walks band by band ( the ~~~ ripple ) , the slots wet in order , the
  bath gauge falls , the QUENCHED stamp lands .

## the bug finds

**no hard library bugs** -- every kernel face agreed with its brute on
every draw . three SEMANTIC finds worth the report ( all re-verified ,
none filed as bugs ) :

1. **the const VOID flip** : in `update_all_copy_targets` ->
   `get_updated_target` , a constlike seed that is REACHABLE from an
   impure entry returns `make_uninitialized ( )` while an unreachable
   one stays const ( the pig iron vs the cold-mix facts ) -- and an
   uninitialized seed early-returns unchanged no matter its dep count .
   i expected the const to survive the flame ; the lattice says it goes
   void . consistent on all faces ( criterion 12,000 draws ) .
2. **the self-loop cycles** : the natural-loop kernel counts a self
   loop u->u as a one-blade cycle ( row [ h ] ) -- my first brute
   skipped h==u and 354 of 900 fuzz seats disagreed until i matched the
   classic definition . the kernel is the classic one ; the miss was
   mine , now a pinned brute .
3. **the idom floor gate** : `get_updated_operation_eagar` 's
   `def_depth[dep] <= diving_min` skip -- a charge whose ONLY arg is its
   own idom never folds that arg ( cruciblefire 's c07 keeps WILD even
   with a BLACK arg ) . pinned as a fact , the brute reproduces it .

## what i wondered about most

whether the star 's criterion -- make ( ) == make_oracle ( ) -- is a
ONE-PASS accident or a genuine fixpoint : the oracle is a single
eager pass in index order yet its image is closed under my naive
closure fixpoint ( 12,000 random crucibles , zero drift ) , so the
level sweep , the eager oracle and a third , dumber algorithm all
still at ONE image -- the lattice really is a lattice , not a lane .
