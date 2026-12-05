/* zip_list.c — содержимое zip-архива: имена, размеры, метод сжатия.
 *
 * usage: zip_list <file.zip> [фильтр]
 *
 * Читает только центральный каталог в конце архива: сам архив не распаковывается,
 * и на файле в два с половиной гигабайта это работает мгновенно.
 *
 * Формат: в конце файла лежит EOCD (End Of Central Directory, сигнатура
 * PK\5\6), за ним — записи каталога (PK\1\2). Имя файла в записи каталога
 * идёт после 46 байт фиксированной части, длина имени и длина «дополнительного
 * поля» записаны в байтах 28 и 30 (с нуля).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EOCD_SIGNATURE 0x06054b50u
#define CD_SIGNATURE   0x02014b50u
#define EOCD_SIZE      22
#define MAX_NAME      512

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

/**
 * @brief Найти EOCD: сигнатура идёт с конца файла, но комментарий может быть
 *        до 65535 байт.
 */
static long
find_eocd(FILE *f, long size)
{
    long start = size - EOCD_SIZE - 65535L;

    if (start < 0L)
    {
        start = 0L;
    }
    for (long offset = size - EOCD_SIZE; offset >= start; --offset)
    {
        if (read_u32(f, offset) == EOCD_SIGNATURE)
        {
            return offset;
        }
    }
    return -1L;
}

int
main(int argc, char **argv)
{
    FILE        *f;
    long        size;
    long        eocd;
    unsigned long count;
    long        cd_offset;
    long        pos;
    unsigned long shown = 0UL;
    unsigned long total_c = 0UL;
    unsigned long total_u = 0UL;

    if (argc < 2)
    {
        fprintf(stderr, "usage: zip_list <file.zip> [фильтр]\n");
        return 1;
    }

    f = fopen(argv[1], "rb");
    if (f == NULL)
    {
        fprintf(stderr, "zip_list: не могу открыть %s\n", argv[1]);
        return 1;
    }
    fseek(f, 0L, SEEK_END);
    size = ftell(f);

    eocd = find_eocd(f, size);
    if (eocd < 0L)
    {
        fprintf(stderr, "zip_list: в %s нет каталога (EOCD не найден)\n", argv[1]);
        fclose(f);
        return 1;
    }
    count     = read_u16(f, eocd + 10L);
    cd_offset = (long) read_u32(f, eocd + 16L);

    fprintf(stderr, "zip_list: %s, %ld байт, записей %lu, каталог с %ld\n", argv[1], size, count,
            cd_offset);

    pos = cd_offset;
    for (unsigned long i = 0UL; i < count; ++i)
    {
        char          name[MAX_NAME];
        unsigned long csize;
        unsigned long usize;
        unsigned int  method;
        unsigned int  name_len;
        unsigned int  extra_len;
        unsigned int  comment_len;

        if (read_u32(f, pos) != CD_SIGNATURE)
        {
            fprintf(stderr, "zip_list: запись %lu битая\n", i);
            break;
        }
        method     = read_u16(f, pos + 10L);
        csize      = read_u32(f, pos + 20L);
        usize      = read_u32(f, pos + 24L);
        name_len   = read_u16(f, pos + 28L);
        extra_len  = read_u16(f, pos + 30L);
        comment_len = read_u16(f, pos + 32L);

        name[0] = 0;
        if (name_len < MAX_NAME && fseek(f, pos + 46L, SEEK_SET) == 0)
        {
            if (fread(name, 1, name_len, f) != name_len)
            {
                name[0] = 0;
            }
        }
        name[name_len < MAX_NAME ? name_len : (unsigned int) (MAX_NAME - 1)] = 0;

        total_c += csize;
        total_u += usize;

        if (argc < 3 || strstr(name, argv[2]) != NULL)
        {
            printf("%-12lu %-12lu %s%s\n", csize, usize,
                   (method == 0) ? "store" : ((method == 8) ? "deflate" : "other"), name);
            ++shown;
        }

        pos += 46L + (long) name_len + (long) extra_len + (long) comment_len;
    }

    fprintf(stderr, "zip_list: показано %lu записей, всего сжато %lu, распакованный %lu\n", shown,
            total_c, total_u);
    fclose(f);
    return 0;
}
