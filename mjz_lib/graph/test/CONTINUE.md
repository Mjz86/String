# CONTINUE -- next-session state ( fix branch , the rename-engine re-face round : the author 's 108aed6 draft completed , every rename seat view-first , the edge seats on the bi_edge_id_t )

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , at f11cb13 .
  the session opened with the author 's 108aed6 landed upstream -- HIS
  DRAFT of the rename-engine re-face ( the body already handed every
  callback the live current-defs view first and minted three observer
  seats , but the seat list / requires / call sites rode the old face
  -- the tree did not compile : the drafts-may-not-compile pitfall ,
  second hit of the day , the first being his 909c66d lox-branch
  include edit ) . the branch was reset onto his tip and the draft
  COMPLETED style-faithfully this round ; the post-commit fetches
  answered nothing .
- THE RE-FACE ( rename_ssa_callbacks , ssa.hpp ) : every one of the
  now-12 seats takes the LIVE current-defs view first -- the var-top
  pipeline over the scratch arena ( iota | transform through the
  complement encoding ) , with the requires clause standing it in as
  std::ranges::iota_view<uintlen_t , uintlen_t> ( the nameable
  representative of the view family ; the callbacks take the seat
  generically , auto&& first param ) . THE EDGE SEATS RIDE ONE
  bi_edge_id_t ( set_phi_slot ( view , phi , edge , pred_slot ,
  reach , var ) , observe_edge_view ( view , edge , pred_slot ) --
  succ_edge.with_pred ( bij [ succ_edge.index ] ) , the 3b40b19 id
  discipline ) . THE OBSERVER SEATS : observe_node_event_begin_view /
  observe_node_event_end_view bracket each block 's event stream ;
  observe_edge_view fires per succ edge before the phi-slot seeding .
  push_log fires BEFORE the top flips ( the live view still shows the
  pre-push tops ) , pop_log after the restore . the two uninit faces '
  operand report rides the bi arc too .
- the consumers : minijzc lox @ b7b49ab ( the adapter updated , the
  vendored nested clone re-synced to f11cb13 -- gitignored , rides the
  archive -- and graph_lib.hpp back on the bridge include : the
  909c66d direct spelling missed the nested-layout clone by a level )
  and minijzc main @ de8a25c ( the ssa_ns table face 's one engine
  call updated ) . both gates green ( below ) .
- the standing gates ( this round , all re-measured after the change ) :
  the one-call pipeline PASSED ( battery + 4 fuzz windows x 60 iters ,
  351530 checks , 0 fails ) ; the strict -O2 -fsyntax-only face clean ;
  the lox units 46/0 + corpus 10/0 + the REPL smoke + the book 's exit
  codes ( 65 / 70 ) ; main 's units 6495/0 against the new lib .
- the archive delivered AS 7Z per the standing form ( the 34b5eb8 ask ) .

## the next steps

1. the post-commit loop ( both repos ) -- the author 's landing
   pattern says re-fetch early and often .
2. THE TODO 's head action item : the edge-callback id sweep 's
   remainder -- ssa_opt.hpp 's run_constant_propagation seats
   ( phi_operand_source_of ( +phi , +pred_edge ) , on_edge_state
   ( +succ_edge , exec ) ) and ssa_debug.hpp 's live-range lookup
   still pass the arcs as SCALARS ; the rename family rides the
   bi_edge_id_t now , these three seats are the last scalar edge
   faces in the ssa family .
3. the standing follow-ups ( unchanged ) : the lox README 's honest
   list ( the mark-sweep collector , the c++26 parser design if it
   back-ports , an optimization tier on the SSA form ) ; the search.hpp
   depth/zero-row signatures + the phi-block order faces ( the per-file
   ledger below ) .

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
  tip each round ( it rode f11cb13 's content this session -- the
  fresh-clone re-vendor stays the first task of a fresh box ) .
- the minijzc main side : the CMake tree ( or the direct
  g++ -std=c++20 -O0 -w -I src tests/unit_tests.cpp build ) -- its
  units are the 6495-check battery ; the ssa_ns table face is the
  engine 's one consumer there ( the mem2reg / an / fuzz paths all
  ride the TABLE face ) .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY
  not-done items ; every landed change is accounted for in ALGO.md .
