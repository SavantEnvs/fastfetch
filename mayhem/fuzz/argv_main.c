// File-input wrapper for fastfetch's command line: each input line is one argv element, passed
// to upstream's real main (src/fastfetch.c, compiled with -Dmain=ff_original_main). fastfetch
// exits on bad options, so this is a file-input target, not libFuzzer.
//
// The wrapper always starts with `-c none` (no config file is read, so a run depends only on the
// input) and skips inputs naming options that leave that contract: another config file
// (`-c`/`--config`), file writes (`--gen-config*`), or a refresh loop that never ends by design
// (`--dynamic-interval`, `-w`/`--watch`). fastfetch's cache (XDG_CACHE_HOME) goes to a per-run
// scratch directory (scratch.h). Process spawning is mocked out by nospawn.c.
#include "scratch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

int ff_original_main(int argc, char** argv);

#define MAX_ARGS 64

static int blocked(const char* a) {
    return strcasecmp(a, "-c") == 0 || strcasecmp(a, "--config") == 0 ||
           strncasecmp(a, "--gen-config", 12) == 0 || strcasecmp(a, "--dynamic-interval") == 0 ||
           strcasecmp(a, "-w") == 0 || strcasecmp(a, "--watch") == 0;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <file with one argument per line>\n", argv[0]);
        return 2;
    }
    FILE* f = fopen(argv[1], "rb");
    if (!f) return 2;
    static char buf[1 << 16];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';

    // Writable, like a real argv: fastfetch blanks the options it has handled in place.
    static char arg0[] = "fastfetch", argC[] = "-c", argNone[] = "none";
    char* args[MAX_ARGS + 8];
    int c = 0;
    args[c++] = arg0;
    args[c++] = argC;
    args[c++] = argNone;
    char* save = NULL;
    for (char* tok = strtok_r(buf, "\n", &save); tok && c < MAX_ARGS; tok = strtok_r(NULL, "\n", &save)) {
        size_t l = strlen(tok);
        if (l && tok[l - 1] == '\r') tok[l - 1] = '\0';
        if (blocked(tok)) return 0;
        args[c++] = tok;
    }
    args[c] = NULL;
    if (!ff_scratch_init()) {
        perror("mkdtemp");
        return 2;
    }
    return ff_original_main(c, args);
}
