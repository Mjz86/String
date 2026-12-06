# CONTINUE -- next-session state ( fix branch )

read this first , then ` git log --oneline -5 ` to see where we are .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix
- local fix is AHEAD of origin/fix by exactly the merge commit 682b9b3
  ( " merge upstream main ( cb5aa64 ... ) into fix " ) -- not pushed ( no
  credentials in this environment ) .
- upstream state at session end : origin/fix @ 62993c6 , origin/main @
  cb5aa64 ( now fully merged into fix ) , origin/old-vr5 @ b5e9225 (
  ancestor of fix , ignore it ) .
- the last step-loop closed clean : ` git fetch origin ` shows no commits
  in any origin branch that fix lacks .

## the standing session recipe ( keep following it )

1. ` git fetch origin `
2. if anything new on origin/fix or origin/main that fix lacks : inspect it
   hunk by hunk , merge , resolve conflicts keeping the fix-branch face (
   the callbacks , the index/size accessors , the explicit casts ) ,
   re-verify , commit , then GOTO 1 .
3. if nothing new : the loop is done , continue with the actual work .

## how to build + verify ( ~60 s compile , ~4 s per 200 iters )

```
# from the repo root , any driver that includes the aggregate works :
g++ -std=c++2a -Wall -Wextra -O2 -I. <driver>.cpp -o driver
./driver --iters 200 --seed 37393778082800 --quiet   # the log 's seed
./driver --iters 2000 --seed <fresh>                 # heavier pass
# expect : graph fuzz done : ... 0 fails  +  battery=0 fuzz=0
```

the driver shape ( the one this session used ) :

```cpp
#include "mjz_lib/graph/test/alllib.hpp"
#include <cstdio>
int main(int argc, char **argv) {
  const int battery = ::mjz::graph_ns::test_ns::run_all_graph_tests();
  const int fuzz = ::mjz::graph_ns::test_ns::run_graph_fuzz(argc, argv);
  std::printf("battery=%d fuzz=%d\n", battery, fuzz);
  return battery + fuzz;
}
```

## the current green state

- battery : 12 suites , 0 failed ( ssa , csr transform , div magic , ssa
  destruct , ssa opt , opt kernels , instantiate gate , uvec , named edge ,
  graph kernels , deps family probe , scc order probe )
- fuzz : 57 sections , seed 37393778082800 ( the uploaded log 's seed )
  and two fresh seeds all 0 fails ; div magic 0 fails .
- the uploaded fuzz log ( the 7z one ) matches this state exactly .

## open threads ( pick up here )

1. style parity sweep : move fix-only call sites of
   ` std::ranges::size ( x.range ( ) ) ` to ` x.node_count ( ) ` /
   ` x.edge_count ( ) ` ( the cb5aa64 accessors ) -- mechanical , but do it
   file by file with a fuzz run between batches .
2. add tests/graph_battery.cpp so the ` battery= / fuzz= ` pipeline lives
   in the repo ( see SESSION_SUMMARY.md ) .
3. the user 's standing asks ( from the commit history ) : write fuzz tests
   in fix br for each new func ; keep the zip max-compressed ( 7z ) for
   download ; keep checking upstream while long fuzz runs cook .

## style rules the repo wants ( do not drift )

modern , generic , ` version_v ` -templated , callback driven , index +
allocation optimized , constexpr ( MJZ_CX_FN ) , C++20 ranges / views ;
explicit casts for the ` requires ` probes ( the ` +uintlen_t ( ... ) `
unary-plus idiom ) ; pre-reserved vectors written through callbacks ;
no parameters that are trivial to compute inside the algo .

## note:
pull the https://github.com/Mjz86/String , we work on the fix branch , after each session you: commit  , step-loop: and if theere is somthing in upstream , inspect that and then after the correction , redo the step-loop until no upstream changes  come after corrections,  finish session with,  write a summary and continue file markdown , and zip everything in the repo including .git and zend zip 
context is in String/mjz_lib/graph/test/CONTINUE.md

write the code in repositories own style  , modern , generic , version_v, callback driven, index , allocation optimization , constexpr ,c++20 ranges and views , ect



clang++ -std=c++2a -O3   -g   -fconstexpr-steps=55555555 -fexperimental-library  -march=native   -Wall -Wextra  -Walloca -Wcast-align -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion -Wenum-conversion -Wfloat-equal -Wformat-signedness -Wformat=2 -Wmismatched-tags  -Wmultichar -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla -Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor  -ferror-limit=30       -lstdc++


## common pitfalls:
GCC ASAN+UBSAN make the constexpr path pointer math not work

MSVC RARELY MISCOMPILES with BIG binaries

the square braket is not rendered in ANSI display
