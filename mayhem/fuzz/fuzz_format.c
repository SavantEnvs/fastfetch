// Format strings: every module's `format` option in the JSONC config goes through
// ffParseFormatString (placeholders, {~a,b} substrings, {?}/{/} conditionals, padding,
// truncation, colors). The arguments mirror what modules pass through FF_ARG(): one of every
// FFArgType (strings, FFstrbuf, FFlist, the integer widths, float/double, bool, buffer, null),
// set and unset, each named so `{name}` placeholders resolve too.
#include "fastfetch.h"
#include "common/format.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// FF_ARG_TYPE_LIST argument (a list of FFstrbuf, as the network modules pass). Built once and
// only read by ffParseFormatString, so it is the same for every input.
static FFlist list;

int LLVMFuzzerInitialize(int* argc, char*** argv) {
    (void) argc; (void) argv;
    instance.config.display.pipe = true; // as tests/format.c: no terminal-dependent output
    ffListInit(&list);
    ffStrbufInitS(ffListAdd(&list, sizeof(FFstrbuf)), "eth0");
    ffStrbufInitS(ffListAdd(&list, sizeof(FFstrbuf)), "wlan0");
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    FF_STRBUF_AUTO_DESTROY formatter = ffStrbufCreateNS((uint32_t) size, (const char*) data);
    FF_STRBUF_AUTO_DESTROY result = ffStrbufCreate();
    uint32_t u = 1234567;
    double d = 3.25;
    bool b = true;
    int32_t i = -42;
    uint64_t u64 = 18446744073709551615ull;
    uint16_t u16 = 0; // unset: {?u16} conditionals take the false branch
    uint8_t u8 = 7;
    float fl = 0.5f;
    double dz = 0.0;
    FF_STRBUF_AUTO_DESTROY sb = ffStrbufCreateS("Intel(R) Core(TM)");
    FF_STRBUF_AUTO_DESTROY sbEmpty = ffStrbufCreate();
    uint8_t bytes[3] = { 1, 2, 3 };
    FFArgBuffer buf = { .data = bytes, .length = sizeof(bytes) };
    const FFformatarg arguments[] = {
        { .type = FF_ARG_TYPE_STRING, .value = "12345 67890", .name = "str" },
        { .type = FF_ARG_TYPE_UINT, .value = &u, .name = "uint" },
        { .type = FF_ARG_TYPE_DOUBLE, .value = &d, .name = "double" },
        { .type = FF_ARG_TYPE_BOOL, .value = &b, .name = "bool" },
        { .type = FF_ARG_TYPE_INT, .value = &i, .name = "int" },
        { .type = FF_ARG_TYPE_STRING, .value = "", .name = "empty" },
        { .type = FF_ARG_TYPE_UINT64, .value = &u64, .name = "u64" },
        { .type = FF_ARG_TYPE_UINT16, .value = &u16, .name = "u16" },
        { .type = FF_ARG_TYPE_UINT8, .value = &u8, .name = "u8" },
        { .type = FF_ARG_TYPE_FLOAT, .value = &fl, .name = "float" },
        { .type = FF_ARG_TYPE_DOUBLE, .value = &dz, .name = "zero" },
        { .type = FF_ARG_TYPE_STRBUF, .value = &sb, .name = "strbuf" },
        { .type = FF_ARG_TYPE_STRBUF, .value = &sbEmpty, .name = "sbempty" },
        { .type = FF_ARG_TYPE_LIST, .value = &list, .name = "list" },
        { .type = FF_ARG_TYPE_BUFFER, .value = &buf, .name = "buffer" },
        { .type = FF_ARG_TYPE_NULL, .value = NULL, .name = "null" },
    };
    ffParseFormatString(&result, &formatter, sizeof(arguments) / sizeof(*arguments), arguments);
    return 0;
}
