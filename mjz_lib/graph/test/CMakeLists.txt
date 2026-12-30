# THE NORMALIZED-MAIN + STABLE-PCH BUILD ( the author 's 1b49d0d +
# 6d72421 + 0e3ee71 asks :
#   " make a TU per fuzz file , and NORMALIZE all 'main' functions of
#     the fuzzes and tests and users to be int
#     run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / , so
#     cmake can run them with a mnimal wrapper , put all the 3
#     includes that the graph lib has to one , and include it in the
#     PCHs " ... " you dont need to hve a 1-to-1 mapp , batch many
#     headers and compile the batches ! " ... " cnake was unusable
#     becuse the targets were hunderss and if the monolith took 8Gb
#     and ran in 20min , they would take 1GB ( maybe more or less )
#     but run in an hour " ... " import std lib .hpp is the most
#     stable header as it only includes std , second is the marcos
#     headers , so have that b a seperated pch " ) .
#
# THE SHAPE :
#   1. THE STABLE PCH : pch_std = import_std_.hpp + all_macors.hpp --
#      the two most stable headers , precompiled ONCE , every batch
#      rides it . THE LIB IS NOT PRECOMPILED ( the whole-lib pch was
#      the memory hog + the invalidation cascade ; each batch parses
#      the lib on top of the stable layer , amortized over the whole
#      group ) .
#   2. THE RUNNABLE TABLE : run_mains.cmake lists every file that
#      carries a normalized main ( the fuzz seats , the test suites ,
#      the users ) ; every entry name derives from its path relative
#      to mjz_lib/graph with / spelled _ .
#   3. THE COARSE BATCHES : ~18 targets ( was 118 , was 452 ) -- one
#      TU per NATURAL GROUP ( the seats , the users root , each
#      competition fleet , the knob-locked test_users batch , the
#      suites in chunks of 4 ) , the group 's mains called in table
#      order , argv forwarded . the special doors stay 1:1 ( the fuzz
#      monolith , the excluded pipeline aggregate , the compiler
#      worlds ) .
#   4. THE HEAVY CHAIN : the big batch TUs serialize behind each other
#      ( add_dependencies ) -- at most ONE heavy compile at a time ,
#      the light chunks parallelize around it , -j2 never pairs two
#      heavies ( the 49th 's whole-comp OOM lesson ) .
#   5. ctest IS the runner : one test per target .
#
# the build door :  cmake -S mjz_lib/graph/test -B mjz_lib/graph/test/build
#                   cmake --build mjz_lib/graph/test/build -j2
# the battery door :  ctest --test-dir mjz_lib/graph/test/build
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

# ---- THE STABLE PCH ( the author 's ruling : " import std lib .hpp is
# the most stable header as it only includes std , second is the marcos
# headers , so have that b a seperated pch " ) : pch_std =
# import_std_.hpp + all_macors.hpp -- the two most stable headers in
# the repo , precompiled ONCE , every batch TU rides it . THE LIB IS
# DELIBERATELY NOT PRECOMPILED ANYMORE : the whole-lib pch was the
# memory hog ( the author 's box died on it -- " if the monolith took
# 8Gb ... they would take 1GB " ; the 320-MB pch artifact + the lib 's
# AST resident in every TU ) and the invalidation cascade ( every lib
# touch = the pch rebuild + every target ) . now a lib touch rebuilds
# only the batch TUs , each parsing the lib on top of the stable layer
# ( ~10 s at -O2 -- the batch shape amortizes it over its whole group )
# . a knob-predefining TU conflicts with the precompiled all_macors (
# the #ifndef guards fire inside the pch ) -- the knob-locked rows ride
# WITHOUT the pch ( see MJZ_NO_PCH_ROWS ) .
set(MJZ_GRAPH_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(MJZ_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../..)

set(BUILD_TU_DIR ${CMAKE_CURRENT_BINARY_DIR}/tus)
file(MAKE_DIRECTORY ${BUILD_TU_DIR})

add_library(pch_std STATIC)
target_link_libraries(pch_std PUBLIC Threads::Threads)
target_include_directories(pch_std PUBLIC
  ${MJZ_LIB_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_precompile_headers(pch_std PRIVATE
  ${MJZ_LIB_DIR}/import_std_.hpp ${MJZ_LIB_DIR}/all_macors.hpp)
file(WRITE ${BUILD_TU_DIR}/pch_std.cpp
     "#include \"${MJZ_LIB_DIR}/import_std_.hpp\"\n"
     "#include \"${MJZ_LIB_DIR}/all_macors.hpp\"\n"
     "int mjz_pch_std_() { return 0; }\n")
target_sources(pch_std PRIVATE ${BUILD_TU_DIR}/pch_std.cpp)

# ---- THE COARSE BATCHES ( the author 's 0e3ee71 ruling : " cnake was
# unusable becuse the targets were hunderss and if the monolith took
# 8Gb and ran in 20min , they would take 1GB ( maybe more or less )
# but run in an hour " -- the per-target lib reparse x 118 targets was
# the tax ; the monolith amortized everything ) . THE FIX : few BIG
# batches -- every group whose members already co-exist in one TU ,
# ONE target per group , the group 's normalized mains called in table
# order ( argv forwarded , the exit codes OR ) :
#   * the 156 fuzz seats           -> ONE batch ( the monolith shape )
#   * the suites ( test/*.hpp )    -> chunks of 4 ( the all-17
#                                     aggregate is the historical OOM )
#   * graph_users/*.hpp ( 61 )     -> ONE batch ( the old aggregate )
#   * each competition fleet       -> ONE batch each ( the judge TU
#                                     shape )
#   * test_users/ ( 17 )           -> ONE batch , NO pch ( the knobs )
#   * the special doors stay 1:1 : the fuzz monolith ( the
#     byte-identical campaign ) , the pipeline ( EXCLUDE_FROM_ALL ,
#     the run-everything aggregate = the OOM face ) , minijz + optz
#     ( the compiler worlds ) . aes/alllib carry no TU ( the table 's
#     own no-TU list ) .
# ~18 targets total ( was 118 ) .
function(mjz_slug_of rel out)
  string(REPLACE "/" "_" s "${rel}")
  string(REGEX REPLACE "\\.hpp$" "" s "${s}")
  set(${out} ${s} PARENT_SCOPE)
endfunction()

function(mjz_batch_target slug)
  set(rows "${ARGN}")
  list(LENGTH rows n)
  set(no_pch FALSE)
  if(slug STREQUAL "test_test_users_all")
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
       "// generated : the coarse batch wrapper ( the author 's 0e3ee71\n"
       "// ruling : few big batches , one TU per natural group ) . the\n"
       "// group 's normalized mains run in table order , argv forwarded ,\n"
       "// the exit codes OR .\n"
       "${inc}"
       "int main(int argc, char **argv) {\n"
       "  int rc = 0;\n"
       "${calls}"
       "  return rc;\n"
       "}\n")
  add_executable(${slug} ${BUILD_TU_DIR}/${slug}.cpp)
  target_link_libraries(${slug} PRIVATE pch_std)
  if(NOT no_pch)
    target_precompile_headers(${slug} REUSE_FROM pch_std)
  endif()
  add_test(NAME ${slug} COMMAND ${slug})
  set_tests_properties(${slug} PROPERTIES TIMEOUT 3600)
endfunction()

# ---- THE RUNNABLE TABLE : every fuzz seat + test suite + user with
# its normalized main ( hand-maintained -- a NEW fuzz seat owes its
# entry + its line there the same session ) .
include(${CMAKE_CURRENT_SOURCE_DIR}/run_mains.cmake)

# the rows that keep their own door ( NOT batched ) .
set(MJZ_SOLO_ROWS
  test/graph_fuzz.hpp      # the monolith campaign ( byte-identical )
  test/pipeline.hpp        # the run-everything aggregate ( below )
  test/minijz_compiler.hpp # the compiler world
  test/optz_compiler.hpp)  # the compiler world

# ---- the 1:1 door for the special rows .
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
  target_link_libraries(${slug} PRIVATE pch_std)
  target_precompile_headers(${slug} REUSE_FROM pch_std)
  # THE PIPELINE = THE AGGREGATE TU ( the battery + the fuzz windows in
  # one process , the run-everything face ) -- the same shape the OOM
  # broke down . it is EXCLUDE_FROM_ALL : build it ALONE when wanted
  # ( cmake --build ... --target test_pipeline -j1 ) .
  if(slug STREQUAL "test_pipeline")
    set_target_properties(${slug} PROPERTIES EXCLUDE_FROM_ALL TRUE)
  endif()
  add_test(NAME ${slug} COMMAND ${slug})
  set_tests_properties(${slug} PROPERTIES TIMEOUT 3600)
endfunction()
foreach(rel IN LISTS MJZ_SOLO_ROWS)
  mjz_run_target(${rel})
endforeach()

# ---- the grouping : collect the table rows into the coarse lists .
set(MJZ_SEAT_ROWS "")
set(MJZ_SUITE_ROWS "")
set(MJZ_USERS_ROOT_ROWS "")
set(MJZ_TUSERS_ROWS "")
set(MJZ_COMPS "")
foreach(rel IN LISTS MJZ_RUN_MAINS)
  if(rel MATCHES "^test/graph_fuzz/")
    list(APPEND MJZ_SEAT_ROWS "${rel}")
  elseif(rel MATCHES "^test/test_users/")
    list(APPEND MJZ_TUSERS_ROWS "${rel}")
  elseif(rel MATCHES "^test/graph_users/([^/]+)/")
    set(comp "${CMAKE_MATCH_1}")
    list(APPEND MJZ_COMP_ROWS_OF_${comp} "${rel}")
    list(APPEND MJZ_COMPS "${comp}")
  elseif(rel MATCHES "^test/graph_users/")
    list(APPEND MJZ_USERS_ROOT_ROWS "${rel}")
  elseif(rel IN_LIST MJZ_SOLO_ROWS)
    # the special doors above
  else()
    list(APPEND MJZ_SUITE_ROWS "${rel}")
  endif()
endforeach()
list(REMOVE_DUPLICATES MJZ_COMPS)
list(SORT MJZ_COMPS)

# ---- the batches .
# THE SEATS in 3 chunks ( the memory objective : one 156-seat TU peaks
# near the whole box -- the author 's " half of it " target wants the
# seat fleet under ~2 GB a TU ; 3 x ~52 seats measures there ) .
list(LENGTH MJZ_SEAT_ROWS MJZ_SEAT_N)
set(seat_i 0)
set(seat_group 0)
while(seat_i LESS MJZ_SEAT_N)
  set(seat_chunk "")
  math(EXPR seat_hi "${seat_i} + 51")
  if(seat_hi GREATER_EQUAL MJZ_SEAT_N)
    math(EXPR seat_hi "${MJZ_SEAT_N} - 1")
  endif()
  foreach(j RANGE ${seat_i} ${seat_hi})
    list(GET MJZ_SEAT_ROWS ${j} rel)
    list(APPEND seat_chunk "${rel}")
  endforeach()
  mjz_batch_target(test_graph_fuzz_seats_${seat_group} ${seat_chunk})
  list(APPEND MJZ_SEAT_BATCHES test_graph_fuzz_seats_${seat_group})
  math(EXPR seat_i "${seat_hi} + 1")
  math(EXPR seat_group "${seat_group} + 1")
endwhile()
mjz_batch_target(test_graph_users_all ${MJZ_USERS_ROOT_ROWS})
mjz_batch_target(test_test_users_all ${MJZ_TUSERS_ROWS})
foreach(comp IN LISTS MJZ_COMPS)
  mjz_batch_target(test_graph_users_${comp}_all ${MJZ_COMP_ROWS_OF_${comp}})
endforeach()

# the suites in chunks of 4 ( the all-17 aggregate is the OOM face ) .
list(LENGTH MJZ_SUITE_ROWS MJZ_SUITE_N)
set(group 0)
set(i 0)
while(i LESS MJZ_SUITE_N)
  set(chunk "")
  math(EXPR hi "${i} + 3")
  if(hi GREATER_EQUAL MJZ_SUITE_N)
    math(EXPR hi "${MJZ_SUITE_N} - 1")
  endif()
  foreach(j RANGE ${i} ${hi})
    list(GET MJZ_SUITE_ROWS ${j} rel)
    list(APPEND chunk "${rel}")
  endforeach()
  mjz_batch_target(test_suites_${group} ${chunk})
  math(EXPR i "${hi} + 1")
  math(EXPR group "${group} + 1")
endwhile()

# ---- THE HEAVY CHAIN ( not letting OOM win at -j2 ) : the big batch
# TUs serialize behind each other ( a dependency chain ) so at most ONE
# heavy compiles at a time -- the light suite chunks + the pch ride
# around them in parallel . ( The 49th 's whole-comp OOM was TWO heavy
# TUs concurrent under -j2 . )
set(MJZ_HEAVY_CHAIN
  test_graph_fuzz
  ${MJZ_SEAT_BATCHES}
  test_graph_users_all
  test_graph_users_tui_wonder_all
  test_graph_users_tui_lattice_all
  test_graph_users_tui_comp_all
  test_graph_users_tui_live_all
  test_graph_users_tui_idea_comp_all
  test_graph_users_tui_buddy_comp_all
  test_graph_users_tui_inter_all
  test_graph_users_tui_ssa_all
  test_graph_users_opt_all
  test_test_users_all)
set(prev "")
foreach(heavy IN LISTS MJZ_HEAVY_CHAIN)
  if(TARGET ${heavy})
    if(NOT prev STREQUAL "")
      add_dependencies(${heavy} ${prev})
    endif()
    set(prev ${heavy})
  endif()
endforeach()

# THE INTERACTIVE RACE : the tui_inter fleet 's piped apps carry the
# KNOWN run_piped settle-starvation race ( w9_a/b/c , the 37th 's
# ledger ) -- serial ( RUN_SERIAL ) at ctest time .
set_tests_properties(test_graph_users_tui_inter_all
  PROPERTIES RUN_SERIAL TRUE)
