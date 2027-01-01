# The MCC sema EVENTS ( the flush + defuse layer over graph/scheduler.md )

## abstract :

this document specifies the missing layer you could not design : the
EVENTS -- how the scheduler 's waves become concurrency-safe sema
updates without a single mutex or atomic , + how the pieces you already
have ( graph/scheduler.md 's S=(C,T) machine , deps_query.hpp 's
implementation of it , the worker pool , the context_pass , the db
cache ) fit together . every constraint below is YOURS , lifted from
spec.md 's fragments -- nothing here replaces your architecture .

# THE MODEL ( one paragraph ) :

the scheduler is single-threaded + deterministic ( graph/scheduler.md ) .
a WAVE = the set of nodes whose in-degree reached zero ( "triggered" ) .
each triggered node is executed as an EVENT on a RUNNER ( a worker
thread , your single_producer_worker_pool_t ) . during a wave the
GLOBAL SEMA is FROZEN ( only defuse writes it ) , so runners need NO
locks : they read the frozen global + write only their own PREALLOCATED
LOCAL BUFFER ( the overlay ) . when all runners of a wave finish , the
scheduler runs the DEFUSE MICRO TICK : it drains the local buffers IN
BATCH ORDER ( deterministic ) into the global sema + inserts the
dependency edges the events requested . the next wave begins .

# THE LOCAL BUFFER ( the overlay , one per batch , preallocated +
  reused across ticks -- your spec fragment ) :

    struct event_overlay_t {                 // the batch 's writes ,
      // relative ids : 0..k are LOCAL , resolved at defuse time
      std::vector<hir_node_t> new_hir{};     // ( a ) the appends
      // ( b ) the modifications : ( global node , field , value )
      //     applied in event order -- never conflicts ( below )
      std::vector<node_diff_t> diffs{};
      // ( c ) the requests that could not be answered yet :
      //     " node N depends on M at trigger T "
      std::vector<edge_request_t> edges{};
      // ( d ) the file edges ( your rule : a read makes a dependency
      //     of the file , a write makes the file the dependant )
      std::vector<file_edge_t> files{};
    };

a) APPENDS r batch-local : ` new_hir[i] ` . the id a runner uses is
   RELATIVE -- exactly your " we dont know how much other flushes
   increment HIR ids " . the fix-up is trivial because defuse assigns
   each batch its BASE in batch order : global_id = batch_base + i .
   bases r a running total ( batch 0 's base = global size at wave
   start , batch k 's = batch k-1 's + its count ) -- the vector-to-
   vector bulk move you described , then one linear fix-up pass .

b) MODIFICATIONS r diffs , not writes : an event never mutates the
   frozen global copy ( it cannot , it only sees it ) -- it EMITS
   ` node_diff_t{ global_node , field , value } ` . the diff resolver
   is therefore trivial : apply the diffs in event order . there is
   no conflict BY CONSTRUCTION ( your own argument : the dependency
   graph runs INDEPENDENT nodes only in parallel , so two events in
   one wave never touch the same node -- a diff pair on the same node
   means the graph was wrong , which is exactly what the invariant
   check wants to catch ) .

c) EDGES : a query that hit an incomplete node does not block the
   runner -- it emits ` edge_request_t{ N , M , trigger } ` + the
   event completes with " pending " . defuse inserts the edges ( with
   the S=(C,T) rule check -- the SEMA AXIOM ) . if the edge closes a
   cycle across phases , the error state ( OMEGA , T ) -- your
   scheduler 's own error path . if it closes a cycle INSIDE a phase
   , that is the first phase ' s " cyclic dependency " -- the
   in_progress_err_tag you already wrote in engine/base.hpp .

d) FILE edges : same as ( c ) with the file node -- this is the
   incremental-compilation door ( a runner that needs a file 's parse
   emits the edge + goes back to sleep ) .

# THE EVENT ( what a runner runs ) :

an event IS one query_t coroutine ( engine/base.hpp ) resuming once .
the promise 's query_id already hashes ( type , args ) -- the db cache
( engine/database.hpp , db_indexed_hash_t ) IS the right shape for
its memo table : a query asked twice in the same wave answers from
the local overlay 's cache view ; a query answered in an EARLIER wave
answers from the global cache . the version slot you already built
( version_ + invalidate_old ) is the WAVE INDEX -- that is the whole
invalidation story : wave k 's cache entries die when wave k+1 defuses
( or they live if the value is monotone -- the semilattice property
you noticed , the LVars connection : monotone state + commutative
joins = confluence = your determinism , for free ) .

so the " database thingy " doubt : keep it , but demote it -- it is
NOT the scheduler , it is the MEMO TABLE the events read/write . the
scheduler stays graph/scheduler.md + deps_query.hpp . nothing else
owns ordering .

# THE DEFUSE MICRO TICK ( single-threaded , deterministic ) :

 1. join the wave ( the pool 's shutdown per wave , or a barrier ) .
 2. for each batch IN INDEX ORDER :
    a. assign the batch base , bulk-move its new_hir , fix up the
       relative ids ( one linear pass ) .
    b. apply its diffs ( event order ) .
    c. insert its edges ( the S=(C,T) checks , the axiom ) .
    d. merge its cached query results into the global db ( the
       version stamp = the wave index ) .
 3. the edge insertions from ( c ) may trigger NEW nodes ( in-degree
    zero ) -- they join the NEXT wave ( your rule : " triggered in
    next wave " ) .
 4. a node whose in-degree is STILL zero after defuse re-triggers
    ( your rule 2 : " if our in degree was still zero we re trigger " ) .

# THE BATCHES ( your 256 + the reuse ) :

the batch size is the pool 's grain : 256 events per batch matches
your fragment . the preallocation : the overlay vectors r CAPACITY ,
not size -- keep them ( cleared-not-freed ) across ticks so the next
wave reuses the allocations ( your " the previous tick 's batches r
reused " ) . a batch 's runner is one pool worker for the whole
session ( structured concurrency -- your NOTE in engine/base.hpp 's
scheduler_t ) .

# THE NON-PHASE DEPS FAMILY ( your 96e5239 worry ) :

you already designed it -- it is the TRIGGER slot . formalized ,
there r exactly THREE edge kinds + all three fit S=(C,T) :

 1. VALUE edge ( the plain dependency ) : N reads D 's result . the
    axiom applies : D 's phase < N 's phase , else ill-formed .
 2. TRIGGER edge ( your practical-use-case in scheduler.md ) : N
    does NOT read D , but must not run before D completes at phase T .
    ` b ` depends on ` [:meta_expantion:] ` for EXECUTION but its
    trigger is name-lookup : the edge lowers N 's readiness only .
    this is the " non phase deps family " -- a dependency whose role
    is ORDER , not VALUE .
 3. ORDER-ONLY edge ( the make order-only analogue , for file
    barriers + " do not codegen this file before all its decls "
    ) : the same as ( 2 ) with T = OMEGA-adjacent -- a pure happens-
    before . no value flows , the axiom is vacuous , cycles r the
    only crime .

the family you feared you needed ( " another non phase deps
family " ) is ( 2 ) + ( 3 ) -- both r ALREADY your ( C , T ) machine ,
no new mechanism required .

# THE EVENTS CATALOG ( the minimal set -- the first milestone ) :

  E_DECL    : a name registered in scope S ( the context_pass already
              produces these -- it IS the front of sema ) .
  E_LOOKUP  : the non-ADL bulk lookup request ( the sorted rows + the
              two-distance compare r already in scope_node_t ) .
  E_EXISTS  : " does name N exist in scope S " -- THE first query to
              wire end to end ( context_pass registers -> the event
              asks -> the answer or the pending edge ) .
  E_APPEND_HIR / E_MODIFY_HIR / E_EDGE / E_FILE : the overlay writes .

the first milestone = let + fn only : context_pass emits E_DECL ,
E_EXISTS answers from the sorted rows , one pending edge case ( a let
inside a block referencing a later fn ) exercises the whole loop :
wave ( run events ) -> defuse ( flush + edges ) -> re-trigger ->
answer . THAT is the " parts after parsing " unblocked -- everything
in this document is a consumer of layers you already shipped .

# WHY THIS PRESERVES EVERYTHING YOU BUILT :

- the parser stays O(n) + context-free ( untouched -- the events r
  all POST-parse , emitted by the context_pass you already wrote ) .
- the scheduler stays graph/scheduler.md ( the events only CALL it ) .
- determinism stays ( the batch order is fixed , the defuse is
  single-threaded , the state joins r monotone ) .
- the engine 's query_t/db stay ( demoted to memo + runner ) .
- no mutex , no atomic ( the freeze does it ) , relative offsets ( the
  batch bases do it ) , the diff resolver ( the independence does it ) .
