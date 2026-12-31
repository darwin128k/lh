# lh_data: the formats of data and what speaks them, over lh_core: XML, JSON, HTML,
# JavaScript, WebSocket frames, Excel, ZIP, CSV, INI, Markdown, SAS XPORT and the SQL
# contract. One part, not one for each: xlsx reads XML, and lh_os needs both the web
# formats and SQL.
set(LH_DATA_SOURCES
        ${LH_LIB_SRC_PATH}/core/web/js/lexer/name.c
        ${LH_LIB_SRC_PATH}/core/web/json/error.c
        ${LH_LIB_SRC_PATH}/core/web/json/escape.c
        ${LH_LIB_SRC_PATH}/core/web/json/node.c
        ${LH_LIB_SRC_PATH}/core/web/json/minify.c
        ${LH_LIB_SRC_PATH}/core/web/json/reader.c
        ${LH_LIB_SRC_PATH}/core/web/json/writer.c
        ${LH_LIB_SRC_PATH}/core/web/ws.c
        ${LH_LIB_SRC_PATH}/core/web/xml/attr.c
        ${LH_LIB_SRC_PATH}/core/web/xml/char.c
        ${LH_LIB_SRC_PATH}/core/web/xml/comment.c
        ${LH_LIB_SRC_PATH}/core/web/xml/entity.c
        ${LH_LIB_SRC_PATH}/core/web/xml/error.c
        ${LH_LIB_SRC_PATH}/core/web/xml/escape.c
        ${LH_LIB_SRC_PATH}/core/web/xml/name.c
        ${LH_LIB_SRC_PATH}/core/web/xml/node/entity.c
        ${LH_LIB_SRC_PATH}/core/web/xml/node.c
        ${LH_LIB_SRC_PATH}/core/web/xml/reader.c
        ${LH_LIB_SRC_PATH}/core/web/xml/writer.c
        ${LH_LIB_SRC_PATH}/core/web/html/rawtext.c
        ${LH_LIB_SRC_PATH}/core/web/html/reader.c
        ${LH_LIB_SRC_PATH}/core/web/html/void.c
        ${LH_LIB_SRC_PATH}/core/web/js/op.c
        ${LH_LIB_SRC_PATH}/core/web/js/node.c
        ${LH_LIB_SRC_PATH}/core/web/js/writer.c

        ${LH_LIB_SRC_PATH}/core/xlsx/node.c
        ${LH_LIB_SRC_PATH}/core/xlsx/item.c
        ${LH_LIB_SRC_PATH}/core/xlsx/ref.c
        ${LH_LIB_SRC_PATH}/core/xlsx/cell.c
        ${LH_LIB_SRC_PATH}/core/xlsx/strings.c
        ${LH_LIB_SRC_PATH}/core/xlsx/row.c
        ${LH_LIB_SRC_PATH}/core/xlsx/sheet.c

        ${LH_LIB_SRC_PATH}/core/zip/eocd.c
        ${LH_LIB_SRC_PATH}/core/zip/entry.c
        ${LH_LIB_SRC_PATH}/core/zip/descriptor.c
        ${LH_LIB_SRC_PATH}/core/zip/extra.c
        ${LH_LIB_SRC_PATH}/core/zip/local.c
        ${LH_LIB_SRC_PATH}/core/zip/central.c
        ${LH_LIB_SRC_PATH}/core/zip.c

        ${LH_LIB_SRC_PATH}/core/csv/error.c
        ${LH_LIB_SRC_PATH}/core/csv/field.c
        ${LH_LIB_SRC_PATH}/core/csv/reader.c
        ${LH_LIB_SRC_PATH}/core/csv/record.c
        ${LH_LIB_SRC_PATH}/core/csv/parser.c

        ${LH_LIB_SRC_PATH}/core/ini/entry.c
        ${LH_LIB_SRC_PATH}/core/ini/error.c
        ${LH_LIB_SRC_PATH}/core/ini/parser.c

        ${LH_LIB_SRC_PATH}/core/md/block.c
        ${LH_LIB_SRC_PATH}/core/md/inline.c

        ${LH_LIB_SRC_PATH}/core/xpt/ibm.c
        ${LH_LIB_SRC_PATH}/core/xpt/text.c
        ${LH_LIB_SRC_PATH}/core/xpt/header.c
        ${LH_LIB_SRC_PATH}/core/xpt/namestr.c
        ${LH_LIB_SRC_PATH}/core/xpt/variable.c
        ${LH_LIB_SRC_PATH}/core/xpt.c

        ${LH_LIB_SRC_PATH}/core/sql/address.c
        ${LH_LIB_SRC_PATH}/core/sql/db.c
        ${LH_LIB_SRC_PATH}/core/sql/driver.c
        ${LH_LIB_SRC_PATH}/core/sql/mysql/query.c
        ${LH_LIB_SRC_PATH}/core/sql/stmt.c
)

# Unpacking a deflated ZIP member needs the codec of lh/core/compress.
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_DATA_SOURCES ${LH_LIB_SRC_PATH}/core/zip/inflate.c)
endif ()

# The JavaScript engine of lh/core/web/js (LH_LIBRARY_OPTION_JS). Our own code, on our
# own bricks; the QuickJS implementation is the reference for the algorithms,
# not a dependency.
if (LH_LIBRARY_OPTION_JS)
    list(APPEND LH_DATA_SOURCES
            ${LH_LIB_SRC_PATH}/core/web/js/lexer.c
            ${LH_LIB_SRC_PATH}/core/web/js/lexer/token.c
            ${LH_LIB_SRC_PATH}/core/web/js/parser.c
            ${LH_LIB_SRC_PATH}/core/web/js/value.c
            ${LH_LIB_SRC_PATH}/core/web/js/object/prop.c
            ${LH_LIB_SRC_PATH}/core/web/js/object.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/fn.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/frame.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/closure.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/builtin.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/gc.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/program.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm/compiler.c
            ${LH_LIB_SRC_PATH}/core/web/js/vm.c
    )
endif ()

lh_add_library(lh_data ${LH_DATA_SOURCES})
target_link_libraries(lh_data PUBLIC lh_core)
