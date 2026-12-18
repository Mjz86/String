# CONTINUE -- next-session state ( fix branch , THE OTHER-COMPONENTS round over the untouched families )

> **IMPORTANT.md IS A MUST READ** -- every session starts there ( the
> author 's 79deb7b ruling ) ; its pitfalls + its loop + its archive
> contract are not optional .

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , local commit
  ( caa515f ) past the author 's 557169d ( the 711c07e / 557169d
  messenger pair both paid ) ; NO push credentials on this box -- the
  7z archive IS the delivery vehicle ( the author pulls from it ,
  squashes , and lands -- the 9973b94 squash proved the pattern
  again ) .
- THE OTHER-COMPONENTS ROUND ( his 9973b94 " now do the tests but with
  other components diversely " ) : EIGHT contextless users over the
  families no usage had touched ( stated / rdeps / udeps + the
  deps/bdeps bases , ssa + idf , ssa_destruct , regalloc , loop + cd
  , dot + bijective ) -- deploy 58 , recycle 46 , recalc 54 , phis
  46 , lowering 104 , registers 33 , hotloops 25 , servicemap 28 =
  394/394 PASS , -Wall -Wextra clean , all eight would use it again .
  the battery suite is now TWENTY-FOUR usages ; the aggregate in
  reports/summary.md 's other-components section ; the per-user
  reports in reports/*.md .
- THE LIBRARY BUGS PAID THIS ROUND : dot.hpp 's standalone-compile
  include ( the second of the matching.hpp class ) ;
  ssa_destruct.hpp 's lying requires-clause ( the kernel now passes a
  spellable std::span<const uintlen_t> , both clauses updated ,
  verified against the 104-pin usage + the 63-path in-tree tests ) ;
  the dummy_lambda_t QUICKSTART reachability line . the graph-side
  typos fixed ( natual / definion / sequnce / exeute -- the 24d7d45
  blessing , the RETIRED coinages stand ) .
- THE STALE-ORACLE FIX at his tip : his 9973b94 canon flag staled the
  s90 fuzz pin ( the pipeline FAILED at his tip on arrival ) -- the
  oracle split in two ( canon = sorted-with-parallels vs strict ) ,
  the pipeline green again .
- the author 's RULINGS to carry forever : opt/*.hpp is NOT his
  responsibility yet ( his attention is mostly graph/*.hpp ;
  promotion opt->graph = passed his bar ) ; i may NOT create NEW
  graph/*.hpp files on my own -- only CHANGE existing ones , he
  reviews ; the graph/test usage files include ONLY graph/*.hpp
  headers ( his own strip -- import_std_ carries the std ) .
- this box : NO clang ( g++ 14.2 only -- the strict face runs the gcc
  spelling ) ; NO push credentials ( the archive is the delivery ) ;
  the aes TU needs -lcrypto and stays separate by contract .
- mid_session_todo.txt : untouched ( the author 's box ) .

## the next steps

1. the post-archive loop check -- the author lands task commits
   MID-SESSION ( the 711c07e / 557169d pair arrived while the round
   ran ) ; re-fetch until a post-correction fetch answers nothing .
2. the TODO.md head items -- the other-components round 's open asks
   ( the query family 's contracts-in-folklore , regalloc 's spill
   undercount , the debug-gate note , loop.hpp 's header note , the
   undirected-check design ) are all author-call items ; the UX
   verdicts are the supporting records .
3. the 557169d undirected check ( if he writes it ) : the recorded
   recommendation is make_inv + the lockstep merge ( O(V+E) on canon
   rows , multiplicity-honest ) -- the full analysis in TODO.md .
4. the standing String-side follow-ups ( unchanged , the per-file
   ledger in TODO.md ) + the qhi/lox sides ( their own honest lists ,
   UNCHANGED this round ) .

## the standing protocol ( unchanged + the rulings )

- fetch origin ; if upstream moved , check the diff , fix , redo the
  batteries , RE-FETCH -- the loop only ends when a post-correction
  fetch answers nothing .
- THE COMMENT RULE ( the author 's 53b628a ) : in the graph lib files
  ( graph/*.hpp + opt/*.hpp ) comments are the LAST resort -- the
  name states it , the requires-clause states the contract , ALGO.md
  carries the catalog . the test headers ( graph/test/ ) are exempt .
- THE 9973b94 RULINGS : no NEW graph/*.hpp files from me ( change
  existing only , he reviews ) ; opt/*.hpp promotion is his bar .
- THE USAGE-FILE SHAPE : graph/*.hpp includes only ( the std rides
  import_std_ ) , guard MJZ_GRAPH_USERS_USAGE_<NAME>_FILE_ , the
  run_<name>() noexcept entry returning the failed-check count , no
  main , the report in reports/<name>.md , the aggregate in
  reports/summary.md .
- THE SUBAGENT DISCIPLINE ( the 12-18 lesson ) : one agent = one
  usage = one report ; when the deadline wall approaches , the
  continuation pattern ( a focused agent inheriting the file :
  verify + mutation check + standalone check + the report ) recovers
  the session honestly .
- the build on this box : the String testing rides THE ONE-CALL
  PIPELINE ( g++ -std=c++2a -O0 -w -I String/mjz_lib , include
  graph/test/pipeline.hpp + call run_graph_test_pipeline -- the
  battery + K fuzz windows + one verdict , the --iters / --seeds /
  --seed / --quiet knobs ) ; the AES TU stays SEPARATE by contract ;
  the strict face is -O1 -fsyntax-only with the gcc flag spelling ;
  graph_user.hpp is a battery suite ( the quiet face ) -- its loud
  face is any standalone TU with `#define
  MJZ_GRAPH_USER_STANDALONE_MAIN` before the include .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY
  not-done items ; every landed change is accounted for in ALGO.md .

## the compact ledger ( the one-line state )

- String fix : THE OTHER-COMPONENTS round ( eight usages over the
  untouched families : stated / rdeps / udeps / ssa+idf /
  ssa_destruct / regalloc / loop+cd / dot+bijective -- 394/394 facts
  PASS ; dot.hpp 's standalone include + ssa_destruct 's lying
  clause PAID + the dummy_lambda_t doc line + the stale s90 canon
  oracle re-seated + the graph-side typos ) + the earlier rounds (
  the 5896cfe collect , the s90 round , the eight-user round + the
  triage , the typo round + the scope rulings , the diverse round )
  .
- minijzc main / lox / qhi : UNCHANGED this round .
- the gates : the one-call pipeline green with all TWENTY-FOUR
  usages wired ( 355002 / 0 , div magic 1319414 / 0 ) ; the
  24-usage TU zero-warning + all-verified ; the strict face 0
  diagnostics on every touched header ; the loop quiet unless the
  post-archive fetch answers .
