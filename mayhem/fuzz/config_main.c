// File-input wrapper for fastfetch's JSONC config (`fastfetch -c <file>`), driving upstream's real
// main (src/fastfetch.c, compiled with -Dmain=ff_original_main).
//
// fastfetch appends ".jsonc" to a config path that does not end in .json/.jsonc/.json5, so a fuzzer
// input staged under an arbitrary name would never be opened. The wrapper copies the input's bytes
// into the per-run scratch directory (scratch.h, which also holds fastfetch's cache) as
// "config.jsonc" (JSONC parsing: comments and trailing commas allowed, as for a real config).
// The copy is private to this process: Mayhem runs many workers with the same (namespaced) pid over
// a shared /tmp, so a fixed or pid-derived name, or a symlink to the input, lets one worker's input
// be read by another. Process spawning is mocked out by nospawn.c.
#include "scratch.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int ff_original_main(int argc, char** argv);

static char cfg_path[PATH_MAX];

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <jsonc config file>\n", argv[0]);
        return 2;
    }
    FILE* in = fopen(argv[1], "rb");
    if (!in) {
        perror(argv[1]);
        return 2;
    }
    const char* dir = ff_scratch_init();
    if (!dir) {
        perror("mkdtemp");
        return 2;
    }
    snprintf(cfg_path, sizeof(cfg_path), "%s/config.jsonc", dir);
    FILE* out = fopen(cfg_path, "wb");
    if (!out) {
        perror(cfg_path);
        return 2;
    }
    char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            perror(cfg_path);
            return 2;
        }
    }
    fclose(in);
    if (fclose(out) != 0) {
        perror(cfg_path);
        return 2;
    }
    // Writable copies, like a real argv: fastfetch blanks the options it has handled in place,
    // so cfg_path itself is not passed.
    static char arg0[] = "fastfetch", argC[] = "-c", argCfg[PATH_MAX];
    snprintf(argCfg, sizeof(argCfg), "%s", cfg_path);
    char* args[] = {arg0, argC, argCfg, NULL};
    return ff_original_main(3, args);
}
