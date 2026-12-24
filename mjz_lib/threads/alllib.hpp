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

#include "atomic_ref.hpp"
#include "base.hpp"
#include "big_mutext.hpp"
#include "bit_mutex.hpp"
#include "cx_atomic_ref.hpp"
#include "lock_guard.hpp"
#include "mutex_ref.hpp"

// optional file
#if __has_include("recursive_mutex.hpp")
#include "recursive_mutex.hpp"
#endif
#if __has_include("jthread.hpp")
#include "jthread.hpp"
#endif

#if __has_include("counting_semaphore.hpp")
#include "counting_semaphore.hpp"
#endif

#if __has_include("worker.hpp")
#include "worker.hpp"
#endif
