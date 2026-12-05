/* zip_extract.c — выборочная распаковка файлов из zip-архива.
 *
 * usage: zip_extract <file.zip> <маска имени> <каталог для извлечения>
 *
 * Архив большой (HealthRing — 2,58 ГБ), а нужны из него только метки, поэтому
 * распаковывается не всё, а записи, имя которых содержит маску. Сжатые записи
 * распаковываются на лету (zlib, raw deflate), без записи на диск промежуточных
 * файлов.
 *
 * Формат zip: в конце файла — EOCD (End Of Central Directory), за ним записи
 * центрального каталога (PK\1\2). У каждой записи каталога: метод сжатия,
 * сжатый и несжатый размер, длина имени и длина дополнительного поля. Сами
 * данные лежат по смещению из записи каталога, а перед ними — локальный заголовок
 * (PK\3\4, 30 байт, затем имя и дополнительное поле).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define EOCD_SIGNATURE 0x06054b50u
#define CD_SIGNATURE   0x02014b50u
#define LOCAL_SIGNATURE 0x04034b50u
#define MAX_NAME      512
#define CHUNK         (1u << 16)

/** @brief Прочитать 4 байта little-endian из файла. */
static unsigned long
read_u32(FILE *f, long offset)
{
    unsigned char b[4];

    if (fseek(f, offset, SEEK_SET) != 0 || fread(b, 1, 4, f) != 4)
    {
        return 0UL;
    }
    return (unsigned long) b[0] | ((unsigned long) b[1] << 8) | ((unsigned long) b[2] << 16)
           | ((unsigned long) b[3] << 24);
}

/** @brief Прочитать 2 байта little-endian из файла. */
static unsigned int
read_u16(FILE *f, long offset)
{
    unsigned char b[2];

    if (fseek(f, offset, SEEK_SET) != 0 || fread(b, 1, 2, f) != 2)
    {
        return 0U;
    }
    return (unsigned int) b[0] | ((unsigned int) b[1] << 8);
}

/** @brief Найти EOCD с конца файла. */
static long
find_eocd(FILE *f, long size)
{
    long start = size - 22L - 65535L;

    if (start < 0L)
    {
        start = 0L;
    }
    for (long offset = size - 22L; offset >= start; --offset)
    {
        if (read_u32(f, offset) == EOCD_SIGNATURE)
        {
            return offset;
        }
    }
    return -1L;
}

/**
 * @brief Распаковать одну запись архива в файл.
 *
 * @param f Открытый архив.
 * @param local_offset Смещение локального заголовка записи.
 * @param method Метод сжатия: 0 — без сжатия, 8 — deflate.
 * @param csize Сжатый размер.
 * @param usize Несжатый размер.
 * @param out Куда писать.
 * @return 0 при успехе.
 */
static int
extract_entry(FILE *f, long local_offset, unsigned int method, unsigned long csize,
              unsigned long usize, FILE *out)
{
    unsigned char *in;
    unsigned long  done = 0UL;

    if (read_u32(f, local_offset) != LOCAL_SIGNATURE)
    {
        fprintf(stderr, "zip_extract: локальный заголовок битый\n");
        return 1;
    }
    {
        const unsigned int name_len  = read_u16(f, local_offset + 26L);
        const unsigned int extra_len = read_u16(f, local_offset + 28L);

        local_offset += 30L + (long) name_len + (long) extra_len;
    }

    in = (unsigned char *) malloc(CHUNK);
    if (in == NULL)
    {
        return 1;
    }

    if (method == 0U)
    {
        while (done < csize)
        {
            const size_t want = (csize - done > (unsigned long) CHUNK)
                                    ? (size_t) CHUNK
                                    : (size_t) (csize - done);

            if (fseek(f, local_offset + (long) done, SEEK_SET) != 0 || fread(in, 1, want, f) != want)
            {
                fprintf(stderr, "zip_extract: чтение данных не удалось\n");
                free(in);
                return 1;
            }
            if (fwrite(in, 1, want, out) != want)
            {
                fprintf(stderr, "zip_extract: запись не удалась\n");
                free(in);
                return 1;
            }
            done += want;
        }
        free(in);
        return 0;
    }

    if (method != 8U)
    {
        fprintf(stderr, "zip_extract: неизвестный метод сжатия %u\n", method);
        free(in);
        return 1;
    }

    {
        z_stream zs;
        int         rc;

        memset(&zs, 0, sizeof zs);
        /* Сырой deflate: без заголовка zlib. */
        if (inflateInit2(&zs, -MAX_WBITS) != Z_OK)
        {
            free(in);
            return 1;
        }
        rc = Z_OK;
        while (done < csize && rc != Z_STREAM_END)
        {
            const size_t want = (csize - done > (unsigned long) CHUNK)
                                    ? (size_t) CHUNK
                                    : (size_t) (csize - done);

            if (fseek(f, local_offset + (long) done, SEEK_SET) != 0 || fread(in, 1, want, f) != want)
            {
                fprintf(stderr, "zip_extract: чтение данных не удалось\n");
                inflateEnd(&zs);
                free(in);
                return 1;
            }
            done += want;
            zs.next_in  = in;
            zs.avail_in = (uInt) want;
            do
            {
                unsigned char out_buf[CHUNK];

                zs.next_out  = out_buf;
                zs.avail_out = (uInt) sizeof out_buf;
                rc           = inflate(&zs, Z_NO_FLUSH);
                if (rc != Z_OK && rc != Z_STREAM_END)
                {
                    fprintf(stderr, "zip_extract: распаковка не удалась (код %d)\n", rc);
                    inflateEnd(&zs);
                    free(in);
                    return 1;
                }
                if (fwrite(out_buf, 1, sizeof out_buf - zs.avail_out, out)
                    != sizeof out_buf - zs.avail_out)
                {
                    fprintf(stderr, "zip_extract: запись не удалась\n");
                    inflateEnd(&zs);
                    free(in);
                    return 1;
                }
            } while (zs.avail_out == 0);
        }
        inflateEnd(&zs);
        free(in);
    }
    (void) usize;
    return 0;
}

int
main(int argc, char **argv)
{
    FILE         *f;
    long         size;
    long         eocd;
    unsigned long count;
    long         cd_offset;
    long         pos;
    unsigned long extracted = 0UL;

    if (argc < 4)
    {
        fprintf(stderr, "usage: zip_extract <file.zip> <маска имени> <каталог>\n");
        return 1;
    }

    f = fopen(argv[1], "rb");
    if (f == NULL)
    {
        fprintf(stderr, "zip_extract: не могу открыть %s\n", argv[1]);
        return 1;
    }
    fseek(f, 0L, SEEK_END);
    size = ftell(f);

    eocd = find_eocd(f, size);
    if (eocd < 0L)
    {
        fprintf(stderr, "zip_extract: в %s нет каталога\n", argv[1]);
        fclose(f);
        return 1;
    }
    count     = read_u16(f, eocd + 10L);
    cd_offset = (long) read_u32(f, eocd + 16L);

    pos = cd_offset;
    for (unsigned long i = 0UL; i < count; ++i)
    {
        char           name[MAX_NAME];
        unsigned long  csize;
        unsigned long  usize;
        unsigned long  local_offset;
        unsigned int   method;
        unsigned int   name_len;
        unsigned int   extra_len;
        unsigned int   comment_len;

        if (read_u32(f, pos) != CD_SIGNATURE)
        {
            break;
        }
        method      = read_u16(f, pos + 10L);
        csize       = read_u32(f, pos + 20L);
        usize       = read_u32(f, pos + 24L);
        name_len    = read_u16(f, pos + 28L);
        extra_len   = read_u16(f, pos + 30L);
        comment_len = read_u16(f, pos + 32L);
        local_offset = read_u32(f, pos + 42L);

        name[0] = 0;
        if (name_len < MAX_NAME && fseek(f, pos + 46L, SEEK_SET) == 0)
        {
            if (fread(name, 1, name_len, f) != name_len)
            {
                name[0] = 0;
            }
        }
        name[name_len < MAX_NAME ? name_len : (unsigned int) (MAX_NAME - 1)] = 0;

        if (strstr(name, argv[2]) != NULL)
        {
            char  path[1024];
            FILE *out;

            snprintf(path, sizeof path, "%s/%s", argv[3], name);
            /* Каталоги внутри архива создаём по пути: вложенные имена содержат
             * прямые слэши. */
            {
                char *slash = strrchr(path, '/');

                if (slash != NULL)
                {
                    *slash = 0;
                    {
                        char cmd[1200];

                        snprintf(cmd, sizeof cmd, "mkdir -p \"%s\" 2>nul", path);
                        if (system(cmd) != 0)
                        {
                            /* Каталог уже есть — это не ошибка. */
                        }
                    }
                    *slash = '/';
                }
            }
            out = fopen(path, "wb");
            if (out == NULL)
            {
                fprintf(stderr, "zip_extract: не могу создать %s\n", path);
                fclose(f);
                return 1;
            }
            if (extract_entry(f, (long) local_offset, method, csize, usize, out) != 0)
            {
                fclose(out);
                fclose(f);
                return 1;
            }
            fclose(out);
            fprintf(stderr, "zip_extract: %s (%lu → %lu байт)\n", name, csize, usize);
            ++extracted;
        }

        pos += 46L + (long) name_len + (long) extra_len + (long) comment_len;
    }

    fprintf(stderr, "zip_extract: извлечено %lu записей\n", extracted);
    fclose(f);
    return 0;
}
