// key=value property files: os-release, lsb-release and the many terminal/DE/GTK/Qt config files
// under $HOME and the XDG dirs go through ffParsePropFileValues / ffParsePropLines. The input is
// written to a scratch file (TMPDIR) and parsed with the queries real callers use.
#include "common/properties.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char path[4096];

// Removed at exit; a crashing run (no atexit) leaves this one uniquely named file behind.
static void remove_scratch(void) { unlink(path); }

int LLVMFuzzerInitialize(int* argc, char*** argv) {
    (void) argc; (void) argv;
    const char* tmp = getenv("TMPDIR");
    if (!tmp || !*tmp) tmp = "/tmp";
    snprintf(path, sizeof(path), "%s/ff_props_XXXXXX", tmp);
    int fd = mkstemp(path);
    if (fd < 0) abort();
    close(fd);
    atexit(remove_scratch);
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    FILE* f = fopen(path, "wb");
    if (!f) abort();
    fwrite(data, 1, size, f);
    fclose(f);

    FF_STRBUF_AUTO_DESTROY name = ffStrbufCreate();
    FF_STRBUF_AUTO_DESTROY id = ffStrbufCreate();
    FF_STRBUF_AUTO_DESTROY font = ffStrbufCreate();
    FF_STRBUF_AUTO_DESTROY ver = ffStrbufCreate();
    ffParsePropFileValues(path, 4, (FFpropquery[]) {
        { "NAME =", &name },
        { "ID=", &id },
        { "font =", &font },
        { "VERSION_ID", &ver },
    });

    char* lines = malloc(size + 1);
    memcpy(lines, data, size);
    lines[size] = '\0';
    FF_STRBUF_AUTO_DESTROY buf = ffStrbufCreate();
    ffParsePropLines(lines, "PRETTY_NAME=", &buf);
    ffStrbufClear(&buf);
    ffParsePropLines(lines, "gtk-theme-name", &buf);
    free(lines);
    return 0;
}
