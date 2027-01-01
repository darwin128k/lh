# Tests of lh_core, linked against it and what it stands on (test/CMakeLists.txt).

# Types, errors and the few pieces every core leans on.
lh_add_test_core(lh_test_console src/lh/core/console/console.cpp)

lh_add_test_core(lh_test_core
        src/lh/core/atomic/bool.cpp
        src/lh/core/atomic/ptr.cpp
        src/lh/core/atomic/uint.cpp
        src/lh/core/spsc.cpp
        src/lh/core/array.cpp
        src/lh/core/clipboard.cpp
        src/lh/core/error.cpp
        src/lh/core/exception.cpp
        src/lh/core/exception/origin.cpp
        src/lh/core/foreach.cpp
        src/lh/core/list.cpp
        src/lh/core/lanes.cpp
        src/lh/core/logger.cpp
        src/lh/core/value.cpp
        src/lh/core/real.cpp
        src/lh/core/pair.cpp
        src/lh/core/version.cpp
        src/lh/core/werror.cpp
        src/lh/version.cpp
)
# What the generated header has to say, read here without lh_read_version.
file(STRINGS "${LH_ROOT}/VERSION" LH_TEST_VERSION LIMIT_COUNT 1)
set_source_files_properties(src/lh/version.cpp PROPERTIES
        COMPILE_DEFINITIONS "LH_TEST_VERSION=\"${LH_TEST_VERSION}\"")

lh_add_test_core(lh_test_runtime
        src/lh/core/runtime/allocator.cpp
        src/lh/core/runtime/critical.cpp
        src/lh/core/critical.cpp
        src/lh/core/runtime/check.cpp
        src/lh/core/runtime/check/handler.cpp
        src/lh/core/runtime/error.cpp
        src/lh/core/runtime/terminate.cpp
        src/lh/core/runtime/terminate/handler.cpp
        src/lh/core/runtime/logger.cpp
        src/lh/core/runtime/reader.cpp
        src/lh/core/runtime/writer.cpp
)

lh_add_test_core(lh_test_bit
        src/lh/core/bit/bswap.cpp
        src/lh/core/bit/endian.cpp
        src/lh/core/bit/half.cpp
        src/lh/core/bit/lanes.cpp
        src/lh/core/bit/packed.cpp
        src/lh/core/bit/reverse.cpp
        src/lh/core/bit/rotate.cpp
        src/lh/core/bit/scan.cpp
)

lh_add_test_core(lh_test_char
        src/lh/core/char/digit.cpp
        src/lh/core/char/dot.cpp
        src/lh/core/char/word.cpp
        src/lh/core/char/ascii.cpp
        src/lh/core/char/letter.cpp
        src/lh/core/char/slash.cpp
        src/lh/core/char/xdigit.cpp
)

lh_add_test_core(lh_test_cpu
        src/lh/core/cpu/cache.cpp
        src/lh/core/cpu/id.cpp
        src/lh/core/cpu/simd.cpp
        src/lh/core/cpu/vendor.cpp
)

lh_add_test_core(lh_test_crypto
        src/lh/core/crypto/curve25519/field.cpp
        src/lh/core/crypto/ed25519.cpp
        src/lh/core/crypto/ed25519/point.cpp
        src/lh/core/crypto/ed25519/scalar.cpp
        src/lh/core/crypto/is_equal.cpp
        src/lh/core/crypto/rijndael.cpp
        src/lh/core/crypto/sha.cpp
)

lh_add_test_core(lh_test_hash
        src/lh/core/hash/fnv.cpp
        src/lh/core/hash/crc.cpp
        src/lh/core/hash/adler.cpp
)

# The deflate / gzip codec exists only with LH_LIBRARY_OPTION_COMPRESS.
set(LH_TEST_COMPRESS_SOURCES
        src/lh/core/compress/deflate.cpp
        src/lh/core/compress/deflate/encoder.cpp
        src/lh/core/compress/deflate/matcher.cpp
        src/lh/core/compress/deflate/tokens.cpp
        src/lh/core/compress/gzip.cpp
        src/lh/core/compress/brotli.cpp
)
if (LH_LIBRARY_OPTION_COMPRESS)
    lh_add_test_core(lh_test_compress ${LH_TEST_COMPRESS_SOURCES})
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES ${LH_TEST_COMPRESS_SOURCES})
endif ()

lh_add_test_core(lh_test_fs
        src/lh/core/fs/path.cpp
        src/lh/core/fs/path/style.cpp
)

lh_add_test_core(lh_test_io
        src/lh/core/io/reader.cpp
        src/lh/core/io/stream.cpp
        src/lh/core/io/writer.cpp
        src/lh/core/terminal/sequence.cpp
        src/lh/core/terminal/style.cpp
        src/lh/core/terminal/cursor.cpp
        src/lh/core/terminal/erase.cpp
        src/lh/core/terminal/input.cpp
        src/lh/core/terminal/input/code.cpp
        src/lh/core/terminal/input/sequence.cpp
)

set(LH_TEST_MATH_FLOAT_SOURCES
        src/lh/core/math/float/bits.cpp
        src/lh/core/math/float/exp.cpp
        src/lh/core/math/float/expm1.cpp
        src/lh/core/math/float/log.cpp
        src/lh/core/math/float/pow.cpp
        src/lh/core/math/float/sqrt.cpp
        src/lh/core/math/float/sqrt/soft.cpp
        src/lh/core/math/float/sin_cos.cpp
        src/lh/core/math/float/round.cpp
        src/lh/core/math/float/finite.cpp
        src/lh/core/math/float/tan.cpp
        src/lh/core/math/float/tanh.cpp
)
set(LH_TEST_MATH_FPU_SOURCES
        src/lh/core/math/fpoint.cpp
        src/lh/core/math/fsize.cpp
        src/lh/core/math/frect.cpp
        src/lh/core/math/vec2.cpp
        src/lh/core/math/vec3.cpp
        src/lh/core/math/vec4.cpp
        src/lh/core/math/quat.cpp
        src/lh/core/math/mat4.cpp
        src/lh/core/math/convert.cpp
        src/lh/core/math/slice.cpp
        src/lh/core/math/view.cpp
)
set(LH_TEST_MATH_SOURCES
        src/lh/core/math.cpp
        src/lh/core/math/point.cpp
        src/lh/core/math/size.cpp
        src/lh/core/math/rect.cpp
        src/lh/core/math/pow2.cpp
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
    set_source_files_properties(src/lh/core/memory/std.cpp
            PROPERTIES COMPILE_OPTIONS "/GL-")
endif ()

lh_add_test_core(lh_test_memory
        src/lh/core/memory/allocator.cpp
        src/lh/core/memory/arena.cpp
        src/lh/core/memory/bounds.cpp
        src/lh/core/memory/bounds/allocated.cpp
        src/lh/core/memory/heap.cpp
        src/lh/core/memory/memory.cpp
        src/lh/core/memory/scan_page.cpp
        src/lh/core/memory/sized/allocator.cpp
        src/lh/core/memory/std.cpp
        src/lh/core/memory/tree.cpp
        src/lh/core/memory/typed.cpp
        src/lh/core/memory/view.cpp
)

lh_add_test_core(lh_test_numeric
        src/lh/core/numeric/big.cpp
        src/lh/core/numeric/float.cpp
        src/lh/core/numeric/mul.cpp
        src/lh/core/numeric/parse/bytes.cpp
)

set(LH_TEST_STR_SOURCES
        src/lh/core/str.cpp
        src/lh/core/str/format/bytes.cpp
        src/lh/core/str/format/base64.cpp
        src/lh/core/str/format/hex.cpp
        src/lh/core/str/template.cpp
        src/lh/core/str/wrap.cpp
        src/lh/core/str/template/registry.cpp
        src/lh/core/str/format/sint.cpp
        src/lh/core/str/format/sllong.cpp
        src/lh/core/str/format/text.cpp
        src/lh/core/str/format/uint.cpp
        src/lh/core/str/format/ullong.cpp
        src/lh/core/str/list.cpp
        src/lh/core/str/list/span.cpp
        src/lh/core/str/parse/hex.cpp
        src/lh/core/str/parse/radix.cpp
        src/lh/core/str/parse/text.cpp
        src/lh/core/str/parse/uint.cpp
        src/lh/core/str/parse/ullong.cpp
        src/lh/core/str/parse/sllong.cpp
        src/lh/core/str/scanf/next.cpp
        src/lh/core/str/scanf/spec.cpp
        src/lh/core/str/split/next.cpp
        src/lh/core/str/split/line.cpp
        src/lh/core/str/split/once.cpp
        src/lh/core/str/utf8.cpp
        src/lh/core/str/line/reader.cpp
        src/lh/core/str/view.cpp
        src/lh/core/str/cursor.cpp
        src/lh/core/wchar/case/map.cpp
        src/lh/core/wstr.cpp
        src/lh/core/wstr/list.cpp
        src/lh/core/wstr/view.cpp
        src/lh/core/str/format/float.cpp
)
lh_add_test_core(lh_test_str ${LH_TEST_STR_SOURCES})

lh_add_test_core(lh_test_time
        src/lh/core/date.cpp
        src/lh/core/datetime.cpp
        src/lh/core/time.cpp
        src/lh/core/time/hour.cpp
        src/lh/core/time/minute.cpp
        src/lh/core/time/second.cpp
        src/lh/core/timestamp.cpp
)

# lh/os/input: the event, the queue, the recognizer and the wheel step's conversion
# need no OS, so they are tested in every build.
lh_add_test_core(lh_test_os_input
        src/lh/core/input/contacts.cpp
        src/lh/core/input/sample.cpp
        src/lh/core/input/touch.cpp
        src/lh/core/input/pad.cpp
        src/lh/core/input/keys.cpp
        src/lh/core/input/event.cpp
        src/lh/core/input/queue.cpp
        src/lh/core/input/recognizer.cpp
        src/lh/core/input/wheel.cpp
)

lh_add_test_core(lh_test_vm
        src/lh/core/vm/vm.cpp)

lh_add_test_core(lh_test_random
        src/lh/core/random.cpp
)

lh_add_test_core(lh_test_timer
        src/lh/core/timer.cpp
        src/lh/core/timer/tick.cpp
)

lh_add_test_core(lh_test_util
        src/lh/core/util/interval.cpp
        src/lh/core/util/memory.cpp
        src/lh/core/util/null.cpp
        src/lh/core/util/char/case/map.cpp
        src/lh/core/util/str/case/map.cpp
        src/lh/core/util/str/ptr.cpp
        src/lh/core/util/str/ptr/dot.cpp
        src/lh/core/util/swap.cpp
        src/lh/core/util/wstr/ptr.cpp
)

lh_check_test_sources()
