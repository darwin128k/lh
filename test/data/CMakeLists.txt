# Tests of lh_data, linked against it and what it stands on (test/CMakeLists.txt).

# Web formats, INI and the SQL contract.
lh_add_test_core(lh_test_data
        src/lh/core/web/js/name.cpp
        src/lh/core/ini/entry.cpp
        src/lh/core/ini/parser.cpp
        src/lh/core/web/json/escape.cpp
        src/lh/core/web/json/node.cpp
        src/lh/core/web/json/minify.cpp
        src/lh/core/web/json/reader.cpp
        src/lh/core/web/json/writer.cpp
        src/lh/core/web/ws.cpp
        src/lh/core/web/xml/attr.cpp
        src/lh/core/web/xml/char.cpp
        src/lh/core/web/xml/comment.cpp
        src/lh/core/web/xml/entity.cpp
        src/lh/core/web/xml/escape.cpp
        src/lh/core/web/xml/name.cpp
        src/lh/core/web/xml/node/entity.cpp
        src/lh/core/web/xml/node.cpp
        src/lh/core/web/xml/reader.cpp
        src/lh/core/web/xml/writer.cpp
        src/lh/core/web/html/rawtext.cpp
        src/lh/core/web/html/reader.cpp
        src/lh/core/web/html/void.cpp
        src/lh/core/web/js/op.cpp
        src/lh/core/web/js/node.cpp
        src/lh/core/web/js/writer.cpp
        src/lh/core/sql/address.cpp
        src/lh/core/sql/db.cpp
        src/lh/core/sql/mysql/query.cpp
)

# The JavaScript engine of lh/core/web/js: the lexer needs no OS, but the option that
# carries it decides whether it is built here.
if (LH_LIBRARY_OPTION_JS)
    lh_add_test_core(lh_test_js
            src/lh/core/web/js/lexer.cpp
            src/lh/core/web/js/parser.cpp
            src/lh/core/web/js/value.cpp
            src/lh/core/web/js/vm.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            src/lh/core/web/js/lexer.cpp
            src/lh/core/web/js/parser.cpp
            src/lh/core/web/js/value.cpp
            src/lh/core/web/js/vm.cpp)
endif ()

# lh/core/csv: the pull parser, the records it yields and their fields.
lh_add_test_core(lh_test_csv
        src/lh/core/csv/error.cpp
        src/lh/core/csv/field.cpp
        src/lh/core/csv/reader.cpp
        src/lh/core/csv/record.cpp
        src/lh/core/csv/parser.cpp
)

lh_add_test_core(lh_test_md
        src/lh/core/md.cpp
)

# lh/core/xpt: a SAS XPORT v5 dataset read out of memory, and the IBM float in a cell.
lh_add_test_core(lh_test_xpt
        src/lh/core/xpt.cpp
        src/lh/core/xpt/ibm.cpp
        src/lh/core/xpt/text.cpp
        src/lh/core/xpt/header.cpp
        src/lh/core/xpt/namestr.cpp
        src/lh/core/xpt/variable.cpp
)

# lh/core/xlsx: the XML parts of an Excel workbook — shared strings, rows, cells.
lh_add_test_core(lh_test_xlsx
        src/lh/core/xlsx/node.cpp
        src/lh/core/xlsx/item.cpp
        src/lh/core/xlsx/ref.cpp
        src/lh/core/xlsx/cell.cpp
        src/lh/core/xlsx/strings.cpp
        src/lh/core/xlsx/row.cpp
        src/lh/core/xlsx/sheet.cpp
)

# lh/core/zip: the container and its records. Unpacking a member needs the deflate
# codec, so that one test comes with LH_LIBRARY_OPTION_COMPRESS.
set(LH_TEST_ZIP_SOURCES
        src/lh/core/zip.cpp
        src/lh/core/zip/central.cpp
        src/lh/core/zip/eocd.cpp
        src/lh/core/zip/descriptor.cpp
        src/lh/core/zip/entry.cpp
        src/lh/core/zip/extra.cpp
        src/lh/core/zip/local.cpp
)
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_TEST_ZIP_SOURCES
            src/lh/core/zip/inflate.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            src/lh/core/zip/inflate.cpp)
endif ()
lh_add_test_core(lh_test_zip ${LH_TEST_ZIP_SOURCES})

lh_check_test_sources()
