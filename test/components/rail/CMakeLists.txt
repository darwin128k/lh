# Tests of lh_rail, linked against it and what it stands on (test/CMakeLists.txt).

# rail: tasks, the queue that carries them between threads, the owner's
# mailbox, the executor interface, the inline executor, the thread context, the
# base a platform gives rail and its slot. The thread executor and the loop need the
# OS base, so their tests are with lh_os.
lh_add_test_core(lh_test_rail
        src/lh/rail/bare.cpp
        src/lh/rail/base.cpp
        src/lh/rail/runtime/base.cpp
        src/lh/rail/task.cpp
        src/lh/rail/queue.cpp
        src/lh/rail/mailbox.cpp
        src/lh/rail/executor.cpp
        src/lh/rail/inline.cpp
        src/lh/rail/context.cpp)

lh_check_test_sources()
