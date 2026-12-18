# CONTINUE -- next-session state ( fix branch , THE ALL-GRAPH-LIB round paid : the 29-usage battery + the 24h fixes )

> **IMPORTANT.md IS A MUST READ -- EXAMINED FULLY , not a glance or a
> 100-line view** ( the author 's 79deb7b ruling + his 5f95353 ask ) :
> every session starts there , every line of it -- the pitfalls + the
> loop + the archive contract + the command blocks are not optional .

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , local commits
  past the author 's 8c1a4d9 ( SIX of his messenger commits landed
  mid-round -- the fetch answered them one by one ) ; NO push
  credentials on this box -- the 7z archive IS the delivery vehicle
  ( the author pulls from it , squashes , and lands ) .
- THE ALL-GRAPH-LIB ROUND ( his 4d268e2 ask ) : the usage battery now
  stands at TWENTY-NINE programs , every graph/*.hpp family + every
  24h face with a DIRECT usage -- the five new ones : zeroedge (
  the edgeless family , 106 ) , filterworks ( the filtered builders
  + graphize , 107 ) , filmset ( the toposort tuple wrapper , 110 ) ,
  netlist ( deps_query + bdeps_query direct , 91 ) , dishes (
  color_timeline both spellings + the current regalloc face , 63 ) .
  29/29 verified in the final battery ; the per-user reports in
  reports/*.md , the aggregate in reports/summary.md .
- THE 24H REVIEW/FIX/DOC/FUZZ paid : the uncounted filtered inverse
  ( ASAN OOB -- now delegates to the counted face ) ; the arena 's
  stale-implicit_field sign flip ( one line , the flag clears
  before the early return ) ; edge_list_delete by-ref + nulling ( the
  stale-slab hazard gone , the rdeps exchange dance retired ) ; the
  toposort early-exit guard + the node-first clause order + the junk
  asserts + the guard rename ; the state_to_str ADL relocation INTO
  states_ns ( the debug names are back ) ; the honest
  node_id_view_t_ clauses across deps/udeps/rdeps ; the macro cue
  understood + restored ( MJZ_VIEW_AS_CODE expands to NOTHING by
  design -- the author 's in-code auto&& cue , his 1556295 ; the trap
  catalogued , auto&& is the safe callback spelling ) ; the
  unpack-alignment asserts reinstated ; the s91/s92/
  s93 differential fuzz rounds ( the tuple wrapper , the
  condensation dag , the packed timeline ) -- the suite at 124
  sections , the final gate 4 x 60 iters , 0 fails .
- THE RELATIVE-INCLUDE CONTRACT ( his 12582f7 ) : every header is
  reachable by its own relative path -- a TU anywhere includes
  anything with NO -I flags ( the standalone TUs verified ) . the
  pitfall is recorded ; keep every new include relative .
- the final gates : the pipeline PASSED ( battery + 4 windows clean )
  ; the strict face 13/13 touched headers clean under 18 gcc warning
  flags ( the aggregate TU OOMs on this box -- the per-header split
  is the spell ) .
- the author 's RULINGS to carry forever : opt/*.hpp is NOT his
  responsibility yet ( promotion opt->graph = passed his bar ) ; i
  may NOT create NEW graph/*.hpp files on my own -- only CHANGE
  existing ones , he reviews ; the graph/test usage files include
  ONLY graph/*.hpp headers ; comments in graph lib files are the
  LAST resort ( the names + the requires-clauses + ALGO.md carry
  the meaning ) .
- this box : NO clang ( g++ 14.2 only -- the strict face runs the
  per-header gcc spelling ) ; NO push credentials ; the aes TU needs
  -lcrypto and stays separate by contract .

## the next steps

1. the post-archive loop check -- the author lands task commits
   MID-SESSION ( six landed during this round ) ; re-fetch until a
   post-correction fetch answers nothing .
2. the TODO.md head items -- the all-graph-lib round 's author-call
   remainders ( the placeholder-clause full cure , the
   edge_list_push_back overload rename , the is_undirected_graph
   complexity , the toposort twins dedup , to_index_vec , the alignas
   pin , the packed-ceiling bound ) are all author-call items ; the
   UX verdicts + the catalog entries are the supporting records .
3. the standing String-side follow-ups ( the per-file ledger in
   TODO.md ) + the qhi/lox sides ( their own honest lists ,
   UNCHANGED this round ) .
4. a coverage refresh ( COVERAGE.md still carries the 95.21 % fuzz
   snapshot -- the s91/s92/s93 rounds + the new faces moved it ; a
   gcov rerun is a standalone ask , not a rider ) .

## the standing protocol ( unchanged + the rulings )

- fetch origin PERIODICALLY mid-round ( his bf23a82 + fa23f27 ) --
  not only at the gates , ALWAYS before any long compile ( the
  author watches + answers mid-session -- his cc686a1/552fc6b notes ) ;
  if upstream moved , check the diff , fix , redo the batteries ,
  RE-FETCH -- the loop only ends when a post-correction fetch answers
  nothing .
- WORK IN PARALLEL while agents run ( his c4a1ef1 -- THE WAY now ) :
  the docs , fixes , fuzz writing + gates all ride the agents ' window ,
  never idle-wait one .
- THE COMMENT RULE ( the author 's 53b628a ) : in the graph lib
  files the comment is the LAST resort ; ALGO.md carries the
  catalog . the test headers ( graph/test/ ) are exempt .
- THE 9973b94 RULINGS : no NEW graph/*.hpp files from me ( change
  existing only , he reviews ) ; opt/*.hpp promotion is his bar .
- THE USAGE-FILE SHAPE : graph/*.hpp includes only ( the std rides
  import_std_ ) ; TRUE RELATIVE includes ( the no-I contract ) ;
  the first-time-user discipline ( hand-derivation + independent
  oracle + honest friction notes ) ; the reports land in
  graph_users/reports/ .
- THE PIPELINE GATE ( g++ -std=c++2a -O0 -w -I String/mjz_lib ,
  include graph/test/pipeline.hpp + call run_graph_test_pipeline --
  the battery + K fuzz windows + one verdict ) ; the AES TU stays
  SEPARATE by contract ; the strict face is the per-header -O1
  -fsyntax-only run ( the aggregate OOMs on this box ) .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY not-done
  items ( paid / fixed / retired items LEAVE the list ) .
- finish : commit , the fetch loop until it answers nothing ,
  SESSION_SUMMARY.md + CONTINUE.md rewritten , the 7z archive (
  everything incl . git ) , one last loop check .
