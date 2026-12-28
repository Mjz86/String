# the strategic OOM breakdown ( the author 's 38631f1 + 6a34f93 ask :
# " add cmake to the setup , and using precompiled headers precompile
# the import_std_ , the graph lib and others , and compile the fuzz
# headers , then link em ... all these should b in the graph test/build
# folder ... the goal is to break the OOM down strategically " ) .
#
# THE BREAKDOWN , measured on the 7-GB box : the one-TU battery pays
# the lib parse + EVERY suite 's template instantiation in one process
# ( the OOM -- killed cc1plus even WITH the pch ) . THE LAYERS :
#   1. pch_graph.hpp = import_std_.hpp + alllib_import.hpp -- the lib
#      precompiled ONCE ( target_precompile_headers ) .
#   2. every suite = its OWN TU riding the pch ( the suites are the
#      OOM together , each is small alone ) .
#   3. ctest IS the battery runner ( add_test per suite -- the one
#      aggregate TU never exists again ) .
#   4. the fuzz campaign rides the pch ( the monolith fits with it ;
#      the seat-family split is the follow-up if a box still starves ) .
#
# the build door :  cmake -S mjz_lib/graph/test -B mjz_lib/graph/test/build
#                   cmake --build mjz_lib/graph/test/build -j2
# the battery door :  ctest --test-dir mjz_lib/graph/test/build
# every artifact lands in the build folder ( the .gitignore line ) .
# THE DEBUG LANES : -DMJZ_DEBUG_LANES=ON ( the default ) rides
# MJZ_IN_DEBUG_MODE + _GLIBCXX_ASSERTIONS -- the standing fuzz shape .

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
# exist there ) . THE CLANG STDLIB PIN ( the 23.1.8 catch ) : the
# official LLVM tarballs BUNDLE libc++ -- -fexperimental-library can
# flip the stdlib there while the repo expects the system libstdc++ (
# the import_std_ chain , the _GLIBCXX_ASSERTIONS lane ) -- the flag
# is dropped + -stdlib=libstdc++ pinned explicitly ( -DMJZ_STDLIB=
# libc++ for the deliberate libc++ lane ) .
set(MJZ_STDLIB "libstdc++" CACHE STRING "the stdlib face ( libstdc++ | libc++ )")
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  add_compile_options(/W4 /permissive- /EHsc)
else()
  add_compile_options(
    -march=native -Wall -Wextra -Walloca -Wcast-align -Wcast-qual
    -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion
    -Wenum-conversion -Wfloat-equal -Wformat-signedness -Wformat=2
    -Wmismatched-tags -Wmultichar -Wnon-virtual-dtor -Woverloaded-virtual
    -Wpointer-arith -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla
    -Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-fmax-errors=30)
  else()
    add_compile_options(-ferror-limit=30 -stdlib=${MJZ_STDLIB})
    # THE LINK FACE TOO ( the libc++ round 's own trap ) : the compile
    # flag does NOT ride the link step -- the objects carry libc++
    # symbols while the linker binds libstdc++ = the undefined
    # std::__1::... rain . the pin rides both faces .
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
# probe fails the CONFIGURE with the plain words instead .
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
  message(FATAL_ERROR
    " the stdlib is too old for the repo 's constexpr-vector lanes : the "
    "system libstdc++ cannot constexpr-evaluate std::vector::resize "
    "( libstdc++ < 13 -- the classic WSL gcc-12 face ) . LLVM 23 is NOT "
    "the problem -- clang rides whatever libstdc++ it finds . THE CURE : "
    "install a newer g++ ( sudo apt install g++-14 or the toolchain PPA ) "
    "-- clang picks the NEWEST installed gcc 's libstdc++ automatically "
    "-- or pass -DMJZ_STDLIB=libc++ for the bundled lane ." )
endif()

enable_testing()

# ---- the pch layer : import_std_ + the whole lib , precompiled once .
set(PCH_HEADER ${CMAKE_CURRENT_BINARY_DIR}/pch_graph.hpp)
file(WRITE ${PCH_HEADER}
     "#include \"${CMAKE_CURRENT_SOURCE_DIR}/../../import_std_.hpp\"\n"
     "#include \"${CMAKE_CURRENT_SOURCE_DIR}/../../alllib_import.hpp\"\n")

set(BUILD_TU_DIR ${CMAKE_CURRENT_BINARY_DIR}/tus)
file(MAKE_DIRECTORY ${BUILD_TU_DIR})

# THE FOUNDATION : one static lib owns the pch ( ~2 GB ) , every
# consumer REUSE_FROM it -- cmake writes the pch PER TARGET otherwise
# ( 19 copies blew the disk : the one-pch rule is load-bearing ) .
add_library(pch_foundation STATIC)
target_link_libraries(pch_foundation PUBLIC Threads::Threads)
target_include_directories(pch_foundation PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/../.. ${CMAKE_CURRENT_SOURCE_DIR})
target_precompile_headers(pch_foundation PRIVATE ${PCH_HEADER})
file(WRITE ${BUILD_TU_DIR}/pch_foundation.cpp
     "#include \"${PCH_HEADER}\"\nint mjz_pch_foundation_() { return 0; }\n")
target_sources(pch_foundation PRIVATE ${BUILD_TU_DIR}/pch_foundation.cpp)

function(mjz_tu_target name)
  add_executable(${name} ${BUILD_TU_DIR}/${name}.cpp)
  target_link_libraries(${name} PRIVATE pch_foundation)
  target_precompile_headers(${name} REUSE_FROM pch_foundation)
endfunction()

# ---- the battery : every suite its own TU , ctest the runner ----
set(MJZ_SUITES
    ssa_test
    csr_transform_test
    div_magic_test
    ssa_destruct_test
    ssa_unpack_test
    ssa_opt_test
    opt_kernels_test
    instantiate_check
    named_edge_test
    graph_kernels_test
    uvec_test
    lca_test
    ring_test
    deps_family_probe
    scc_order_probe
    graph_user
    graph_users)
foreach(suite IN LISTS MJZ_SUITES)
  # the two entries whose names differ from the run_<suite> pattern .
  if(suite STREQUAL "graph_user")
    set(entry "run_graph_user(true)")
  elseif(suite STREQUAL "graph_users")
    set(entry "run_graph_users_suite()")
  else()
    set(entry "run_${suite}()")
  endif()
  file(WRITE ${BUILD_TU_DIR}/${suite}.cpp
       "#include \"${CMAKE_CURRENT_SOURCE_DIR}/${suite}.hpp\"\n"
       "int main() { return mjz::graph_ns::test_ns::${entry}; }\n")
  mjz_tu_target(${suite})
  add_test(NAME ${suite} COMMAND ${suite})
endforeach()

# ---- the fuzz campaign : the monolith TU rides the pch ( fits ) ----
file(WRITE ${BUILD_TU_DIR}/fuzz.cpp
     "#include \"${CMAKE_CURRENT_SOURCE_DIR}/graph_fuzz.hpp\"\n"
     "int main() { return mjz::graph_ns::test_ns::run_graph_fuzz(); }\n")
mjz_tu_target(fuzz)

file(WRITE ${BUILD_TU_DIR}/fuzz_cli.cpp
     "#include \"${CMAKE_CURRENT_SOURCE_DIR}/graph_fuzz.hpp\"\n"
     "int main(int argc, char **argv) {\n"
     "  return mjz::graph_ns::test_ns::run_graph_fuzz(argc, argv);\n"
     "}\n")
mjz_tu_target(fuzz_cli)
