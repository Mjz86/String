# REVIEW_DRAFT.md -- the draft additions , reviewed ( the a4e0d69 ask : review 2 of 2 )

review 1 ( REVIEW.md ) covers the ORIGINAL code + the BUG FIXES .
THIS file covers MY drafts : what each piece is , how solid it is ,
the honest gaps , + what to study / change / remove . every draft
insertion inside a shared file carries a ` ////---//// draft ... begin
/ end ` marker ; every whole-file draft is listed in MANIFEST.md .
removal is VERIFIED : the markers stripped + the draft files deleted
-> the tree builds green ( tested this round on a copy ) + the 79
original corpus folders r byte-identical before + after .

the asks this draft answers , in arrival order :

- f55ad87 -- " write a sema thingy as draft "
- 9fbf9a7 -- " sema is not a pass , its a loop of DAG resolution "
- 13f3499 -- " add a new component for code gen ? like output C if ur
  lazy , but i kinda want to see somthing that runs "
- 64c9056 / b75c212 -- " u can forward decl print ? fn print ( ... ) ; ?
  how cohesive is it "
- b4f8913 -- " MINIMAL change in parser + lexer , keep everything truly
  constexpr , the ncx ( files opened ) gets the compile with
  clang/gcc to binary "
- 88958a0 / be541e9 -- " manually insert a parent for the ROOT scope ,
  the parent containing the global decls ( types , print ( ... ) ,
  input ( ) ) "

## THE ANSWER TO THE FORWARD-DECL QUESTION FIRST ( it is the
  architecture question )

YES -- ` fn print(...); ` parses TODAY with zero changes : the ` ... `
lexes as ONE token ( the ellipsis morphing pass ) , the fn 's 9-slot
layout gives the bodiless fn a none-sentinel body slot , the context
pass registers ` print ` in the root scope , + the sema round finds
it . the fwd probe ( tests/codegen/fwd ) proves it end to end :
3 lookups , 3 found , the run.txt says ` hello ` .

BUT the COHESIVE answer ( your own 88958a0 instinct ) is BETTER than
the forward decl : the BUILTIN UNIVERSE -- a manually-inserted PARENT
scope of the root holding the global decls . then ` print ` + ` i32 `
resolve through the SAME two-distance walk as everything else , no
user-declared anything needed , + a user 's forward decl or
definition STILL WINS ( a root row sits at distance ( 0 , 1 ) , the
builtin parent at ( 1 , 2 ) -- both orders verified in the probes :
hello finds print @ the builtin , fwd finds it @ the root ) . that is
the whole cohesion story : builtins r not a special case in the
resolver , they r just rows in a scope every lookup can walk to .

## 1 . THE SEMA ROUND ( sema/sema.hpp ) -- solid , the loop body

WHAT IT IS : ` sema_round_t::run ( ) ` -- ONE resolution round over
the context pass 's scope graph . every lookup row of every scope
resolves ( found / not found / ambiguous ) via the BFS parent walk
with your two-distance rule ( the representation distance = the
DISTINCT DSU representatives on the walk , the search distance = the
scopes , lexicographic ) , the equal-distance different-row
ambiguity check , + the row 's own result fields filled (
result_scope + distance + first_result_index ) . the report rides
sema.txt ; the ambiguous + ( under the semantic_analize flag ) the
not-found diagnostics ride the standard error lane with the caret
rendering . the own-scope TIME filter ( only decls BEFORE the lookup
r visible in the lookup 's own scope ) implements the spec2
" u is not defined until ... " rule for the same-scope case ; parent
scopes r order-independent ( the forward refs + the recursion case )
.

YOUR 9fbf9a7 CORRECTION , HONORED : this is NOT " the sema " -- it is
ONE round : the loop BODY . the current scope trees r fully built at
parse end so one round resolves everything -- the loop degenerates to
its body . the moment lookups can go PENDING ( the edge requests of
events.md ) , the wave loop wraps this body + the round becomes the
loop you described .

THE BUILTIN UNIVERSE ( inside the round ) : ` install_builtin_universe
( ) ` runs first : ` establish ( ) ` one synthetic scope , register
the 11 rows ( the types i8 i16 i32 i64 u32 u64 f32 f64 str + print +
input ) with ` hash_of_bytes ` -- the SAME hash the intern computes
per token , so a builtin row + a real token of the same name MATCH --
complete ( ) it ( the rows sort BEFORE any walk can enter the scope )
, + push it onto the root 's parent list . the synthetic rows carry
hashes only ( no origin nodes ) : the report special-cases their
names by hash lookup ( decl_name_of ) , nothing else touches their
origins . no special case anywhere in resolve ( ) .

THE PROBE RESULTS ( the corpus rides them , all verified this round ) :

- tests/sema/first -- the torture probe : 23 lookups , 23 FOUND , 0
  not found , err.txt empty . recursion ( rec inside rec ) , forward
  refs ( bar -> foo ) , the block-scoped b , the params x/y , the
  root let a , + the four i32 type references now resolve @ the
  builtin universe . the previous round 's honest 19/23 ( the i32
  not-founds ) closed by the builtin parent , not by special-casing .
- tests/sema/hello -- main + print both found , err.txt empty .
- tests/codegen/fwd -- the forward-decl ordering story ( above ) .

THE HONEST GAPS ( the order i would attack them ) :

1. the =: shadow-barrier scope split ( spec2 ) -- the let registers
   the name before the init descends , so the init still sees the
   OUTER name only by accident of the init being visited first .
   the real fix is the scope SPLIT : the pre-init scope + the
   post-=: scope as two nodes ( the barrier is a new scope , the
   DSU handles the representative change ) .
2. the type/decl distinction -- the types r decls now ( the builtin
   rows ) but a NAME row : there is no TYPE KIND on the row yet .
   when types r declarable ( fn ... ( ) : ret ) the rows need the
   kind bit + the lookup needs the role filter ( a type position
   rejects a value row ) .
3. the overload sets -- the rows already group by name ( the
   equal_range IS the overload set ) : the winner needs the arity /
   type-based disambiguation pass over the group , not just the
   first row .
4. the pending lookups -- the wave loop ( above ) . the trigger slot
   of events.md is the seam : a lookup that hits an incomplete node
   emits the edge request instead of the not-found .
5. the representative distance is exact for the current trees (
   single parents ) ; it is the shortest-path approximation once
   using/inheritance make the scope graph a real DAG .

## 2 . THE C BACKEND ( codegen/cgen.hpp ) -- runs hello world

WHAT IT IS : ` cgen_t ` -- the AST walker emitting C99 , post-parser
only , every member MJZ_CX_FN ( truly constexpr , txt only -- your
b4f8913 constraint ) over the SAME front end : the fixed slot layout
( the fn 's 9 slots , the left_paren call shape , the comma flattening
) + the intern tables ( name_of_lex_tkn for the literals ) . the
statement wrappers ( the exprstmt semicolons ) r transparent , the
grouping parens ( one kid ) r calls ' disguise ( 2+ kids , callee
first ) -- the shapes the AST dumps showed .

THE EMISSION ORDER ( the C decl-before-use fix ) : the typedef prelude
first ( the type decls : i8..f64 , str -- the colony type names pass
through to C as-is ) , then the __mcc_input helper , then ONE
prototype per bodied root fn ( the colony 's order-independent root
fns map to C prototypes ) , then the definitions + the root lets ( C
globals ) + the forward decls ' prototypes . a bodiless fn ( the
none-sentinel body slot -- YOUR forward decl ) emits exactly the C
prototype : ` fn print ( ... ) ; ` -> ` void print ( ) ; ` .

THE BUILTINS IN C : print -> printf ( the string literals via %s ,
everything else %d + the (int) cast , ONE LINE PER ARG -- the comma
flattening ) ; input -> the __mcc_input prelude helper . a user fn
with a REAL body of the same name OVERRIDES the builtin ( the
pre-scan sets user_print / user_input -- your definition wins , the
calls stop renaming ) . the expression bodies ( fn f ( ) : t = expr ;
) emit ` return expr ; ` ; the block bodies ' LAST bare expression (
no semicolon ) is the return -- ` { x + y } ` -> ` return ( x + y ) ; `
-- exactly the tree 's last-expression rule . the if-expression is
the C ternary , the if/while statements r C if/while , main gets the
argc/argv wrapper + ` return 0 ` .

THE RUNS ( the point of the whole component -- " i kinda want to see
somthing that runs " ) :

- tests/codegen/hello -- ` fn main ( ) { print ( "hello world" ) ; } ; `
  -> run.txt : ` hello world `
- tests/codegen/fwd -- the forward-decl probe -> run.txt : ` hello `
- tests/codegen/full -- the torture probe ( typed params , the
  multi-arg calls , the comma args , the recursion , the expression
  bodies , the root lets ) -> run.txt : ` 3 ` , ` 6 ` , ` done ` ( the
  actual C : ` i32 foo ( i32 x , int y ) ` , ` i32 rec ( i32 n ) {
  return ( ( n <= 1 ) ) ? ( 1 ) : ( ( n * rec ( ( n - 1 ) ) ) ) ; } ` )

THE HONEST LIMITS ( the draft subset , remove-or-extend list ) :

- the print %s/%d pick is PER-LITERAL ( a string literal arg -> %s ,
  else %d ) -- an IDENTIFIER holding a string still prints as %d .
  the real fix needs the type info ( sema 's job , then the cgen reads
  the resolved row ) -- that is the sema->cgen seam for later .
- no do / for / match / switch emission ( the default path falls to
  the expression fallback -- garbage for them , the args.txt simply
  does not enable codegen for such tests yet ) .
- the ADL call ` f -> args ` is NOT emitted ( the call shape the
  cgen knows is the left_paren one ) .
- the root-level anonymous blocks r SKIPPED ( C blocks r not
  file-scope-legal ) -- the dead-code case only .
- the types beyond the builtin set map to ` int ` ( the c_type
  default ) .
- one flat namespace : no user structs/enums yet ( no such syntax
  exercised ) .

## 3 . THE RUNNER LANES ( parse.hpp , the marked blocks -- the NCX )

your b4f8913 boundary , kept : everything file-touching lives here ,
everything else stays constexpr . the lanes : sema.txt ( the round 's
report ) , main.c ( the cgen output , the explicit store ( ) so the
compile step has it NOW ) , + the compile : ` ( clang main.c -o run.bin
|| gcc main.c -o run.bin ) > cc.txt 2>&1 ; [ -f run.bin ] && run.bin >
run.txt 2>&1 ; touch run.txt ` -- clang first ( your listed order ) ,
the gcc fallback ( verified : this box lacks clang , the fallback
carried every probe ) , cc.txt = the compiler lane golden , run.txt =
the program lane golden . the pp.dot generation moved BEFORE the sema
round ( the dot is the parse graph -- the sema 's scope mutations ,
the builtin universe included , must never leak into it -- they did
once , the 11 phantom ` decl main ` edges , fixed by the move ) .

## 4 . THE DESIGN DOC ( sema/events.md )

unchanged this round : the wave model ( the in-degree-zero batches ,
the frozen global sema per wave , the preallocated overlays , the
four write classes , the defuse micro-tick , the three edge kinds --
VALUE / TRIGGER / ORDER-ONLY -- the trigger slot IS the non-phase
deps family you asked for in c4ec8fe ) . the builtin universe is its
first concrete resident : the types + print r the wave-0 decls every
later wave reads -- the events model was the right shape for it all
along .

## 5 . STUDY / CHANGE / REMOVE ( the guidance per piece )

- REMOVE-SAFE ( the mechanical recipe in MANIFEST.md , verified ) :
  everything marked ` ////---//// draft ` + the whole draft files .
  what SURVIVES the removal : the 8 bug fixes ( marked ` ////---////
  fix ` ) + the untouched originals -- the tree builds green without
  the draft .
- STUDY FIRST ( the pieces worth keeping in some form ) :
  ( 1 ) the builtin-universe INSTALL ( ~30 lines in sema.hpp ) -- it
  is the pattern for every future implicit scope ( the generic
  prelude , the operator universe , the meta scope ) : establish +
  hash-register + complete-before-walk + parent-push . ( 2 ) the
  statement-wrapper unwrap + the call/grouping disambiguation + the
  comma flattening in cgen.hpp -- that is the DOCUMENTED AST SHAPE
  the sema + the HIR will need too ( write it into your spec ) .
  ( 3 ) the two-distance BFS walk in resolve ( ) -- it is your spec 's
  rule verbatim .
- CHANGE ( the draft 's own rough edges ) : the sema report special-
  cases the builtin names by hash ( fine for 11 rows , a name->hash
  TABLE is the cleaner shape once the universe grows ) ; the cgen 's
  params_of + expr duplicate the comma-flattening logic ( one helper
  would do ) ; the run ( ) flags ( user_print / user_input ) r the
  mutable-state smell -- the clean shape is a pre-pass table of
  user-defined builtin names .
