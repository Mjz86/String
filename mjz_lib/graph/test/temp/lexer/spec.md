draft colony syntax specification:





--------------
meta syntax :

a token or sub token is noted as:
   `'token'`
   `'''` is `'` .
   `'"'` is `"` .
   `"""` is `"` .
   `"'"` is `'` .
   
a non-terminal is a name:
     `a-non-terminal`

*note:
a family is a set of tokens similar to each other,its like a non-terminal.


regex-like operators:
 `a?` means optional `a`
 `a*` means 0 or more matches of `a`
 `a+` means 1 or more matches of `a`
 `(a)` means `a`

hand wavey non-terminals , precedence or associativity ( defined later by family categories):
 tighter-expr for example is an expr that has tighter binding power.
 




---------------
lexical phase:

- folder:
a system construct that organizes information on disk , it has a name and a path.
`name extention?`

- file:
a system resource that stores information on disk , it has a name and a path and a size.

- root folder:
a system defined folder with a known path.


- relative root folder:
a user defined folder with a known path.

- folder  path:
  has the format  `(parent-folder-path '/' folder-name)|root-path|relative-root`

- file path:
  has the format  `folder-path '/' file-name`

 *note:
  that file/folder paths are normalized to use only '/'es on all platforms.




- lex byte:
a byte in a c colon file

- line:
a string of lex bytes terminated by the ascii `\n`( new line ) byte.


-  string literal:
 is either a typical string literal or a raw string literal.


- single-line-comment:
`'//' non-new-line-byte*  '\n'`
non-new-line-byte is a lex byte that is not '\n'.

- multi-line-comment:
nesting comments is supported  .
`'/*' lex-byte* multi-line-comment? lex-byte*  '*/' `,
A nesting-supporting grammar is not regular, its useful however so it stays.

- raw-comment:
`'/#' 'TERMINATOR'? '('   lex-byte* ')' 'TERMINATOR'? '#/'`,
note that TERMINATOR on both sides must be identical, and max of 32 lex bytes.

- sub-literal:
 the content is a byte that is not `"` or `\n` or `'`,
 if a lex byte is `\` then it starts an escape sequence(similar to C++) and that sequence must be valid.
Simple escape sequences
`\'`	single quote	byte 0x27 in ASCII encoding
`\"`	double quote	byte 0x22 in ASCII encoding
`\?`	question mark	byte 0x3f in ASCII encoding
`\\`	backslash	byte 0x5c in ASCII encoding
`\a`	audible bell	byte 0x07 in ASCII encoding
`\b`	backspace	byte 0x08 in ASCII encoding
`\f`	form feed - new page	byte 0x0c in ASCII encoding
`\n`	line feed - new line	byte 0x0a in ASCII encoding
`\r`	carriage return	byte 0x0d in ASCII encoding
`\t`	horizontal tab	byte 0x09 in ASCII encoding
`\v`	vertical tab	byte 0x0b in ASCII encoding
Numeric escape sequences
`\nnn`	arbitrary octal value	code unit nnn (1 to 3 octal digits)
Universal character names
`\unnnn`	arbitrary Unicode value;
may result in several code units	code point U+nnnn (4 hexadecimal digits) 
`\Unnnnnnnn`	code point U+nnnnnnnn (8 hexadecimal digits)





- typical string literal:
 formatted like one of the bellow , it must begin and end in a single line.
 `"'"  sub-literal +  "'"` its a character literal.
 `'"' sub-literal * '"' ` is  a string literal.

- raw string literal:
`'R"' 'TERMINATOR'? '(' lex-byte* ')' 'TERMINATOR'? '"' `,
note that TERMINATOR on both sides must be identical, and max of 32 lex bytes.




- ascii based lex byte grouping: 
 for convenience i give a C++ expression the byte (`char c`) and it satisfies if its true.

 1. valid:
   `(' ' < c && c <= '~' && !(c == 96 || c == '\'' || c == '\"')) || 127 < uint8-t(c)`.
 
 2. numeral:
 `'0' <= c && c <= '9'`.

 3. math-like:
 if c was any of `!#$%&()*+,-./:;<=>?@[\\]^{|}~`.

 4. quote-like:
 `x == '\'' || x == '\"'`/

 5. space-like:
  `x == ' ' || x == '\n' || x == '\t' || x == '\r' || x == '\a' || x == '\b' || x == '\f' || x == '\v'`.
 
 7. identifier-byte-like:
  valid and not math-like and not quote-like and not space-like and not numeral.




- space-seq:
 `space-like+`

- non-space-none-math-like:
  `identifier-byte-like|numeral`

- non-space-like:
  `(non-space-math-like|math-like)`

- math-like-seq:
 `math-like+`

- non-space-seq:
  `non-space-like+`
  

- FUNC-numeric-lit-(T):
 `T (("'"|'.')?  T)*`
 note: floating tokens must have the first section match this format .
 note: consecutive separators are illegal .



- unresolved-numeric-lit-pack:
`numeral  FUNC-numeric-lit-(non-space-none-math-like) ?`.


- unresolved-numeric-lit:
a section from a unresolved-numeric-lit-pack

- identifier :
 has grammar of ‍‍‍`identifier-byte-like non-space-none-math-like*` but  is not a keyword.
 note: it must be valid UTF8
 
 - explanation:
 first we identify all string literals and comments and form string-lit tokens and deleting comments, remove all space-seq-es,
 afterwards categorize any non comment ,non space non string litteral  into either of the three `keyword-family|unresolved-numeric-lit|identifier`( see if exactly matches any keyword, if it starts with numeric). 
  

  ---- additional section between  laxer and parser ----

- escape  (happens first):
the escape lex byte( back slash ) `'\\'` or ascii 92, before a literal,identifier or keyword converts it to an identifier, if it was a string literal the content of it (after processing escape sequences etc.) would turn into an identifier, this however is an unsafe action.
example : ` let \1m = 5; let \if = 5;  print(\1m + \if); `


-  numeric resolving:
  this happens after escapeing,
  numeric resolving
 any non-escaped unresolved-numeric-lit wiil be categorized  ,
 unresolved-numeric-lit is converted to `numeric-lit identifier?` (e.g `10ms` will split to `10`and`ms`, `1e7` will split to `1` and `e7` ),
  numeric-lit-pack is `zero-numeric-lit|bin-numeric-lit|dec-numeric-lit|oct-numeric-lit| hex-numeric-lit`.
  note that a number captured by this format has to be at most 1024 bits ,
  if its unresolved then semantic analysis needs to know to resolve it
  (e.g in floating point `170.8e8` the `8e8` needs further evaluation after applying binary operator dot , or `170.8p8ms` ect , by a semantic analysis phase for correcting `litcnt-token`and `dot-token`  ) ,
   hex-numeric-ch is ` (numeral|'A'|'B'|'C'|'D'|'E'|'F'|'a'|'b'|'c'|'d'|'e'|'f')`,
   oct-numeric-ch is `('0'|'1'|'2'|'3'|'4'|'5'|'6'|'7')`,
  bin-numeric-ch is `('0'|'1')`,
  hex-numeric-lit  is `0 ('X'|'x')  FUNC-numeric-lit-(hex-numeric-ch)  `,
  oct-numeric-lit  is `0 ('O'|'o')  FUNC-numeric-lit-(oct-numeric-ch)`,
  dec-numeric-lit  is `(0 ('D'|'d'))? FUNC-numeric-lit-(numeral) ` (note that a 0 prefix followed by `("'"|'.')? 0` is not allowed for correctness ),
  bin-numeric-lit  is `0 ('B'|'b') FUNC-numeric-lit-(bin-numeric-ch) `,
  zero-numeric-lit is `'0'`,
  note that the dot operator can be used for floating points.
  note that `"'"?` is a separator and is treated as if it was not there.
  note that numeric-lit-pack is broken down to numeric-lit-es and '.'es by using dots as seperaors.

  


-  literal operator/combining :
  this happens after numeric resolving,
  ` literal space-seq? ATOM ` is replaced by `literal litcnt-token ATOM `.
  ATOM is `literal|identifier`,
  this is to enable c style string literal and literal operators.
  (e.g `"A""B"` being same as `"AB"` , `"AB"_regex.matches(arg) `(useful for compile time regex compiling ), ` 1 ms < 1ns ` )
  this is also ok because without this rule the thing being replaced is a syntax error in ALL cases.
  note that `litcnt-token` is a binary-left-associative implicit-only operator within  the highest binding power family
  ( e.g  `+"A*B"_eval.inside(ctx)`  must be same as `+(("A*B"_eval).inside(ctx))` ).
 ` numeral  '.'  numeral ` is replaced with ` numeral 'litdot-token' numeral `
 'litdot-token' is very similar to `litcnt-token` , this is for supporting floating point numbers and other stuff (e.g `128.5.36.4ip` being an ip address, a niche side effect).
 afterwards    ` numeral ((('e'|'E'|'p'|'P') ('+'|'-') numeral)|SPECIAL-identifier)  `
 where `SPECIAL-identifier` is `('e'|'E'|'p'|'P') numeral`
 will turn into `numeral 'litexp-token' expo-numeral`,
 note :
  to support many  different IEEE and non-IEEE floats, theres no initial limit on whole-numeral and  fraction-numeral, however expo-numeral must not exceed 1024 bits .


- implicit semi colons (ASD or automatic semicolon duplication) :
 a ` ';' space-seq? closing-family space-seq? TOKEN ` sequence is converted to ` ';' closing-family ';' TOKEN ` ,
 this is   semi colon duplication  and is  different from semi colon insertion in JS because it rejects any imperfect candidate.
 if TOKEN has prefix handler but has no postfix or infix handlers,
 note that in all cases this rule allows ( implicit duplication) the expression was just a syntax error in ALL cases ,  there's no  expression created by things inside the OPENING to boil up because of the semi colon,  a prefix/infix acting on void would be ridiculous , and TOKEN has no way to bind to its previous expression so its just an error, semi colons at the end of an if block for example are annoying so this is a good enough and correct mechanism. 

 A MISSING SEMI COLON IS AN ERROR,
 btw an implicit semi colon can be discarded if we are certain it was not intended,
 otherwise that might also trigger an error , however the source of any non-empty implicit token is an explicit token , in this case the  `closing-family` token,
 its important to consider that  this lang (after processing comments and string literals) is not at all new line or indent dependent ( unless counting error massages ), and 
 all `space-like+`es can be collapsed into a single `space-like` and are completely deleted before parsing .

* note: 
 this works because this is an expression heavy lang, everything is either an expression or a statement ( kinda like rust).


- ellipsis :
  the ellipsis is a special laxer token that morphs just before parsing ( there is no space-like token to worry about ),
  the literal operator/combining and escape passes happen before this( to ensure an ellipsis is not considered combinable),
  ATOM is `literal|identifier|escaped-name-family`,
 a `  ATOM '...' ATOM ` sequence is converted to ` ATOM meli-token  ATOM` ,
 a ` '...' ATOM ` sequence is converted to ` leli-token ATOM ` ,
 a `  ATOM '...' ` sequence is converted to ` ATOM reli-token ` ,
 and after these two all ellipsis tokens join the litterals family ,
 meli-token, leli-token and  reli-token are binary, prefix and postfix operators, similar to `litcnt-token`, however  meli-token binds tighter than others,
 they bind very very tightly(tighter than member access even). 


*note:
i found it hard to make a context-free Pratt parser that can handle an operator being infix prefix and binary in one part and even an ATOM in another, i looked at the [CPP pram pack](https://en.cppreference.com/w/cpp/language/parameter_pack) and saw a pattern, `...args` is  declaration of arg,
`args...[0]` is indexing , if we tweak it a bit to for example be `sizeof(args...)` and require some things( like comma for a simple comma  separated expansion) `log(args,...)`  `set_sum(args+...)`
 separated , we see that these are 3 simple categories `...args`( the pack declaration ) , `args...`(the unexpanded pack ,e.g used in `args...[0]` ) , and the pack expantion twins of `...`&`args`( `args` being the pack name  ) , and  `...(call(arg))` for doing somethings to it,
 this also interestingly enables `let (|a,c,...,b|)=tupl`(unnamed half expansion)  and `let (|a,c,...rest,b|)=tupl`(named half expansion)  , this allows us to parse to a tree with context free Pratt parse, and care later about the meaning in the semantic analysis.
 also , `argsargs...args`( meli) may be useful for multi dimentional expantion,
  meli also binds tighter than reli and leli.

 
any leftover ... will become a literal to be used in pattern matching and expanding.

*note on meli: 
 i say `argsarg...args` i mean  `argsargs` is a pack of packs , so a function declaring via an `...argsargs...args` parameter expects many unexpanded packs as parameters  like we give it `f(args1...,args2...)`. 

- open paring:
 because open and close tokens in colony are symmetric (use `A[T]` instead of `A<T>`) , any opening can be paired with its closing,this is done via a stack-like structure , any missing pair is an error , having this property helps in formatting,
 openings and closing are paired pre parse. 


families & binding Power:
each token owns a 64-bit family mask.
bit i corresponds to the i-th family .

The binding power of a token is the unsigned integer value of this mask, with some slight modification accounting for (pre/post/in)fix families , and assosiativity.
when comparing two operators, the operator with the numerically larger family mask binds tighter.
it is equivalent to, family membership vectors are
compared lexicographically from the highest
significance family toward the lowest.

binding power comparison:
compare family categories from highest-priority family to lowest-priority family.
the first category where the operators differ determines the tighter operator.
associativity families are applied afterwards to determine left/right binding behavior.


 ----------------------- pratt parser --------------------------

 each operator has a set of families, the ones that we care about now are listed below.
 the families include ( the order is least important to most important ):
 - `binary_right_associative`:
 these tokens can act as binary operators , making right associative tree.
- `binary_left_associative`:
 these tokens can act as binary operators , making left associative tree.
- `prefix`:
 these tokens can act as unary prefix  .
- `postfix`:
 these tokens can act as unary postfix.
- `exprstmt`:
 these tokens can act as unary prefix to an optional expression,
 however if it is a special token `fn` it can call to an special grammar function of that token.
- assignment:
 represent assignment,  for example `=` or `+=` and similar tokens. 
- logical:
logical operators with short circuit behavior , like `||`.
- equality:
 equality operators `!=`  and `==` .
- comparison:
 equality operators like `<=`,`<`,`<=>`, ect.
- pipeline:
 the right and left pipeline operators `<|` `|>`.
- bitwise:
bitwise operators like `|` `&=` .
- range:
rust like range operators `..` `..=`.
- shift:
shift operators like `>>=` and `<< `.
- additive:
add like operators like `+` and `-=`.
- multiplicative:
multiply like operators , like `%` `*=`. 
- `low_(pre/post)fix`:
 conditional family if op is used as pre or postfix, to raise its binding power .
- exponentiation:
exponentiation operators `**` and `**=`
- `non_assignment`:
operators that are not assignment and are generally used ,whom are assumed to bind tighter that assignment.
- `high_(pre/post)fix`:
 conditional family if op is used as pre or postfix, to raise its binding power .
 - `macro`: 
 operators like `$`
 - opening:
 opening operators  `(` `[` `[|` `(|` `[:` `(:` `{`.
 - access:
  access operators like  `.` or `->.`.
 - scope:
  scope operators like  `::`.
 - escaped:
 operators that are implicit and bind tighter than others belong to this family , like middle ellipsis. 





- statement:
` expr ';' ` is a statement.


 * note: 
 if op was an opening then it reseets the binding power inside but will consume the closing it was paired with,
 a `child-expr` must be held together with higher or the same binding power as its parent expr.

- expression:
is it ``` atom-expression  | prefix-child-expression  | binary-child-expression  | postfix-child-expression ```


-  open-close-content:
`statement* child-expr?`.

- atom-expression:
`identifier | literal`

- prefix-expression:
`  ( prefix-op child-expr )  | ( prefix-open open-close-content paired-close ) | (exprstmt-op exprstmt-ops-grammar )   `.

- postfix-expression:
` child-expr postfix-op `.

- binary-expression:
`( child-expr binary-op  child-expr )  | ( child-expr binary-open open-close-content paired-close  )`.




- `exprstmt` ( non special grammar):
 `exprstmt-op expression?`,
 note that binding power of this prefix to its operand kind is very low.


 - some special  `exprstmt`s :


 `"for" "("open-close-content ")"  tighter-expr`.

 `"do"  tighter-expr "while" "(" open-close-content ")"`.

 ` "while" "(" open-close-content ")"  tighter-expr`.
 
 ` ("match"|"switch")  "("open-close-content ")"  "{" open-close-content "}" `. 
 

` "if" "(" open-close-content ")" tighter-expr ("else" tighter-expr)?`.

`'fn'  'id'?   qualify-spec?   ( '[|' open-close-content '|]' )? ( '[' open-close-content ']' )? ( '(' open-close-content ')' ) ((':'|'=:') // very-tight-expr)? contract-spec? ('='? ( ( '{' open-close-content '}' ) | tighter-expr ))?`


 * note :
 there will be many more special cases , however for an MVP parser of colony this can do, other keywords can be added later easily.
 `contract-spec?` and `qualify-spec?`  currently match nothing , they are for later versions of compiler.
 





in my lang everything is an expression ,or a statement which is an expresstion terminated by semicolon , a block (open close pair ) can contain statements and opetionally an expression at the end , even types are expressions , there are also atoms which are litterals , keywords,symbols and operators.

in my parser other than 5 special keywords `fn if while do for` (for now) all other operators are dispatched generically , throgh one of parse prefix , parse infix , parse postfix , parse exprstmt and parse open , tho there are many intractions to determine fixitiy , thats generally a detail.


its a scaling thing , the lexer and parser i aim to scale with O(special-grammer) , but sema i maybe cant do that , maybe i can , ill try tho , however my sema is turing complete and it will eventually be as powerful as c++ sema , however i dont want my parser to get close to anthing near sema , it must be O(n) , there must be a tree in bounded time , i dont want tooling that just wants to format text  to depend on semantic undecidability .
the moment even a slight semantic thing leaks into parsing i call that a no , so a type? what is a type , is `struct { a+b};` a valid type?  is `T[9]` a type? an index? anything 
? i dont care , maybe ill even make it so that a template implicitly creates `fn \"[]"( b: i32 ,...a :constexpr type)`  ( like `operator[]` in c++ )

for the thing i require , sema MUST be turing complete and more powerful than c++ , i just dont want my parser , which is vastly more used for tooling eventually (e.g clang format needs to have clang sema , but my parser doesnt need sema) ,

(note: escaping is only allows in the superset unsafe c colon lang , and is forbidden in the simple express colon lang) 


(IMPORTANT NOTE: THE mcc.md SPEC I SHOW HAS A PREVIOUS VERSION OF SYNTAX BUT ALMOST EVERYTHING IN IT CAN BE DONE IN THE NEW VERSION ONCE ADDED )


 spaces  may be neede for x.9.9 to x.9 .9 , however x.7 itself starts with x , so it cannot match the unresolved numeral lit and is forbidden to litdot , also it is DUPLICATION , in the name , do you see any ; in cleanup ? somthing like cleanup(;) ????  , also you write `pack...member`  that is by definition a middle ellipsis , if u wanted to expand pack you would do somthing like `((pack.member),...)`  also ` fn hi(a+b);` is probably a sema error but its valid syntax .






--------------------- SEMA AXIOM ------------------
for each external or internal dependency D in phase Q of a node N in phase P , the D not depend on N , or if it does , the phase Q must be lower than P, otherwise the program is ill-formed.


note: file read makes a dependency of that file , file write makes the file the dependant 




 ---------------------- incomplete! semantic spec  fragments----------------

 i thoght of 5 fundemental constructs to boil the lang down into :

scope ( scope hiherarchy )
decl ( declaration and names of values)
value( some expression, const exprs, results, lookups of decls ect)
call and goto (control flow, and execution )


well somthing like :
pudo code


func(){//goto hi=9

hi =9;// goto while
 while(hi){// goto hi-- or ret 0 
 hi --; // goto print
print("hi");// goto while
}

ret 0;// goto PLACEHOLDER(return of func)


}





 
 if everything is an expressions , and
types are expressions , then why not have types be just normal entities ...
in a staticaly typed system lang , like if std::vector is just an expression
with an `operator[]` that returns an instance of a new expression that is the
template instance
 
 the graph itself MUST BE thread agnostic ,the defuse micro tick  isnt
 multhithreadable and is where  events can flush , if we do this no mutex or
 atomic is needed in events , just a flush cache and some way to ensure
 consistensy ( like reletive offsets  , becuse inside the event we dont know the
 how much other flushes increment HIR ids).

 fix this to be able to do that,

 events are batched togheter , for examples in batches of 256 events ,
 each batch has its own runner and local sema flush buffer,
 all can view the global sema but cant write to it,
 in the defuse phase each batch is flushed into the global sema.
 beacuse we only add nodes to sema it is just a relativly easy vector to vector
 bulk move back. each batch has its own thread and has the local buffer
 preallocated ( the previous tick's batches are reused ) and after a batch is
 defused it just waits for the next hoast events to use its now empty local sema
 buffers



 also cuz of node modification ( there are however no conflicts ) i also need a
 diff resolver for modified nodes. theres no cuncurency problem , by definition
 my dependency graph runs independant nodes only in parrallell ,  so by
 definition mutation is ok and in my view that.





 phases planned :
 consteval,metaval,`meta_expantion`,
 exists( no , yes( the set of reachable from subscope) , wait(blocked by
 barrier) ) , name lookup ( overload set lookup),  overload resolution and ADL  , declared (overload vs non overload
 , adl vs non adl),  double entry bookkeeping (
 qualifiers , borrow checking ) , code gen , constexpr evaluation (optional),
 optimization (optional)




## scope DAG:

  a scope in colony consists of 5 parts:

  1. origin node:
   any scope has an origin node/token, if involved in diagnosis , the origin is the place that the scope starts.

  2. parent scopes:
  any scope has an array of its parents, this forms the edges of the directed graph.

  3. representative:
  any scope S has a representative R, if R is same as S then this scope is called the representative root scope S,
  otherwise S is a virtuous parent of R, meaning a path exists in direction of child to parent , from R to S.
  also all nodes inside any path from R to S are also represented by R,
  that is , if we make a subset of the scope graph with the inclusion criteria of having the representative be R,
  that graph forms a single weakly connected component.
  if the representative root gets assigned a new representative other than itself , it will no longer be the root representative,
  and it will have the representative of the new representative as its representative.
  in simple terms , representatives preform path compression, and form a disjoint set union,
  without ranking, because the representative is not just preferred to be some node ,
  it is required to be the most-child node, specifically, R is the last node to be evaluated from all the weakly connected component of R.



  4. declarations and overloads:
  a scope S consists of a set of declarations/overloads it contains and the name they correspond to. 
  when calculating the BFS distance of a name being looked up, there are 2 distance factors,
  given a BFS path containing scopes As `[A1,A2,...]`,
  the set of representatives of that path Bs `[B1,B2,...]`( i mean if we do [A0.representative,...] and deduplicate  ),  
  the  representation distance is the count of `Bs`,
  and the search distance is the count of `As`,
  name lookup algorithms use these to assess for ambiguous cases on ties,
  and picking the winner, especially on non-ADL lookups.
  lexicographically compare of   (representation distance,search distance ).
  if representation distance was equal  but representatives differed ,
  or if both was equal,
  then picking between those two is ambiguous.
  
   

  5. path filters and modifiers:
  each parent of a scope,  and names inside it can be tagged with filter modifiers.

   - `delete/private/protected/public`:
    -`delete`:
    tombstone name entry.
    -`private`:
    only this types scope can access it.
    -`protected`:
    only this type and its child types can access it.
    -`public`:
    anyone can access it.

   - `implicit/explicit`:
   this name was explicitly declared or implicitly.

   -`no_shadow/must_shadow/lookup/check`:
    - `lookup`:
     looks up a name and wants definitive results.
    - `check`:
     looks up a name and wants to check results.
    - `must_shadow`:
    this name must be lookup-able from this scope , excluding this scopes content.
    - `no_shadow`:
    this name must not be lookup-able from this scope , excluding this scopes content.

   -`ununique/unique_local/unique_child/unique_local_child`:
    - `ununique`:
    typical.
    - `unique_child`:
     means this name must NOT have a shadow in any virtuous child otherwise the program is ill-formed.
    - `unique_local`:
     means this name must NOT have a shadow in any same representative node otherwise the program is ill-formed.
    - `unique_local_child`:
     means this name must NOT have a shadow in any virtuous child same representative node otherwise the program is ill-formed.

   - `export`:
   this name was exported so other modules can see it. 
  

  - naming, namespaces,identity: 
   for a set of scopes Ss with the same identity,
   the DSU of Ss will merge into a single representative scope.
   
   `using`,`[:meta:]`,`import`,`namespace` expressions for example act as signals for merge of scopes,
   for example `namespace O =: {   };` does two things , first set the previous representative of O as its parent, then set its own representative as the next representative of O.

   (e.g: he namespace ::A::B::C scope in each opening has a representative , by unifying all representatives the ::A::B::C scope becomes unified as a single namespace.
   e.g: during import , if two identical identities with different representatives are identified,
   a new scope gets created with them as the parent as the representative, also recursively does this for all inner identities.)

   * note:
    i still dont have these keywords supported but its planned.
    also class multiple inheritance  are done via  multiple parents once supported.

  - representation , suspension and lookup:
    before name lookup gets involved , all scopes lack any identity and are yet not merged,
    this helps in making the context sensitive post-parser in ensuring that it will halt in polynomial time complexity.    
    however, representatives are still a powerful tool,
    for example lets say we have  ` namespace  A =: {   using namespace B;  fn l( v : h );  [:c:]; };   print(A::d);  ` .
    there is no `d` in sight, `d` might be in the `c` expansion or in `namespace B`,
    similarly, `h` might be in `B`, but we don't want to look in the expansion of `c`,
    because while name lookup can look forward in the scope or backward, it cannot look past the barriers of meta expantion.
    generally,  each time we introduce  a lookup altering primitive such as using , import ect ,
    the scope we thought of splits,  for example   in
    ```
    namespace A =: { 
      /* scope S1 that cant see inside B,  has parent of previous  As and the scope above here */


      fn f1() { g1() };

      fn g1(); 

      using namespace  B; 
       /* the second scope S2 , its parent is S1 and B , S2 is now the representative of S1 and S2 and all As*/ 
      fn f2();  
    };
    ``` 
    
    you might think theres a single scope , but no , there's 2 suspension points.
    generally  forward declarations are only necessary if theres a suspension point that splits our visibility, 
    if code was in f1 to call f2 , it wouldn't be able to see it,
    however it would be able to see g1 even  tho g1 is after f1,
    the reason is that the implicit barrier created by using prevents further access,
    this is because the using B will lookup for B in S1 ,  if the barrier  was not there the lookup of B  would depend on what the namespace B has , which is  an an obvious cycle in the simplest of cases.    
    any non root scope is a suspension point, the root representative is the final suspension point. 
 
    for a section to be fully resolved all its dependancies must be resolved ,
    a scope is fully resolved if all barriers are resolved,
    for a growing graph of dependancies, no cycle must exist.

    ```
      blah some_scope {
        // initial suspend , scope has the 'a' declaration , its lookup barrier are
      its parent scopes let a;



        // lookup of log into  the current suspend point ( at this moment its initial
      suspend ). log(a);

        // any meta expantion construct creates a lookup barrier for the innser scope
        [:expr:];
        // the new suspention point has lookup barrier of the result of [:expr:] , if
      expantion itself has multiple suspentions the scope representing it will
      reflect that , this also can be a using namespace or similar constructs

        let b;
        };
        

        // lookup of print into some_scope is blocked until the final suspend of some_scope 
        some_scope::print(a);
        //
    ```


    also an example to illustrate the contained nature

    ```
        
      namespace A =: {
      /* scope S1 that cant see inside B,  has parent of previous  As and the scope above here */
      //S1 now the representative of and all As 
       
      fn a(){
        // we lookup D, find it , then  we lookup hi inside D
        // im unsure of how this will exactly playout , but i think its possible:
        // token O(N) lexer -> array (mostly regular)
        // AST O(N) parser -> tree   (mostly context free)
        // nameless scopes post-parser O(P(N)) -> simple scope connections and placeholders for lookups,and for putting decls, but no resolotion ( context sensitive ).
        // the scheduler -> the rest, starting with name lookup ( recursively enumarable ).
        // i assume becuse at that point D was given to A we can look it up.
        // i assume becuse D is lookup-able then its tied to S4, so we can lookup inside S4 to get hi.

        D::hi();
        b()
      };

      namespace B =: {
         
        /* the second scope S2 , its parent is S1 and  has parent of previous A::Bs */
      
 
      using namespace  C;
      
        /* the second scope S3 , its parent is S2 and C , S3 is now the representative of S2 and S3 and all A::Bs*/
       
      };
      
      // still S1 
      fn b();


    
      namespace D =:{
        /* the second scope S4 , its parent is S1 and  has parent of previous A::Ds, S4 is now the representative of all A::Ds */ 
      fn hi();
      }; 
      // still S1

      };
    ```

    scope reopenings are very similar to barriers.
    ```

      namespace A=:{
              /* scope S1 that cant see inside S2,  has parent of previous  As and the scope above here */ 
       fn a(){
      // no , S1 has no visibility into S2
                  //b(); error
         };
      };

      namespace A =:{
              /* scope S2 that ,  has parent of previous  As (i.e S1) and the scope above here, S2 is  now the representative of all As */ 
        fn b(){
            //  S2 has  visibility into S1
                  a()
         };
      };

    ```

 
 
 

    
  - dependencies, order :
  in the context of name lookup , a parent P of a scope S is a dependency of S, 
  the scope graph is a directed acyclic graph , so by the power of the scheduler, it can be resolved in a partial order.
  for namespaces, they form a tree of identity,
  however they are the child of both the parent namespace , and the using's they use, and the meta's they expand. 


  - representative sanity warning/error:
   after representative gets evaluated , there can be an option to search the same representative WCC,
   for all names inside the representative WCC , if a name lookup referred  to one of them,
   the lookup result must reside inside the WCC ( this nasty one should be an error in a non checking context ),
   if the lookup was not found , if it was inside a check of existence, the check should get warned,
   if it was required to exist , the error should point at the candidates as meta data for failure.  
   also , if we want to make this more general:

   after no new scope gets created , we make a graph of meta nodes , each meta node representing the nodes with the same representative,
   if there exists an strongly connected meta component with more than one meta node , the program is ill-formed,
   for any lookup L, with result LR, originating from meta node M,
   with the BFS search of L starting from M giving result MR,
   if LR and MR differ, the program is ill-formed if LR must be a definitive result,or if its only a check for LR, 
   a warning may be diagnosed.
   



  - the DSU WCC ODR:
  given a weakly connected directed acyclic graph of nodes with the same representatives,
  with set of declarations in them Ds,
  for a non overloadable name only one definition exists across the WCC,
  for an overloadable name the overloads become the overload set,
  searching a non overloadable name in a WCC from the representative must only find one definition.
  also, searching the WCC from root representative via a BFS will visit all the WCC.


  - shadowing barriers:
   while im not still sure m this can be done:
   given a name we want to shadow:
      ```
      // make an optional
      // were in scope S1
      let obj := opt_factory();
      if(!obj) return;
      // doing this make a scope S2, with S1 as parent , S2 is the representirive of S1.
      opt =:= *obj;
      // the  '=:= *obj' is inside S1, lookup will give the factory result.
      // the  'opt =:=;' part is inside S2 , declaring a new variable.
      // the '=:=' is the place the barrier is.
      ```
 
     * if i do this i can make:      
      - '=:='(also deduce type) and '=:' mean that the previous var with this name can be shadowed:
         construct a new scope with the new declaration.       
      - ':='(also deduce type) and '='  mean that the previous var with this name cant be shadowed:
      
  
    

    

  - pudo code:
         sorted hashes `non_adl_lookup_names`, can contain duplicates, though the result of them is
         identical
         who requested the lookup is `non_adl_lookup_origins`, 
         adl lookups are not here becuse we cant do them in bulk

         which scope did we find is the `non_adl_lookup_result_scope` and what distance `non_adl_lookup_distance` , uintlen_t(-1) if not found, uintlen_t(-2) if ambigous ,
         when the lookup is inspected for visibility , that is another validation phase that cant be done in bulk

          in topological order we propagate these results
         the found/explicit not found  in parent case is just reusing the parent's result,
         if the entry wasnt in the table we BFS search the parent,
         this way the cost is less than not caching, without needing to cache evetything from our parents. 
          bulk search is also just merge-sort-style (deduplicated)  


         becuse of the way scopes are defined , we only sort it once ,
         and any future lookup ADL is just O(sum log(M_V)) to find all the canidates, 
         also any non-ADL lookup:
         O(1) amorrtized if found/explicit not found:
         we have N lookups and M things resolved from parents, searching them is O(min(NlogM,N+M)) ( megering the parent also accounts for the distances), and each of them is O((M+N)/N) if the lookup was found there which is baysically O(1).
         O( sum log(M_V) ) worse case if not found 
        




         why is  O(min(NlogM,N+M)) or O(Nlog(M/N+1)):
         for explanation , 
         let search target array  be T,
         and search  be S,
         binary search S.back() on  T , result iter is TB,
         binary search S.front() on  T,  result iter is TF,
         resolve S.back and S.front,
         remove back and front from S,
         shrink T to the range TF to TB,
         repeat.




      ```cpp
      
        struct scope_node_t {
        enum class visibility_tag_e : uint8_t {
          // 2 bits class visibility
          deleted_v = 0b00 << 0,
          private_v = 0b01 << 0,
          protected_v =0b10 << 0,
          public_v = 0b11 << 0,
          // export vs internal 1 bit
          export_v = 1 << 2,
          // compiler only 1 bit
          implicit_v = 1 << 3,
          // shadowing 2 bits 
          // name must not exist in the parents.
          no_shadow_v= 0b00 << 4,
          // check name
          check_v = 0b01 << 4,
          // just lookup.
          lookup_v = 0b10 << 4,
          // name must exist in the parents.
          must_shadow_v= 0b11 << 4,
          // 2 bit 
          ununique_v= 0b00 << 6,
          unique_local_v= 0b01 << 6,
          unique_child_v= 0b10 << 6,
          unique_local_child_v= 0b11 << 6,
        };

        using tagged_uintlen_t = uintlen_t;

        // the 8 high bits are used as
        std::vector<tagged_uintlen_t> parents_scope{};
        //. CSR  overload set.
        std::vector<tagged_uintlen_t> overload_sets{};
        std::vector<uintlen_t> overload_index{};
        // sorted hashes
        std::vector<uinthash_t> overload_names{};
        uintlen_t representative_scope{}; 
        tagged_uintlen_t origin{};
      
        std::vector<uinthash_t> non_adl_lookup_names{};
        std::vector<uintlen_t> non_adl_lookup_origins{};
        std::vector<uintlen_t> non_adl_lookup_result_scope{};
        std::vector<tuple_t<uintlen_t,uintlen_t>> non_adl_lookup_distance{};


      }; 

      ```


  
         

