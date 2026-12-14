/* msvc_has_include_next.h -- forced into bimg_decode's C files on MSVC (cmake/TomsDependencies.cmake).
 * dav1d's MSVC stdatomic.h shim (bgfx's bimg) writes `#if defined(__clang__) && __has_include_next(<stdatomic.h>)`.
 * MSVC 14.52 (Visual Studio 2026, December 2026) stops on the undefined function-like macro even where the clang test
 * makes it false (error C7780). Defined as 0 here, the shim takes its own MSVC branch as before; the third-party file
 * is not touched. */
#ifndef __has_include_next
#define __has_include_next(x) 0
#endif
