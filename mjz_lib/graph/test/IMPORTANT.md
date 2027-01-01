# IMPORTANT.md

## Mandatory rules

### Repository and session workflow

- Work in `https://github.com/Mjz86/String` on the `fix` branch.
- Open **every session** with `python3 mjz_lib/graph/test/cmd.py --setup`, then read: `CONTINUE.md`. the others are optional to read: `asks.md`, `SESSION_SUMMARY.md`, `ALGO.md`, `TESTS.md`, `lessons.md`, `TODO.md` ( all under `mjz_lib/graph/test/` ) .
- The upstream checks + the step loop are AUTOMATIC ( cmd.py fetches + reports at every seat ) : after each commit , inspect any arrival , integrate or correct , repeat until quiet .
- THE TX/RX CONVERSATION ( the c041bf7 protocol ) : **TX = the chat UI** ( the replies reach the author live -- he reads them from his side ) , **RX = `--sleep-till=upstream`** ( his commits arrive as the wake-up ) . when the author asks for a LIVE answer : reply in the chat , keep the session OPEN ( no `--finish` ) , park on the sleep seat between work rounds -- `python3 mjz_lib/graph/test/cmd.py --sleep-till=upstream --interval=30` rides ALONE , wakes on his next push , then the loop continues ( answer -> work -> sleep-till ) until he releases the session .
- At session end : write the summary , update `CONTINUE.md` , commit , archive ( `--finish` ) , one last check after archiving .

### The command wrapper is mandatory

**Every command must go through `mjz_lib/graph/test/cmd.py`.** `cd` is the only exception. A missing capability means EXTEND the wrapper in the same session , never route around it. `python3 mjz_lib/graph/test/cmd.py --help` answers every flag ; `--setup` opens , `--run` runs ( PAR ) , `--intract` one interactive child , `--commit` / `--finish` the protocols , `--merge` the rider merge , `--subsetup=DIR` / `--subkill=DIR` / `--subclear=DIR` / `--suspend` the seat lifecycle , `--domagent-saw` the wake-up , `--grep` / `--algo-*` the doc lanes , `--bg` the detached lane , `--sleep-till=<timer:N|upstream|cmd|pid:N>` the ecdc31b wait seat ( sleeps till ONE OF : timer / upstream arrival / the --bg command finishing , `--interval=N` the tick , rides ALONE ) , `--auto-backup=<secs>` / `--auto-backup-start` / `--auto-backup-finish` the detached auto-backup seat ( the flag file ` backup.cmd.session.context.json ` -- deleting it stops the loop ) .

- THE 4297ccc RIDER : the file read/create/edit tools that r native to the LLM r EXEMPTED from cmd.py ( they never ride the wrapper ) -- however be warned of the braket pifall ( a display may eat brackets : json , arrays -- `--mark=PAIR` shows them ) , and try to not abandon the upstream checks ( every SHELL command still rides the wrapper , the checks still own the loop ) ; also , in case of subagents , the block means they need to save ALL context , and STOP -- not just wait or read .
- Single file , no local imports ( no bytecode cache in `graph/test` ) , SOLID seats ( `Console` , `CommandLog` , `Children` , `ParkedPool` , `Upstream` , `Runner` , `Fleet` , `SetupLanes` , `CommitProtocol` , `SubagentSeat` , `GrepSeat` , `AlgoDocSeat` , `AutoBackupSeat` , `App` ) , a clear `--help` screen .
- ONE `^C` kills every spawned child 's whole process group ( nothing orphans ) ; the install lanes skip anything already which-answered usable ( the toolchain path wins over PATH ) .
- THE TOKEN ECONOMY ( the standing ask , see lessons.md for the mechanics ) : every print is concise + says something NEW -- the already-said stays silent ( the saw-map , the tell-once seats ) . THE RUN BLOCK : ` ⑤ <output> ⑤ ` + ` ⑤exit % ( %s ) ` , atomic , the command text never echoes ( cmd.log + `--out` keep the record ) . When a display might eat brackets ( json , arrays ) , pass `--mark=PAIR` so the eaten bracket SHOWS as a marker .
- `cmd.log` rides UNTRACKED ( the .gitignore 's own line -- the entries stay LOCAL ; the archived backups carry it through `.git` ) .

### Commit and archive protocol

- `python3 mjz_lib/graph/test/cmd.py --commit "<message>"` at EVERY commit : the fetch + report + merge , the clang-format pass , the commit , the auto-archive + its repodiff twin ( the 2-zips shape ) .
- `python3 mjz_lib/graph/test/cmd.py --finish "<message>"` at session end : the log first , the commands , the commit , the fetch loop until quiet , the final backup refresh , THE 2-FILE DELIVERY ( the 2026-12-31 chat asks ) : the union ( `delivery.7z` , `zip` the fallback -- never both ) + `repodiff_<session-id>_session.7z` ( the small update twin , max compression , `zip` on fallback ) + the verification .
- THE AUTO-BACKUP LOOP ( the d50141a + 4ea67a6 asks ) : the detached 1-min default zipper over the standing backup pattern -- on at ` --setup ` , off at ` --finish ` , ` --auto-backup=<secs> ` re-times it , the flag file ` backup.cmd.session.context.json ` the channel ( deleting it stops it , every command re-checks the pid + silently relaunches a dead loop ) , the record ` auto_backup.log ` . every loop zip writes the repodiff twin too ( the 2-zips ask ) .
- The download dir IS the file delivery archive -- exactly : ( 1 ) the delivery file , ( 2 ) ONE newest `<name>_<sha>_backup.zip` per repo key ( the surviving zip 's `.git` carries every branch ) , ( 3 ) the session 's `repodiff_<session-id>_session` twins ( the zip twin rides every backup zip -- commit/autobackup/refresh ; the 7z twin rides the finish ; the diff bases on each repo 's latest fetched upstream ; the NAME PATTERN owns the sweep -- every other `repodiff*` dies , an empty diff sweeps them all : the dir never carries an already-applied update ) . No `__pycache__` ever rides an archive .

### Subagent rules

- A seat opens with `cmd.py --subsetup=DIR` ( before the first command in DIR ) : the generated thin wrapper `DIR/cmd.py` ( the engine import + the seat baked in -- THE ONLY sub door , the `--subagent` spelling retired ) + the worktree `DIR/wt` on branch `sub/<name>` . The subagent rides THE WRAPPER for EVERY command ( `python3 cmd.py ...` in its dir -- the setup meta + the tell guide the usage ) : `--run` ( the --live / --mark / --cwd / --out / --err riders ) , `--bg` / `--bg-log` ( the log + the pid land in the seat dir -- the agents-directory form ) , `--grep` , `--intract` , `--commit` / `--finish` on ITS branch ( no fetch-merge , no archive seats ) , `--suspend` after a block ; the wrapper 's --help prints ONLY its own seats ( the 9594ca0 ask ) .
- Save everything into `DIR/context.md` ( the tool saves its own run record there ) . The tell rides ONCE per agent era ( a fresh session or a `--domagent-saw` sweep resets the seats ) .
- An upstream arrival STOPS the whole agent process group ( exit 75 ) + blocks every other subagent ( the shared flag ) ; the agent MUST save ALL context + stop + `--suspend` -- not just wait or read . THE 8cd1a69 RULING : the agent is NEVER told what arrived ( the blind lane -- the block note alone answers ; the report body rides only the shared flag , the dom 's own record ) .
- `--no-upstream` : ONLY the author tells when to use it ; the wrapper REFUSES it + `--no-log` ( the 8cd1a69 ask : the subagent has no control -- the seat always checks the upstream at each command 's end + always logs ) .
- `--domagent-saw` : the dom 's wake-up -- the stored record + the fresh inspect + the tag removal + THE SEATS RESET ( every registered seat json swept -- fresh tells next spawn ) .
- The sub `--finish` DELETES NOTHING ( the produced files + the branch stay for the dom 's inspection ) ; `--subkill=DIR` ( repeatable ) removes the git stuff + the wrapper -- context , log + the rest remain ; `--subclear=DIR` ( repeatable ) kills + clears the whole dir -- the parent 's final sweep .

## Documentation responsibilities

- **`algo.json`**: every non-test function in the graph library -- the per-function doc format below ( name , file , origin , style , task , summary , contract , complexity , method , weaknesses , strengths ) ; edited through cmd.py 's `--algo-*` seats , never by hand ; updated with every code change ; no session notes or history .
- **`SESSION_SUMMARY.md`**: the session 's own summary . **`IMPORTANT.md`**: the standing rules ( this file -- keep it lean , detail rides lessons.md ) . **`CONTINUE.md`**: the next-session state . **`TODO.md`**: open items only .
- Every author or agent change carries a corresponding `algo.json` update ( the `--algo-*` seats own every edit ) .

* algo per function doc format ( in a json format):
task : (WHAT) (WHY) (FOR WHOM) ,
ID:(CODE NAME)(FAMILY)(FORMAL) NAME/KNOWN AS)
summary : (ONLY USFUL KNOLEGE FOR A FUNCTION USER)  ,
contract :(THE INPUT INVARIANTS), (THE OUTPUT INVARIANTS)
complexity: ( (BEST)(WHEN)), ((AVR/AMORTIZED)(WHY)),((WORST)(WHEN))
method:((ALGORITHMIC PATTERNS)(STEPS)(REASON))
weaknesses:(WHAT) (PITFALLS TO KNOW)
strengths:(WHAT)(EFFECTIVE WAYS TO USE)
name : (CODE NAME)
file : (THE HEADER)
origin : (main | fix)
style : (canon | partial | off)

to atomate this , use cmd.py

## Code and review standards

- Structs/APIs/ABI may change on `fix` , except structs originating outside it .
- The author 's files on `main` are the style reference ; prefer modern , generic , `version_v`-style , callback-driven code , `constexpr` , C++20 ranges ; reuse the existing CSR ; empty a file instead of deleting it ; review + improve non-test files routinely without redesigning away the author 's style .

## Testing , fuzzing

- Catalog all non-test functions in `algo.json` before reviewing ; fuzz every component lacking coverage ( meaningful behavior , not line coverage ) .
- Fuzz rounds under five minutes ; runners in the background ( `--bg` ) ; work in PAR while they run -- never wait idle .
- `git log` : read all commit messages from the past 24h . An empty commit whose message is a prompt = an instruction : read verbatim , act same-session . Ask in the chat UI only when a serious ambiguity blocks safe progress .
- Test drivers stay `.hpp` ; a suite runs through a three-line `.cpp` wrapper ( true relative include , NO `-I` , calls `run` ) . Tool installs document their spell in `lessons.md` .

## Common pitfalls ( frequent traps compact here ; the full stories in lessons.md )

- EVERY COMMAND RIDES `cmd.py` -- a direct shell bypasses the check , the log , the mark .
- SIMPLE STUFF RIDES THE WRAPPER TOO : `--grep` ( never a raw `grep`/rg shell-out ) , `--algo-read` ( never a raw grep over the catalog ) , `--new-todo` / the task queue / the notes -- the wrapper already owns the lane , the shell-out re-implements it worse .
- TRUE RELATIVE INCLUDES , never `-I` ( from `graph_users/` : `../../csr.hpp` ; from `graph_fuzz/<family>/` : `../../../csr.hpp` ) -- verify with a standalone no-`-I` compile .
- AUTHOR DRAFTS MAY NOT COMPILE ( even template-only errors ) -- the build gate is mandatory ; search for includes of every new file ( an orphan draft answers no gate ) ; fix in the author 's style .
- KEEP LIBRARY COMMENTS MINIMAL -- names + `requires` first , `algo.json` second , comments the last resort .
- KEEP `CONTINUE.md` + `IMPORTANT.md` SCANNABLE -- shorter format , same substance .
- the LLM backend does not render brakets correctly , when seeing malformed mrakets use `--mark`
- AN INTERRUPTED SESSION 's protocol is owed by its successor ( the 6ae7b91 pitfall ask ) : after a context loss , re-open with ` --setup ` , ride EVERY shell command through cmd.py , + END with ` --finish ` -- the forensic tells : the extermly short cmd.log ( the wrapper was bypassed ) + the missing delivery.7z ( the finish never ran ) .

## Compiler flags

```text
-std=c++2a -O3 -g -fconstexpr-steps=55555555 -fexperimental-library
-march=native -Wall -Wextra -Walloca -Wcast-align -Wcast-qual
-Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion
-Wenum-conversion -Wfloat-equal -Wformat-signedness -Wformat=2
-Wmismatched-tags -Wmultichar -Wnon-virtual-dtor -Woverloaded-virtual
-Wpointer-arith -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla
-Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor
-ferror-limit=30 -lstdc++
```


