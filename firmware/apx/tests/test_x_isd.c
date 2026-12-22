/* Host test for x_isd.c:
 *   cc -I. -Iapx apx/tests/test_x_isd.c apx/x_isd.c services/fs_host.c
 * Run in an empty scratch directory. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "x_isd.h"
#include "services/fs.h"

int fs_target_mkdir(const char *path)       /* device call; host stand-in */
{
#ifdef _WIN32
    mkdir(path);
#else
    mkdir(path, 0777);
#endif
    return FS_OK;
}

int fs_target_file_create(const char *path, uint32_t bytes)
{
    FILE *f = fopen(path, "ab");

    (void)bytes;
    if (!f)
        return FS_ERR_OPEN;
    fclose(f);
    return FS_OK;
}

static void put(const char *path, unsigned bytes)
{
    FILE *f = fopen(path, "wb");

    assert(f);
    for (unsigned i = 0; i < bytes; i++)
        fputc((int)(i * 7u + (unsigned)path[4]), f);
    fclose(f);
}

static void same(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int ca, cb;

    assert(fa && fb);
    do {
        ca = fgetc(fa);
        cb = fgetc(fb);
        assert(ca == cb);
    } while (ca != EOF);
    fclose(fa);
    fclose(fb);
}

int main(void)
{
    FILE *f;

    fs_target_mkdir("src");
    fs_target_mkdir("src/themes");
    fs_target_mkdir("src/themes/amber");
    put("src/rechord.cfg", 300);
    put("src/aerogel.apx", 5000);           /* crosses the 2 KiB buffer */
    put("src/empty", 0);
    put("src/LOG", 40);
    put("src/themes/amber/theme.txt", 2048);

    assert(x_isd_install("src", "dst") == FS_OK);
    same("src/rechord.cfg", "dst/rechord.cfg");
    same("src/aerogel.apx", "dst/aerogel.apx");
    same("src/empty", "dst/empty");
    same("src/themes/amber/theme.txt", "dst/themes/amber/theme.txt");
    f = fopen("dst/LOG", "rb");
    assert(!f);                             /* the log is not copied */

    put("dst/rechord.cfg", 900);            /* a retry overwrites, not appends */
    assert(x_isd_install("src", "dst") == FS_OK);
    same("src/rechord.cfg", "dst/rechord.cfg");
    assert(x_isd_install("missing", "dst2") != FS_OK);
    puts("x_isd: ok");
    return 0;
}
