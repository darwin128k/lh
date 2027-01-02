cmake_minimum_required(VERSION 3.13)
project(lh_core LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")

# lh_core: the foundation every other part stands on: types, memory, strings, math,
# runtime, hashes, crypto, compression, time, input as data and the clipboard contract.
# It names nothing above itself: no drawing, network, web, data formats or operating
# system.
set(LH_CORE_SOURCES
        src/lh/core/runtime/allocator.c
        src/lh/core/runtime/terminate.c
        src/lh/core/runtime/logger.c
        src/lh/core/runtime/writer.c
        src/lh/core/runtime/reader.c
        src/lh/core/runtime/stream.c
        src/lh/core/runtime/check.c
        src/lh/core/runtime/check/handler.c
        src/lh/core/runtime/terminate/handler.c
        src/lh/core/exception.c
        src/lh/core/exception/origin.c

        src/lh/core/numeric/fixed/types.c
        src/lh/core/numeric/fixed/limits.c
        src/lh/core/numeric/parse/bytes.c
        src/lh/core/numeric/big.c
        src/lh/core/numeric/mul.c

        src/lh/core/cpu/cache.c
        src/lh/core/cpu/id.c
        src/lh/core/cpu/simd.c
        src/lh/core/cpu/vendor.c

        src/lh/core/memory/allocator.c
        src/lh/core/memory/arena.c
        src/lh/core/memory/heap.c
        src/lh/core/memory/heap/block.c
        src/lh/core/memory/heap/node.c
        src/lh/core/memory/sized/allocator.c
        src/lh/core/memory/tree.c
        src/lh/core/memory/tree/header.c
        src/lh/core/memory/bounds/allocated.c
        src/lh/core/memory/bounds.c
        src/lh/core/memory/typed.c
        src/lh/core/memory/typed/allocated.c
        src/lh/core/memory/view.c
        src/lh/core/memory.c
        src/lh/core/atomic/bool.c
        src/lh/core/atomic/ptr.c
        src/lh/core/atomic/uint.c
        src/lh/core/critical.c
        src/lh/core/runtime/critical.c
        src/lh/core/spsc.c
        src/lh/core/array.c
        src/lh/core/list.c
        src/lh/core/lanes.c
        src/lh/core/value.c
        src/lh/core/real/bits.c
        src/lh/core/real/cached.c
        src/lh/core/real/decimal.c
        src/lh/core/real/diy.c
        src/lh/core/real/grisu.c
        src/lh/core/real/lemire.c
        src/lh/core/real/power5.c
        src/lh/core/pair.c
        src/lh/core/list/node.c

        src/lh/core/math/point.c
        src/lh/core/math/size.c
        src/lh/core/math/rect.c
        src/lh/core/math/pow2.c
        src/lh/core/math/idct8x8.c

        src/lh/core/vm.c
        src/lh/core/loader.c
        src/lh/core/loader/checked.c
        src/lh/core/loader/backend.c
        src/lh/core/ref/set.c
        src/lh/core/ref/set/acquire.c
        src/lh/core/ref/set/ref.c
        src/lh/core/ref/set/ref/release.c

        src/lh/core/version.c
        src/lh/core/date.c
        src/lh/core/date/year.c
        src/lh/core/date/month.c
        src/lh/core/date/month/index.c
        src/lh/core/date/day.c
        src/lh/core/time.c
        src/lh/core/time/second.c
        src/lh/core/time/minute.c
        src/lh/core/time/hour.c
        src/lh/core/datetime.c
        src/lh/core/random.c
        src/lh/core/timestamp.c
        src/lh/core/timer.c
        src/lh/core/timer/tick.c
        src/lh/core/input/contacts.c
        src/lh/core/input/sample.c
        src/lh/core/input/touch.c
        src/lh/core/input/pad.c
        src/lh/core/input/keys.c
        src/lh/core/input/event.c
        src/lh/core/input/queue.c
        src/lh/core/input/recognizer.c
        src/lh/core/input/recognizer/config.c
        src/lh/core/input/recognizer/pointer.c
        src/lh/core/input/wheel.c
        src/lh/core/error.c
        src/lh/core/werror.c
        src/lh/core/runtime/error.c

        src/lh/core/util/wchar/case/fold.c
        src/lh/core/util/wstr/case/map.c
        src/lh/core/util/wstr/ptr.c
        src/lh/core/util/char/case/fold.c
        src/lh/core/util/char/case/map.c
        src/lh/core/util/str/case/map.c
        src/lh/core/util/str/ptr.c
        src/lh/core/util/wchar.c
        src/lh/core/str/view.c
        src/lh/core/str/cursor.c
        src/lh/core/wstr/view.c
        src/lh/core/str.c
        src/lh/core/wstr.c
        src/lh/core/str/format/uint.c
        src/lh/core/str/format/ullong.c
        src/lh/core/str/format/put.c
        src/lh/core/str/format/float.c
        src/lh/core/str/format/sint.c
        src/lh/core/str/format/sllong.c
        src/lh/core/str/format/real.c
        src/lh/core/str/format/hex.c
        src/lh/core/str/format/text.c
        src/lh/core/str/format/bytes.c
        src/lh/core/str/format/base64.c
        src/lh/core/str/parse/text.c
        src/lh/core/str/parse/uint.c
        src/lh/core/str/parse/ullong.c
        src/lh/core/str/parse/sllong.c
        src/lh/core/str/parse/real.c
        src/lh/core/str/parse/hex.c
        src/lh/core/str/parse/radix.c
        src/lh/core/str/split/next.c
        src/lh/core/str/split/line.c
        src/lh/core/str/split/once.c
        src/lh/core/str/utf8.c
        src/lh/core/str/line/reader.c
        src/lh/core/str/scanf/spec.c
        src/lh/core/str/scanf/next.c
        src/lh/core/str/list.c
        src/lh/core/str/template.c
        src/lh/core/str/template/registry/entry.c
        src/lh/core/str/template/registry.c
        src/lh/core/wstr/list.c
        src/lh/core/str/list/span.c
        src/lh/core/str/wrap.c

        src/lh/core/clipboard/backend/memory.c
        src/lh/core/clipboard/backend.c
        src/lh/core/clipboard.c

        src/lh/core/console/call.c
        src/lh/core/console/command.c
        src/lh/core/console/entry.c
        src/lh/core/console.c

        src/lh/core/fs/path.c
        src/lh/core/fs/path/style.c
        src/lh/core/fs/stat.c

        src/lh/core/logger.c
        src/lh/core/logger/level.c

        src/lh/core/crypto/sha.c
        src/lh/core/crypto/rijndael.c
        src/lh/core/crypto/ed25519.c
        src/lh/core/crypto/wipe.c
        src/lh/core/crypto/is_equal.c
        src/lh/core/crypto/curve25519/field.c
        src/lh/core/crypto/ed25519/scalar.c
        src/lh/core/crypto/ed25519/slide.c
        src/lh/core/crypto/ed25519/base.c
        src/lh/core/crypto/ed25519/point.c

        src/lh/core/hash/fnv.c
        src/lh/core/hash/crc.c
        src/lh/core/hash/adler.c

        src/lh/core/io/reader.c
        src/lh/core/io/writer.c
        src/lh/core/io/stream.c

        src/lh/core/terminal/sequence.c
        src/lh/core/terminal/style.c
        src/lh/core/terminal/cursor.c
        src/lh/core/terminal/erase.c
        src/lh/core/terminal/input.c
        src/lh/core/terminal/input/code.c
        src/lh/core/terminal/input/sequence.c
)

# The deflate / gzip codec (LH_LIBRARY_OPTION_COMPRESS, see the root CMakeLists.txt).
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_CORE_SOURCES
            src/lh/core/compress/deflate.c
            src/lh/core/compress/deflate/encoder.c
            src/lh/core/compress/deflate/matcher.c
            src/lh/core/compress/deflate/tokens.c
            src/lh/core/compress/deflate/reader.c
            src/lh/core/compress/gzip.c
            src/lh/core/compress/gzip/reader.c
            src/lh/core/compress/gzip/header/decoder.c
            src/lh/core/compress/brotli/dict.c
            src/lh/core/compress/brotli/prefix.c
            src/lh/core/compress/brotli.c
    )
endif ()

# The float math is always in the library, as `float` is in the C standard
# library: the scalar functions (lh/core/math/float), the fractional 2D geometry
# and the 3D vectors. A host that never calls them pays nothing -- the linker
# drops what is not called -- and a host without an FPU that does gets the
# compiler's software float.
list(APPEND LH_CORE_SOURCES
        src/lh/core/math/float/bits.c
        src/lh/core/math/float/exp.c
        src/lh/core/math/float/expm1.c
        src/lh/core/math/float/finite.c
        src/lh/core/math/float/log.c
        src/lh/core/math/float/pow.c
        src/lh/core/math/float/round.c
        src/lh/core/math/float/sin_cos.c
        src/lh/core/math/float/sqrt.c
        src/lh/core/math/float/sqrt/soft.c
        src/lh/core/math/float/tan.c
        src/lh/core/math/float/tanh.c
        src/lh/core/math/slice.c
        src/lh/core/math/view.c
        src/lh/core/math/fpoint.c
        src/lh/core/math/fsize.c
        src/lh/core/math/frect.c
        src/lh/core/math/vec2.c
        src/lh/core/math/vec3.c
        src/lh/core/math/vec4.c
        src/lh/core/math/quat.c
        src/lh/core/math/mat4.c
)

# Square roots go through __builtin_sqrtf (src/lh/core/math/float/sqrt.c). Without
# -fno-math-errno GCC/Clang keep a call to libm's sqrtf next to the CPU
# instruction, only to set errno on negative input: a dependency a
# freestanding build cannot satisfy, for a value lh never reads. The flag is
# a property of these sources only -- never of the target's PUBLIC/INTERFACE
# options -- so code that includes lh/core/math/float/*.h builds with its own flags;
# vec*.c call lh_math_float_sqrt and no longer need it.
if (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
    set_source_files_properties(
            src/lh/core/math/float/sqrt.c
            src/lh/core/math/float/sin_cos.c
            src/lh/core/math/float/round.c
            PROPERTIES COMPILE_OPTIONS -fno-math-errno
    )
endif ()

include(src/lh/core/memory/std/backend/select.cmake)

lh_add_library(lh_core ${LH_CORE_SOURCES})

# ---------------------------------------------------------------------------
# Option: LH_STATIC_LIBGCC
#
# Hosts that ship an older libgcc_s (HLDS is the usual case) reject a module
# built against a newer GCC with `version GCC_7.0.0 not found`. Linking the
# runtime into the dependent with -static-libgcc / -static-libstdc++ avoids
# that. lh itself is static archives; INTERFACE on the lowest one forwards the
# flags to whoever links any of them (e.g. authum_mm.so). No effect on MSVC.
# ---------------------------------------------------------------------------
option(LH_STATIC_LIBGCC
        "Pass -static-libgcc and -static-libstdc++ to dependents (GCC/Clang). For hosts with an older libgcc_s."
        OFF)
if (LH_STATIC_LIBGCC)
    if (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID MATCHES "Clang")
        target_link_options(lh_core INTERFACE -static-libgcc -static-libstdc++)
        message(STATUS "LH_STATIC_LIBGCC=ON: dependents get -static-libgcc -static-libstdc++")
    else ()
        message(STATUS "LH_STATIC_LIBGCC=ON ignored on ${CMAKE_C_COMPILER_ID}")
    endif ()
endif ()

lh_component_tests(core)
