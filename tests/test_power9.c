/* Host smoke test for The Power 9 (Powder Toy v83.0 core + bzip2 + SDL shim + updater parser). */
#include "defines.h"
#include "graphics.h"
#include "http.h"
#include "powder.h"
#include "save.h"
#include "bzlib.h"
#include "updater.h"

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

    /* Verify GitHub Releases updater parser */
    CHECK(updater_compare_ver("0.1.8", "0.1.7") > 0);
    CHECK(updater_compare_ver("v0.1.7", "0.1.7") == 0);
    CHECK(updater_compare_ver("0.1.6", "0.1.7") < 0);

    const char *rel_json =
        "{\"tag_name\":\"v0.1.8\",\"body\":\"Updater + online levels\","
        "\"assets\":[{\"name\":\"ThePower9-0.1.8.app.bin\",\"size\":123456,"
        "\"browser_download_url\":\"https://github.com/Destiouj/thepower9/releases/download/v0.1.8/ThePower9-0.1.8.app.bin\"}]}";
    UpRelease rel;
    CHECK(updater_parse_github_release(rel_json, strlen(rel_json), &rel));
    CHECK(rel.ok && strcmp(rel.version, "0.1.8") == 0 && rel.size == 123456);
    CHECK(strstr(rel.url, "ThePower9-0.1.8.app.bin") != NULL);

    UpRelease redir;
    CHECK(updater_parse_redirect_tag("https://github.com/Destiouj/thepower9/releases/tag/v0.1.9", &redir));
    CHECK(redir.ok && strcmp(redir.version, "0.1.9") == 0);
    CHECK(strstr(redir.url, "Destiouj/thepower9/releases/download/v0.1.9/ThePower9-0.1.9.app.bin") != NULL);

    /* Verify HTTP error text helper */
    CHECK(strcmp(http_ret_text(200), "OK") == 0);
    CHECK(strcmp(http_ret_text(404), "Not found") == 0);

    printf("test_power9: all checks passed!\n");
    return 0;
}
