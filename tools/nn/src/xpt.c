#include "xpt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static long
find_bytes(const unsigned char *buf, long size, const char *pattern, long from)
{
    const long plen = (long)strlen(pattern);

    for (long i = from; i + plen <= size; ++i)
    {
        if (memcmp(buf + i, pattern, (size_t)plen) == 0)
        {
            return i;
        }
    }
    return -1;
}

static int
read_int_be(const unsigned char *p, int width)
{
    int value = 0;

    for (int i = 0; i < width; ++i)
    {
        value = (value << 8) | (int) p[i];
    }
    return value;
}

static long
align_up(long value, long step)
{
    return ((value + step - 1) / step) * step;
}

/* Символьная переменная, если все байты первого наблюдения печатные. */
static int
looks_like_char(const unsigned char *bytes, int len)
{
    for (int i = 0; i < len; ++i)
    {
        if (bytes[i] < 0x20 || bytes[i] > 0x7e)
        {
            return 0;
        }
    }
    return 1;
}

int
xpt_open(xpt_t *self, const char *path)
{
    FILE *file = NULL;
    long size = 0;
    unsigned char *buf = NULL;
    long namestr_hdr = -1;
    long obs_hdr = -1;
    long namestr_start = 0;
    int nvars = 0;
    long row_len = 0;

    memset(self, 0, sizeof(*self));

    file = fopen(path, "rb");
    if (file == NULL)
    {
        fprintf(stderr, "xpt: %s: cannot open\n", path);
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return 0;
    }
    size = ftell(file);
    if (size <= 0)
    {
        fclose(file);
        return 0;
    }
    rewind(file);
    buf = (unsigned char *) malloc((size_t) size);
    if (buf == NULL)
    {
        fclose(file);
        return 0;
    }
    if (fread(buf, 1, (size_t) size, file) != (size_t) size)
    {
        free(buf);
        fclose(file);
        return 0;
    }
    fclose(file);

    self->buf = buf;
    self->size = size;

    /* Заголовки: начало записи — "HEADER RECORD*******", имя записи идёт следом. */
    {
        long pos = 0;

        while (pos < size)
        {
            const long found = find_bytes(buf, size, "HEADER RECORD*******", pos);

            if (found < 0)
            {
                break;
            }
            if (memcmp(buf + found + 20, "NAMESTR HEADER", 13) == 0)
            {
                namestr_hdr = found;
            }
            else if (memcmp(buf + found + 20, "OBS     HEADER", 12) == 0)
            {
                obs_hdr = found;
            }
            pos = found + 1;
        }
    }
    if (namestr_hdr < 0 || obs_hdr < 0)
    {
        fprintf(stderr, "xpt: %s: headers not found (namestr=%ld obs=%ld)\n", path, namestr_hdr,
                obs_hdr);
        xpt_close(self);
        return 0;
    }

    /* nvars — десятичное число в поле 54..57 заголовка NAMESTR. */
    {
        char digits[5];
        int  i;

        for (i = 0; i < 4; ++i)
        {
            const unsigned char c = buf[namestr_hdr + 54 + i];

            digits[i] = (c >= '0' && c <= '9') ? (char) c : ' ';
        }
        digits[4] = '\0';
        nvars = atoi(digits);
    }

    namestr_start = namestr_hdr + 80;

    if (align_up(namestr_start + (long) nvars * 140, 80) != obs_hdr)
    {
        const long span = obs_hdr - namestr_start;

        if (span > 0 && (span % 140) == 0)
        {
            nvars = (int) (span / 140);
        }
        else
        {
            fprintf(stderr, "xpt: %s: align mismatch namestr=%ld obs=%ld nvars=%d\n", path,
                    namestr_start, obs_hdr, nvars);
            xpt_close(self);
            return 0;
        }
    }
    if (nvars <= 0)
    {
        fprintf(stderr, "xpt: %s: nvars=%d\n", path, nvars);
        xpt_close(self);
        return 0;
    }

    self->vars = (xpt_var_t *) calloc((size_t) nvars, sizeof(xpt_var_t));
    if (self->vars == NULL)
    {
        xpt_close(self);
        return 0;
    }
    self->nvars = nvars;

    for (int i = 0; i < nvars; ++i)
    {
        const unsigned char *rec = buf + namestr_start + (long) i * 140;
        xpt_var_t *var = &self->vars[i];

        var->length = read_int_be(rec + 4, 2);
        memcpy(var->name, rec + 8, 8);
        var->name[8] = '\0';
        for (int j = 7; j >= 0; --j)
        {
            if (var->name[j] == ' ')
            {
                var->name[j] = '\0';
            }
            else
            {
                break;
            }
        }
        var->offset = row_len;
        row_len += var->length;
    }
    self->row_len = row_len;

    self->data_off = obs_hdr + 80;
    if (self->data_off >= size || row_len <= 0)
    {
        fprintf(stderr, "xpt: %s: data_off=%ld row_len=%ld size=%ld\n", path, self->data_off,
                row_len, size);
        xpt_close(self);
        return 0;
    }
    self->nobs = (size - self->data_off) / row_len;

    /* Тип переменной: символьная, если ВСЕ байты первых строк печатные.
       Одна строка недостаточна: у части переменных первый байт-вещественный
       float случайно попадает в диапазон печатных символов. */
    for (int i = 0; i < nvars; ++i)
    {
        const xpt_var_t *var = &self->vars[i];
        int              printable = 1;
        long             checked = 0;

        for (long r = 0; r < self->nobs && checked < 50; ++r)
        {
            const unsigned char *cell =
                buf + self->data_off + r * self->row_len + var->offset;

            if (!looks_like_char(cell, var->length))
            {
                printable = 0;
                break;
            }
            ++checked;
        }
        self->vars[i].is_char = printable;
    }

    return 1;
}

void
xpt_close(xpt_t *self)
{
    if (self->buf != NULL)
    {
        free(self->buf);
    }
    if (self->vars != NULL)
    {
        free(self->vars);
    }
    memset(self, 0, sizeof(*self));
}

int
xpt_var_index(const xpt_t *self, const char *name)
{
    for (int i = 0; i < self->nvars; ++i)
    {
        if (strcmp(self->vars[i].name, name) == 0)
        {
            return i;
        }
    }
    return -1;
}

double
xpt_get_num(const xpt_t *self, long row, int var, int *missing)
{
    const unsigned char *cell;
    double mantissa;
    double value;
    int exponent;

    if (missing != NULL)
    {
        *missing = 0;
    }
    if (var < 0 || var >= self->nvars || self->vars[var].is_char)
    {
        return 0.0;
    }
    cell = self->buf + self->data_off + row * self->row_len + self->vars[var].offset;
    if (cell[0] == '.')
    {
        if (missing != NULL)
        {
            *missing = 1;
        }
        return 0.0;
    }

    /* XPORT v5: число — 8 байт в формате IBM 360 (шестнадцатеричная мантисса),
       а не IEEE 754. Старший байт: знак и 7 бит экспоненты (избыток 64),
       следующие три байта — 24-битная мантисса, остальные нули. */
    exponent = (int) (cell[0] & 0x7f);
    mantissa = (double) (((unsigned) cell[1] << 16) | ((unsigned) cell[2] << 8) |
                          (unsigned) cell[3]);
    value = ldexp(mantissa, 4 * (exponent - 70));
    if ((cell[0] & 0x80) != 0)
    {
        value = -value;
    }
    return value;
}

int
xpt_var_is_char(const xpt_t *self, int var)
{
    if (var < 0 || var >= self->nvars)
    {
        return 0;
    }
    return self->vars[var].is_char;
}

void
xpt_get_str(const xpt_t *self, long row, int var, char *buf, size_t cap)
{
    const unsigned char *cell;
    size_t len = 0;

    if (cap == 0)
    {
        return;
    }
    if (var < 0 || var >= self->nvars)
    {
        buf[0] = '\0';
        return;
    }
    cell = self->buf + self->data_off + row * self->row_len + self->vars[var].offset;
    while (len + 1 < cap && len < (size_t) self->vars[var].length && cell[len] != '\0')
    {
        buf[len] = (char) cell[len];
        ++len;
    }
    while (len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\0'))
    {
        --len;
    }
    buf[len] = '\0';
}
