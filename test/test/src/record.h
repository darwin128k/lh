/**
 * @file record.h
 * @brief A writer that keeps what a run writes, for the tests of lh_test.
 */

#ifndef LH_TEST_RECORD_H
#define LH_TEST_RECORD_H

#include <string>

#include <lh/core/io/writer.h>

namespace lh::test
{

/** @brief Everything written so far. */
struct record
{
    std::string text;

    record()
    {
        lh_io_writer_init(&sink, append, this);
    }

    record(const record &) = delete;
    record &
    operator=(const record &) = delete;

    /** @brief The writer, valid as long as the record. */
    lh_io_writer_t *
    writer()
    {
        return &sink;
    }

  private:
    lh_io_writer_t sink;

    static lh_ssize_t
    append(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
    {
        static_cast<record *>(self)->text.append(static_cast<const char *>(buf), size);
        return static_cast<lh_ssize_t>(size);
    }
};

} // namespace lh::test

#endif /* LH_TEST_RECORD_H */
