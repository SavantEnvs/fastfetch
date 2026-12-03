// ELF string scan: to report versions of editors, terminals and WMs, fastfetch finds their
// executables via PATH and scans the ELF .rodata for version strings (ffBinaryExtractStrings,
// src/common/impl/binary_linux.c, through the system libelf). The input is written to a scratch
// file (TMPDIR) and scanned like a found executable.
#include "common/binary.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char path[4096];

static bool onString(const char* str, uint32_t len, void* userdata) {
    uint64_t* acc = userdata;
    for (uint32_t i = 0; i < len; ++i) *acc += (unsigned char) str[i]; // touch every byte handed out
    return true;
}

// Removed at exit; a crashing run (no atexit) leaves this one uniquely named file behind.
static void remove_scratch(void) { unlink(path); }

int LLVMFuzzerInitialize(int* argc, char*** argv) {
    (void) argc; (void) argv;
    const char* tmp = getenv("TMPDIR");
    if (!tmp || !*tmp) tmp = "/tmp";
    snprintf(path, sizeof(path), "%s/ff_elf_XXXXXX", tmp);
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
    uint64_t acc = 0;
    (void) ffBinaryExtractStrings(path, onString, &acc, 4);
    return 0;
}
