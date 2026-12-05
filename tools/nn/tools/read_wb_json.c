/* read_wb_json.c — разбор JSON World Bank в CSV.
 *
 * usage: read_wb_json panel <indicator.json> <out.csv>
 *        read_wb_json countries <countries.json> <out.csv>
 *
 * На входе — ответы API World Bank Open Data:
 *   panel     — панель одного показателя: [ {метаданные}, [ {запись}, ... ] ].
 *               На выходе CSV: iso3,date,value (value пуст, если данных нет).
 *   countries — справочник стран: [ {метаданные}, [ {страна}, ... ] ].
 *               На выходе CSV: iso3,name,region,income,capital,latitude,longitude.
 *
 * Свой разбор JSON, а не библиотека: формат ответов World Bank известен и
 * плоский, а в проекте nn всё считается на C. Разбор общий для обоих видов
 * файлов, поэтому он один.
 *
 * Что важно в разборе:
 *   - поле "value" встречается трижды: в метаданных, внутри "indicator" и
 *     внутри "country". Поэтому запись разбирается по именам полей, а не
 *     поиском подстроки;
 *   - "value" может быть null: данных за год нет, и это не ноль;
 *   - в именах есть \u0026 и прочие escape-последовательности: они
 *     раскрываются, в том числе \uXXXX в UTF-8.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wb_csv.h"

#define MAX_TEXT 256

/** @brief Разборщик: указатель на текущий байт и на конец файла. */
typedef struct
{
    const char *at;
    const char *end;
} wb_t;

/**
 * @brief Пропустить пробелы.
 *
 * @param self Разборщик.
 */
static void
wb_skip(wb_t *self)
{
    while (self->at < self->end && (*self->at == ' ' || *self->at == '\n' || *self->at == '\r'
                                    || *self->at == '\t'))
    {
        ++self->at;
    }
}

/**
 * @brief Записать код символа в UTF-8.
 *
 * @param out Куда писать.
 * @param size Размер буфера.
 * @param at Позиция в буфере.
 * @param code Код символа.
 * @return Новая позиция в буфере.
 */
static int
wb_utf8(char *out, int size, int at, unsigned int code)
{
    if (code < 0x80U)
    {
        if (at + 1 < size)
        {
            out[at++] = (char) code;
        }
        return at;
    }
    if (code < 0x800U)
    {
        if (at + 2 < size)
        {
            out[at++] = (char) (0xC0U | (code >> 6));
            out[at++] = (char) (0x80U | (code & 0x3FU));
        }
        return at;
    }
    if (at + 3 < size)
    {
        out[at++] = (char) (0xE0U | (code >> 12));
        out[at++] = (char) (0x80U | ((code >> 6) & 0x3FU));
        out[at++] = (char) (0x80U | (code & 0x3FU));
    }
    return at;
}

/**
 * @brief Прочитать строку JSON.
 *
 * @param self Разборщик.
 * @param out Куда положить строку без кавычек.
 * @param size Размер буфера.
 * @return 1, если строка прочитана; 0, если нет.
 */
static int
wb_string(wb_t *self, char *out, int size)
{
    int at = 0;

    if (self->at >= self->end || *self->at != '"')
    {
        return 0;
    }
    ++self->at;
    while (self->at < self->end && *self->at != '"')
    {
        char c = *self->at;

        if (c == '\\' && self->at + 1 < self->end)
        {
            ++self->at;
            switch (*self->at)
            {
                case 'n': c = '\n'; break;
                case 't': c = '\t'; break;
                case 'r': c = '\r'; break;
                case 'b': c = '\b'; break;
                case 'f': c = '\f'; break;
                case 'u':
                {
                    unsigned int code = 0U;
                    int          digits = 0;

                    while (digits < 4 && self->at + 1 < self->end)
                    {
                        const char d = self->at[1];

                        if (d >= '0' && d <= '9')
                        {
                            code = code * 16U + (unsigned int) (d - '0');
                        }
                        else if (d >= 'a' && d <= 'f')
                        {
                            code = code * 16U + (unsigned int) (d - 'a' + 10);
                        }
                        else if (d >= 'A' && d <= 'F')
                        {
                            code = code * 16U + (unsigned int) (d - 'A' + 10);
                        }
                        else
                        {
                            break;
                        }
                        ++self->at;
                        ++digits;
                    }
                    ++self->at;
                    if (at < size)
                    {
                        at = wb_utf8(out, size, at, code);
                    }
                    ++self->at;
                    continue;
                }
                default: break;
            }
        }
        if (at < size - 1)
        {
            out[at++] = c;
        }
        ++self->at;
    }
    if (self->at < self->end)
    {
        ++self->at;
    }
    out[at] = 0;
    return 1;
}

/**
 * @brief Прочитать число JSON.
 *
 * @param self Разборщик.
 * @param out Куда положить число.
 * @return 1, если число прочитано; 0, если нет.
 */
static int
wb_number(wb_t *self, double *out)
{
    char  text[64];
    int   at = 0;
    char *stop = NULL;

    while (self->at < self->end && at < (int) sizeof text - 1)
    {
        const char c = *self->at;

        if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E')
        {
            text[at++] = c;
            ++self->at;
            continue;
        }
        break;
    }
    text[at] = 0;
    if (at == 0)
    {
        return 0;
    }
    *out = strtod(text, &stop);
    return (stop != text) ? 1 : 0;
}

/**
 * @brief Пропустить значение любого типа: объект, массив, строку, число, literal.
 *
 * @param self Разборщик.
 * @return 1, если значение пропущено; 0, если нет.
 */
static int
wb_skip_value(wb_t *self)
{
    wb_skip(self);
    if (self->at >= self->end)
    {
        return 0;
    }
    if (*self->at == '{')
    {
        ++self->at;
        wb_skip(self);
        if (self->at < self->end && *self->at == '}')
        {
            ++self->at;
            return 1;
        }
        for (;;)
        {
            char key[MAX_TEXT];

            wb_skip(self);
            if (!wb_string(self, key, (int) sizeof key))
            {
                return 0;
            }
            wb_skip(self);
            if (self->at >= self->end || *self->at != ':')
            {
                return 0;
            }
            ++self->at;
            if (!wb_skip_value(self))
            {
                return 0;
            }
            wb_skip(self);
            if (self->at < self->end && *self->at == ',')
            {
                ++self->at;
                continue;
            }
            if (self->at < self->end && *self->at == '}')
            {
                ++self->at;
                return 1;
            }
            return 0;
        }
    }
    if (*self->at == '[')
    {
        ++self->at;
        wb_skip(self);
        if (self->at < self->end && *self->at == ']')
        {
            ++self->at;
            return 1;
        }
        for (;;)
        {
            if (!wb_skip_value(self))
            {
                return 0;
            }
            wb_skip(self);
            if (self->at < self->end && *self->at == ',')
            {
                ++self->at;
                continue;
            }
            if (self->at < self->end && *self->at == ']')
            {
                ++self->at;
                return 1;
            }
            return 0;
        }
    }
    if (*self->at == '"')
    {
        char text[MAX_TEXT];

        return wb_string(self, text, (int) sizeof text);
    }
    if (*self->at == 'n' || *self->at == 't' || *self->at == 'f')
    {
        /* null, true, false: литерал из букв. */
        while (self->at < self->end && *self->at >= 'a' && *self->at <= 'z')
        {
            ++self->at;
        }
        return 1;
    }
    {
        double value = 0.0;

        return wb_number(self, &value);
    }
}

/**
 * @brief Прочитать объект и взять из него поле "value".
 *
 * Так достаётся название региона и уровня дохода: они лежат во вложенном
 * объекте {"id":..., "value":...}.
 *
 * @param self Разборщик.
 * @param out Куда положить значение.
 * @param size Размер буфера.
 * @return 1, если объект разобран; 0, если нет.
 */
static int
wb_object_value(wb_t *self, char *out, int size)
{
    out[0] = 0;
    wb_skip(self);
    if (self->at >= self->end || *self->at != '{')
    {
        return 0;
    }
    ++self->at;
    for (;;)
    {
        char key[MAX_TEXT];

        wb_skip(self);
        if (!wb_string(self, key, (int) sizeof key))
        {
            return 0;
        }
        wb_skip(self);
        if (self->at >= self->end || *self->at != ':')
        {
            return 0;
        }
        ++self->at;
        wb_skip(self);
        if (strcmp(key, "value") == 0 && self->at < self->end && *self->at == '"')
        {
            wb_string(self, out, size);
        }
        else if (!wb_skip_value(self))
        {
            return 0;
        }
        wb_skip(self);
        if (self->at < self->end && *self->at == ',')
        {
            ++self->at;
            continue;
        }
        if (self->at < self->end && *self->at == '}')
        {
            ++self->at;
            return 1;
        }
        return 0;
    }
}

/**
 * @brief Разобрать панель показателя.
 *
 * @param path Файл панели.
 * @param out Файл CSV.
 * @return 0, если всё разобрано; 1, если нет.
 */
static int
wb_panel(const char *path, const char *out)
{
    FILE       *file = fopen(path, "rb");
    FILE       *csv;
    char       *buffer;
    long        size;
    wb_t        parser;
    int         records = 0;

    if (file == NULL)
    {
        fprintf(stderr, "read_wb_json: не могу открыть %s\n", path);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    rewind(file);
    buffer = (char *) malloc((size_t) size + 1U);
    if (buffer == NULL)
    {
        fclose(file);
        return 1;
    }
    if (fread(buffer, 1, (size_t) size, file) != (size_t) size)
    {
        free(buffer);
        fclose(file);
        return 1;
    }
    fclose(file);
    buffer[size] = 0;

    csv = fopen(out, "wb");
    if (csv == NULL)
    {
        fprintf(stderr, "read_wb_json: не могу создать %s\n", out);
        free(buffer);
        return 1;
    }
    fprintf(csv, "iso3,date,value\n");

    parser.at  = buffer;
    parser.end = buffer + size;
    wb_skip(&parser);
    if (parser.at >= parser.end || *parser.at != '[')
    {
        fprintf(stderr, "read_wb_json: %s не начинается с массива\n", path);
        free(buffer);
        fclose(csv);
        return 1;
    }
    ++parser.at;
    /* Метаданные: первый элемент массива. */
    if (!wb_skip_value(&parser))
    {
        fprintf(stderr, "read_wb_json: %s — метаданные не разобраны\n", path);
        free(buffer);
        fclose(csv);
        return 1;
    }
    wb_skip(&parser);
    if (parser.at >= parser.end || *parser.at != ',')
    {
        fprintf(stderr, "read_wb_json: %s — нет массива записей\n", path);
        free(buffer);
        fclose(csv);
        return 1;
    }
    ++parser.at;
    wb_skip(&parser);
    if (parser.at >= parser.end || *parser.at != '[')
    {
        fprintf(stderr, "read_wb_json: %s — нет массива записей\n", path);
        free(buffer);
        fclose(csv);
        return 1;
    }
    ++parser.at;
    for (;;)
    {
        char   iso3[MAX_TEXT];
        char   date[MAX_TEXT];
        double value = 0.0;
        int    has_value = 0;

        iso3[0] = 0;
        date[0] = 0;
        wb_skip(&parser);
        if (parser.at >= parser.end || *parser.at != '{')
        {
            break;
        }
        ++parser.at;
        for (;;)
        {
            char key[MAX_TEXT];

            wb_skip(&parser);
            if (!wb_string(&parser, key, (int) sizeof key))
            {
                break;
            }
            wb_skip(&parser);
            if (parser.at >= parser.end || *parser.at != ':')
            {
                break;
            }
            ++parser.at;
            wb_skip(&parser);
            if (strcmp(key, "countryiso3code") == 0 && parser.at < parser.end
                && *parser.at == '"')
            {
                wb_string(&parser, iso3, (int) sizeof iso3);
            }
            else if (strcmp(key, "date") == 0 && parser.at < parser.end && *parser.at == '"')
            {
                wb_string(&parser, date, (int) sizeof date);
            }
            else if (strcmp(key, "value") == 0 && parser.at < parser.end
                     && *parser.at != 'n' && *parser.at != 'N')
            {
                has_value = wb_number(&parser, &value);
            }
            else if (!wb_skip_value(&parser))
            {
                break;
            }
            wb_skip(&parser);
            if (parser.at < parser.end && *parser.at == ',')
            {
                ++parser.at;
                continue;
            }
            if (parser.at < parser.end && *parser.at == '}')
            {
                ++parser.at;
            }
            break;
        }
        if (iso3[0] != 0 && date[0] != 0)
        {
            if (has_value)
            {
                fprintf(csv, "%s,%s,%.12g\n", iso3, date, value);
            }
            else
            {
                fprintf(csv, "%s,%s,\n", iso3, date);
            }
            ++records;
        }
        wb_skip(&parser);
        if (parser.at < parser.end && *parser.at == ',')
        {
            ++parser.at;
            continue;
        }
        break;
    }
    fclose(csv);
    free(buffer);
    fprintf(stderr, "read_wb_json: %s — записей %d\n", path, records);
    return 0;
}

/**
 * @brief Разобрать справочник стран.
 *
 * @param path Файл справочника.
 * @param out Файл CSV.
 * @return 0, если всё разобрано; 1, если нет.
 */
static int
wb_countries(const char *path, const char *out)
{
    FILE *file = fopen(path, "rb");
    FILE *csv;
    char *buffer;
    long  size;
    wb_t  parser;
    int   countries = 0;

    if (file == NULL)
    {
        fprintf(stderr, "read_wb_json: не могу открыть %s\n", path);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    rewind(file);
    buffer = (char *) malloc((size_t) size + 1U);
    if (buffer == NULL)
    {
        fclose(file);
        return 1;
    }
    if (fread(buffer, 1, (size_t) size, file) != (size_t) size)
    {
        free(buffer);
        fclose(file);
        return 1;
    }
    fclose(file);
    buffer[size] = 0;

    csv = fopen(out, "wb");
    if (csv == NULL)
    {
        fprintf(stderr, "read_wb_json: не могу создать %s\n", out);
        free(buffer);
        return 1;
    }
    fprintf(csv, "iso3,name,region,income,capital,latitude,longitude\n");

    parser.at  = buffer;
    parser.end = buffer + size;
    wb_skip(&parser);
    if (parser.at >= parser.end || *parser.at != '[')
    {
        fprintf(stderr, "read_wb_json: %s не начинается с массива\n", path);
        free(buffer);
        fclose(csv);
        return 1;
    }
    ++parser.at;
    if (!wb_skip_value(&parser))
    {
        free(buffer);
        fclose(csv);
        return 1;
    }
    wb_skip(&parser);
    if (parser.at >= parser.end || *parser.at != ',')
    {
        free(buffer);
        fclose(csv);
        return 1;
    }
    ++parser.at;
    wb_skip(&parser);
    if (parser.at >= parser.end || *parser.at != '[')
    {
        free(buffer);
        fclose(csv);
        return 1;
    }
    ++parser.at;
    for (;;)
    {
        char iso3[MAX_TEXT];
        char name[MAX_TEXT];
        char region[MAX_TEXT];
        char income[MAX_TEXT];
        char capital[MAX_TEXT];
        char latitude[MAX_TEXT];
        char longitude[MAX_TEXT];

        iso3[0] = 0;
        name[0] = 0;
        region[0] = 0;
        income[0] = 0;
        capital[0] = 0;
        latitude[0] = 0;
        longitude[0] = 0;
        wb_skip(&parser);
        if (parser.at >= parser.end || *parser.at != '{')
        {
            break;
        }
        ++parser.at;
        for (;;)
        {
            char key[MAX_TEXT];

            wb_skip(&parser);
            if (!wb_string(&parser, key, (int) sizeof key))
            {
                break;
            }
            wb_skip(&parser);
            if (parser.at >= parser.end || *parser.at != ':')
            {
                break;
            }
            ++parser.at;
            wb_skip(&parser);
            if (strcmp(key, "id") == 0 && parser.at < parser.end && *parser.at == '"')
            {
                wb_string(&parser, iso3, (int) sizeof iso3);
            }
            else if (strcmp(key, "name") == 0 && parser.at < parser.end && *parser.at == '"')
            {
                wb_string(&parser, name, (int) sizeof name);
            }
            else if (strcmp(key, "region") == 0)
            {
                wb_object_value(&parser, region, (int) sizeof region);
            }
            else if (strcmp(key, "incomeLevel") == 0)
            {
                wb_object_value(&parser, income, (int) sizeof income);
            }
            else if (strcmp(key, "capitalCity") == 0 && parser.at < parser.end
                     && *parser.at == '"')
            {
                wb_string(&parser, capital, (int) sizeof capital);
            }
            else if (strcmp(key, "latitude") == 0 && parser.at < parser.end
                     && *parser.at == '"')
            {
                wb_string(&parser, latitude, (int) sizeof latitude);
            }
            else if (strcmp(key, "longitude") == 0 && parser.at < parser.end
                     && *parser.at == '"')
            {
                wb_string(&parser, longitude, (int) sizeof longitude);
            }
            else if (!wb_skip_value(&parser))
            {
                break;
            }
            wb_skip(&parser);
            if (parser.at < parser.end && *parser.at == ',')
            {
                ++parser.at;
                continue;
            }
            if (parser.at < parser.end && *parser.at == '}')
            {
                ++parser.at;
            }
            break;
        }
        if (iso3[0] != 0)
        {
            wb_csv_write_field(csv, iso3);
            fputc(',', csv);
            wb_csv_write_field(csv, name);
            fputc(',', csv);
            wb_csv_write_field(csv, region);
            fputc(',', csv);
            wb_csv_write_field(csv, income);
            fputc(',', csv);
            wb_csv_write_field(csv, capital);
            fputc(',', csv);
            wb_csv_write_field(csv, latitude);
            fputc(',', csv);
            wb_csv_write_field(csv, longitude);
            fputc('\n', csv);
            ++countries;
        }
        wb_skip(&parser);
        if (parser.at < parser.end && *parser.at == ',')
        {
            ++parser.at;
            continue;
        }
        break;
    }
    fclose(csv);
    free(buffer);
    fprintf(stderr, "read_wb_json: %s — стран %d\n", path, countries);
    return 0;
}

int
main(int argc, char **argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: read_wb_json panel|countries <in.json> <out.csv>\n");
        return 1;
    }
    if (strcmp(argv[1], "panel") == 0)
    {
        return wb_panel(argv[2], argv[3]);
    }
    if (strcmp(argv[1], "countries") == 0)
    {
        return wb_countries(argv[2], argv[3]);
    }
    fprintf(stderr, "read_wb_json: неизвестный режим %s\n", argv[1]);
    return 1;
}
