/**
 * @file json.cpp
 * @brief Measure reading and writing JSON strings: short and long, plain and escaped.
 */

#include <benchmark/benchmark.h>

#include <lh/core/web/json.h>

#include <cstdint>
#include <string>

/** `{"key":"..."}` with a string of @p size characters, one escape every eight if @p escaped. */
std::string
lh_bench_web_json_text(std::size_t size, bool escaped)
{
    std::string text = "{\"key\":\"";

    for (std::size_t i = 0; i < size; ++i)
    {
        text += escaped && i % 8U == 7U ? "\\n" : "x";
    }
    return text + "\"}";
}

void
BM_web_json_read_string(benchmark::State &state)
{
    const std::string text =
        lh_bench_web_json_text(static_cast<std::size_t>(state.range(0)), state.range(1) != 0);
    lh_str_view_t view;
    lh_str_view_init_by_size(lh_addr_of(view), text.data(), text.size());
    bool read = true;
    for (auto iteration : state)
    {
        lh_web_json_reader_t reader;
        lh_web_json_node_t root;

        lh_web_json_node_init(lh_addr_of(root));
        lh_web_json_reader_init(lh_addr_of(reader), view);
        read = lh_web_json_reader_read(lh_addr_of(reader), lh_addr_of(root)) && read;
        benchmark::DoNotOptimize(lh_web_json_node_get_first(lh_addr_of(root)));
        lh_web_json_node_deinit(lh_addr_of(root));
    }
    if (!read)
    {
        state.SkipWithError("text was not read");
    }
    state.SetBytesProcessed(state.iterations() * static_cast<std::int64_t>(text.size()));
}

BENCHMARK(BM_web_json_read_string)
    ->Args({4, 0})
    ->Args({64, 0})
    ->Args({64, 1})
    ->Args({1024, 0})
    ->Args({1024, 1})
    ->Args({154880, 0});

void
BM_web_json_write_string(benchmark::State &state)
{
    const std::string text =
        lh_bench_web_json_text(static_cast<std::size_t>(state.range(0)), state.range(1) != 0);
    lh_str_view_t view;
    lh_str_view_init_by_size(lh_addr_of(view), text.data(), text.size());
    lh_web_json_node_t root;
    lh_web_json_node_init(lh_addr_of(root));
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(lh_addr_of(reader), view);
    if (!lh_web_json_reader_read(lh_addr_of(reader), lh_addr_of(root)))
    {
        state.SkipWithError("text was not read");
    }
    lh_str_t out;
    lh_str_init(lh_addr_of(out));
    for (auto iteration : state)
    {
        lh_web_json_writer_t writer;

        lh_str_clear(lh_addr_of(out));
        lh_web_json_writer_init(lh_addr_of(writer), lh_addr_of(out), 0U);
        lh_web_json_writer_write(lh_addr_of(writer), lh_addr_of(root));
        benchmark::DoNotOptimize(lh_str_get_size(lh_addr_of(out)));
        benchmark::ClobberMemory();
    }
    lh_str_deinit(lh_addr_of(out));
    lh_web_json_node_deinit(lh_addr_of(root));
    state.SetBytesProcessed(state.iterations() * static_cast<std::int64_t>(text.size()));
}

BENCHMARK(BM_web_json_write_string)
    ->Args({4, 0})
    ->Args({64, 0})
    ->Args({64, 1})
    ->Args({1024, 0})
    ->Args({1024, 1})
    ->Args({154880, 0});
