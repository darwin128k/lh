/* build_world_panel.c — сводная панель стран и полнота показателей по годам.
 *
 * usage: build_world_panel <countries.csv> <indicator.csv>... <out_panel.csv> <out_report.csv>
 *
 * На входе:
 *   countries.csv — iso3,name,region,income,capital,latitude,longitude (из
 *                   read_wb_json countries). Агрегаты отбрасываются: у них
 *                   регион "Aggregates", и страны это не они;
 *   indicator.csv — iso3,date,value (из read_wb_json panel).
 *
 * На выходе:
 *   panel.csv  — по строке страна и год: iso3,name,region,income,<10 показателей>;
 *   report.csv — по строке показатель и год: сколько стран имеют значение,
 *                сколько стран без значения.
 *
 * Зачем год и страна рядом: у разных стран данные за разные годы (крупные
 * страны перестают публиковать раньше мелких), и год измерения — часть
 * значения. Показывать это надо, а не прятать.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wb_csv.h"

#define MAX_COUNTRIES 512
#define MAX_INDICATORS 16
#define MAX_TEXT 128
#define FIRST_YEAR 1990
#define LAST_YEAR 2025
#define YEAR_COUNT (LAST_YEAR - FIRST_YEAR + 1)

/** @brief Страна из справочника. */
typedef struct
{
    char iso3[16];
    char name[MAX_TEXT];
    char region[MAX_TEXT];
    char income[MAX_TEXT];
    char capital[MAX_TEXT];
    char latitude[32];
    char longitude[32];
} country_t;

static country_t g_countries[MAX_COUNTRIES];
static int        g_country_count = 0;

/**
 * @brief Значения по странам, годам и показателям. */
static double g_values[MAX_COUNTRIES][YEAR_COUNT][MAX_INDICATORS];

/**
 * @brief Есть ли значение: отдельно от самого значения.
 *
 * Ноль — законное измерение (инфляция 0 %, койки 0 у бедной страны), и по
 * одному значению его не отличить от «данных нет».
 */
static char g_has[MAX_COUNTRIES][YEAR_COUNT][MAX_INDICATORS];

/**
 * @brief Имя показателя по номеру.
 *
 * Собственные буферы, а не указатели на локальные переменные: указатель на
 * локальный буфер живёт до конца функции, и все строки отчёта получили бы
 * имя последнего показателя.
 */
static char g_indicator_names[MAX_INDICATORS][MAX_TEXT];

/**
 * @brief Найти страну по коду.
 *
 * @param iso3 Код страны.
 * @return Номер страны или -1.
 */
static int
find_country(const char *iso3)
{
    for (int i = 0; i < g_country_count; ++i)
    {
        if (strcmp(g_countries[i].iso3, iso3) == 0)
        {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Прочитать справочник стран.
 *
 * @param path Файл справочника.
 * @return 0, если прочитан; 1, если нет.
 */
static int
read_countries(const char *path)
{
    FILE *file = fopen(path, "r");
    char  line[1024];

    if (file == NULL)
    {
        fprintf(stderr, "build_world_panel: не могу открыть %s\n", path);
        return 1;
    }
    if (fgets(line, sizeof(line), file) == NULL)
    {
        fclose(file);
        return 1;
    }
    while (fgets(line, sizeof(line), file) != NULL)
    {
        char fields[7][MAX_TEXT];
        int  count;

        count = wb_csv_split(line, (char *) fields, MAX_TEXT, 7);
        if (count < 7 || g_country_count >= MAX_COUNTRIES)
        {
            continue;
        }
        for (int i = 0; i < 7; ++i)
        {
            wb_trim(fields[i]);
        }
        if (fields[0][0] == 0 || fields[2][0] == 0)
        {
            continue;
        }
        if (strcmp(fields[2], "Aggregates") == 0)
        {
            continue;
        }
        country_t *country = &g_countries[g_country_count];

        snprintf(country->iso3, sizeof country->iso3, "%.15s", fields[0]);
        snprintf(country->name, sizeof country->name, "%s", fields[1]);
        snprintf(country->region, sizeof country->region, "%s", fields[2]);
        snprintf(country->income, sizeof country->income, "%s", fields[3]);
        snprintf(country->capital, sizeof country->capital, "%s", fields[4]);
        snprintf(country->latitude, sizeof country->latitude, "%.31s", fields[5]);
        snprintf(country->longitude, sizeof country->longitude, "%.31s", fields[6]);
        ++g_country_count;
    }
    fclose(file);
    return 0;
}

/**
 * @brief Прочитать панель одного показателя в таблицу значений.
 *
 * @param path Файл панели.
 * @param indicator Номер показателя.
 * @return 0, если прочитан; 1, если нет.
 */
static int
read_panel(const char *path, int indicator)
{
    FILE *file = fopen(path, "r");
    char  line[512];
    int   rows = 0;

    if (file == NULL)
    {
        fprintf(stderr, "build_world_panel: не могу открыть %s\n", path);
        return 1;
    }
    if (fgets(line, sizeof(line), file) == NULL)
    {
        fclose(file);
        return 1;
    }
    while (fgets(line, sizeof(line), file) != NULL)
    {
        char   iso3[16];
        char   date[16];
        char   value[64];
        int    year;
        int    index;
        double number;

        value[0] = 0;
        if (sscanf(line, "%15[^,],%15[^,],%63s", iso3, date, value) < 3)
        {
            continue;
        }
        year = atoi(date);
        if (year < FIRST_YEAR || year > LAST_YEAR)
        {
            continue;
        }
        index = find_country(iso3);
        if (index < 0)
        {
            continue;
        }
        number = atof(value);
        g_values[index][year - FIRST_YEAR][indicator] = number;
        g_has[index][year - FIRST_YEAR][indicator] = 1;
        ++rows;
    }
    fclose(file);
    fprintf(stderr, "build_world_panel: %s — значений %d\n", path, rows);
    return 0;
}

int
main(int argc, char **argv)
{
    const char *path_countries;
    const char *path_panel;
    const char *path_report;
    FILE       *panel;
    FILE       *report;
    int         indicator_count;

    if (argc < 5)
    {
        fprintf(stderr,
                "usage: build_world_panel <countries.csv> <indicator.csv>... <panel.csv> "
                "<report.csv>\n");
        return 1;
    }
    path_countries = argv[1];
    path_panel     = argv[argc - 2];
    path_report    = argv[argc - 1];
    indicator_count = argc - 4;
    if (indicator_count > MAX_INDICATORS)
    {
        fprintf(stderr, "build_world_panel: слишком много показателей\n");
        return 1;
    }
    for (int i = 0; i < MAX_COUNTRIES; ++i)
    {
        for (int y = 0; y < YEAR_COUNT; ++y)
        {
            for (int ind = 0; ind < MAX_INDICATORS; ++ind)
            {
                g_values[i][y][ind] = 0.0;
            }
        }
    }
    if (read_countries(path_countries) != 0)
    {
        return 1;
    }
    fprintf(stderr, "build_world_panel: стран %d\n", g_country_count);

    {
        char regions[MAX_COUNTRIES][MAX_TEXT];
        int  region_count = 0;

        for (int c = 0; c < g_country_count; ++c)
        {
            int known = 0;

            for (int r = 0; r < region_count; ++r)
            {
                if (strcmp(regions[r], g_countries[c].region) == 0)
                {
                    known = 1;
                    break;
                }
            }
            if (!known)
            {
                snprintf(regions[region_count], MAX_TEXT, "%s", g_countries[c].region);
                ++region_count;
            }
        }
        fprintf(stderr, "build_world_panel: регионов %d:", region_count);
        for (int r = 0; r < region_count; ++r)
        {
            fprintf(stderr, " [%s]", regions[r]);
        }
        fprintf(stderr, "\n");
    }

    for (int i = 0; i < indicator_count; ++i)
    {
        const char *base = argv[2 + i];
        const char *slash = strrchr(base, '/');
        const char *back = strrchr(base, '\\');
        size_t      length;

        if (back != NULL && (slash == NULL || back > slash))
        {
            slash = back;
        }
        base = (slash != NULL) ? slash + 1 : base;
        length = strlen(base);
        if (length > 3 && strncmp(base, "wb_", 3) == 0)
        {
            base += 3;
            length -= 3;
        }
        if (length > 4 && strcmp(base + length - 4, ".csv") == 0)
        {
            length -= 4;
        }
        snprintf(g_indicator_names[i], sizeof g_indicator_names[0], "%.*s", (int) length, base);
        for (int j = 0; j < i; ++j)
        {
            if (strcmp(g_indicator_names[i], g_indicator_names[j]) == 0)
            {
                fprintf(stderr, "build_world_panel: показатель %s повторяется\n",
                        g_indicator_names[i]);
                return 1;
            }
        }
        if (read_panel(argv[2 + i], i) != 0)
        {
            return 1;
        }
    }

    panel = fopen(path_panel, "wb");
    if (panel == NULL)
    {
        fprintf(stderr, "build_world_panel: не могу создать %s\n", path_panel);
        return 1;
    }
    fprintf(panel, "iso3,name,region,income,year");
    for (int i = 0; i < indicator_count; ++i)
    {
        fprintf(panel, ",%s", g_indicator_names[i]);
    }
    fprintf(panel, "\n");
    for (int c = 0; c < g_country_count; ++c)
    {
        for (int y = 0; y < YEAR_COUNT; ++y)
        {
            fprintf(panel, "%s,", g_countries[c].iso3);
            wb_csv_write_field(panel, g_countries[c].name);
            fputc(',', panel);
            wb_csv_write_field(panel, g_countries[c].region);
            fputc(',', panel);
            wb_csv_write_field(panel, g_countries[c].income);
            fprintf(panel, ",%d", FIRST_YEAR + y);
            for (int i = 0; i < indicator_count; ++i)
            {
                if (g_has[c][y][i])
                {
                    fprintf(panel, ",%.12g", g_values[c][y][i]);
                }
                else
                {
                    fprintf(panel, ",");
                }
            }
            fprintf(panel, "\n");
        }
    }
    fclose(panel);

    report = fopen(path_report, "wb");
    if (report == NULL)
    {
        fprintf(stderr, "build_world_panel: не могу создать %s\n", path_report);
        return 1;
    }
    fprintf(report, "indicator,year,countries_with_value,countries_total\n");
    for (int i = 0; i < indicator_count; ++i)
    {
        for (int y = 0; y < YEAR_COUNT; ++y)
        {
            int with = 0;

            for (int c = 0; c < g_country_count; ++c)
            {
                if (g_has[c][y][i])
                {
                    ++with;
                }
            }
            fprintf(report, "%s,%d,%d,%d\n", g_indicator_names[i], FIRST_YEAR + y, with,
                    g_country_count);
        }
    }
    fclose(report);
    return 0;
}
