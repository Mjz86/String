# CONTINUE -- next-session state ( fix branch , the unpack-verification + the arc-discipline round : the one-arg dummy phis proven through rename + destruct , the edge-callback sweep closed under the b6ea8ec ruling )

> **IMPORTANT.md IS A MUST READ** -- every session starts there ( the
> author 's 79deb7b ruling ) ; its pitfalls + its loop + its archive
> contract are not optional .

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , at this round 's
  commit . the session opened on the author 's 7fd3e36 ( the two-range
  IDF faces ) with the local clones REPLACED by fresh clones ( the
  author 's own ask : the old boxes rode disconnected histories -- the
  re-face line re-committed upstream as 86d551c , the two-range line
  as 3ccd54c-referencing minijzc commits ) . the fetch loop answered
  the author 's 3d2d58e / b6ea8ec / 79deb7b message commits MID-SESSION
  ( the ask : the proof , the arc-cost ruling , the MUST READ header )
  -- all three paid in this round .
- THE PROOF ( the author 's 3d2d58e ask : " prove that phi placed
  anywhere , even non idf will work for rename and destroy " ) : the
  new battery suite ssa_unpack_test.hpp -- a qhi-shaped CFG ( the
  multi-exit BF , the single-pred unpack homes Un / Ut , the merge BM )
  whose hand phi forest carries ONE-ARG dummy phis at blocks NO
  iterated dominance frontier ever reaches , pinned END TO END : the
  two-range placement ( x -> [ Un , Ut , BM ] , the u U term
  load-bearing -- a single-pred block is in NO block 's DF ) , the
  rename seats ( the one-arg phi fires set_phi_slot EXACTLY ONCE ,
  becomes the reaching def below its home , feeds the merge phi ) ,
  the uninit face ( only the conservative merge-entry report ) , the
  destruct ( single-pair copies on the unpack edges , NO critical fire
  -- the classical gate is correct : the single-pred home 's copies
  have the safe TO-HEAD home ) , the unreachable-pred face ( the
  unseeded -1 operands , invisible to the dom walk , never execute )
  , and the SSA-vs-destructed semantic equality on every path . the
  adapters' discipline is the answer to " does the destruct need
  adjustments " : NO kernel change -- the lox-style from-end placement
  is unsound for unpack homes , so such adapters pre-split
  ( calculate_edge_splits ' conservative rule -- pinned minting the
  BF->Un / BF->Ut splits ) or place at the to 's head .
- THE ARC-DISCIPLINE SWEEP ( the TODO 's head item , paid under the
  author 's b6ea8ec ruling -- " no non-O(1) work for a wider id " ) :
  run_constant_propagation 's two seats + for_each_source_live_range 's
  phi seat now ride the BI arc ( the kernels hold the bijection -- both
  sides ok to give ) ; make_phi_user_lists + both bits.hpp engines ride
  the NORMAL edge argument ( the pred-side edge_id_t , O(1) from the
  row 's own walk ) ; the const-prop pass-through derives the BI arc
  O(1) ( the inverse table -- the first draft paid log(v) per arc via
  get_edge_from , the author 's ruling killed it ) .
- the riders updated ( s08 / s10a / s23 / s61 / s42 / ssa_opt_test /
  opt_kernels_test / instantiate_check -- the adapters key on
  edge.pred_index / pred_arc.index as before , zero behavior change ) .
- the gates ( all re-measured after the change ) : the one-call pipeline
  PASSED ( battery + 4 fuzz windows x 60 iters , 359829 checks , 0
  fails -- the 13-suite battery includes the new unpack suite ) ; the
  strict -O2 -fsyntax-only face clean .
- the consumers : minijzc lox re-vendored to this tip ( the nested
  gitignored clone rides the archive ) , its gates green ; minijzc main
  's units green against the new lib ; THE QHI BRANCH carries the
  first qhi work ( the author 's " make the qhi idea in this session "
  -- the edge-defined-var core prototype riding the vendored kernels ,
  its own README + tests there ) .
- mid_session_todo.txt : DONE and EMPTIED ( the asks -- the qhi branch ,
  the two-range machinery , the proof -- are paid ; the empty file is
  the author 's own " after doing , empty it " protocol ) .
- the archive delivered in BOTH forms ( the 7Z the standing 34b5eb8
  form + the f0fe882 re-ask , the ZIP the chat 's word -- both repos ,
  both spellings ; the qhi branch archived on its own too ) .

## the next steps

1. the post-commit loop ( both repos ) -- the author 's landing pattern
   says re-fetch early and often .
2. the qhi branch 's own TODO ( its README 's next-steps section ) :
   the qualifier-validation prototype over the SSA uninit face , the
   cleanup chains , the frontend syntax .
3. the standing follow-ups ( unchanged ) : the lox README 's honest
   list ; the search.hpp depth/zero-row signatures + the phi-block
   order faces ( the per-file ledger in TODO.md ) ; ssa_opt.hpp 's
   dead block_mask + the local source_of_ordinal rebuild ( the ledger
   entries stand ) .

## the standing protocol ( unchanged )

- fetch origin on both repos ; if upstream moved , check the diff ,
  fix , redo the batteries , RE-FETCH -- the loop only ends when a
  post-correction fetch answers nothing .
- the build on this box : the String testing rides THE ONE-CALL
  PIPELINE ( g++ -std=c++2a -O0 -w -I String/mjz_lib , include
  graph/test/pipeline.hpp + call run_graph_test_pipeline -- the
  battery + K fuzz windows + one verdict , the --iters / --seeds /
  --seed / --quiet knobs ) ; the AES TU stays SEPARATE by contract
  ( its -lcrypto link ) ; the strict face is -O2 -fsyntax-only with
  the gcc flag spelling .
- the lox side ( minijzc 's lox branch ) : make -f build/Makefile
  ( -j1 , NO header deps -- ` make -f build/Makefile touch ` after
  header edits ) , then ./build/units + ./build/lox --corpus -- the
  two gates of that tree . the vendored clone re-syncs to the String
  tip each round ( the fresh-clone re-vendor stays the first task
  of a fresh box ) .
- the minijzc main side : the CMake tree ( or the direct
  g++ -std=c++20 -O0 -w -I src tests/unit_tests.cpp build ) -- its
  units are the 6495-check battery ; the ssa_ns table face is the
  engine 's one consumer there ( the mem2reg / an / fuzz paths all
  ride the TABLE face ) .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY
  not-done items ; every landed change is accounted for in ALGO.md .
