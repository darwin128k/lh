/*
 * wb_csv.h - чтение и запись CSV по правилам RFC 4180.
 *
 * Общий заголовок инструментов nn, которые ходят по данным Всемирного банка.
 * Имена стран и регионов содержат запятые ("Bahamas, The", "Middle East,
 * North Africa"), а имена агрегатов - ещё и скобки: без кавычек строка
 * распадается на лишние поля, и страна теряет доходную группу.
 *
 * Значения в файлах World Bank не содержат ни запятых, ни кавычек, поэтому
 * в правилах писателя и читателя только один особый случай - запятая.
 */

#ifndef NN_TOOLS_WB_CSV_H
#define NN_TOOLS_WB_CSV_H

#include <stdio.h>
#include <string.h>

/**
 * @brief Записать поле CSV.
 *
 * Поле с запятой или кавычкой оборачивается в кавычки, внутренняя кавычка
 * удваивается.
 *
 * @param file Открытый файл.
 * @param text Поле.
 */
static inline void
wb_csv_write_field(FILE *file, const char *text)
{
    int needs_quotes = 0;

    for (const char *p = text; *p != 0; ++p)
    {
        if (*p == ',' || *p == '"' || *p == '\n' || *p == '\r')
        {
            needs_quotes = 1;
            break;
        }
    }
    if (!needs_quotes)
    {
        fputs(text, file);
        return;
    }
    fputc('"', file);
    for (const char *p = text; *p != 0; ++p)
    {
        if (*p == '"')
        {
            fputc('"', file);
        }
        fputc(*p, file);
    }
    fputc('"', file);
}

/**
 * @brief Разобрать строку CSV на поля.
 *
 * Поле в кавычках может содержать запятую; кавычки внутри поля удваиваются.
 *
 * @param line Строка.
 * @param fields Куда класть поля, по одному подряд.
 * @param width Ширина одного поля в байтах.
 * @param max_fields Сколько полей взять.
 * @return Сколько полей разобрано.
 */
static inline int
wb_csv_split(const char *line, char *fields, int width, int max_fields)
{
    int        count = 0;
    const char *p    = line;

    while (count < max_fields)
    {
        char *out    = fields + (size_t) count * (size_t) width;
        int   length = 0;

        if (*p == '"')
        {
            ++p;
            while (*p != 0 && *p != '"')
            {
                if (*p == '"' && p[1] == '"')
                {
                    ++p;
                }
                if (length + 1 < width)
                {
                    out[length++] = *p;
                }
                ++p;
            }
            if (*p == '"')
            {
                ++p;
            }
        }
        else
        {
            while (*p != 0 && *p != ',' && *p != '\n' && *p != '\r')
            {
                if (length + 1 < width)
                {
                    out[length++] = *p;
                }
                ++p;
            }
        }
        out[length] = 0;
        ++count;
        if (*p == ',')
        {
            ++p;
            continue;
        }
        break;
    }
    return count;
}

/**
 * @brief Убрать пробелы по краям строки.
 *
 * В метаданных Всемирного банка регион "Latin America & Caribbean " написан с
 * хвостовым пробелом: без обрезки страна не совпадёт с регионом.
 *
 * @param text Строка на месте.
 */
static inline void
wb_trim(char *text)
{
    size_t length = strlen(text);
    size_t start  = 0;

    while (start < length && (text[start] == ' ' || text[start] == '\t'))
    {
        ++start;
    }
    while (length > start
           && (text[length - 1] == ' ' || text[length - 1] == '\t' || text[length - 1] == '\r'
               || text[length - 1] == '\n'))
    {
        --length;
    }
    if (start > 0)
    {
        memmove(text, text + start, length - start);
    }
    text[length - start] = 0;
}

#endif /* NN_TOOLS_WB_CSV_H */
