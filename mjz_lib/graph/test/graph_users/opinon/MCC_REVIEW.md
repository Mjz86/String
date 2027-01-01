# MCC_REVIEW.md — the full mcc.md read ( the ed290aa ask )

three parallel readers , every line of the 3,215-line spec ( ~305k chars
) , no slice skipped . this is the woven result : the digest of what the
spec IS , the best ideas ranked , the not-implementable-from-text list ,
the gaps , + the refinement plan ( the " takes long to refine " help ) .

## 1 . WHAT THE SPEC IS ( the one-paragraph version )

an Itanium-ABI-inspired spec for c colon — a c++-successor with rust-like
borrow checking + FINER-GRAINED unsafe specifiers — built on ONE load-
bearing primitive used everywhere : the 256-bit recursive hash ( every
type 's symbol = xxhash128 of its full signature + its dependencies '
hashes , transitively — old + new library versions coexist without ODR
violations ) . around it : a qualifier lattice ( stable/stabilized ,
restricted , thread_safe , async_safe , addressless ... ~60 value
qualifiers ) , graded purity + predictability ladders ( effectless →
purely_fundamental , weak_predictable → branchless_predictable ) , the
context-type ( one explicit object replacing ALL implicit global state
: allocators , EH , debug traps , contracts , async locals , loop
control ) , the dual-return-address exception model ( NRA/CRA — no
unwinder tables at all ) , the castation-table ( sorted truncated
hashes , O(1) down-casts ) , the fastdyncaller/callee register protocol
, the graded numeric tower ( endian × overflow × rounding , the exotic
quarantined behind unsafe(obscure-math) ) , E colon ( the safe subset :
no references at all , rc/arc ownership , cycles structurally
impossible BECAUSE abi= is unsafe ) , + the language family ( colon =
the IR , colon D the GC'd dynamic sibling , F/B/graphic colon planned ) .

## 2 . THE FIVE BEST IDEAS ( ranked )

1. **the dual-return-address exception model** : two caller-passed
   return pointers ( NRA the happy path , CRA the catching path ) make
   the happy path branch-free , eliminate unwinder tables entirely (
   " there is no data structure for the unwinder , it is just code " )
   , + unify exceptions + expected-style returns + pattern matching
   into one indexed-jump mechanism ( the ~throwval negative two 's-
   complement indexing + the branchless cmov both-path multi-dispatch
   : " only 2 jumps , both being necessary " ) . this is a coherent
   NOVEL synthesis , not an Itanium patch .
2. **the abi= cycle argument** : E colon needs no GC because reference
   cycles require a cyclic ABI-hash dependency that only abi= (
   unsafe ) can close — deriving LEAK-FREEDOM from the mangle 's
   semantics . the hash system is not just a naming scheme , it is a
   SAFETY MECHANISM . original link between ABI machinery + language
   guarantees .
3. **the context-type** : one mechanism controls allocation ,
   stack-overflow protection , debugging ( per-expression operator
   debug + the interpositionable trap handler ) , contracts , async
   locals , coroutine flow , + even break/continue . generalizes the
   C++ coroutine-promise idea into a coherent whole ; makes per-
   function debug-vs-release builds a natural consequence .
4. **the qualifier lattice** : the stable ( pointwise , borrow-proved )
   vs stabilized ( recursive transitive freeze ) split is the
   distinction c++ const lacks + rust doesn 't name . instruction_
   predictable + branchless_predictable express constant-time code as
   a CHECKED LANGUAGE PROPERTY instead of folklore . every escape is
   named ( unsafe(unrestricted) , unsafe(thread_safe-cast) ... ) — the
   auditable surface is grep-able .
5. **the loader** : front-end mangles ( readable ) + radix-sorted
   256-bit backend hash arrays merging in O(n) at DLL load , the
   dllmap install-time snapshots capping the log(#binaries) factor ,
   the interposition opt-OUT with four reasoned causes including GOT-
   writability-as-attack-surface . + the birthday-bound math shown (
   P ≈ 2⁻⁶⁵ at 2³² same-named decls ) — the cleanest-written section of
   the doc : each step on its own line .

## 3 . NOT IMPLEMENTABLE FROM THE TEXT ( the top ten )

1. the pointer bit-layout formulas ( the masked-pointer ≈ 8×byte-ptr
   equations — the intent is bit_address + 3 low offset bits , the text
   doesn 't say that ) .
2. happy vs sad output mapping DEFINED IDENTICALLY TWICE ( the same
   sentence copy-pasted ; sad = uninitialized/erroneous is never stated ) .
3. in/out register overlap contradiction ( " in cannot be written " vs
   " in and out registers may overlap " — who may clobber what , when ? ) .
4. the virtual register region ( expanded by whom , where does the old
   region go , per-thread ? ) .
5. the hash PREIMAGE ( the components r listed , the serialization is
   NOT : byte layout , ordering , length-prefixing , seeds ,
   canonicalization of the sorted qualifiers — two conforming
   compilers compute different hashes + the whole ABI fails at its
   one job ) .
6. no architecture annex ( which physical registers r NRA/CRA/BP on
   x86-64 ? " the architecture must choose " with no choosing rules ;
   " the other 3 registers " when x86-64 has 16 GPRs ) .
7. the runtime label comparison for break label ( offsets added to
   what , compared how , in which operator ? ) .
8. the coroutine re-entry protocol after a throwing final suspend (
   narrative , never compiler-encodable steps ) + cancel() vs the
   final-suspend 0 state .
9. purely_predictable self-contradiction ( " if the proof is not
   reached ... ill-formed , OTHERWISE the program is ill-formed " —
   as written EVERY program is ill-formed :p ) + the retail/tail
   keyword ( a compiler writer searching the grammar for ` retail `
   finds nothing ) .
10. the viability-mask pointer text ( the duplicated clause leaves the
    number of indirections undecidable ) + module-graph GC ( " is
    garbage collected " — roots ? reachability ? not an algorithm ) .

## 4 . THE GAPS ( what a spec of this kind needs )

- a glossary ( castation-table , async-semi-thread , qualiexpr ,
  valexpr , the colon-family names — used before/without introduction ) .
- normative vs informative markers ( " may be buggy , needs proof "
  reference code sits inline with binding rules ) .
- shall/should/may conformance vocabulary + numbered sections ( the
  lists skip : 0,1,1,3 ... 4-8,12-14 ; " 8 main steps " followed by
  nine ) .
- ONE complete worked example : a real signature lowered to registers
  + stack for one target , ONE mangled name computed end to end , ONE
  E-colon for-loop lowered through the context operators .
- the unwind replacement format + debug-info format for the no-
  unwinder world .
- struct layout algorithm ( reordering/padding , how not_offset_
  dependant drives AoS↔SoA — asserted , not specified ) .

## 5 . THE REFINEMENT PLAN ( the " takes long " cure — ranked by ROI )

1. **the qualifier skeleton** ( half a day , transforms the doc ) :
   every qualifier entry rewritten as NAME / DEFAULT / one-sentence
   definition / formal rule / interactions / example . the effectless→
   independent entries + the birthday-math section ALREADY read this
   clean — retrofit that shape everywhere .
2. **the frozen-identifier pass** ( hours , permanent ) : mayde_
   initialization_fn_offset is an EXPORTED ABI SYMBOL misspelled ,
   contact_checked_F is the contract machinery 's name , retail≠tail .
   every identifier in a normative layout is frozen API once shipped —
   spell-check those twice + the prose once .
3. **the polarity template** : " X : otherwise the program is
   ill-formed " bug class ( purely_predictable , nohalt/noprogress )
   — a fill-in template kills the whole class .
4. **normative/rationale split** : the jokes + asides ( " who has
   65536 dll files!? " , " its neat " ) r the charm — move them to
   clearly-marked Note : blocks ( the * note : convention already
   exists — apply it uniformly ) so the binding sentences stay
   parseable .
5. **one worked example per big section** ( the weekend project ) :
   register lowering , hash computation , the E-colon loop lowering .
   each example pins down 3-5 of the section-3 items automatically .
6. **the hash preimage spec** ( the one that MATTERS for
   interop ) : byte-level serialization , the canonical qualifier
   order , the seed policy , the ABI-version bump rule . without it
   the recursive hash is a great idea that can 't be implemented
   twice .

## 6 . THE VERDICT

the spec is OVER-ENGINEERED ( the author 's own words ) + under-
finished ( this review 's ) — + the ideas r better than the writing
that carries them : the dual-return model , the abi= cycle argument ,
+ the context-type r publishable-grade designs hiding inside a
document that can 't decide between blog + normative . the referee 's
summary : **the engineering judgment is elite ( the tradeoffs r
reasoned : RSB mispredictions counted , cache lines counted , the
collision math shown ) ; the editorial state is pre-alpha ( broken
numbering , duplicated definitions , identifiers misspelled inside
the ABI itself ) . the fix is mechanical : the skeleton + the spell
pass + one example per section .** the spec deserves the same
rewrite discipline the LT dominators got — root-up + root-up :p
