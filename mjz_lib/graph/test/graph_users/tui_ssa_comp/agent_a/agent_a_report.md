# agent A -- the ssa_comp report ( 4 projects + the complexity bonus )

the theme : the game mechanics ARE the kernel contracts of
`mjz_lib/graph/opt/ssa_linear_analysis.hpp` -- the join_op semilattice as
the combat table , the seven make faces as the mirrors , the idom targets
of impure entries as the map of rule , the alias/copy-chain compression ,
`total_nonconst_count` , the dominance fields . every project : ONE
self-contained `usage_<name>.hpp` with `run_<name>()` ( the pinned facts +
the deterministic LCG fuzz differential vs MY OWN independent oracle ) ,
`tui_<name>_frame()` ( 24 lines x 80 visible columns , the dual-pane
48+1+31 , audited in-run ) , zero escapes ( CSI-clean by construction ) .

## the four games

| # | file | the one-line mechanic |
|---|------|----------------------|
| 1 | `usage_latticefall.hpp` | the word-forge gauntlet : two essence stones hammered into the conduit slots ; `join_op` IS the fusion combat table ( join(add,mult) = the LINEAR ascension , join(_,select) = the purefunc betrayal ) ; the goal : the artifact chambers d4..d10 ( minus the shielded vassal d7 whose word-target IS its liege d5 ) all stand LINEAR -- the `make_eager` walk is the fire |
| 2 | `usage_wellspring.hpp` | the aquifer court : the impure entries ARE the wells ; every conduit's word target IS its idom ( multi-entry dominators -- the contested chambers fed by two wells become their OWN idoms and the fold denies them a liege ) ; the keeper seals wells : the wrong seal starves the upstream ( nonconst 12 -> 7 , dependent-const words ) , sealing the burst well d4 reunifies the watershed |
| 3 | `usage_mirrors.hpp` | the hall of seven faces : the kernel's seven make faces ( make / eager / memo / loop / dp / df / levels ) are seven mirrors that must land the IDENTICAL words on every world the villain throws ( the self-loop , the 2-cycle cyclone , the alias copy-chain , the const garden early-out lane , the self-select , the cross-town storm ) -- plus the LCG saga of seven randomized attacks , zero cracks ; the eighth mirror is the independent oracle |
| 4 | `usage_wordforge.hpp` | the relay gauntlet : a single-elimination bracket whose merges ARE join_op combats ( the QF join(add,mult) = LINAR , the dark horse ply poisons the cone ) , a Kahn-peeled round schedule ( my own plain toposort oracle ) , and a copy-relay of aliases that must ALL compress onto the champion via `update_all_copy_targets` ' alias-chain compression ; the villain drops the baton ( uninit / const decoy mid-relay ) and the chain stops at the drop |

## the numbers ( every one reproducible from `run_<name>()` )

| project | pinned facts | fuzz checks ( LCG ) | fails |
|---------|-------------:|--------------------:|------:|
| latticefall | 24 | 2,880 ( 320 draws x 9 ) | 0 |
| wellspring | 24 | 4,400 ( 400 draws x 11 ) | 0 |
| mirrors | 30 | 4,000 ( 500 draws x 8 ) | 0 |
| wordforge | 27 | 3,600 ( 400 draws x 9 ) | 0 |
| **the 4 games** | **105** | **14,880** | **0** |

the fuzz differential : every draw generates a random world ( acyclic 80% /
cyclic 20% , random seeds across all 8 ops + consts + uninit + aliases +
self-references ) , then checks the kernel's words against ( a ) the six
other eager faces and ( b ) MY OWN independent oracle -- a plain
re-implementation ( no CSR , no kernel calls ) : the no-root multi-entry
iterative dominators , the `get_updated_target` fold verbatim , the
`find_root_cpy_def` + `get_aliased_target` alias-chain compression , then
the classify sweep to the fixpoint ( the join walk with the target excluded
as the parameter , the unreducible cut , the depth pruning on the kernel's
own depth scale ) -- plus the per-game verdicts ( nonconst / relay /
contested / starved counts ) recomputed from both worlds .

## the complexity bonus ( `usage_liftforge.hpp` + `complexity_bonus.md` )

the adversarial cone-ladder family F_n ( `dk = {k-1, 0}` -- every def 's
idom is the vent , so every eager walk dives the whole prefix ) :

| n | eager pops | lift pops | ratio |
|--:|-----------:|----------:|------:|
| 8 | 56 | 12 | 4.7x |
| 256 | 65,280 | 508 | 128.5x |

the closed forms pinned as facts : `eager(F_n) = n(n-1)` ( Theta(n^2) )
vs `lift(F_n) = 2(n-2)` ( Theta(n) ) -- the sublinear factor . the lift (
my new face `cx_lift` , inside my folder , engine untouched ) : the (
node , cut ) memoized sub-join over the idom chains -- `sub(x,m)` shared
across all defs per pass . the differential : the twin ( my eager pipeline
, walk verbatim , instrumented ) == the kernel's `make_eager` words on
every F_n and 1,700 LCG worlds ; the lift == the twin on all 1,374
acyclic draws ; 3,075 checks , 0 fails . the lower-bound argument ( the
cone-incidence sum , `sum_d |cone(d)| = Theta(n^2)` on F_n -- any
per-def-walk model reads its whole cone regardless of the cut ) and the
honest scope ( the lift is exact on acyclic args graphs ; cyclic worlds
fall back to the twin -- the once-list root-drop divergence ) live in
`complexity_bonus.md` .

## the TU gate ( g++ -std=c++2a -O2 -Wall -Wextra -Wshadow , 0 warnings )

* `tu_latticefall.cpp` , `tu_wellspring.cpp` , `tu_mirrors.cpp` ,
  `tu_wordforge.cpp` , `tu_liftforge.cpp` -- each 0 warnings , exit 0 ,
  0 facts failed .
* `agent_a_all.hpp` + `tu_agent_a_all.cpp` -- the ONE-TU aggregate of all
  five headers : 0 warnings , exit 0 , `agent_a_all: 0 of 5 suites
  failed` ( the guard prefixes lf_/ws_/mr_/wf_/cx_ are disjoint -- the
  judge 's independent TU over the whole folder compiles the same set ) .

## the frames

each game renders 12 frames via `tui_<name>_frame(frame, out)` -- exactly
24 lines x 80 visible columns , the dual-pane 48+1+31 layout , zero
escape sequences ( CSI-clean by construction ) , and EVERY project audits
its own frames in-run ( the line/column count is a pinned fact that
fails the suite if a frame drifts ) .

## honest frictions ( what the work actually cost )

1. the first oracle draft had a backwards virtual-root edge (
   `preds[root].push_back(e)` instead of `preds[e].push_back(root)` ) --
   the dominator rows went all-ones , the " idoms " cycled , and the depth
   walk looped until the OOM killer took the TU . found by line-buffered
   re-runs + a probe harness .
2. the classic multi-entry dominator model ( root inside the dom sets )
   gives the contested chambers the shared ancestor as idom ; the kernel 's
   table gives them THEMSELVES ( probe7 ) . the faithful model : `dom(entry)
   = {entry}` , the virtual root joins no set -- three fuzz draws
   ( 233/249/254 ) pinned the difference before the fix .
3. the kernel 's depth scale ( probe7 ) : unreachable 0 , roots 1 , child
   +1 -- and `diving_min = 0` when the word has no target . my first
   classify used " unlimited " there and over-walked . both fixed in the
   pipeline oracle that all four games now share .
4. the join table is not a total order : `join(impure, x) = x` for
   non-alias x ( impure does NOT absorb ) ; `join(ply,lin) = POLYBST` ( the
   rank absorbs ) -- one mirrors fact-text was wrong until the probe
   corrected it ( the WORD was right , the story was wrong -- fixed to "
   d5 keeps its seeded LINEAR " ) .
5. const-method qualifiers : `immediate_dominators()` / `dominance_depth()`
   are non-const spans -- the pinned-fact locals must stay non-const (
   hit on every game 's first compile ) .
6. `std::vector(n, {})` is ambiguous under the mjz headers -- plain loops
   instead .
7. the first wordforge champion design ( single arg = its own idom/target )
   joined NOTHING -- the walk prunes the target 's cone . fixed : the
   champion drinks the vent directly ( args {5,0} ) so its cone is the
   whole bracket .
8. the LCG play-through pins were re-measured after writing ( the villain
   slot landed on d7 not d9 ; the relay count after a d7 drop is 0 not 2 )
   -- pinned honestly from the probe , not from the wish .
9. clang-format rides the commit hook and re-wraps the headers -- the
   suites were re-run green after every commit to prove the format pass
   changed nothing .
10. the const garden : `total_nonconst_count == 0` makes every eager sweep
    a no-op lane ( the kernel 's early-out ) -- pinned as a mirrors fact
    with words == seeds .

## the commit trail ( branch sub/comp_a )

`d9aa424` project 1 : latticefall -- `418ad1a` project 2 : wellspring --
`1b9dfe1` project 3 : mirrors + the faithful pipeline oracle in all three
-- `f7177bc` project 4 : wordforge -- the final : the bonus harness +
`agent_a_all.hpp` + this report .
