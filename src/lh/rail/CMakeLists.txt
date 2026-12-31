# lh_rail: tasks, the queue between threads, executors and the loop, over lh_core.
# The base a platform gives it is a slot: lh_os fills it from the operating system,
# rail/bare.c from the CPU alone.
set(LH_RAIL_SOURCES
        ${LH_LIB_SRC_PATH}/rail/task.c
        ${LH_LIB_SRC_PATH}/rail/queue.c
        ${LH_LIB_SRC_PATH}/rail/mailbox.c
        ${LH_LIB_SRC_PATH}/rail/executor.c
        ${LH_LIB_SRC_PATH}/rail/inline.c
        ${LH_LIB_SRC_PATH}/rail/context.c
        ${LH_LIB_SRC_PATH}/rail/base.c
        ${LH_LIB_SRC_PATH}/rail/runtime/base.c
        ${LH_LIB_SRC_PATH}/rail/loop.c
        ${LH_LIB_SRC_PATH}/rail/thread.c
        ${LH_LIB_SRC_PATH}/rail/bare.c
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
    list(APPEND LH_RAIL_SOURCES ${LH_LIB_SRC_PATH}/rail/system/cortexm/cpu.c)
else ()
    message(STATUS "lh: rail CPU layer: the model (lh/rail/system/sim), for tests on a host")
    list(APPEND LH_RAIL_SOURCES ${LH_LIB_SRC_PATH}/rail/system/sim/cpu.c)
endif ()

lh_add_library(lh_rail ${LH_RAIL_SOURCES})
target_link_libraries(lh_rail PUBLIC lh_core)
