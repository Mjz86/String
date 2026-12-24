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
#ifndef MJZ_LIB_FILE_alllib_
#define MJZ_LIB_FILE_alllib_
#if 0
#error "meta files that should not be used:"
#include "alllib.hpp"
#include "alllib_import.hpp"
#include "choose_include_marco_.hpp"
#include "import_mjz_lib_.hpp"
#include "import_mjz_lib_.hppm"
#include "import_std_.hpp"
#include "import_std_.hppm"
#endif
#include "all_macors.hpp"
// file
#include "aggregate_tuple.hpp"
#include "asserts.hpp"
#include "id.hpp"
#include "include_externals.hpp"
#include "lifetimes.hpp"
#include "maths.hpp"
#include "memories.hpp"
#include "mjz_uintconv.hpp"
#include "optional_ref.hpp"
#include "outputs.hpp"
#include "packings.hpp"
#include "releasers.hpp"
#include "restricted_arguments.hpp"
#include "traits.hpp"
#include "tuple.hpp"
#include "uintN.hpp"
#include "uintdyn_impl.hpp"
#include "unordered_vector.hpp"
#include "user_include_context_.hpp"
#include "versions.hpp"

// folder

#if __has_include("aes.hpp")
#include "aes.hpp"
#endif
#if __has_include("ring.hpp")
#include "ring.hpp"
#endif
#if __has_include("ccoro.hpp")
#include "ccoro.hpp"
#endif

#if __has_include("graph/alllib.hpp")
#include "graph/alllib.hpp"
#endif

#if __has_include("allocs/alllib.hpp")
#include "allocs/alllib.hpp"
#endif
#if __has_include("any/alllib.hpp")
#include "any/alllib.hpp"
#endif
#if __has_include("byte_str/alllib.hpp")
#include "byte_str/alllib.hpp"
#endif
#if __has_include("contexts/alllib.hpp")
#include "contexts/alllib.hpp"
#endif
#if __has_include("corot/alllib.hpp")
#include "corot/alllib.hpp"
#endif
#if __has_include("encryption/alllib.hpp")
#include "encryption/alllib.hpp"
#endif
#if __has_include("err/alllib.hpp")
#include "err/alllib.hpp"
#endif
#if __has_include("threads/alllib.hpp")
#include "threads/alllib.hpp"
#endif
#if __has_include("unicode/alllib.hpp")
#include "unicode/alllib.hpp"
#endif
#if __has_include("dumb/alllib.hpp")
#include "dumb/alllib.hpp"
#endif

#if __has_include("mjc/alllib.hpp")
#include "mjc/alllib.hpp"
#endif

#endif // MJZ_LIB_FILE_alllib_