# IMPORTANT.md

## Mandatory rules

### Repository and session workflow

- Work in `https://github.com/Mjz86/String` on the `fix` branch.
- At the start of **every session**, run:
  ```bash
  python3 mjz_lib/graph/test/cmd.py --setup
  ```
- Read the session context before making changes:
  - `mjz_lib/graph/test/CONTINUE.md`
  - `mjz_lib/graph/test/IMPORTANT.md`
  - `mjz_lib/graph/test/SESSION_SUMMARY.md`
  - `mjz_lib/graph/test/ALGO.md`
  - `mjz_lib/graph/test/TESTS.md`
  - `mjz_lib/graph/test/lessons.md`
  - `mjz_lib/graph/test/TODO.md`
- After each commit, run the upstream/step loop. Inspect incoming changes, integrate or correct as needed, and repeat until no further upstream changes arrive.
- At session end, write a summary, update `CONTINUE.md`, commit, archive the repository, and perform one final upstream/step-loop check after archiving.

### The command wrapper is mandatory

**Every command must go through `mjz_lib/graph/test/cmd.py`.** Do not bypass the wrapper with a direct shell command; `cd` is the only exception. If the wrapper lacks a needed capability, extend it in the same session and then use it.

`cmd.py` is the single-file command engine. It must not import local modules, so a plain `--run` does not create a bytecode cache in `graph/test`. Imports can still create `__pycache__`; never include that cache in archives.

Use the wrapper flags as follows:

- `--run "cmd"`: run a command.
- `--out=FILE` and `--err=FILE`: redirect standard output and standard error.
- `--mark=PAIR`: replace every `[` and `]` in displayed or written output with the UTF-8 marker so bracketed output remains visible.
- `--live`: stream output live.
- `--intract='command'`: run one interactive child command, forwarding stdin and streaming output. It accepts one command string, not multiple arguments.
- `--cwd=DIR`: run the command in another working directory.
- `--setup`: open a session: clear the log, fetch upstream first, print `IMPORTANT.md` by default, and prepare the tool lanes in PAR (live lane banners + the download ticker; `--no-installdeps` skips the installs, `--toolchain=DIR` rides an existing toolchain, and nothing already installed -- which-answered with a usable version -- installs again, per the b647e2e ask).
- `--no-important` or `--no--important`: suppress the default `IMPORTANT.md` print.
- `--start`: use the thin session-open path.
- `--commit "MESSAGE"`: run the commit protocol.
- `--finish ["MESSAGE"]`: run the finish protocol; a message also creates the finish commit.
- `--subagent=DIR`: run a subagent in its own directory.
- `--no-upstream`: skip the upstream check for this run.
- `--domagent-saw`: process a stored upstream-arrival record, inspect the arrival, and remove the blocking tag.
- `--grep='pattern'`: the 0dfda7b ask -- search the repo (or `--cwd=DIR`) without a direct shell command; use this instead of shell grep.
- `--algo-read='pattern'` / `--algo-write='pattern' --in=FILE` / `--algo-append['pattern'] --in=FILE`: the 0dfda7b ask -- print / replace / insert an ALGO.md `####` section (the doc-maintenance lanes).
- `--no-log`: the 4d6f11a ask -- this invocation leaves no `cmd.log` entry.
- `--toolchain=DIR`: the chat ask -- point the LLVM lane at an existing toolchain (for example `/home/mjz/LLVM-23.1.8-Linux-X64/bin`); the pip lane skips its `clang-format` package when the toolchain ships the binary, and the commit-time format pass rides that same binary (the e00fc58 ask); the `MJZ_TOOLCHAIN` env and the saved `graph/test/toolchain.txt` answer too, and a `--toolchain` pass saves the choice (the author's `.gitignore` ruling: the file is not ignored -- the choice can ride the repo).
- `--no-installdeps`: the 94508a6 ask -- `--setup` skips the install lanes (pip / the LLVM deb spell / gdb); the presence probe alone runs.
- `--installdeps`: the 94508a6 ask -- the tool lanes land first, then the plain `--run` commands ride.

`cmd.py` must provide a clear `--help` screen and retain its single-file, SOLID-style structure. Keep each responsibility in its own component, inject dependencies, and avoid local imports. The current responsibilities are `Console`, `CommandLog`, `Children`, `ParkedPool` (with `poll_jobs`), `Upstream`, `Runner`, `Fleet`, `SetupLanes`, `CommitProtocol`, `SubagentSeat`, `GrepSeat`, `AlgoDocSeat`, and `App`.

The wrapper must retain these fixes and behaviors:

- Drain stderr correctly in live mode.
- Show a usage error for `--commit` without a message.
- Make upstream checks branch-aware.
- Deduplicate watch events.
- Stop process groups with `killpg`.
- Return the correct interrupt exit status.
- Kill every spawned child's whole process group on ONE interrupt (nothing orphans), with the polled-wait shape so the main thread always reaches the interrupt door, and force-install the default SIGINT handler so a background spawn context cannot defuse `^C`.
- Skip every install its which-answered usable binary (or importable module) already satisfies, on every install lane -- pip, the LLVM deb spell, the gdb deb spell; the `--toolchain`/`MJZ_TOOLCHAIN`/saved path takes priority over the PATH answer everywhere the two compete (b647e2e + 6bb1977).
- The token economy (the 020dce2 + 2f0f96b + 32d84cf + 52f956f + 029a92b asks): the session store's saw-map dedups the repeated prints -- the upstream quiet line prints once per quiet era (the check, the watch polls and the protocol line ride the same map; arrival reports always ride, they are the content; a merged batch marks the tip so the post-commit check never re-prints it), a subagent's own TRANSIENT `cmd.session.context.json` (its dir, destroyed at the unblocked open, caught by the author's `*.session.context.json` ignore pattern) dedups its block prints (the same arrival shows once; repeat spawns answer ONE short line), the TUI menu prints once + on the explicit empty pick, exactly ONE download-dir listing per protocol run, the single-command `--run` prints no fleet banner/tail (the cmd's own header + exit line answer). THE SEPARATORS (the 52f956f + 029a92b asks): UTF-8 box-drawing -- the rule seat `───`, the banner seat `══`, the numbered separator titles ride the boxed digits ①②③ (boxed() maps 1..20, the log lines stay numeric), the upstream status rides the symbols ⚑ (arrivals) and ○ (quiet).

### Session logging
- `cmd.log` rides TRACKED (the author's own 67c0d47 + bfa95b8 + c6cfecf form -- the 2c42da6 log-local ruling reversed by his own pushes; the finish stages the tracked log's updates, the untrack seat is retired; the `.gitignore` line stays harmless on a tracked file).

### Commit and archive protocol

Run the commit protocol at **every commit** using:

```bash
python3 mjz_lib/graph/test/cmd.py --commit "<message>"
```

The protocol performs all three steps:

1. Fetch upstream and report any added commits, including **only their messages and files changed**.
2. Commit the local working tree.
3. Archive the local repository into `download/`, including `.git`, with the new commit SHA in the archive name. THE 6a8af75 ask: the download dir IS the file delivery archive -- the NEWEST backup PER REPO KEY keeps (the first name component, the 612cd07 grouping), the previous-commit zips + the per-branch siblings sweep (the surviving zip's `.git` carries every branch; the e0745e1 never-sweep rule is retired by the author's own ask -- the newest backup is the mid-session reset's recovery vehicle), and so do the retired archive forms (the plain zip twin, the 7z leftovers, the legacy non-backup `<sha>.zip`). Report the files changed by the commit.

At session end, use:

```bash
python3 mjz_lib/graph/test/cmd.py --finish "<message>"
```

`--finish` combines the commit protocol with session-end work. The session log travels in the finish commit. Its finish sequence is: update the log first, run the requested commands, then commit and check upstream after all other work. Fetch repeatedly until upstream is quiet, refresh the final backup zip at the final SHA (skipped when the newest backup already rides it), then write THE UNION DELIVERY. Repeated finish runs override the one delivery file.

The delivery archives:

- `<name>_<sha>_backup.zip` -- the repo's OWN directory name (never hardcoded, the e0a0073 ask; `String` on this box, `minijzc*` at the vendor seats) with the new commit SHA in the filename, `.git` included, auto-written by EVERY protocol commit; THE 6a8af75 FILE DELIVERY ARCHIVE: the download dir carries only THE delivery file + the NEWEST backup per repo key -- a single repo's per-BRANCH zips collapse (the newest wins, its `.git` carries every branch), the previous-commit + per-branch siblings sweep (the e0745e1 never-sweep rule retired by the author's ask; the newest backup is the recovery vehicle).
- THE UNION DELIVERY (the d0c99f6 + 736e131 asks): ONE file at the finish -- the union of every repo's newest backup zip's contents found in the download dir (N repos with the backup prefix answer the union of their N contents; the commits are fresh, so the union is valid). The 7z form (`delivery.7z`) when py7zr answers, the plain zip form (`delivery.zip`) the fallback, NEVER both forms at once. THE 8010e1f verification seat: the written delivery reopens and every source repo's root + file count verifies (a missing root or a short count is a LOUD failure line, never a silent short delivery).

The plain per-repo `String.zip` output and the per-repo 7z (`String.7z`) are retired. Never include `__pycache__` or Python bytecode caches in any archive.

`--run` may run alongside `--commit`, `--start`, or `--setup` where the wrapper supports parallel execution. The finish family is sequential: log first, run commands, then perform the final commit and upstream check.

### Subagent rules
- the agents write commands with `cmd.py --subagent=DIR`, gives the agent its own working directory.
- The agent writes its log to `DIR/git.log` and must save all work and findings in `DIR/context.md`.
- If upstream changes arrive, it stops the entire agent process group and exit with status, every other subagent is blocked.
- `--no-upstream` skips the upstream check for that run, however ONLY THE AUTHOR can tell when to use it.
- `--domagent-saw` performs the subagent-block wake-up: inspect the recorded change, and allow subagents to unblock on the next spawn.
- The Subagents MUST stop if they are told by cmd that upstream was arrived.
## Documentation responsibilities

- **`ALGO.md`**: Function and algorithm documentation only. Catalog every non-test function in the graph library. For each, describe its purpose, time complexity, strengths, weaknesses, and alignment with the author's style. Identify improvement opportunities for non-test code, including style, time and memory complexity, canonical CSR use, stack/queue use, and extraction or reuse of sub-algorithms. Update it with every code change. Keep it current; do not include session notes, TODO lists, past history, or diff/commit names.
- **`SESSION_SUMMARY.md`**: A self-descriptive summary of the completed session.
- **`IMPORTANT.md`**: Important context and mandatory rules. Add new pitfalls when needed.
- **`CONTINUE.md`**: The next-session state and protocol: current work, remaining gates, and standing rules. Keep the state clear and current.
- **`TODO.md`**: Open action items only. Put general actions first, followed by per-file checkbox entries.
  - Keep only unfinished work.
  - Remove completed, fixed, paid, or retired items; their history belongs in round records or `ALGO.md`.
  - For partially completed items, keep only the unfinished remainder.
  - Verify done-but-unmarked items against the code before trusting the list.
- Every change committed by the author or by you must have a corresponding `ALGO.md` update.

## Code and review standards

- Changes to structs, APIs, and ABI are allowed on the `fix` branch, except for structs that originate outside the `fix` branch.
- Follow the repository's own style, using the author's files on `main` as the primary style reference. Some author-written files are intentionally low-level and may not represent the preferred higher-level style.
- Prefer modern, generic, `version_v`-style, callback-driven code; use indexing and allocation optimizations where appropriate, `constexpr`, and C++20 ranges and views.
- When a CSR representation is needed, reuse the existing CSR implementation.
- When removing unreachable code, empty the file rather than deleting the file itself.
- Review non-test graph-library files routinely and improve their quality without redesigning them away from the author's style.

## Testing, fuzzing, and upstream checks

### Fuzzing and coverage

- Catalog **all non-test functions** in the graph library in `ALGO.md` before reviewing them.
- Write fuzz tests for every graph component that does not already have fuzz coverage.
- Aim for 100% meaningful fuzz coverage of the graph functionality; focus on meaningful behavior rather than superficial line coverage.
- Before each fuzz round, check upstream. Do not retry fuzzing until integration is complete.
- After a compile error or fuzz failure, check upstream before proceeding.
- For long-running work, run independent runners (for example, tests, self-tests, compilation, and builds) in the background where practical. Continue useful work while agents or runners execute; do not wait idle.
- Avoid fuzz runs longer than five minutes unless they are necessary or explicitly requested.

### Required upstream-check points

Check upstream:

- At session start.
- At session end.
- At every commit.
- At every medium or long compile.
- After a compile error or fuzz failure.
- Before every fuzz round.
- Whenever the current state or expected behavior is unclear.

After an upstream arrival, inspect the changes, make the required corrections, and repeat the step loop until no new upstream changes arrive.
 * cmd checks the upstream automatically.

### Git and verification habits

- Run `git log` and read **all commit messages from past 24h** to understand the history and current intent.
- The author may provide an empty commit whose diff message is a prompt; treat it as an instruction to inspect and act on.
- You may commit before verification and amend the commit after verification if needed.
- Ask in the chat UI when a serious ambiguity blocks safe progress. Do not end the session just because clarification is needed.

## Tool installation and test-driver pattern

- Installing or bootstrapping a tool is mandatory when the task requires it.
- In the same session, document the tool's installation path and any workaround in `lessons.md` so future sessions do not have to rediscover it. Summarize the result in `CONTINUE.md`.
- Keep repository test drivers as `.hpp` files only.
- To run a suite, create a three-line `.cpp` wrapper that:
  1. Includes the target header using a true relative or absolute path.
  2. Uses no `-I` flags.
  3. Calls the suite's `run` function.

## Common pitfalls (keep this section concise)

Keep frequent traps here in compact form. Put uncommon traps and their full explanations in `lessons.md`. If a trap repeats, promote it back into this section. Put the newest pitfalls first.

### EVERY COMMAND MUST USE `cmd.py`

A direct shell command bypasses the upstream check, command log, and output-marking behavior. Use `--setup` to open a session, `--finish` to close it, `--commit` for commits, `--intract` for interactive commands, and `--run` for other commands. If a capability is missing, extend the wrapper in the same session; never route around it.

### USE TRUE RELATIVE INCLUDES; NEVER DEPEND ON `-I`

Every quoted include must resolve relative to the file that contains it. For example:

- From `graph_users/`, use `../../csr.hpp`.
- From `graph_fuzz/<family>/`, use `../../../csr.hpp`.

A translation unit anywhere in the repository must be able to include the header without `-I` flags. When adding headers, verify this with a standalone no-`-I` compile.

### WORK IN PARALLEL WHILE AGENTS RUN

Do not wait idle for agents. Use their runtime to work on documentation, fixes, fuzz tests, or verification gates. Keep independent work moving while agents run.

### KEEP LIBRARY COMMENTS MINIMAL

Prefer explanatory names and `requires` clauses that express contracts. Use `ALGO.md` for the function and algorithm catalog. Add code comments only as a last resort; do not use comments where a better name, constraint, or catalog entry can explain the behavior.

### DO NOT ASSUME AUTHOR DRAFTS COMPILE

Author-provided drafts may contain errors, including errors that appear only during template instantiation. Treat the build gate as mandatory. Search for includes of every new file before trusting a green build; an orphan draft may not be reached by any existing gate. Fix issues in the author's style rather than redesigning the code.

### KEEP SESSION DOCUMENTS EASY TO READ

`CONTINUE.md` and `IMPORTANT.md` are read at the start of every session. Keep them concise and easy to scan: state first, short bullets, and a compact ledger. Preserve every requirement; make the format shorter, not the substance. Put detailed explanations of uncommon traps in `lessons.md`.

## Useful commands and compiler flags

Run commands through `cmd.py` as required above.

Format C++ headers and source files with LLVM style:

```bash
python3 mjz_lib/graph/test/cmd.py --run "find mjz_lib -iname '*.hpp' -o -iname '*.cpp' | xargs clang-format -i --style=LLVM"
```

Compiler flags used by the project:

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
