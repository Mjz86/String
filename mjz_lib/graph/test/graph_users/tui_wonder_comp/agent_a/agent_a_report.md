# agent_a -- THE CLOCKWORK ORRERY ( the tui_wonder_comp fleet )

the theme : the timekeeping instruments . every game re-derives over the
repo 's own graph kernels -- the star lattice header carries two of the
four , the mixed surface carries the search / SCC / toposort seats -- and
the judge TU runs all four headers in ONE translation unit with the 48
frame audits ( 24 lines x 80 columns each ) under MALLOC_CHECK_=3 .

| # | game | the surface exercised | facts | self-fuzz |
|---|------|-----------------------|-------|-----------|
| 1 | escapewheel | the lattice 's OWN faces : the 64-cell join table + the 256-cell join_lattice fold ( both priced by the independent brute ladder ) + the semilattice laws + the 64-cell is_in_class family ladder + the def packing/lattice roundtrips + the criterion + the count + the valves + the const-dominance quirk | 24 | 2800 |
| 2 | bellchanges | the BFS kernel over the bell tower 's extent : levels + parents + tree/seen edge callbacks + for_each_unreachable_block + the SCC one-component seat ; THE INVERSION LAW ( ring == inversions + 1 ) as the independent oracle over the 3/4/5-bell permutohedra + the brute BFS queue over the arc-cut towers | 14 | 800 |
| 3 | geartrain | the SCC kernel ( the arbor lock ) + the condensation + the acyclic toposort ( the Kahn waves ) + the BFS drive depths ; the brute closure ( reachability matrix ) + the brute Kahn queue + the fraction-climb ratio almanac | 16 | 1400 |
| 4 | fuseechain | the lattice 's copy-target face : make_copy_targets + the compression contract ( no alias points at an alias ) + get_def_alias + the criterion + the count + the valves + the copy-phase vs sweep image split + the brute seed-chase root oracle | 14 | 1750 |

the totals : 68 facts + 6,750 self-fuzz checks , 0 fails ; 48 frames ,
every one 24 lines x 80 columns , 12 distinct per game .

## the finds ( the quirks , not the bugs )

no wrong answers found -- every brute oracle agreed with every kernel on
every draw . two lattice QUIRKS pinned as facts along the way :

1. **the CPY byte prices ASH** : join_lattice ( 0b00010000 ) answers ASH ,
   not CPY -- the presence fold starts at the ash bottom and the ash
   absorbs the link ( join(ASH,CPY) == join(CPY,ASH) == ASH , while
   join(x,CPY) == x for all eight teeth x ) . commutativity +
   associativity + idempotence all hold over the table , so it is a
   consistent-but-surprising lattice interaction , not a miscomputation .
   pinned in escapewheel 's lattice-roundtrip fact .
2. **the stamped CONST cannot ride** : a constlike seed whose dominator is
   a real def turns UNINITIALIZED through update_all_copy_targets ( the
   get_updated_target was_consteval branch ) . pinned in escapewheel 's
   d8 fact + exercised in the fuzz draws .

## the discipline

every game pins THE CRITERION ( make == make_oracle ) + the count
agreement ( sweep == oracle == the changed-words diff ) + the valves ( a
second sweep + a second oracle price zero ) where the lattice 's faces
ride , and an independent brute oracle per game : the brute join ladder
+ fold ( escapewheel ) , the inversion arithmetic + the brute BFS queue
( bellchanges ) , the reachability closure + the brute Kahn + the
fraction climb ( geartrain ) , the seed-chase root walk ( fuseechain ) .

## what i wondered about most

whether the sweep 's dominance-floor join over the arg closure could
ever disagree with the eager oracle 's worklist -- 6,750 draws say no ,
but the floor 's pruning rule ( def_depth[dep] <= diving_min skipped )
still reads like the one place the two faces could part ways on a shape
no fuzz world has drawn yet .
