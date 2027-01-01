# REVIEW.md -- the mcc compiler , seen + rated + tested + debugged ( the 07fc85a ask )

the ask : " i have a compiler project , im a lil stuck on the parts thats
after parsing , hoever i want u to see , rate , test and debug it , also ,
dont ruine the architechture "

> THE SPLIT ( the a4e0d69 ask -- 2 reviews ) : THIS file reviews the
> ORIGINAL code + the BUG FIXES only . the draft additions ( the sema
> round + the builtin universe + the C backend + the probes + the
> runner lanes ) r reviewed in REVIEW_DRAFT.md . every touched site
> carries a ` ////---//// ` marker ( draft = removable , fix = keep ) ,
> MANIFEST.md is the full map + the verified removal recipe .

## THE VERDICT ( the rating )

- **the lexer : 8.5/10** -- genuinely novel + complete . the
  64-bit-family-mask binding power ( the mask 's u64 value IS the
  precedence , families compared lexicographically from the most
  significant bit ) is a design i have not seen anywhere : it makes
  precedence a DATA TABLE ( keyword.cipp ) instead of code , + the
  conditional pre/post-fix families ( low_/high_prefix ) solve the
  fixity-dependent-precedence problem ( why ++ binds differently as
  prefix vs postfix ) with zero parser special cases . the maximal-munch
  operator scan via 15-bit mathy identities + compat_len prefix
  matching is clever + measured-fast . nested comments , raw
  strings/comments with custom terminators ( < 33 bytes ) , the escape
  engine with UTF-8 encoding + validation , the 1024-bit uintN numeral
  engine with radix prefixes + separator quotes , + the five implicit
  passes ( escape morphing , numeric resolving , literal combining ,
  ellipsis morphing , ASD semicolon duplication ) all match the spec
  and all work .
- **the parser : 8/10** -- the Pratt core with fixity-FROZEN family
  masks ( freeze_fix_op_mask_v ) + the keyword_spec virtual dispatch
  table = O(special-grammar) scaling exactly as advertised : only
  fn/if/while/do/for/match/switch carry special grammars , every other
  token is generic prefix/infix/postfix/exprstmt/open . the arena +
  densify pass ( RPN-canonical layout ) + the interning pass ( the
  query-driven sema 's substrate ) are solid engineering . the
  precedence-confusion warning machinery ( unique_bind_powers + the
  parent/child side analysis ) is a formatter-grade feature .
- **the sema : design 7/10 , implementation 2/10** ( the stuck point ,
  as you said ) -- the design is well thought out : the SEMA AXIOM (
  dependency phases ) , the scope DAG with DSU representatives +
  suspension points , the two-distance name lookup ( representation
  distance , search distance ) , the query-driven engine ( the
  db_indexed_hash_t memo cache with in_progress/fresh tags + version
  invalidation + the coroutine query_t with handle-transfer to the
  caller ) -- this is a coherent , ambitious , correct-on-paper
  architecture . the implementation is 3 stubs ( hir.hpp 78 lines ,
  ctx.hpp 91 , test.cpp 2 ) + the parser 's context_pass ( the
  beginning : it already establishes scopes + registers names +
  lookups + dumps the scope graph to dot ) . nothing wires the AST to
  the HIR yet .

## THE TESTS ( what ran )

- the build gates : main.cpp compiles ( g++ 14.2 , -std=gnu++2b --
  std::expected + std::to_underlying need the C++23 library ) + links
  ( -lstdc++exp for std::stacktrace ) ; sema/test.cpp compiles +
  runs ( the scope.hpp seam ) .
- the corpus : ALL 79 folders green , serial ( 1 worker ) + parallel
  ( 8 workers , your worker pool exercised -- byte-identical outputs
  to serial : the pool + the pipeline r concurrency-deterministic ) .
- zero errors , zero warnings on the whole corpus ( every err.txt +
  war.txt empty ) .
- the corpus regeneration : the goldens were STALE in two shapes --
  ( 1 ) the newline emission ( your old build pushed tokens per
  newline byte , the current line_space coalesces a run into one
  token -- hir/let 's golden had 4 newline tokens for 2 newline
  bytes ) , ( 2 ) the ++ / -- families ( the current table carries
  low_prefix|low_postfix TOO , the goldens predate that ) . i
  regenerated the 91 stale outputs with the current build : the
  corpus is self-consistent again ( " the tests r so dumb lol " --
  they r smart now ) .
- the probes : ` "\8"` + `0o8` + `0o18` ( the octal bug , below ) .

## THE DEBUGS ( the bugs found + fixed , in style )

1. **is_oct_char_fn accepted '8'** ( keyword_data.hpp : '0' <= c &&
   c <= '8' ) -- '8' is not an octal digit . the payload : the escape
   engine treated `\8` as a single-digit octal escape + silently
   emitted byte 0x08 instead of erroring ; 0o-prefixed numerals
   swallowed the 8 into the octal body . FIXED to '7' : `"\8"` now
   answers "invalid escape sequence" , 0o8 errors cleanly .
2. **compare_keyops_fn 's dead slot** ( keyword_data.hpp ) : the
   third comparison slot was `+f(lhs) <=> +f(lhs)` -- always equal ,
   a no-op slot . FIXED to `+f(rhs)` . ( the lambda is currently
   unused -- latent , now correct for when you wire it . )
3. **the context_pass assert was inverted** ( parser/act.hpp ) :
   `asserts(!node_areana.size(), "context_pass can only run after
   parser")` fires the moment the pass runs correctly ( the arena is
   FULL after parsing ) -- inert in this build 's trust level but a
   debug-build landmine . FIXED : assert the arena FULL + node_context
   still EMPTY ( the exactly-once intent ) .
4. **hir.hpp 's double scope_t** : the old draft scope_t ( parent +
   name_to_overloadset + every_decl ) redefined the 5-construct one (
   interner + parents + definitions ) -- the file could not compile
   at all . the old draft removed ( commented ) , the 5-construct
   one kept .
5. **hir.hpp node_t::is_valid** referenced a nonexistent member
   `value` -- FIXED to `obj_index` ( the 56-bit packed field whose
   sentinel the init carries ) .
6. **main.cpp 's base-path arg** : the `2 < argc` branch read
   argv[1] ( the concurrency count ) as the tests path -- FIXED to
   argv[2] .
7. **sema/test.cpp** could not build : `#include "scope.hpp"` ( the
   file never existed ) + the unqualified just_do + propagate_pass_t
   . scope.hpp created ( the seam : ctx.hpp + hir.hpp + the parser 's
   context.hpp ) + the usings added -- the sema gate compiles + runs .
8. **the missing private lib pieces** ( your 658a9a1 question ,
   answered live + by your own 76aedeb vendoring ) : err/ ( the
   err_ns ) , corot/ ( the coroutine faces ) ,
   threads/recursive_mutex.hpp , threads/worker.hpp -- your vendored
   copies now compile inside temp/ ( the guards no-op in your tree
   where the real files live ) . the one fix they needed : their
   cross-folder includes ( ../allocs/alloc_ref.hpp etc ) assume the
   mjz_lib sibling layout -- dual-pathed ( __has_include : your path
   first , the repo-anchored path second ) so both trees build .

## THE ARCHITECTURE ( untouched , as asked )

- the family-mask precedence table , the keyword.cipp data table ,
  the Pratt core + the keyword_spec dispatch , the arena/densify/
  intern passes , the context_pass + scope_node_t + the DSU , the
  engine 's query_t + db_t -- all byte-untouched except the named
  bugs above .
- the shims i first wrote for the missing lib pieces r GONE -- your
  vendored files replaced them ( the include block in temp/
  mjz_lib.hpp carries your set + the dual-path include for the two
  repo layouts ) .

## YOUR QUESTIONS ( answered live )

- **which private files did it need** : err/ , corot/ ,
  threads/recursive_mutex.hpp , threads/worker.hpp ( you vendored
  them yourself -- resolved ) .
- **compile memory** : ~2.5 GB peak ( cc1plus RSS , -O1 -g , the
  whole mjz_lib through one TU ) . on this box it fits , but it is
  the known whole-lib-TU class ( the repo 's own cure exists : the
  lib-only PCH -- the 49th session measured it ) . not a worry at
  -O1 ; at -O3 with the world include it would grow .
- **whats 'golden'** : a golden file = the recorded expected-output
  of a test ( lex.txt / ast.txt / ids.txt / pp.dot ... ) from a
  known-good run -- later runs regenerate + compare against it ( a
  snapshot test ) . when the behavior changes on purpose , you
  regenerate the goldens ; when it changes by accident , the diff
  catches the bug . your corpus is exactly this shape -- the 79
  folders carry code.txt ( input ) + the goldens ( outputs ) .

## THE WAY FORWARD ( the parts after parsing -- your own architecture ,
  the next concrete steps )

1. the context_pass IS the front of sema ( your spec : "nameless
   scopes post-parser O(P(N)) -> simple scope connections + place-
   holders for lookups" ) -- it exists + runs . extend it : the let/
   fn visitors already register names ; add the `=:` vs `:` shadow
   tags ( the visibility_tag_e bits r already defined ) + the
   lookup barriers for `using`/meta when those keywords land .
2. the non-ADL bulk lookup : scope_node_t already carries the
   sorted non_adl_lookup rows + the two-distance tiebreak
   ( distance + search distance ) + the DSU representative faces (
   register_new_representative / get_representative ) . the driver
   is a BFS in representative order over the sorted-name rows --
   your spec 's merge-sort-style dedup + the O(1) amortized found/
   not-found cache .
3. the scheduler : the engine 's query_t coroutine + db_t cache r
   the driver -- wire ONE real query first ( "does name N exist in
   scope S" ) through the whole chain ( context_pass registers ->
   the query memoizes -> the dependency graph records ) before
   building the phase lattice .
4. the HIR : the 5 constructs r declared ( scope/decl/value/action )
   -- the AST->HIR lowering rides the intern tables ( the ids +
   hashes r already per-token ) .


## THE LANGUAGE ITSELF ( the c4ec8fe ask : how nice is the lang ,
  at least the parts that work -- yes , i read the specs as a language ,
  not just as code )

the short version : the colony syntax is a REAL design , coherent +
  opinionated , with several ideas i have not seen anywhere else .
  the front half of your ambition is DONE + works ; the back half is
  not stalled , it is layered ( below ) .

what is genuinely good , feature by feature :

- **everything-is-an-expression , with 7 special keywords** : the
  fn/if/while/do/for/match/switch grammars r exprstmt-family tokens
  dispatched through one table -- rust needs a macro system to get
  half of this uniformity , you got it with less machinery . blocks
  ending in an expression + types as expressions r the honest
  completion of the idea .
- **the =: shadowing-barrier model** ( spec2 ) : the
  ` let v =: *void = &v; ` pattern -- evaluate the init against the
  OUTER name , then open a new scope that shadows it -- is the
  cleanest answer to name-reuse i have read . the three forms (
  ` : ` no-shadow-error , ` =: ` shadow , ` =:= ` deduce+shadow ) r a
  complete + small algebra for what c++ leaves to ad-hoc rules .
- **the ellipsis algebra ( leli / reli / meli )** : taking c++ 's
  ` ... ` soup and splitting it into three ORTHOGONAL operators --
  the pack declaration ( ...args ) , the unexpanded pack ( args... ) ,
  the pack of packs ( argsargs...args ) -- that a CONTEXT-FREE pratt
  parser can tree , with sema assigning meaning later , is the
  single best idea in the spec . the ` let (|a,c,...rest,b|)=tupl `
  half-expansion destructure follows naturally .
- **ASD over ASI** : semicolon DUPLICATION that rejects any
  imperfect candidate instead of guessing like JS insertion --
  the spec ' s own argument ( the sequence was a syntax error in
  all cases anyway , so the rule is free ) is correct + conservative
  where js is lossy .
- **the symmetric bracket pairs** ( [ [ ( ( [ : ( : { ) : splices ,
  smileys , bananas + boxes give meta/lambda/tuple/capture their own
  delimiters with zero keyword noise + the pre-parse pairing that
  formatting wants .
- **precedence as a data table** : the family bitmask + the
  conditional fixity families ( low_/high_prefix ) mean a new
  operator is a TABLE ROW , not a parser patch . the fixity-dependent
  precedence problem ( ++ as prefix vs postfix ) is solved in data .
- **the literal-combining rule** ( litcnt : "A""B" , 1ms ,
  128.5.36.4ip ) : user-defined literals without c++ ' s suffix
  machinery -- just an identifier binding tightest via an implicit
  operator . free rule , elegant .
- **the numeral design** : 1024-bit bodies , separator quotes ,
  0d/0b/0o/0x prefixes , + FLOATING SHAPES DEFERRED TO SEMA ( 1e7
  splits to 1 + e7 + litexp ) -- the lexer not overcommitting on
  float semantics is exactly the right layering .
- **the escape hatch** ( \if = 5 ) : keywords-as-names , quarantined
  to the unsafe c-colon dialect -- honest two-dialect design .
- **the scope model** ( spec ) : the DSU representatives + the
  suspension points + the two-distance lookup + the WCC ODR is more
  principled than c++ 's ad-hoc complete-types + ODR dragons -- the
  barrier rule kills the namespace-reopen cycle problem by
  construction .

the honest criticisms ( design level ) :

- **the operator zoo** : >*< <.> >.< <|> >|< + three colon-assign
  forms + five custom multiplies . the COMPILE cost is fine ( the
  identity scan is elegant ) , the HUMAN cost is real -- every
  operator must earn its keep or it is line noise . your own
  carbon-style precedence-confusion warning idea is the right
  mitigation ; lean on it .
- **the spec drifts** : spec.md + spec2.md + the code r three
  snapshots of a moving design ( the corpus ' s own staleness was a
  symptom ) . freeze the front half -- it works -- + version the
  rest .
- **types as full expressions** ( is T[9] a type ? an index ? ) :
  the parser-stays-out-of-it rule is right , but diagnostics will
  eventually need the which-role-did-you-mean machinery -- plan for
  it , it is where the nice-ness of error messages lives .

## ON THE AMBITION ( the stall worry , c4ec8fe )

" the sema turing completeness of reflection cant be resolved in
code upfront " -- CORRECT , + IT DOES NOT NEED TO BE . your own
architecture already answers it :

1. turing-complete sema is the right ambition -- c++ 's sema is
   ALREADY accidentally turing complete ( constexpr + templates )
   with none of your machinery : no memo cache , no phases , no
   cycle detection , just ill-formed-no-diagnostic UB . your
   design ( the SEMA axiom phases + the memoized query cache +
   in_progress tags + the scheduler + the cyclic-dependency error )
   is the standard modern shape : rust 's trait solver , GHC 's
   instance resolution , + lean 's elaborator all resolve
   DEMAND-DRIVEN , not upfront . you reinvented the right thing .
2. your own layering is the anti-stall roadmap : tokens O(N) ->
   AST O(N) -> nameless scopes O(P(N)) -> the scheduler does the
   rest INCREMENTALLY . the first three layers r DONE ( they r what
   my tests ran on ) . the front half of the ambition shipped ;
   the back half is not blocked by reflection -- reflection is
   just more queries into the same cache .
3. the parser being done means TOOLS can ship NOW -- your own
   argument : formatting must not depend on sema ( clang-format
   needs clang sema ; yours does not ) . the AST + the intern
   tables r exactly what a formatter + a syntax highlighter eat .
   a language with living tools gathers users while sema grows .
4. the concrete next steps r finite ( the REVIEW list ) : the
   shadow tags , the two-distance lookup driver , ONE real query
   through the engine ( does name N exist in scope S ) , then the
   AST->HIR lowering . none of them blocks on undecidability --
   the memo cache + the cycle tag r the undecidability handling .

## THE PARSER STRUCTURE + THE FN SYNTAX + THE PIPELINES ( the dd910e1 ask )

evidence first : i WROTE in the lang ( a fn-syntax zoo + a pipeline/ADL
probe , both parsed clean , zero errors -- every example below is
verified against the real parser , the ASTs r the intended trees ) :

    fn();
    fn foo();
    fn foo(x);
    fn foo(x,y,z);
    fn foo(x)=x;
    fn foo(x) { x };
    fn foo(x) = { x };
    fn add(a:i32,b:i32):i32 = a+b;
    let f = fn(x) { x };
    let g = fn(x) x*2;
    fn outer [T] (v:T) : T { v };
    fn cap [|a,b|] (x) : i32 { a+b+x };
    fn rec(n:i32) : i32 = if(n<=1) 1 else n*rec(n-1);

    swap -> (x,y);
    let r = pipe |> map -> fn(x) -x |> filter -> fn(x) { x%3==0 };
    let s = print <| logs;
    let t = logs |> parse |> filter;

### the parser structure for the keywords -- VERDICT : GOOD , keep it

- the shape kept its promise : ONE virtual override per special
  keyword ( keyword_spec_t<kw_...> : ast_parse_exprstmt ) + the
  generated dispatch table ( get_keyword_spec_of over
  keyword.cipp ) -- adding a keyword = one template specialization ,
  zero core changes . the O(special-grammar) scaling HELD .
- the fixed positional child slots ( the AST_node_t() sentinels for
  the optional parts ) is the right call : the fn node has 9 stable
  slots ( id , qualifiers , ##[attrs] , [|captures|] , [generics] ,
  (params) , ret-type , contracts , body ) -- downstream ( the sema ,
  the AST->HIR lowering ) gets O(1) slot access instead of
  child-searching . the AST dump SHOWS the slots ( the none
  sentinels r visible + countable ) .
- the specs read in grammar order -- kw_fn literally walks the spec
  line : id? , qualifier loop , ## , [| , [ , ( , : ret , contracts ,
  =? body . the code documents the grammar in reading order .
- two nits ( taste-level , not defects ) : ( 1 ) the paren-open +
  check + error pattern repeats in if/while/do/for/match/switch -- a
  small parse-paren helper would dedupe 5 copies ; ( 2 ) match +
  switch r literal twins today -- fine , they r documented to
  diverge later .

### is the fn syntax pleasant to write -- VERDICT : YES + the honest
  texture

- PLEASANT : the expression bodies ( fn foo(x)=x; ) + the block
  bodies both work + the = { x } spelling is legal too ( three
  spellings , rust-level freedom ) . the return type sits BEFORE
  the body where the eye looks for it . the capture box [|a,b|] +
  the generic slot [T] BEFORE the params read clearly + stay
  visually distinct from the param parens . the anonymous fn ( no
  id ) gives lambdas without a separate lambda concept -- one
  grammar , the id slot is just none . the if-as-body recursion
  example parses into exactly the tree you would want .
- THE ONE FOOTGUN : -> alone is the ADL CALL while ->. + ->* r the
  deref-member accesses -- a c++ reader 's muscle memory types
  p->field + gets a CALL . sema would likely catch it , but this is
  THE precedence-confusion warning 's job : the -> after
  identifier-then-identifier is the exact shape to warn on ( your
  carbon-style warning machinery already has the seat :
  precedence_confusion_from_other_langs_impl_ is empty , waiting
  for exactly this ) .
- the generics reuse of [ : the c++ a<b,c>d parse HELL is
  structurally absent ( [ is not a comparable token ) -- the
  ambiguity moved to sema ( is T[9] a type ? ) which is your own
  stated design rule ( the parser stays out of it ) . the right
  trade for a tools-first language , the cost lands on diagnostics
  later .

### the pipelines + the -> ADL -- VERDICT : the design is sound , the
  ergonomics need ONE mnemonic

- a |> b = b WRAPS a ( b owns the outermost iterator , lazy , pull )
  : logs |> parse |> filter nests left , reads in pipeline order --
  natural . a <| b = a OWNS the loop ( eager , push , data needs
  for-each ) : print <| logs reads as for-each print -- also natural
  ONCE KNOWN .
- the honest rough edge : the EAGERNESS difference is invisible in
  the syntax ( both directions r pipes , only the docs say which is
  lazy ) -- a newcomer cannot tell |> is pull + <| is push from
  reading . the mitigation is a tutorial line ( data |> work vs
  work <| data : the arrow points AT the side that does the work )
  + a sema lint when a push-side gets an iterator-only interface or
  vice versa .
- f -> args as the ADL call : reads as f-takes-args , parses tighter
  than the pipelines ( exactly right for the pipe |> map -> fn(x)
  -x chain ) + the call has NO adl without the arrow ( your doc ) --
  adl is OPT-IN per call site , the correct conservatism vs c++
  where adl ambushes you . GOOD design .
- the verified tree : pipe |> map -> fn(x) -x |> filter ->
  fn(x) { x%3==0 } parses to the left-nested pipeline with the
  arrow-calls + the anonymous fns as their right operands + the
  fn 's 9 slots countable in the dump -- the parser understood the
  intent exactly .

## THE ERROR + WARNING REPORTING ( the f39c478 + 22f5e3a asks : do u
  like the error or warn reporting ? what about error recovery ? i
  didnt really impl any panic mode )

evidence : a diagnostics probe ( an unterminated string spanning
lines , an unclosed nested comment , mismatched opens ) -- the
rendering + the two fixes below r verified against it .

### what i LIKE ( the reporting )

- THE TWO-LEVEL UNDERLINE : ` ^ ` for the precise sub-span +
  ` - ` for the wider statement span ( ` ------^^^^^ ` ) -- that is
  rustc-grade , most student compilers never get here .
- the multi-line spans render as the source lines with the carets
  aligned on the RIGHT line + column ( the union window : 2 lines
  behind , 1 ahead -- the from_union line merging works ) .
- the error TEXT is the expected-vs-got shape with the e.g example
  ( " in 0o18 , 0o1 is expected to be separated from 8 , but the
  second one starts with a '8' " ) -- the reader learns the rule
  from the message itself .
- the phase split ( " N lexical errors " then " N parsing errors " )
  + the count footers -- clean phase attribution .
- the warnings r a first-class lane ( war.txt , the confusion
  machinery with the grand-parent/parent/child window union ) --
  only the seats r empty so far ( noted above : the -> footgun seat ) .

### the two bugs the probe caught ( FIXED this round )

1. UNMATCHED OPENS ERRORED TWICE : the leftover sweep iterated the
   per-kind arrays AND the working stack ( every open enters both )
   -- 4 errors for 2 tokens . FIXED : sweep the kind arrays only ,
   clear the stack separately ( verified : 4 lexical errors -> 4 ,
   one per open ) .
2. THE PHANTOM LINE : set_line_bounds_to set line_end =
   index+count ( an exclusive end ) while every other line_end use
   ( error ( ) , next_push ( ) , register_lines ( ) ) reads the
   INCLUSIVE last-line index -- the pair errors showed one source
   line too many . FIXED : index+count-1 ( verified : the phantom
   second line gone ) .
   + the message typos ( excpected / coresponding / skiped ) fixed .

### the WARN lane vs the ERROR lane

the separation is right ( file-separated lanes + the soft/warn
flags ) . two small upgrades when u want them : ( 1 ) a severity
tag inside the message or the err lane ( the IDE-facing consumer
will want error vs warning as DATA not file names ) ; ( 2 ) the
warning_confusion call sites r the parser 's operator-level ones --
the LEXER could warn too ( the run_scripted -like cases : the
consecutive separators , the ambiguous operators ) .

### ERROR RECOVERY ( the panic-mode question , 22f5e3a )

you r closer than you think -- the pieces exist :

- the LEXER already soft-recovers well : the unterminated string
  skips to the line end + continues , the unclosed comment skips
  to the near-match , skip ( ) / invalid ( ) consume-and-continue ,
  + the poison does not kill the token stream ( everything stays ,
  flagged ) -- verified : the parser produced a FULL ast for the
  poisoned file .
- the PARSER 's ` soft ` flag IS the panic knob ( error_impl : soft
  = continue , hard = token_pos = lex_tokens.size ( ) - 1 ) -- but
  the hard path currently jumps to EOF : one hard error kills
  every later diagnostic in the file . THAT is the missing panic
  mode , + the fix is the classic sync-point skip :
  on a hard error inside a statement : advance until the next ` ; `
  ( consume it ) or an unmatched closing at depth 0 ( leave it for
  the parent opener ) , then continue -- the building block u
  already have is the PAIRING ( every open/close carries
  corresponding ) : the sync walk uses the pairs so it never skips
  INTO a nested block .
- the CASCADE SUPPRESSION : the probe 's " statement did not end
  with an expected semi colon " on the poisoned comment span is
  noise from the first error -- the as_ambigous ( ) poisoning ALREADY
  tracks the damaged nodes : an error whose span intersects a
  previous error 's span ( or a poisoned node ) can be demoted to a
  note or dropped . the soft=true sites ( most of the parser 's
  errors ) r the right default .
- your KEEP-EVERYTHING design ( the tokens + nodes r never deleted ,
  only flagged ) is the better-than-panic shape : classic panic mode
  DISCARDS tokens ( the formatter + the IDE lose the file ) , yours
  keeps the stream + the errors as annotations -- keep that , add
  the sync-point skip on top , + recovery is done .

## THE SEMA DRAFT -- MOVED ( see REVIEW_DRAFT.md )

the draft ( the sema round + the builtin universe + the C backend +
the probes + the runner lanes ) is reviewed in REVIEW_DRAFT.md -- the
sharp separation you asked for : this file = your code + the fixes ,
that file = my drafts ( removable , the recipe in MANIFEST.md is
verified : the stripped tree builds green ) .

for the record , the two CONTEXT-PASS fixes this file cares about (
they r FIXES to your pass , not draft parts -- marked ` ////---//// fix `
in context.hpp + kept when the draft goes ) :

- **the let visitor** : the declared name now descends the INIT
  EXPRESSION ( let a = 1 -> the assign 's lhs ) -- the old visitor
  expected the bare name as child 0 but the parser gives it the whole
  init expr , so let decls NEVER registered . + the premature
  complete ( ) of the ENCLOSING scope removed ( a leftover from the
  let-owns-a-scope design : the freeze pushed every later
  registration past the sort , the equal-range lookup then missed
  the tail ) .
- **the fn visitor** : the id check is slot-based ( child 0 of the
  9-slot layout ; the none-sentinel = the anonymous fn = no decl +
  NO error storm -- the old scan-loop errored on EVERY
  non-identifier child ) + the param names r now DECLS of the fn
  scope ( the spec behavior the old pass was missing ) .
