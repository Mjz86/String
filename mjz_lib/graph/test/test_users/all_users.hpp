/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
// the aggregate of the non-graph usage programs ( the other-components
// round over the NON-graph side of mjz_lib : allocs , threads , byte_str +
// formatting , the big-number / conversion / maths family , the tuple +
// utility family , the containers + lifetime + id family ) .
//
// running the whole set is including this header and calling
//   mjz::users_ns::run_test_users_suite ( )
// ( returns the number of failed programs -- 0 = everything passed ) .
//
// the include ORDER is load-bearing : usage_patchbay.hpp pre-defines
// MJZ_aggregate_tuple_workaround before any mjz include ( the knob is
// compile-order sensitive -- uintN.hpp and range_formatters.hpp pull
// aggregate_tuple.hpp themselves , so patchbay must ride FIRST or its
// aggregate faces stay compiled out ) . usage_aquarium.hpp needs the
// lifetimes trace knobs ( MJZ_DO_DEBUG_COUT + MJZ_WITH_iostream ) -- the
// pair rides here , BEFORE any lib include ( the knob order rule ) .
#ifndef MJZ_WITH_iostream
#define MJZ_WITH_iostream true
#endif
#ifndef MJZ_DO_DEBUG_COUT
#define MJZ_DO_DEBUG_COUT 1
#endif
//
// each header is also usable on its own : include just the one you want
// and call its run function .

#ifndef MJZ_USERS_all_users_FILE_
#define MJZ_USERS_all_users_FILE_

// clang-format off
// ( the include block is order-sensitive : the LLVM style would re-sort
// patchbay back to the middle and the aggregate dies on aggregate_ns_ )
#include "usage_patchbay.hpp" // FIRST ( the knob rule above )
#include "usage_aquarium.hpp"
#include "usage_bakery.hpp"
#include "usage_dumbwaiter.hpp"
#include "usage_observatory.hpp"
#include "usage_slotcar.hpp"
// clang-format on

namespace mjz::users_ns {

// returns the number of FAILED programs ( 0 = everything passed ) .
inline int run_test_users_suite() {
  struct user_t {
    const char *name;
    int (*run)();
  };
  const user_t users[] = {
      {"patchbay", [] { return run_patchbay(); }},
      {"slotcar", [] { return run_slotcar(); }},
      {"dumbwaiter", [] { return run_dumbwaiter(); }},
      {"bakery", [] { return run_bakery(); }},
      {"observatory", [] { return run_observatory(); }},
      {"aquarium", [] { return run_aquarium(); }},
  };
  int failed = 0;
  for (const user_t &u : users) {
    const int r = u.run();
    if (r) {
      failed++;
      std::printf("test users : PROGRAM FAILED : %s\n", u.name);
    }
  }
  std::printf("test users : %zu programs , %d failed\n",
              sizeof(users) / sizeof(users[0]), failed);
  return failed;
}

} // namespace mjz::users_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_all_users(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return mjz::users_ns::run_test_users_suite();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_USERS_all_users_FILE_
