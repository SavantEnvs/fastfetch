// Per-run scratch directory for the wrappers that drive upstream's real main (config_main.c,
// argv_main.c), so a run's result depends only on its input.
//
// ff_scratch_init() creates a private mkdtemp() directory ($TMPDIR, then /tmp, then the working
// directory; Mayhem runs many workers with the same namespaced pid over a shared /tmp, so the name
// must be unique) and points XDG_CACHE_HOME into it. fastfetch writes its caches under
// $XDG_CACHE_HOME (else ~/.cache): the packages counts (ffPackagesWriteCache), the DDC brightness
// cache and the image-logo cache, and reads them back on later runs. With the cache inside the
// per-run directory, no input sees another input's cache. The directory is removed recursively at
// exit (fastfetch exit()s on errors too). atexit handlers do not run when a sanitizer aborts or a
// signal kills the process, so a crashing input leaves its uniquely named directory behind; that is
// accepted (it holds at most the input copy and a few cache files and cannot affect another run).
#pragma once

#if !defined(_GNU_SOURCE) && !defined(_XOPEN_SOURCE)
#define _XOPEN_SOURCE 700 // nftw
#endif
#include <ftw.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char ff_scratch_dir[PATH_MAX];

static int ff_scratch_rm(const char* path, const struct stat* sb, int flag, struct FTW* ftw) {
    (void) sb; (void) flag; (void) ftw;
    remove(path);
    return 0;
}

static void ff_scratch_cleanup(void) {
    if (ff_scratch_dir[0]) nftw(ff_scratch_dir, ff_scratch_rm, 16, FTW_DEPTH | FTW_PHYS);
}

static int ff_scratch_make(const char* base) {
    if (snprintf(ff_scratch_dir, sizeof(ff_scratch_dir), "%s/fastfetch-mayhem-XXXXXX", base) >= (int) sizeof(ff_scratch_dir))
        return 0;
    return mkdtemp(ff_scratch_dir) != NULL;
}

// Returns the directory, or NULL (with errno set) if none could be created.
static const char* ff_scratch_init(void) {
    const char* tmp = getenv("TMPDIR");
    if (!((tmp && *tmp && ff_scratch_make(tmp)) || ff_scratch_make("/tmp") || ff_scratch_make("."))) {
        ff_scratch_dir[0] = '\0';
        return NULL;
    }
    atexit(ff_scratch_cleanup);
    char cache[PATH_MAX];
    snprintf(cache, sizeof(cache), "%s/cache", ff_scratch_dir);
    setenv("XDG_CACHE_HOME", cache, 1);
    return ff_scratch_dir;
}
