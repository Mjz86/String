# agent_c report -- the tui_ssa_comp round ( comp_C )

Four games, one seat, one kernel: `mjz_lib/graph/opt/ssa_linear_analysis.hpp`.
Every game mechanic below IS a kernel call wearing a costume. Every number
below is reproducible from `run_<name>()` under
`g++ -std=c++2a -O2 -Wall -Wextra -Wshadow` ( 0 warnings , exit 0 ) .

## the projects

### 1 . usage_latladder.hpp -- THE LADDER COLOSSEUM
- mechanic : every def is a beast , its word 's op ( the 8-value lattice ) is
  its TIER , and combat IS `def_t::join_op` -- the semilattice itself . the
  champion ( an ADDER ) absorbs seven LCG fusions , the boss is the crown
  def d12 , the crown door opens iff `join(champ,boss)==boss` ( the order
  itself ) . the lieges are the word targets ( the idoms from the impure
  entry ) , d06 's const-on-impure fold into the VOID is the b3d4068
  ruling told as a game beat , the mirror act is the seven faces flashing
  one image .
- numbers : 20 pinned facts / 0 fail ; self-fuzz 6282 checks / 0 fails
  ( words + idoms + 3 faces + the champion play differential vs my own
  bitset-CHK + fold/classify oracle ) ; 14 frames 24x80 audited in-run .
- commit : 13bc1af .

### 2 . usage_liegefeud.hpp -- LIEGEFEUD ( the war of the lieges )
- mechanic : the realm is 14 provinces ; a claim is LEGAL only if the
  claimant already holds the province 's LIEGE -- the word target -- so the
  conquest rides the DOMINATOR FOREST strictly downwards . the SCC circles
  of the dependancy graph ( `dependancy_scc_analysis` ) are CONSPIRACIES
  that fall together ( the joint siege of the { d06 d07 d08 } circle ,
  legal exactly when the external gate d02 is held ) . the free city d04
  is the const outlaw : idom -1 , no liege , no law , never claimable . the
  heralds are BFS marches over `imidiate_dependants_of_def` , the realm
  fold after every turn is `join_op` over the held charters .
- numbers : 25 pinned facts / 0 fail ; self-fuzz 12485 checks / 0 fails
  ( words + idoms + MY OWN Tarjan SCC + the users-inverse BFS marches + the
  whole 10-event conquest differential ) ; 14 frames 24x80 audited in-run .
  the claim script is pinned : d01 d02 d03 d12 d09 d05 d13 then THE SIEGE
  { d06 d07 d08 } then d10 d11 ; the fold ladder 0 -> 1 -> 3 -> 7 .
- commit : 217f8d5 .

### 3 . usage_phiseer.hpp -- PHISEER ( the seance of the mirror shards )
- mechanic : the deck of 13 cards is rooted by TWO impure sources ( the
  north d00 , the south d05 ) . the seer prophesies 12 LCG rounds -- CARD
  prophecies ( the whole word ) , FUSION prophecies ( `join_op` over two
  cards ) , LIEGE prophecies ( the idom ) , RULE prophecies (
  `dominates()` ) -- and every reveal is delivered by one of the SEVEN
  MIRROR SHARDS ( make + the six eager twins ) , the trust riding the
  one-image criterion . the confluences ( cards reached from both sources )
  kneel to the virtual root itself ( idom == self , the word target void )
  , the second echo d11 is COMPRESSED past d10 straight to d09 .
- numbers : 21 pinned facts / 0 fail ; self-fuzz 6786 checks / 0 fails
  ( words + idoms + the dominates-rules + the whole seance play
  differential ) ; 14 frames 24x80 audited in-run . the seance is pinned :
  score 5 = TRUE SIGHT x1 + GLIMPSE x3 + MIST x8 .
- commit : 3dce94c .

### 4 . usage_hoprace.hpp -- HOPRACE ( the band race , THE BONUS SEAT )
- mechanic : the arena is the DF-band stress family -- a 24-deep dominator
  spine plus eight LEAPERS whose two args sit at different depths , so every
  leaper 's word band ( the eager-df face 's climb : from each arg up the
  idom chain , joining every runner strictly below the word 's target ) is
  long . TWO RACERS : THE HOPPER walks the band runner by runner ( the
  kernel 's own eager-df band walk instrumented , O(band) per arg ) ; THE
  LIFTER is the bonus -- binary lifting over the idom chains with segment
  join tables , O ( N log N ) build , O ( log band ) per query . the dry
  well d11 ( a const washed to the uninitialized word ) CUTS every band
  crossing it -- both racers stop below it . the LCG bookie takes the bets .
- THE BONUS FACE : `hoprace_make_eager_lift` -- the new face of
  ssa_linear_analysis , inside agent_c , riding the kernel 's own public
  pipeline ( the args forest + the seeds + `update_dominance_scc_analysis`
  + `update_all_copy_targets` ) with the LIFTING driver as the final sweep
  : the tables rebuilt per pass , the bounded repetition to the fixpoint ,
  the all-constlike early-out , and the live-DF no-op confirmation at the
  fixpoint ( 0 updates over make 's own result = correctness ) .
- the complexity story ( told honestly in the frames ) : per band 12 hops
  -> 2 jumps ; the toll 384 fills paid once ; on THIS 32-node arena the
  toll outweighs the 53 saved hops -- the win is asymptotic ( the eager
  sweep 's N bands x O(depth) ~ N*N band walk -> the N log N tables + the
  log-per-band query ) .
- numbers : 20 pinned facts / 0 fail ; self-fuzz 5560 checks / 0 fails ;
  THE BONUS FUZZ 65934 checks / 0 fails over 5000 draws ( make_lift ==
  make word-for-word + the hopper-vs-lifter racer band differential on
  every def + the fixpoint no-op every 5th draw ) ; 14 frames 24x80
  audited in-run .
- commit : 529f29f .

## the totals
- 4 projects , 86 pinned facts , 0 failures .
- 97047 differential fuzz checks , 0 failures ( 6282 + 12485 + 6786 +
  5560 + 65934 ) , all deterministic LCG .
- the TU gates : every project TU + the aggregate TU over all four headers
  compile `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow` with 0 warnings and
  run exit 0 ( the judge 's independent TU over the folder rides the same
  includes -- the guards are unique , the headers are self-contained ) .
- the oracle everywhere : MY OWN independent brute implementations ( the
  bitset-CHK dominators , the naive fold/classify sweep , Tarjan SCC , the
  users-inverse BFS , the CHK dominates ) -- never a re-call of the kernel
  under test .

## honest frictions
- `immediate_dominators()` is NOT const-callable ( the dominance_data
  scratch , a `std::span` into a mutable buffer ) -- every seat keeps a
  mutable handle around and copies out what it needs .
- FINDING : `dominates(x,x)` answers TRUE even for UNREACHED nodes ( the
  interval test answers self-superset ; the CHK oracle had to learn the
  same rule ) -- pinned as a phiseer fact , verified against the kernel .
- liegefeud 's arena is at peace : `total_update_count == 0` ( the seeds
  already sit at the fixpoint ) -- the sweep 's cost model shows up only
  in hoprace 's stress arena , where the words also land at the fixpoint
  ( updates 0 ) and the no-op confirmation is the point .
- hoprace 's tables rebuild per sweep pass ( the words move between passes
  ) -- the win is per-pass , not global ; the toll on the 32-node demo
  arena is honestly larger than the saved hops , the asymptotic road is
  the claim .
- the fuzz draws cap n <= 15 ( the bitset CHK is 64-wide ) ; the arenas
  themselves are bigger ( 32 in hoprace ) and pinned by facts instead .
- two blocks hit this seat mid-run ( a `--commit` on p1 , a compile on p4 )
  -- both resumed cleanly from context.md ; nothing was retried blind .

## reproducibility
- `run_latladder()`, `run_liegefeud()`, `run_phiseer()`, `run_hoprace()`
  each return 0 ( all facts pass , all fuzz differentials clean ) .
- every number above prints from the run ( the fact lines , the
  "self-fuzz: N checks, 0 fails" lines , the bonus fuzz line ) .
