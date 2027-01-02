# Tests of lh_core, linked against it and what it stands on (test/CMakeLists.txt).

include(headers.cmake)

# Types, errors and the few pieces every core leans on.
lh_add_test_core(lh_test_console src/lh/core/console.c)

lh_add_test_core(lh_test_core
        src/lh/core/atomic/bool.c
        src/lh/core/atomic/ptr.c
        src/lh/core/atomic/uint.c
        src/lh/core/spsc.c
        src/lh/core/array.c
        src/lh/core/clipboard.c
        src/lh/core/error.c
        src/lh/core/exception.c
        src/lh/core/exception/origin.c
        src/lh/core/foreach.c
        src/lh/core/list.c
        src/lh/core/lanes.c
        src/lh/core/logger.c
        src/lh/core/value.c
        src/lh/core/real.c
        src/lh/core/pair.c
        src/lh/core/version.c
        src/lh/core/werror.c
        src/lh/version.c
)
# What the generated header has to say, read here without lh_read_version.
file(STRINGS "${LH_ROOT}/VERSION" LH_TEST_VERSION LIMIT_COUNT 1)
set_source_files_properties(src/lh/version.c PROPERTIES
        COMPILE_DEFINITIONS "LH_TEST_VERSION=\"${LH_TEST_VERSION}\"")

lh_add_test_core(lh_test_runtime
        src/lh/core/runtime/allocator.c
        src/lh/core/runtime/critical.c
        src/lh/core/critical.c
        src/lh/core/runtime/check.c
        src/lh/core/runtime/check/handler.c
        src/lh/core/runtime/error.c
        src/lh/core/runtime/terminate.c
        src/lh/core/runtime/terminate/handler.c
        src/lh/core/runtime/logger.c
        src/lh/core/runtime/reader.c
        src/lh/core/runtime/writer.c
)

lh_add_test_core(lh_test_bit
        src/lh/core/bit/bswap.c
        src/lh/core/bit/endian.c
        src/lh/core/bit/half.c
        src/lh/core/bit/lanes.c
        src/lh/core/bit/packed.c
        src/lh/core/bit/reverse.c
        src/lh/core/bit/rotate.c
        src/lh/core/bit/scan.c
)

lh_add_test_core(lh_test_char
        src/lh/core/char/digit.c
        src/lh/core/char/dot.c
        src/lh/core/char/word.c
        src/lh/core/char/ascii.c
        src/lh/core/char/letter.c
        src/lh/core/char/slash.c
        src/lh/core/char/xdigit.c
)

lh_add_test_core(lh_test_cpu
        src/lh/core/cpu/cache.c
        src/lh/core/cpu/id.c
        src/lh/core/cpu/simd.c
        src/lh/core/cpu/vendor.c
)

lh_add_test_core(lh_test_crypto
        src/lh/core/crypto/curve25519/field.c
        src/lh/core/crypto/ed25519.c
        src/lh/core/crypto/ed25519/point.c
        src/lh/core/crypto/ed25519/scalar.c
        src/lh/core/crypto/is_equal.c
        src/lh/core/crypto/rijndael.c
        src/lh/core/crypto/sha.c
)

lh_add_test_core(lh_test_hash
        src/lh/core/hash/fnv.c
        src/lh/core/hash/crc.c
        src/lh/core/hash/adler.c
)

# The deflate / gzip codec exists only with LH_LIBRARY_OPTION_COMPRESS.
set(LH_TEST_COMPRESS_SOURCES
        src/lh/core/compress/deflate.c
        src/lh/core/compress/deflate/encoder.c
        src/lh/core/compress/deflate/matcher.c
        src/lh/core/compress/deflate/tokens.c
        src/lh/core/compress/gzip.c
        src/lh/core/compress/brotli.c
)
if (LH_LIBRARY_OPTION_COMPRESS)
    lh_add_test_core(lh_test_compress ${LH_TEST_COMPRESS_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_COMPRESS_SOURCES})
endif ()

lh_add_test_core(lh_test_fs
        src/lh/core/fs/path.c
        src/lh/core/fs/path/style.c
)

lh_add_test_core(lh_test_io
        src/lh/core/io/reader.c
        src/lh/core/io/stream.c
        src/lh/core/io/writer.c
        src/lh/core/terminal/sequence.c
        src/lh/core/terminal/style.c
        src/lh/core/terminal/cursor.c
        src/lh/core/terminal/erase.c
        src/lh/core/terminal/input.c
        src/lh/core/terminal/input/code.c
        src/lh/core/terminal/input/sequence.c
)

set(LH_TEST_MATH_FLOAT_SOURCES
        src/lh/core/math/float/bits.c
        src/lh/core/math/float/exp.c
        src/lh/core/math/float/expm1.c
        src/lh/core/math/float/log.c
        src/lh/core/math/float/pow.c
        src/lh/core/math/float/sqrt.c
        src/lh/core/math/float/sqrt/soft.c
        src/lh/core/math/float/sin_cos.c
        src/lh/core/math/float/round.c
        src/lh/core/math/float/finite.c
        src/lh/core/math/float/tan.c
        src/lh/core/math/float/tanh.c
)
set(LH_TEST_MATH_FPU_SOURCES
        src/lh/core/math/fpoint.c
        src/lh/core/math/fsize.c
        src/lh/core/math/frect.c
        src/lh/core/math/vec2.c
        src/lh/core/math/vec3.c
        src/lh/core/math/vec4.c
        src/lh/core/math/quat.c
        src/lh/core/math/mat4.c
        src/lh/core/math/convert.c
        src/lh/core/math/slice.c
        src/lh/core/math/view.c
)
set(LH_TEST_MATH_SOURCES
        src/lh/core/math.c
        src/lh/core/math/point.c
        src/lh/core/math/size.c
        src/lh/core/math/rect.c
        src/lh/core/math/pow2.c
)
list(APPEND LH_TEST_MATH_SOURCES ${LH_TEST_MATH_FLOAT_SOURCES} ${LH_TEST_MATH_FPU_SOURCES})
lh_add_test_core(lh_test_math ${LH_TEST_MATH_SOURCES})

# MSVC x86 reports C1001 in overlapping_backward_copy while generating this
# test under /LTCG for XP (seen on 14.44.35207 and 14.51.36231). Not tied to
# one version: the next toolset on the runners would bring the error back.
# Keep all tests and library LTO, but compile this test translation unit
# without /GL to avoid that codegen path.
if (MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4
        AND LH_OS_WINDOWS_VERSION STREQUAL "0x0501" AND LH_TEST_IPO)
    set_source_files_properties(src/lh/core/memory/std.c
            PROPERTIES COMPILE_OPTIONS "/GL-")
endif ()

lh_add_test_core(lh_test_memory
        src/lh/core/memory/allocator.c
        src/lh/core/memory/arena.c
        src/lh/core/memory/bounds.c
        src/lh/core/memory/bounds/allocated.c
        src/lh/core/memory/heap.c
        src/lh/core/memory.c
        src/lh/core/memory/scan_page.c
        src/lh/core/memory/sized/allocator.c
        src/lh/core/memory/std.c
        src/lh/core/memory/tree.c
        src/lh/core/memory/typed.c
        src/lh/core/memory/view.c
)

# Separate oracle/guard-page program: never depends on timing measurements.
lh_add_test_core(lh_test_memory_kernel src/lh/core/memory/std/kernel.c)

lh_add_test_core(lh_test_numeric
        src/lh/core/numeric/big.c
        src/lh/core/numeric/float.c
        src/lh/core/numeric/mul.c
        src/lh/core/numeric/parse/bytes.c
)

set(LH_TEST_STR_SOURCES
        src/lh/core/str.c
        src/lh/core/str/format/bytes.c
        src/lh/core/str/format/base64.c
        src/lh/core/str/format/hex.c
        src/lh/core/str/template.c
        src/lh/core/str/wrap.c
        src/lh/core/str/template/registry.c
        src/lh/core/str/format/sint.c
        src/lh/core/str/format/sllong.c
        src/lh/core/str/format/text.c
        src/lh/core/str/format/uint.c
        src/lh/core/str/format/ullong.c
        src/lh/core/str/list.c
        src/lh/core/str/list/span.c
        src/lh/core/str/parse/hex.c
        src/lh/core/str/parse/radix.c
        src/lh/core/str/parse/text.c
        src/lh/core/str/parse/uint.c
        src/lh/core/str/parse/ullong.c
        src/lh/core/str/parse/sllong.c
        src/lh/core/str/scanf/next.c
        src/lh/core/str/scanf/spec.c
        src/lh/core/str/split/next.c
        src/lh/core/str/split/line.c
        src/lh/core/str/split/once.c
        src/lh/core/str/utf8.c
        src/lh/core/str/line/reader.c
        src/lh/core/str/view.c
        src/lh/core/str/cursor.c
        src/lh/core/util/wstr/case/map.c
        src/lh/core/wstr.c
        src/lh/core/wstr/list.c
        src/lh/core/wstr/view.c
        src/lh/core/str/format/float.c
)
lh_add_test_core(lh_test_str ${LH_TEST_STR_SOURCES})

lh_add_test_core(lh_test_time
        src/lh/core/date.c
        src/lh/core/datetime.c
        src/lh/core/time.c
        src/lh/core/time/hour.c
        src/lh/core/time/minute.c
        src/lh/core/time/second.c
        src/lh/core/timestamp.c
)

# lh/os/input: the event, the queue, the recognizer and the wheel step's conversion
# need no OS, so they are tested in every build.
lh_add_test_core(lh_test_os_input
        src/lh/core/input/contacts.c
        src/lh/core/input/sample.c
        src/lh/core/input/touch.c
        src/lh/core/input/pad.c
        src/lh/core/input/keys.c
        src/lh/core/input/event.c
        src/lh/core/input/queue.c
        src/lh/core/input/recognizer.c
        src/lh/core/input/wheel.c
)

lh_add_test_core(lh_test_vm
        src/lh/core/vm.c)

lh_add_test_core(lh_test_loader
        src/lh/core/loader.c)

lh_add_test_core(lh_test_ref_set
        src/lh/core/ref/set.c)

lh_add_test_core(lh_test_random
        src/lh/core/random.c
)

lh_add_test_core(lh_test_timer
        src/lh/core/timer.c
        src/lh/core/timer/tick.c
)

lh_add_test_core(lh_test_util
        src/lh/core/util/interval.c
        src/lh/core/util/memory.c
        src/lh/core/null.c
        src/lh/core/util/char/case/map.c
        src/lh/core/util/str/case/map.c
        src/lh/core/util/str/ptr.c
        src/lh/core/util/str/ptr/dot.c
        src/lh/core/util/swap.c
        src/lh/core/util/wstr/ptr.c
)

lh_check_test_sources()
