# Tests of lh_data, linked against it and what it stands on (test/CMakeLists.txt).

# Web formats, INI and the SQL contract.
lh_add_test_core(lh_test_data
        src/lh/core/web/js/lexer/name.c
        src/lh/core/ini/entry.c
        src/lh/core/ini/parser.c
        src/lh/core/web/json/escape.c
        src/lh/core/web/json/node.c
        src/lh/core/web/json/minify.c
        src/lh/core/web/json/reader.c
        src/lh/core/web/json/writer.c
        src/lh/core/web/ws.c
        src/lh/core/web/xml/attr.c
        src/lh/core/web/xml/char.c
        src/lh/core/web/xml/comment.c
        src/lh/core/web/xml/entity.c
        src/lh/core/web/xml/escape.c
        src/lh/core/web/xml/name.c
        src/lh/core/web/xml/node/entity.c
        src/lh/core/web/xml/node.c
        src/lh/core/web/xml/reader.c
        src/lh/core/web/xml/writer.c
        src/lh/core/web/html/rawtext.c
        src/lh/core/web/html/reader.c
        src/lh/core/web/html/void.c
        src/lh/core/web/js/op.c
        src/lh/core/web/js/node.c
        src/lh/core/web/js/writer.c
        src/lh/core/sql/address.c
        src/lh/core/sql/db.c
        src/lh/core/sql/mysql/query.c
)

# The JavaScript engine of lh/core/web/js: the lexer needs no OS, but the option that
# carries it decides whether it is built here.
if (LH_LIBRARY_OPTION_JS)
    lh_add_test_core(lh_test_js
            src/lh/core/web/js/lexer.c
            src/lh/core/web/js/parser.c
            src/lh/core/web/js/value.c
            src/lh/core/web/js/vm.c)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            src/lh/core/web/js/lexer.c
            src/lh/core/web/js/parser.c
            src/lh/core/web/js/value.c
            src/lh/core/web/js/vm.c)
endif ()

# lh/core/csv: the pull parser, the records it yields and their fields.
lh_add_test_core(lh_test_csv
        src/lh/core/csv/error.c
        src/lh/core/csv/field.c
        src/lh/core/csv/reader.c
        src/lh/core/csv/record.c
        src/lh/core/csv/parser.c
)

lh_add_test_core(lh_test_md
        src/lh/core/md.c
)

# lh/core/xpt: a SAS XPORT v5 dataset read out of memory, and the IBM float in a cell.
lh_add_test_core(lh_test_xpt
        src/lh/core/xpt.c
        src/lh/core/xpt/ibm.c
        src/lh/core/xpt/text.c
        src/lh/core/xpt/header.c
        src/lh/core/xpt/namestr.c
        src/lh/core/xpt/variable.c
)

# lh/core/xlsx: the XML parts of an Excel workbook — shared strings, rows, cells.
lh_add_test_core(lh_test_xlsx
        src/lh/core/xlsx/node.c
        src/lh/core/xlsx/item.c
        src/lh/core/xlsx/ref.c
        src/lh/core/xlsx/cell.c
        src/lh/core/xlsx/strings.c
        src/lh/core/xlsx/row.c
        src/lh/core/xlsx/sheet.c
)

# lh/core/zip: the container and its records. Unpacking a member needs the deflate
# codec, so that one test comes with LH_LIBRARY_OPTION_COMPRESS.
set(LH_TEST_ZIP_SOURCES
        src/lh/core/zip.c
        src/lh/core/zip/central.c
        src/lh/core/zip/eocd.c
        src/lh/core/zip/descriptor.c
        src/lh/core/zip/entry.c
        src/lh/core/zip/extra.c
        src/lh/core/zip/local.c
)
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_TEST_ZIP_SOURCES
            src/lh/core/zip/inflate.c)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            src/lh/core/zip/inflate.c)
endif ()
lh_add_test_core(lh_test_zip ${LH_TEST_ZIP_SOURCES})

lh_check_test_sources()
