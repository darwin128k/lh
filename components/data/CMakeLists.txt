cmake_minimum_required(VERSION 3.13)
project(lh_data LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")
lh_require(core)

# lh_data: the formats of data and what speaks them, over lh_core: XML, JSON, HTML,
# JavaScript, WebSocket frames, Excel, ZIP, CSV, INI, Markdown, SAS XPORT and the SQL
# contract. One part, not one for each: xlsx reads XML, and lh_os needs both the web
# formats and SQL.
set(LH_DATA_SOURCES
        src/lh/core/web/js/lexer/name.c
        src/lh/core/web/json/error.c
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
        src/lh/core/web/xml/error.c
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

        src/lh/core/xlsx/node.c
        src/lh/core/xlsx/item.c
        src/lh/core/xlsx/ref.c
        src/lh/core/xlsx/cell.c
        src/lh/core/xlsx/strings.c
        src/lh/core/xlsx/row.c
        src/lh/core/xlsx/sheet.c

        src/lh/core/zip/eocd.c
        src/lh/core/zip/entry.c
        src/lh/core/zip/descriptor.c
        src/lh/core/zip/extra.c
        src/lh/core/zip/local.c
        src/lh/core/zip/central.c
        src/lh/core/zip.c

        src/lh/core/csv/error.c
        src/lh/core/csv/field.c
        src/lh/core/csv/reader.c
        src/lh/core/csv/record.c
        src/lh/core/csv/parser.c

        src/lh/core/ini/entry.c
        src/lh/core/ini/error.c
        src/lh/core/ini/parser.c

        src/lh/core/md/block.c
        src/lh/core/md/inline.c

        src/lh/core/xpt/ibm.c
        src/lh/core/xpt/text.c
        src/lh/core/xpt/header.c
        src/lh/core/xpt/namestr.c
        src/lh/core/xpt/variable.c
        src/lh/core/xpt.c

        src/lh/core/sql/address.c
        src/lh/core/sql/db.c
        src/lh/core/sql/driver.c
        src/lh/core/sql/mysql/query.c
        src/lh/core/sql/stmt.c
)

# Unpacking a deflated ZIP member needs the codec of lh/core/compress.
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_DATA_SOURCES src/lh/core/zip/inflate.c)
endif ()

# The JavaScript engine of lh/core/web/js (LH_LIBRARY_OPTION_JS). Our own code, on our
# own bricks; the QuickJS implementation is the reference for the algorithms,
# not a dependency.
if (LH_LIBRARY_OPTION_JS)
    list(APPEND LH_DATA_SOURCES
            src/lh/core/web/js/lexer.c
            src/lh/core/web/js/lexer/token.c
            src/lh/core/web/js/parser.c
            src/lh/core/web/js/value.c
            src/lh/core/web/js/object/prop.c
            src/lh/core/web/js/object.c
            src/lh/core/web/js/vm/fn.c
            src/lh/core/web/js/vm/frame.c
            src/lh/core/web/js/vm/closure.c
            src/lh/core/web/js/vm/builtin.c
            src/lh/core/web/js/vm/gc.c
            src/lh/core/web/js/vm/program.c
            src/lh/core/web/js/vm/compiler.c
            src/lh/core/web/js/vm.c
    )
endif ()

lh_add_library(lh_data ${LH_DATA_SOURCES})
target_link_libraries(lh_data PUBLIC lh_core)

lh_component_tests(data)
