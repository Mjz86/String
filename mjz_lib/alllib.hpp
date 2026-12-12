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
#include "uintdyn.hpp"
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