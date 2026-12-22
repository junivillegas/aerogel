/*
 * x_isd.c -- one-time copy of Aerogel's files from the card to the internal
 * volume (aerogel.apx; see x_isd.h).
 */
#include <stdint.h>
#include <string.h>

#include "x_isd.h"
#include "services/fs.h"
#include "services/fs_target.h"

#define ISD_PATH_MAX 192
#define ISD_LAST     "aerogel.apx"

static char s_src[ISD_PATH_MAX], s_dst[ISD_PATH_MAX];
static fs_dirent_t s_e;
static uint32_t s_buf[512];             /* 2 KiB, word-aligned for the driver */

static int copy_file(void)
{
    fs_file_t *f = fs_open_read(s_src);
    int r;
    long n;

    if (!f)
        return FS_ERR_OPEN;
    /* On the device fs_truncate() needs an existing file. */
    r = fs_target_file_create(s_dst, 0u);
    if (r == FS_OK)
        r = fs_truncate(s_dst);         /* a retry starts over */
    while (r == FS_OK && (n = fs_read(f, s_buf, sizeof s_buf)) != 0)
        r = n < 0 ? (int)n : fs_append(s_dst, s_buf, (uint32_t)n);
    fs_close(f);
    return r;
}

/* Append "/name" to both paths; 0 when either would not fit. */
static int push(size_t sl, size_t dl, const char *name)
{
    size_t nl = strlen(name);

    if (sl + nl + 2u > sizeof s_src || dl + nl + 2u > sizeof s_dst)
        return 0;
    s_src[sl] = s_dst[dl] = '/';
    memcpy(s_src + sl + 1u, name, nl + 1u);
    memcpy(s_dst + dl + 1u, name, nl + 1u);
    return 1;
}

/* s_src / s_dst hold the folder, sl / dl their lengths. The entry is read
 * again by index after each child, so one static dirent serves every level. */
static int copy_dir(size_t sl, size_t dl)
{
    uint32_t i, n, total;
    int r = fs_target_mkdir(s_dst);

    for (i = 0; r == FS_OK; i++) {
        s_src[sl] = s_dst[dl] = '\0';
        n = 0;
        if (fs_list_dir(s_src, i, &s_e, 1, &n, &total) != 0)
            return FS_ERR_IO;
        if (n == 0)
            break;
        if (s_e.name[0] == '.' || !strcmp(s_e.name, "LOG") ||
            !strcmp(s_e.name, ISD_LAST) || !push(sl, dl, s_e.name))
            continue;
        r = s_e.is_dir ? copy_dir(sl + 1u + strlen(s_e.name),
                                  dl + 1u + strlen(s_e.name))
                       : copy_file();
    }
    return r;
}

int x_isd_install(const char *src, const char *dst)
{
    size_t sl = strlen(src), dl = strlen(dst);
    int r;

    if (sl >= sizeof s_src || dl >= sizeof s_dst)
        return FS_ERR_ARG;
    memcpy(s_src, src, sl + 1u);
    memcpy(s_dst, dst, dl + 1u);
    r = copy_dir(sl, dl);
    if (r != FS_OK)
        return r;
    s_src[sl] = s_dst[dl] = '\0';
    return push(sl, dl, ISD_LAST) ? copy_file() : FS_ERR_ARG;
}
