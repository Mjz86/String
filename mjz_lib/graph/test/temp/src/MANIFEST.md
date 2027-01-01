# MANIFEST.md -- the sharp separation map ( the 326e2f9 + 73af2cb asks )

every file i touched , classified into exactly three buckets : the
ORIGINAL ( yours ) , the BUG FIXES ( mine , marked , keepable ) , + the
DRAFT ( mine , removable ) . the marker convention :

- ` ////---//// draft ( ... ) : begin ` ... ` ////---//// draft : end `
  -- REMOVABLE blocks inside shared files . delete the block , the
  tree still builds .
- ` ////---//// fix : ... ` -- a bug fix to the original . keep or
  revert individually ; each marker names its symptom .
- whole-file drafts r listed below -- the file itself is the marker .

## 1 . THE ORIGINAL ( yours , untouched )

everything under temp/ not listed below -- the lexer/ , parser/ (
pratt.hpp , act.hpp , astfmt.hpp , base.hpp 's body , context.hpp 's
body , parse.hpp 's body ) , engine/ , ctx/ , dload/ , the vendored
corot/ err/ threads/ , mjz_lib.hpp , + the corpus tests/ ( gene , hir ,
parse_old , pp -- the 79 folders , byte-identical before + after this
whole session , verified by git status after every corpus run ) .

## 2 . THE BUG FIXES ( mine , marked ` ////---//// fix ` -- KEEP )

| file | the fix |
| --- | --- |
| lexer/keyword_data.hpp | is_oct_char_fn accepted '8' ( `\8` silently became byte 0x08 ) |
| lexer/keyword_data.hpp | compare_keyops_fn 's third slot compared f ( lhs ) with f ( lhs ) -- always equal |
| lexer/lexer.hpp | set_line_bounds_to 's line_end was + line.index ( the exclusive vs the inclusive bound -- the phantom line in the pair diagnostics ) |
| lexer/lexer.hpp | the leftover sweep iterated the working stack too -- every unmatched open errored twice |
| parser/pratt.hpp | the diagnostic typos ( excpected / coresponding / skiped ) |
| parser/act.hpp | the context_pass assert was inverted ( it fired the moment the pass ran CORRECTLY ) -- now : arena full + node_context empty |
| parser/context.hpp | the let visitor : the declared name descends the INIT expression ( the old visitor expected the bare name as child 0 -- let decls never registered ) + the premature complete ( ) of the enclosing scope removed ( the sort-freeze -- later registrations landed past the sort ) |
| parser/context.hpp | the fn visitor : the slot-based id check ( the anonymous-fn error storm -- one error per non-identifier child ) + the param names as DECLS of the fn scope |
| main.cpp | the base-path branch read argv[1] ( the concurrency count ) -- now argv[2] |
| sema/hir.hpp | ( rides the draft -- deleted with it ) the duplicate old scope_t draft removed + node_t::is_valid 's nonexistent ` value ` -> ` obj_index ` |
| the vendored corot/ err/ threads/ | the 9 dual-path include blocks ( ` #if __has_include ( ... ) ` -- self-identifying , greppable ) -- build-enabling , keep |

## 3 . THE DRAFT ( mine , REMOVABLE )

marked blocks inside shared files :

| file | the block |
| --- | --- |
| parser/parse.hpp | the cgen + sema includes ( 2 blocks ) |
| parser/parse.hpp | the out_sema / out_c declarations + the sema.txt / main.c registrations ( 2 blocks ) |
| parser/parse.hpp | the sema round + the codegen round emissions ( 2 blocks ) |
| parser/parse.hpp | the compile + run step ( clang -> gcc -> run.bin -> run.txt , 1 block ) |
| parser/base.hpp | the semantic_analize + codegen flags ( 2 blocks : the fields + the make_args parsing ) |

whole-file drafts :

- codegen/cgen.hpp -- the C backend ( the 13f3499 ask )
- sema/sema.hpp -- the round ( the f55ad87 ask ) + the builtin
  universe ( the 88958a0 / be541e9 ask )
- sema/scope.hpp -- the seam ( includes your ctx.hpp + hir.hpp +
  the parser 's context.hpp )
- sema/hir.hpp , sema/ctx.hpp , sema/test.cpp -- your stubs , folded
  into the draft ( the fixes above ride them )
- sema/events.md -- the wave/edge design doc
- tests/sema/first , tests/sema/hello -- the sema probes
- tests/codegen/hello , tests/codegen/fwd , tests/codegen/full -- the
  cgen probes ( the codegen flag rides the draft-marked args parsing )
- REVIEW.md , REVIEW_DRAFT.md , MANIFEST.md , IMPORTANT.md 's TX/RX
  bullet -- the docs

## THE REMOVAL RECIPE ( VERIFIED this round )

1. delete every ` ////---//// draft ... begin ` ... ` ////---//// draft
   : end ` block ( parse.hpp + base.hpp , 8 blocks total ) ,
2. delete codegen/ , sema/ , tests/sema/ , tests/codegen/ + the four
   docs ,
3. build : ` g++ -std=gnu++2b -O1 -g -march=native -w
   mjz_lib/graph/test/temp/main.cpp -o mcc -lstdc++exp -lpthread ` --
   GREEN ( tested on a stripped copy of the tree this round : the
   draft-stripped build compiled + the surviving corpus needs
   nothing from the draft -- the flags r draft-marked too , no
   args.txt references them outside my probe folders ) .

what the removal KEEPS : the 10 fix sites above + the untouched
originals . the fixes stand alone : each one is the original behavior
made correct , none depends on a draft file .
