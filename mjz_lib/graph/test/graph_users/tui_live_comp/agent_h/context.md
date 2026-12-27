# w9_h -- THE MUSEUM OF SMALL MACHINES , round two ( the interactivity rerun ) -- context

SEAT : /home/z/my-project/String/agents/w9_h -- every command rode
`python3 cmd.py --run "..."` ( --run / --commit ; no blocks ever hit -- no
arrival ever stopped the lane ). Worktree `wt/` on branch `sub/w9_h`.

## WHERE IT STANDS ( DONE , all green )

Lane : `wt/mjz_lib/graph/test/graph_users/tui_live_comp/agent_h/`
- `usage_camdrum.hpp`    -- THE PINNED DRUM     ( the music-box cylinder sequencer )
- `usage_elevator.hpp`   -- THE BRIDGEHOUSE ELEVATOR ( SCAN relay brain )
- `usage_telegraph.hpp`  -- THE TELEGRAPH KEY   ( morse sounder + drill )
- `usage_gumdispenser.hpp` -- THE GUM DISPENSER ( vend + greedy change + IOU )
- `agent_h_all.hpp`      -- run_agent_h_all() + make_agent_h_apps() ( 4 factories )
- `main.cpp`             -- the playable binary ( no args / --live / --interact | --intract / --script / unknown -> names + 1 )
- `agent_h_report.md`    -- keys tables + facts/fuzz counts + cause-effect lines
- `main_h`               -- the compiled binary ( 1.7 MB )

STATE : SUITE ALL GREEN under the strict clang-19 spell ( zero warnings ) :
camdrum 11 facts + 1200 fuzz ; elevator 22 + 1200 ; telegraph 12 + 1500 ;
gumdispenser 23 + 1500 -- 68 facts , 5400 checks , 0 fails. gcc 14.2
second opinion : green. All four CLI faces tested ( script / interact /
intract alias / unknown-game / live-no-tty -> exit 2 per host ). Frame
streams verified key-sensitive per game ( different keys -> different reels ).

## decisions worth keeping
- each app = shared_ptr state closure ; step : consume the chunk ( each
  byte a key ) -> tick -> clear io -> render 24x80 frame prefixed \x1b[2J ;
  return !quit.
- frame = 4 + 24*81 = 1948 bytes exactly ; footer carries `tick N` so
  every frame is distinct even on empty input ( the machines run on ticks
  with no keys -- not input-deaf ).
- lattice facts mirror round-one's PROVEN marblefall node shapes ( nodes
  0..9 for the elevator ladder , 0..7 for the change gates ) so every pinned
  word is the same image round one already certified ; total_nonconst is 10
  ( el ) / 7 ( vd ) , confirmed empirically.
- bugs found while authoring ( fixed ) : a 13-char "12-frame" script ( camdrum
  audit ) ; SCAN nearest-call tie-break counted the CURRENT floor with a
  full car ( deadlocked held-car -- fixed to aboard-first routing ) ; the
  conservation law first forgot the vended price then double-counted the
  IOU ( final law : bank + out + drained == stock + in + refilled , the
  physical cents ) ; telegraph backspace brute law ( a pop below empty is a
  no-op , not pushes-minus-backs ).

## what's left
- nothing on the contract : four games , suite bar , aggregate , playable
  main , report , compile gate -- all satisfied ; commit is the last act.
