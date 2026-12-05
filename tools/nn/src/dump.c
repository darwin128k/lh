/**
 * @file dump.c
 * @brief Печать состава XPT-файла: переменные, типы и первые наблюдения.
 *
 * Использование: dump <файл.xpt> [строк]
 */

#include <stdio.h>
#include <stdlib.h>

#include "xpt.h"

int
main(int argc, char **argv)
{
    xpt_t x;
    long rows = 3;

    if (argc < 2)
    {
        fprintf(stderr, "usage: %s <file.xpt> [rows]\n", argv[0]);
        return 1;
    }
    if (argc > 2)
    {
        rows = strtol(argv[2], NULL, 10);
    }
    if (!xpt_open(&x, argv[1]))
    {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 1;
    }

    printf("file=%s nvars=%d nobs=%ld row_len=%ld data_off=%ld\n", argv[1], x.nvars, x.nobs,
           x.row_len, x.data_off);

    for (int i = 0; i < x.nvars; ++i)
    {
        printf("%3d %-9s %-5s len=%2d off=%4ld", i, x.vars[i].name,
               x.vars[i].is_char ? "char" : "num", x.vars[i].length, x.vars[i].offset);
        for (long r = 0; r < rows && r < x.nobs; ++r)
        {
            if (x.vars[i].is_char)
            {
                char text[256];

                xpt_get_str(&x, r, i, text, sizeof(text));
                printf(" |%s|", text);
            }
            else
            {
                int missing = 0;
                const double value = xpt_get_num(&x, r, i, &missing);

                if (missing)
                {
                    printf(" |.|");
                }
                else
                {
                    printf(" |%g|", value);
                }
            }
        }
        printf("\n");
    }

    xpt_close(&x);
    return 0;
}
