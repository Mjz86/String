# THE NORMALIZED-MAIN BUILD ( the author 's 1b49d0d ask :
#   " make a TU per fuzz file , and NORMALIZE all 'main' functions of
#     the fuzzes and tests and users to be int
#     run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / , so
#     cmake can run them with a mnimal wrapper , put all the 3
#     includes that the graph lib has to one , and include it in the
#     PCHs " ) .
#
# THE SHAPE :
#   1. THE ONE INCLUDE : pch_all.hpp = the graph lib 's three include
#      faces in ONE header ( import_std_ + graph/alllib.hpp +
#      graph/opt/alllib.hpp ) . the pch_foundation precompiles
#      exactly it ( ONE target_precompile_headers entry , every
#      consumer REUSE_FROM it -- cmake writes the pch PER TARGET
#      otherwise , the 19-copies disk blow the 38631f1 round taught ) .
#      the whole test aggregate is deliberately NOT in the pch ( the
#      dd96ef2 heavy-ness ask : a whole-world pch made every rider TU
#      pay the world 's AST -- 4.3-GB peaks , ~5 min per target pair
#      on the 7-GB box ; the lib-only pch is the proven -j2 face ) .
#   2. THE RUNNABLE TABLE : run_mains.cmake lists every file that
#      carries a normalized main ( the fuzz seats , the test suites ,
#      the users ) ; every entry name derives from its path relative
#      to mjz_lib/graph with / spelled _ .
#   3. THE MINIMAL WRAPPER : one generated TU per table row --
#      the include + a 3-line main that forwards (argc,argv) to the
#      entry . every wrapper rides the pch ( the include is a guard
#      no-op on top of it , the TU stays self-sufficient without it ) .
#   4. ctest IS the runner : one test per target ( the fuzz seats
#      default to their own 200-iter campaigns , the suites + users
#      to their own batteries ) .
#   5. the monolith campaign stays : test_graph_fuzz ( the old
#      fuzz_cli ) -- graph_fuzz.hpp 's own entry , the byte-identical
#      stream .
#
# THE BREAKDOWN , measured on the 7-GB box ( the 38631f1 + 6a34f93
# asks : " the goal is to break the OOM down strategically " ) : the
# one-TU battery paid the lib parse + EVERY suite 's template
# instantiation in one process ( the OOM -- killed cc1plus even WITH
# the pch ) . now every runnable pays only ITS OWN instantiation .
#
# the build door :  cmake -S mjz_lib/graph/test -B mjz_lib/graph/test/build
#                   cmake --build mjz_lib/graph/test/build -j2
# the battery door :  ctest --test-dir mjz_lib/graph/test/build
#   ( -R test_ssa_test one suite , -R test_graph_fuzz_ the seat fleet )
# every artifact lands in the build folder ( the .gitignore line ) .
# THE DEBUG LANES : -DMJZ_DEBUG_LANES=ON ( the default ) rides
# MJZ_IN_DEBUG_MODE + the stdlib 's assertions -- the standing fuzz
# shape .

cmake_minimum_required(VERSION 3.20)
project(mjz_graph_tests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

option(MJZ_DEBUG_LANES "MJZ_IN_DEBUG_MODE + _GLIBCXX_ASSERTIONS" ON)

# the repo 's own flag face -- THE CROSS-PLATFORM SHAPE ( the author 's
# 1cd0714 ask : build + fuzz on wsl AND win ) : the GNU / Clang arm
# rides the IMPORTANT list ( the g++ spelling , clang accepts it ) ,
# the MSVC arm its own minimal set ( the -W / -march faces do not
# exist there ) . THE STDLIB PIN ( the 23.1.8 catch ) : the official
# LLVM tarballs BUNDLE libc++ -- -fexperimental-library can flip the
# stdlib there while the repo expects the system libstdc++ ( the
# import_std_ chain , the _GLIBCXX_ASSERTIONS lane ) . the pin rides
# BOTH faces ( the compile + the link -- the libc++ round 's own trap
# : the compile flag does NOT ride the link step ) :
#   -DMJZ_STDLIB=libc++  the bundled lane ( the author 's win box ,
#                        the LLVM-tarball route -- the 1b49d0d form )
#   -DMJZ_STDLIB=libstdc++ ( the default ) the system lane .
set(MJZ_STDLIB "libstdc++" CACHE STRING "the stdlib face ( libstdc++ | libc++ )")
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  add_compile_options(/W4 /permissive- /EHsc)
else()
  # -O2 ( the strict gates ' own face , no NDEBUG -- the debug lanes
  # below stay armed ) : the fleet is 450+ TUs now and the no-build-
  # type default ( -O0 ) emits every inline function as its own COMDAT
  # section -- ~65 MB per object , ~50 GB the fleet . at -O2 the
  # objects ride the repo 's historical strict-lane shape .
  add_compile_options(
    -O2
    -march=native -Wall -Wextra -Walloca -Wcast-align -Wcast-qual
    -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion
    -Wenum-conversion -Wfloat-equal -Wformat-signedness -Wformat=2
    -Wmismatched-tags -Wmultichar -Wnon-virtual-dtor -Woverloaded-virtual
    -Wpointer-arith -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla
    -Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor)
  # THE STDLIB PIN ( clang-only spelling : g++ has no -stdlib flag ) +
  # THE LINK FACE TOO ( the libc++ round 's own trap ) : the compile
  # flag does NOT ride the link step -- the objects carry libc++
  # symbols while the linker binds libstdc++ = the undefined rain .
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-stdlib=${MJZ_STDLIB})
    add_link_options(-stdlib=${MJZ_STDLIB})
  endif()
endif()

if(MJZ_DEBUG_LANES)
  add_compile_definitions(MJZ_IN_DEBUG_MODE=1)
  # the bounds lane rides the stdlib 's own face ( the same macro on
  # both sides of -stdlib : the glibcxx lane under libstdc++ , the
  # hardening lane under libc++ -- the self-contained tarball route ) .
  if(MJZ_STDLIB STREQUAL "libc++")
    add_compile_definitions(_LIBCPP_ASSERTIONS=1)
  else()
    add_compile_definitions(_GLIBCXX_ASSERTIONS=1)
  endif()
endif()

find_package(Threads REQUIRED)

# ---- THE CONSTEXPR-VECTOR PROBE ( the author 's WSL catch : clang-23
# + the system libstdc++ 12 ) : the repo 's constexpr pins ride
# std::vector 's constexpr support ( P1004 / P2605 -- libstdc++ >= 13 )
# . an older libstdc++ dies inside vector::resize with a 60-line
# constant-expression backtrace that reads like a compiler bug . THIS
# probe names the true cause at configure time ( the 1b49d0d form :
# a STATUS line , the suites fail loudly at build time anyway ) .
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/cxv_probe.cpp
     "#include <vector>\n"
     "constexpr bool cxv_probe_() {\n"
     "  std::vector<unsigned long> v{};\n"
     "  v.resize(6);\n"
     "  return v.size() == 6;\n"
     "}\n"
     "static_assert(cxv_probe_());\n"
     "int main() { return 0; }\n")
try_compile(MJZ_CONSTEXPR_VECTOR ${CMAKE_CURRENT_BINARY_DIR}/cxv_probe
            SOURCES ${CMAKE_CURRENT_BINARY_DIR}/cxv_probe.cpp)
if(NOT MJZ_CONSTEXPR_VECTOR)
  message(STATUS
    " FATAL_ERROR the stdlib is too old for the repo 's constexpr-vector lanes : the "
    "system libstdc++ cannot constexpr-evaluate std::vector::resize "
    "( libstdc++ < 13 -- the classic WSL gcc-12 face ) . LLVM 23 is NOT "
    "the problem -- clang rides whatever libstdc++ it finds . THE CURE : "
    "install a newer g++ ( sudo apt install g++-14 or the toolchain PPA ) "
    "-- clang picks the NEWEST installed gcc 's libstdc++ automatically "
    "-- or pass -DMJZ_STDLIB=libc++ for the bundled lane ." )
endif()

enable_testing()

# ---- THE ONE INCLUDE ( the 1b49d0d ask : " put all the 3 includes
# that the graph lib has to one , and include it in the PCHs " ) :
# pch_all.hpp = import_std_ + graph/alllib.hpp + graph/opt/alllib.hpp
# + graph/test/alllib.hpp . precompiled ONCE , every TU rides it .
set(PCH_ALL ${CMAKE_CURRENT_SOURCE_DIR}/pch_all.hpp)
set(MJZ_GRAPH_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

set(BUILD_TU_DIR ${CMAKE_CURRENT_BINARY_DIR}/tus)
file(MAKE_DIRECTORY ${BUILD_TU_DIR})

# THE FOUNDATION : one static lib owns the pch , every consumer
# REUSE_FROM it ( the one-pch rule is load-bearing ) .
add_library(pch_foundation STATIC)
target_link_libraries(pch_foundation PUBLIC Threads::Threads)
target_include_directories(pch_foundation PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/../.. ${CMAKE_CURRENT_SOURCE_DIR})
target_precompile_headers(pch_foundation PRIVATE ${PCH_ALL})
file(WRITE ${BUILD_TU_DIR}/pch_foundation.cpp
     "#include \"${PCH_ALL}\"\nint mjz_pch_foundation_() { return 0; }\n")
target_sources(pch_foundation PRIVATE ${BUILD_TU_DIR}/pch_foundation.cpp)

# ---- THE MINIMAL WRAPPER ( the 1:1 shape ) : one TU per table row --
# the include + a 3-line main forwarding (argc,argv) to the normalized
# entry . the entry ( and the target + the test name ) derive from the
# path relative to mjz_lib/graph with / spelled _ :
#   test/graph_fuzz/dom/s01_dominators_from_entries.hpp
#     -> run_test_graph_fuzz_dom_s01_dominators_from_entries
function(mjz_run_target rel)
  string(REPLACE "/" "_" slug "${rel}")
  string(REGEX REPLACE "\\.hpp$" "" slug "${slug}")
  file(WRITE ${BUILD_TU_DIR}/${slug}.cpp
       "// generated : the minimal wrapper ( the author 's 1b49d0d ask ) .\n"
       "#include \"${MJZ_GRAPH_DIR}/${rel}\"\n"
       "int main(int argc, char **argv) {\n"
       "  return mjz::graph_ns::test_ns::run_${slug}(argc, argv);\n"
       "}\n")
  add_executable(${slug} ${BUILD_TU_DIR}/${slug}.cpp)
  target_link_libraries(${slug} PRIVATE pch_foundation)
  target_precompile_headers(${slug} REUSE_FROM pch_foundation)
  # THE PIPELINE = THE AGGREGATE TU ( the battery + the fuzz windows in
  # one process , the run-everything face ) -- the same shape the OOM
  # broke down . it is EXCLUDE_FROM_ALL : build it ALONE when wanted
  # ( cmake --build ... --target test_pipeline -j1 ) , the per-suite
  # rows r the battery door .
  if(slug STREQUAL "test_pipeline")
    set_target_properties(${slug} PROPERTIES EXCLUDE_FROM_ALL TRUE)
  endif()
  add_test(NAME ${slug} COMMAND ${slug})
  # the belt : a hung seat ( or a live app under a bad flag ) must
  # not sit on the battery forever .
  set_tests_properties(${slug} PROPERTIES TIMEOUT 1800)
  # THE INTERACTIVE RACE : the tui_inter suite 's piped apps carry the
  # KNOWN run_piped settle-starvation race ( w9_a/b/c , the 37th 's
  # ledger ) -- under ctest -j2 load the small-settle arms starve .
  # serial ( RUN_SERIAL ) + the settle >= 30 spell = the green face .
  if(slug STREQUAL "test_graph_users_tui_inter_tui_inter_apps")
    set_tests_properties(${slug} PROPERTIES RUN_SERIAL TRUE)
  endif()
endfunction()

# ---- THE RUNNABLE TABLE : every fuzz seat + test suite + user with
# its normalized main ( hand-maintained -- a NEW fuzz seat owes its
# entry + its line there the same session ) .
include(${CMAKE_CURRENT_SOURCE_DIR}/run_mains.cmake)

# ---- THE BATCHES ( the author 's 6d72421 ask : " you dont need to
# hve a 1-to-1 mapp , batch many headers and compile the batches ! ,
# try to pick the most fit batch size " ) . the per-file TUs paid the
# pch load + the link PER FILE ( ~9.4 s/TU x 452 ) ; the batch shape
# pays it once per NATURAL GROUP -- the group whose members already
# co-exist in one TU ( the fuzz families inside the monolith , the
# graph_users root inside graph_users.hpp , every competition fleet
# inside its judge TU , test_users inside all_users.hpp ) :
#   * graph_fuzz/<family>/     -> one batch per family ( ~26 TUs )
#   * graph_users/<comp>/<agent>/ -> one batch per agent ( the judges '
#                                  own TU granularity -- the whole-comp
#                                  batches OOM 'd at -j2 , ~34 TUs )
#   * graph_users/*.hpp        -> one batch ( the old aggregate TU )
#   * test_users/...           -> one batch ( THE KNOB-LOCKED TU :
#                                  patchbay rides first , no pch )
#   * test/*.hpp               -> STAY 1:1 ( the OOM boundary : the
#     one-TU 17-suite battery is the OOM this build exists to break
#     down -- the suites never batch ; the fuzz monolith keeps its
#     own target too , the byte-identical campaign )
function(mjz_slug_of rel out)
  string(REPLACE "/" "_" s "${rel}")
  string(REGEX REPLACE "\\.hpp$" "" s "${s}")
  set(${out} ${s} PARENT_SCOPE)
endfunction()

# the batch key of a table row
function(mjz_batch_key rel out)
  set(k "1:1")
  if(rel MATCHES "^test/graph_fuzz/([^/]+)/")
    set(k "fuzz:${CMAKE_MATCH_1}")
  elseif(rel MATCHES "^test/graph_users/([^/]+)/([^/]+)/")
    # THE AGENT BATCH ( the memory fit , the 6d72421 lesson ) : the
    # whole-competition batches ( the wonder comp = 42 files ) OOM 'd
    # cc1plus at -j2 -- the judges ' own granularity was the PER-AGENT
    # TU , and that is the fit ( 4-8 files a batch ) .
    set(k "agent:${CMAKE_MATCH_1}/${CMAKE_MATCH_2}")
  elseif(rel MATCHES "^test/graph_users/([^/]+)/")
    # the competition-level runners ( the frames / apps doors ) ride
    # 1:1 -- they r the comp 's own front doors .
    set(k "1:1")
  elseif(rel MATCHES "^test/graph_users/")
    set(k "users:root")
  elseif(rel MATCHES "^test/test_users/")
    set(k "tusers:all")
  endif()
  set(${out} ${k} PARENT_SCOPE)
endfunction()

# one batch TU over a set of table rows
function(mjz_batch_target key)
  set(rows "${ARGN}")
  list(LENGTH rows n)
  if(key STREQUAL "1:1" OR n EQUAL 1)
    foreach(rel IN LISTS rows)
      mjz_run_target(${rel})
    endforeach()
    return()
  endif()
  # the batch slug : test_<group-path-with-/-as-_>
  string(REPLACE ":" ";" kv "${key}")
  list(GET kv 1 group)
  if(key MATCHES "^fuzz:")
    set(slug "test_graph_fuzz_${group}")
  elseif(key MATCHES "^agent:")
    string(REPLACE "/" "_" gslug "${group}")
    set(slug "test_graph_users_${gslug}_all")
  elseif(key MATCHES "^users:root")
    set(slug "test_graph_users_all")
  else()
    set(slug "test_test_users_all")
  endif()
  # THE KNOB-LOCKED BATCH : test_users -- patchbay rides FIRST ( the
  # aggregate 's own knob order ) + no pch ( the knob is compile-order
  # sensitive , the pch bakes the lib at the default ) .
  set(no_pch FALSE)
  if(key STREQUAL "tusers:all")
    set(no_pch TRUE)
    list(REMOVE_ITEM rows "test/test_users/usage_patchbay.hpp")
    list(INSERT rows 0 "test/test_users/usage_patchbay.hpp")
  endif()
  set(inc "")
  set(calls "")
  foreach(rel IN LISTS rows)
    mjz_slug_of("${rel}" s)
    string(APPEND inc "#include \"${MJZ_GRAPH_DIR}/${rel}\"\n")
    string(APPEND calls "  rc |= mjz::graph_ns::test_ns::run_${s}(argc, argv);\n")
  endforeach()
  file(WRITE ${BUILD_TU_DIR}/${slug}.cpp
       "// generated : the batch wrapper ( the author 's 6d72421 ask :\n"
       "// batch many headers per TU , the natural groups ) . every row\n"
       "// 's normalized main runs in order , the exit codes OR .\n"
       "${inc}"
       "int main(int argc, char **argv) {\n"
       "  int rc = 0;\n"
       "${calls}"
       "  return rc;\n"
       "}\n")
  add_executable(${slug} ${BUILD_TU_DIR}/${slug}.cpp)
  target_link_libraries(${slug} PRIVATE pch_foundation)
  if(NOT no_pch)
    target_precompile_headers(${slug} REUSE_FROM pch_foundation)
  endif()
  add_test(NAME ${slug} COMMAND ${slug})
  set_tests_properties(${slug} PROPERTIES TIMEOUT 3600)
  if(slug STREQUAL "test_graph_users_tui_inter_all")
    set_tests_properties(${slug} PROPERTIES RUN_SERIAL TRUE)
  endif()
  # the individual rows r built inside the batch -- their own 1:1
  # targets r NOT generated ( the batch IS their TU ) .
  set_property(GLOBAL APPEND PROPERTY MJZ_BATCHED_ROWS ${rows})
endfunction()

# group the table rows by batch key
set(MJZ_KEYS "")
foreach(rel IN LISTS MJZ_RUN_MAINS)
  mjz_batch_key("${rel}" k)
  list(APPEND MJZ_KEYS "${k}")
  list(APPEND ROWS_OF_${k} "${rel}")
endforeach()
list(REMOVE_DUPLICATES MJZ_KEYS)
foreach(k IN LISTS MJZ_KEYS)
  mjz_batch_target(${k} ${ROWS_OF_${k}})
endforeach()
