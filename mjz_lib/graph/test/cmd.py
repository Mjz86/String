
#!/usr/bin/env python3
# cmd.py -- THE COMMAND LINE PROTOCOL ( the author 's edb3687 / 2007a27 /
# 9d69053 / ... / 2828243 asks : " you have a script , you give it
# commands , and it executes them , but , in abither thread , it also
# pulls the upstream while they run , or simply after they run ... you
# can take commands if many exist , and run them in pararleel !!! ...
# you also NEED a tool that will fix the braket pitfall !!! , maybe
# showing u where the brakets r via utf8!! " + the e6a4ef6 rider :
# " make a log file cmd.log that u clear with cmd.py every session
# start with cmd.py --start ( pulls the upstream , clears the log )
# which clears the log ( add this to the important md cmd.py section )
# , and cmd.py should log all the commands that were ran in cmd.log "
# + the 7d3be9e mandate : " the cmd.py tool ... shoud be used FOR
# EVERY COMMAND LINE INSTRACTION , if its not powerful enogh it must
# be extended to be powerful enogh then used " + the 57ba525 MERGE-
# THE-TWO plan : " so commit protocol is just another arg/flag of
# cmd.py ... cmd.py --setup starts everyrthing clers the logs ,
# downloads the stuff , cmd.py --commit 'msg' commits , cmd.py
# --finish finishes and creates 7z , but if it had upstream u must
# inspect and continue the loop , finishing multiple times just
# overrides the firts zips " -- the spec rides the docstring verbatim
# below , the implementation under it . the design rulings : the
# upstream lane FETCHES + REPORTS ( the messages + the files changed
# only , the d31a0c1 report shape ) but never MERGES mid-run ( the
# merge is the session driver 's call -- the standing loop inspects
# THEN corrects ) ; the mark pass rides the OUTPUT only , never
# cmd.log ( a log entry must stay the exact command text ) ; the
# commands run in the CALLER 's cwd unless --cwd= moves them ( the
# power seat -- a command that must run elsewhere rides the flag ) ,
# the repo 's own seat resolves from THIS file 's path ( parents [ 3 ] ) .
# THE ELEVENTH-SESSION REFACTOR ( the 5695a51 ask + the chat ask ) :
# the author deleted commit_protocol.py upstream ( the __pycache__
# cure -- a single file imports NOTHING local , so no bytecode cache
# ever lands in graph/test ) , so the ENGINE rides INSIDE this file
# now ( the run_protocol / finish_session seats absorbed as the
# CommitProtocol class ) ; the archive seats : every commit
# auto-archives a per-repo backup zip ( THE 6a8af75 FILE DELIVERY
# ARCHIVE -- the download dir carries the NEWEST backup PER REPO KEY
# only , the previous-commit + per-branch siblings sweep ) + the
# finish unions the repos ' newest backups into THE ONE delivery
# file ( see CommitProtocol ) ; the
# implementation re-cut SOLID ( one job per seat , the seats
# depend on the Console/Log they r GIVEN , the seat table open for
# extension ) + the fixes ( the live-mode stderr drain , the --
# commit-without-message usage error , the branch-aware upstream ,
# the log flood , the interrupt exit ) + the TUI face ( the self-
# explanatory help screen , the seat banners , the boxed output ,
# tty-only styling that degrades to plain ) . THE 61fc779 / effb735
# LIVE ASKS ( landed mid-refactor ) : the --subagent=DIR seat ( the
# separate git.log + the meta_data.txt arrival flag + the context.md
# tell + the stop-on-arrival + the shared flag that blocks every
# other subagent ) + the --no-upstream off-switch ( the flag watch
# still stops a lane-less subagent ) . THE 867c638 RIDER ( the plan 's
# own close ) : --domagent-saw -- the dom 's wake-up seat ( the stored
# record + the fresh inspect + the tag removal , the subagents
# unblocked at the next spawn ) . THE 0dfda7b ASK GREW THE JSON
# CATALOG : --grep ( the repo search WITHOUT a shell-out ) + the
# algo.json seats ( --algo-read / --algo-get / --algo-list / --algo-
# fields on the read side ; --algo-set / --algo-new / --algo-append /
# --algo-del / --algo-bulk + the repeatable --kv riders on the write
# side ; --algo-check the lint ) -- every edit of the catalog rides
# the seats , the raw file never opens ) + --no-log ( the logging
# off-switch for the ONE invocation ) .
# THE 2df0584 ASK : the upstream lane ALWAYS rides -- the immediate
# FIRST check in PAR with the seat ( the watch thread 's opening poll ,
# no delay ) , the DELAYED polls after , the POST-seat checks ( the
# commit + the setup seats answer with one ; the finish family 's own
# loop-until-quiet already is one ) , + the CONSECUTIVE-CHECK
# accumulation ( the last-REPORTED origin tip persists -- two arrivals
# at two checkpoints answer as two reports , a merged batch never re-
# prints ) .
# THE CHAT + b03a389 + 9e67de1 + 1a03567 + dab70b6 ROUND ( the EXTREME
# token economy + the run shape + the domsaw refresh ) : the run block
# is ` ⑤ <output> ⑤ ` + ` ⑤exit % ( %s ) ` , WHOLE + ATOMIC ( the
# Console.block seat -- a parallel fleet never interleaves ) , the
# command text never echoes on the console ( the caller just said it --
# cmd.log + the --out file keep the record ) ; the subagent tell rides
# ONCE per agent era ( the seat 's own session json : told + the main
# store 's session stamp ; the repeat spawns answer ONE short line ) ;
# THE dab70b6 REGISTRY -- the subagent dirs ride the main session
# store , the --domagent-saw sweep deletes the seat jsons + clears the
# entries ( the subagents reset AS FRESH ) ; the tool saves its own run
# record into the seat 's context.md ( the numbers survive a
# save-nothing agent ) ; the reports ' diffstats cap at 60 file lines
# ( the snapshot-commit flood dies ) ; every message cut lean.
# THE 4d2ed4d / 853dd25 / 6b0e997 ROUND ( the seat lifecycle ) :
# --subsetup=DIR generates the subagent 's OWN thin wrapper ( the
# parameterized engine import + the seat baked in -- the agent never
# spells --subagent ) + the worktree DIR/wt on branch sub/<name> ( its
# --commit / --finish ride THAT branch -- never the fetch-merge , never
# the archive seats ) ; --suspend = the blocked agent 's context save ;
# --subkill=DIR = the parent 's hard kill ; a sub finish merges back +
# tears down -- after the session only the original branches + files
# remain .
# THE b84a414 / ac51129 / 21e2639 LIVE ROUND ( the finish-keeps ruling )
# : the sub --finish DELETES NOTHING ( the produced files + the git
# thingy stay -- the dom may inspect them ) ; --subkill=DIR [ ... ]
# removes the git stuff + the wrapper ( the seat files -- context , log ,
# the rest -- stay ) ; --subclear=DIR [ ... ] kills + clears the whole
# dir ; the --subagent CLI spelling RETIRED ( the wrapper 's baked
# seat is the only door -- the internal redirect stays ) .
# THE 9594ca0 / 5c198f8 / 41f6fed ROUND ( the opened wrapper ) : the
# NON-ADMIN seats ride the generated wrapper too ( --bg / --bg-log /
# --grep / --intract + the --run riders --live / --mark / --cwd /
# --out / --err ) ; the seat 's --help prints ONLY its own screen ,
# the subsetup meta + the tell guide the usage ( EVERY command through
# the wrapper ) ; the bg lane 's files land in the SEAT dir ( the
# agents-directory form ) ; the reads stay lean ( the token ask :
# concise ESPECIALLY with subagents ) .
"""
TODO:
 maybe the script can automate all kinds of stuff ? like u check upstream all the time and do 7z , or   update session summary , maybe a new script file / arg can help that,  hmmm , what stuff is tedious and repetitive? is clang/7z install? covrage? fuzzing? debug?   a single command can both fuzz and run fetch in background !! , so the idea is this , you have a script , you give it commands , and it executes thwm , but , in abither thread , it also pulls the upstream while they run , or simply after they run , YES !! thats it ,  you run the command with just the wrapper , the command being a string arg , and the wrapper automates all the tedious tasks , OH!! you can take commands if many exist , and run them in pararleel !!! , yes , this will be very helpful , OH , i know , you also NEED a tool that will fix the braket pitfall !!! , maybe showing u where the brakets r via utf8!! , so , read file or grep or whatever goes through this and it turns all brakets into utf8 symbols u know replace brakets!!

 write the script that does tha here

 --out=file
  the output of the commands , if not specified its std out  , each command gets its own ----- boxed view

 --err=file
  the output of the command's errors , if not specified its std out

 --run "command"...
 runs commands in par , also the upstream loop in par


 --mark="utf8-marker"
 filters all ansi like brakets to utf8 marker symbols when showing/writing output


  --live
   instread of the txt coming out clean into --- boxes ,  its pulled and shown as the commands run ,
    each new result starts with a  --- <cmd index> ---


    no args just  checks the upstream



    --setup
   sets up clang,clang-format,gcc,git,gcov,7z and other tools in par
   -- the b647e2e ask : everything already installed + which-answered
   with a usable version needs no new install


   --start   ( the e6a4ef6 rider )
   the session open : pulls the upstream ( the fetch + the report ) ,
   clears cmd.log , logs itself -- every session STARTS here

 --commit "the message" ( the 57ba525 MERGE-THE-TWO ask )
   THE COMMIT PROTOCOL as a flag : the three-in-one ( the fetch +
   the report + the merge / the clang-format pass + the commit / the
   sha-postfixed backup zip + the pattern sweep ) -- commit_protocol.py
   is the engine , cmd.py is the only door

 --finish ["the message"] ( the 57ba525 plan + the 06ba34a rider )
   the session-end seat : the fetch loop until quiet + the final backup
   refresh + THE UNION DELIVERY ( see _union_delivery -- the one
   delivery file over the sibling repos ' newest backups ) ; a message
   makes it a COMMIT seat too --
   the log ( cmd.log ) rides TRACKED ( the author 's own 67c0d47 +
   bfa95b8 + c6cfecf form -- the 2c42da6 log-local ruling reversed ,
   the finish keeps the tracked file , the gitignore line stays
   harmless on it ) ; rides WITH --commit as
   its rider flag

 --cwd=dir ( the power seat )
   the seat a command that must run ELSEWHERE rides -- the fleet
   spawns in that dir instead of the caller 's

 --intract='command' ( the 10719c2 ask )
   ONE interactive command ( not many -- the single child owns the
   stdin forward ) : the stdin forwards to the child + the output
   streams live ; the upstream lane rides alongside

 ( the 06ba34a rider ) --run rides ALONG --commit / --start /
   --setup : the commands run in PAR while the seat runs ( the
   fleet 's own upstream lane rides too ) ; the FINISH family is
   the exception ( the 364f3cd rider ) : the log entry rides FIRST ,
   then the commands run , and AFTER EVERYTHING the commit + the
   upstream check fire -- the finish 's commit then carries the whole
   log ( the finish 's own entry + every command 's )

 --grep 'pattern' ( the 0dfda7b ask )
   the repo grep WITHOUT a shell-out -- a plain-python recursive
   regex search under the caller 's cwd ( --cwd= scopes the root ) ,
   the walk skips .git / __pycache__ / the non-text files , every
   match prints as path : line-no : text ( 0 matches answers 1 , the
   grep convention )

 --algo-read 'pattern' / --algo-get 'name' / --algo-list [ 'pattern' ]
   THE JSON CATALOG SEATS over algo.json ( every entry one function )
   : the read lanes -- read prints every entry whose name / aka / file /
   summary / task matches the regex ; get prints the one entry ( the
   exact name or the unique prefix ) ; list prints the compact index
   ( name + the file:lines anchor , the pattern optional ) .
 --algo-fields              the schema cheat sheet : the fields + the
   payload forms
 --algo-set 'name' / --algo-new 'name' --kv / --in=FILE
   THE WRITE LANES ( the variety of ways to set each function 's info )
   : set updates the EXISTING entry ( the typo guard ) , new creates
   it ; the payload lands per field through the REPEATABLE --kv
   riders ( --kv 'summary=...' --kv 'complexity=...' ) OR the --in=FILE
   json object ( the fields present get set ) , both combined at will
   . --algo-append 'name.field' --in=FILE appends the raw text to one
   field ; --algo-del removes the entry ; --algo-bulk --in=FILE
   imports the json array ( each entry set-or-new ) . the writes land
   through the tmp+replace spell ( the file never half-writes )
 --algo-check              the catalog lint : the schema completeness +
   the no-history patterns + the anchor bounds

 --no-log ( the 4d6f11a ask )
   THIS invocation leaves no cmd.log entry ( logging off for the one
   command -- " becue of reasons " , the caller 's own )

 the upstream lane ( the 2df0584 ask )
   EVERY seat rides the lane : the immediate FIRST check in PAR with
   the seat ( no delay ) , the delayed polls after ; the commit + the
   setup seats answer with a POST-seat check ( the finish family 's
   own loop-until-quiet IS its post-seat check ) ; the consecutive
   checks do not override one another -- the last-REPORTED origin tip
   persists between invocations ( two arrivals at two checkpoints =
   two reports , each its own delta )

"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import threading
import time
import zipfile
from concurrent.futures import ThreadPoolExecutor, wait as futures_wait
from dataclasses import dataclass, field
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]      # .../graph/test -> the repo root
REPO_NAME = REPO.name            # the e0a0073 ask : the archive names ride the DIRECTORY ( never hardcoded -- the same tool serves the minijzc vendor seats )
CMD_LOG = Path(__file__).resolve().parent / "cmd.log"   # the 4da1360 ask : the log rides graph/test , beside the tool
TOOLCHAIN_FILE = Path(__file__).resolve().parent / "toolchain.txt"   # the SAVED existing-toolchain dir ( the author 's .gitignore ruling : UN-ignored , the choice can ride the repo )
IMPORTANT_MD = Path(__file__).resolve().parent / "IMPORTANT.md"
ALGO_JSON = Path(__file__).resolve().parent / "algo.json"   # the algo catalog ( THE JSON -- the --algo-* seats own every edit )
UPSTREAM_POLL_SECS = 20.0
FLAG_POLL_SECS = 5.0                            # the local flag stat ( no network )
DEFAULT_MARK = "【】"                            # the 【】 pair
DEFAULT_VENV_BIN = "/home/z/.venv/bin"
DOWNLOAD = REPO.parent / "download"


def _resolve_download():
    """THE DOWNLOAD-BOX DISCOVERY ( the author 's 1cd0714-2 catch : " the
    auto backup zip doesnt show in the dowaload box anymore " ) : the
    LLM backend moved its delivery face -- the chat session 's own
    workspace ( a dir holding BOTH upload/ + download/ ) is the ONLY
    place the author can pull from , the old REPO.parent/download
    lands on the box-local disk where nothing arrives . the seats :
    ( 1 ) the MJZ_DOWNLOAD_DIR env override , ( 2 ) the workspace
    discovery over the repo 's OWN ancestors ( the intended flow :
    the repo cloned INTO the workspace ) , ( 3 ) the single
    /home/z/projects/*/ workspace ( this box 's face , unambiguous ) ,
    ( 4 ) the legacy REPO.parent / download ."""
    env = os.environ.get("MJZ_DOWNLOAD_DIR")
    if env:
        return Path(env)
    for probe in (REPO, Path(__file__).resolve()):
        for parent in probe.resolve().parents:
            if (parent / "upload").is_dir() and (parent / "download").is_dir():
                return parent / "download"
    try:
        ws = [p for p in Path("/home/z/projects").glob("*/download")
              if (p.parent / "upload").is_dir()]
        if len(ws) == 1:
            return ws[0]
    except OSError:
        pass
    return REPO.parent / "download"


DOWNLOAD = _resolve_download()

# the 61fc779 / effb735 asks -- the subagent coordination seats
SUBAGENT_STOP = 75                              # the arrival-stop exit code
SUBAGENT_LOG = "git.log"                       # the separate log ( the ask 's own name )
SUBAGENT_FLAG = "meta_data.txt"                # the arrival flag
SUBAGENT_CONTEXT= "context.md"     # the save-all-you-do file
SUBAGENT_SESSION_CONTEXT = "context.session.md"               
SUBAGENT_SESSION = "cmd.session.context.json"    # the 2f0f96b ask : the subagent 's OWN session json ( TRANSIENT -- created at the seat , destroyed at the unblocked open -- NOT a permanent one ; the author 's eb0ab1b ` *.session.context.json ` ignore pattern catches it wherever the dir lands )
SHARED_FLAG = REPO / SUBAGENT_FLAG               # the shared block ( every subagent )

# the 4d2ed4d asks -- THE SEAT LIFECYCLE : the generated thin wrapper +
# the worktree/branch thingy ( " a git directory/branch thingy would get
# created for the subagents work , and commit finish and other stuff
# would work on that " ) + suspend + subkill
SUB_PREFIX = "sub/"                              # the subagent branch namespace
SUB_WORKTREE = "wt"                              # the seat 's worktree ( its own checkout )

# THE GENERATED WRAPPER ( his design verbatim : " the sub/cmd.py should be
# generated by the main cmd.py and as a result the main one can make the
# generated code import it as a pacakge and only a thin wrapper would be
# needed in the sub one , plus the prameterized-generted import path that
# redirects to cmd " ) -- the engine stays the ONE file in graph/test ,
# the seat redirects in through the parameterized path ( the
# dont_write_bytecode line holds the no-__pycache__ rule through the
# import )
SUB_WRAPPER = '''#!/usr/bin/env python3
# cmd.py -- THE SUBAGENT 's THIN WRAPPER ( generated by cmd.py --subsetup ,
# the 4d2ed4d ask ) : the engine stays the ONE file in graph/test -- this
# seat only redirects into it ; the seat is baked in ( --subagent never
# rides ) ; the worktree wt/ rides branch %(branch)s -- --run / --bg /
# --bg-log / --grep / --intract / --commit / --finish ride it ( the
# 9594ca0 opened seats ) ; --suspend saves the context after a block , the
# return rides the summoner ( end the run + report -- never probe or wait )
import sys
sys.dont_write_bytecode = True          # no __pycache__ ever lands beside the engine
sys.path.insert(0, r"%(engine)s")       # the parameterized import path
import cmd as _engine                   # the big context
sys.exit(_engine.main(sys.argv[1:], seat=r"%(dir)s"))
'''


# ================================================================ the display
# ( SRP : the Console owns ONLY the showing -- every other seat is
# GIVEN one ; DIP : the seats depend on this abstraction , never on
# print itself -- any stream-shaped twin substitutes )


class Console:
    """the TUI face -- thread-safe lines , the UTF-8 rule shape ( THE
    52f956f ASK : the separators ride the box-drawing chars -- they r
    not in commands or text so NOTICIBLE + they r SHORT ) , the
    optional tty styling ( a piped stream gets the plain text , the
    NO_COLOR env turns the styling off -- the boxed shape stays )"""

    RULE = "───"      # the 52f956f ask : the light rule seat ( short + never in command output )
    BANNER = "══"     # the 52f956f ask : the heavy section seat

    def __init__(self, stream=None):
        self.stream = stream or sys.stdout
        self.lock = threading.Lock()
        self._status_len = 0                # the live ticker 's standing line
        plain = not (hasattr(self.stream, "isatty") and
                     self.stream.isatty() and
                     "NO_COLOR" not in os.environ)
        self.bold = "" if plain else "\033[1m"
        self.dim = "" if plain else "\033[2m"
        self.reset = "" if plain else "\033[0m"

    def line(self, text="", style=None):
        """one line at a time , never interleaved ; a standing status line
        ( the download ticker ) erases FIRST so no real line rides it"""
        with self.lock:
            if self._status_len:
                self.stream.write("\r" + " " * self._status_len + "\r")
                self._status_len = 0
            self.stream.write(("%s%s%s\n" % (style, text, self.reset))
                              if style else (text + "\n"))
            self.stream.flush()

    def rule(self, title):
        self.line("%s %s %s" % (self.RULE, title, self.RULE), self.bold)

    def meta(self, text):
        """the quiet status line -- the paren form , dimmed on a tty"""
        self.line(text, self.dim)

    def block(self, lines):
        """THE CHAT ASK ( the transactional separators ) : the WHOLE answer
        lands under ONE lock hold -- a fleet 's parallel commands can never
        interleave a header into another command 's echoes ( the block is
        the unit , the unit is atomic )"""
        with self.lock:
            if self._status_len:
                self.stream.write("\r" + " " * self._status_len + "\r")
                self._status_len = 0
            self.stream.write("\n".join(lines) + "\n")
            self.stream.flush()

    def banner(self, title):
        self.line("")
        self.line("%s %s %s" % (self.BANNER, title, self.BANNER), self.bold)

    def status(self, text):
        """the ONE live line ( the download-progress ask ) : the \\r rewrite
        + the padded erase on a TTY ( the shorter successor erases ) ; a
        piped stream gets NOTHING ( the boxed end view carries the record )"""
        if not (hasattr(self.stream, "isatty") and self.stream.isatty()):
            return
        with self.lock:
            shown = text[:110]
            pad = max(len(shown), self._status_len)
            self.stream.write("\r" + shown.ljust(pad))
            self._status_len = pad
            self.stream.flush()

    def status_end(self):
        """close the live status line ( the erase + the reset )"""
        if not (hasattr(self.stream, "isatty") and self.stream.isatty()):
            return
        with self.lock:
            if self._status_len:
                self.stream.write("\r" + " " * self._status_len + "\r")
                self._status_len = 0
            self.stream.flush()


class NullConsole(Console):
    """the quiet twin -- a seat that must stay silent swaps the Console
    for THIS ( the LSP seat : every method the real one answers )"""

    def line(self, text="", style=None):
        pass

    def status(self, text):
        pass

    def status_end(self):
        pass


class StampConsole(Console):
    """the 845a31a ask : EVERY line carries the time stamp -- the auto-
    backup log 's repetitive zipped line gains the when ( the loop hands
    THIS to the archive seat ; the loop 's own notes stamp the same way )"""

    def line(self, text="", style=None):
        super().line(time.strftime("%Y-%m-%d %H:%M:%S ") + text, style)


# ================================================================== the log
# ( SRP : the CommandLog owns ONLY the cmd.log record -- the exact
# command text , the stamp ; the mark pass NEVER rides it )


class CommandLog:
    """cmd.log -- every command + every upstream answer lands here ( the
    e6a4ef6 ask ) ; the mark pass NEVER rides the log ( the entry must
    stay the exact command text ) ; the lock keeps the fleet 's threads
    from interleaving their entries ; THE ed65f7e + a776f4c ASKS : the
    FIRST line is the JSON HEADER -- ` header_end ` names the header 's
    line count so a JSON parser reads EXACTLY the header and never the
    entries ; the header stores the what-has-been-said state ( the
    context-window economy -- a re-read of line one answers the
    session-so-far )"""

    def __init__(self, path=CMD_LOG):
        self.path = Path(path)
        self.lock = threading.Lock()

    def header(self, note=""):
        """the JSON state line : header_end ( where the header ends -- the
        parser stops there ) , the time , the repo , the branch , the tip"""
        branch = git_branch(REPO)
        tip = git(REPO, "log", "-1", "--oneline").stdout.strip()[:80]
        state = {"header_end": 1,
                 "time": time.strftime("%Y-%m-%d %H:%M:%S"),
                 "repo": REPO_NAME, "branch": branch, "tip": tip}
        if note:
            state["note"] = note
        return json.dumps(state, ensure_ascii=False, sort_keys=True)

    def append(self, text):
        stamp = time.strftime("%Y-%m-%d %H:%M:%S")
        with self.lock:
            fresh = not self.path.exists()
            with open(self.path, "a", encoding="utf-8") as f:
                if fresh:                 # the subagent log 's first entry
                    f.write(self.header() + "\n")   # rides the header too
                f.write("%s | %s\n" % (stamp, text))

    def clear(self):
        with self.lock:
            self.path.write_text(self.header() + "\n", encoding="utf-8")


class NullCommandLog(CommandLog):
    """the --no-log twin ( the 4d6f11a ask ) : logging off for the ONE
    invocation -- every append/clear answers nothing ( the LSP seat : a
    seat that must leave no entry swaps the CommandLog for THIS )"""

    def append(self, text):
        pass

    def clear(self):
        pass


# ============================================================== the mark seat


def mark_pair(value):
    """the --mark value -> the ( open , close ) pair : two chars give the
    pair , one char marks both sides , the default is the 【】 pair"""
    value = value or DEFAULT_MARK
    if len(value) >= 2:
        return value[0], value[1]
    return value, value


def boxed(n):
    """THE 029a92b ASK ( the separator riders ) : the numbers in the
    separator titles ride the BOXED DIGITS ( ① .. ⑳ ) -- one visible
    char per index ( ' ------- 12 ------- ' becomes ' ①② ' ) ; an
    out-of-range index keeps the plain digit ; the LOG lines stay
    numeric ( the grep-able record )"""
    return chr(0x2460 + n - 1) if 1 <= n <= 20 else str(n)


def mark_text(text, pair):
    """the braket pitfall cure ( the OUTPUT-DISPLAY BRACKET-EATER ) : every
    [ and ] in the shown/written output becomes a utf8 marker symbol ,
    so the display layer can not eat a braket silently -- the eaten seat
    SHOWS as a visible marker"""
    if not pair:
        return text
    return text.replace("[", pair[0]).replace("]", pair[1])


STAT_CAP = 60
_STAT_LINE = re.compile(r"^ [^|]+ \| +\d+ +[+-]*$")


def trim_report(text, cap=STAT_CAP):
    """THE b03a389 + 9e67de1 + 1a03567 ASKS ( the EXTREME token round ) : a
    report 's per-commit diffstat caps at STAT_CAP file lines -- a snapshot
    commit 's 500-line flood dies ; the files-changed summary line + the
    ask message always ride ; the full list stays one
    ` --run "git log --stat ..." ` away"""
    out, n, dropped = [], 0, 0
    for line in text.splitlines():
        if _STAT_LINE.match(line):
            n += 1
            if n <= cap:
                out.append(line)
            else:
                dropped += 1
            continue
        if dropped:
            out.append(" ... +%d more file(s)" % dropped)
            dropped = 0
        if line.startswith("==="):
            n = 0
        out.append(line)
    if dropped:
        out.append(" ... +%d more file(s)" % dropped)
    return "\n".join(out)


# ============================================================= the git seat


def git(repo, *args):
    """the one git door -- every git call rides it ( the caller reads
    .stdout / .stderr / .returncode itself )"""
    return subprocess.run(["git", *args], cwd=str(repo), capture_output=True,
                           text=True)


def git_fetch(repo, timeout=90):
    """the bounded fetch ( the 86777a0 + 2170151 riders -- the 120s stall
    seat : a slow network never parks the lane ; the timeout answers a
    failed result whose stderr carries the why , so the seats read it as
    a fetch failure , never as a stall )"""
    try:
        return subprocess.run(["git", "fetch", "origin"], cwd=str(repo),
                              capture_output=True, text=True,
                              timeout=timeout)
    except subprocess.TimeoutExpired:
        return subprocess.CompletedProcess(
            ["git", "fetch", "origin"], 124, stdout="",
            stderr=("the fetch timed out at %ss ( the slow-network seat -- "
                    "the lane continues on the local state )") % timeout)


def git_branch(repo, fallback="fix"):
    """the current branch ( the upstream lane answers origin/<branch> -- a
    detached HEAD rides the fallback )"""
    name = git(repo, "rev-parse", "--abbrev-ref", "HEAD").stdout.strip()
    return name if name and name != "HEAD" else fallback


# -------------------------------------------------------- the children seat
# ( the chat ask : " can it kill with one ^c " -- the OLD interrupt door
#   caught the KeyboardInterrupt + os._exit ( 130 ) 'd while the
#   start_new_session children kept running : a DETACHED child survives
#   its parent 's death , so the ^C orphaned the curls + the compilers ;
#   each extra ^C killed only the ONE child then in the tty 's foreground
#   group , + the pool 's shutdown-wait parked the exit behind the very
#   children the author wanted dead . EVERY spawn now lands in ONE
#   registry + the door killpg 's them ALL before the hard exit )


class Children:
    """the one-^C registry : every spawned child registers at spawn +
    leaves at close ; the interrupt door killpg 's every live WHOLE group
    ( start_new_session makes each child its own group leader -- killpg
    takes the tree ) ; the interrupted flag closes the spawn-window race
    ( a lane about to spawn checks it first , so nothing slips in behind
    the sweep )"""

    def __init__(self):
        self.lock = threading.Lock()
        self.procs = set()
        self.interrupted = False

    def track(self, proc):
        with self.lock:
            self.procs.add(proc)

    def untrack(self, proc):
        with self.lock:
            self.procs.discard(proc)

    def kill_all(self):
        """the sweep : SIGTERM every live child 's whole process group"""
        self.interrupted = True
        with self.lock:
            live = list(self.procs)
        for proc in live:
            try:
                os.killpg(proc.pid, signal.SIGTERM)
            except Exception:
                try:
                    proc.terminate()
                except Exception:
                    pass


CHILDREN = Children()


def tracked_popen(command, cwd=None, env=None):
    """the registered spawn ( the one-^C seat ) : the child rides its OWN
    process group + the Children registry ; the interrupted guard refuses
    a spawn behind the sweep 's back ; a list rides argv , a string rides
    the shell -- the caller reads the pipes after"""
    if CHILDREN.interrupted:
        return None
    proc = subprocess.Popen(
        command, shell=isinstance(command, str), text=True, cwd=cwd,
        env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        start_new_session=True)
    CHILDREN.track(proc)
    return proc


def tracked_run(command, cwd=None, env=None):
    """tracked_popen + communicate + untrack -> ( code , out , err ) ; the
    interrupted answer is ( 130 , "" , "" )"""
    proc = tracked_popen(command, cwd=cwd, env=env)
    if proc is None:
        return 130, "", ""
    try:
        out, err = proc.communicate()
        return proc.returncode, out or "", err or ""
    finally:
        CHILDREN.untrack(proc)


# ------------------------------- the pooled seats ' shared interrupt shape
# ( the 168e16e review ask -- solid + maintainable + extendable : the
#   interrupt-safe pool shape was hand-copied per seat , + the ONE seat
#   that skipped the polled half ( the fleet 's untimed result ( ) ) sat
#   through a whole sleep-60 while the SIGINT flag went unseen -- the
#   shape lives HERE now , a new seat cannot forget either half )


class ParkedPool:
    """the interrupt-safe pool ( the one-^C shape ) : owns the KeyboardInterrupt
    sweep -- kill_all + the wait=False shutdown -- so every pooled seat
    shares ONE exit path ; the POLLED wait rides poll_jobs , the
    parked-main-thread trap cannot return"""

    def __init__(self, workers):
        self.pool = ThreadPoolExecutor(max_workers=workers)

    def __enter__(self):
        return self.pool

    def __exit__(self, exc_type, exc, tb):
        if exc_type is KeyboardInterrupt:
            CHILDREN.kill_all()
        self.pool.shutdown(wait=not CHILDREN.interrupted)
        return False


def poll_jobs(jobs, tick=None, poll=0.4):
    """the POLLED wait ( the parked-main-thread cure ) : yields each
    COMPLETED future in drain order -- never an untimed result ( ) ( a
    main thread parked on a Condition never sees the SIGINT flag , the
    sweep would never fire ) ; the tick rides every poll ( the setup
    ticker 's own seat )"""
    jobs = list(jobs)
    while jobs:
        done, _ = futures_wait(jobs, timeout=poll)
        if tick is not None:
            tick()
        for job in done:
            jobs.remove(job)
            yield job


# ---------------------------------------------------------- the upstream lane


UPSTREAM_SEEN = Path("/tmp/mjz_cmd_upstream_seen")
# the 2df0584 ask : the consecutive checks must not override one
# another -- the last-REPORTED origin tip persists between invocations
# so each report shows ONLY its own delta ( two arrivals at two
# checkpoints = two reports ; a merged batch never re-prints ) . the
# state is box-local : a reset re-prints the unmerged tip once , harmless.


class Upstream:
    """the fetch + the report seat ( never a MERGE mid-run -- the session
    driver inspects THEN corrects ) ; the watch() form is the abither
    thread 's own loop -- the immediate FIRST check ( no delay ) , the
    delayed polls after ( the 2df0584 ask )"""

    def __init__(self, repo, console, log):
        self.repo = repo
        self.console = console
        self.log = log

    def _range_args(self, branch):
        """the report range : the persisted last-reported tip .. origin when
        the state exists ( the delta seat -- consecutive checks do not
        override ) , the full HEAD .. origin otherwise"""
        args = ["HEAD..origin/%s" % branch]
        if UPSTREAM_SEEN.exists():
            seen = UPSTREAM_SEEN.read_text(encoding="utf-8").strip()
            if seen:
                probe = git(self.repo, "merge-base", "--is-ancestor", seen,
                            "origin/%s" % branch)
                if probe.returncode == 0:
                    args = ["%s..origin/%s" % (seen, branch)]
        return args

    def _mark_seen(self, branch):
        """record the reported tip ( the single seat every report rides --
        the watch 's + the check 's reports both pass here ) ; THE 2f0f96b
        TOKEN ECONOMY : the arrival also rides the session store 's
        saw-map -- the next quiet prints ONCE ( the state change ) , the
        quiet repeats stay silent"""
        mark_upstream_seen(self.repo)

    def _fetch_report(self):
        """the pure poll : fetch + the report text ( the '' when quiet , the
        None when the fetch itself failed )"""
        fetch = git_fetch(self.repo)
        if fetch.returncode != 0:
            return None
        branch = git_branch(self.repo)
        report = git(self.repo, "log", *self._range_args(branch), "--stat",
                     "--format=%n=== %h %ad ===%n%s", "--date=short")
        text = report.stdout.strip()
        if not [l for l in text.splitlines() if l.startswith("===")]:
            return ""
        return text

    def _show_report(self, report, show=True):
        commits = [l for l in report.splitlines() if l.startswith("===")]
        if show:      # THE 8cd1a69 ASK : the sub seats ride BLIND -- the
            self.console.rule("⚑ upstream : %d new" % len(commits))   # agent
            for line in trim_report(report).splitlines():              # is NOT
                self.console.line(line)                                 # told what
        self.log.append("upstream : %d new ( the report above )" % len(commits))
        self._mark_seen(git_branch(self.repo))

    def check(self, log_quiet=True, show=True):
        """one fetch + the d31a0c1-shaped report ( the messages + the files
        changed only ) ; returns the report text when new commits arrived
        ( "" when quiet ) ; the fetch failure is REPORTED , never mistaken
        for ' quiet ' ; a quiet answer also CLEARS the shared subagent
        flag ( the 61fc779 ask -- the standing loop landed , the block
        lifts ) ; THE 8cd1a69 ASK : show=False is the sub seats ' BLIND
        form -- the arrival is detected + logged , the agent is never
        told what arrived ( the block note alone answers )"""
        fetch = git_fetch(self.repo)
        if fetch.returncode != 0:
            why = (fetch.stderr.strip().splitlines() or [""])[0][:160]
            self.console.meta("( the fetch FAILED : %s )" % why)
            self.log.append("upstream : the fetch failed")
            return ""
        branch = git_branch(self.repo)
        report = git(self.repo, "log", *self._range_args(branch), "--stat",
                     "--format=%n=== %h %ad ===%n%s", "--date=short")
        text = report.stdout.strip()
        commits = [l for l in text.splitlines() if l.startswith("===")]
        if not commits:
            # THE 020dce2 + 2f0f96b ASKS ( the token economy ) : the
            # quiet line prints ONLY on the state CHANGE ( the first
            # quiet after an arrival era -- or once per session when
            # the store stands fresh ) , the quiet repeats stay SILENT
            if session_saw("upstream") != "quiet":
                session_saw("upstream", "quiet")
                self.console.meta("( ○ upstream quiet )")
                if log_quiet:
                    self.log.append("upstream : nothing new")
            if SHARED_FLAG.exists():
                SHARED_FLAG.unlink()
                self.console.line("( the shared flag cleared -- the block lifts )")
            return ""
        if show:      # THE 8cd1a69 ASK : the blind form never prints the
            self.console.rule("⚑ upstream : %d new" % len(commits))  # report
            for line in trim_report(text).splitlines():
                self.console.line(line)
        self.log.append("upstream : %d new ( the report above )" % len(commits))
        self._mark_seen(branch)
        return text

    def watch(self, stop_event, poll=UPSTREAM_POLL_SECS, on_arrival=None,
              show=True):
        """the abither thread : the fetch rides WHILE the commands run , and
        ONE more after they finish ( ' or simply after they run ' ) ; the
        SAME report never re-prints ( the dedup seat -- the 20s poll would
        show an unchanged arrival batch twice otherwise ) ; on_arrival (
        the 61fc779 ask ) fires the moment a NEW arrival lands -- the
        subagent seats point it at the flag write + the fleet halt ; a LATE
        arrival ( after the commands ) still fires it ( the flag outlives
        the run ) ; THE 8cd1a69 ASK : show=False is the sub seats ' BLIND
        form -- the agent is never told what arrived"""
        polls, seen, last = 0, False, ""
        while not stop_event.is_set():
            polls += 1
            report = self._fetch_report()
            if report is None:
                self.console.meta("( the poll fetch FAILED -- the lane rides on )")
            elif report and report != last:
                last, seen = report, True
                self._show_report(report, show)
                if on_arrival is not None:
                    on_arrival(report)
            elif not report:
                # THE 2f0f96b TOKEN ECONOMY : the per-poll quiet meta
                # dies on the repeats ( the session store 's saw-map )
                if session_saw("upstream") != "quiet":
                    session_saw("upstream", "quiet")
                    self.console.meta("( ○ upstream quiet )")
            if stop_event.wait(poll):
                break
        if not seen:
            report = self._fetch_report()
            if report:
                self._show_report(report, show)
                if on_arrival is not None:
                    on_arrival(report)
        if not seen:
            self.log.append("upstream : quiet over %d poll(s)" % polls)
        return seen


# ------------------------------------------------------------- the cmd lanes
# ( SRP : the Runner owns ONE command end-to-end -- the boxed view , the
# live stream , the mark pass , the out/err files , the log entry )


@dataclass
class Options:
    """the parsed argv -- every seat reads its own fields off THIS ( the
    Cli seat builds it , nobody re-parses )"""
    run: list = field(default_factory=list)
    out: str = None
    err: str = None
    mark: str = None
    live: bool = False
    start: bool = False
    setup: bool = False
    commit: str = None
    finish: str = None          # None = no finish , "" = --finish w/o msg
    merge: str = None           # the 86777a0 rider : the --merge family ( "" = auto )
    cwd: str = None
    no_important: bool = False
    help: bool = False
    subagent: str = None         # INTERNAL : the seat dir ( the wrapper 's redirect fills it -- the ac51129 ask retired the CLI spelling )
    no_upstream: bool = False    # the 61fc779 ask : the lane off-switch
    domagent_saw: bool = False   # the 867c638 ask : the dom 's wake-up seat
    subsetup: str = None         # the 4d2ed4d ask : generate the seat ( the wrapper + wt + branch )
    subkill: list = None         # the 4d2ed4d + ac51129 asks : the parent 's hard kill ( the unmerged drop , repeatable )
    subclear: list = None       # the ac51129 ask : the kill + the clear ( the whole seat dir dies , repeatable )
    suspend: bool = False        # the 4d2ed4d ask : the blocked agent 's context save
    intract: str = None          # the 10719c2 ask : the ONE interactive command
    grep: str = None             # the 0dfda7b ask : the repo search seat
    new_todo: str = None         # the 4db15ad ask : the TODO.md add lane
    del_todo: str = None         # the 4db15ad ask : the TODO.md remove lane
    next_task: bool = False      # the d54b798 ask : print the queue head
    set_task: str = None         # the d54b798 ask : queue one task
    set_tasks: list = None       # the d54b798 ask : queue a batch ( ordered )
    set_all_tasks: list = None   # the d54b798 ask : REPLACE the queue ( ordered )
    del_task: str = None         # the d54b798 ask : unqueue ( index or regex )
    add_note: str = None         # the 418713d ask : a cross-session note
    note_at: str = None          # the 418713d ask : the note 's location anchor
    view_notes: str = None       # the 418713d ask : print the notes store
    del_note: str = None         # the 418713d ask : remove matching notes
    reset_notes: bool = False    # the 418713d ask : clear the notes store
    bg: str = None               # the b3a5dd1 ask : the detached run lane
    bg_log: bool = False         # the b3a5dd1 ask : poll the detached log
    sleep_till: list = None      # the ecdc31b ask : the wait conditions ( repeatable )
    interval: int = None         # the ecdc31b ask : the sleep-till poll tick
    algo_read: str = None        # the catalog query ( the regex over the entries )
    algo_get: str = None         # the exact entry print
    algo_list: str = None         # the compact index ( '' = all )
    algo_fields: bool = False    # the schema cheat sheet
    algo_set: str = None         # the entry update ( --kv / --in )
    algo_new: str = None         # the entry creation
    algo_append: str = None      # the NAME.FIELD text append
    algo_del: str = None         # the entry removal
    algo_bulk: bool = False       # the mass import ( --in=FILE array )
    algo_check: bool = False      # the catalog lint
    algo_kv: list = None          # the repeatable 'field=text' riders
    algo_in: str = None          # the payload file of the algo seats
    no_log: bool = False         # the 4d6f11a ask : the log off-switch
    toolchain: str = None        # the chat ask : the existing-toolchain dir
    tui: bool = False            # the 62ae619 ask : the interactive menu seat
    no_installdeps: bool = False  # the 94508a6 ask : --setup skips the lanes
    installdeps: bool = False    # the 94508a6 ask : --run installs first
    auto_backup: int = None       # the d50141a + 4ea67a6 asks : the interval door ( on at <secs> / the standing loop 's re-time )
    auto_backup_start: bool = False   # the 4ea67a6 ask : ON per session ( the 1-min default )
    auto_backup_finish: bool = False  # the 4ea67a6 ask : OFF per session ( the flag file deleted + the loop killed )
    auto_backup_loop: int = None     # INTERNAL : the detached loop 's own door ( the spawn seat 's child , never typed )
    fleet_status: bool = False    # the 845a31a ask : the dom 's seat dashboard ( the agent-era timing the judgment owns )

    @property
    def pair(self):
        return mark_pair(self.mark) if self.mark is not None else None

    @property
    def message(self):
        """the commit message : --commit 's wins , --finish 's rides alone
        ( the 06ba34a rider )"""
        if self.commit is not None:
            return self.commit
        return self.finish or None


class Runner:
    """one command : PAR with the others + the upstream thread ; THE CHAT
    ASK ( the run shape + the extreme-token round ) : the console block
    is ` ⑤ <the output portion> ⑤ ` + ` ⑤exit % ( %s ) ` -- the COMMAND
    text never echoes ( the caller just said it , cmd.log records it , the
    --out file keeps it ) , + the WHOLE block lands ATOMICALLY ( the
    Console.block seat -- a parallel fleet never interleaves ) ; the live
    form keeps the command on its open line ( a streaming block can not
    be atomic , the ⑤ identifies the stream ) ; the mark pass + the
    --cwd seat + the halt hooks ride unchanged"""

    def __init__(self, console, log, on_spawn=None, on_close=None,
                 is_halted=None, records=None):
        self.console = console
        self.log = log
        self.on_spawn = on_spawn
        self.on_close = on_close
        self.is_halted = is_halted
        self.records = records          # the fleet 's shared run record ( the seat 's context save )

    def _kill_now(self, proc):
        try:
            os.killpg(proc.pid, signal.SIGTERM)
        except Exception:
            try:
                proc.terminate()
            except Exception:
                pass

    def run(self, idx, command, opts):
        if CHILDREN.interrupted:            # the one-^C sweep already rode
            return 130
        if self.is_halted is not None and self.is_halted():
            self.log.append("cmd %d | not run | the halt stood before the "
                            "spawn ( %s )" % (idx, command))
            return SUBAGENT_STOP
        start = time.time()
        merged = opts.live and opts.err is None    # live + no err file : stderr rides
        proc = subprocess.Popen(
            command, shell=True, text=True, cwd=opts.cwd,
            start_new_session=True,               # the halt 's killpg seat : the
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT if merged  # tree dies as one group
            else subprocess.PIPE)
        CHILDREN.track(proc)                      # the one-^C registry ( the chat ask )
        if self.on_spawn is not None:
            self.on_spawn(proc)
        if self.is_halted is not None and self.is_halted():
            self._kill_now(proc)          # the halt landed inside the
                                          # spawn window : kill it now
        out_text, err_text = "", ""
        if opts.live:
            self.console.line("%s %s" % (boxed(idx), command))
            pair = opts.pair
            drained = []

            def _drain():
                drained.append(proc.stderr.read())

            pump = None
            if proc.stderr is not None:            # the deadlock cure : a
                pump = threading.Thread(          # separate stderr drain
                    target=_drain, daemon=True)   # rides the live stream
                pump.start()
            for line in proc.stdout:
                self.console.line(mark_text(line.rstrip("\n"), pair))
                out_text += line
            proc.stdout.close()
            if pump is not None:
                pump.join()
            err_text = drained[0] if drained else ""
        else:
            out_blob, err_blob = proc.communicate()
            out_text, err_text = out_blob or "", err_blob or ""
        code = proc.wait()
        CHILDREN.untrack(proc)
        if self.on_close is not None:
            self.on_close(proc)
        secs = time.time() - start
        close = "%sexit %d ( %.2fs )" % (boxed(idx), code, secs)
        pair = opts.pair
        if self.records is not None:
            self.records.append((idx, command, code, secs))
        if opts.live:
            self.console.line(close)
        else:
            shown = mark_text(out_text, pair).splitlines()
            if opts.err is None and err_text:   # the unredirected stderr rides
                shown += mark_text(err_text, pair).splitlines()
            digit = boxed(idx)
            if not shown:
                block = ["%s %s" % (digit, digit)]
            elif len(shown) == 1:
                block = ["%s %s %s" % (digit, shown[0], digit)]
            else:
                block = (["%s %s" % (digit, shown[0])] + shown[1:-1]
                         + ["%s %s" % (shown[-1], digit)])
            block.append(close)
            self.console.block(block)
        if opts.out is not None:
            self._boxed_file(opts.out, idx, command, out_text, close, pair)
        if opts.err is not None and err_text:
            self._boxed_file(opts.err, idx, command, err_text, close, pair)
        self.log.append("cmd %d | exit %d | %.2fs | %s"
                        % (idx, code, secs, command))
        return code

    def _boxed_file(self, path, idx, command, body, close, pair):
        """the --out / --err file seat -- the RECORD form ( the command text
        rides it : a file is the record , the console is the live context
        -- the extreme-token split )"""
        lines = (["%s %s" % (boxed(idx), mark_text(command, pair))]
                 + mark_text(body, pair).splitlines() + [close])
        with open(path, "a", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")


class Fleet:
    """the commands in PAR + the upstream lane in the abither thread ( the
    --no-upstream rider drops the lane ; a subagent keeps the local flag
    watch so the meta_data.txt block still stops it )"""

    def __init__(self, console, log, upstream):
        self.console = console
        self.log = log
        self.upstream = upstream
        self._procs = set()
        self._procs_lock = threading.Lock()
        self._halted = False

    def halt(self):
        """the 61fc779 stop : terminate every running command 's WHOLE
        process group ( an upstream arrival mid-run ) -- shell=True spawns
        a tree , a lone terminate leaves the grandchild alive holding the
        pipe open ; the runner threads close their own boxes"""
        self._halted = True
        with self._procs_lock:
            for proc in list(self._procs):
                try:
                    os.killpg(proc.pid, signal.SIGTERM)
                except Exception:
                    try:
                        proc.terminate()
                    except Exception:
                        pass

    def _track(self, proc):
        with self._procs_lock:
            self._procs.add(proc)

    def _untrack(self, proc):
        with self._procs_lock:
            self._procs.discard(proc)

    def run(self, commands, opts, on_arrival=None, records=None):
        if not commands:
            return 0
        self._halted = False
        # THE 32d84cf ASK ( cut EVERY unneeded corner ) : the SINGLE-
        # command fleet ( the common invocation ) prints NO banner + NO
        # tail -- the cmd 's own block answers the whole story ; THE CHAT
        # ASK ( the extreme-token round ) : the multi banner carries the
        # count alone -- the lane-rides constant dies ( the exceptions
        # speak : --no-upstream + the flag watch )
        single = len(commands) == 1
        if not single:
            if opts.no_upstream and opts.subagent is not None:
                lane = " , the flag watch rides"
            elif opts.no_upstream:
                lane = " , no lane ( --no-upstream )"
            else:
                lane = ""
            self.console.meta("( fleet : %d cmds in PAR%s )"
                              % (len(commands), lane))
        stop = threading.Event()
        with ParkedPool(len(commands) + 1) as pool:
            watcher = None
            if opts.no_upstream:
                if opts.subagent is not None:
                    watcher = pool.submit(self._watch_flags, stop, opts)
            else:
                watcher = pool.submit(self.upstream.watch, stop,
                                      UPSTREAM_POLL_SECS, on_arrival,
                                      opts.subagent is None)   # THE 8cd1a69
            # blind : the sub seat 's lane never tells what arrived
            jobs = [pool.submit(
                        Runner(self.console, self.log,
                               self._track, self._untrack,
                               lambda: self._halted, records).run,
                        idx, command, opts)
                    for idx, command in enumerate(commands, 1)]
            # the EPIPE cure ( a closed reader -- ` | head ` ) : a failed
            # job 's exception must still STOP the watcher -- the old
            # straight line skipped stop.set() , the quiet watcher
            # looped forever + the pool join hung the whole process
            try:
                codes = [job.result() for job in poll_jobs(jobs)]
            finally:
                stop.set()
            if watcher is not None:
                watcher.result()
        if self._halted:
            self.console.rule("the fleet STOPS -- the seat blocked ( exit %d )"
                              % SUBAGENT_STOP)
            return SUBAGENT_STOP
        bad = next((c for c in codes if c != 0), 0)
        if not single:
            self.console.line("fleet exit %d" % bad)
        return bad

    def _watch_flags(self, stop_event, opts):
        """the --no-upstream subagent 's local watch : no fetch rides , but
        the meta_data.txt flags ( the dir 's own + the shared one ) still
        STOP the fleet ( ' so other subagents get blocked too ' )"""
        own = Path(opts.subagent) / SUBAGENT_FLAG

        def _on_flag():
            self.console.rule("the flag stands -- the seat STOPS "
                              "( exit %d )" % SUBAGENT_STOP)
            self.halt()

        while not stop_event.is_set():
            if own.exists() or SHARED_FLAG.exists():
                _on_flag()
                return
            if stop_event.wait(FLAG_POLL_SECS):
                break
        if own.exists() or SHARED_FLAG.exists():
            _on_flag()

    def beside(self, seat, commands, opts):
        """the 06ba34a rider : a seat ( the commit / the open ) runs WHILE
        the fleet runs -- the two in PAR ; the fleet keeps its own
        upstream lane"""
        with ParkedPool(2) as pool:
            seat_job = pool.submit(seat)
            fleet_job = pool.submit(self.run, commands, opts)
            answers = [job.result() for job in poll_jobs([seat_job,
                                                          fleet_job])]
            return max(answers)


# ------------------------------------------------------ the intract seat
# ( the author 's 10719c2 ask : " for intractive commands , have --
#   intract='command' ( not many ) and the script forwards its input
#   and forwards the output live ( no multi arg so it knows who to
#   foarward to ) " -- ONE child owns the stdin forward )


class Interactive:
    """the --intract seat 's own runner ( SRP : owns ONLY the one-child
    stdin/stdout bridge -- the stdin forwards to the child , the output
    streams live with the mark pass , the --out file , the log entry ) ;
    no process-group seat ( the tty 's ^C reaches the child naturally --
    an interactive child is not a haltable fleet member )"""

    def __init__(self, console, log):
        self.console = console
        self.log = log

    def run(self, command, opts):
        start = time.time()
        pair = opts.pair
        proc = subprocess.Popen(
            command, shell=True, text=True, cwd=opts.cwd,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT)   # the live face : the stderr rides the stream

        def _forward():
            """our stdin -> the child 's stdin , EOF closes it"""
            try:
                for line in sys.stdin:
                    proc.stdin.write(line)
                    proc.stdin.flush()
            except Exception:
                pass
            try:
                proc.stdin.close()
            except Exception:
                pass

        pump = threading.Thread(target=_forward, daemon=True)
        pump.start()
        self.console.line("intract : %s" % command)
        out_text = ""
        for line in proc.stdout:
            self.console.line(mark_text(line.rstrip("\n"), pair))
            out_text += line
        proc.stdout.close()
        code = proc.wait()
        pump.join(timeout=5)
        secs = time.time() - start
        tail = "intract exit %d ( %.2fs )" % (code, secs)
        self.console.line(tail)
        if opts.out is not None:
            head = "intract : %s" % command
            lines = ([mark_text(head, pair)] +
                     mark_text(out_text, pair).splitlines() +
                     [tail])
            with open(opts.out, "a", encoding="utf-8") as f:
                f.write("\n".join(lines) + "\n")
        self.log.append("intract | exit %d | %.2fs | %s"
                        % (code, secs, command))
        return code


# --------------------------------------------------------- the subagent seat
# ( the 61fc779 / effb735 asks : --subagent=DIR gives the agent its OWN
#   dir -- a separate git.log + a meta_data.txt arrival flag + the
#   context.md it is TOLD to save everything into ; an upstream arrival
#   stops its fleet mid-run , the flag blocks the OTHER subagents too
#   ( the shared copy at the repo root ) until a quiet fetch clears it )


class SubagentSeat:
    """the subagent 's own seat -- the tell banner ( once per agent : the
    seat 's OWN session json rides the told-state -- THE CHAT ASK + the
    b03a389/9e67de1/1a03567 EXTREME-TOKEN ASKS , the repeat spawns answer
    ONE short line , no re-tell ) , the block check , the flag write , the
    run record into context.md ( the tool saves its own numbers even when
    the agent saves nothing ) ; THE dab70b6 REGISTRY : every seat registers
    its dir in the MAIN session store -- the --domagent-saw sweep deletes
    the seat jsons + clears the entries ( the subagents reset as fresh ) ;
    THE 4d2ed4d LIFECYCLE : --subsetup generates the thin wrapper + the
    worktree/branch thingy , the SUB protocol ( commit / finish ) rides
    the branch , --suspend saves a block , --subkill drops the thingy"""

    def __init__(self, dir_path, console, log):
        self.dir = dir_path
        self.console = console
        self.log = log

    def _load_seat(self):
        """the seat 's own session json ( SURVIVES the spawns -- the domsaw
        sweep owns its death , never the open )"""
        try:
            seat = json.loads((self.dir / SUBAGENT_SESSION)
                              .read_text(encoding="utf-8"))
            return seat if isinstance(seat, dict) else {}
        except Exception:
            return {}

    def _save_seat(self, seat):
        try:
            tmp = (self.dir / SUBAGENT_SESSION).with_suffix(".json.tmp")
            tmp.write_text(json.dumps(seat, ensure_ascii=False, indent=1),
                           encoding="utf-8")
            os.replace(tmp, self.dir / SUBAGENT_SESSION)
        except Exception:
            pass

    def _register(self):
        """THE dab70b6 ASK : the dir lands in the main store 's subagent
        registry ( the domsaw sweep 's own map ) ; a lost concurrent
        write re-registers at the seat 's next spawn"""
        try:
            data = json.loads(TASKS_FILE.read_text(encoding="utf-8"))
            if not isinstance(data, dict):
                data = {}
        except Exception:
            data = {}
        seats = data.get("subagents") or []
        if str(self.dir) in seats:
            return
        seats.append(str(self.dir))
        data["subagents"] = seats
        try:
            tmp = TASKS_FILE.with_suffix(".json.tmp")
            tmp.write_text(json.dumps(data, ensure_ascii=False, indent=1),
                           encoding="utf-8")
            os.replace(tmp, TASKS_FILE)
        except Exception:
            pass

    def _unregister(self):
        """the dead seat leaves the main store 's registry ( a domsaw
        sweep never re-tells a corpse )"""
        seats = session_get("subagents") or []
        if str(self.dir) in seats:
            session_update("subagents",
                           [s for s in seats if s != str(self.dir)])

    # ---- the 4d2ed4d lifecycle ( --subsetup / the sub protocol / the
    # teardown )

    @property
    def branch_name(self):
        """the seat 's branch -- sub/ + the dir name ( sanitized )"""
        return SUB_PREFIX + re.sub(r"[^0-9A-Za-z._-]", "_",
                                   self.dir.name or "seat")

    @property
    def worktree(self):
        """the seat 's own checkout ( the ask 's " git directory/branch
        thingy " ) -- the commits land on the seat 's branch"""
        return self.dir / SUB_WORKTREE

    def setup(self):
        """THE --subsetup DOOR ( the parent rides it BEFORE the agent 's
        first command in the dir ) : the seat generates ITSELF -- the dir
        + the seat-local ` * ` .gitignore ( the seat is INVISIBLE to the
        outer repo , a nested seat never rides the dom 's add -A ) + the
        worktree on ITS branch + THE THIN WRAPPER DIR/cmd.py ( the engine
        import + the seat baked in -- the agent never spells --subagent )
        ; idempotent ( a standing seat re-answers its state )"""
        branch = self.branch_name
        self.dir.mkdir(parents=True, exist_ok=True)
        seat_ignore = self.dir / ".gitignore"
        if not seat_ignore.exists():
            seat_ignore.write_text("*\n", encoding="utf-8")
        wt = self.worktree
        if wt.exists():
            cur = git(wt, "rev-parse", "--abbrev-ref", "HEAD").stdout.strip()
            if cur != branch:
                self.console.rule("subsetup FAILED : wt/ holds %s ( the seat "
                                  "wants %s )" % (cur or "no branch", branch))
                return 1
        else:
            listed = git(REPO, "branch", "--list", branch).stdout.strip()
            args = (["worktree", "add", str(wt), branch] if listed else
                    ["worktree", "add", "-b", branch, str(wt)])
            made = git(REPO, *args)
            if made.returncode != 0:
                self.console.rule("subsetup FAILED : the worktree never "
                                  "landed")
                self.console.line(made.stderr.strip() or made.stdout.strip())
                return 1
        (self.dir / "cmd.py").write_text(
            SUB_WRAPPER % {"engine": str(Path(__file__).resolve().parent),
                           "dir": str(self.dir), "branch": branch},
            encoding="utf-8")
        self._register()   # the 845a31a ask : the dom 's dashboard sees the
                            # seat the moment the dom opens it ( the open 's
                            # own register , pulled forward )
        self.log.append("--subsetup : the seat stands ( wt/ on %s )" % branch)
        self.console.rule("subsetup : %s" % self.dir)
        self.console.meta("( the wrapper owns EVERY command : ` python3 "
                          "cmd.py --help ` in the dir -- --run / --bg / "
                          "--bg-log / --grep / --intract / --commit / "
                          "--finish / --suspend )")
        return 0

    def open(self):
        """the seat open : the register + the block check + the tell ( ONCE
        per agent era -- the seat json 's told + the session stamp ; a fresh
        session or a domsaw sweep re-tells ) ; the blocked spawn answers the
        block alone ( a dying agent needs the exit state , not the seat
        manual )"""
        self.dir.mkdir(parents=True, exist_ok=True)
        self.log.append("--subagent : the seat opens ( the log rides %s )"
                        % (self.dir / SUBAGENT_LOG))
        self._register()
        seat = self._load_seat()
        if SHARED_FLAG.exists():
            arrival = (SHARED_FLAG.read_text(
                encoding="utf-8", errors="replace").splitlines() or [""])[0]
            if seat.get("block") == arrival:
                self.console.meta("( the block stands -- seen , exit %d ; "
                                  "RETURN to your summoner NOW : end this "
                                  "run + report , never probe or wait )"
                                  % SUBAGENT_STOP)
                return SUBAGENT_STOP
            self.console.rule("the seat BLOCKED ( exit %d )" % SUBAGENT_STOP)
            self.console.meta("( save everything into context.md ; --suspend "
                              "saves , then RETURN to your summoner -- end "
                              "this run + report ; NEVER probe or wait for "
                              "the block to lift , the re-summon rides )")
            self._note_context("BLOCKED at spawn -- the command never ran "
                               "( save everything into context.md ; --suspend "
                               "; then RETURN to your summoner -- never "
                               "probe or wait for the lift )")
            seat["block"] = arrival
            self._save_seat(seat)
            return SUBAGENT_STOP
        told = (seat.get("told")
                and seat.get("session") == session_get("session"))
        if told:
            self.console.meta("( the seat stands -- told )")
        else:
            self._tell()
            seat.update({"session": session_get("session"), "told": True,
                         "block": None})
            self._save_seat(seat)
        return 0

    def _tell(self):
        """the TOLD part -- ONCE per agent era ( the chat ask : the old
        shape re-told every spawn ) ; the paths r bare names ( the rule
        line above carries the dir -- the absolute repeats died ) ; THE
        8cd1a69 ASK : the arrival line names the BLOCK alone ( what
        arrived stays the dom 's story )"""
        self.console.rule("subagent : %s" % self.dir)
        self.console.meta("( log : git.log -- SAVE ALL YOU DO into "
                          "context.md : findings , edits , numbers , next "
                          "steps )")
        self.console.meta("( EVERY command rides this wrapper : --run "
                          "/ --bg / --bg-log / --grep / --intract / "
                          "--commit / --finish / --suspend --help )")
        self.console.meta("( a block may stop you -- save everything "
                          "into context.md ; --suspend saves , then RETURN "
                          "to your summoner : end the run + report ; never "
                          "probe or wait for the lift -- a re-summon "
                          "re-reads context.md first )")
        if self.worktree.exists():
            self.console.meta("( your worktree wt/ rides branch %s -- commit "
                              "/ finish target it ; --suspend saves a block )"
                              % self.branch_name)
        context = self.dir / SUBAGENT_SESSION_CONTEXT
        if not context.exists():
            context.write_text(
                "# context -- the subagent 's save-file ( the 61fc779 ask )\n\n"
                "save EVERYTHING you do here : the findings , the edits , the "
                "numbers , the next steps .\nthe tool logs the commands into "
                "%s + saves its own run records here ; on an upstream arrival "
                "it stops you + writes %s ( yours + the shared flag at the "
                "repo root ) -- then --suspend + RETURN to your summoner "
                "( end the run + report ) , never probe or wait for the "
                "lift ; the re-summon reads this context.md first .\n"
                % (SUBAGENT_LOG, SUBAGENT_FLAG),
                encoding="utf-8")
        
        context2 = self.dir / SUBAGENT_CONTEXT
        if not context2.exists():
                    context2.write_text(
                        "# context -- \n\n"
                        "save EVERYTHING you do here : the findings , the edits , the "
                        "numbers , the next steps .\nthe tool logs the commands into "
                        "%s + saves its own run records here ; on an upstream arrival "
                        "it stops you + writes %s ( yours + the shared flag at the "
                        "repo root ) -- then --suspend + RETURN to your "
                        "summoner ( end the run + report ) , never probe "
                        "or wait for the lift ; the re-summon reads this "
                        "context.md first .\n" % (SUBAGENT_LOG, SUBAGENT_FLAG),
                        encoding="utf-8")

    def save_run(self, records):
        """the tool 's own run record into context.md -- THE CHAT ASK ( the
        ' u didnt save anything ' cure ) : the numbers land even when the
        agent saves nothing ; one line per command , the next agent reads
        the session-so-far"""
        records = sorted(records or [])
        if not records:
            return
        with open(self.dir / SUBAGENT_SESSION_CONTEXT, "a", encoding="utf-8") as f:
            f.write("\n## %s -- the run ( %d cmds )\n"
                    % (time.strftime("%H:%M:%S"), len(records)))
            for idx, command, code, secs in records:
                f.write("- %s exit %d ( %.2fs ) : %s\n"
                        % (boxed(idx), code, secs, command))

    def _note_context(self, note):
        """the 306cbf7 ask : the context file SAYS it was blocked / stopped --
        the agent reads its own context + sees the state"""
        stamp = time.strftime("%Y-%m-%d %H:%M:%S")
        with open(self.dir / SUBAGENT_SESSION_CONTEXT, "a", encoding="utf-8") as f:
            f.write("\n## %s -- %s\n" % (stamp, note))

    def flag_upstream(self, report):
        """the arrival flag write : the dir 's own copy + THE SHARED one ( the
        block every other subagent honors ) ; a quiet fetch clears the
        shared copy ( the standing loop 's cure ) ; THE 8cd1a69 ASK : the
        agent is NEVER told what arrived -- the block note alone answers
        ( the report body rides ONLY the shared flag -- the dom 's own
        record , the seat 's own copy stays stamp-only )"""
        stamp = time.strftime("%Y-%m-%d %H:%M:%S")
        (self.dir / SUBAGENT_FLAG).write_text(
            "BLOCKED %s\n\n( save everything into context.md )\n" % stamp,
            encoding="utf-8")
        SHARED_FLAG.write_text(
            "UPSTREAM ARRIVED %s\n\n%s\n( the shared flag -- a quiet fetch "
            "clears it )\n" % (stamp, report), encoding="utf-8")
        self.console.rule("the seat BLOCKED -- save everything into "
                          "context.md , then RETURN to your summoner")
        self.console.meta("( the block stands ; --suspend saves ; then "
                          "RETURN -- end this run + report ; never probe "
                          "or wait for the lift )")
        self._note_context("BLOCKED mid-run ( exit %d ) -- save everything "
                           "into context.md , --suspend , then RETURN to "
                           "your summoner ( never probe or wait )"
                           % SUBAGENT_STOP)
        self.log.append("--subagent : the arrival flag written , the stop "
                        "rides")

    def suspend(self):
        """THE --suspend ( the 4d2ed4d ask ) : the blocked agent 's save --
        the note into context.md + the seat json mark ; the ONE verb that
        answers while blocked ( the resume rides the wrapper once the
        flag clears )"""
        self.dir.mkdir(parents=True, exist_ok=True)
        stamp = time.strftime("%Y-%m-%d %H:%M:%S")
        blocked = SHARED_FLAG.exists()
        self._note_context("SUSPENDED %s%s -- the context saved ; RETURN to "
                           "your summoner NOW ( end this run + report ) ; "
                           "the resume rides a RE-SUMMON , never the flag-"
                           "clear wait"
                           % (stamp, " , the block stood" if blocked else ""))
        seat = self._load_seat()
        seat["suspended"] = stamp
        self._save_seat(seat)
        self.log.append("--suspend : the context saved")
        self.console.meta("( suspended -- the context saved%s ; RETURN to "
                          "your summoner NOW : end this run + report ; never "
                          "wait for the flag -- the re-summon rides )"
                          % (" , the block stood" if blocked else ""))
        return 0

    def commit(self, message):
        """THE WRAPPER 's --commit ( the sub protocol ) : the format pass +
        add -A + the commit ON THE SEAT 'S BRANCH -- never the fetch-merge
        ( the arrival-stop owns the upstream ) , never the archive seats
        ( the dom 's own commits carry them )"""
        wt = self.worktree
        if not wt.exists():
            self.console.meta("( no worktree at the seat -- cmd.py "
                              "--subsetup=DIR builds it ( --help ) )")
            return 2
        protocol = CommitProtocol(wt, self.console, self.log)
        clang_bin = (toolchain_binary(toolchain_dir(), "clang-format")
                     or protocol.pip_tool("clang-format"))
        if clang_bin:
            protocol.clang_format_changed(clang_bin)
        git(wt, "add", "-A")
        if not git(wt, "status", "--porcelain").stdout.strip():
            self.console.meta("( nothing to commit on %s )" % self.branch_name)
            return 0
        done = git(wt, "commit", "-m", message)
        if done.returncode != 0:
            self.console.line("commit FAILED : %s" % done.stderr.strip())
            return 1
        self.console.meta("( committed %s on %s )"
                          % (git(wt, "rev-parse", "--short", "HEAD")
                             .stdout.strip(), self.branch_name))
        return 0

    def finish(self, message):
        """THE WRAPPER 's --finish ( the sub session-end , THE ac51129
        RULING : the finish DELETES NOTHING -- the produced files + the
        git thingy STAY , the dom may inspect them ) : the final commit
        on the branch ( the standing work ) + the seat json mark ; the
        parent 's --subkill / --subclear doors own the teardown"""
        wt = self.worktree
        if not wt.exists():
            self.console.meta("( no worktree at the seat -- --subsetup builds "
                              "it ( --help ) )")
            return 2
        dirty = git(wt, "status", "--porcelain").stdout.strip()
        if dirty or message is not None:
            rc = self.commit(message or "the sub finish ( the standing work )")
            if rc:
                return rc
        tip = git(wt, "rev-parse", "--short", "HEAD").stdout.strip()
        self._note_context("FINISHED -- the branch %s @ %s stands for the "
                           "dom ( the seat keeps ; --subkill / --subclear "
                           "own the teardown )" % (self.branch_name, tip))
        seat = self._load_seat()
        seat["finished"] = time.strftime("%Y-%m-%d %H:%M:%S")
        self._save_seat(seat)
        self.log.append("--finish : the seat stands ( %s @ %s -- nothing "
                        "deleted )" % (self.branch_name, tip))
        self.console.meta("( the seat stands -- %s @ %s + the files stay for "
                          "the dom )" % (self.branch_name, tip))
        return 0

    def kill(self):
        """THE --subkill ( the parent 's hard kill ) : the git stuff ( the
        worktree + the branch ) + the wrapper die UNMERGED -- the seat
        files ( context.md , git.log , the rest ) STAY ( the ac51129
        ruling ) ; the branch tip names itself before it dies ( the
        last-chance note )"""
        wt = self.worktree
        if not wt.exists() and not (self.dir / "cmd.py").exists():
            self.console.meta("( no seat at %s -- nothing to kill )" % self.dir)
            return 0
        tip = ""
        if wt.exists():
            tip = git(wt, "rev-parse", "--short", "HEAD").stdout.strip()
        rc = self._teardown()
        if rc:
            return rc
        self.log.append("--subkill : the seat died ( %s )" % self.branch_name)
        self.console.rule("subkill : %s" % self.dir)
        self.console.meta("( %s%s + wt/ + the wrapper removed -- the "
                          "seat files stay )"
                          % (self.branch_name, (" @ " + tip) if tip else ""))
        return 0

    def clear(self):
        """THE --subclear ( the kill + the clear , THE ac51129 ask ) : the
        teardown sweep + the WHOLE seat dir dies ( the context + the log
        go too -- the parent 's final sweep )"""
        tip = ""
        if self.worktree.exists():
            tip = git(self.worktree, "rev-parse", "--short",
                      "HEAD").stdout.strip()
        rc = self._teardown()
        if rc:
            return rc
        shutil.rmtree(self.dir, ignore_errors=True)
        self.log.append("--subclear : the seat + the dir died ( %s%s )"
                        % (self.branch_name, (" @ " + tip) if tip else ""))
        self.console.rule("subclear : %s" % self.dir)
        self.console.meta("( %s%s + wt/ + the whole dir removed )"
                          % (self.branch_name, (" @ " + tip) if tip else ""))
        return 0

    def _teardown(self):
        """the thingy dies : the worktree ( --force -- the committed work
        rides the merge , the untracked strays die with the sandbox ) +
        the branch ( -D -- the unmerged subkill path drops it too ) + the
        wrapper + the seat json + the registry entry"""
        wt = self.worktree
        if wt.exists():
            gone = git(REPO, "worktree", "remove", "--force", str(wt))
            if gone.returncode != 0:
                self.console.line(gone.stderr.strip() or "worktree remove "
                                  "failed")
                return 1
        if git(REPO, "branch", "--list", self.branch_name).stdout.strip():
            dropped = git(REPO, "branch", "-D", self.branch_name)
            if dropped.returncode != 0:
                self.console.line(dropped.stderr.strip() or "branch -D "
                                  "failed")
                return 1
        for stray in (self.dir / "cmd.py", self.dir / SUBAGENT_SESSION):
            try:
                stray.unlink()
            except FileNotFoundError:
                pass
        self._unregister()
        return 0


# ---------------------------------------------------------------- the setup

SETUP_DEBS = [
    "clang-19", "libclang-cpp19", "libllvm19", "libclang-common-19-dev",
    "llvm-19",
]
SETUP_DEB_URL = ("https://apt.llvm.org/bookworm/pool/main/l/"
                 "llvm-toolchain-19/")
SETUP_DEB_VER = ("19.1.7~%2B%2B20250114103228%2Bcd708029e0b2-1~exp1"
                 "~20250114103334.78")

# the de968a2 ask : the gdb lane ( the lessons ' tool pathway -- the
# rootless deb spell over the debian pool , the embedded python rides
# the three python3.11 debs ; the %2B spellings keep curl happy )
SETUP_GDB_URL = "https://deb.debian.org/debian/"
SETUP_GDB_DEBS = [
    ("gdb", "gdb_13.1-3_amd64.deb", "pool/main/g/gdb/"),
    ("libpython3.11",
     "libpython3.11_3.11.2-6%2Bdeb12u8_amd64.deb", "pool/main/p/python3.11/"),
    ("libpython3.11-stdlib",
     "libpython3.11-stdlib_3.11.2-6%2Bdeb12u8_amd64.deb",
     "pool/main/p/python3.11/"),
    ("libpython3.11-minimal",
     "libpython3.11-minimal_3.11.2-6%2Bdeb12u8_amd64.deb",
     "pool/main/p/python3.11/"),
    ("libsource-highlight4v5",
     "libsource-highlight4v5_3.1.9-3%2Bb1_amd64.deb",
     "pool/main/s/source-highlight/"),
    ("libbabeltrace1", "libbabeltrace1_1.5.11-1%2Bb2_amd64.deb",
     "pool/main/b/babeltrace/"),
    ("libipt2", "libipt2_2.0.3-1_amd64.deb",
     "pool/main/i/intel-processor-trace/"),
    ("libdebuginfod1", "libdebuginfod1_0.188-2.1_amd64.deb",
     "pool/main/e/elfutils/"),
    ("libdw1", "libdw1_0.188-2.1_amd64.deb", "pool/main/e/elfutils/"),
    ("libboost-regex1.74.0",
     "libboost-regex1.74.0_1.74.0%2Bds1-21_amd64.deb",
     "pool/main/b/boost1.74/"),
    ("libicu72", "libicu72_72.1-3%2Bdeb12u1_amd64.deb", "pool/main/i/icu/"),
]

# the 6b5eccd ask : the graphviz lane ( the sweep_vs_eager md 's
# visuals -- dot + the c-graph libs , the same rootless deb spell over
# the debian pool )
SETUP_GVIZ_URL = "https://deb.debian.org/debian/pool/main/g/graphviz/"
SETUP_GVIZ_VER = "2.42.2-7+deb12u1"
SETUP_GVIZ_DEBS = [
    "libcdt5", "libcgraph6", "libgvc6", "libpathplan4", "libxdot4",
    "graphviz",
]


def toolchain_dir(explicit=None):
    """the existing-toolchain seat ( the chat ask ) : the --toolchain flag
    wins , the MJZ_TOOLCHAIN env answers next , the SAVED graph/test/
    toolchain.txt last ( a --toolchain pass SAVES the choice -- the next
    plain --setup rides it ) ; a dir that vanished answers None"""
    for cand in (explicit, os.environ.get("MJZ_TOOLCHAIN"),
                 _toolchain_saved()):
        if cand and Path(cand).is_dir():
            # the 168e16e review : resolve at the door -- a relative
            # --toolchain must not save its caller 's cwd into the record
            return Path(cand).resolve()
    return None


def _toolchain_saved():
    try:
        return TOOLCHAIN_FILE.read_text(encoding="utf-8").strip() or None
    except Exception:
        return None


def toolchain_binary(tc, name):
    """the e00fc58 ask ( " i think clang-format was already in llvm dir " )
    : the ACTIVE toolchain 's own <name> binary -- the --version probe
    RUNS it ( a dead mount answers honestly , the lessons ruling ) ;
    None when the toolchain is absent , the binary lacks , or the probe
    fails"""
    if tc is None:
        return None
    binary = Path(tc) / name
    if not binary.exists():
        return None
    code, _, _ = tracked_run([str(binary), "--version"])
    return binary if code == 0 else None


def usable_binary(name):
    """the b647e2e ask ( " everything that is already installed and
    awnsered by which , if haviing a usable version , doesnt need new
    install " ) : the which-answered <name> whose --version RUNS -- a
    usable version ; None when the PATH lacks it or the probe fails .
    THE 6bb1977 RIDER : everywhere the toolchain + the PATH answer
    compete , the LLVM toolchain path takes PRIORITY over this one"""
    found = shutil.which(name)
    if found is None:
        return None
    code, _, _ = tracked_run([found, "--version"])
    return found if code == 0 else None


def binary_banner(binary):
    """the first --version line -- the lane report 's version evidence"""
    _, out, _ = tracked_run([str(binary), "--version"])
    return (out.strip().splitlines() or ["no banner"])[0][:90]


def module_answers(mod):
    """the import probe : True when the module imports ( the pip-wheel
    route the pip lane 's import probes ride )"""
    try:
        __import__(mod)
        return True
    except ImportError:
        return False


class FleetStatusSeat:
    """the 845a31a ask ( " u can extend and shape cmd,.py to help u manage
    these effectively " ) : the dom 's dashboard over the REGISTERED seats
    ( the dab70b6 registry ) -- per seat : the branch tip + the seat 's own
    commits + the changed files on the worktree + THE AGENT-ERA TIMING ( the
    seat 's git.log first-to-last stamp span -- the 6c5abe8 ask 's own
    source , read by the dom ALONE , never told to the agents ) + the block
    state + the context.md save ; the totals close the view"""

    def __init__(self, console, log):
        self.console = console
        self.log = log

    def _era(self, seat_dir):
        """the seat 's git.log first-to-last stamp span in minutes ( the
        agent-era timing ; a log never born answers None )"""
        try:
            lines = [l for l in (Path(seat_dir) / SUBAGENT_LOG).read_text(
                encoding="utf-8", errors="replace").splitlines()
                if " | " in l]
        except Exception:
            return None
        if not lines:
            return None

        def stamp_of(line):
            try:
                return time.mktime(time.strptime(
                    line.split(" | ", 1)[0].strip(), "%Y-%m-%d %H:%M:%S"))
            except ValueError:
                return None

        first, last = stamp_of(lines[0]), stamp_of(lines[-1])
        if first is None or last is None or last < first:
            return None
        return (last - first) / 60.0

    def report(self):
        seats = session_get("subagents") or []
        if not seats:
            self.console.meta("( no registered seats -- nothing to show )")
            return 0
        self.console.rule("fleet status : %d seats" % len(seats))
        tot_commits = tot_files = 0
        eras = []
        for seat_dir in seats:
            d = Path(seat_dir)
            name = re.sub(r"[^0-9A-Za-z._-]", "_", d.name or "seat")
            wt = d / SUB_WORKTREE
            tip, commits, files = "-", 0, 0
            if wt.exists():
                tip = git(wt, "rev-parse", "--short", "HEAD").stdout.strip() or "-"
                commits = int(git(wt, "rev-list", "--count",
                                  "fix..HEAD").stdout.strip() or 0)
                out = git(wt, "diff", "--name-only", "fix...HEAD").stdout
                files = len([l for l in out.splitlines() if l.strip()])
            blocked = (d / SUBAGENT_FLAG).exists() or SHARED_FLAG.exists()
            saved = (d / SUBAGENT_CONTEXT).exists()
            era = self._era(d)
            if era is not None:
                eras.append(era)
            tot_commits += commits
            tot_files += files
            state = ("BLOCKED" if blocked else "clear") + (" + saved" if saved else "")
            self.console.line("%s : %s | %d commits | %d files | era %s | %s"
                              % (name, tip, commits, files,
                                 ("%.0fm" % era) if era is not None else "-",
                                 state))
        span = ("%.0fm..%.0fm" % (min(eras), max(eras))
                if eras else "-")
        self.console.line("( totals : %d seats , %d commits , %d files , the eras %s )"
                          % (len(seats), tot_commits, tot_files, span))
        self.log.append("--fleet-status : %d seats , %d commits , %d files"
                        % (len(seats), tot_commits, tot_files))
        return 0


class SetupLanes:
    """the --setup tool lanes ( pip / the LLVM lane / gdb / graphviz / the
    presence probe ) -- every lane in PAR ( the docstring 's own ask ) + THE
    LIVE VIEW ( the chat ask : the lane banners as they finish + the
    download ticker over the .part landings ) + ONE ^C ( every child
    rides the Children registry -- the sweep takes them all ) ; the
    riders : --no-installdeps ( the 94508a6 ask ) keeps the presence
    probe alone , --toolchain=DIR ( the chat ask ) rides the author 's
    own toolchain in the LLVM lane"""

    def __init__(self, console, log, toolchain=None, install=True):
        self.console = console
        self.log = log
        self.toolchain = toolchain      # the resolved Path or None
        self.install = install
        self._last = {}                 # the ticker 's rate memory
        self._ticking = False

    def run(self):
        lanes = ([("pip", self._pip_tools), ("clang", self._clang19),
                  ("gdb", self._gdb), ("graphviz", self._graphviz),
                  ("present", self._present)]
                 if self.install else [("present", self._present)])
        if not self.install:
            self.console.meta("( --no-installdeps : the probe alone )")
        self.console.meta("( setup : %s in PAR -- ONE ^C kills all )"
                          % " + ".join(name for name, _ in lanes))
        results, order = {}, [name for name, _ in lanes]
        with ParkedPool(len(lanes)) as pool:
            name_of = {pool.submit(fn): name for name, fn in lanes}
            roots = (Path("/tmp/clang19"), Path("/tmp/gdb13"),
                     Path("/tmp/gviz"))
            for job in poll_jobs(list(name_of),
                                 tick=lambda: self._tick(roots)):
                results[name_of[job]] = job.result()
            self._tick_end()
        # THE 32d84cf ASK ( cut EVERY unneeded corner ) : the per-lane
        # " done " metas + the end banners retired -- the rule line + the
        # lane 's own result text answer the story
        for name in order:
            self.console.rule("setup %s" % name)
            for line in mark_text(results[name], None).splitlines():
                self.console.line(line)
            self.log.append("setup %s | done" % name)
        return 0

    def _tick(self, roots):
        """the download-progress ask : the ONE live line over every .part
        landing ( the name , the MB so far , the rate ) -- quiet when no
        part rides"""
        now = time.time()
        parts = []
        for root in roots:
            for part in sorted(root.glob("*.part")):
                try:
                    size = part.stat().st_size
                except OSError:
                    continue
                was_t, was_s = self._last.get(part.name, (None, 0))
                rate = (0.0 if was_t is None else
                        (size - was_s) / max(1e-6, now - was_t))
                self._last[part.name] = (now, size)
                parts.append("%s %.1fMB @%.1fMB/s"
                             % (part.name.split(".deb.")[0][:40],
                                size / 1e6, rate / 1e6))
        if not parts:
            self._tick_end()
            return
        self._ticking = True
        self.console.status("( dl : %s )" % " ; ".join(parts))

    def _tick_end(self):
        if self._ticking:
            self.console.status_end()
            self._ticking = False

    def _fetch_deb(self, root, stem, url):
        """one deb through the .part landing ( the ticker reads the part )
        + the ONE retry -- the 94508a6 find : a flaky download once left
        dpkg-deb reading a MISSING archive ; True when the deb landed"""
        part = root / ("%s.deb.%d.part" % (stem, os.getpid()))
        # the per-PID part ( the 168e16e review ) : two parallel setups
        # never clobber one another 's landing -- the rename stays atomic
        for _ in (0, 1):                    # the flaky-network retry
            if CHILDREN.interrupted:
                break
            code, _, _ = tracked_run(
                ["curl", "-sL", "-o", str(part), url], cwd=str(root))
            if code == 0 and part.exists() and part.stat().st_size > 0:
                os.replace(part, root / ("%s.deb" % stem))
                return True
        if part.exists():
            part.unlink()
        return False

    def _deb_batch(self, root, entries):
        """entries : ( stem , url ) -- every deb lands as <stem>.deb ( an
        already-landed one skips ) ; returns ( landed , missing ) , the
        extract only ever reads what LANDED"""
        root.mkdir(parents=True, exist_ok=True)
        landed, missing = [], []
        for stem, url in entries:
            dest = root / ("%s.deb" % stem)
            if dest.exists() or self._fetch_deb(root, stem, url):
                landed.append(dest)
            else:
                missing.append(stem)
        return landed, missing

    def _pip_tools(self):
        """the pip route : clang-format + cmake + py7zr -- each package
        skips when its tool already answers ( the b647e2e rule , the
        toolchain 's clang-format shadowing the PATH answer -- see
        lessons.md ) ; py7zr rides for the union delivery 's 7z form"""
        cf_tc = toolchain_binary(self.toolchain, "clang-format")
        # the 6bb1977 priority : under the toolchain 's clang-format the
        # which probe never runs -- the PATH answer stays shadowed
        cf_sys = None if cf_tc is not None else usable_binary("clang-format")
        cmake_sys = usable_binary("cmake")
        py7zr_ok = module_answers("py7zr")
        want = []
        if cf_tc is None and cf_sys is None:
            want.append("clang-format")
        if cmake_sys is None:
            want.append("cmake")
        if not py7zr_ok:
            want.append("py7zr")
        err = ""
        if want:
            _, _, err = tracked_run(
                [sys.executable, "-m", "pip", "install", "-q", *want])
        lines = ["pip : %s" % (
            "every tool answers -- nothing to install ( b647e2e )"
            if not want else
            "%s -- %s" % (", ".join(want), err.strip()[:200]))]
        if cf_tc is not None:
            lines.append("clang-format : the toolchain %s -- %s ( pip + PATH skip )"
                         % (cf_tc, binary_banner(cf_tc)))
        elif cf_sys is not None:
            lines.append("clang-format : %s -- %s ( pip skips )"
                         % (cf_sys, binary_banner(cf_sys)))
        elif module_answers("clang_format"):
            lines.append("clang-format : the pip wheel importable")
        else:
            lines.append("clang-format : NOT importable after the install")
        if cmake_sys is not None:
            lines.append("cmake : %s -- %s ( pip skips )"
                         % (cmake_sys, binary_banner(cmake_sys)))
        elif module_answers("cmake"):
            lines.append("cmake : the pip wheel importable")
        else:
            lines.append("cmake : NOT importable after the install")
        lines.append("py7zr : %s" % (
            "importable ( the 7z route )" if py7zr_ok
            else ("the pip wheel importable" if module_answers("py7zr")
                  else "NOT importable ( the delivery rides the zip fallback )")))
        return "\n".join(lines)

    def _keep_toolchain(self, path):
        """the --toolchain choice SAVES ( the next plain --setup rides it ;
        the author 's .gitignore pass UN-ignored the file -- the saved
        choice can ride the repo , unlike cmd.log )"""
        try:
            TOOLCHAIN_FILE.write_text(str(path) + "\n", encoding="utf-8")
        except Exception:
            pass

    def _clang19(self):
        """the LLVM lane : THE AUTHOR 'S OWN TOOLCHAIN FIRST ( the chat ask
        -- e.g. /home/mjz/LLVM-23.1.4-Linux-X64/bin : the --toolchain flag
        / the MJZ_TOOLCHAIN env / the saved toolchain.txt ) , the deb
        spell the fallback ; BOTH clang++ + llvm-objdump must answer ( the
        strict gates + the binary-inspection suite )"""
        tc = self.toolchain
        if tc is not None:
            cxx, objdump = tc / "clang++", tc / "llvm-objdump"
            if cxx.exists() and objdump.exists():
                _, out, _ = tracked_run([str(cxx), "--version"])
                ver = (out.strip().splitlines() or ["clang++"])[0]
                self._keep_toolchain(tc)
                self.log.append("setup clang | the toolchain rides ( %s )" % tc)
                return ("clang : the toolchain %s -- %s + llvm-objdump "
                        "( the deb spell skips )" % (tc, ver))
            lacking = ", ".join(n for n, p in
                                (("clang++", cxx), ("llvm-objdump", objdump))
                                if not p.exists())
            self.log.append("setup clang | the toolchain at %s lacks %s "
                            "-- the deb spell runs" % (tc, lacking))
        root = Path("/tmp/clang19")
        bin_dir = root / "root/usr/lib/llvm-19/bin"
        if ((bin_dir / "clang++").exists()
                and (bin_dir / "llvm-objdump").exists()):
            return "clang-19 : already at %s" % bin_dir
        # the b647e2e ask : the system pair answers with usable versions
        # -- the deb spell skips ( the toolchain seat above already won
        # its priority , the 6bb1977 rider )
        cxx_sys, objdump_sys = (usable_binary("clang++"),
                                usable_binary("llvm-objdump"))
        if cxx_sys is not None and objdump_sys is not None:
            return ("clang : %s + %s ( b647e2e -- the deb spell skips )"
                    % (binary_banner(cxx_sys), objdump_sys))
        entries = [("%s_%s_amd64" % (p, SETUP_DEB_VER),
                    "%s%s_%s_amd64.deb" % (SETUP_DEB_URL, p, SETUP_DEB_VER))
                   for p in SETUP_DEBS]
        landed, missing = self._deb_batch(root, entries)
        for deb in landed:
            tracked_run(["dpkg-deb", "-x", str(deb), str(root / "root")])
        mbytes = sum(p.stat().st_size for p in landed) / 1e6
        ok = (bin_dir / "clang++").exists()
        text = ("clang-19 : %s at %s ( llvm-objdump : %s ; %d/%d debs , "
                "%.1f MB )"
                % ("landed" if ok else "FAILED", bin_dir,
                   "yes" if (bin_dir / "llvm-objdump").exists() else "MISSING",
                   len(landed), len(entries), mbytes))
        if missing:
            text += (" -- MISSING after the retry : %s ( the flaky-download "
                     "seat , the 94508a6 find -- re-run --setup )"
                     % ", ".join(missing))
        return text

    def _gdb_probe(self, bin_, env):
        code, out, err = tracked_run([str(bin_), "--version"], env=env)
        text = (out if out.strip() else err.strip()[:120])
        return text.splitlines()[0] if text.strip() else "no banner"

    def _gdb(self):
        """the de968a2 ask : gdb on the box ( the lessons ' tool pathway
        -- the rootless deb spell over the debian pool , the same shape
        as the clang-19 lane ; the embedded python rides the three
        python3.11 debs , the run needs the LD_LIBRARY_PATH + PYTHONHOME
        spell at the prefix )"""
        root = Path("/tmp/gdb13")
        bin_ = root / "root/usr/bin/gdb"
        env = dict(os.environ)
        env["LD_LIBRARY_PATH"] = str(root / "root/usr/lib/x86_64-linux-gnu")
        env["PYTHONHOME"] = str(root / "root/usr")
        if bin_.exists():
            return "gdb : already at %s -- %s" % (bin_, self._gdb_probe(bin_, env))
        # the b647e2e ask : the system gdb answers -- the deb spell skips
        gdb_sys = usable_binary("gdb")
        if gdb_sys is not None:
            return ("gdb : %s -- %s ( b647e2e )"
                    % (gdb_sys, binary_banner(gdb_sys)))
        entries = [(key, "%s%s%s" % (SETUP_GDB_URL, sub, fn))
                   for key, fn, sub in SETUP_GDB_DEBS]
        landed, missing = self._deb_batch(root, entries)
        for deb in landed:
            tracked_run(["dpkg-deb", "-x", str(deb), str(root / "root")])
        if not bin_.exists():
            why = ("the %d missing deb(s) never extracted ( %s )"
                   % (len(missing), ", ".join(missing)) if missing
                   else "the extracts failed ( dpkg-deb )")
            return ("gdb : FAILED -- %s ; the flaky-download seat , re-run "
                    "--setup ( the 94508a6 find )" % why)
        return ("gdb : landed at %s -- %s\n"
                "the run spell : LD_LIBRARY_PATH=%s PYTHONHOME=%s %s"
                % (bin_, self._gdb_probe(bin_, env),
                   env["LD_LIBRARY_PATH"], env["PYTHONHOME"], bin_))

    def _gviz_probe(self, bin_, env):
        code, out, err = tracked_run([str(bin_), "-V"], env=env)
        text = (out if out.strip() else err.strip()[:120])
        return text.splitlines()[0] if text.strip() else "no banner"

    def _graphviz(self):
        """the 6b5eccd ask : graphviz on the box ( the sweep_vs_eager md
        's visuals -- dot + the c-graph libs , the rootless deb spell
        over the debian pool , the same shape as the clang + gdb lanes ;
        the run needs the LD_LIBRARY_PATH spell at the prefix )"""
        root = Path("/tmp/gviz")
        bin_ = root / "root/usr/bin/dot"
        env = dict(os.environ)
        env["LD_LIBRARY_PATH"] = str(root / "root/usr/lib/x86_64-linux-gnu")
        if bin_.exists():
            return ("graphviz : already at %s -- %s\n"
                    "the run spell : LD_LIBRARY_PATH=%s %s"
                    % (bin_, self._gviz_probe(bin_, env),
                       env["LD_LIBRARY_PATH"], bin_))
        # the b647e2e ask : the system dot answers -- the deb spell skips
        dot_sys = usable_binary("dot")
        if dot_sys is not None:
            return ("graphviz : %s -- %s ( b647e2e )"
                    % (dot_sys, binary_banner(dot_sys)))
        entries = [("%s_%s_amd64" % (p, SETUP_GVIZ_VER),
                    "%s%s_%s_amd64.deb" % (SETUP_GVIZ_URL, p, SETUP_GVIZ_VER))
                   for p in SETUP_GVIZ_DEBS]
        landed, missing = self._deb_batch(root, entries)
        for deb in landed:
            tracked_run(["dpkg-deb", "-x", str(deb), str(root / "root")])
        if not bin_.exists():
            why = ("the %d missing deb(s) never extracted ( %s )"
                   % (len(missing), ", ".join(missing)) if missing
                   else "the extracts failed ( dpkg-deb )")
            return ("graphviz : FAILED -- %s ; the flaky-download seat , "
                    "re-run --setup ( the 94508a6 find )" % why)
        mbytes = sum(p.stat().st_size for p in landed) / 1e6
        return ("graphviz : landed at %s -- %s ( %d/%d debs , %.1f MB )\n"
                "the run spell : LD_LIBRARY_PATH=%s %s"
                % (bin_, self._gviz_probe(bin_, env), len(landed),
                   len(entries), mbytes, env["LD_LIBRARY_PATH"], bin_))

    def _present(self):
        """the presence check : git , gcc , gcov + the setup-lane tools
        ( the gdb prefix , the llvm-objdump deb , the graphviz prefix ) +
        the union delivery 's 7z route ( py7zr importable -- the plain
        zip form the fallback )"""
        found = {}
        for name in ("git", "gcc", "gcov"):
            found[name] = subprocess.run(["which", name], capture_output=True,
                                          text=True).stdout.strip()
        lines = ["%s : %s" % (n, f or "NOT on PATH") for n, f in found.items()]
        lines.append("7z : py7zr importable ( the delivery 's 7z form )"
                     if module_answers("py7zr")
                     else "7z : py7zr NOT importable ( the zip fallback "
                          "meanwhile )")
        for name, path in (("gdb", "/tmp/gdb13/root/usr/bin/gdb"),
                           ("llvm-objdump",
                            "/tmp/clang19/root/usr/lib/llvm-19/bin/llvm-objdump"),
                           ("dot", "/tmp/gviz/root/usr/bin/dot")):
            where = (path if Path(path).exists()
                     else (usable_binary(name)
                           or "NOT installed ( the setup lanes )"))
            lines.append("%s : %s" % (name, where))
        if self.toolchain is not None:
            lines.append("toolchain : %s ( the LLVM lane rides it )"
                         % self.toolchain)
        return "\n".join(lines)


# -------------------------------------------- the commit protocol ( the engine )
# ( THE MERGE-THE-TWO taken home : the engine that lived in
#   commit_protocol.py rides INSIDE cmd.py now -- the 5695a51 ask : the
#   author deleted the engine file upstream ( the __pycache__ cure -- a
#   single file imports NOTHING local ) , so the run_protocol /
#   finish_session seats landed here as the CommitProtocol class )


class CommitProtocol:
    """THE COMMIT PROTOCOL ( the d31a0c1 three-in-one ) -- the engine the
    --commit / --finish seats drive . the archive contract ( the
    e0745e1 + d0c99f6 + 736e131 + 6a8af75 rulings -- the full story
    rides the seats ' own docstrings ) : every commit auto-archives a
    per-repo backup zip , the download dir IS THE FILE DELIVERY
    ARCHIVE ( the newest backup PER REPO KEY keeps -- the others sweep
    ) , + the finish unions the sibling repos ' newest backups into
    THE ONE delivery file ( 7z when py7zr answers , zip the fallback
    , never both )"""

    def __init__(self, repo, console, log):
        self.repo = repo
        self.console = console
        self.log = log

    # ---- the lessons.md spells ( the tool seat )

    def ensure_module(self, module_name):
        """the lessons.md spell : ` pip install <module> ` -- importable after"""
        try:
            __import__(module_name)
            return True
        except ImportError:
            pass
        subprocess.run([sys.executable, "-m", "pip", "install",
                       module_name, "-q"], capture_output=True)
        try:
            __import__(module_name)
            return True
        except ImportError:
            self.console.meta("( the %s module unavailable -- the step is "
                              "skipped )" % module_name)
            return False

    def pip_tool(self, name, venv_bin=DEFAULT_VENV_BIN):
        """the lessons.md spell : ` pip install <name> ` -- the binary lands
        in the venv ( the PATH may not carry it on a fresh box )"""
        found = shutil.which(name)
        if found:
            return found
        venv = Path(venv_bin) / name
        if venv.exists():
            return str(venv)
        subprocess.run([sys.executable, "-m", "pip", "install", name, "-q"],
                      capture_output=True)
        found = shutil.which(name) or str(venv)
        if Path(found).exists():
            return found
        self.console.meta("( %s not found -- the step is skipped )" % name)
        return None

    def _format_one(self, clang_bin, path):
        """one clang-format run ( the parallel seat 's own unit -- the
        168e16e review : the runs key by their FILE so the drain order
        never scrambles the failure report )"""
        return subprocess.run([clang_bin, "-i", "--style=LLVM", str(path)],
                              capture_output=True, text=True)

    def clang_format_changed(self, clang_bin):
        """the changed .hpp/.cpp files , one clang-format process per file in
        PARALLEL ( clang-format is single-threaded -- the author 's own
        note ) , --style=LLVM -- NO caution list ( the 78da4d0 ruling ) ;
        the 168e16e review : the pooled wait rides ParkedPool + poll_jobs
        ( the commit pass answers ^C like every pooled seat )"""
        status = git(self.repo, "status", "--porcelain")
        changed = [line[3:] for line in status.stdout.splitlines()
                   if line[3:].endswith((".hpp", ".cpp"))]
        if not changed:
            self.console.meta("( no formattable changed files )")
            return
        runs = {}
        with ParkedPool(min(16, len(changed))) as pool:
            jobs = {pool.submit(self._format_one, clang_bin,
                                self.repo / f): f for f in changed}
            for job in poll_jobs(list(jobs)):
                runs[jobs[job]] = job.result()
        bad = [f for f in changed if runs[f].returncode != 0]
        self.console.line("clang-format : %d file(s)%s"
                          % (len(changed),
                             " -- FAILED on: " + ", ".join(bad) if bad else ""))

    def report_and_merge(self):
        """the fetch + the new commits ' report ( the messages + the files
        changed ONLY ) + the MERGE ( the standing ' the pull is in , the
        session rides on top ' merge , automated -- on a conflict the
        merge aborts , the report stands , the manual handling takes the
        next step )"""
        git(self.repo, "fetch", "origin")
        branch = git_branch(self.repo)
        report = git(self.repo, "log", "HEAD..origin/%s" % branch, "--stat",
                     "--format=%n=== %h %ad ===%n%B", "--date=short")
        if report.stdout.strip():
            self.console.line(trim_report(report.stdout.strip()))
            merge = git(self.repo, "merge", "origin/%s" % branch, "-m",
                        "merge origin/%s ( the upstream ask batch -- the "
                        "messages + the files changed reported above ) : the "
                        "pull is in , the session rides on top" % branch)
            if merge.returncode != 0:
                git(self.repo, "merge", "--abort")
                self.console.meta("( the merge CONFLICTS -- aborted ; the "
                                  "local commit still lands )")
            else:
                # THE 32d84cf ASK ( the token economy ) : the MERGED batch
                # marks the tip -- the post-commit check does NOT re-print
                # the same batch ( the arrival double-print inside ONE
                # protocol run dies ; a conflicted-aborted merge keeps it )
                mark_upstream_seen(self.repo)
        else:
            # THE 2f0f96b TOKEN ECONOMY : the protocol 's own quiet line
            # rides the same saw-map ( once per quiet era )
            if session_saw("upstream") != "quiet":
                session_saw("upstream", "quiet")
                self.console.meta("( ○ upstream quiet )")

    def merge_riders(self, explicit=None):
        """THE --merge FAMILY ( the 86777a0 + 2170151 riders -- the common
        operation gets its own lane ) : the bounded fetch + the report +
        THE MERGE , the standing rider-message convention ( ` merge
        origin/<branch> : the newest riders ( <the subjects> ) ` ) -- an
        explicit message overrides ; the clang-format pass folds back into
        the merge commit ( the --amend seat ) , the sha-postfixed backup +
        the sweep ride ; on a conflict the merge aborts ( the report
        stands , the manual handling takes the next step ) ; quiet answers
        quiet ( NO empty merge commits )"""
        fetch = git_fetch(self.repo)
        if fetch.returncode != 0:
            why = (fetch.stderr.strip().splitlines() or [""])[0][:160]
            self.console.meta("( the fetch FAILED : %s )" % why)
            return 1
        branch = git_branch(self.repo)
        report = git(self.repo, "log", "HEAD..origin/%s" % branch, "--stat",
                     "--format=%n=== %h %ad ===%n%s", "--date=short")
        text = report.stdout.strip()
        if not text:
            self.console.meta("( ○ upstream quiet -- nothing to merge )")
            return 0
        self.console.rule("⚑ upstream : the merge batch")
        for line in trim_report(text).splitlines():
            self.console.line(line)
        subs = []
        lines = text.splitlines()
        for i, line in enumerate(lines):
            if line.startswith("===") and i + 1 < len(lines):
                subs.append(lines[i + 1].strip())
        message = explicit if explicit else (
            "merge origin/%s : the newest riders ( %s )"
            % (branch, " ; ".join(subs)))
        merge = git(self.repo, "merge", "origin/%s" % branch, "-m", message)
        if merge.returncode != 0:
            git(self.repo, "merge", "--abort")
            self.console.meta("( the merge CONFLICTS -- aborted ; the report "
                              "stands , the manual handling takes the next "
                              "step )")
            return 1
        mark_upstream_seen(self.repo)
        # the format pass folds into the merge commit ( the amend seat )
        tc_cf = toolchain_binary(toolchain_dir(), "clang-format")
        clang_bin = tc_cf or self.pip_tool("clang-format")
        if clang_bin:
            self.clang_format_changed(clang_bin)
        status = git(self.repo, "status", "--porcelain")
        if status.stdout.strip():
            git(self.repo, "add", "-A")
            git(self.repo, "commit", "--amend", "--no-edit")
        new_sha = git(self.repo, "rev-parse", "--short", "HEAD").stdout.strip()
        self._single_archive(new_sha)
        self.console.line("merged + archived %s" % new_sha)
        files_changed = git(self.repo, "diff-tree", "--no-commit-id",
                            "--name-status", "-r", "HEAD")
        self.console.line("files changed this merge :")
        self.console.line(files_changed.stdout.strip() or "( none )")
        return 0

    def zip_repo(self, out_path):
        """the backup zip walker ( .git INCLUDED -- the recovery vehicle ;
        the walk sorted for determinism ) -- THE 217f980 CURE : the
        bytecode-cache seat ( __pycache__ ) NEVER rides the vehicles ,
        a walk over the DISK sees what git ignores ( the dir only ever
        reappears when this file gets IMPORTED as a module -- a
        py_compile probe or an import -- never from the plain run ) ;
        THE 168e16e REVIEW : the vehicle lands ATOMIC ( the tmp +
        os.replace spell ) -- a crash mid-walk never leaves a HALF zip
        masquerading as the recovery vehicle ;
        THE 1cd0714-ROUND CURE : the walk IS GIT 'S OWN VIEW (
        ls-files cached + others --exclude-standard ) -- the disk walk
        saw EVERYTHING git ignores ( the 2-GB build dir 's pch rode
        the vehicle , the 64-MB delivery never landed ) ; cmd.log rides
        EXPLICITLY ( the local record the backups always carried
        despite the ignore )"""
        # the pid-suffixed tmp ( the 4ea67a6 round 's guard ) : the
        # auto-backup loop child + the dom 's own commit may zip the SAME
        # sha in PAR -- one shared tmp name would interleave
        tmp = out_path.with_name("%s.%d.tmp" % (out_path.name, os.getpid()))
        with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED) as zf:
            listed = git(self.repo, "ls-files", "--cached", "--others",
                         "--exclude-standard").stdout.splitlines()
            for rel in sorted(listed):
                full = self.repo / rel
                if full.is_file():
                    zf.write(full, str(Path(REPO_NAME) / rel))
            # the local record the ignore hides ( the standing shape )
            log = self.repo / "mjz_lib" / "graph" / "test" / "cmd.log"
            if log.is_file():
                zf.write(log, str(Path(REPO_NAME) / "mjz_lib/graph/test/cmd.log"))
            # the .git vehicle ( every branch )
            for root, dirs, files in os.walk(self.repo / ".git"):
                dirs.sort()
                dirs[:] = [d for d in dirs if d != "__pycache__"]
                for name in sorted(files):
                    full = Path(root) / name
                    zf.write(full, str(Path(REPO_NAME) /
                              full.relative_to(self.repo)))
        os.replace(tmp, out_path)

    # ---- the seats

    def run(self, message, finish=False):
        """THE COMMIT PROTOCOL ( the d31a0c1 three-in-one , the be30246
        fix , the 5ebbb9f pattern ) -- the --commit door drives it"""
        self.log.append("--commit : the protocol rides ( %s )" % message[:120])
        download = DOWNLOAD
        download.mkdir(parents=True, exist_ok=True)

        # the sha the LAST protocol commit left rides BEFORE the fetch+merge
        # moves HEAD ( the be30246 fix -- the merge commit 's own sha names
        # a zip that never existed , the real old zip leaked exactly so )
        old_sha = git(self.repo, "rev-parse", "--short", "HEAD").stdout.strip()

        # ---- ( 1 ) the upstream fetch + the report + the merge ----
        self.console.banner("① upstream fetch + the added commits")
        self.report_and_merge()

        # ---- ( 2 ) the clang-format pass + the local commit + the snapshot
        self.console.banner("② the clang-format pass + the local commit")
        # the e00fc58 rider : the active toolchain 's own clang-format
        # wins ( the saved / env choice -- the SAME binary the setup lane
        # rode ) , pip_tool the fallback
        tc_cf = toolchain_binary(toolchain_dir(), "clang-format")
        clang_bin = tc_cf or self.pip_tool("clang-format")
        if tc_cf is not None:
            self.console.meta("( clang-format : the toolchain %s rides -- pip "
                              "skips )" % tc_cf.parent)
        if clang_bin:
            self.clang_format_changed(clang_bin)
        # THE e982be3 ASK : the session store 's persistent snapshot saves
        # at EVERY commit ( a mid-session crash loses nothing -- the
        # finish still does the full migration + the destroy )
        try:
            tasks = TaskSeat(self.console, self.log)._load() or []
            ctx = json.loads(CONTEXT_FILE.read_text(encoding="utf-8")) \
                if CONTEXT_FILE.exists() else {}
            ctx.setdefault("_conflict_policy", NOTES_CONFLICT_POLICY)
            ctx["session_tasks"] = tasks
            tmpc = CONTEXT_FILE.with_suffix(".json.tmp")
            tmpc.write_text(json.dumps(ctx, ensure_ascii=False, indent=1),
                           encoding="utf-8")
            os.replace(tmpc, CONTEXT_FILE)
        except Exception:
            pass
        git(self.repo, "add", "-A")
        # THE AUTHOR 'S TRACKED FORM ( the 67c0d47 + bfa95b8 + c6cfecf
        # commits ) : cmd.log rides TRACKED -- the 2c42da6 log-local
        # ruling reversed by his own pushes ; the add -A above stages
        # the tracked log 's updates ( the gitignore line stays
        # harmless on a tracked file ) , the untrack seat RETIRED .
        status = git(self.repo, "status", "--porcelain")
        if not status.stdout.strip():
            self.console.meta("( nothing to commit )")
        else:
            commit = git(self.repo, "commit", "-m", message)
            if commit.returncode != 0:
                self.console.line("commit FAILED : %s" % commit.stderr.strip())
                return 1
            self.console.line("committed %s" % git(
                self.repo, "rev-parse", "--short", "HEAD").stdout.strip())
        # the zip 's sha is ALWAYS the CURRENT HEAD ( a clean upstream merge
        # moved it even when nothing local landed -- the other be30246 seat )
        new_sha = git(self.repo, "rev-parse", "--short", "HEAD").stdout.strip()

        # ---- ( 3 ) the sha-postfixed backup zip + the SWEEP + the report
        self.console.banner("③ the zip + the cleanup + the files changed")
        # THE 5ebbb9f ask : the backup zips follow THE PATTERN --
        # <name>_<sha>_backup.zip -- so the recovery pattern is well-defined
        # ; THE d27b551 ask : EVERY commit auto-archives ( the single
        # archive FORM -- no 7z ) ; THE 6a8af75 ask : the download dir IS
        # the file delivery archive -- the newest backup PER REPO KEY
        # keeps , the previous-commit + the per-branch siblings sweep
        self._single_archive(new_sha)
        self.console.line("( last protocol sha %s -- the folder swept )" % old_sha)
        files_changed = git(self.repo, "diff-tree", "--no-commit-id",
                             "--name-status", "-r", "HEAD")
        self.console.line("files changed this commit :")
        self.console.line(files_changed.stdout.strip() or "( none )")

        # ---- ( 4 ) the finish rider : the session-end seat ----
        if not finish:
            return 0
        self.console.line("")
        return self.finish_session()

    def _single_archive(self, new_sha, refresh_only=False, quiet_ls=False):
        """THE d27b551 + 6a8af75 ASKS : the sha-postfixed backup zip
        ( .git included , the stdlib walker -- NO py7zr lane ) is the ONE
        per-repo archive FORM ; EVERY protocol commit leaves one ; THE
        6a8af75 FILE DELIVERY ARCHIVE : the download dir carries only
        THE delivery file + the NEWEST backup PER REPO KEY ( the first
        name component -- the 612cd07 grouping : a single repo 's per-
        BRANCH zips collapse , the newest wins , its .git carries every
        branch ) -- the previous-commit zips + the per-branch siblings
        SWEEP ( the e0745e1 never-sweep rule retired by the author 's
        own ask -- the newest backup IS the reset recovery vehicle ) ,
        so do the RETIRED forms ( the plain zip twin + the per-repo 7z
        leftovers + the legacy non-backup <sha>.zip ) ; refresh_only (
        the finish seat ) skips the write when the newest backup already
        rides this sha ; quiet_ls ( the 2f0f96b token economy ) skips
        the dir listing when the SAME protocol run already showed it"""
        download = DOWNLOAD
        download.mkdir(parents=True, exist_ok=True)
        zip_path = download / ("%s_%s_backup.zip" % (REPO_NAME, new_sha))
        if refresh_only and zip_path.exists():
            self.console.meta("( the backup rides this sha -- refresh skips )")
        else:
            self.zip_repo(zip_path)
            self.console.line("zipped %s" % zip_path)
        # the sweep : the RETIRED forms ( the plain zip twin , the 7z
        # leftovers -- the d27b551 single-archive ask -- + the legacy
        # non-backup <sha>.zip ) + THE 6a8af75 BACKUP COLLAPSE -- the
        # download dir IS the file delivery archive : per REPO KEY ( the
        # first name component , the 612cd07 grouping ) the NEWEST
        # *_backup.zip keeps , the previous-commit + the per-branch
        # siblings sweep ( the surviving zip 's .git carries every
        # branch , the author 's own 6a8af75 ruling ; the e0745e1
        # never-sweep rule retired by it -- the newest backup is the
        # mid-session reset 's recovery vehicle )
        stale = sorted(p for p in
                       download.glob("%s_[0-9a-f]*.zip" % REPO_NAME)
                       if "_backup" not in p.name)
        stale += sorted(download.glob("%s.zip" % REPO_NAME))     # the retired twin
        stale += sorted(download.glob("%s.7z*" % REPO_NAME))    # the retired 7z seat
        newest = {}
        for p in download.glob("*_backup.zip"):
            repo = p.name[:-len("_backup.zip")].split("_", 1)[0]
            old = newest.get(repo)
            if old is None or (p.stat().st_mtime, p.name) > (
                    old.stat().st_mtime, old.name):
                newest[repo] = p
        stale += [p for p in download.glob("*_backup.zip")
                  if p not in newest.values()]
        for p in stale:
            p.unlink()
        if stale:
            self.console.line("deleted %d superseded archive file(s) : %s"
                             % (len(stale), ", ".join(p.name for p in stale)))
        # THE 2026-12-31 CHAT ASK : every backup zip now rides with its
        # repodiff twin ( the 2-zips shape -- the commit protocol + the
        # auto-backup loop + the finish refresh ALL land here )
        self._write_repodiff("zip")
        # the 5ebbb9f ls : the download dir shown every protocol run --
        # THE 2f0f96b TOKEN ECONOMY : exactly ONE listing per protocol
        # run ( quiet_ls skips it when the SAME run 's own commit step
        # already listed the dir -- the finish 's refresh seat )
        if not quiet_ls:
            entries = ", ".join(sorted(p.name for p in download.iterdir()))
            self.console.line("the download dir : %s" % (entries or "( empty )"))
        return zip_path

    def _write_repodiff(self, ext="zip"):
        """THE REPODIFF TWIN ( the author 's 2026-12-31 chat asks : " make
        2 delivery files one is the usual , the other is
        repodiff_<latest-commit>.7z , the same for autobackup and 2 .zips "
        + the 45a3e69 refinement : " make the
        repodiff_<session-id>_session.7z , ( zip on fallback ) the
        pattern to look out for for deleting older versions is that ,
        also the diff is based on each repos latest upstream " ) : the
        SMALL update sibling every protocol zip carries -- the files
        changed between origin/<branch> ( the repo 's latest fetched
        upstream ) and HEAD , repo-relative + the README ( the apply
        spell + both shas ) + the DELETED list ( the empty-not-remove
        rule needs the names ) ; THE NAME : repodiff_<session-id>_session
        .<ext> -- the session stamp the store carries ( the finish
        caches it BEFORE the store dies ) ; THE FORMS : the zip twin
        rides EVERY backup zip ( the commit protocol + the auto-backup
        loop + the finish refresh -- the 2-zips shape ) , the 7z twin (
        max compression ) rides the finish beside delivery.7z ( py7zr
        missing = the zip fallback ) ; THE SWEEP : the NAME PATTERN --
        every repodiff* file that is not THIS session 's two names dies
        ( the older sessions ' twins + the legacy sha-named forms ) ; NO
        repodiff when origin/<branch> is absent ( the fresh-clone face )
        or when NOTHING is ahead ( every twin sweeps -- the dir never
        carries an already-applied update )"""
        download = DOWNLOAD
        branch = git_branch(self.repo)
        base = "origin/%s" % branch
        if git(self.repo, "rev-parse", "--verify", "--quiet",
               base).returncode != 0:
            self.console.meta("( repodiff skips -- no %s yet )" % base)
            return None
        sha = git(self.repo, "rev-parse", "--short", "HEAD").stdout.strip()
        base_sha = git(self.repo, "rev-parse", "--short",
                       base).stdout.strip()
        sid = getattr(self, "_sid", None) or session_get("session")
        if not sid:
            # THE REPEATED-FINISH FACE : the store died at an earlier
            # finish -- an existing twin 's stamp IS the session ( the
            # name pattern the 45a3e69 ask made the source of truth ) ,
            # so the twins stay name-stable across the repeated
            # finishes instead of churning to fresh stamps + sweeping
            # each other ; a clean dir falls back to the timestamp form
            for p in download.glob("repodiff_*_session.*"):
                m = re.match(r"repodiff_(\d+)_session\.", p.name)
                if m:
                    sid = m.group(1)
                    break
        if not sid:
            sid = time.strftime("%Y%m%d%H%M%S")
        form = ext if (ext != "7z" or self.ensure_module("py7zr")) else "zip"
        dest = download / ("repodiff_%s_session.%s" % (sid, form))
        if dest.exists():
            # THE 60s-LOOP GUARD : the auto-backup loop re-runs
            # _single_archive at an UNCHANGED HEAD -- the twin already
            # rides this exact ( base , head ) pair , rebuild only when
            # either moved ( the README inside carries both )
            try:
                if form == "7z":
                    import py7zr
                    with py7zr.SevenZipFile(dest) as z:
                        old = z.read(["repodiff-README.md"])[
                            "repodiff-README.md"].read().decode(
                                "utf-8", "replace")
                else:
                    with zipfile.ZipFile(dest) as zf:
                        old = zf.read("repodiff-README.md").decode(
                            "utf-8", "replace")
                if ("between %s " % base_sha) in old \
                        and ("%s ( my HEAD" % sha) in old:
                    return dest
            except Exception:
                pass          # an unreadable twin : rebuild it
        # --no-renames : a rename = D ( old ) + A ( new ) -- both lists
        # stay honest ( the rename-detection default would hide the old
        # path from the DELETED list )
        present = [l for l in git(self.repo, "diff", "--name-only",
                                  "--no-renames", "--diff-filter=ACMRT",
                                  base, "HEAD").stdout.splitlines()
                   if l.strip()]
        deleted = [l for l in git(self.repo, "diff", "--name-only",
                                  "--no-renames", "--diff-filter=D",
                                  base, "HEAD").stdout.splitlines()
                   if l.strip()]
        keep = {download / ("repodiff_%s_session.zip" % sid),
                download / ("repodiff_%s_session.7z" % sid)}
        if not present and not deleted:
            gone = [p for p in download.glob("repodiff*") if p.exists()]
            for p in gone:
                p.unlink()
            if gone:
                self.console.meta("( repodiff : nothing ahead of %s -- %d "
                                  "twin(s) swept )" % (base, len(gone)))
            return None
        readme = ("# repodiff_%s_session.%s -- the update twin ( %s )\n\n"
                  "%d changed + %d deleted file(s) between %s ( your\n"
                  "latest fetched upstream ) and %s ( my HEAD ) . APPLY :\n"
                  "extract OVER the repo copy ( the paths r repo-relative )\n"
                  "; the deleted names ride repodiff-DELETED.txt ( the\n"
                  "empty-not-remove rule -- empty them by hand ) .\n"
                  % (sid, form, time.strftime("%Y-%m-%d"), len(present),
                     len(deleted), base_sha, sha))
        deleted_txt = ("# deleted since %s ( empty them , never remove )\n"
                       "%s\n" % (base_sha, "\n".join(deleted)))
        tmp = dest.with_name(".%s.%d.tmp" % (dest.name, os.getpid()))
        try:
            if form == "7z":
                import py7zr
                with py7zr.SevenZipFile(tmp, "w", filters=[
                        {"id": py7zr.FILTER_LZMA2, "preset": 9}]) as z:
                    z.writestr(readme, arcname="repodiff-README.md")
                    if deleted:
                        z.writestr(deleted_txt, arcname="repodiff-DELETED.txt")
                    for rel in sorted(present):
                        z.write(str(self.repo / rel), arcname=rel)
            else:
                with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED) as zf:
                    zf.writestr("repodiff-README.md", readme)
                    if deleted:
                        zf.writestr("repodiff-DELETED.txt", deleted_txt)
                    for rel in sorted(present):
                        zf.write(str(self.repo / rel), rel)
            os.replace(tmp, dest)            # the 168e16e atomic rule
        except Exception as exc:
            try:
                tmp.unlink()
            except Exception:
                pass
            self.console.meta("( repodiff failed : %s )" % exc)
            self.log.append("repodiff FAILED : %r" % exc)
            return None
        # THE 45a3e69 SWEEP : the NAME PATTERN owns the rule -- every
        # repodiff* that is not THIS session 's two names dies ( the older
        # sessions ' twins + every legacy form )
        swept = 0
        for p in download.glob("repodiff*"):
            if p not in keep and p != dest:
                p.unlink()
                swept += 1
        if swept:
            self.console.meta("( repodiff : %d older twin(s) swept )" % swept)
        self.console.line("repodiff : %s ( %d files , %d deleted )"
                          % (dest.name, len(present), len(deleted)))
        self.log.append("repodiff %s | %d files , %d deleted"
                        % (dest.name, len(present), len(deleted)))
        return dest

    def finish_session(self):
        """the session-end seat : the fetch loop until quiet + the final
        backup refresh + THE UNION DELIVERY ( see _single_archive +
        _union_delivery -- the seats carry the contracts ) ; repeated
        finishes just override the one delivery file"""
        self.log.append("--finish : the session-end seat")
        self.console.banner("the session-end finish")
        # THE 45a3e69 ASK : the repodiff twin 's name rides the SESSION
        # stamp -- captured HERE , before the store 's destroy below
        # leaves _write_repodiff without it
        self._sid = session_get("session")
        for _ in range(8):
            git(self.repo, "fetch", "origin")
            branch = git_branch(self.repo)
            pending = git(self.repo, "log", "HEAD..origin/%s" % branch,
                          "--oneline")
            if not pending.stdout.strip():
                self.console.meta("( the loop closes -- quiet )")
                break
            self.console.meta("( %d new -- the report + the merge )" % len(
                                   pending.stdout.strip().splitlines()))
            self.report_and_merge()
        else:
            self.console.meta("( still busy after 8 -- the manual handling "
                              "continues )")
        # THE d27b551 + e0745e1 ASKS : the single archive FORM -- the
        # finish refreshes the backup zip AT THE FINAL SHA only when the
        # newest backup does not already ride it ( a clean upstream merge
        # may have moved HEAD past the commit 's zip ) ; every backup
        # keeps ( the mid-session reset recovery seats )
        final_sha = git(self.repo, "rev-parse", "--short",
                        "HEAD").stdout.strip()
        # THE e46d954 + 8eb927b ASKS : the undone session tasks move to
        # TODO.md ( marked as old tasks that may be outdated ) + the
        # session store is DESTROYED ( its persistent contents saved --
        # the notes live in cmd.context.json , the leftover tasks in
        # TODO.md ) -- the conflict problem dies with the transient file
        leftover = TaskSeat(self.console, self.log)._load() or []
        if leftover:
            todo = TodoSeat(self.console, self.log)
            lines = todo._load()
            if lines is not None:
                for t in leftover:
                    lines.append("- [ ] %s ( an OLD SESSION TASK -- may be "
                                 "outdated )" % t)
                todo._save(lines)
            self.console.line("moved %d undone task(s) to TODO.md" % len(leftover))
        try:
            TASKS_FILE.unlink()
            self.console.meta("( the store destroyed -- the contents live in "
                              "cmd.context.json + TODO.md )")
        except FileNotFoundError:
            pass
        self._single_archive(final_sha, refresh_only=True, quiet_ls=True)
        # THE d0c99f6 + 736e131 + 6a8af75 ASKS : THE SINGLE DELIVERY --
        # the union over every repo 's newest backup zip ( the folder 's
        # newest-per-repo shape rides the _single_archive sweep )
        self._union_delivery()
        # THE 2026-12-31 CHAT ASK : THE 2-FILE DELIVERY -- the union ( the
        # usual ) + the repodiff twin at the final sha ( the 7z form ,
        # max compression )
        self._write_repodiff("7z")
        self.console.line("THE SESSION-END FINISHED -- the context rides "
                          "graph/test/{CONTINUE,IMPORTANT,SESSION_SUMMARY,"
                          "ALGO,TESTS,lessons,TODO}.md")
        return 0

    def _union_delivery(self):
        """THE d0c99f6 + 736e131 + 612cd07 ASKS : THE SINGLE DELIVERY --
        the UNION of every repo 's NEWEST ` <name>_<sha>_backup.zip `
        found in the download dir ( N different repos with the backup
        prefix answer the union of their N contents -- valid because the
        commits r fresh : the overlapping vendor trees ride identical
        content ) ; THE 612cd07 GROUPING : the repo key is the FIRST
        name component ( a single repo 's per-BRANCH zips collapse --
        the newest wins , its .git carries every branch ) ; the
        download dir IS the file delivery archive ( the 6a8af75 ask :
        the newest backup PER REPO KEY keeps -- the _single_archive
        sweep holds the shape ) ; THE ONE delivery file -- the 7z form
        when py7zr answers , the plain zip form the fallback , NEVER
        both ( the written form sweeps the other ) ; THE 8010e1f
        VERIFICATION SEAT ( the " it didnt have minijzc tho " find :
        the author 's copy lost a whole repo ) -- the written delivery
        REOPENS + every source repo 's file count verifies per root (
        a missing root or a short count is a LOUD failure , never a
        silent short delivery )"""
        download = DOWNLOAD
        download.mkdir(parents=True, exist_ok=True)
        newest = {}
        for p in download.glob("*_backup.zip"):
            stem = p.name[:-len("_backup.zip")]
            repo = stem.split("_", 1)[0]        # the 612cd07 one-repo key
            old = newest.get(repo)
            if old is None or p.stat().st_mtime > old.stat().st_mtime:
                newest[repo] = p
        if not newest:
            self.console.meta("( no backup zips found -- the union seat "
                              "skips )")
            return None
        self.console.line("the union : %d repo(s) -- %s" % (
            len(newest), ", ".join(newest[r].name for r in sorted(newest))))
        tmp = download / ".union_tmp"
        if tmp.exists():
            shutil.rmtree(tmp)
        tmp.mkdir()
        try:
            for repo in sorted(newest):
                with zipfile.ZipFile(newest[repo]) as zf:
                    zf.extractall(tmp)
            if self.ensure_module("py7zr"):
                import py7zr
                out = download / "delivery.7z"
                tmpf = download / "delivery.7z.tmp"
                if tmpf.exists():
                    tmpf.unlink()
                with py7zr.SevenZipFile(tmpf, "w") as z:
                    for child in sorted(tmp.iterdir()):
                        z.writeall(str(child), arcname=child.name)
                if out.exists():
                    out.unlink()
                os.replace(tmpf, out)
                self.console.line("delivered %s ( the union 7z )" % out)
            else:
                out = download / "delivery.zip"
                tmpf = download / "delivery.zip.tmp"
                if tmpf.exists():
                    tmpf.unlink()
                with zipfile.ZipFile(tmpf, "w", zipfile.ZIP_DEFLATED) as zf:
                    for child in sorted(tmp.iterdir()):
                        for root, dirs, files in os.walk(child):
                            dirs.sort()
                            for fn in sorted(files):
                                full = Path(root) / fn
                                zf.write(full, str(
                                    full.relative_to(tmp)))
                if out.exists():
                    out.unlink()
                os.replace(tmpf, out)
                self.console.line("delivered %s ( the union zip -- py7zr "
                                  "unavailable )" % out)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
        # THE 8010e1f ASK : the written delivery verifies BEFORE the
        # one-form sweep -- every source repo 's root + file count in
        # the reopened archive ( a lost repo = a LOUD failure )
        self._verify_delivery(out, newest)
        # THE 736e131 RULE : exactly ONE delivery form -- the other dies
        written = out.name
        for other in ("delivery.7z", "delivery.zip"):
            if other != written:
                dead = download / other
                if dead.exists():
                    dead.unlink()
                    self.console.line("removed %s ( the one-form rule )" % other)
        # THE 2f0f96b TOKEN ECONOMY : NO second listing here -- the
        # protocol run 's own _single_archive ls ( the 5ebbb9f ask )
        # already showed the dir , the delivery + verification lines
        # above report the union 's own state
        return out

    def _verify_delivery(self, out, sources):
        """THE 8010e1f ASK ( the author 's " it didnt have minijzc tho "
        find -- the copy he received lost a whole repo ) : the written
        delivery REOPENS + every source repo 's root presence + file
        count verifies ( per-root parity against the source backup zip
        -- a missing root or a short count is a LOUD failure line ,
        never a silent short delivery )"""
        try:
            if out.name.endswith(".7z"):
                import py7zr
                with py7zr.SevenZipFile(out) as z:
                    names = [i.filename for i in z.list()
                             if not i.is_directory]
            else:
                with zipfile.ZipFile(out) as z:
                    names = [n for n in z.namelist()
                            if not n.endswith("/")]
        except Exception as exc:
            self.console.line("THE DELIVERY VERIFICATION FAILED : %s "
                              "does not reopen ( %s )" % (out.name, exc))
            return False
        carried = {}
        for n in names:
            root = n.split("/", 1)[0]
            carried[root] = carried.get(root, 0) + 1
        ok = True
        for repo in sorted(sources):
            with zipfile.ZipFile(sources[repo]) as zf:
                roots = sorted({n.split("/", 1)[0]
                                for n in zf.namelist()})
                root = roots[0]
                want = len([n for n in zf.namelist()
                            if not n.endswith("/")])
            got = carried.get(root, 0)
            if got != want:
                ok = False
                self.console.line("THE DELIVERY VERIFICATION FAILED : %s "
                                  "carries %d %s file(s) -- the source "
                                  "%s answers %d" % (out.name, got, root,
                                                     sources[repo].name,
                                                     want))
            else:
                self.console.line("the delivery verified : %s carries %d "
                                  "%s file(s) ( from %s )" % (
                                      out.name, got, root,
                                      sources[repo].name))
        return ok


# -------------------------------------------------------- the search seats
# ( the 0dfda7b ask : the repo grep + the algo.json seats ride the
# wrapper itself -- no rg shell-out , the search is plain python )


class GrepSeat:
    """the --grep seat ( the 0dfda7b ask ) : the recursive regex search
    under the caller 's cwd ( --cwd= scopes the root ) -- the walk skips
    .git / __pycache__ / the non-text files , every match prints as
    path : line-no : text through the Console ( the mark pass + --out
    ride the same lane ) ; 0 matches answer 1 ( the grep convention )"""

    SKIP_DIRS = {".git", "__pycache__", ".cache", "node_modules"}
    TEXT_SUFFIXES = {".hpp", ".cpp", ".h", ".c", ".hppm", ".py", ".md",
                     ".txt", ".sh", ".cmake", ".json", ".yml", ".yaml",
                     ".log", ""}

    def __init__(self, console, log):
        self.console = console
        self.log = log

    def run(self, pattern, opts):
        try:
            rx = re.compile(pattern)
        except re.error as exc:
            self.console.line("cmd.py : --grep pattern : %s" % exc)
            return 2
        root = Path(opts.cwd).resolve() if opts.cwd else Path.cwd()
        if opts.cwd:
            self.console.rule("grep : %s ( under %s )" % (pattern, root))
        else:
            self.console.rule("grep : %s" % pattern)
        matches = 0
        files = 0
        for path in sorted(root.rglob("*")):
            if not path.is_file():
                continue
            if any(part in self.SKIP_DIRS for part in path.parts):
                continue
            if path.suffix.lower() not in self.TEXT_SUFFIXES:
                continue
            try:
                text = path.read_text(encoding="utf-8", errors="ignore")
            except Exception:
                continue
            files += 1
            rel = path.relative_to(root)
            for no, line in enumerate(text.splitlines(), 1):
                if rx.search(line):
                    self.console.line("%s:%d:%s" % (rel, no, line))
                    matches += 1
        self.console.meta("( %d matches in %d files )" % (matches, files))
        self.log.append("grep %s | %d matches in %d files"
                        % (pattern, matches, files))
        # the 168e16e review : the documented convention holds now -- 0
        # matches answer 1 ( the old code answered 0 on the no-match walk )
        # , a walk that found NOTHING searchable answers 2
        return 0 if matches else (1 if files else 2)


class TodoSeat:
    """the --new-todo / --del-todo seats ( the 4db15ad ask -- the quality-
    of-life lanes for TODO.md ) : --new-todo=TEXT inserts ` - [ ] TEXT ` at
    the head of the action items ( newest first -- the file 's own
    convention ) ; --del-todo=PATTERN removes every ` - [ ] ` item whose
    text matches the regex ; the writes land through tmp+replace"""

    def __init__(self, console, log, path=None):
        self.console = console
        self.log = log
        self.path = Path(path) if path else REPO / "mjz_lib/graph/test/TODO.md"

    def _load(self):
        try:
            return self.path.read_text(encoding="utf-8").splitlines()
        except Exception as exc:
            self.console.meta("( TODO.md unreadable : %s -- the seat skips )"
                              % exc)
            return None

    def _save(self, lines):
        tmp = self.path.with_suffix(".md.tmp")
        tmp.write_text("\n".join(lines) + "\n", encoding="utf-8")
        os.replace(tmp, self.path)

    def add(self, text):
        lines = self._load()
        if lines is None:
            return 1
        head = 0
        for i, line in enumerate(lines):          # the head of the list =
            if line.startswith("## ") and "action items" in line:
                head = i + 1                     # the first item rides here
                break
        lines.insert(head, "- [ ] %s" % text)
        self._save(lines)
        self.console.line("todo added")
        self.log.append("todo add | %s" % text)
        return 0

    def remove(self, pattern):
        lines = self._load()
        if lines is None:
            return 1
        try:
            rx = re.compile(pattern)
        except re.error as exc:
            self.console.line("cmd.py : --del-todo pattern : %s" % exc)
            return 2
        kept, removed = [], []
        for line in lines:
            if line.startswith("- [ ]") and rx.search(line):
                removed.append(line)
                continue
            kept.append(line)
        if not removed:
            self.console.meta("( no todo item matches : %s )" % pattern)
            return 1
        self._save(kept)
        self.console.line("todo removed %d item(s)" % len(removed))
        self.log.append("todo del | %s | %d item(s)"
                        % (pattern, len(removed)))
        return 0

    def run(self, opts):
        if opts.new_todo is not None:
            return self.add(opts.new_todo)
        return self.remove(opts.del_todo)


TASKS_FILE = Path(__file__).resolve().parent / "cmd.session.context.json"  # the 5df9796 ask : the SESSION-scoped store ( the queue )
CONTEXT_FILE = Path(__file__).resolve().parent / "cmd.context.json"  # the 5df9796 ask : the PERSISTENT cross-session store ( the notes ) -- NOT gitignored
BG_LOG = Path(__file__).resolve().parent / "bg.log"  # the b3a5dd1 ask : the detached lane 's log
BG_PID = Path(__file__).resolve().parent / "bg.pid"  # the b3a5dd1 ask : the detached lane 's pid
AUTO_FLAG = Path(__file__).resolve().parent / "backup.cmd.session.context.json"  # the 4ea67a6 ask : the SHARED auto-backup flag file ( the author 's own name -- the *.session.context.json ignore glob catches it )
AUTO_BACKUP_LOG = Path(__file__).resolve().parent / "auto_backup.log"  # the 4ea67a6 ask : the detached loop 's own record ( gitignored like bg.log -- the detached child never races the dom 's cmd.log )


def session_saw(key, value=None):
    """THE 020dce2 + 2f0f96b ASKS ( the token economy ) : the session
    store 's SAW-MAP -- the reads answer the last-seen value for the
    key ( None when no session store stands -- the prints then fall
    back to the old always-show shape ) , the writes record it ( the
    other keys keep -- the tasks queue rides the same file ) ; the
    repeated prints die : what the session already SAW stays silent
    until the STATE CHANGES ( the quiet upstream line prints once per
    quiet era , the arrival reports always ride -- they r the
    content )"""
    try:
        data = json.loads(TASKS_FILE.read_text(encoding="utf-8"))
        if not isinstance(data, dict):
            return None
    except Exception:
        return None
    saw = data.get("saw") or {}
    if value is None:
        return saw.get(key)
    saw[key] = value
    data["saw"] = saw
    tmp = TASKS_FILE.with_suffix(".json.tmp")
    try:
        tmp.write_text(json.dumps(data, ensure_ascii=False, indent=1),
                       encoding="utf-8")
        os.replace(tmp, TASKS_FILE)
    except Exception:
        pass
    return value


def mark_upstream_seen(repo):
    """THE 32d84cf ASK ( the token economy ) : the reported tip rides
    BOTH seats -- the box-local UPSTREAM_SEEN ( the 2df0584 delta , the
    consecutive checks never override one another ) + the session
    store 's saw-map ( the quiet lines print once per quiet era ) ; the
    merged-batch marking kills the arrival DOUBLE-PRINT inside one
    protocol run ( the conflicted-aborted merge keeps the batch for
    the manual handling )"""
    branch = git_branch(repo)
    tip = git(repo, "rev-parse", "origin/%s" % branch).stdout.strip()
    if tip:
        try:
            UPSTREAM_SEEN.write_text(tip, encoding="utf-8")
        except Exception:
            pass
        session_saw("upstream", tip)


def session_get(key):
    """THE CHAT ASK ( the once-per-agent seat ) : the main store 's key
    read -- the session STAMP the subagent seats match their told-state
    against ( a fresh session re-tells )"""
    try:
        data = json.loads(TASKS_FILE.read_text(encoding="utf-8"))
        if isinstance(data, dict):
            return data.get(key)
    except Exception:
        pass
    return None


def session_update(key, value):
    """the main store 's read-modify-write ( the dab70b6 subagent registry
    rides it -- the domsaw sweep clears the entries ) ; atomic via the
    tmp+replace spell"""
    try:
        data = json.loads(TASKS_FILE.read_text(encoding="utf-8"))
        if not isinstance(data, dict):
            data = {}
    except Exception:
        data = {}
    data[key] = value
    try:
        tmp = TASKS_FILE.with_suffix(".json.tmp")
        tmp.write_text(json.dumps(data, ensure_ascii=False, indent=1),
                       encoding="utf-8")
        os.replace(tmp, TASKS_FILE)
    except Exception:
        pass


class BgSeat:
    """the --bg / --bg-log seats ( the b3a5dd1 wrap-what-u-do-often ask :
    every long compile this class of box runs rides the DETACHED nohup
    spell because the 10-minute tool window cannot hold it ) : --bg=CMD
    runs the command DETACHED ( its own process group , the output
    landing at graph/test/bg.log , the pid at bg.pid ) + prints the poll
    hint ; --bg-log tails the log + answers whether the run still lives
    + names the rc line ( GATE_RC / BUILD_RC / the exit banner ) when it
    landed ; THE 9594ca0 ASK : the sub wrapper rides the lane with the
    log + the pid landing in the AGENT 's dir ( the agents-directory
    form )"""

    def __init__(self, console, log, bg_log=None, bg_pid=None):
        self.console = console
        self.log = log
        self.bg_log = Path(bg_log or BG_LOG)
        self.bg_pid = Path(bg_pid or BG_PID)

    def spawn(self, command, cwd=None):
        with open(self.bg_log, "wb") as out:
            proc = subprocess.Popen(
                command, shell=True, stdout=out,
                stderr=subprocess.STDOUT, start_new_session=True, cwd=cwd)
        try:
            self.bg_pid.write_text(str(proc.pid) + "\n", encoding="utf-8")
        except Exception:
            pass
        self.console.rule("bg %d : %s" % (proc.pid, command))
        self.console.meta("( detached -- poll : cmd.py --bg-log )")
        self.log.append("bg %d | %s" % (proc.pid, command))
        return 0

    def tail(self, lines=40):
        try:
            text = self.bg_log.read_text(encoding="utf-8",
                                        errors="replace").splitlines()
        except FileNotFoundError:
            self.console.meta("( no bg.log yet -- nothing ran detached )")
            return 1
        pid = None
        try:
            pid = int(self.bg_pid.read_text(encoding="utf-8").strip())
        except Exception:
            pass
        alive = bool(pid) and Path("/proc/%d" % pid).exists()
        rc = ([l for l in text if l.startswith("GATE_RC=")
               or l.startswith("BUILD_RC=")] or [None])[-1]
        self.console.rule("bg log ( %d lines ) -- the run %s"
                          % (len(text), "still lives" if alive
                             else "is done"))
        for line in text[-lines:]:
            self.console.line(line)
        if rc is not None:
            self.console.line("the rc line : %s" % rc)
        self.log.append("bg-log | %d lines | %s" % (len(text), rc or "live"))
        return 0

    def run(self, opts):
        if opts.bg is not None:
            return self.spawn(opts.bg, cwd=opts.cwd)
        return self.tail()


class SleepSeat:
    """the --sleep-till seat ( the ecdc31b ask : " make a cmd.py
    --sleep-till thingy that sleeps till one of : timer , upstream ,
    command finish " ) : the waiting primitive that REPLACES the raw
    sleep -- the conditions , ONE of which wakes the seat : timer:N (
    N wall-clock seconds ) , upstream ( a new commit on origin -- the
    arrival report prints on the wake ) , cmd ( the --bg lane 's pid
    gone -- the command finished ) , pid:N ( a raw pid gone ) . the
    polls r SILENT ( the token economy ) , the wake names its reason
    ; a timer condition CAPS the poll chunk ( timer:3 wakes at ~3s
    whatever the tick ) ; the dom-only seat ( the sub wrapper never
    rides it -- the blind lane must not turn a wait into a report ) ."""

    def __init__(self, console, log, upstream, bg_pid=None):
        self.console = console
        self.log = log
        self.upstream = upstream
        self.bg_pid = Path(bg_pid or BG_PID)

    @staticmethod
    def _alive(pid):
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            return False
        except PermissionError:      # another user's process : it lives
            return True
        except (TypeError, ValueError, OSError):
            return False
        return True

    def _bg_pid(self):
        try:
            return int(self.bg_pid.read_text(encoding="utf-8").strip())
        except Exception:
            return None

    def _check(self, conds, started):
        """one pass : the fired condition 's text ( None = keep waiting )"""
        now = time.time()
        for kind, arg in conds:
            if kind == "timer" and now - started >= arg:
                return "timer ( %ds elapsed )" % arg
            if kind == "upstream":
                report = self.upstream._fetch_report()
                if report:                    # "" = quiet , None = the
                    self.upstream._show_report(report)    # fetch itself died
                    return "upstream ( the report above )"
            if kind == "cmd":
                pid = self._bg_pid()
                if pid is None:
                    return "cmd ( the bg lane is idle -- nothing to wait for )"
                if not self._alive(pid):
                    return ("cmd ( the bg pid %d landed -- --bg-log tails it )"
                            % pid)
            if kind == "pid" and not self._alive(arg):
                return "pid ( %d gone )" % arg
        return None

    def run(self, opts):
        conds = []
        for spell in opts.sleep_till:
            kind, _, arg = spell.partition(":")
            kind = kind.strip().lower()
            if kind == "timer" and arg.isdigit():
                conds.append(("timer", max(int(arg), 1)))
            elif kind == "upstream" and not arg:
                conds.append(("upstream", None))
            elif kind in ("cmd", "bg") and not arg:
                conds.append(("cmd", None))
            elif kind == "pid" and arg.isdigit():
                conds.append(("pid", int(arg)))
            else:
                self.console.line("cmd.py : --sleep-till takes timer:N / "
                                  "upstream / cmd / pid:N ( got '%s' )" % spell)
                return 2
        interval = max(opts.interval or 30, 5)
        started = time.time()
        self.console.meta("( the sleep opens : %s , the %ds tick )"
                          % (", ".join("%s%s" % (k, ":%d" % a if a is not None
                                                 else "")
                                       for k, a in sorted(conds)), interval))
        why = self._check(conds, started)     # the immediate first pass
        while why is None:
            till = [started + a for k, a in conds if k == "timer"]
            chunk = interval
            if till:                # the timer caps the chunk ( wake on time )
                chunk = max(min(interval, min(till) - time.time()), 0.2)
            time.sleep(chunk)
            why = self._check(conds, started)
        self.console.rule("woke : %s" % why)
        self.log.append("sleep-till woke : %s" % why)
        return 0


class AutoBackupSeat:
    """THE d50141a + 55f7343 + b6b4c81 + 56532a7 + 4ea67a6 ASKS ( the
    auto backup ) : the DETACHED interval zipper over the standing
    backup pattern . THE ASK 's OWN SHAPE : ` --auto-backup=<secs> ` the
    interval door , ` --auto-backup-start ` / ` --auto-backup-finish ` the
    per-session on/off , the SHARED FLAG FILE backup.cmd.session.
    context.json in graph/test ( the author 's own name -- the
    *.session.context.json ignore glob catches it ) the channel with the
    detached loop , DELETING the file stops the loop ( the watcher exits
    at the tick ) , the DEFAULT on the startup = 1 minute , + EVERY
    command checks the file 's pid -- the file standing + the loop dead
    = the SILENT relaunch ( the box-recycled loop rides again ) . THE
    ZIP : the standing _single_archive pattern ( the newest
    <name>_<sha>_backup.zip per repo key + the sweep ) ; the loop 's
    record lands auto_backup.log only ( gitignored like bg.log -- the
    detached child never races the dom 's cmd.log )"""

    DEFAULT_SECS = 60   # the ask : " autobackup of 1 min interval the deafult on startup "

    def __init__(self, console, log):
        self.console = console
        self.log = log

    # ---- the shared flag file ( the channel )

    def _read(self):
        try:
            data = json.loads(AUTO_FLAG.read_text(encoding="utf-8"))
            if isinstance(data, dict):
                return data
        except Exception:
            pass
        return None

    def _write_flag(self, pid, interval):
        """the channel write , atomic ( a half file never decides a
        relaunch )"""
        payload = {"pid": pid, "interval": interval, "repo": str(REPO),
                   "stamp": time.strftime("%Y-%m-%d %H:%M:%S")}
        tmp = AUTO_FLAG.with_suffix(".json.tmp")
        tmp.write_text(json.dumps(payload, ensure_ascii=False, indent=1),
                       encoding="utf-8")
        os.replace(tmp, AUTO_FLAG)

    @staticmethod
    def _alive(pid):
        """the pid 's liveness -- /proc + the cmdline marker ( a RECYCLED
        pid answering ' alive ' is the quiet lie this kills )"""
        try:
            cmd = Path("/proc/%d/cmdline" % pid).read_bytes().decode(
                "utf-8", "replace")
            return "auto-backup-loop" in cmd
        except Exception:
            return False

    # ---- the seats

    def spawn(self, interval, quiet=False):
        """the detached loop child ( its own session -- it survives the
        command that spawned it ; the log truncated per spawn , the
        bg.log pattern )"""
        out = open(AUTO_BACKUP_LOG, "wb")
        proc = subprocess.Popen(
            [sys.executable, str(Path(__file__).resolve()),
             "--auto-backup-loop=%d" % interval],
            stdout=out, stderr=subprocess.STDOUT, start_new_session=True,
            cwd=str(REPO))
        out.close()
        self._write_flag(proc.pid, interval)
        if not quiet:
            self.console.line("auto-backup : on ( %ds , pid %d )"
                               % (interval, proc.pid))
            self.console.meta("( the flag file backup.cmd.session.context"
                              ".json -- deleting it stops the loop )")
        self.log.append("auto-backup %d | %ds detached"
                       % (proc.pid, interval))
        return proc.pid

    def check(self):
        """THE ASK 's pid seat : EVERY command -- the flag file standing +
        the loop dead = the SILENT relaunch ( the log-only line , the
        console stays quiet )"""
        data = self._read()
        if data is None:
            return None
        pid = data.get("pid")
        interval = data.get("interval") or self.DEFAULT_SECS
        if pid and self._alive(pid):
            return pid
        self.spawn(int(interval), quiet=True)
        self.log.append("auto-backup | relaunched silently ( the tag stood "
                        ", the loop was dead )")
        return None

    def set_interval(self, secs):
        """the --auto-backup=<secs> door : off answers ON at the interval ,
        on answers the re-time ( the standing loop adopts the file 's
        interval at its next tick -- the rewrite IS the whole protocol )"""
        data = self._read()
        pid = data.get("pid") if data else None
        if pid and self._alive(pid):
            self._write_flag(pid, secs)
            self.console.line("auto-backup : re-timed %ds ( the loop adopts "
                              "at the next tick )" % secs)
            self.log.append("auto-backup | re-timed %ds" % secs)
            return 0
        self.spawn(secs)
        return 0

    def start(self):
        """the --auto-backup-start door : ON per session ( the 1-min
        default ; a standing flag file keeps its own interval -- the
        box-reset survivor )"""
        data = self._read()
        if data is not None:
            pid = data.get("pid")
            interval = int(data.get("interval") or self.DEFAULT_SECS)
            if pid and self._alive(pid):
                self.console.line("auto-backup : already on ( %ds )" % interval)
                return 0
            self.spawn(interval)
            return 0
        self.spawn(self.DEFAULT_SECS)
        return 0

    def stop(self, note=""):
        """the --auto-backup-finish door : the DELETE IS the stop ( the
        ask 's own mechanism -- the watcher exits at its next tick ) ;
        the pid dies now ( the prompt close , never the interval-long
        tail )"""
        data = self._read()
        pid = data.get("pid") if data else None
        try:
            AUTO_FLAG.unlink()
        except FileNotFoundError:
            pass
        if pid:
            try:
                os.kill(pid, signal.SIGTERM)
            except (ProcessLookupError, PermissionError):
                pass
        self.console.line("auto-backup : off%s" % note)
        self.log.append("auto-backup | off ( the flag file deleted )")
        return 0

    def loop(self, interval):
        """THE DETACHED LOOP ( the --auto-backup-loop internal door -- the
        spawn seat 's child ) : sleep the interval , re-read the channel
        ( gone = STOP -- the ask 's delete mechanism ; a newer pid = the
        seat changed hands -- the older loop exits ; a new interval = the
        re-time ) , then the standing zip ( _single_archive : the newest
        backup per repo key + the sweep ) ; the record lands
        auto_backup.log only ( never cmd.log -- the dom 's log is the
        dom 's )"""
        mine = os.getpid()

        def note(text):
            # the 845a31a ask : the loop 's own notes carry the stamp too
            print(time.strftime("%Y-%m-%d %H:%M:%S ") + text, flush=True)

        while True:
            time.sleep(interval)
            data = self._read()
            if data is None:
                note("( the flag file gone -- the loop exits )")
                return 0
            if data.get("pid") != mine:
                note("( a newer loop owns the seat -- pid %s -- this one "
                     "exits )" % data.get("pid"))
                return 0
            if data.get("interval") and int(data["interval"]) != interval:
                interval = int(data["interval"])
                note("( re-timed : %ds )" % interval)
            sha = git(REPO, "rev-parse", "--short", "HEAD").stdout.strip()
            if not sha:
                note("( no HEAD -- the tick skips )")
                continue
            protocol = CommitProtocol(REPO, StampConsole(), NullCommandLog())
            try:
                protocol._single_archive(sha, quiet_ls=True)
            except Exception as exc:
                note("( the tick FAILED : %s -- the loop rides on )" % exc)


class TaskSeat:
    """the task-queue seats ( the d54b798 ask -- the ORDERED session queue
    at graph/test/tasks.txt , one task per line , the LINE ORDER IS the
    queue order ; gitignored + local like cmd.log ) : --next-task prints
    the head task ; --set-task=TEXT appends one at the end ; --set-tasks
    ( repeatable , the CLI order = the queue order ) appends the batch ;
    --set-all-tasks ( repeatable ) REPLACES the whole queue in the given
    order ; --del-task takes a 1-based INDEX or a regex"""

    def __init__(self, console, log, path=TASKS_FILE):
        self.console = console
        self.log = log
        self.path = Path(path)

    def _load(self):
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
            return [l for l in (data.get("tasks") or []) if l.strip()]
        except FileNotFoundError:
            return []
        except Exception as exc:
            self.console.meta("( cmd.session.context.json unreadable : %s )"
                              % exc)
            return None

    def _save(self, lines):
        """THE 2f0f96b TOKEN-ECONOMY RIDER : the read-modify-write shape --
        the saw-map ( session_saw ) rides the same file and SURVIVES the
        queue writes ( the old payload-overwrite would wipe it )"""
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
            if not isinstance(data, dict):
                data = {}
        except Exception:
            data = {}
        data["tasks"] = lines
        tmp = self.path.with_suffix(".json.tmp")
        tmp.write_text(json.dumps(data, ensure_ascii=False, indent=1),
                       encoding="utf-8")
        os.replace(tmp, self.path)

    def show_next(self):
        lines = self._load()
        if lines is None:
            return 1
        self.console.line("next : %s" % (lines[0] if lines
                                         else "( the queue is empty )"))
        if len(lines) > 1:
            self.console.meta("( %d more )" % (len(lines) - 1))
        return 0

    def add(self, texts, replace=False):
        lines = [] if replace else (self._load() or [])
        if lines is None:
            return 1
        kept = [t for t in texts if t.strip()]
        lines += kept
        self._save(lines)
        self.console.line("%s %d ( %d in the queue )" % (
            "the queue is now" if replace else "queued", len(kept), len(lines)))
        self.log.append("tasks %s | %d in the queue"
                        % ("set-all" if replace else "add", len(lines)))
        return 0

    def remove(self, pattern):
        lines = self._load()
        if lines is None:
            return 1
        if pattern.strip().isdigit():               # the 1-based index form
            i = int(pattern.strip())
            if not 1 <= i <= len(lines):
                self.console.meta("( no task #%d -- the queue holds %d )"
                                  % (i, len(lines)))
                return 1
            gone, lines = lines[i - 1], lines[:i - 1] + lines[i:]
            self._save(lines)
            self.console.line("task #%d removed ( %d left )"
                              % (i, len(lines)))
            self.log.append("task del | #%d | %s" % (i, gone))
            return 0
        try:
            rx = re.compile(pattern)
        except re.error as exc:
            self.console.line("cmd.py : --del-task pattern : %s" % exc)
            return 2
        kept, gone = [], []
        for i, line in enumerate(lines, 1):
            (gone if rx.search(line) else kept).append((i, line))
        if not gone:
            self.console.meta("( no task matches : %s )" % pattern)
            return 1
        self._save([line for _, line in kept])
        # the console carries the INDEXES alone ( the extreme-token ask )
        # -- cmd.log keeps the texts ( the record form )
        self.console.line("removed %d task(s) : %s" % (
            len(gone), " ; ".join("#%d" % i for i, _ in gone)))
        self.log.append("task del | %s | %s" % (
            pattern, " ; ".join("#%d %s" % (i, line) for i, line in gone)))
        return 0

    def run(self, opts):
        if opts.next_task:
            return self.show_next()
        if opts.set_task is not None:
            return self.add([opts.set_task])
        if opts.set_tasks:
            return self.add(opts.set_tasks)
        if opts.set_all_tasks:
            return self.add(opts.set_all_tasks, replace=True)
        return self.remove(opts.del_task)


NOTES_CONFLICT_POLICY = ("any side wins -- this file is low-stakes state ; "
                          "a merge conflict here is resolved by force ( take "
                          "either side ) , never a blocker")


class NoteSeat:
    """the notes seats ( the 418713d + 5df9796 asks ) : the PERSISTENT
    cross-session context store at graph/test/cmd.context.json -- notes
    tied to a LOCATION ( a file , a file:line , a sha -- the optional
    --at= ) ; the file is NOT gitignored ( it rides the repo -- the
    conflict policy is any-side-wins , see the _conflict_policy field )
    ; PERSISTS over --setup / --start ; --add-note=TEXT [--at=LOC]
    appends ; --view-notes [=PATTERN] prints ( no pattern = all ) ;
    --del-note=PATTERN removes the matching entries ; --reset-notes
    clears the store"""

    def __init__(self, console, log, path=CONTEXT_FILE):
        self.console = console
        self.log = log
        self.path = Path(path)

    def _load(self):
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
            return list(data.get("notes") or [])
        except FileNotFoundError:
            return []
        except Exception as exc:
            self.console.meta("( cmd.context.json unreadable : %s )" % exc)
            return None

    def _save(self, items):
        payload = {"_conflict_policy": NOTES_CONFLICT_POLICY,
                   "notes": items}
        tmp = self.path.with_suffix(".json.tmp")
        tmp.write_text(json.dumps(payload, ensure_ascii=False, indent=1),
                       encoding="utf-8")
        os.replace(tmp, self.path)

    def add(self, note, at):
        items = self._load()
        if items is None:
            return 1
        items.append({"at": at or "", "note": note,
                      "time": time.strftime("%Y-%m-%d %H:%M:%S")})
        self._save(items)
        self.console.line("note added %s" % (at or "( unanchored )"))
        self.log.append("note add | %s" % (at or "-"))
        return 0

    def view(self, pattern):
        items = self._load()
        if items is None:
            return 1
        rx = None
        if pattern:
            try:
                rx = re.compile(pattern)
            except re.error as exc:
                self.console.line("cmd.py : --view-notes pattern : %s" % exc)
                return 2
        self.console.rule("the notes ( %d )" % len(items))
        shown = 0
        for i, it in enumerate(items, 1):
            if rx is not None and not (rx.search(it.get("at", ""))
                                       or rx.search(it.get("note", ""))):
                continue
            self.console.line("%d) %s | %s | %s" % (
                i, it.get("at") or "( unanchored )", it.get("time", ""),
                it.get("note", "")))
            shown += 1
        if not shown:
            self.console.meta("( no note matches )" )
        return 0

    def remove(self, pattern):
        items = self._load()
        if items is None:
            return 1
        try:
            rx = re.compile(pattern)
        except re.error as exc:
            self.console.line("cmd.py : --del-note pattern : %s" % exc)
            return 2
        kept, gone = [], []
        for it in items:
            (gone if (rx.search(it.get("at", ""))
                      or rx.search(it.get("note", ""))) else kept).append(it)
        if not gone:
            self.console.meta("( no note matches : %s )" % pattern)
            return 1
        self._save(kept)
        self.console.line("removed %d note(s)" % len(gone))
        self.log.append("note del | %s | %d" % (pattern, len(gone)))
        return 0

    def reset(self):
        self._save([])
        self.console.line("the notes reset ( the history lives in the "
                          "backups )")
        self.log.append("note reset")
        return 0

    def run(self, opts):
        if opts.add_note is not None:
            return self.add(opts.add_note, opts.note_at)
        if opts.del_note is not None:
            return self.remove(opts.del_note)
        if opts.reset_notes:
            return self.reset()
        return self.view(opts.view_notes)


class AlgoJsonSeat:
    """the --algo-* seats over algo.json ( THE JSON CATALOG -- every
    entry one function ) : the read lanes ( --algo-read / --algo-get /
    --algo-list ) query the entries ; the write lanes ( --algo-set /
    --algo-new / --algo-append / --algo-del / --algo-bulk ) edit them
    through the payload forms -- --kv='field=text' riders ( repeatable ,
    the inline per-field set ) + --in=FILE ( a json OBJECT for
    set/new/bulk , the raw TEXT for append ) ; --algo-check lints the
    whole file ; --algo-fields prints the schema . every write lands
    through the tmp+replace spell ( the file never half-writes ) ,
    every seat logs its own verb"""

    FIELDS = ("name", "aka", "signature", "file", "lines", "group",
              "origin", "style", "task", "summary", "contract",
              "complexity", "method", "weaknesses", "strengths",
              "verified")
    TEXT_FIELDS = ("aka", "signature", "file", "origin", "style",
                   "task", "summary", "contract", "complexity",
                   "method", "weaknesses", "strengths", "verified")
    CORE = ("name", "file", "task", "summary", "contract",
            "complexity", "method", "weaknesses", "strengths")

    def __init__(self, console, log, path=ALGO_JSON):
        self.console = console
        self.log = log
        self.path = path

    # ---- the store

    def _load(self):
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
        except FileNotFoundError:
            self.console.line("cmd.py : %s : the catalog is missing"
                              % self.path)
            return None
        except Exception as exc:
            self.console.line("cmd.py : %s : the parse failed : %s"
                              % (self.path, exc))
            return None
        if not isinstance(data, dict) or "entries" not in data:
            self.console.line("cmd.py : %s : not the catalog shape ( "
                              "the entries array is missing )" % self.path)
            return None
        return data

    def _save(self, data):
        tmp = self.path.with_suffix(".json.tmp")
        tmp.write_text(json.dumps(data, ensure_ascii=False, indent=1),
                       encoding="utf-8")
        os.replace(tmp, self.path)

    def _entries(self):
        data = self._load()
        return None if data is None else data["entries"]

    # ---- the shared helpers

    def _rx(self, pattern):
        try:
            return re.compile(pattern)
        except re.error as exc:
            self.console.line("cmd.py : --algo pattern : %s" % exc)
            return None

    def _resolve(self, entries, name):
        """the exact name first ( the optional '@file' spelling picks the
        one entry when several files carry the same symbol ) , then the
        UNIQUE prefix -- an ambiguous answer lists its candidates"""
        file_hint = None
        if "@" in name:
            name, file_hint = (name.split("@", 1)[0],
                               name.split("@", 1)[1])
        exact = [e for e in entries
                 if e.get("name") == name and
                 (file_hint is None or str(e.get("file", "")) == file_hint)]
        if len(exact) == 1:
            return exact[0], None
        if len(exact) > 1:
            self.console.meta("( the name matches %d entries -- the @file "
                              "spelling picks one : %s )"
                              % (len(exact), " , ".join(
                                  "%s@%s" % (e.get("name"), e.get("file"))
                                  for e in exact[:8])))
            return None, "ambiguous"
        cands = [e for e in entries
                 if e.get("name", "").startswith(name) and
                 (file_hint is None or str(e.get("file", "")) == file_hint)]
        if len(cands) == 1:
            return cands[0], None
        if cands:
            self.console.meta("( the prefix matches %d entries : %s )"
                              % (len(cands),
                                 " , ".join(sorted(
                                     c.get("name", "?")
                                     for c in cands[:8]))))
            return None, "ambiguous"
        return None, "missing"

    def _field_value(self, raw):
        """a kv raw text -> the typed value ( the json parses ride ,
        the plain text stays a string )"""
        try:
            return json.loads(raw)
        except Exception:
            return raw

    def _kv_fields(self, opts):
        """the --kv riders ( repeatable , 'field=text' , split on the
        FIRST '=' ) -> the field dict ; unknown fields answer None"""
        out = {}
        for kv in opts.algo_kv or []:
            if "=" not in kv:
                self.console.line("cmd.py : --kv=%s : the field=text "
                                  "shape is missing '='" % kv)
                return None
            f, raw = kv.split("=", 1)
            f = f.strip().lower()
            if f not in self.FIELDS:
                self.console.line("cmd.py : --kv : unknown field '%s' "
                                  "( --algo-fields lists the schema )" % f)
                return None
            v = self._field_value(raw)
            if f in ("lines", "group") and isinstance(v, str):
                try:
                    v = int(v.strip())
                except ValueError:
                    pass
            if f == "name" and not str(v).strip():
                self.console.line("cmd.py : --kv : the name may not be "
                                  "empty")
                return None
            out[f] = v
        return out

    def _payload(self, opts, want_object=True):
        """the --in=FILE payload : a json OBJECT of fields ( set / new /
        bulk ) or the raw text ( append ) -- the unknown fields answer
        None"""
        if not opts.algo_in:
            return {} if want_object else None
        try:
            text = Path(opts.algo_in).read_text(encoding="utf-8")
        except Exception as exc:
            self.console.line("cmd.py : --in=%s : %s" % (opts.algo_in, exc))
            return None
        if not want_object:
            return text.rstrip("\n")
        try:
            obj = json.loads(text)
        except Exception as exc:
            self.console.line("cmd.py : --in=%s : the json parse failed : "
                              "%s" % (opts.algo_in, exc))
            return None
        if not isinstance(obj, dict):
            self.console.line("cmd.py : --in=%s : the payload is not a "
                              "json object" % opts.algo_in)
            return None
        bad = [k for k in obj if k not in self.FIELDS]
        if bad:
            self.console.line("cmd.py : --in : unknown field(s) : %s ( "
                              "--algo-fields lists the schema )"
                              % ", ".join(bad))
            return None
        return obj

    def _merged(self, base, fields):
        """the payload merge : the given fields land , the rest stand"""
        for k, v in fields.items():
            if v is None or (isinstance(v, str) and not v.strip()):
                continue
            base[k] = v
        return base

    # ---- the read lanes

    def _print_entry(self, e):
        lines_v = e.get("lines") or []
        where = "%s:%s" % (e.get("file", "?"),
                           "/".join(str(x) for x in lines_v) or "-")
        self.console.rule("%s  --  %s  ( group %s , origin %s )"
                           % (e.get("name", "?"), where,
                              e.get("group", "?"), e.get("origin", "?")))
        for f in self.FIELDS:
            if f in ("name", "file", "lines", "group"):
                continue
            v = e.get(f)
            if v is None or v == "":
                continue
            text = str(v) if not isinstance(v, list) else \
                " ".join(str(x) for x in v)
            for k, chunk in enumerate(text.split("\n")):
                self.console.line(("  %-10s: " % f if not k else "  " * 12)
                                  + chunk)

    def read(self, pattern):
        """--algo-read=PATTERN : every entry whose name / aka / file /
        summary / task matches the regex -- the formatted print"""
        rx = self._rx(pattern)
        if rx is None:
            return 2
        entries = self._entries()
        if entries is None:
            return 1
        hits = []
        for e in entries:
            hay = " ".join(str(e.get(k) or "") for k in
                           ("name", "aka", "signature", "file", "task",
                            "summary", "weaknesses", "strengths"))
            if rx.search(hay):
                hits.append(e)
        if not hits:
            self.console.meta("( no entry matches : %s )" % pattern)
            self.log.append("algo-read %s | no match" % pattern)
            return 1
        for e in hits:
            self._print_entry(e)
        self.console.meta("( %d entr%s )" % (len(hits),
                                             "y" if len(hits) == 1 else "ies"))
        self.log.append("algo-read %s | %d entries" % (pattern, len(hits)))
        return 0

    def get(self, name):
        """--algo-get=NAME : the one entry , the full field print ( the
        exact name or the unique prefix )"""
        entries = self._entries()
        if entries is None:
            return 1
        e, why = self._resolve(entries, name)
        if e is None:
            if why == "missing":
                self.console.meta("( no entry named : %s )" % name)
            self.log.append("algo-get %s | %s" % (name, why))
            return 1
        self._print_entry(e)
        missing = [f for f in self.CORE if not e.get(f)]
        if missing:
            self.console.meta("( the thin fields : %s )" % ", ".join(missing))
        self.log.append("algo-get %s | found" % name)
        return 0

    def list_(self, pattern):
        """--algo-list[=PATTERN] : the compact index -- one line per
        entry ( name + the file:lines anchor ) , the pattern optional"""
        entries = self._entries()
        if entries is None:
            return 1
        rx = None
        if pattern:
            rx = self._rx(pattern)
            if rx is None:
                return 2
        shown = 0
        for e in entries:
            if rx is not None:
                hay = " ".join(str(e.get(k) or "") for k in
                               ("name", "aka", "file", "task", "summary"))
                if not rx.search(hay):
                    continue
            lines_v = e.get("lines") or []
            self.console.line("%-64s %s:%s" % (
                e.get("name", "?")[:64], e.get("file", "?"),
                "/".join(str(x) for x in lines_v) or "-"))
            shown += 1
        self.console.meta("( %d of %d entries )" % (shown, len(entries)))
        self.log.append("algo-list %s | %d entries" % (pattern or "ALL",
                                                      shown))
        return 0

    def fields(self):
        """--algo-fields : the schema cheat sheet ( the fields + the
        payload forms )"""
        self.console.rule("the algo.json schema ( per entry )")
        guide = {
            "name": "the code symbol ( the entry 's key )",
            "aka": "other names / overloads in the same entry",
            "signature": "the name(s) with the argument shape",
            "file": "the header",
            "lines": "the anchor list ( ints )",
            "group": "the catalog group ( int )",
            "origin": "main | fix",
            "style": "canon | partial | off ( + the short reason )",
            "task": "what / why / for whom",
            "summary": "the useful knowledge for a function user",
            "contract": "the input invariants + the output invariants",
            "complexity": "best ( when ) / amortized ( why ) / worst ( when )",
            "method": "the patterns + the steps + the reason",
            "weaknesses": "what + the pitfalls to know",
            "strengths": "what + the effective ways to use",
            "verified": "the fuzz/test seat ids ( sNNN ... battery )",
        }
        for f in self.FIELDS:
            self.console.line("  %-10s: %s" % (f, guide[f]))
        self.console.meta("( the payload forms : --kv='field=text' "
                          "riders ( repeatable ) + --in=FILE ( a json "
                          "object for set/new/bulk , the raw text for "
                          "append ) )")
        return 0

    # ---- the write lanes

    def set_(self, name, opts):
        """--algo-set=NAME : update the EXISTING entry ( the typo guard --
        a missing name answers 1 , --algo-new creates )"""
        data = self._load()
        if data is None:
            return 1
        kv = self._kv_fields(opts)
        if kv is None:
            return 2
        pay = self._payload(opts)
        if pay is None:
            return 2
        fields = dict(pay)
        fields.update(kv)
        if not fields:
            self.console.line("cmd.py : --algo-set needs the payload ( the "
                              "--kv riders or --in=FILE )")
            return 2
        e, why = self._resolve(data["entries"], name)
        if e is None:
            if why == "missing":
                self.console.meta("( no entry named : %s -- --algo-new "
                                  "creates it )" % name)
            self.log.append("algo-set %s | %s" % (name, why))
            return 1
        if "name" in fields and fields["name"] != e.get("name"):
            clash = any(x.get("name") == fields["name"]
                        for x in data["entries"] if x is not e)
            if clash:
                self.console.meta("( the rename target exists already : "
                                  "%s )" % fields["name"])
                return 1
        self._merged(e, fields)
        self._save(data)
        self.console.rule("algo-set : %s" % e.get("name"))
        for k in fields:
            self.console.meta("( %s set )" % k)
        self.log.append("algo-set %s | %d field(s)" % (e.get("name"),
                                                       len(fields)))
        return 0

    def new_(self, name, opts):
        """--algo-new=NAME : create the entry ( the same payload forms ,
        the bare name lands when nothing rides )"""
        data = self._load()
        if data is None:
            return 1
        kv = self._kv_fields(opts)
        if kv is None:
            return 2
        pay = self._payload(opts)
        if pay is None:
            return 2
        fields = dict(pay)
        fields.update(kv)
        e, why = self._resolve(data["entries"], name)
        if e is not None:
            self.console.meta("( the entry exists : %s -- --algo-set edits "
                              "it )" % e.get("name"))
            return 1
        if why == "ambiguous":
            return 1
        entry = {"name": name}
        self._merged(entry, fields)
        if not entry.get("file"):
            self.console.meta("( the file field is empty -- --algo-fields "
                              "carries the schema )")
        data["entries"].append(entry)
        self._save(data)
        self.console.rule("algo-new : %s" % entry["name"])
        self.console.meta("( the entry created at the tail , %d field(s) )"
                          % len(entry))
        self.log.append("algo-new %s | created" % entry["name"])
        return 0

    def append_(self, target, opts):
        """--algo-append=NAME.FIELD : append text to ONE field ( the raw
        text rides --in=FILE )"""
        if "." not in target:
            self.console.line("cmd.py : --algo-append wants NAME.FIELD "
                              "( the field to append to )")
            return 2
        name, field = target.rsplit(".", 1)
        field = field.strip().lower()
        if field not in self.TEXT_FIELDS:
            self.console.line("cmd.py : --algo-append : the field '%s' is "
                              "not a text field ( --algo-fields lists the "
                              "schema )" % field)
            return 2
        text = self._payload(opts, want_object=False)
        if text is None:
            self.console.line("cmd.py : --algo-append needs --in=FILE ( "
                              "the raw text to append )")
            return 2
        if not text.strip():
            self.console.meta("( the empty payload -- nothing appended )")
            return 1
        data = self._load()
        if data is None:
            return 1
        e, why = self._resolve(data["entries"], name)
        if e is None:
            if why == "missing":
                self.console.meta("( no entry named : %s )" % name)
            return 1
        cur = str(e.get(field) or "")
        e[field] = (cur + ("\n" if cur else "") + text.strip())
        self._save(data)
        self.console.rule("algo-append : %s.%s" % (e.get("name"), field))
        self.console.meta("( %d char(s) appended )" % len(text))
        self.log.append("algo-append %s.%s | %d char(s)"
                        % (e.get("name"), field, len(text)))
        return 0

    def del_(self, name):
        """--algo-del=NAME : remove the entry"""
        data = self._load()
        if data is None:
            return 1
        e, why = self._resolve(data["entries"], name)
        if e is None:
            if why == "missing":
                self.console.meta("( no entry named : %s )" % name)
            self.log.append("algo-del %s | %s" % (name, why))
            return 1
        data["entries"].remove(e)
        self._save(data)
        self.console.rule("algo-del : %s" % e.get("name"))
        self.console.meta("( %d entries remain )" % len(data["entries"]))
        self.log.append("algo-del %s | removed" % e.get("name"))
        return 0

    def bulk(self, opts):
        """--algo-bulk --in=FILE : the mass import ( a json ARRAY of
        entry objects -- each lands set-or-new by its own name )"""
        if not opts.algo_in:
            self.console.line("cmd.py : --algo-bulk needs --in=FILE ( the "
                              "json array of entries )")
            return 2
        try:
            text = Path(opts.algo_in).read_text(encoding="utf-8")
        except Exception as exc:
            self.console.line("cmd.py : --in=%s : %s" % (opts.algo_in, exc))
            return 1
        try:
            arr = json.loads(text)
        except Exception as exc:
            self.console.line("cmd.py : --in=%s : the json parse failed : %s"
                              % (opts.algo_in, exc))
            return 1
        if not isinstance(arr, list):
            self.console.line("cmd.py : --in=%s : the bulk payload is not "
                              "a json array" % opts.algo_in)
            return 1
        data = self._load()
        if data is None:
            return 1
        index = {e.get("name"): e for e in data["entries"]}
        upd = ins = 0
        for obj in arr:
            if not isinstance(obj, dict) or not obj.get("name"):
                self.console.line("cmd.py : the bulk item without a name "
                                  "skipped : %s" % obj)
                continue
            nm = obj.pop("name")
            if nm in index:
                self._merged(index[nm], dict(obj, name=nm))
                upd += 1
            else:
                entry = dict(obj, name=nm)
                index[nm] = entry
                data["entries"].append(entry)
                ins += 1
        self._save(data)
        self.console.rule("algo-bulk : %d updated , %d inserted"
                          % (upd, ins))
        self.log.append("algo-bulk | %d updated , %d inserted" % (upd, ins))
        return 0

    def check(self):
        """--algo-check : the lint seat ( the schema completeness , the
        no-history patterns , the anchor bounds )"""
        data = self._load()
        if data is None:
            return 1
        entries = data["entries"]
        issues = 0
        names = [e.get("name", "?") for e in entries]
        dup = sorted({n for n in names if names.count(n) > 1})
        if dup:
            self.console.meta("( informational : %d name(s) live in several "
                              "files ( the family twins ) -- the NAME@file "
                              "spelling disambiguates the write seats )"
                              % len(dup))
        rx_hist = re.compile(r"\bthe author\b|\bhis\b|"
                             r"(?<![0-9a-fx])(?=[0-9a-f]*\d)"
                             r"[0-9a-f]{7}(?![0-9a-f])|"
                             r"\bsession\b|\bthe \d+(st|nd|rd|th)\b|"
                             r"\bPAID\b|\bthis round\b")
        for e in entries:
            nm = e.get("name", "?")
            for f in self.CORE:
                if not e.get(f):
                    self.console.line("%s : the missing core field : %s"
                                      % (nm, f))
                    issues += 1
            for f, v in e.items():
                if isinstance(v, str):
                    for m in rx_hist.finditer(v):
                        self.console.line("%s : %s : the history tell : %s"
                                          % (nm, f, m.group(0)))
                        issues += 1
            fp = REPO / "mjz_lib/graph" / str(e.get("file", ""))
            if not fp.exists():
                fp = REPO / "mjz_lib" / str(e.get("file", ""))
            if not fp.exists():
                self.console.line("%s : the file missing : %s"
                                  % (nm, e.get("file")))
                issues += 1
            else:
                nl = sum(1 for _ in fp.open(encoding="utf-8",
                                             errors="replace"))
                for ln in e.get("lines") or []:
                    if not (1 <= ln <= nl):
                        self.console.line("%s : the anchor out of bounds : "
                                           "%s:%d" % (nm, e.get("file"), ln))
                        issues += 1
        self.console.rule("algo-check : %d issue(s) over %d entries"
                          % (issues, len(entries)))
        self.log.append("algo-check | %d issue(s)" % issues)
        return 0 if not issues else 1

    # ---- the dispatch

    def run(self, opts):
        if opts.algo_read is not None:
            return self.read(opts.algo_read)
        if opts.algo_get is not None:
            return self.get(opts.algo_get)
        if opts.algo_list is not None:
            return self.list_(opts.algo_list or "")
        if opts.algo_fields:
            return self.fields()
        if opts.algo_set is not None:
            return self.set_(opts.algo_set, opts)
        if opts.algo_new is not None:
            return self.new_(opts.algo_new, opts)
        if opts.algo_append is not None:
            return self.append_(opts.algo_append, opts)
        if opts.algo_del is not None:
            return self.del_(opts.algo_del)
        if opts.algo_bulk:
            return self.bulk(opts)
        if opts.algo_check:
            return self.check()
        return 2

# ------------------------------------------------------- the session seats
# ( SRP : each seat is ONE named verb ; every seat shares the shape
#   ( App , opts ) -> int ; the dispatch keeps the PRECEDENCE chain --
#   finish > commit > setup > start > run > the plain check -- a new
#   seat lands as one method + one chain entry + one help line ; the
#   168e16e review : the old " SEATS table " comment over-promised a
#   table no code ever carried )


class App:
    """the seat host -- builds the seats , owns the shared Console / log /
    upstream / fleet / protocol , dispatches the ONE seat the argv asked
    for ( the precedence : finish > commit > setup > start > run > the
    plain upstream check )"""

    def __init__(self, console=None, log=None):
        self.console = console or Console()
        self.log = log or CommandLog()
        self.upstream = Upstream(REPO, self.console, self.log)
        self.fleet = Fleet(self.console, self.log, self.upstream)
        self.protocol = CommitProtocol(REPO, self.console, self.log)
        self.autobackup = AutoBackupSeat(self.console, self.log)
        self.sleep = SleepSeat(self.console, self.log, self.upstream)

    # ---- the open seats

    def _with_lane(self, seat, opts):
        """the 2df0584 ask : the upstream lane rides EVERY seat in PAR --
        the immediate FIRST check ( no delay , the watch thread 's own
        opening poll ) + the delayed polls after + the final after-check
        ; --no-upstream keeps the pure seat"""
        if opts.no_upstream:
            return seat(opts)
        stop = threading.Event()
        watcher = threading.Thread(target=self.upstream.watch,
                                   args=(stop,), daemon=True)
        watcher.start()
        try:
            return seat(opts)
        finally:
            stop.set()
            watcher.join()

    def _open_session_store(self):
        """THE 8eb927b LIFECYCLE + THE CHAT ASK ( the once-per-agent tell )
        : the session store is CREATED FRESH at the open ( --setup /
        --start ) -- any previous one is destroyed , its persistent
        contents live in cmd.context.json + TODO.md ( the finish seat
        saved them there ) ; the fresh SESSION STAMP rides it -- the
        subagent seats match their told-state against the stamp ( a new
        session = a new agent era = the tells ride again )"""
        payload = {"tasks": [], "session": time.strftime("%Y%m%d%H%M%S")}
        tmp = TASKS_FILE.with_suffix(".json.tmp")
        try:
            tmp.write_text(json.dumps(payload, ensure_ascii=False, indent=1),
                           encoding="utf-8")
            os.replace(tmp, TASKS_FILE)
        except Exception:
            pass
        self.log.append("the session store opens fresh ( the stamp rides )")

    def seat_start(self, opts):
        """the --start ( THE 5c5e195 COMBINE ) : the thin open IS the full
        open with the riders -- --setup --no-important --no-installdeps
        ( the parse seat maps it there ; THIS seat stays for the TUI 's
        door )"""
        return self.seat_setup(Options(no_important=True,
                                       no_installdeps=True))

    def seat_setup(self, opts):
        """the --setup ( the 57ba525 open + the d5f2b0b rider ) : the log
        clear + the fresh session store + the upstream pull + THE
        MUST-READ PRINTED ( unless --no-important ) + the tool lanes in
        PAR ; the riders :
        --no-installdeps ( the 94508a6 ask ) keeps the presence probe
        alone , --toolchain=DIR ( the chat ask ) rides the author 's own
        toolchain in the LLVM lane"""
        self.log.clear()
        self._open_session_store()
        self.console.rule("setup : the log cleared , the pull")
        self.upstream.check()
        self.log.append("--setup : the session opens ( the log cleared , the "
                        "upstream pulled )")
        if not opts.no_important:
            self.print_important()
        rc = SetupLanes(self.console, self.log,
                        toolchain=toolchain_dir(opts.toolchain),
                        install=not opts.no_installdeps).run()
        # THE 4ea67a6 ASK : the default ON at the startup -- the 1-min
        # auto-backup ( a standing flag file keeps its interval -- the
        # box-reset survivor ; the pid check above already relaunched a
        # dead loop )
        self.autobackup.start()
        return rc

    def print_important(self):
        """the d5f2b0b ask : --setup prints IMPORTANT.md to the console BY
        DEFAULT ( the must-read surfaced at the open -- the 79deb7b
        ruling wired into the wrapper ) -- the --no-important flag turns
        it off ; the 168e16e review : an unreadable must-read REPORTS ,
        never crashes the session open"""
        try:
            lines = IMPORTANT_MD.read_text(encoding="utf-8").splitlines()
        except Exception as exc:
            self.console.meta("( IMPORTANT.md unreadable : %s -- the "
                              "must-read print skips )" % exc)
            return
        self.console.rule("IMPORTANT.md ( the must-read )")
        for line in lines:
            self.console.line(line)
        self.console.line("%s the end ( %d lines ) %s"
                          % (Console.RULE, len(lines), Console.RULE))
        self.log.append("setup : IMPORTANT.md printed ( %d lines )" % len(lines))

    # ---- the protocol seats

    def seat_commit(self, opts):
        """the --commit ( THE MERGE-THE-TWO , the 57ba525 ask ) : THE COMMIT
        PROTOCOL as a flag of cmd.py -- the engine rides inside now"""
        return self.protocol.run(opts.message, finish=False)

    def seat_merge(self, opts):
        """the --merge family ( the 86777a0 + 2170151 riders -- a common
        operation gets its own lane ) : the rider merge WITHOUT a local
        commit in flight ; the post-seat check rides ( the 2df0584 ask )"""
        rc = self.protocol.merge_riders(opts.merge if opts.merge else None)
        self.upstream.check()
        return rc

    def seat_finish(self, opts):
        """the --finish family ( the 364f3cd rider ) : NOT a PAR seat -- the
        log entry rides FIRST , then the commands run , and AFTER
        EVERYTHING the commit + the upstream check + the final backup-zip
        refresh fire ; the commit then carries the whole log ( the
        finish 's own entry + every command 's )"""
        self.log.append("--finish : the seat opens ( the log first , the "
                        "commands follow , the commit + the upstream check "
                        "after everything )")
        # THE 4ea67a6 ASK 's per-session scope : the session ends -- the
        # seat stops BEFORE the final refresh + the union delivery ( no
        # detached writer rides the delivery ) ; --setup restarts it at
        # the next open
        self.autobackup.stop(" -- the session ends")
        if opts.run:
            self.fleet.run(opts.run, opts)
        if opts.message is not None:
            return self.protocol.run(opts.message, finish=True)
        return self.protocol.finish_session()

    # ---- the plain seats

    def seat_run(self, opts):
        """the --run alone : the fleet ( the commands in PAR + the upstream
        lane in the abither thread ) ; --installdeps ( the 94508a6 ask )
        lands the tool lanes FIRST , then the commands run"""
        if opts.installdeps:
            self.console.rule("installdeps : the lanes land first")
            rc = SetupLanes(self.console, self.log,
                            toolchain=toolchain_dir(opts.toolchain)).run()
            if rc:
                return rc
        return self.fleet.run(opts.run, opts)

    def seat_intract(self, opts):
        """the --intract seat ( the author 's 10719c2 ask ) : ONE interactive
        command -- the stdin forwarded to the child + the output streamed
        live ; THE EXTREME-TOKEN CUT : the seat 's own rule + meta died --
        the runner 's own open line ( ` intract : <cmd> ` ) + the close
        line answer the whole story ; the upstream lane rides alongside
        ( an arrival REPORTS , never halts a live session -- the stop is
        the subagent seats ' own )"""
        stop = threading.Event()
        watcher = None
        if opts.no_upstream:
            self.console.meta("( no lane -- --no-upstream )")
        else:
            watcher = threading.Thread(
                target=self.upstream.watch, args=(stop,), daemon=True)
            watcher.start()
        try:
            return Interactive(self.console, self.log).run(opts.intract, opts)
        finally:
            stop.set()
            if watcher is not None:
                watcher.join()

    def seat_subagent(self, opts):
        """the sub seat ( THE WRAPPER REDIRECT -- the ac51129 round retired
        the --subagent CLI spelling , the baked seat fills the internal
        field ) : the tell + the block check + the fleet with
        the arrival-stop ( the lane 's on_arrival writes the flags + halts
        the fleet ; --no-upstream swaps the lane for the local flag watch
        ) + the run record into the seat 's context.md ; THE 9594ca0
        OPENED WRAPPER : the non-admin seats ride too ( --bg / --bg-log /
        --grep / --intract -- the seat-dir form , the arrival flag + the
        exit 75 ) ; THE WRAPPER 'S OWN VERBS ride the SUB protocol :
        --commit / --finish land on the seat 's branch ( see
        SubagentSeat ) , --suspend saves the blocked context ( the ONE
        verb that answers while blocked )"""
        seat = SubagentSeat(Path(opts.subagent).resolve(), self.console,
                            self.log)
        if opts.suspend:
            return seat.suspend()
        rc = seat.open()
        if rc:
            return rc
        if opts.intract is not None:
            rc = self._sub_lane(opts, seat, "--intract %s" % opts.intract,
                                lambda: Interactive(self.console, self.log)
                                .run(opts.intract, opts))
        elif opts.bg is not None or opts.bg_log:
            bg = BgSeat(self.console, self.log,
                        bg_log=seat.dir / BG_LOG.name,
                        bg_pid=seat.dir / BG_PID.name)
            rc = self._sub_lane(
                opts, seat,
                ("--bg %s" % opts.bg) if opts.bg is not None else "--bg-log",
                lambda: bg.run(opts))
        elif opts.grep is not None:
            rc = self._sub_lane(opts, seat, "--grep %s" % opts.grep,
                                lambda: GrepSeat(self.console, self.log)
                                .run(opts.grep, opts))
        elif (opts.algo_read is not None or opts.algo_get is not None
              or opts.algo_list is not None or opts.algo_fields):
            # THE AUTHOR 'S ASK : the subagents may QUERY the algo
            # catalog ( the read lanes -- the writes stay the dom 's
            # own , the main ( ) gate refuses them in sub mode ) .
            rc = self._sub_lane(
                opts, seat, "--algo ( the catalog query )",
                lambda: AlgoJsonSeat(self.console, self.log).run(opts))
        elif opts.run:
            def _on_arrival(report):
                seat.flag_upstream(report)
                self.fleet.halt()

            records = []
            rc = self.fleet.run(opts.run, opts, on_arrival=_on_arrival,
                                records=records)
            seat.save_run(records)
        else:
            rc = 0
        if opts.commit is not None:
            return max(rc, seat.commit(opts.commit))
        if opts.finish is not None:
            return max(rc, seat.finish(opts.finish))
        rode = (opts.run or opts.intract is not None or opts.bg is not None
                or opts.bg_log or opts.grep is not None)
        if not rode:
            # THE 8cd1a69 ASK : the sub seat ALWAYS checks the upstream at
            # the end of each command ( BLIND -- an arrival answers the
            # block note + the exit 75 alone , never the report )
            report = self.upstream.check(show=False)
            if report:
                seat.flag_upstream(report)
                return SUBAGENT_STOP
        return rc

    def _sub_lane(self, opts, seat, text, ride):
        """THE 9594ca0 ASK ( the opened wrapper ) : the non-admin seat 's
        own lane -- the upstream watcher alongside ( THE 8cd1a69 ASK : the
        BLIND form -- the arrival flag rides , the agent is never told
        what arrived ; a fast read never halts mid-run : the flag + the
        exit 75 answer the stop , the next spawn answers the block ) +
        the tool 's own run record into the seat 's context.md ( the
        agents-directory form )"""
        flagged = []
        stop = threading.Event()

        def _on_arrival(report):
            seat.flag_upstream(report)
            flagged.append(True)

        watcher = None
        if opts.no_upstream:
            self.console.meta("( no lane -- --no-upstream )")
        else:
            watcher = threading.Thread(
                target=self.upstream.watch, args=(stop,),
                kwargs={"on_arrival": _on_arrival, "show": False},
                daemon=True)   # THE 8cd1a69 ASK : the blind lane
            watcher.start()
        start = time.time()
        try:
            rc = ride()
        finally:
            stop.set()
            if watcher is not None:
                watcher.join()
        seat.save_run([(1, text, rc, time.time() - start)])
        return SUBAGENT_STOP if flagged else rc

    def seat_subsetup(self, opts):
        """the --subsetup=DIR door ( THE 4d2ed4d ask , the PARENT rides it )
        : the generated seat ( see SubagentSeat.setup )"""
        return SubagentSeat(Path(opts.subsetup).resolve(), self.console,
                            self.log).setup()

    def seat_subkill(self, opts):
        """the --subkill door ( the parent 's hard kill , repeatable -- the
        ac51129 ask 's many-dirs form ) : the git stuff + the wrapper die
        , the seat files stay"""
        rc = 0
        for one in opts.subkill or []:
            rc = max(rc, SubagentSeat(Path(one).resolve(), self.console,
                                      self.log).kill())
        return rc

    def seat_subclear(self, opts):
        """the --subclear door ( THE ac51129 ask : the kill AND the clear )
        : the teardown sweep + the whole seat dir dies , repeatable"""
        rc = 0
        for one in opts.subclear or []:
            rc = max(rc, SubagentSeat(Path(one).resolve(), self.console,
                                      self.log).clear())
        return rc

    def seat_upstream(self, opts):
        """no args : just the upstream check"""
        self.upstream.check()
        return 0

    def seat_domagent_saw(self, opts):
        """the --domagent-saw seat ( the 867c638 ask + THE dab70b6 REFRESH
        DESIGN ) : the dom 's wake-up -- show the STORED arrival record
        ( the meta_data.txt the stopped subagent left ) , the fresh
        upstream report ( the inspect ) , REMOVE the tag , + SWEEP the
        subagent registry : every registered seat 's own session json
        dies + the entries clear -- the subagents reset AS FRESH ( their
        next spawn re-tells )"""
        self.log.append("--domagent-saw : the dom wakes ( the stored record "
                        "+ the fresh inspect + the tag removal + the seats "
                        "reset )")
        if SHARED_FLAG.exists():
            self.console.rule("the stored arrival record")
            try:      # the 168e16e review : a quiet fetch can lift the tag
                stored = SHARED_FLAG.read_text(
                    encoding="utf-8").splitlines()
            except Exception:
                stored = ["( the record vanished mid-read -- a quiet fetch "
                          "lifted it )"]
            for line in stored:
                self.console.line(line)
        else:
            self.console.meta("( no stored record -- no arrival tag stands )")
        seats = session_get("subagents") or []
        for seat_dir in seats:
            try:
                (Path(seat_dir) / SUBAGENT_SESSION).unlink()
            except FileNotFoundError:
                pass
            except Exception:
                pass
        if seats:
            session_update("subagents", [])
            self.console.line("the seats reset : %d swept -- fresh tells "
                              "at the next spawn" % len(seats))
        self.console.rule("the dom 's fresh inspect : the upstream")
        self.upstream.check()
        if SHARED_FLAG.exists():
            SHARED_FLAG.unlink()
            self.console.line("( the tag removed -- the seats unblock )")
        else:
            self.console.meta("( the tag already lifted by a quiet fetch )")
        return 0

    def seat_fleet_status(self, opts):
        """the --fleet-status door ( the 845a31a ask ) : the dom 's
        dashboard over the registered seats ( see FleetStatusSeat )"""
        return FleetStatusSeat(self.console, self.log).report()

    def seat_todo(self, opts):
        """the --new-todo / --del-todo seat ( the 4db15ad quality-of-life
        ask ) : the TODO.md add/remove lanes ( see TodoSeat )"""
        if opts.new_todo is not None or opts.del_todo is not None:
            return TodoSeat(self.console, self.log).run(opts)
        if (opts.next_task or opts.set_task is not None or opts.set_tasks
                or opts.set_all_tasks or opts.del_task is not None):
            return TaskSeat(self.console, self.log).run(opts)
        return NoteSeat(self.console, self.log).run(opts)

    def seat_bg(self, opts):
        """the --bg / --bg-log seat ( the b3a5dd1 wrap-what-u-do-often ask )
        : the detached lane ( see BgSeat )"""
        return BgSeat(self.console, self.log).run(opts)

    def seat_sleep(self, opts):
        """the --sleep-till seat ( the ecdc31b ask ) : the waiting
        primitive -- timer / upstream / cmd / pid , see SleepSeat ; rides
        ALONE with NO parallel upstream lane ( the upstream CONDITION
        polls its own -- the watch thread would eat the arrival this seat
        must report on its wake )"""
        return self.sleep.run(opts)

    def seat_autobackup(self, opts):
        """the --auto-backup family ( the d50141a + 4ea67a6 asks ) : the
        interval door / the on / the off -- see AutoBackupSeat"""
        if opts.auto_backup is not None:
            return self.autobackup.set_interval(opts.auto_backup)
        if opts.auto_backup_start:
            return self.autobackup.start()
        return self.autobackup.stop()

    def seat_grep(self, opts):
        """the --grep seat ( the 0dfda7b ask ) : the repo search rides the
        wrapper itself -- plain python , no rg shell-out ; the upstream
        lane rides ALONGSIDE in PAR ( the 2df0584 ask -- the immediate
        first check + the delayed polls )"""
        return GrepSeat(self.console, self.log).run(opts.grep, opts)

    def seat_algo(self, opts):
        """the --algo family : the algo.json catalog seats -- the read
        lanes ( read / get / list / fields ) + the write lanes ( set /
        new / append / del / bulk ) + the check lint ; the upstream lane
        rides ALONGSIDE in PAR ( the 2df0584 ask )"""
        return AlgoJsonSeat(self.console, self.log).run(opts)

    def seat_help(self, opts):
        """the -h / --help : the self-explanatory screen ( kept as a seat --
        the ( App , opts ) -> int shape ; main ( ) prints it DIRECTLY
        without building the App -- the 168e16e review : the help path
        constructing the whole fleet answered nothing )"""
        print_help(self.console)
        return 0

    # ---- the TUI seat ( the 62ae619 ask : the intuitive menu )

    TUI_MENU = (
        ("1", "setup  ", "the session open : the log clear + the upstream "
                         "pull + IMPORTANT.md + the tool lanes"),
        ("2", "start  ", "the thin session open ( the log clear + the pull )"),
        ("3", "commit ", "THE COMMIT PROTOCOL ( the fetch + merge / the "
                         "format pass / the commit / the auto-archive )"),
        ("4", "finish ", "the session end : the fetch-until-quiet + the "
                         "union delivery ( [message] makes it a commit )"),
        ("5", "run    ", "run command(s) in PAR with the upstream lane"),
        ("6", "grep   ", "search the repo ( the plain-python seat )"),
        ("7", "intract", "ONE interactive command ( the stdin forward )"),
        ("8", "check  ", "the plain upstream check"),
        ("9", "help   ", "the full help screen"),
        ("q", "quit   ", "leave the TUI"),
    )

    def seat_tui(self, opts):
        """the --tui seat ( the 62ae619 ask ) : the intuitive menu -- pick
        a seat by number , answer the one prompt it needs , the seat
        runs ; an empty pick reprints the menu ; EOF ( ^D ) quits . the
        seats r the SAME App seats the flags drive ( one implementation
        , two doors ) ; THE 3d2a27b + 478173e TOKEN ECONOMY : the menu
        prints ONCE ( the open ) + on the EXPLICIT empty pick -- a
        seat 's run does NOT re-print it ( the pick prompt alone
        follows )"""
        self.console.rule("the TUI ( the seats by number -- empty line "
                          "reprints , ^D quits )")
        shown = False
        while True:
            if not shown:
                for key, name, what in self.TUI_MENU:
                    self.console.line("  %s) %s %s" % (key, name, what))
                shown = True
            try:
                pick = input("pick> ").strip().lower()
            except EOFError:
                self.console.meta("( EOF -- the TUI closes )")
                return 0
            if pick in ("q", "quit", ""):
                if pick == "":
                    shown = False          # the explicit re-print ask
                    continue
                return 0
            seats = {"1": self._tui_setup, "2": self._tui_start,
                     "3": self._tui_commit, "4": self._tui_finish,
                     "5": self._tui_run, "6": self._tui_grep,
                     "7": self._tui_intract, "8": self._tui_check,
                     "9": lambda: print_help(self.console)}
            seat = seats.get(pick)
            if seat is None:
                self.console.meta("( unknown pick : %s -- 1..9 or q )"
                                  % pick)
                continue
            try:
                seat()
            except KeyboardInterrupt:
                raise
            except Exception as exc:            # the TUI survives a seat's
                self.console.meta("( the seat answered : %s )" % exc)  # crash

    def _tui_ask(self, prompt, optional=False):
        try:
            answer = input("%s> " % prompt).strip()
        except EOFError:
            return None
        if not answer and not optional:
            return None
        return answer or None

    def _tui_setup(self):
        self.seat_setup(Options(no_important=False))

    def _tui_start(self):
        self.seat_start(Options())

    def _tui_commit(self):
        msg = self._tui_ask("the commit message")
        if not msg:
            self.console.meta("( a commit needs its message -- the seat "
                              "skips )")
            return
        self.seat_commit(Options(commit=msg))
        self.upstream.check()

    def _tui_finish(self):
        msg = self._tui_ask("the finish message [optional]", optional=True)
        self.seat_finish(Options(finish=msg if msg else "",
                                 commit=None, run=[]))

    def _tui_run(self):
        cmd = self._tui_ask("the command")
        if not cmd:
            self.console.meta("( a run needs its command -- the seat skips )")
            return
        self.seat_run(Options(run=[cmd]))

    def _tui_grep(self):
        pat = self._tui_ask("the pattern")
        if not pat:
            self.console.meta("( a grep needs its pattern -- the seat skips )")
            return
        self._with_lane(self.seat_grep, Options(grep=pat))

    def _tui_intract(self):
        cmd = self._tui_ask("the interactive command")
        if not cmd:
            self.console.meta("( the seat needs its command -- skips )")
            return
        self.seat_intract(Options(intract=cmd))

    def _tui_check(self):
        self.seat_upstream(Options())

    # ---- the dispatch ( the precedence + the PAR rider 06ba34a )

    def dispatch(self, opts):
        # THE 4ea67a6 ASK : the auto-backup doors first ( the loop child IS
        # the seat -- it never checks its own pid ) , then EVERY command
        # rides the pid check ( the flag file standing + the loop dead =
        # the silent relaunch )
        if opts.auto_backup_loop is not None:
            return self.autobackup.loop(opts.auto_backup_loop)
        if (opts.auto_backup is not None or opts.auto_backup_start
                or opts.auto_backup_finish):
            return self._with_lane(self.seat_autobackup, opts)
        self.autobackup.check()
        # the 2df0584 ask : the protocol seats ( commit / setup ) answer
        # with a POST-seat check ( the step loop 's own door ) ; the
        # finish family already ends in its fetch-until-quiet loop ; the
        # read seats ride the parallel lane in their own branches below .
        if opts.tui:
            return self.seat_tui(opts)
        if opts.subagent is not None:
            return self.seat_subagent(opts)
        if opts.domagent_saw:
            return self.seat_domagent_saw(opts)
        if opts.fleet_status:
            return self.seat_fleet_status(opts)
        if opts.subsetup is not None:
            return self.seat_subsetup(opts)
        if opts.subkill is not None:
            return self.seat_subkill(opts)
        if opts.subclear is not None:
            return self.seat_subclear(opts)
        if opts.message is not None and opts.finish is not None:
            return self.seat_finish(opts)
        if opts.message is not None:
            seat = self.seat_commit
            rc = (self.fleet.beside(lambda: seat(opts), opts.run, opts)
                  if opts.run else seat(opts))
            self.upstream.check()   # the 2df0584 ask : the post-commit check
            return rc
        if opts.finish is not None:
            return self.seat_finish(opts)
        if opts.merge is not None:
            return self.seat_merge(opts)
        if opts.sleep_till:
            return self.seat_sleep(opts)
        if opts.setup:
            seat = self.seat_setup
            rc = (self.fleet.beside(lambda: seat(opts), opts.run, opts)
                  if opts.run else seat(opts))
            self.upstream.check()   # the 2df0584 ask : the post-setup check
            return rc
        if opts.intract is not None:
            return self.seat_intract(opts)
        if opts.bg is not None or opts.bg_log:
            return self._with_lane(self.seat_bg, opts)
        if opts.grep is not None:
            return self._with_lane(self.seat_grep, opts)
        if opts.new_todo is not None or opts.del_todo is not None:
            return self._with_lane(self.seat_todo, opts)
        if (opts.next_task or opts.set_task is not None or opts.set_tasks
                or opts.set_all_tasks or opts.del_task is not None):
            return self._with_lane(self.seat_todo, opts)
        if (opts.add_note is not None or opts.view_notes is not None
                or opts.del_note is not None or opts.reset_notes):
            return self._with_lane(self.seat_todo, opts)
        if (opts.algo_read is not None or opts.algo_get is not None
                or opts.algo_list is not None or opts.algo_fields
                or opts.algo_set is not None or opts.algo_new is not None
                or opts.algo_append is not None or opts.algo_del is not None
                or opts.algo_bulk or opts.algo_check):
            return self._with_lane(self.seat_algo, opts)
        if opts.run:
            return self.seat_run(opts)
        return self.seat_upstream(opts)


# ------------------------------------------------------------- the cli seat
# ( SRP : the Cli owns ONLY the argv -> Options translation -- no seat
# knowledge rides here beyond the flag spellings )


USAGE = ("python3 mjz_lib/graph/test/cmd.py [-t] [--run \"<cmd>\" ...] "
         "[--intract=\"<cmd>\"]"
         " [--setup | --start | --commit \"<msg>\" | --finish [\"<msg>\"]]"
         " [--grep='pattern'] [--algo-read='pattern']"
         " [--algo-get='name' | --algo-set='name' | --algo-new='name' |"
         " --algo-append='name.field' | --algo-del='name' | --algo-list]"
         " --kv='field=text' --in=FILE"
         " [--live] [--out=F] [--err=F] [--mark=P] [--cwd=DIR]"
         " [--subsetup=DIR] [--subkill=DIR ...] [--subclear=DIR ...]"
         " [--suspend] [--no-upstream] [--domagent-saw]"
         " [--no-important] [--no-log] [--toolchain=DIR]"
         " [--no-installdeps] [--installdeps]"
         " [--auto-backup=<secs> | --auto-backup-start | --auto-backup-finish]"
         " [--sleep-till=timer:N|upstream|cmd|pid:N --interval=S]")


def build_parser():
    """the argparse door ( allow_abbrev off -- a wrapper this central must
    never guess ) ; --commit REQUIRES its message ( the old silent fall-
    through died here ) ; --finish takes an optional message"""
    p = argparse.ArgumentParser(
        prog="cmd.py", usage=USAGE, add_help=False,
        allow_abbrev=False, description="THE COMMAND LINE PROTOCOL -- the "
        "every-command wrapper : the fleet in PAR + the upstream lane + "
        "the seats ( --setup / --start / --commit / --finish )")
    p.add_argument("-h", "--help", dest="help", action="store_true",
                   help="show this screen")
    p.add_argument("-r", "--run", nargs="+", metavar="CMD",
                   help="run the command(s) in PAR , the upstream lane "
                        "rides alongside")
    p.add_argument("-i", "--intract", metavar="COMMAND", default=None,
                   help="the 10719c2 ask : ONE interactive command -- the "
                        "stdin forwards to the child , the output streams "
                        "live ( no multi-command : the single child owns "
                        "the forward ) ; the upstream lane rides alongside")
    p.add_argument("-c", "--commit", metavar="MSG",
                   help="THE COMMIT PROTOCOL as a flag ( the fetch + "
                        "report + merge / the clang-format + the commit / "
                        "the sha-backup zip + the sweep ) -- the message is "
                        "REQUIRED")
    p.add_argument("-m", "--merge", nargs="?", const="", default=None,
                   metavar="[MSG]",
                   help="THE --merge FAMILY ( the 86777a0 rider -- the common "
                        "operation ) : the bounded fetch + the report + THE "
                        "MERGE with the rider-message convention ( merge "
                        "origin/<branch> : the newest riders ( the subjects ) "
                        ") ; an explicit MSG overrides ; the clang-format pass "
                        "folds into the merge commit , the sha-backup zip + the "
                        "sweep ride ; a conflict aborts , quiet answers quiet")
    p.add_argument("-f", "--finish", nargs="?", const="", default=None,
                   metavar="MSG",
                   help="the session-end seat ( the fetch loop until quiet "
                        "+ the final backup refresh + THE UNION DELIVERY ) ; "
                        "an optional message makes it the finish commit "
                        "too -- the log rides that commit")
    p.add_argument("-s", "--setup", action="store_true",
                   help="the session open : the log clear + the upstream "
                        "pull + IMPORTANT.md printed by default + the tool "
                        "lanes in PAR ( the b647e2e skip : a tool already "
                        "installed + which-answered with a usable version "
                        "needs no new install )")
    p.add_argument("--start", action="store_true",
                   help="the thin session open : the log clear + the "
                        "upstream pull")
    p.add_argument("--live", action="store_true",
                   help="stream as it runs ( the ` ⑤ <cmd> ` open + the "
                        "` ⑤exit ... ` close -- the live block can not be "
                        "atomic , the boxed form is )")
    p.add_argument("--out", metavar="FILE",
                   help="also write each command 's output to FILE ( the "
                        "RECORD form -- the command text rides it )")
    p.add_argument("--err", metavar="FILE",
                   help="also write each command 's stderr to FILE")
    p.add_argument("--mark", metavar="PAIR", default=None,
                   help="the braket-pitfall cure : every [ and ] in the "
                        "shown/written output becomes the utf8 marker "
                        "pair ( default 【】 when any --mark value rides )")
    p.add_argument("--cwd", metavar="DIR",
                   help="the power seat : the fleet spawns in DIR instead "
                        "of the caller 's cwd")
    p.add_argument("--no-important", "--no--important", dest="no_important",
                   action="store_true",
                   help="the d5f2b0b off-switch : --setup skips the "
                        "IMPORTANT.md print")
    p.add_argument("--subsetup", metavar="DIR",
                   help="the 4d2ed4d ask : GENERATE the subagent seat -- the "
                        "thin wrapper DIR/cmd.py ( the engine import + the "
                        "seat baked in : the agent runs ` python3 cmd.py ... "
                        "` IN ITS DIR -- the only sub door , the --subagent "
                        "spelling retired by the ac51129 ask ) + the "
                        "worktree DIR/wt on branch sub/<name> ; the parent "
                        "rides this BEFORE the agent 's first command in "
                        "DIR")
    p.add_argument("--subkill", metavar="DIR", action="append",
                   help="the 4d2ed4d + ac51129 asks : the parent 's hard "
                        "kill -- the git stuff ( worktree + branch ) + the "
                        "wrapper die UNMERGED , the seat files ( context , "
                        "log , the rest ) stay ; REPEATABLE ( one --subkill "
                        "per seat , the --set-tasks form )")
    p.add_argument("--subclear", metavar="DIR", action="append",
                   help="the ac51129 ask : the kill AND the clear -- the "
                        "subkill sweep + the WHOLE seat dir dies ( the "
                        "parent 's final sweep ) ; REPEATABLE")
    p.add_argument("--suspend", action="store_true",
                   help="the 4d2ed4d ask : the blocked subagent 's save -- the "
                        "suspend note into context.md + the seat mark ; "
                        "answers while blocked ( the resume rides the "
                        "wrapper once the flag clears )")
    p.add_argument("--no-upstream", action="store_true",
                   help="the 61fc779 off-switch : this run does NOT check "
                        "the upstream ( the fleet runs pure PAR ) ; a "
                        "subagent keeps the local flag watch so the "
                        "meta_data.txt block still stops it")
    p.add_argument("--domagent-saw", dest="domagent_saw", action="store_true",
                   help="the 867c638 + dab70b6 asks : the dom 's wake-up seat "
                        "-- the stored arrival record + the fresh upstream "
                        "report + the meta_data.txt tag removal + THE SEATS "
                        "RESET ( every registered subagent 's session json "
                        "swept , the entries cleared -- fresh tells at the "
                        "next spawn )")
    p.add_argument("--fleet-status", dest="fleet_status", action="store_true",
                   help="the 845a31a ask : the dom 's dashboard over the "
                        "REGISTERED seats -- per seat the branch tip + the "
                        "commits + the changed files + THE AGENT-ERA TIMING "
                        "( the seat 's git.log stamp span -- the timing "
                        "source the dom alone reads ) + the block state ; "
                        "the totals close")
    p.add_argument("-g", "--grep", metavar="PATTERN", default=None,
                   help="the 0dfda7b ask : the repo grep WITHOUT a shell-out "
                        "-- the recursive regex search under the cwd ( --cwd "
                        "scopes the root ) , matches print as path : line : "
                        "text ; 0 matches answer 1 ( the grep convention )")
    p.add_argument("--new-todo", metavar="TEXT", default=None,
                   help="the 4db15ad ask : add ` - [ ] TEXT ` at the head of "
                        "TODO.md 's action items")
    p.add_argument("--del-todo", metavar="PATTERN", default=None,
                   help="the 4db15ad ask : remove every TODO.md ` - [ ] ` item "
                        "whose text matches the regex")
    p.add_argument("--next-task", action="store_true",
                   help="the d54b798 ask : print the session queue 's next "
                        "task ( graph/test/tasks.txt , the line order )")
    p.add_argument("--set-task", metavar="TEXT", default=None,
                   help="queue ONE session task ( appended at the end )")
    p.add_argument("--set-tasks", metavar="TEXT", action="append",
                   help="queue a batch -- REPEATABLE , the CLI order IS the "
                        "queue order")
    p.add_argument("--set-all-tasks", metavar="TEXT", action="append",
                   help="REPLACE the whole queue with these -- repeatable , "
                        "the order IS the queue order")
    p.add_argument("--del-task", metavar="N-OR-PATTERN", default=None,
                   help="unqueue a task : a 1-based index or a regex")
    p.add_argument("--add-note", metavar="TEXT", default=None,
                   help="the 418713d ask : add a cross-session context note "
                        "( pairs with --at=LOC : a file , a file:line , a "
                        "sha ) -- the store persists over --setup/--start")
    p.add_argument("--at", metavar="LOC", default=None,
                   help="the --add-note 's location anchor ( file / "
                        "file:line / sha )")
    p.add_argument("--view-notes", nargs="?", const="", default=None,
                   metavar="PATTERN",
                   help="print the notes store ( no pattern = all ; matches "
                        "the location or the note text )")
    p.add_argument("--del-note", metavar="PATTERN", default=None,
                   help="remove every note whose location or text matches")
    p.add_argument("--reset-notes", action="store_true",
                   help="clear the whole notes store")
    p.add_argument("--bg", metavar="CMD",
                   help="run the command DETACHED ( the nohup spell wrapped -- "
                        "the output lands at graph/test/bg.log , the pid at "
                        "bg.pid ) ; the 10-minute tool window never blocks")
    p.add_argument("--bg-log", action="store_true",
                   help="poll the detached lane : tail bg.log + whether the "
                        "run still lives + the rc line when it landed")
    p.add_argument("--sleep-till", metavar="COND", action="append",
                   default=None,
                   help="the ecdc31b ask : sleep till ONE of the conditions "
                        "fires ( repeatable -- the first one wins ) : "
                        "timer:N ( N wall-clock seconds ) / upstream ( a new "
                        "commit on origin -- the arrival report prints on "
                        "the wake ) / cmd ( the --bg lane 's command "
                        "finished ) / pid:N ( a raw pid gone ) ; rides ALONE "
                        "; --interval=N sets the poll tick ( default 30s )")
    p.add_argument("--interval", metavar="SECS", type=int, default=None,
                   help="the --sleep-till poll tick ( the default 30s , the "
                        "floor 5s )")
    p.add_argument("--algo-read", metavar="PATTERN", default=None,
                   help="the catalog query : every entry whose name / aka / "
                        "file / summary / task matches PATTERN ( the "
                        "formatted print )")
    p.add_argument("--algo-get", metavar="NAME", default=None,
                   help="the exact entry print ( the exact name or the "
                        "unique prefix )")
    p.add_argument("--algo-list", nargs="?", const="", default=None,
                   metavar="PATTERN",
                   help="the compact index : one line per entry ( name + "
                        "the file:lines anchor ) , the pattern optional")
    p.add_argument("--algo-fields", action="store_true",
                   help="the schema cheat sheet : the fields + the payload "
                        "forms")
    p.add_argument("--algo-set", metavar="NAME", default=None,
                   help="update the EXISTING entry ( the typo guard ) : the "
                        "payload = the --kv riders + --in=FILE ( a json "
                        "object )")
    p.add_argument("--algo-new", metavar="NAME", default=None,
                   help="create the entry ( the same payload forms ; the "
                        "bare name lands when nothing rides )")
    p.add_argument("--algo-append", metavar="NAME.FIELD", default=None,
                   help="append text to ONE field of the entry ( the raw "
                        "text rides --in=FILE )")
    p.add_argument("--algo-del", metavar="NAME", default=None,
                   help="remove the entry")
    p.add_argument("--algo-bulk", action="store_true",
                   help="the mass import : --in=FILE holds a json ARRAY of "
                        "entry objects , each lands set-or-new")
    p.add_argument("--algo-check", action="store_true",
                   help="the catalog lint : the schema completeness + the "
                        "no-history patterns + the anchor bounds")
    p.add_argument("--kv", metavar="FIELD=TEXT", action="append",
                   default=None,
                   help="the repeatable rider of the algo write seats : one "
                        "field's new text ( e.g. --kv 'summary=...' )")
    p.add_argument("--in", metavar="FILE", default=None,
                   help="the payload file of the --algo-* seats ( a json "
                        "object for set/new/bulk , the raw text for "
                        "append )")
    p.add_argument("--no-log", action="store_true",
                   help="the 4d6f11a ask : this invocation leaves no "
                        "cmd.log entry")
    p.add_argument("-t", "--tui", action="store_true",
                   help="the 62ae619 ask : the intuitive TUI -- the seats "
                        "by number , the one prompt per seat , the same "
                        "App seats the flags drive")
    p.add_argument("--toolchain", metavar="DIR", default=None,
                   help="the chat ask : the EXISTING toolchain dir ( e.g. "
                        "/home/mjz/LLVM-23.1.4-Linux-X64/bin ) -- the LLVM "
                        "lane rides its clang++ + llvm-objdump instead of "
                        "the deb spell , + the pip lane SKIPS its "
                        "clang-format package when the toolchain ships "
                        "the binary ( the e00fc58 ask ) ; the MJZ_TOOLCHAIN "
                        "env + the saved graph/test/toolchain.txt answer "
                        "too ( a --toolchain pass SAVES the choice )")
    p.add_argument("--no-installdeps", dest="no_installdeps",
                   action="store_true",
                   help="the 94508a6 ask : --setup SKIPS the install lanes "
                        "( pip / the LLVM deb spell / gdb ) -- the "
                        "presence probe alone runs")
    p.add_argument("--installdeps", action="store_true",
                   help="the 94508a6 ask : the tool lanes land FIRST , then "
                        "the --run commands ride")
    p.add_argument("--auto-backup", metavar="SECS", type=int, default=None,
                   help="the d50141a + 4ea67a6 asks : the auto-backup ON at "
                        "<secs> ( a standing loop re-times at its next "
                        "tick ) ; the seat : the DETACHED loop zips the "
                        "standing backup pattern to download/ every tick , "
                        "the shared flag file backup.cmd.session.context"
                        ".json the channel ( deleting it stops the loop ) , "
                        "every command checks the pid -- the file standing "
                        "+ the loop dead = the silent relaunch")
    p.add_argument("--auto-backup-start", "--auto--backup--start",
                   dest="auto_backup_start", action="store_true",
                   help="the 4ea67a6 ask : ON per session ( the 1-min "
                        "default -- a standing flag file keeps its "
                        "interval ) ; --setup starts it , --finish stops "
                        "it")
    p.add_argument("--auto-backup-finish", "--auto--backup--finish",
                   dest="auto_backup_finish", action="store_true",
                   help="the 4ea67a6 ask : OFF per session ( the flag file "
                        "deleted + the loop killed -- deleting the file "
                        "alone stops it too )")
    p.add_argument("--auto-backup-loop", metavar="SECS", type=int,
                   default=None,
                   help="INTERNAL : the detached loop 's own door ( the "
                        "spawn seat 's child -- never typed by hand )")
    return p


def parse(argv):
    """argv -> Options ( the argparse door + the Options dataclass )"""
    ns = build_parser().parse_args(argv)
    # THE 5c5e195 COMBINE : --start IS --setup --no-important
    # --no-installdeps ( the thin open = the full open with the two
    # riders -- the flags already existed )
    setup = ns.setup or ns.start
    no_important = ns.no_important or ns.start
    no_installdeps = ns.no_installdeps or ns.start
    return Options(
        run=list(ns.run or []), out=ns.out, err=ns.err, mark=ns.mark,
        live=ns.live, start=False, setup=setup, commit=ns.commit,
        finish=ns.finish, merge=ns.merge, cwd=ns.cwd, no_important=no_important,
        help=ns.help, subagent=None, no_upstream=ns.no_upstream,
        domagent_saw=ns.domagent_saw, intract=ns.intract, grep=ns.grep,
        subsetup=ns.subsetup, subkill=ns.subkill, subclear=ns.subclear,
        suspend=ns.suspend,
        algo_read=ns.algo_read, algo_get=ns.algo_get,
        algo_list=ns.algo_list, algo_fields=ns.algo_fields,
        algo_set=ns.algo_set, algo_new=ns.algo_new,
        algo_append=ns.algo_append, algo_del=ns.algo_del,
        algo_bulk=ns.algo_bulk, algo_check=ns.algo_check,
        algo_kv=ns.kv, algo_in=getattr(ns, "in"),
        no_log=ns.no_log, toolchain=ns.toolchain, tui=ns.tui,
        new_todo=getattr(ns, "new_todo", None),
        del_todo=getattr(ns, "del_todo", None),
        next_task=ns.next_task, set_task=ns.set_task,
        set_tasks=ns.set_tasks, set_all_tasks=ns.set_all_tasks,
        del_task=ns.del_task,
        add_note=ns.add_note, note_at=ns.at,
        view_notes=ns.view_notes, del_note=ns.del_note,
        reset_notes=ns.reset_notes,
        bg=ns.bg, bg_log=ns.bg_log,
        sleep_till=getattr(ns, "sleep_till", None),
        interval=getattr(ns, "interval", None),
        no_installdeps=no_installdeps, installdeps=ns.installdeps,
        auto_backup=ns.auto_backup, auto_backup_start=ns.auto_backup_start,
        auto_backup_finish=ns.auto_backup_finish,
        auto_backup_loop=ns.auto_backup_loop,
        fleet_status=getattr(ns, "fleet_status", False))


# ------------------------------------------------------------ the help face


HELP_SCREEN = """\
THE COMMAND LINE PROTOCOL -- one door , every command rides it .

THE SEATS ( one verb per call , the precedence finish > commit >
  setup > start > run > the plain upstream check ) :

  --setup                    THE SESSION OPEN . clears cmd.log , pulls the
                             upstream , prints IMPORTANT.md by default ,
                             lands the tool lanes in PAR ( pip : clang-
                             format , cmake , py7zr ; the LLVM lane ; gdb ;
                             the presence probe -- THE B647E2E SKIP :
                             everything already installed + which-answered
                             with a usable version needs no new install ,
                             the toolchain path prior over the PATH
                             answer ( the 6bb1977 rider ) ) -- the
                             LIVE VIEW : the
                             lane banners as they finish + the download
                             ticker over the .part landings ; ONE ^C
                             kills every child . the riders : --no-
                             installdeps ( the 94508a6 ask ) keeps the
                             presence probe alone , --toolchain=DIR
                             rides an existing toolchain in the LLVM
                             lane .
  --start                    the thin open : the log clear + the pull .
  --run "cmd" [ "cmd2" ...]  the fleet : the commands in PAR , the
                             upstream lane fetching alongside ( the report
                             lands mid-run when the author pushes ) ; THE
                             RUN BLOCK : ` ⑤ <output> ⑤ ` +
                             ` ⑤exit % ( %s ) ` -- atomic , the command
                             text never echoes ( cmd.log keeps it ) .
  --intract "cmd"            the interactive seat ( the 10719c2 ask ) : ONE
                             child -- the stdin forwards to it , the output
                             streams live ( the ` intract : <cmd> ` open +
                             the ` intract exit ... ` close ) , the
                             upstream lane riding alongside ( an arrival
                             REPORTS , a live session never halts ) . no
                             multi-command ( the single child owns the
                             stdin forward ) ; the riders : --mark / --out
                             / --cwd / --no-upstream .
  --commit "<msg>"           THE COMMIT PROTOCOL : ( 1 ) fetch + report +
                             merge ; ( 2 ) the clang-format pass + the
                             commit ; ( 3 ) the <name>_<sha>_backup.zip
                             auto-archives into download/ ( every commit
                             leaves one , none is ever swept -- the reset
                             recovery seats ) .
  --finish ["<msg>"]         the session-end : the log entry FIRST , the
                             --run commands next , then the commit ( when a
                             message rides -- cmd.log stays LOCAL ) + the
                             fetch loop until quiet + the final backup
                             refresh + THE UNION DELIVERY ( the ONE file :
                             the union of the sibling repos ' newest
                             backups -- 7z when py7zr answers , zip the
                             fallback , never both ) .
  --auto-backup=<secs>        the d50141a + 4ea67a6 asks : THE DETACHED
                             AUTO-BACKUP -- the loop zips the standing
                             backup pattern ( <name>_<sha>_backup.zip ,
                             the newest per repo key + the sweep ) into
                             download/ every tick ; the shared flag file
                             backup.cmd.session.context.json in graph/
                             test IS the channel ( DELETING it stops the
                             loop ) ; every command checks the pid --
                             the file standing + the loop dead = the
                             SILENT relaunch ; <secs> turns it ON at the
                             interval ( a standing loop re-times at its
                             next tick )
  --auto-backup-start         ON per session ( the 1-min default -- a
                             standing flag file keeps its interval ) ;
                             --setup starts it ( the ask 's default-on
                             startup )
  --auto-backup-finish        OFF per session ( the flag file deleted +
                             the loop killed ) ; --finish stops it too
                             ( the session 's own scope )

THE RIDERS ( they ride ALONG any seat ) :

  --out=FILE / --err=FILE    the output / the stderr also land in the
                             files ( appended , the RECORD form -- the
                             command text rides the file view )
  --live                     stream as it runs ( the ` ⑤ <cmd> ` open +
                             the ` ⑤exit ... ` close )
  --mark=<pair>              the braket-pitfall cure : every [ and ] in the
                             shown/written output becomes the utf8 marker
                             ( default 【】 ) . cmd.log NEVER rides the mark
                             pass -- the entry stays the exact command text
  --cwd=<DIR>                the fleet spawns in DIR instead of the caller
                             's cwd
  --no-important             --setup skips the IMPORTANT.md print ( the
                             --no--important spelling answers too )
  --subsetup=DIR             the 4d2ed4d ask : the PARENT generates the
                             subagent seat -- the thin wrapper DIR/cmd.py ( the
                             engine import + the seat baked in : the agent
                             runs ` python3 cmd.py ... ` IN ITS DIR -- the
                             ONLY sub door , the --subagent spelling
                             retired by the ac51129 ask ) + the worktree
                             DIR/wt on branch sub/<name> ; the seat 's own
                             verbs : --run ( the fleet + the arrival-stop )
                             , --commit / --finish ( the SUB protocol : the
                             format pass + add -A + the commit on ITS
                             branch -- no fetch-merge , no archive seats ;
                             the finish DELETES NOTHING -- the files + the
                             branch stay for the dom 's inspection ) ,
                             --suspend ( the blocked agent 's context save )
  --subkill=DIR              the ac51129 ask : the parent 's hard kill -- the
                             git stuff ( worktree + branch ) + the wrapper
                             die UNMERGED , the seat files ( context , log ,
                             the rest ) stay ; REPEATABLE ( one per seat )
  --subclear=DIR             the ac51129 ask : the kill AND the clear -- the
                             subkill sweep + the WHOLE seat dir dies ( the
                             parent 's final sweep ) ; REPEATABLE
  --no-upstream              this run does NOT check the upstream ( the
                             fleet runs pure PAR ) ; a --no-upstream
                             subagent keeps the local flag watch so the
                             meta_data.txt block still stops it
  --domagent-saw             the dom 's wake-up ( the 867c638 + dab70b6
                             asks ) : the stored arrival record + the
                             fresh upstream report + the tag removal +
                             THE SEATS RESET ( the registered subagent
                             jsons swept , fresh tells at the next spawn )
  --fleet-status             the 845a31a ask : the dom 's dashboard over the
                             registered seats -- per seat : the branch tip +
                             the commits + the changed files + THE AGENT-ERA
                             TIMING ( the seat 's git.log stamp span -- the
                             timing source the dom alone reads , never told
                             ) + the block state ; the totals close
  --grep='<pattern>'         the 0dfda7b ask : the repo grep WITHOUT a
                             shell-out -- the recursive regex search under
                             the cwd ( --cwd= scopes the root ) , the walk
                             skips .git / __pycache__ / the non-text
                             files , the matches print as path : line :
                             text ( 0 matches answers 1 , the grep
                             convention )
  --new-todo='<text>' / --del-todo='<pattern>'
                             the 4db15ad ask : the TODO.md quality-of-life
                             lanes -- add ` - [ ] text ` at the head of
                             the action items / remove every matching
                             ` - [ ] ` item
  --algo-read='<pattern>'    the catalog query : every entry whose
                             name / aka / file / summary / task matches
                             ( the formatted print )
  --algo-get='<name>' / --algo-list[='<pattern>'] / --algo-fields
                             the exact entry print ( the exact name or the
                             unique prefix ) / the compact index ( name +
                             the file:lines anchor ) / the schema cheat
                             sheet
  --algo-set='<name>' / --algo-new='<name>' / --algo-append='<name.field>'
                             THE WRITE LANES over algo.json : set updates
                             the existing entry ( the typo guard ) , new
                             creates it , append adds the --in=FILE raw
                             text to one field ; the payload = the
                             repeatable --kv='field=text' riders + the
                             --in=FILE json object ( both combined at
                             will ) ; --algo-del removes , --algo-bulk
                             mass-imports the --in=FILE array ; the
                             writes land through the tmp+replace spell
  --algo-check              the catalog lint : the schema completeness +
                             the no-history patterns + the anchor bounds
  --no-log                   the 4d6f11a ask : THIS invocation leaves no
                             cmd.log entry ( logging off for the one
                             command )
  --toolchain=DIR            the chat ask : the EXISTING toolchain dir ( e.g.
                             /home/mjz/LLVM-23.1.4-Linux-X64/bin ) -- the
                             LLVM lane rides its clang++ + llvm-objdump ,
                             the deb spell SKIPS , + the pip lane SKIPS
                             its clang-format package when the toolchain
                             ships the binary ( the e00fc58 ask ) ; the
                             commit-time format pass rides the same
                             binary ; the MJZ_TOOLCHAIN env + the saved
                             graph/test/toolchain.txt answer too ( a
                             --toolchain pass SAVES the choice -- the
                             author 's .gitignore ruling : the file is
                             NOT ignored , the choice can ride the repo )
  --no-installdeps           the 94508a6 ask : --setup SKIPS the install
                             lanes ( pip / the LLVM deb spell / gdb ) --
                             the presence probe alone runs
  --installdeps              the 94508a6 ask : the tool lanes land FIRST ,
                             then the --run commands ride ( rides the
                             PLAIN --run only -- the seatful seats carry
                             their own install )
  -t / --tui                 the intuitive TUI ( the 62ae619 ask ) : the
                             seats by number , the one prompt per seat ,
                             the same App seats the flags drive
  ( no args )                the plain upstream check

THE SHORT FLAGS ( the 62ae619 ask : the common commands easier than
  typing them raw ) : -r run , -i intract , -c commit , -f finish ,
  -s setup , -g grep , -t tui , -h help .

THE PAR RULE ( the 06ba34a ask ) : --run rides ALONG --commit / --start /
--setup -- the commands run while the seat runs . the FINISH family is
the exception ( the 364f3cd ask ) : sequential -- the log first , the
commands , then the commit + the upstream check after EVERYTHING .

THE RECORD : every command + every upstream answer lands in cmd.log ( the
exact text , the exit code , the duration ) -- it rides graph/test beside
the tool ( the author 's 4da1360 ruling ) , gitignored + LOCAL ( the
2c42da6 ruling retired the finish-time force-add -- the finish UNTRACKS
it if it ever rides ) .

EXAMPLES :
  python3 mjz_lib/graph/test/cmd.py                          # the check
  python3 mjz_lib/graph/test/cmd.py -t                      # the TUI
  python3 mjz_lib/graph/test/cmd.py -r "ls -la" "sleep 1"    # short run
  echo hi | python3 mjz_lib/graph/test/cmd.py --intract "tr a-z A-Z"
  python3 mjz_lib/graph/test/cmd.py --intract "python3 -i"
  python3 mjz_lib/graph/test/cmd.py --setup --no-important
  python3 mjz_lib/graph/test/cmd.py --setup --no-installdeps   # probe only
  python3 mjz_lib/graph/test/cmd.py --setup --toolchain=/home/mjz/LLVM-23.1.4-Linux-X64/bin
  python3 mjz_lib/graph/test/cmd.py --run "./heavy_gate" --installdeps
  python3 mjz_lib/graph/test/cmd.py --run "echo [h bracket" --mark=##
  python3 mjz_lib/graph/test/cmd.py --commit "the ask paid : ..."
  python3 mjz_lib/graph/test/cmd.py --finish "the session 's own message"
  python3 mjz_lib/graph/test/cmd.py --subsetup=agents/la   # the seat
  cd agents/la && python3 cmd.py --run "ls"   # the agent rides the wrapper
  python3 mjz_lib/graph/test/cmd.py --subkill=agents/la --subkill=agents/lb
  python3 mjz_lib/graph/test/cmd.py --subclear=agents/la   # kill + clear
  python3 mjz_lib/graph/test/cmd.py --domagent-saw   # the dom wakes : inspect + unblock
  python3 mjz_lib/graph/test/cmd.py --grep='join_op' --no-log
  python3 mjz_lib/graph/test/cmd.py --algo-read='def_linear_analysis_result_t::def_t'
  python3 mjz_lib/graph/test/cmd.py --algo-append='def_t' --in=scripts/entry.md

THE EXIT CODES : 0 quiet/good ; the fleet 's first nonzero when a
command fails ; 75 the subagent stop ( the upstream arrived -- save the
context , the flag stands ; --suspend , then RETURN to the summoner ,
never probe or wait ) ; 2 the usage errors ; 130 the interrupt
( ONE ^C -- every spawned child 's WHOLE process group dies before the
exit , nothing orphans ) .
"""


SUB_HELP_SCREEN = """
  -r/--run "cmd" [ "cmd2" ...]  the fleet in PAR -- the riders :
                                  --live , --mark=PAIR , --out=FILE ,
                                  --err=FILE , --cwd=DIR ; an arrival
                                  stops it ( exit 75 ) ; the upstream
                                  check always rides at the end
  --bg=CMD                        the detached lane ( the log + the pid
                                  land HERE ) ; poll : --bg-log
  --bg-log                        tail bg.log + whether the run lives
  -g/--grep=PATTERN               the recursive regex search under the
                                  cwd ( 0 matches = exit 1 )
  --algo-read='pattern'           THE CATALOG QUERY ( the author 's ask )
                                  : every algo.json entry whose name /
                                  aka / file / summary / task matches
  --algo-get='name'               the exact entry print ( the exact
                                  name or the unique prefix )
  --algo-list['pattern']          the compact index ( name + file )
  --algo-fields                   the per-entry schema cheat sheet
                                  ( the WRITE seats -- set / new /
                                  append / del / bulk / check -- stay
                                  the dom 's own )
  -i/--intract=CMD                ONE interactive child ( the stdin
                                  forward )
  -c/--commit "<msg>"             the SUB commit on THIS seat 's branch
                                  ( wt/ -- the format pass + add -A )
  -f/--finish ["<msg>"]          the sub session end ( DELETES NOTHING
                                  -- the dom inspects )
  --suspend                       the blocked agent 's context save ; then
                                  RETURN to the summoner ( end the run +
                                  report -- never probe or wait )
  -h/--help                       this screen

THE EXIT CODES : 0 good ; 75 the upstream arrival ( save the context
into context.md + --suspend , then RETURN to the summoner -- never
probe or wait ) ; 2 usage ; 130 the interrupt .
"""


def print_help(console, sub=False):
    if sub:
        console.line("cmd.py -- THE WRAPPER 's seats")
        for line in SUB_HELP_SCREEN.splitlines():
            console.line(line)
        return
    console.line("cmd.py -- THE COMMAND LINE PROTOCOL")
    console.line("usage : %s" % USAGE)
    console.line("")
    for line in HELP_SCREEN.splitlines():
        console.line(line)


# -------------------------------------------------------------------- main


def main(argv=None, seat=None):
    argv = sys.argv[1:] if argv is None else argv
    # the one-^C robustness ( the chat ask ) : a spawn context that
    # inherited SIGINT IGNORED ( a non-interactive shell 's background
    # job -- POSIX spells it SIG_IGN ) must not defuse the door -- python
    # keeps an inherited SIG_IGN , so the default handler is installed
    # HERE whatever the parent spelled
    try:
        signal.signal(signal.SIGINT, signal.default_int_handler)
    except (ValueError, OSError):
        pass
    console = Console()
    try:
        opts = parse(argv)
        if opts.help:
            print_help(console, sub=seat is not None)   # the 168e16e review :
            return 0                # the text print never builds the App
        # THE 4d2ed4d + 9594ca0 + 8cd1a69 WRAPPER SEATS : the generated
        # seat rides its OWN verbs ( --run / --bg / --bg-log / --grep /
        # --intract / --commit / --finish / --suspend + the --run riders )
        # ; the DOM doors ( --setup / --tui / --domagent-saw / the parent
        # doors / the todo-task-note-algo seats ) stay the parent 's ; the
        # 8cd1a69 ask : --no-upstream + --no-log stay OUT ( the subagent
        # has no control over them -- the seat always checks + always logs )
        seatful = (opts.commit is not None or opts.finish is not None
                   or opts.setup or opts.start or opts.tui)
        if seat is None and seatful and (opts.no_upstream
                                        or opts.domagent_saw
                                        or opts.intract is not None):
            console.line("cmd.py : --no-upstream / --domagent-saw / "
                         "--intract ride --run / --intract / "
                         "the plain check only ( --help )")
            return 2
        if seat is not None and (opts.setup or opts.start or opts.tui
                                 or opts.domagent_saw
                                 or opts.no_upstream or opts.no_log
                                 or opts.subsetup is not None
                                 or opts.subkill is not None
                                 or opts.subclear is not None
                                 or opts.new_todo is not None
                                 or opts.del_todo is not None
                                 or opts.next_task
                                 or opts.set_task is not None
                                 or opts.set_tasks or opts.set_all_tasks
                                 or opts.del_task is not None
                                 or opts.add_note is not None
                                 or opts.view_notes is not None
                                 or opts.del_note is not None
                                 or opts.reset_notes
                                 or opts.algo_set is not None or opts.algo_new is not None
                                 or opts.algo_append is not None or opts.algo_del is not None
                                 or opts.algo_bulk or opts.algo_check
                                 or opts.auto_backup is not None
                                 or opts.auto_backup_start
                                 or opts.auto_backup_finish
                                 or opts.auto_backup_loop is not None
                                 or opts.sleep_till
                                 or opts.fleet_status):
            console.line("cmd.py : the wrapper rides --run / --bg / "
                         "--bg-log / --grep / --intract / --commit / "
                         "--finish / --suspend + the algo QUERY seats "
                         "( --algo-read / --algo-get / --algo-list / "
                         "--algo-fields -- the author 's ask : the "
                         "subagents may query the catalog ) ( --help )")
            return 2
        if opts.subsetup is not None or opts.subkill is not None \
                or opts.subclear is not None:
            riders = (opts.run or opts.intract is not None
                      or opts.grep is not None
                      or seat is not None or opts.domagent_saw or opts.suspend
                      or opts.message is not None or opts.setup or opts.start
                      or opts.tui or opts.live or opts.no_upstream
                      or opts.new_todo is not None or opts.del_todo is not None
                      or opts.next_task or opts.set_task is not None
                      or opts.set_tasks or opts.set_all_tasks
                      or opts.del_task is not None or opts.add_note is not None
                      or opts.view_notes is not None
                      or opts.del_note is not None or opts.reset_notes
                      or opts.bg is not None or opts.bg_log
                      or opts.algo_read is not None or opts.algo_get is not None
                      or opts.algo_list is not None or opts.algo_fields
                      or opts.algo_set is not None or opts.algo_new is not None
                      or opts.algo_append is not None or opts.algo_del is not None
                      or opts.algo_bulk or opts.algo_check)
            if riders:
                console.line("cmd.py : --subsetup / --subkill / --subclear "
                             "ride ALONE ( --help )")
                return 2
            doors = sum(1 for d in (opts.subsetup, opts.subkill,
                                    opts.subclear) if d is not None)
            if doors > 1:
                console.line("cmd.py : --subsetup / --subkill / --subclear "
                             "-- pick one door per call ( --help )")
                return 2
        if opts.suspend and seat is None:
            console.line("cmd.py : --suspend rides the wrapper 's seat "
                         "only ( --help )")
            return 2
        # THE ecdc31b ASK : --sleep-till rides ALONE ( the waiting
        # primitive -- ONE event seat , no side doors ) , the --interval
        # rider its own
        if opts.sleep_till and (opts.run or opts.intract is not None
                                or opts.grep is not None
                                or opts.message is not None
                                or opts.setup or opts.start or opts.tui
                                or opts.live or opts.no_upstream
                                or opts.domagent_saw or opts.suspend
                                or opts.subsetup is not None
                                or opts.subkill is not None
                                or opts.subclear is not None
                                or opts.bg is not None or opts.bg_log
                                or opts.merge is not None
                                or opts.new_todo is not None or opts.del_todo is not None
                                or opts.next_task or opts.set_task is not None
                                or opts.set_tasks or opts.set_all_tasks
                                or opts.del_task is not None or opts.add_note is not None
                                or opts.view_notes is not None
                                or opts.del_note is not None or opts.reset_notes
                                or opts.algo_read is not None or opts.algo_get is not None
                                or opts.algo_list is not None or opts.algo_fields
                                or opts.algo_set is not None or opts.algo_new is not None
                                or opts.algo_append is not None or opts.algo_del is not None
                                or opts.algo_bulk or opts.algo_check
                                or opts.fleet_status):
            console.line("cmd.py : --sleep-till rides ALONE ( --help )")
            return 2
        if opts.interval is not None and not opts.sleep_till:
            console.line("cmd.py : --interval rides --sleep-till only "
                         "( --help )")
            return 2
        if opts.suspend and (opts.run or opts.intract is not None
                             or opts.grep is not None or seatful
                             or opts.domagent_saw or opts.live):
            console.line("cmd.py : --suspend rides the sub seat ALONE "
                         "( --help )")
            return 2
        if opts.tui and (opts.run or opts.intract is not None
                         or opts.grep is not None or opts.live
                         or opts.algo_read is not None or opts.algo_get is not None
                         or opts.algo_list is not None or opts.algo_fields
                         or opts.algo_set is not None or opts.algo_new is not None
                         or opts.algo_append is not None or opts.algo_del is not None
                         or opts.algo_bulk or opts.algo_check):
            console.line("cmd.py : --tui rides ALONE ( --help )")
            return 2
        if opts.intract is not None and (opts.run or opts.live
                                          or opts.err is not None
                                          or opts.domagent_saw):
            console.line("cmd.py : --intract rides ALONE ( --help )")
            return 2
        if opts.domagent_saw and opts.no_upstream:
            console.line("cmd.py : --no-upstream rides --run only "
                         "( the saw IS the check )")
            return 2
        if opts.no_upstream and not (opts.run or opts.intract is not None
                                     or opts.grep is not None
                                     or opts.new_todo is not None
                                     or opts.del_todo is not None
                                     or opts.next_task
                                     or opts.set_task is not None
                                     or opts.set_tasks
                                     or opts.set_all_tasks
                                     or opts.del_task is not None
                                     or opts.add_note is not None
                                     or opts.view_notes is not None
                                     or opts.del_note is not None
                                     or opts.reset_notes
                                     or opts.suspend
                                     or opts.message is not None
                                     or opts.bg is not None
                                     or opts.bg_log
                                     or opts.algo_read is not None or opts.algo_get is not None
                                     or opts.algo_list is not None or opts.algo_fields
                                     or opts.algo_set is not None or opts.algo_new is not None
                                     or opts.algo_append is not None or opts.algo_del is not None
                                     or opts.algo_bulk or opts.algo_check):
            console.line("cmd.py : --no-upstream needs --run/--intract/--grep/"
                         "--todo/--task/--note/--algo-* ( --help )")
            return 2
        # the 94508a6 pair : --no-installdeps rides --setup , --installdeps
        # rides the PLAIN --run ( the lanes land before the commands )
        if opts.no_installdeps and not opts.setup:
            console.line("cmd.py : --no-installdeps rides --setup only ( --help )")
            return 2
        if opts.installdeps and not opts.run:
            console.line("cmd.py : --installdeps rides --run only ( --help )")
            return 2
        if opts.installdeps and opts.no_installdeps:
            console.line("cmd.py : --installdeps + --no-installdeps contradict "
                         "( --help )")
            return 2
        if opts.installdeps and (opts.setup or opts.start
                                 or opts.commit is not None
                                 or opts.finish is not None):
            console.line("cmd.py : --installdeps rides the PLAIN --run ( --help )")
            return 2
        # THE 4ea67a6 ASK : the --auto-backup family -- ONE door per call
        # , riding ALONE ( the subsetup precedent ) , the interval
        # floored at 5s ( a 1s tick would zip the box to death )
        if (opts.auto_backup is not None or opts.auto_backup_start
                or opts.auto_backup_finish
                or opts.auto_backup_loop is not None):
            doors = sum(1 for d in (opts.auto_backup, opts.auto_backup_start,
                                    opts.auto_backup_finish,
                                    opts.auto_backup_loop)
                        if d is not None and d is not False)
            if doors > 1:
                console.line("cmd.py : the --auto-backup family -- pick ONE "
                             "door per call ( --help )")
                return 2
            riders = (opts.run or opts.intract is not None
                      or opts.grep is not None or opts.message is not None
                      or opts.setup or opts.start or opts.tui or opts.live
                      or opts.no_upstream or opts.domagent_saw
                      or opts.suspend or opts.subsetup is not None
                      or opts.subkill is not None or opts.subclear is not None
                      or opts.bg is not None or opts.bg_log
                      or opts.merge is not None
                      or opts.new_todo is not None or opts.del_todo is not None
                      or opts.next_task or opts.set_task is not None
                      or opts.set_tasks or opts.set_all_tasks
                      or opts.del_task is not None or opts.add_note is not None
                      or opts.view_notes is not None
                      or opts.del_note is not None or opts.reset_notes
                      or opts.algo_read is not None or opts.algo_get is not None
                      or opts.algo_list is not None or opts.algo_fields
                      or opts.algo_set is not None or opts.algo_new is not None
                      or opts.algo_append is not None or opts.algo_del is not None
                      or opts.algo_bulk or opts.algo_check
                      or opts.fleet_status)
            if riders:
                console.line("cmd.py : the --auto-backup family rides ALONE "
                             "( --help )")
                return 2
            if opts.auto_backup is not None and opts.auto_backup < 5:
                console.line("cmd.py : --auto-backup=<secs> needs >= 5 "
                             "( --help )")
                return 2
        # THE 4d2ed4d REDIRECT : the wrapper 's baked seat lands as the
        # --subagent spelling ( the agent never types it )
        if seat is not None and opts.subagent is None:
            opts.subagent = seat
        log = (CommandLog(Path(opts.subagent).resolve() / SUBAGENT_LOG)
               if opts.subagent is not None else CommandLog())
        if opts.no_log:                       # the 4d6f11a ask : the quiet twin
            log = NullCommandLog()
        app = App(console, log)
        return app.dispatch(opts)
    except KeyboardInterrupt:
        CHILDREN.kill_all()        # the chat ask : ONE ^C -- every spawned
        time.sleep(0.1)            # child 's WHOLE group dies ( the grace
        CHILDREN.kill_all()        # closes the spawn-window race )
        console.line("( ^C -- every child killed )")
        try:
            CommandLog().append("interrupted -- every child killed ( the "
                                "one-^C sweep ) , the fleet stopped mid-run")
        except Exception:
            pass
        sys.stdout.flush()
        os._exit(130)          # never hang the terminal on a stubborn child
    except BrokenPipeError:
        # the reader closed the pipe ( ` | head ` ) : a quiet death -- the
        # traceback spam dies with it , os._exit skips the exit-time flush
        # that would re-raise on the already-broken stream
        try:
            os.dup2(os.open(os.devnull, os.O_WRONLY), 1)
            os.dup2(os.open(os.devnull, os.O_WRONLY), 2)
        except Exception:
            pass
        os._exit(0)


if __name__ == "__main__":
    sys.exit(main())

        