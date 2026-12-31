# lh_core: the foundation every other part stands on: types, memory, strings, math,
# runtime, hashes, crypto, compression, time and input as data. It names nothing
# above itself: no drawing, network, web, data formats or operating system.
set(LH_CORE_SOURCES
        ${LH_LIB_SRC_PATH}/core/runtime/allocator.c
        ${LH_LIB_SRC_PATH}/core/runtime/terminate.c
        ${LH_LIB_SRC_PATH}/core/runtime/logger.c
        ${LH_LIB_SRC_PATH}/core/runtime/writer.c
        ${LH_LIB_SRC_PATH}/core/runtime/reader.c
        ${LH_LIB_SRC_PATH}/core/runtime/stream.c
        ${LH_LIB_SRC_PATH}/core/runtime/check.c
        ${LH_LIB_SRC_PATH}/core/runtime/check/handler.c
        ${LH_LIB_SRC_PATH}/core/runtime/terminate/handler.c
        ${LH_LIB_SRC_PATH}/core/exception.c
        ${LH_LIB_SRC_PATH}/core/exception/origin.c

        ${LH_LIB_SRC_PATH}/core/numeric/fixed/types.c
        ${LH_LIB_SRC_PATH}/core/numeric/fixed/limits.c
        ${LH_LIB_SRC_PATH}/core/numeric/parse/bytes.c
        ${LH_LIB_SRC_PATH}/core/numeric/big.c
        ${LH_LIB_SRC_PATH}/core/numeric/mul.c

        ${LH_LIB_SRC_PATH}/core/cpu/cache.c
        ${LH_LIB_SRC_PATH}/core/cpu/id.c
        ${LH_LIB_SRC_PATH}/core/cpu/simd.c
        ${LH_LIB_SRC_PATH}/core/cpu/vendor.c

        ${LH_LIB_SRC_PATH}/core/memory/allocator.c
        ${LH_LIB_SRC_PATH}/core/memory/arena.c
        ${LH_LIB_SRC_PATH}/core/memory/heap.c
        ${LH_LIB_SRC_PATH}/core/memory/heap/block.c
        ${LH_LIB_SRC_PATH}/core/memory/heap/node.c
        ${LH_LIB_SRC_PATH}/core/memory/sized/allocator.c
        ${LH_LIB_SRC_PATH}/core/memory/tree.c
        ${LH_LIB_SRC_PATH}/core/memory/tree/header.c
        ${LH_LIB_SRC_PATH}/core/memory/bounds/allocated.c
        ${LH_LIB_SRC_PATH}/core/memory/bounds.c
        ${LH_LIB_SRC_PATH}/core/memory/typed.c
        ${LH_LIB_SRC_PATH}/core/memory/typed/allocated.c
        ${LH_LIB_SRC_PATH}/core/memory/view.c
        ${LH_LIB_SRC_PATH}/core/memory/std.c
        ${LH_LIB_SRC_PATH}/core/memory.c
        ${LH_LIB_SRC_PATH}/core/atomic/bool.c
        ${LH_LIB_SRC_PATH}/core/atomic/ptr.c
        ${LH_LIB_SRC_PATH}/core/atomic/uint.c
        ${LH_LIB_SRC_PATH}/core/critical.c
        ${LH_LIB_SRC_PATH}/core/runtime/critical.c
        ${LH_LIB_SRC_PATH}/core/spsc.c
        ${LH_LIB_SRC_PATH}/core/array.c
        ${LH_LIB_SRC_PATH}/core/list.c
        ${LH_LIB_SRC_PATH}/core/lanes.c
        ${LH_LIB_SRC_PATH}/core/value.c
        ${LH_LIB_SRC_PATH}/core/real/bits.c
        ${LH_LIB_SRC_PATH}/core/real/cached.c
        ${LH_LIB_SRC_PATH}/core/real/decimal.c
        ${LH_LIB_SRC_PATH}/core/real/diy.c
        ${LH_LIB_SRC_PATH}/core/real/grisu.c
        ${LH_LIB_SRC_PATH}/core/real/lemire.c
        ${LH_LIB_SRC_PATH}/core/real/power5.c
        ${LH_LIB_SRC_PATH}/core/pair.c
        ${LH_LIB_SRC_PATH}/core/list/node.c

        ${LH_LIB_SRC_PATH}/core/math/point.c
        ${LH_LIB_SRC_PATH}/core/math/size.c
        ${LH_LIB_SRC_PATH}/core/math/rect.c
        ${LH_LIB_SRC_PATH}/core/math/pow2.c
        ${LH_LIB_SRC_PATH}/core/math/idct8x8.c

        ${LH_LIB_SRC_PATH}/core/vm.c

        ${LH_LIB_SRC_PATH}/core/version.c
        ${LH_LIB_SRC_PATH}/core/date.c
        ${LH_LIB_SRC_PATH}/core/date/year.c
        ${LH_LIB_SRC_PATH}/core/date/month.c
        ${LH_LIB_SRC_PATH}/core/date/month/index.c
        ${LH_LIB_SRC_PATH}/core/date/day.c
        ${LH_LIB_SRC_PATH}/core/time.c
        ${LH_LIB_SRC_PATH}/core/time/second.c
        ${LH_LIB_SRC_PATH}/core/time/minute.c
        ${LH_LIB_SRC_PATH}/core/time/hour.c
        ${LH_LIB_SRC_PATH}/core/datetime.c
        ${LH_LIB_SRC_PATH}/core/random.c
        ${LH_LIB_SRC_PATH}/core/timestamp.c
        ${LH_LIB_SRC_PATH}/core/timer.c
        ${LH_LIB_SRC_PATH}/core/timer/tick.c
        ${LH_LIB_SRC_PATH}/core/input/contacts.c
        ${LH_LIB_SRC_PATH}/core/input/sample.c
        ${LH_LIB_SRC_PATH}/core/input/touch.c
        ${LH_LIB_SRC_PATH}/core/input/pad.c
        ${LH_LIB_SRC_PATH}/core/input/keys.c
        ${LH_LIB_SRC_PATH}/core/input/event.c
        ${LH_LIB_SRC_PATH}/core/input/queue.c
        ${LH_LIB_SRC_PATH}/core/input/recognizer.c
        ${LH_LIB_SRC_PATH}/core/input/recognizer/config.c
        ${LH_LIB_SRC_PATH}/core/input/recognizer/pointer.c
        ${LH_LIB_SRC_PATH}/core/input/wheel.c
        ${LH_LIB_SRC_PATH}/core/error.c
        ${LH_LIB_SRC_PATH}/core/werror.c
        ${LH_LIB_SRC_PATH}/core/runtime/error.c

        ${LH_LIB_SRC_PATH}/core/util/wchar/case/fold.c
        ${LH_LIB_SRC_PATH}/core/util/wstr/case/map.c
        ${LH_LIB_SRC_PATH}/core/util/wstr/ptr.c
        ${LH_LIB_SRC_PATH}/core/util/char/case/fold.c
        ${LH_LIB_SRC_PATH}/core/util/char/case/map.c
        ${LH_LIB_SRC_PATH}/core/util/str/case/map.c
        ${LH_LIB_SRC_PATH}/core/util/str/ptr.c
        ${LH_LIB_SRC_PATH}/core/util/wchar.c
        ${LH_LIB_SRC_PATH}/core/str/view.c
        ${LH_LIB_SRC_PATH}/core/str/cursor.c
        ${LH_LIB_SRC_PATH}/core/wstr/view.c
        ${LH_LIB_SRC_PATH}/core/str.c
        ${LH_LIB_SRC_PATH}/core/wstr.c
        ${LH_LIB_SRC_PATH}/core/str/format/uint.c
        ${LH_LIB_SRC_PATH}/core/str/format/ullong.c
        ${LH_LIB_SRC_PATH}/core/str/format/put.c
        ${LH_LIB_SRC_PATH}/core/str/format/float.c
        ${LH_LIB_SRC_PATH}/core/str/format/sint.c
        ${LH_LIB_SRC_PATH}/core/str/format/sllong.c
        ${LH_LIB_SRC_PATH}/core/str/format/real.c
        ${LH_LIB_SRC_PATH}/core/str/format/hex.c
        ${LH_LIB_SRC_PATH}/core/str/format/text.c
        ${LH_LIB_SRC_PATH}/core/str/format/bytes.c
        ${LH_LIB_SRC_PATH}/core/str/format/base64.c
        ${LH_LIB_SRC_PATH}/core/str/parse/text.c
        ${LH_LIB_SRC_PATH}/core/str/parse/uint.c
        ${LH_LIB_SRC_PATH}/core/str/parse/ullong.c
        ${LH_LIB_SRC_PATH}/core/str/parse/sllong.c
        ${LH_LIB_SRC_PATH}/core/str/parse/real.c
        ${LH_LIB_SRC_PATH}/core/str/parse/hex.c
        ${LH_LIB_SRC_PATH}/core/str/parse/radix.c
        ${LH_LIB_SRC_PATH}/core/str/split/next.c
        ${LH_LIB_SRC_PATH}/core/str/split/line.c
        ${LH_LIB_SRC_PATH}/core/str/split/once.c
        ${LH_LIB_SRC_PATH}/core/str/utf8.c
        ${LH_LIB_SRC_PATH}/core/str/line/reader.c
        ${LH_LIB_SRC_PATH}/core/str/scanf/spec.c
        ${LH_LIB_SRC_PATH}/core/str/scanf/next.c
        ${LH_LIB_SRC_PATH}/core/str/list.c
        ${LH_LIB_SRC_PATH}/core/str/template.c
        ${LH_LIB_SRC_PATH}/core/str/template/registry/entry.c
        ${LH_LIB_SRC_PATH}/core/str/template/registry.c
        ${LH_LIB_SRC_PATH}/core/wstr/list.c
        ${LH_LIB_SRC_PATH}/core/str/list/span.c
        ${LH_LIB_SRC_PATH}/core/str/wrap.c

        ${LH_LIB_SRC_PATH}/core/console/call.c
        ${LH_LIB_SRC_PATH}/core/console/command.c
        ${LH_LIB_SRC_PATH}/core/console/entry.c
        ${LH_LIB_SRC_PATH}/core/console.c

        ${LH_LIB_SRC_PATH}/core/fs/path.c
        ${LH_LIB_SRC_PATH}/core/fs/path/style.c
        ${LH_LIB_SRC_PATH}/core/fs/stat.c

        ${LH_LIB_SRC_PATH}/core/logger.c
        ${LH_LIB_SRC_PATH}/core/logger/level.c

        ${LH_LIB_SRC_PATH}/core/crypto/sha.c
        ${LH_LIB_SRC_PATH}/core/crypto/rijndael.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519.c
        ${LH_LIB_SRC_PATH}/core/crypto/wipe.c
        ${LH_LIB_SRC_PATH}/core/crypto/is_equal.c
        ${LH_LIB_SRC_PATH}/core/crypto/curve25519/field.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/scalar.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/slide.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/base.c
        ${LH_LIB_SRC_PATH}/core/crypto/ed25519/point.c

        ${LH_LIB_SRC_PATH}/core/hash/fnv.c
        ${LH_LIB_SRC_PATH}/core/hash/crc.c
        ${LH_LIB_SRC_PATH}/core/hash/adler.c

        ${LH_LIB_SRC_PATH}/core/io/reader.c
        ${LH_LIB_SRC_PATH}/core/io/writer.c
        ${LH_LIB_SRC_PATH}/core/io/stream.c
)

# The deflate / gzip codec (LH_LIBRARY_OPTION_COMPRESS, see the root CMakeLists.txt).
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_CORE_SOURCES
            ${LH_LIB_SRC_PATH}/core/compress/deflate.c
            ${LH_LIB_SRC_PATH}/core/compress/deflate/encoder.c
            ${LH_LIB_SRC_PATH}/core/compress/deflate/matcher.c
            ${LH_LIB_SRC_PATH}/core/compress/deflate/tokens.c
            ${LH_LIB_SRC_PATH}/core/compress/deflate/reader.c
            ${LH_LIB_SRC_PATH}/core/compress/gzip.c
            ${LH_LIB_SRC_PATH}/core/compress/gzip/reader.c
            ${LH_LIB_SRC_PATH}/core/compress/gzip/header/decoder.c
            ${LH_LIB_SRC_PATH}/core/compress/brotli/dict.c
            ${LH_LIB_SRC_PATH}/core/compress/brotli/prefix.c
            ${LH_LIB_SRC_PATH}/core/compress/brotli.c
    )
endif ()

# The float math is always in the library, as `float` is in the C standard
# library: the scalar functions (lh/core/math/float), the fractional 2D geometry
# and the 3D vectors. A host that never calls them pays nothing -- the linker
# drops what is not called -- and a host without an FPU that does gets the
# compiler's software float.
list(APPEND LH_CORE_SOURCES
        ${LH_LIB_SRC_PATH}/core/math/float/bits.c
        ${LH_LIB_SRC_PATH}/core/math/float/exp.c
        ${LH_LIB_SRC_PATH}/core/math/float/expm1.c
        ${LH_LIB_SRC_PATH}/core/math/float/finite.c
        ${LH_LIB_SRC_PATH}/core/math/float/log.c
        ${LH_LIB_SRC_PATH}/core/math/float/pow.c
        ${LH_LIB_SRC_PATH}/core/math/float/round.c
        ${LH_LIB_SRC_PATH}/core/math/float/sin_cos.c
        ${LH_LIB_SRC_PATH}/core/math/float/sqrt.c
        ${LH_LIB_SRC_PATH}/core/math/float/tan.c
        ${LH_LIB_SRC_PATH}/core/math/float/tanh.c
        ${LH_LIB_SRC_PATH}/core/math/slice.c
        ${LH_LIB_SRC_PATH}/core/math/view.c
        ${LH_LIB_SRC_PATH}/core/math/fpoint.c
        ${LH_LIB_SRC_PATH}/core/math/fsize.c
        ${LH_LIB_SRC_PATH}/core/math/frect.c
        ${LH_LIB_SRC_PATH}/core/math/vec2.c
        ${LH_LIB_SRC_PATH}/core/math/vec3.c
        ${LH_LIB_SRC_PATH}/core/math/vec4.c
        ${LH_LIB_SRC_PATH}/core/math/quat.c
        ${LH_LIB_SRC_PATH}/core/math/mat4.c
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
            ${LH_LIB_SRC_PATH}/core/math/float/sqrt.c
            ${LH_LIB_SRC_PATH}/core/math/float/sin_cos.c
            ${LH_LIB_SRC_PATH}/core/math/float/round.c
            PROPERTIES COMPILE_OPTIONS -fno-math-errno
    )
endif ()

lh_add_library(lh_core ${LH_CORE_SOURCES})
