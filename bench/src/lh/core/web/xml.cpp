#include <benchmark/benchmark.h>

#include <lh/core/web/xml.h>

#include <string>

namespace
{

std::string
make_xml_doc(lh_usize_t items)
{
    std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><catalog>";
    for (lh_usize_t i = 0; i < items; ++i)
    {
        xml += "<item id=\"42\" kind=\"widget\" active=\"true\">"
               "<name>Button &amp; Label</name>"
               "<value>12345</value>"
               "<empty/></item>";
    }
    xml += "</catalog>";
    return xml;
}

} // namespace

static void
BM_web_xml_read(benchmark::State &state)
{
    const lh_usize_t items = static_cast<lh_usize_t>(state.range(0));
    const std::string xml = make_xml_doc(items);
    lh_str_view_t view;
    lh_str_view_init_by_size(&view, xml.data(), xml.size());

    for (auto _ : state)
    {
        lh_web_xml_node_t doc;
        lh_web_xml_reader_t reader;
        lh_web_xml_node_init(&doc);
        lh_web_xml_reader_init(&reader, view);
        const lh_bool_t ok = lh_web_xml_reader_read(&reader, &doc);
        benchmark::DoNotOptimize(ok);
        lh_web_xml_node_deinit(&doc);
    }
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) *
                            static_cast<int64_t>(xml.size()));
}

BENCHMARK(BM_web_xml_read)->Arg(8)->Arg(64)->Arg(256);
