/* Host smoke test for The Power 9 (Powder Toy v83.0 core + bzip2 + SDL shim). */
#include "defines.h"
#include "graphics.h"
#include "powder.h"
#include "save.h"
#include "bzlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(cond)                                                                         \
    do {                                                                                    \
        if (!(cond)) {                                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                 \
            exit(1);                                                                        \
        }                                                                                   \
    } while (0)

int main(void)
{
    /* Verify bzip2 roundtrip */
    const char *msg = "The Power 9 - Powder Toy v83.0 for PowerPC Mac OS 9";
    char cbuf[256];
    unsigned int clen = sizeof cbuf;
    int rc = BZ2_bzBuffToBuffCompress(cbuf, &clen, (char *)msg, (unsigned int)strlen(msg), 1, 0, 0);
    CHECK(rc == BZ_OK && clen > 0);

    char dbuf[256];
    unsigned int dlen = sizeof dbuf;
    rc = BZ2_bzBuffToBuffDecompress(dbuf, &dlen, cbuf, clen, 0, 0);
    CHECK(rc == BZ_OK && dlen == strlen(msg) && memcmp(dbuf, msg, dlen) == 0);

    /* Verify SDL shim surface creation & pixel packing */
    CHECK(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_Surface *s = SDL_SetVideoMode(XRES + BARSIZE, YRES + MENUSIZE, 32, SDL_SWSURFACE);
    CHECK(s != NULL && s->pixels != NULL && s->w == XRES + BARSIZE && s->h == YRES + MENUSIZE);
    CHECK(SDL_MapRGB(s->format, 0x33, 0x55, 0x77) == PIXPACK(0x335577));
    SDL_Quit();

    printf("test_power9: all checks passed!\n");
    return 0;
}
