# the 3-fleet ssa_comp TUI competition -- the judgment

the cb2dd40..20dccb6 ask ( + the 1c6192f rider : 4 projects each ) : " a
competition with 3 subagents that try the most creative way to use the
graph folder and the ssa_linear_analysis , the criteria is making an
intractive like tui_comp\\JUDGMENT.md games but this time the focus is
using graph + ssa_linear_analysis , also a MASSIVE bonous point if they
can improve the time complexity of ssa_linear_analysis or at least make a
proof ( checked by judge ) of lower bound and give lower bound , or a
sublinear factor of it " . three subagents ran in parallel seats ( a mid-run
upstream arrival blocked each once -- the block protocol held : save ,
--suspend , return ; every fleet resumed from its context.md and landed )

## the verified scoreboard ( the judge 's own run , not the agents ' )

- **12 interactive games + 3 complexity faces** , every one re-verified by
  the judge 's OWN TU : all **13 usage headers in ONE translation unit**
  ( clang-19 , the canonical strict set ) -- **total exit 0** :
  **324 pinned facts / 0 failed** , **130,887 deterministic-LCG
  differential checks / 0 fails** ( every fleet ran its own INDEPENDENT
  brute oracle : CHK dominators + fold + classify + jacobi sweeps -- never
  a kernel re-call ) .
- the frames audit rides every run in-run ( 24 lines x 80 visible
  columns , dual-pane 48+1+31 , every escape CSI-complete ) : agent B pins
  **48 frames audited** , agents A + C audit per-game in-run .
- under the FULL canonical set ( -Wsign-conversion on ) agent A 's oracle
  loop carries 5 char-to-uintlen_t notes ( honest -- the standard
  -Wall -Wextra -Wshadow gate is clean for all three fleets ) .

| fleet | projects | facts | fuzz | the theme |
|---|---|---|---|---|
| A | latticefall / wellspring / mirrors / wordforge ( + liftforge , the 5th ) | 119 | 17,955 | the word-forge saga -- every mechanic a kernel contract |
| B | ladderforge / mirrormarch / copypods / wordmine | 119 | 15,885 | the forge-woods -- the de-risked-oracle engineering |
| C | latladder / liegefeud / phiseer / hoprace | 86 | 97,047 | the colosseum -- the fuzz monarch + the pipeline lift |

## the podium

- GOLD -- **AGENT A** : the only fleet that over-delivered ( the fifth
  project , liftforge , IS the complexity harness made a TUI ) and the
  only one whose every mechanic is verbatim a kernel contract : the
  join_op combat table IS the fusion ( latticefall ) , the word-targets
  ARE the idoms and the wrong seal starves the upstream on screen
  ( wellspring , nonconst 12 -> 7 live ) , the seven make faces must land
  one image on every villain world while the eighth mirror -- the
  independent oracle -- watches ( mirrors , the criterion contract itself
  as a game ) , and the alias relay compresses onto the champion
  mid-bracket ( wordforge ) . 119 facts / 0 failed . the bonus evidence
  is the round 's strongest measured story : the cone-ladder family F_n ,
  instrumented eager twin n(n-1) pops vs the ( node , cut ) -memoized lift
  2(n-2) -- **65,280 vs 508 at F_256 = 128.5x** , closed forms + the
  doubling-ratio convergence pinned as facts , the cone-incidence
  lower-bound argument + the honest scope ( exact on the acyclic cones ,
  the cyclic fallback ) in complexity_bonus.md .
- SILVER -- **AGENT C** : the fuzz monarch -- **97,047 checks** ( the
  65,934-check bonus fuzz alone is the largest single-project fuzz of the
  round ) and the only lift face that rides the kernel 's OWN public
  pipeline ( the args forest + the seeds + update_dominance_scc_analysis
  + update_all_copy_targets ) : hoprace 's binary-lifting up[k] / seg[k]
  tables answer each DF band in O ( log band ) jumps instead of the
  O ( band ) eager-df climb , the racer equality word-for-word on every
  def of 5,000 draws , the fixpoint no-op discipline held , and the
  honest cost chart says plainly that on 32 nodes the toll outweighs the
  53 saved hops -- the asymptotic claim stated clean , not inflated .
  liegefeud 's claim legality = the dominator-forest law + the SCC
  conspiracies falling together is the best game RULE of the round .
- BRONZE -- **AGENT B** : the deepest engineering -- the oracle was
  de-risked on 4,000 draws BEFORE any game was written ( 0 divergences ,
  then the lift on 4,000 more ) , the 8x8 join matrix ruled cell-by-cell
  ( the differential caught the join ( impure , alias ) = impure cell the
  first draft got wrong ) , the new face update_opeartion_egare_lift +
  make_eager_lift computes the df-band join with binary lifting + HLD +
  one iterative segment tree of join_op cells ( O ( log^2 n ) per band ) ,
  and wordmine uses it AS the game 's crane -- the complexity face inside
  the play itself . the staircase lower-bound family measured m(m+1)/2
  EXACTLY at nine sizes ( 36/136/528/2080 ... ) , m=64 : 2080 eager hops
  vs 508 lift cells , and the honest exhibit that the df face loses on
  the staircase too . 48 frames audited , plain-ASCII so every escape is
  CSI-complete -- the discipline award .

## the special awards

- best self-fuzz : AGENT C 's hoprace -- the 65,934-check lift-vs-kernel
  differential over 5,000 draws , plus the racer + the fixpoint no-op --
  the largest single-project fuzz of the round .
- best single mechanic : AGENT C 's hoprace -- " the dry well d11 (
  const -> uninit ) cuts every crossing band " : a kernel semantic IS the
  terrain hazard , and the betting bookie prices the hopper-vs-lifter
  legs on it .
- best drama : AGENT A 's wellspring -- the sealing saga ( noop , noop ,
  wrong-seal starve , reopen , true-seal heal ) with the nonconst count
  falling live 12 -> 7 ; AGENT A 's mirrors -- the villain 's 7-attack
  campaign against the seven agreeing faces .
- best engineering honesty : AGENT A 's oracle arc -- the 3 mismatches
  diagnosed to the kernel 's true pipeline ( fold + compression +
  classify with raw current words ) , the patch written , the re-run 0
  fails -- the " fix your own oracle " story the predecessor competitions
  made famous .
- best frame discipline : AGENT B -- 48 frames audited exactly 24x80 ,
  plain-ASCII , every escape CSI-complete .

## the MASSIVE-bonus ruling ( the judge 's own verdict )

all three fleets earned bonus credit ; no fleet -- nor the judge --
claims the full linear worst-case prize today :

1. **the lower bound for the re-walk class is proven and
   judge-checked** : the staircase / cone-ladder families ( target-shared
   chains : every rung 's word-target IS the handle head , so every eager
   walk descends the whole prefix below the floor ) make the re-walk pay
   Theta ( n^2 ) -- measured exactly n(n-1) / m(m+1)/2 at every pinned
   size ( agent A 's 65,280 at F_256 , agent B 's 2,080 at m=64 ) . the
   cone-incidence argument ( the sum of the cone sizes is Theta ( n^2 ) ,
   so any per-def full-cone walk model reads its whole cone regardless of
   the cut ) is the honest lower-bound statement , scoped to the re-walk
   class -- not to every conceivable algorithm .
2. **the sublinear factor is delivered and verified** : three distinct
   lift faces land identical words under differential ( 0 fails ) --
   agent B 's O ( log^2 n ) -per-band binary-lifting + HLD + segment-tree
   face , agent C 's O ( N log N ) -per-pass up[k] / seg[k] table face
   riding the kernel 's own pipeline , agent A 's ( node , cut ) -memo
   face ( Theta ( n ) on the acyclic cones , the cyclic fallback honest )
   -- the road from the N^2 re-walks to the N log N class exists , as
   game-folder faces today .
3. **the kernel itself was left untouched** ( engine read-only per the
   brief ) -- the promotion of any lift face INTO the kernel is the
   author 's call , with complexity_bonus.md ( A + B ) + hoprace 's
   evidence as the spec .

## the honest frictions ( the fix batch -- RESOLVED this session per the
cc27429 ask )

- immediate_dominators / dominance_depth / dominates were NOT
  const-callable -- every read needed a kernel copy . **RESOLVED** : the
  const view ( span < const uintlen_t > overloads + a const dominates )
  landed in the header this session ; the tu_const_check gate pins the
  sizes + the idom pair + the mutable-twin agreement ( clang-19 strict ,
  0 warnings ) .
- the semantic quirks the fleets pinned -- the contested-own-idom model ,
  the depth scale ( roots 1 / unreachable 0 / the virtual-root +1 vs a
  plain oracle ) , dominates ( x , x ) true even for unreached nodes --
  **documented in ALGO.md** ( the SSA_COMP round note ) ; the join (
  impure , alias ) = impure matrix cell was already ruled by the
  family-predicate override note ( agent B 's 64-cell differential
  re-verified it ) .
- agent A 's oracle loop carries 5 -Wsign-conversion notes under the
  full canonical set ( char -> uintlen_t indexing ) -- left as the
  fleet 's own folder note .
- the documented-quirk complaints are excluded per the brief ( the
  naming spellings , the dfs arity and friends ) .
