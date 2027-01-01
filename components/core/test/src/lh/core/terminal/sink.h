/**
 * @file sink.h
 * @brief A writer that keeps what a terminal would get, and how many writes it took.
 */

#ifndef LH_TEST_TERMINAL_SINK_H
#define LH_TEST_TERMINAL_SINK_H

#include <lh/core/io/writer.h>

#include <string>

struct terminal_sink
{
    std::string text;
    int writes = 0;
    bool broken = false;
    lh_io_writer_t writer;

    terminal_sink()
    {
        lh_io_writer_init(&writer, write, this);
    }

    terminal_sink(const terminal_sink &) = delete;
    terminal_sink &
    operator=(const terminal_sink &) = delete;

    /* What came since the last call. */
    std::string
    take()
    {
        std::string taken;

        taken.swap(text);
        return taken;
    }

    static lh_ssize_t
    write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
    {
        terminal_sink *sink = static_cast<terminal_sink *>(self);

        ++sink->writes;
        if (sink->broken)
        {
            return LH_IO_ERROR;
        }
        sink->text.append(static_cast<const char *>(buf), size);
        return static_cast<lh_ssize_t>(size);
    }
};

#endif /* LH_TEST_TERMINAL_SINK_H */
