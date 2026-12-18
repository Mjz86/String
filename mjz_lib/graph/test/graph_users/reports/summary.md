# graph_users/reports/summary.md -- the eight-user UX round ( the 5896cfe ask )

> the ask : " make many parralell agents write many diffrent real world
> usages like maybe 8 diffrent ones " -- eight CONTEXTLESS agents ( no
> session context , direction only , no main-style conventions imposed )
> each wrote ONE real-world usage program with the library as a
> first-time user , verified its facts , and reported honestly .
> the verdict below is the aggregate of the eight reports .

## the eight usages ( all compiled clean at -Wall -Wextra , ran , exit 0 )

| usage | scenario | the faces it rode |
|---|---|---|
| pkgmgr | apt-style package manager : circular groups , install order , blocked set , download waves | make_basic_forest , make_condensation_dag , make_inv , topo components ( the -1 tail IS the blocked set ) , topo waves , BFS , a constexpr KAT with 7 static_asserts |
| ciorch | CI pipeline orchestrator with progress events and makespan | topo EVENTS face ( wave_entry / node_entry / node_exit as the progress log ) , waves , scc_with_index + cyclic_range as the DAG proof |
| social | follow-graph analytics : mutual circles , separation , tiers , mutual mirror | scc_analysis_t + three_way_compare_order ( the tiers ) , BFS levels/parents , the undirected-mirror builder + canonicalize |
| deadlock | wait-for-graph monitor : cycles , victim , recovery , stall set | scc_analysis ( scc_has_cycle as the deadlock bit ) , make_inv , BFS on the inverse condensation , the recovery drain |
| sheet | spreadsheet recalculation with sparse cell ids | graph_from_sparse_id_edges_t ( the sparse-id CSR builder ) , scc , layered Kahn , BFS on the transpose |
| gitdag | commit DAG : ancestry , merge-base , generations | can_reach ( the 144-pair cross-check ) , Kahn waves as generations , BFS ancestor masks , make_forest_given_parents_inludes |
| blastradius | SRE failure analysis : closures , callers , SPOFs | make_basic_forest / make_inv , BFS closures , calculate_dominators_from_entry , can_reach cross-check |
| curriculum | course planner : circular prereqs , semesters , chains | make_basic_inv_forest , scc_analysis , sequenced components ( the negated-wave semester encoding ) , topo waves , BFS closure , a compile-time SCC static_assert |

## the convergent friction ( how many of the eight hit it )

1. **NO ENTRY DOCUMENT ( 8/8 ).** ALGO.md is a 4,515-line reviewer
   catalog , not a manual ; discovery is grep-or-die. every single
   verdict asks for the same thing : a 10-30 line quickstart at the
   graph root with 2-3 live examples ( build -> condensation ->
   waves ). time-to-first-compiling-line : ~40 min to ~1 h for every
   agent.
2. **THE SCALAR-NAMESPACE SPLIT ( 4/8 hard errors ).** uintlen_t /
   version_t / pair_t live in the parent mjz namespace ; the first TU
   a new user writes dies on ` using mjz::graph_ns::uintlen_t ` .
   asked : re-export the scalars into graph_ns ( the author 's call ).
3. **THE noexcept-CALLBACK CONCEPT WALL ( 4/8 ).** a missing
   ` noexcept ` on a no-op lambda produces a ~40-line concept
   diagnostic with the reason buried at the end. the
   requires-clauses themselves were PRAISED ( see wins ) -- the
   error experience is the complaint.
4. **RETURN-LAYOUT CONTRACTS LIVE ONLY IN THE CATALOG ( 5/8 ).** the
   -1 padding tails , the negated cycle waves , the 1-based BFS
   levels , the packed arena layouts , the `~scc_id` complements --
   every agent that needed one found it in ALGO.md prose or by
   reading kernel bodies , never in the headers.
5. **THE NAME TAX ( 6/8 ).** base.hpp is a trap name ( the container
   is in csr.hpp ) ; basic_forest_t / traversal_result_t sound
   narrower than they are ; get_toes_of ; the inludes/maping/cacon
   typos ; scheduler.md is a red herring ; dot.hpp returns the
   internal string type ; deps_query still reads domain-shaped to a
   spreadsheet user ( the 5896cfe renames helped , the false-friend
   smell remains ).

## the library-side footguns the round surfaced ( NEW -- the TODO ledger )

- **THE RANGE ( ) LIFETIME TRAP ( blastradius ).** iterating a
  TEMPORARY forest 's `.range()` dangles silently -- the lazy views
  capture `this` -- and aborts at runtime with zero diagnostics. the
  round 's only SIGABRT. a named lvalue is the workaround ; the
  contract is stated nowhere.
- **MULTI-SEED BFS LEVELS ARE NOT DISTANCE-TO-THE-SEED-SET
  ( deadlock ).** seeding all cycle members made later seeds ' levels
  ride the first seed 's drain ( members reach each other ) -- hop
  depths came out wrong while membership stayed right. the fix was a
  single-seed BFS on the inverse condensation. nothing warns about
  this reading of the level array.
- **make_forest_given_parents OOB ON -1 ROOTS ( gitdag ).** the plain
  face writes out of bounds for a -1 root parent ; the `_inludes`
  variant is the guarded one. the trap is name-only.
- **THE version_v FOOTGUN PAIR ( gitdag , sheet ).**
  traversal_result_t has no default ; spelling `<version_t{}>`
  explicitly on the wrong family triggers the defaulted `R = span`
  mismatch on vector-backed graphs.

## the convergent wins

- **CONSTEXPR EVERYTHING ( 3/8 shipped compile-time KATs ).** whole
  solver chains -- CSR build , SCC , condensation , transpose , Kahn ,
  BFS -- ran in constant evaluation ; three agents pinned their
  domain facts with static_asserts. " genuinely rare ".
- **THE REQUIRES-CLAUSE CONTRACTS ( 5/8 unprompted ).** " the exact
  callback arity and the noexcept duty , readable from the clause " ;
  " best contract spelling I 've seen in header-only C++ " ; several
  agents got nontrivial calls right on the FIRST attempt purely from
  the clauses.
- **scc_analysis_t ( 3/8 by name ).** " one call answered my whole
  domain question " -- the condensation + the cycle bit + the order
  faces carried three of the eight scenarios almost alone.
- **ONE IDIOM EVERYWHERE.** after two calls every kernel felt
  familiar ( callback kernel + dummy faces + plain-vector results ).
- **THE -1 TAIL IS DOMAIN SEMANTICS.** the blocked-set encoding and
  the negated-wave semester encoding were called " exactly what a
  package manager needs " -- once decoded.
- **Zero warnings at -Wall -Wextra on every one of the eight TUs ;
  2-3 s compiles ; deterministic output ; plain-vector results.**

## the verdict

all eight would use it again ( " 7/10 " , " would use again for exactly
this class of problem " ). the prior contextless round 's verdict
stands , now with an eightfold sample : **the kernels are trustworthy
and occasionally delightful ( constexpr , contracts , composition ) ;
the cost of entry is a vocabulary test with no textbook ; the catalog
does the missing manual 's job but a 30-line quickstart would remove
most of the pain.** the asks , ranked by voice count : the quickstart
( 8 ) , the scalar re-export ( 4 ) , friendlier callback errors ( 3 ) ,
header-side return-layout notes ( 5 ) , the footgun fixes above ( 4
new items , each one agent , each a real runtime or correctness bite ).

## the pedantry audit ( the author 's 26df7df / e35025c / b39eb3c asks )

> the author 's questions : are the agents being pedantic -- " very
> minor inconviniences told as if it ruined the api " ? he does not
> want to change his names on noise (" i dont understand why
> basic_forest or base.hpp r bad names ... they can probably
> understand it just by glancing at it ") , and the simple-enough
> concerns should be fixed by me . the honest re-weighing , item by
> item :

### REAL BITES ( a runtime failure , a wrong answer , or a first-TU
### hard error -- kept , fixed where simple )

- **the `.range ( )` lifetime trap** -- REAL : the round 's only
  SIGABRT , silent , zero diagnostics . fixed : QUICKSTART.md 's
  honest warnings + the catalog entry sharpened . not a name change.
- **the multi-seed BFS levels** -- REAL : wrong hop depths with right
  membership , caught only by the user 's own pinned facts . fixed :
  the catalog entry states the first-seed-drain semantics + the
  quickstart warning .
- **make_forest_given_parents ' -1-root OOB** -- REAL : an out-of-bounds
  WRITE on a natural input . the guarded `_inludes` face exists ;
  the catalog + quickstart now say which face is which . the guard
  in the plain face stays the author 's call ( his coinage , his
  face split ) .
- **the scalar namespace split** -- REAL ( 4/8 first-TU hard errors )
  and SIMPLE : fixed -- the re-export block at graph_ns 's head makes
  ` using namespace mjz::graph_ns ; ` sufficient . no name changed.
- **traversal_result_t / scc_analysis_t without defaults** -- REAL
  papercut ( 2/8 ) and SIMPLE : fixed -- both defaulted , the ` <> `
  spelling works . no name changed.
- **no entry document ( 8/8 )** -- REAL and the round 's only
  unanimous ask : fixed -- graph/QUICKSTART.md ( 40 lines , the three
  live examples , the callback rule , the honest warnings ) . a doc
  , not a rename.

### THE AUTHOR 'S CALL , HONESTLY OPEN ( not pedantry , not simple )

- the return-layout contracts ( the -1 tails , the negated waves ,
  the packed arenas ) living in the catalog only -- 5/8 users paid
  the decode ; the catalog DOES carry them ; header-side one-liners
  are a comment-rule question only the author can rule on ( the
  53b628a ruling says the catalog IS the place -- so this one may
  already be answered NO ) .
- the callback concept-wall ( missing ` noexcept ` ) -- real
  experience pain , but the fix is education ( the quickstart now
  names ` dummy_lambda_t ` up front ) , not a lib change .
- the condensed plain face 's 16 positional callbacks -- advanced
  family , dummy-able ; a struct-taking wrapper is a design ask , not
  a fix .
- reach.hpp 's weight -- his design ( the oracle ) ; the reports
  stand as experience notes .

### PEDANTRY / INFLATED ( retired per the author 's ruling -- his
### names stand , the glancing-understanding is real )

- **" base.hpp is a trap name " / " basic_forest_t is misleading "**
  -- RETIRED : the author is right ; every agent that actually read
  the file understood it in minutes , and the catalog 's first
  section says where the container lives . a directory layout is
  not an API defect .
- **" traversal_result_t narrower than it is " / " get_toes_of " /
  the toes coinage** -- RETIRED : house vocabulary , learnable at a
  glance , documented in the catalog .
- **the typo litany ( inludes / maping / cacon )** -- RETIRED as
  asks : the author 's coinages , the 31ea88a sweep already ruled
  ` cacon ` his call ; the catalog documents each with the standard
  spelling beside it .
- **scheduler.md red herring** -- RETIRED : it is the author 's own
  notes file , not a lib promise .
- **dot.hpp returns the internal string** -- RETIRED as an ask : the
  string family IS this repo 's base module ; a std-shaped printer is
  a feature request , not a defect .
- **" no plain BFS face " ( social )** -- DOWNGRADED to a note : the
  callback face with ` dummy_lambda_t ` is the house pattern ;
  allocating convenience faces are an author-call feature family .
- **the deps_query false-friend smell** -- DOWNGRADED : the 5896cfe
  renames already made the file honest ; one banner pointer is a
  53b628a-ruling question .

### the honest bottom line

the eight users ' REAL aggregate is : ONE silent runtime trap , ONE
wrong-answer semantics trap , ONE OOB face pair , TWO one-word API
gaps ( both fixed ) , and ONE missing 40-line doc ( fixed ) . the
rest is vocabulary discomfort that a glance + the catalog resolves
-- the author 's instinct on his names is correct , and no name
needs to change .

---

# THE DIVERSE ROUND ( the follow-up ask : " try agents again but with
# diverse tasks , not just toposort " )

eight MORE contextless agents ( same discipline : no session context ,
direction only , first-time user , every fact self-verified , -Wall
-Wextra clean , honest reports ) -- eight DIFFERENT algorithm
families , ZERO toposort : dijkstra ( roadnet ) , dsu ( islands ) ,
coloring ( exams ) , matching ( oncall ) , mst ( fiber ) , flow (
shipnet ) , euler ( mailroute ) , biconnect ( backbone ) .

## the round ( all compiled clean at -Wall -Wextra , ran exit 0 )

| usage | scenario | the faces it rode | facts |
|---|---|---|---|
| roadnet | delivery routes , one-way city , travel-minute weights | calculate_shortest_positive_path_distanced ( parents + distances ) , the thin face , the events kernel 's early exit , A* ( `calculate_A_start_path` ) + a consistent-heuristic check | 14/14 |
| islands | archipelago land-raise log , 4x3 grid | dsu.hpp ranked + rankless modes + `is_united` + a COMPILE-TIME replay ( the whole DSU is constexpr -- the round 's showpiece ) + a flood-fill oracle | 19/19 |
| exams | exam-week slots + same-day room intervals | color_graph_greedy_by_order + custom order + the chordal composition ( MCS trace pinned ) + color_timeline + packed_keys + assign_locations_linear_scan | 16/16 |
| oncall | hospital on-call roster | BOTH bipartite engines ( HK + Kuhn , agreement pinned ) + the events faces + König 's minimum vertex cover + a recursive-backtracking maximum oracle | 17/17 |
| fiber | 7-neighborhood fiber rollout , parallel link pair | ALL THREE mst engines ( kruskal + prim + boruvka , totals agree ) + the weighted-pick events + a 2^11 brute-force spanning oracle | 28/28 |
| shipnet | warehouse -> hubs -> retailers shipping day | calculate_maximum_flow + calculate_st_min_cut ( both configs ) + conservation audit + a 32-cut brute force , the duality pinned twice | 21/21 |
| mailroute | mail carrier : circuit + impossible + undirected path | calculate_eulerian_circuit_directed ( + events ) , the ok=false contract on the impossible district , calculate_eulerian_path_undirected , exact hand-traced tours | 24/24 |
| backbone | 9-router network resilience | calculate_bridges + calculate_articulation_points + calculate_biconnectivity + the events ride , vs edge/router-removal BFS oracles | 20/20 |

## the convergent findings ( how many of the eight hit it )

1. **THE opt_ns GAP ( 5/8 hard errors ).** the combinatorics family
   lives one namespace deeper ( `mjz::graph_ns::opt_ns`) and the
   QUICKSTART 's " whole preamble " does not reach it . every opt-
   riding agent hit the same wall ( g++ 's " did you mean
   ...opt_ns::... " saved them ) . PAID : the QUICKSTART now says it
   explicitly ( the preamble section ) .
2. **matching.hpp DID NOT COMPILE STANDALONE ( 1/8 , a real bug ).**
   it uses `none_v` 30 times but never includes `graph/opt/base.hpp`
   ( its only include was csr.hpp ) . the oncall agent 's FIRST TU
   died inside the library before his code was ever at fault . PAID :
   the include added , the standalone compile verified .
3. **ALGO.md IS A REVIEW LEDGER , NOT A MANUAL ( 8/8 , again ).** the
   entries document by line number and verdict-flavored prose ; the
   load-bearing contracts live in the header banners ( which ARE
   excellent -- every agent said so ) . the recurring path : QUICKSTART
   -> grep ALGO.md -> read the header . works , but each agent
   estimated 15-45 min to first compiling line on this path .
4. **the undirected convention is caller-only ( 4/8 ).** " both
   directions in the rows " is learned from fuzz comments , not any
   doc ; a one-direction graph yields plausible-but-wrong answers (
   the exams agent verified the wrong-coloring failure mode ) . a
   QUICKSTART warning-line candidate .
5. **NEW face asks ( author-call ) :** the timeline interval type is
   `{start, length}` ( not `{start, end}` -- silent wrong answers if
   guessed ) ; `basic_index_range_t` has no defaulted version_v (
   `basic_index_range_t<>` fails -- the same class as the traversal
   _result_t ask ) ; the DSU lacks a component-count / set-size face (
   the islands agent hand-counted self-roots ) ; `is_canon_graph`
   answers 0 for legitimate parallel arcs ( correct per the sorted-
   unique definition -- but a doc line would prevent the confusion ) ;
   the dijkstra weight layout is per-flat-arc with no (from,to,w)
   builder ( a silent-wrong-answer trap if rows and weights desync ) .
6. **the wins the eight named :** the constexpr DSU ( a whole scenario
   as a static_assert ) , the events surfaces ( early-exit dijkstra ,
   streamed MST picks with the full triple , the augmentation and
   bridge/articulation streams ) , deterministic answers everywhere (
   every agent 's hand-derivation matched exactly on first run ) ,
   zero-warning compiles across the board .

## the honest bottom line ( the diverse round )

the eight diverse users ' REAL aggregate : ONE library compile bug (
matching.hpp 's missing include -- fixed ) , ONE doc gap ( the opt_ns
preamble line -- fixed ) , and ONE recurring caller-only contract (
the undirected mirror convention -- a doc-line ask ) . the algorithm
core matched every hand-derivation and every brute-force oracle the
eight wrote ( 159 pinned facts total , 159 PASS ) . all eight would
use the library again for their family . the entry tax is discovery
( the QUICKSTART + header-banner path ) , not correctness -- the same
verdict as the first round , now over ten algorithm families instead
of the toposort cluster .
