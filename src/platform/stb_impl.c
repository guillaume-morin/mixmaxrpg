/* ============================================================================
 * stb_impl.c -- the ONE translation unit that compiles the stb libraries.
 *
 * stb's header-only libraries are activated by defining
 * STB_<NAME>_IMPLEMENTATION before including the header. That declaration
 * must appear in EXACTLY ONE TU -- otherwise the linker sees duplicate
 * symbols. Isolating both stb_image and stb_image_write in this dedicated
 * file gives the rest of the project clean header includes with no
 * macro juggling.
 *
 * The warning-suppression pragmas wrap the includes because stb's code is
 * permissive about casts, conversions, and shadowed locals -- our own code
 * compiles with stricter flags than stb intends to satisfy. The pragmas
 * are local to this TU and don't affect the rest of the project.
 * ========================================================================== */

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wsign-conversion"
#  pragma GCC diagnostic ignored "-Wconversion"
#  pragma GCC diagnostic ignored "-Wcast-align"
#  pragma GCC diagnostic ignored "-Wshadow"
#  pragma GCC diagnostic ignored "-Wmissing-prototypes"
#  pragma GCC diagnostic ignored "-Wstrict-prototypes"
#  pragma GCC diagnostic ignored "-Wunused-function"
#  pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#endif

#define STB_IMAGE_IMPLEMENTATION
#define STBI_FAILURE_USERMSG
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#endif
