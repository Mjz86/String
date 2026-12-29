# OPT_VS_GRAPH -- the quality comparison ( fix branch , the 8a08e8f ask )

" now i want u to compare the quality of opt/* vs graph " -- the
author 's ask . this file is the comparison , read straight off the
catalog ( then ALGO.md , today algo.json ) plus a mechanical scan
of the trees themselves ; every number below is reproducible from
the catalog ( then `graph/test/ALGO.md` , today `graph/test/algo.json` ) and the 78 headers ( the scan script rode the
session 's scripts box , not the repo ) .

## the two sides

- `graph/*.hpp` ( the ROOT family ) : 26 headers , 9,635 LOC -- the
  author 's own files ( origin: main ) , 25 substantive + alllib .
- `graph/opt/*.hpp` ( the OPT family ) : 52 headers , 15,869 LOC --
  fix-branch born ( origin: fix ) , 51 substantive + alllib ; one
  shared banner ( opt/base.hpp ) , the `graph_ns::opt_ns` namespace .
- aes.hpp is fix-born but lives at the mjz_lib root ( outside both
  trees , a byte-array cipher not a graph kernel ) -- counted apart .

## the headline verdict ( the ALGO style ratings )

the catalog rates every function entry `canon | partial | off`
against the main-branch style canon ( the canon block at ALGO.md 's
top ) . rated entries : ROOT 350 across 25 files , OPT 204 across 51
files ( the catalog 's opt prose is file-level more often , so the
opt side carries fewer per-function rows -- the counts below are
entry-weighted , the catalog artifact is named for honesty ) .

| side | canon | partial | off |
|---|---|---|---|
| ROOT family ( author ) | 78.0 % | 20.6 % | 1.1 % |
| OPT family ( fix ) | 73.5 % | 25.5 % | 1.0 % |
| aes.hpp alone | 100 % ( 9/9 ) | -- | -- |

close -- BUT the root number is an average of two very different
layers . splitting the author 's own tree :

| layer | entries | canon | partial | off |
|---|---|---|---|---|
| ROOT SUBSTRATE ( csr , base , search , dom , scc , dsu , sequence , dijkstra , idf , ssa , ssa_destruct , bijective , cd , dot , algo ) | 222 | **94.1 %** | 5.0 % | 0.5 % |
| ROOT APPLICATION ( deps family , color , optimize , regalloc , loop , reach , stated ) | 128 | **50.0 %** | 47.7 % | 2.3 % |
| OPT family ( all application-layer , fix-born ) | 204 | **73.5 %** | 25.5 % | 1.0 % |

THE FINDING : the real style bar is the author 's SUBSTRATE ( 94 %
canon ) , not the author 's average . judged layer-honestly , the opt
family ( 73.5 % ) sits BELOW the substrate bar but ABOVE the author
's own application layer ( 50 % ) -- the deps family ( rdeps 0/13 ,
bdeps 29 % , udeps 20 % , stated 44 % , deps 71 % ) and the heuristic
files ( optimize 43 % , regalloc 33 % , loop 0/2 , reach 68 % ) are
the author 's own weak half , typos included ( the `dgree` / `speculitive` /
`sucsuss` spellings -- the graph-side ones , fixed in the 12-18 typo round ;
`teranary` lives in the vendored byte_str root and STAYS per the author 's
29700b7 ruling ; `please_optimize_` kept , the author 's whimsy ) .

the 100 %-canon file rolls : ROOT 8 ( base , dsu , dot , idf , ssa ,
ssa_destruct , cd , dijkstra -- csr 98.6 % at 70 entries ) ; OPT 16
( constraints , layoutb , lcm , pressure , bits ,
ssa_debug , ssa_opt , divcert , fix , interval , inv , ipa , region ,
route , semicolor ) -- the opt family 's canon roll is TWICE as long
by file count .

## the mechanical signals ( per 1000 LOC , the whole-tree scan )

| signal | ROOT ( 9,635 ) | OPT ( 15,869 ) | read |
|---|---|---|---|
| `version_v` seats | 96.3 | 46.2 | opt is HALF as versioned per LOC |
| `MJZ_CX*` marks | 57.0 | 14.6 | opt leans on plain `inline` -- the macro voice thins |
| `constexpr` | 4.6 | 3.8 | even |
| `noexcept` | 91.6 | 35.5 | the opt family under-speaks noexcept 2.6x |
| `requires` clauses | 14.7 | 8.1 | callback contracts thinner on the opt side |
| `std::ranges/views` | 29.7 | 15.6 | the views voice is a substrate habit |
| `basic_forest_t` / csr seats | 19.9 | 11.0 | see the reuse matrix -- opt rides csr but less densely |
| `none_v` sentinel | 0.0 | 10.9 | the sentinel is an OPT-family import ( opt/base.hpp:43 ) -- the root spells sentinels per-struct ( `base_node_id_t::sentinel_v` etc. ) |
| `dedup_worklist_t` | 0.0 | 1.0 | STALE ( pre- a0ca7fe ) : the worklist kernel moved to the ROOT base.hpp -- the opt namespace alias rides it , the signal flips |
| `.reserve(` | 5.1 | 1.4 | opt allocates 3.6x less precisely |
| `.push_back(` | 4.1 | 9.8 | per-entry allocations 2.4x denser ( the ALGO weaknesses agree : alias 's per-phi vectors , schedule 's three tables ) |
| comment lines | 19.8 | 203.7 | opt documents 10x denser -- the root 's zero-comment MCS ( optimize.hpp ) and the unbannered loop.hpp are the author 's own doc debt |

the reuse matrix ( grep-verified ) : 26 of 51 substantive opt files
include a ROOT kernel directly -- csr 20 , search 5 , scc 3 , dsu 2 ,
dom 2 , sequence 2 , ssa 2 , dijkstra 1 , idf 1 , loop 1 , color 1 --
and the opt family reuses ITSELF too ( flow by 3 ,
fix by 3 , region/lcm/inv/interval/constraints by 2 each -- the
use_lists rider count went 9 -> 0 at the a0ca7fe retirement , its
faces absorbed by the root ssa_events.hpp ) . opt/base.hpp carries `../csr.hpp` for the whole family , so the
CSR discipline is available everywhere .

## the opt family 's quality wins ( against the canon )

- DOCS : every opt kernel carries a contract banner ( the canon 's
  own doc rule -- stated.hpp is the root 's ONLY bannered application
  file ) ; the opt banners state contracts , determinism , and the
  junk rule ; schedule 's banner is a proof sketch ( the Karp-domination
  + splice-elimination argument ) and semicolor 's derives the whole SDP
  pipeline ( every double self-computed , the determinism contract ) .
- the canon worklist family : dedup_worklist_t ( the opt_ns alias )
  rides the ROOT base.hpp kernel since the a0ca7fe retirement ( the
  opt-side use_lists.hpp home is GONE , its event faces absorbed by
  the root ssa_events.hpp as make_events_of_identity -- the
  identity-to-expression table ) ; basic_once_worklist_t stays
  root-side . the root 's hand-rolled `work +
  in_work` dances have a canonical answer BOTH sides ride now .
- the sentinel + guard discipline : none_v + junk-row skips per the
  two-tier junk rule , honored in 100 %-canon files ( constraints ,
  region , route ... ) .
- the re-face record : the weak first drafts got FIXED in-tree (
  equi 's quadratic pointer-to-container core re-faced to the
  stable-sort O ( n log n ) span face ; escape 's rescan fixpoint
  re-faced to the lib 's own BFS ; schedule 's junk-target guards
  landed ; semicolor 's seeded-ramp round ) -- the catalog 's
  `resolved:` fields mark each .

## the opt family 's quality gaps ( the honest list )

1. THE KERNEL-REUSE GAP ( the catalog 's most repeated weakness ) :
   where the lib OWNS the sub-algorithm , opt still hand-rolls --
   layout.hpp 's private DFS frame protocol ( search.hpp 's
   calculate_depth_first_intervals owns that vocabulary ) ; ai.hpp 's
   full re-sweep chaotic iteration ( no dirty-block worklist ) ;
   alias.hpp 's round-robin fixpoint ( no topo order -- O ( D^2 )
   worst ) ; schedule.hpp 's 40-line inline binary heap ( the
   extractable priority kernel ) ; ren.hpp 's resolve lambda
   duplicated verbatim as the free twin ( two spellings , no path
   compression ) ; vn.hpp 's linear first-match table scans +
   quadratic taint rescan ( no hash/sorted key ) ; dse.hpp + cse.hpp '
   s linear ( group , key ) scans ( the " tables stay tiny " hedge
   unstated in dse ) .
2. THE version_v GAP : ren and layout never template it ( both
   entries carry the miss as their own named weakness ) , interval 's
   iv value-ops and alllib go unversioned too ( the catalog calls the
   value-ops case " no version_v needed " -- the tension against the
   family banner 's convention #1 is the file-level prose 's own note ) ;
   per-LOC the opt side carries HALF the root 's version_v density .
3. THE requires-clause GAP : callback contracts as prose-in-banner
   instead of `{ cb(+a,+b) } noexcept;` clauses ( ai 's CB ,
   schedule 's on_* , split 's hphi_face_fn , structure 's faces ) ;
   the root substrate writes the clauses .
4. THE ALLOCATION GAP : per-entry heap vectors ( alias 's per-phi
   args -- a CSR span would do ; schedule 's three parallel layer
   tables instead of one cell struct ; ai 's by-value result ) ,
   push_back 2.4x / reserve 3.6x off the root 's exact-reserve
   discipline .
5. THE junk-contract GAP : the s63 two-tier rule says a kernel
   either guards junk or SAYS clean-rows at the signature -- dse 's
   junk-kind fall-through , structure 's unguarded rows , ai 's
   TOP-vs-bottom comment mismatch , schedule 's ( since-guarded )
   reads are the named offenders .
6. THE EDGE-IDENTITY RELAPSE : shape.hpp 's ( from , slot ) identity
   and split.hpp 's endpoint-pair edges ( the dead primary_v arm )
   re-import the {from,to} disease the edge_id_t triple retired --
   the catalog names shape " the named exemplar of non-CSR edge
   identity " .

## where the ROOT family itself is weak ( the comparison is two-way )

- the deps family is the author 's own off-canon block : the
  signed-magnitude slab arena ( bdeps , 29 % canon , the " off "
  CSR-departure entry ) , the requires-clauses + wave bodies + dot
  variants duplicated verbatim across the family twins ( udeps / rdeps
  ) , the X-macro state enum in the core lib ( stated ) , the
  assert-traps in waiting , and the family 's typo field .
- reach.hpp is the root 's monolith outlier : 550 lines , no MIT
  banner ( every other file has one ) , zero doc banners , a
  14-rule inference cascade with debug-only soundness guards , a
  stateful fixed-seed PRNG -- the catalog 's " off " style call .
- optimize.hpp ( zero comments , the complement-encoded MCS priority
  unexplained ) , loop.hpp ( the double-duty bit-packed work stack ,
  the misnomer flag ) ,
  algo.hpp ( the dead immediate_post_dominators field , the
  append/rollback virtual-entry trick uncommented ) .
- the root 's own doc debt : 19.8 comment lines per kloc across the
  family -- the canon 's doc-banner rule is followed by the
  substrate but not by the application half .

## the bottom line

- the opt family is the better-documented , better-guarded ,
  canon-worklist-carrying APPLICATION layer -- its aggregate canon
  rate ( 73.5 % ) beats the author 's own application layer ( 50 % )
  by 23 points .
- it still trails the actual bar ( the substrate , 94.1 % ) on the
  mechanical voice : version_v density ( 2.1x thinner ) , MJZ_CX/noexcept
  spelling ( 2-4x thinner ) , requires-clause callback contracts ,
  exact-reserve allocation discipline -- the substrate habits the
  opt family half-adopted .
- the single highest-leverage fix queue ( all already itemized in
  TODO.md 's per-file ledger -- nothing NEW enters the list from
  this comparison ) : the kernel-reuse six ( layout 's DFS ,
  ai 's worklist , alias 's topo order , schedule 's heap ,
  ren 's twin resolve , vn 's keyed table ) , the version_v four ,
  and the edge-identity relapse pair ( shape , split ) .

this file is a snapshot comparison , not a todo list -- the per-file
items live in TODO.md , the function doc in algo.json .
