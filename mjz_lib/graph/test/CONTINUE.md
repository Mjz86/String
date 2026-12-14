# CONTINUE -- next-session state ( fix branch , the unpack-seeded placement round : the two-range IDF faces -- IDF ( D u U ) u U , the qhi unpacks ride ordinary index ranges )

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , at the
  unpack-seeded placement round ( this commit ) . the session opened
  with the author 's 0b214ee landed upstream ( " ur last massage was
  this for context " -- the design reply pasted into SESSION_SUMMARY
  as the round 's brief : the edge-def / unpack machinery , the
  b7b49ab-round ask ) ; the branch rode the author 's own re-commit
  of the re-face line ( 86d551c ) -- the content equivalent of the
  f11cb13 round , so the tree compiled clean at open .
- THE TWO-RANGE IDF FACES ( the user 's refinement of the design :
  " u can make the IDF take two ranges , one for the seeds , one for
  the unpack writes , so they r just ordinary index ranges " -- no
  pair entries , no tagged indices , plain ranges ) : the answer is
  IDF ( D u U ) u U -- the unpack blocks seed the walk AND are
  emitted as phi sites ( the forced-phi placement the edge-defined
  vars need : one unpack entry per edge whose value differs from
  the reaching def , the merge at the successor riding ordinary
  phis ) . the plain + vector kernels grew a DEFAULT-EMPTY
  `unpack_range` param ( single body , zero-breakage ) ; the two
  callbacked kernels ( idf.hpp + idfscc.hpp ) grew the two-range
  body + a one-range FORWARDING overload ( the trailing found_idf
  forbids a defaulted middle param -- the callbacked faces emit the
  unpacks FIRST , deterministic discovery order ) ; the condensed
  kernel rides the EXISTING ( node , included ) seam with
  included = true -- one bool flip , zero new machinery .
- THE MANY-VAR FAMILIES : `calculate_blocks_of_phis` /
  `calculate_phis_of_block` / both `..._scc_condenced` twins grew the
  optional third forest `unpack_blocks_of_var` ( DEFAULT-CONSTRUCTED
  EMPTY -- the pre-unpack behavior byte-identical ) ; the two
  for_each faces grew the 4-param body + 3-param forwarder ( the
  callback rides last ) . the alignment contract : node_count equal
  to write_blocks_of_var 's , or 0 ( asserted ) ; the rows zip
  through the forests ' own range views ( `range_value_t` for the
  empty row -- no pair materialization anywhere ) . the write-family
  ( calculate_write_blocks_of_var etc ) UNTOUCHED -- the frontend
  supplies the unpack forest .
- the riders : the battery 's frontier block grew the unpack case (
  the distinguishing U = { 3 } shape vs the in-closure U = { 1 }
  twin , every kernel + family face , the duplicates + out-of-range
  tolerance , the empty-U identity ) ; the new s89 fuzz round (
  graph_fuzz/idf/s89_unpack_seeded_placement.hpp , registered in the
  monolith after s88 ) -- TWO oracles : the definition closure over
  the brute DF ( the reference dominance , s03 's own shape ) and the
  algebraic identity ( the one-range kernel over concat ( D , U )
  plus the u U union ) , every face checked against both per var ,
  the back-compat identity pinned . NOTE the round 's own mid-wire
  bug : the first closure oracle pre-seeded the visited set with D
  ( the seeds must walk , never emit -- brute_idf 's discipline ) ,
  caught by the oracles-disagree check on the very first fuzz run
  ( 728 fails ) , fixed , then green .
- the consumers : minijzc lox + main re-synced to the new tip ( the
  nested gitignored clone rides the archives , as standing ) ; both
  gates green ( below ) .
- the standing gates ( this round , all re-measured after the
  change ) : the one-call pipeline PASSED ( battery + 4 fuzz
  windows x 60 iters , 359829 checks , 0 fails -- the corpus grew
  from the re-face round 's 351530 , the s89 checks ride ~8.3k ) ;
  the strict -O2 -fsyntax-only face clean ; the lox units 46/0 +
  corpus 10/0 + the REPL smoke + the book 's exit codes ( 65 / 70 ) ;
  main 's units 6495/0 against the new lib .
- the archive delivered in BOTH forms per the asks ( the 7Z the
  standing 34b5eb8 form + the f0fe882 re-ask , the ZIP the chat 's
  word -- both repos , both spellings ) .

## the next steps

1. the post-commit loop ( both repos ) -- the author 's landing
   pattern says re-fetch early and often .
2. THE TODO 's head action item stands unchanged : the edge-callback
   id sweep 's remainder -- ssa_opt.hpp 's run_constant_propagation
   seats ( phi_operand_source_of ( +phi , +pred_edge ) ,
   on_edge_state ( +succ_edge , exec ) ) and ssa_debug.hpp 's
   live-range lookup still pass the arcs as SCALARS ; the rename
   family rides the bi_edge_id_t now , these three seats are the
   last scalar edge faces in the ssa family .
3. the consumer-side follow-up the design reply promised : the qhi
   slot override is the TABLES ADAPTER 's business ( the engine
   unchanged -- " the walk exists once , the tables are the
   adapter " ) -- when the new language 's frontend lands , the
   unpack phi 's defining-edge slot gets the edge value inside
   set_phi_slot ( the seat already carries edge + reach ) . the
   kernels ' part ( the placement ) is DONE this round .
4. the standing follow-ups ( unchanged ) : the lox README 's honest
   list ; the search.hpp depth/zero-row signatures + the phi-block
   order faces ( the per-file ledger below ) .

## the standing protocol ( unchanged )

- fetch origin on both repos ; if upstream moved , check the diff ,
  fix , redo the batteries , RE-FETCH -- the loop only ends when a
  post-correction fetch answers nothing .
- the build on this box : the String testing rides THE ONE-CALL
  PIPELINE ( g++ -std=c++2a -O0 -w -I String , include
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
