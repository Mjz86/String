

------------------------- semantic analysis ------------------------------


 SEMA is undecidable , same with name lookup, type resolution ,   an expression (assuming its a meta object or similar) can be dereflected(expanded) to another expression  , and an expression can be reflected into a meta , ect .


 TODO: write a draft for other sections.



### current name lookup implementation plan (unimplemented)


- overloading:
a non shadowed  name set is either specified "overloadable" in every  definition or has only one definition for any given binary,
only functions can be overloaded, operators are always implicitly overloaded.


- shadowing:
shadowing can only happen when using "=:",
when using ":" no shadowing is allowed ( the name must be unique , that is , scope not having such name when we do a lookup, otherwise it must be an overloaded name , if not the program is ill-formed),
shadowing an old named entity using a new one makes  unqualified lookup only consider the new entity.

- deleting:
 using both "=: delete;" will shadow that name and make lookup of it fail. 

- unqualified name lookup:
for a given scope S that uses names from tables( e.g via `using`  or inheritance ), and is in outer scope Outer  all names  that are looked up in S must only get one definition or an  overload set of definitions meaning that names looked up who are reachable from S and tables don't conflict , if a name is shadowed by a new entity then from that point to the end of S the new entity is only considered when working with that name.

in a given scope using ":" will make the name visible to all the scope(unless shadowed afterwards),
however if "=:"  is used before the lookup then the last "=:" before the lookup is the one that is visible.

//example:
// v is visible in all the scope
 `let v:*void = &v;`    
//error: "u is not defined until the evaluation of =: at ... in line ... "
// `let u=:*void = &u;`
// ok v is shadowed after its pointer is taken
`let v=:*void = &v;    `

`let a:i16 = -1;` 
// := is deducing a type
`let b:= a; `
{
  
    
  assert(a==-1);
  assert(a==-1);
    let a=:i32 = 0;
    {
  assert(a==0);
    };
    // =:= is just like =: and := combined
    // a+1 is evaluated before =:= so a it refers to is 0
     let a=:= a+1;
  assert(a==1);
     let a=:i8 = 2;
    {
  assert(a==2);
    };
 
    // let a:i32 = 3; error unintended shadow : a at line ... shadows a at line ... 
    // but does not use the shadow capable '=:' 

};




- qualified name lookup:
when looking in a scope S,that uses names from tables, and is in outer scope Outer, Outer is ignoed,
and the search is only from S and tables, in a similar way to unqualified name lookup.
  



  * reason for this name lookup strategy:
   1. less shadowing errors:
    you can't accedentaly combine  type A and name A and namespace A to make unreadable code.

   2. clarity:
   an overloadable function should not be the common case to avoid confusion,
   using multiple functions with the same name is very unintuitive ( e.g in c++ `std::move` is both a range algo and an r-value casting function ) and can lead to awful errors. 
   
   3. efficiency:
   if names are easy for humans they are easy for compilers too,
   lets say we have  a scope ( assuming all definitions in the scope are known ) that uses  name `a` multiple times and `a` is not `=:`ed,
   if the first lookup told us "`a` is not overloaded" then the second lookup of a is equvivlent to the first,
   if `a` is "=:"ed we  dont need to look at other scopes at all,
   the overhead of overload resolution and name lookup decreases.


   

   
 -unqualified name lookup and one definition rule checking , query based compiler style:
 given an unqualified lookup at scope S, 
 the lookup  can have some properties

 0. unknown:

 starting point, has to search scope, however if the scope contains a dereflection the attached set may remain unknown for some symbols.

 1. pending:
    when attached set is known but the things were attached to are unresolved.
    it gets resolved if one of the things it attached to   has been resolved , however if at the end any conflict the ODR makes the program ill-formed.

 2. unresolved overload set:
   when the first thing got resolved 
   it is resolved if all of the things it attached to  has been resolved, 

 3. resolved:
  the definition is found and no conflict is found, 
  if it was in an overload set ,all canidates were overload specified. 

 4. definition:
 a definition is made .

 5. overload definition:
 a definition is made with overload flag.


 6. deleted :
 something is  found but is deleted , this absence at least has been resolved

 7. not found:
 something is not found , but this absence at least has been resolved

 8. error:
 a conflict is detected and eventually will be diagnoed.

 9. deleted definition:
 a definition is made with deleted flag.




 when starting  it is unknown,
 in the current scope we see if we can attach matching names:
 note that in example, the IR nodes dont have these names they are just numbers.


using declarations unlike other names can only lookup on definitions behind them .






 // tanh is not found in scope so  ID-tanh-lookup-123=lookup-IR(tanh) is put in here to query again, similarly ID-print-lookup-1924 and ID-b-lookup-405 and ID-nspace-lookup-46666 and ID-std-lookup-5559 is put
{
 // a ID-std-lookup-5555 is made and attached to [ ID-std-lookup-5559]
 //  tanh is not found in scope so in the std a  ID-tanh-lookup-124=lookup-IR(tanh) is put  to query again , similarly  ID-print-lookup-12563 and D-b-lookup-409 and ID-nspace-lookup-46000 is put.
 using namespace std;
 

// a must shadow so it does not at all look up, and it generates a ID-a-definition-1 
 let a := 0;
 // b must not shadow, it generates a ID-b-err-lookup-475  where it has a flag of error on found and on overload,  instead of the usual error on not found, ID-b-err-lookup-475 now attached to [ID-b-lookup-405,ID-b-lookup-409]
 // it also generates ID-b-definition-7 
 let b = 3;
 // b lookup is attached to [ID-b-definition-7] and immidietly resolved,a lookup is attached to [ID-a-definition-1] and immidietly resolved, c similar to a gets ID-c-definition-8
 let c := a + b;
 // a c lookup is attached to [ID-c-definition-8] and immidetly resolved 
 // ID-a-definition-9 is made (similar to c)
 let a =:= c - 9;


// ID-print-lookup-469 is generated and  is now attached to [ ID-print-lookup-12563,ID-print-lookup-1924 ]
// a lookup is attached to [ID-a-definition-9] and resolved
 print(a);
 //  ID-tanh-lookup-original-122 is now attached to [ ID-tanh-lookup-123,ID-tanh-lookup-124 ]
 //  print-below-lookup has found  print-above-lookup to they both now attached to [ID-print-lookup-469]
 // c lookup is attached to [ID-c-definition-8] and resolved, b is similar.
 print(c,tanh(b)); 


// ID-nspace-lookup-46 is made and attached to [ID-nspace-lookup-46666,ID-nspace-lookup-46000]
// an ID-hello-lookup-4644 is made in the nspace namespace, and this is attached to it.
  nspace::hello();





 
}


* important note : 
 the above is used beacuse ADL is turing complete and generally cant use simple  push pop scoping.
 however the compiler is query driven , so these are automatically deduplicated by the hash of name and sub scope (if a scope shaddows the  name, the sub scope is made  , kinda like SSA versioning ).











 
 --------------------------------