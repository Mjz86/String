# BRIEF.md -- the tui_buddy_comp round ( the author 's ask : 4 groups of 2
# buddies , chatting through chat.md + the shared context.md workspace ,
# the goal ORIGINAL ideas + FUN games + BUG FINDING especially in the
# MAIN-BORN graph kernels )

## the shape

- 4 groups x 2 buddies . YOUR GROUP PICKS ITS OWN FOUR main-born focus
  kernels ( the author 's 4b0374f ask : let them pick their own ideas
  and focus ) : browse algo/INDEX.md ( the menu of main-born root
  headers , each with its digest -- the task + the contract + the KNOWN
  WEAKNESSES ) , pick FOUR unclaimed headers , ONE buddy posts the
  claim to ../chat.md ( the global board -- other groups may USE any
  kernel but only YOUR group FOCUSES on yours ) .
- each buddy builds TWO games ( one per own focus kernel ) -> 4 games
  per group , 16 fleet-wide . the originality + the fun r the goals +
  the bug-bounty is the heart ( below ) .
- the buddies COORDINATE through the group 's chat.md ( append-only )
  + the shared context.md ( the live state ) . the conversation is a
  DELIVERABLE -- the author reads it .

## the chat protocol ( per-group chat.md )

append-only , never rewrite history . the message shape :

    ## [b1] #3 the kiln load order -- proposal
    <= 8 lines of body

EVERY buddy owes at least SIX messages : ( 1 ) the hello + your two
game proposals ( the pitch : the fantasy , the kernel , the keys ) ;
( 2 ) the ACK or COUNTER of the buddy 's proposals ( a real review --
one thing you like , one risk you see ) ; ( 3 ) the focus claim posted
to ../chat.md ( the global board ) ; ( 4 ) at least one mid-build
message ( a find , a design change , a question to the buddy ) ;
( 5 ) the cross-review of BOTH the buddy 's landed games ( played via
their facts + a read of the render -- fun? original? the HUD honest? ) ;
( 6 ) the wrap-up ( what the group ships + the bug-find ledger state ) .
poll chat.md ( Read it ) BEFORE each big step -- answer the buddy 's
last message if it needs an answer .

## the context.md ( the shared workspace state )

both buddies keep it CURRENT : the game table ( name / kernel / owner /
status ) , THE BUG-FIND LEDGER ( every kernel-vs-model disagreement ,
with the input + the two answers ) , the decisions log . update it at
least : after the proposals settle , after each game lands , at the
wrap-up .

## the game contract ( per usage_<name>.hpp )

the fuseewind discipline ( read the template pair first :
../../../tui_live_comp/agent_a/usage_fuseewind.hpp + agent_a_all.hpp +
../../../tui_host.hpp ) :
- the MIT banner verbatim ; includes ../../../../<kernel>.hpp +
  ../../../tui_host.hpp ; namespace <name>_detail with a UNIQUE prefix
  ( yours alone -- the fleet builds 16 games in ONE TU ) .
- >= 4 bound keys + quit + reset ; keys mutate the state ; EVERY step
  re-runs the REAL main-born kernel over live data .
- the render : 24 lines x 80 cols , the clear-screen escape lead , a
  title bar , a HUD line with the kernel 's live numbers .
- make_<name>_app() -> tui_app_t ( NEVER pass it raw to run_scripted /
  run_piped / run_interactive -- they take tui_app_t& LVALUES : bind
  ` tui_app_t app = make_<name>_app(); ` first ) .
- run_<name>() = facts ( >= 10 hand-pinned kernel answers -- re-derived
  from the REAL semantics , never intuition ; the 10-key frame audit ;
  byte-identical determinism ; the fresh-app 'q' fact ) | self-fuzz
  ( >= 500 checks vs an INDEPENDENT model of the kernel ) .
- THE NORMALIZED MAIN at the tail :
  run_test_graph_users_tui_buddy_comp_group_<x>_usage_<name>(argc,argv)
  returning <name>_detail::run_<name>_facts() .
- HARD CAP 420 lines . the aggregate group_<x>_all.hpp copies
  agent_a_all.hpp 's shape ( make_group_<x>_apps + run_group_<x>_all +
  the --game/--live/--interact/--intract/--script door main
  run_test_graph_users_tui_buddy_comp_group_<x>_group_<x>_all ) .

## the bug-bounty ( the round 's heart : MAIN-BORN kernels )

your self-fuzz 's independent model IS the bug hunter : any draw where
the kernel + the model disagree is a FIND -- do NOT paper over it :
record it in context.md 's ledger ( the input , the kernel 's answer ,
the model 's answer , which you believe + why ) + post it in chat.md +
name it in the group report . your focus headers ' digests (
../algo/<header>.md ) carry each kernel 's CONTRACT + KNOWN WEAKNESSES
-- read them first , probe the weaknesses . a clean hunt ( zero
disagreements ) is also a result : say so .

## the rules

- NO shell commands . only Read/Write/Edit . the orchestrator builds ,
  fixes , judges .
- g++ -std=gnu++20 -Wall -Wextra clean ; true relative includes ; no
  range-for over C-array params ( they decay ) ; mjz::tuple_ns::pair_t
  NOT std::pair where the kernels return it .
- names : single lowercase words , not any of : cascade dyeshed
  firebreak wardkeep dyeveil kilnorder sparkfall gatehold glasshouse
  mothlamp spillway beacon pigment gatekeep cistern gatehall choir
  pigeon citadel galley stewline portcullis banquet theseus wellfield
  airwave snowmelt dragnet hearsay peckorder redtape turnstile .
- determinism : fixed scripts = byte-identical frames . no clocks .
- deliverables per group : 4 usage files + group_<x>_all.hpp +
  group_<x>_report.md ( <= 12 lines : the title + per game the name /
  kernel / keys / one-liner + the finds ) + the chat.md + context.md .
