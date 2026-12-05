/*
 * xlsx_rows.c - разбор книги Excel в CSV: общие строки и первая страница.
 *
 * usage: xlsx_rows <каталог с распакованным xlsx> [лист]
 *
 * Книга Excel - это zip: внутри xl/sharedStrings.xml (строки) и
 * xl/worksheets/sheetN.xml (страница). Каталог должен быть уже распакован
 * (7z x file.xlsx -o<dir>), читаем только обычный текст, без XML-библиотек.
 *
 * На stdout - CSV: одна строка на строку листа, значения через запятую,
 * поля с запятой или кавычками оборачиваются в кавычки.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STRINGS 4096
#define MAX_STRING  512
#define MAX_ROW     256
#define MAX_CELL    64
#define MAX_COL     64

/**
 * @brief Прочитать весь файл в память.
 * @return NULL, если файла нет.
 */
static char *
slurp(const char *path, size_t *size_out)
{
    FILE  *f;
    char  *buf;
    long   size;
    size_t got;

    f = fopen(path, "rb");
    if (f == NULL)
    {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < 0)
    {
        fclose(f);
        return NULL;
    }
    buf = (char *) malloc((size_t) size + 1U);
    if (buf == NULL)
    {
        fclose(f);
        return NULL;
    }
    got = fread(buf, 1U, (size_t) size, f);
    fclose(f);
    buf[got] = 0;
    *size_out = got;
    return buf;
}

/**
 * @brief Найти подстроку @p needle начиная с @p from.
 * @return Индекс или -1.
 */
static long
find(const char *hay, const char *needle, long from)
{
    const char *p = strstr(hay + from, needle);

    return (p == NULL) ? -1L : (long) (p - hay);
}

/**
 * @brief Текст между позициями @p from и @p to, без разметки.
 */
static void
copy_text(const char *hay, long from, long to, char *out, size_t out_size)
{
    size_t n = 0U;

    while ((from < to) && (n + 1U < out_size))
    {
        out[n++] = hay[from++];
    }
    out[n] = 0;
}

/**
 * @brief Снять XML-разметку и сущности с куска текста.
 */
static void
unescape(char *s)
{
    char *r = s;
    char *w = s;

    while (*r != 0)
    {
        if (r[0] == '&')
        {
            if (strncmp(r, "&amp;", 5) == 0)
            {
                *w++ = '&';
                r += 5;
                continue;
            }
            if (strncmp(r, "&lt;", 4) == 0)
            {
                *w++ = '<';
                r += 4;
                continue;
            }
            if (strncmp(r, "&gt;", 4) == 0)
            {
                *w++ = '>';
                r += 4;
                continue;
            }
            if (strncmp(r, "&quot;", 6) == 0)
            {
                *w++ = '"';
                r += 6;
                continue;
            }
            if (strncmp(r, "&apos;", 6) == 0)
            {
                *w++ = '\'';
                r += 6;
                continue;
            }
        }
        *w++ = *r++;
    }
    *w = 0;
}

/**
 * @brief Прочитать общие строки книги.
 * @return Число строк.
 */
static int
read_shared(const char *dir, char strings[MAX_STRINGS][MAX_STRING])
{
    char  path[1024];
    char *xml;
    long  pos;
    int   count = 0;
    size_t size;

    snprintf(path, sizeof path, "%s/xl/sharedStrings.xml", dir);
    xml = slurp(path, &size);
    if (xml == NULL)
    {
        fprintf(stderr, "xlsx_rows: нет %s\n", path);
        return 0;
    }

    pos = 0L;
    while (count < MAX_STRINGS)
    {
        long s_open;
        long s_close;
        long t_from;
        long t_to;
        char text[MAX_STRING];

        s_open = find(xml, "<si", pos);
        if (s_open < 0L)
        {
            break;
        }
        s_close = find(xml, "</si>", s_open);
        if (s_close < 0L)
        {
            break;
        }
        /* текст может быть в нескольких <t> - берём первый кусок */
        t_from = find(xml, "<t", s_open);
        if ((t_from < 0L) || (t_from > s_close))
        {
            text[0] = 0;
        }
        else
        {
            long gt = find(xml, ">", t_from);

            t_to = find(xml, "</t>", gt);
            if ((t_to < 0L) || (t_to > s_close))
            {
                t_to = s_close;
            }
            copy_text(xml, gt + 1L, t_to, text, sizeof text);
        }
        unescape(text);
        snprintf(strings[count], MAX_STRING, "%s", text);
        ++count;
        pos = s_close + 5L;
    }
    free(xml);
    return count;
}

/**
 * @brief Найти элемент <c ...> (ячейку), не спутав с <col ...> и <cols>.
 * @param from Позиция, с которой искать.
 * @return Индекс или -1.
 */
static long
find_cell(const char *hay, long from)
{
    long pos = from;

    while (pos >= 0L)
    {
        long at = find(hay, "<c", pos);

        if (at < 0L)
        {
            return -1L;
        }
        if ((hay[at + 2] == ' ') || (hay[at + 2] == '>') || (hay[at + 2] == '/'))
        {
            return at;
        }
        pos = at + 2L;
    }
    return -1L;
}

/**
 * @brief Номер колонки из буквенного адреса: A - 0, B - 1, AA - 26.
 */
static int
column_index(const char *ref)
{
    int index = 0;

    while ((*ref >= 'A') && (*ref <= 'Z'))
    {
        index = index * 26 + (*ref - 'A' + 1);
        ++ref;
    }
    return index - 1;
}

/**
 * @brief Вывести поле CSV с кавычками при необходимости.
 */
static void
print_field(const char *value)
{
    int quote = 0;
    const char *p;

    for (p = value; *p != 0; ++p)
    {
        if ((*p == ',') || (*p == '"') || (*p == '\n') || (*p == '\r'))
        {
            quote = 1;
            break;
        }
    }
    if (!quote)
    {
        printf("%s", value);
        return;
    }
    putchar('"');
    for (p = value; *p != 0; ++p)
    {
        if (*p == '"')
        {
            putchar('"');
        }
        putchar(*p);
    }
    putchar('"');
}

int
main(int argc, char **argv)
{
    static char strings[MAX_STRINGS][MAX_STRING];
    char         path[1024];
    char        *xml;
    long         pos;
    long         end;
    int          count;
    int          sheet = 1;
    size_t       size;

    if (argc < 2)
    {
        fprintf(stderr, "usage: xlsx_rows <каталог xlsx> [номер листа]\n");
        return 1;
    }
    if (argc > 2)
    {
        sheet = atoi(argv[2]);
    }

    count = read_shared(argv[1], strings);
    fprintf(stderr, "xlsx_rows: общих строк: %d\n", count);

    snprintf(path, sizeof path, "%s/xl/worksheets/sheet%d.xml", argv[1], sheet);
    xml = slurp(path, &size);
    if (xml == NULL)
    {
        fprintf(stderr, "xlsx_rows: нет %s\n", path);
        return 1;
    }

    pos = 0L;
    end = (long) size;
    while (pos < end)
    {
        long row_open;
        long row_close;
        long cell_pos;
        char cells[MAX_COL][MAX_CELL];
        int  i;

        row_open = find(xml, "<row", pos);
        if (row_open < 0L)
        {
            break;
        }
        row_close = find(xml, "</row>", row_open);
        if (row_close < 0L)
        {
            break;
        }
        for (i = 0; i < MAX_COL; ++i)
        {
            cells[i][0] = 0;
        }

        cell_pos = row_open;
        while (cell_pos < row_close)
        {
            long c_open;
            long c_close;
            long ref_start;
            long ref_end;
            long v_from;
            long v_to;
            long gt;
            int  col;
            char ref[16];
            char value[MAX_CELL];
            char type[16];
            int  self_closing = 0;

            c_open = find_cell(xml, cell_pos);
            if ((c_open < 0L) || (c_open > row_close))
            {
                break;
            }
            gt = find(xml, ">", c_open);
            /* Пустая ячейка бывает самозакрытой: <c r="A2" s="3"/>. Тогда </c>
             * принадлежит следующей ячейке, и искать значение надо до него. */
            if ((gt > 0L) && (xml[gt - 1L] == '/'))
            {
                c_close = gt;
                self_closing = 1;
            }
            else
            {
                c_close = find(xml, "</c>", c_open);
                if ((c_close < 0L) || (c_close > row_close))
                {
                    c_close = row_close;
                }
                self_closing = 0;
            }

            ref_start = find(xml, "r=\"", c_open);
            if ((ref_start >= 0L) && (ref_start < gt))
            {
                ref_end = find(xml, "\"", ref_start + 3L);
                if ((ref_end > 0L) && (ref_end < gt))
                {
                    long n = ref_end - (ref_start + 3L);

                    if ((n > 0L) && (n < (long) sizeof ref))
                    {
                        copy_text(xml, ref_start + 3L, ref_end, ref, sizeof ref);
                    }
                    else
                    {
                        ref[0] = 0;
                    }
                }
                else
                {
                    ref[0] = 0;
                }
            }
            else
            {
                ref[0] = 0;
            }
            col = (ref[0] != 0) ? column_index(ref) : 0;
            if ((col < 0) || (col >= MAX_COL))
            {
                col = 0;
            }

            {
                long t_from = find(xml, "t=\"", c_open);

                type[0] = 0;
                if ((t_from >= 0L) && (t_from < gt))
                {
                    long t_end = find(xml, "\"", t_from + 3L);

                    if ((t_end > 0L) && (t_end < gt))
                    {
                        long n = t_end - (t_from + 3L);

                        if (n < (long) sizeof type)
                        {
                            copy_text(xml, t_from + 3L, t_end, type, sizeof type);
                        }
                    }
                }
            }

            value[0] = 0;
            if (self_closing)
            {
                /* пустая ячейка: значения нет */
            }
            else if (strcmp(type, "s") == 0)
            {
                v_from = find(xml, "<v>", c_open);
                if ((v_from >= 0L) && (v_from < c_close))
                {
                    int index;

                    v_to = find(xml, "</v>", v_from);
                    copy_text(xml, v_from + 3L, v_to, value, sizeof value);
                    index = atoi(value);
                    if ((index >= 0) && (index < count))
                    {
                        snprintf(value, sizeof value, "%s", strings[index]);
                    }
                }
            }
            else if (strcmp(type, "inlineStr") == 0)
            {
                long t_from = find(xml, "<t", c_open);

                if ((t_from >= 0L) && (t_from < c_close))
                {
                    long t_gt = find(xml, ">", t_from);
                    long t_to  = find(xml, "</t>", t_gt);

                    copy_text(xml, t_gt + 1L, t_to, value, sizeof value);
                }
            }
            else
            {
                v_from = find(xml, "<v>", c_open);
                if ((v_from >= 0L) && (v_from < c_close))
                {
                    v_to = find(xml, "</v>", v_from);
                    copy_text(xml, v_from + 3L, v_to, value, sizeof value);
                }
            }
            unescape(value);
            snprintf(cells[col], MAX_CELL, "%s", value);
            cell_pos = self_closing ? (gt + 1L) : (c_close + 4L);
        }

        for (i = 0; i < MAX_COL; ++i)
        {
            if (i > 0)
            {
                putchar(',');
            }
            print_field(cells[i]);
        }
        putchar('\n');
        pos = row_close + 6L;
    }

    free(xml);
    return 0;
}
