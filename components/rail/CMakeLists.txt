cmake_minimum_required(VERSION 3.13)
project(lh_rail LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")
lh_require(core)

# lh_rail: tasks, the queue between threads, executors and the loop, over lh_core.
# The base a platform gives it is a slot: lh_os fills it from the operating system,
# rail/bare.c from the CPU alone.
set(LH_RAIL_SOURCES
        src/lh/rail/task.c
        src/lh/rail/queue.c
        src/lh/rail/mailbox.c
        src/lh/rail/executor.c
        src/lh/rail/inline.c
        src/lh/rail/context.c
        src/lh/rail/base.c
        src/lh/rail/runtime/base.c
        src/lh/rail/loop.c
        src/lh/rail/thread.c
        src/lh/rail/bare.c
)

# The CPU layer under the rail base without an OS (lh/rail/system/cpu.h): the
# real one on a Cortex-M, the model elsewhere (tests run the base on a PC).
#
# Decided by what the compiler targets (ACLE: __ARM_ARCH_PROFILE == 'M'), not
# only by CMAKE_SYSTEM_PROCESSOR, which a toolchain file may spell any way: a
# board build that said "arm" got the model, whose "masked interrupts" are a
# variable and whose "wait for interrupt" does not wait, and LTO then folded the
# tick clock to a constant (found on an STM32F407, 2026-11-12).
include(CheckCSourceCompiles)
check_c_source_compiles("
#if !defined(__ARM_ARCH_PROFILE) || __ARM_ARCH_PROFILE != 'M'
#error not an M-profile core
#endif
int lh_rail_system_cpu_probe;
int main(void) { return 0; }" LH_RAIL_SYSTEM_CPU_IS_CORTEX_M)
if (LH_RAIL_SYSTEM_CPU_IS_CORTEX_M OR CMAKE_SYSTEM_PROCESSOR MATCHES "^cortex-m")
    message(STATUS "lh: rail CPU layer: Cortex-M (lh/rail/system/cortexm)")
    list(APPEND LH_RAIL_SOURCES src/lh/rail/system/cortexm/cpu.c)
else ()
    message(STATUS "lh: rail CPU layer: the model (lh/rail/system/sim), for tests on a host")
    list(APPEND LH_RAIL_SOURCES src/lh/rail/system/sim/cpu.c)
endif ()

lh_add_library(lh_rail ${LH_RAIL_SOURCES})
target_link_libraries(lh_rail PUBLIC lh_core)

lh_component_tests(rail)
