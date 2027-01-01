# Tests of lh_rail, linked against it and what it stands on (test/CMakeLists.txt).

# rail: tasks, the queue that carries them between threads, the owner's
# mailbox, the executor interface, the inline executor, the thread context, the
# base a platform gives rail and its slot. The thread executor and the loop need the
# OS base, so their tests are with lh_os.
lh_add_test_core(lh_test_rail
        src/lh/rail/bare.c
        src/lh/rail/base.c
        src/lh/rail/runtime/base.c
        src/lh/rail/task.c
        src/lh/rail/queue.c
        src/lh/rail/mailbox.c
        src/lh/rail/executor.c
        src/lh/rail/inline.c
        src/lh/rail/context.c)

lh_check_test_sources()
