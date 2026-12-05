/**
 * @file xpt.h
 * @brief Чтение файлов SAS XPORT v5 (`.xpt`) — формат публичных данных NHANES.
 *
 * Формат разобран по файлам CDC/NCHS (1999–2023), а не по документации:
 *   - заголовки начинаются с "HEADER RECORD*******" и выровнены по 80 байт;
 *   - после заголовка NAMESTR идут записи переменных по 140 байт;
 *   - nvars — десятичное число в поле 53..56 заголовка NAMESTR;
 *   - заголовок OBS (80 байт) завершает шапку, дальше идут данные;
 *   - числовые переменные — 8 байт IEEE754 big-endian, отсутствие — '.';
 *   - символьные — фиксированной длины, дополненные пробелами.
 *
 * Файл целиком читается в память: NHANES-файлы — единицы мегабайт.
 */

#ifndef XPT_H
#define XPT_H

#include <stddef.h>

/** @brief Одна переменная набора данных. */
typedef struct
{
    char name[9];  /**< Имя переменной, до 8 символов. */
    int  is_char;  /**< 1 — символьная, 0 — числовая. */
    int  length;   /**< Длина в байтах. */
    long offset;   /**< Смещение в строке наблюдения. */
} xpt_var_t;

/** @brief Открытый файл XPORT. */
typedef struct
{
    unsigned char *buf;   /**< Содержимое файла целиком. */
    long size;            /**< Размер файла в байтах. */
    xpt_var_t *vars;      /**< Переменные в порядке следования в строке. */
    int nvars;            /**< Сколько переменных. */
    long row_len;         /**< Длина строки наблюдения в байтах. */
    long nobs;            /**< Сколько наблюдений. */
    long data_off;        /**< Смещение начала данных в файле. */
} xpt_t;

/**
 * @brief Открыть и разобрать XPT-файл.
 * @return 1 — успех, 0 — ошибка (файл не найден или формат не распознан).
 */
int xpt_open(xpt_t *self, const char *path);

/** @brief Освободить память. */
void xpt_close(xpt_t *self);

/**
 * @brief Индекс переменной по имени.
 * @return Индекс или -1, если такой переменной нет.
 */
int xpt_var_index(const xpt_t *self, const char *name);

/**
 * @brief Значение числовой переменной.
 * @param missing Выход: 1 — значение отсутствует.
 * @return Значение; при отсутствии возвращает 0.
 */
double xpt_get_num(const xpt_t *self, long row, int var, int *missing);

/**
 * @brief Символьная ли переменная.
 * @return 1 — символьная, 0 — числовая.
 */
int xpt_var_is_char(const xpt_t *self, int var);

/**
 * @brief Значение символьной переменной как строка (копия, без хвостовых пробелов).
 * @param buf Буфер не меньше 256 байт.
 */
void xpt_get_str(const xpt_t *self, long row, int var, char *buf, size_t cap);

#endif /* XPT_H */
