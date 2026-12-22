/*
 * x_isd.h -- one-time copy of Aerogel's files from the card to the internal
 * volume (aerogel.apx; see startup/apx.h).
 */
#ifndef AEROGEL_X_ISD_H
#define AEROGEL_X_ISD_H

/* Copy the folder `src` to `dst` (created when missing), sub-folders
 * included. LOG is left out and aerogel.apx is copied last, so its presence
 * in `dst` means the copy finished. Returns FS_OK or the first FS_ERR_*. */
int x_isd_install(const char *src, const char *dst);

#endif
