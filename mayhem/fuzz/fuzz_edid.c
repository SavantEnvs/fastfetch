// EDID blobs: fastfetch reads them from /sys/class/drm/*/edid (and X11/Wayland) for the Display
// module. Mirrors that caller: validate, then extract every field it prints.
#include "common/edidHelper.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    // edidHelper.h: every getter takes `const uint8_t edid[128]`, a full base block.
    if (size < 128 || size > 128 * 256) return -1;
    uint8_t* edid = malloc(size); // exact size so ASan sees reads past the blob
    memcpy(edid, data, size);
    if (ffEdidIsValid(edid, (uint32_t) size)) {
        FF_STRBUF_AUTO_DESTROY s = ffStrbufCreate();
        ffEdidGetVendorAndModel(edid, &s);
        ffStrbufClear(&s);
        ffEdidGetName(edid, &s);
        ffStrbufClear(&s);
        ffEdidGetSerial(edid, &s);
        uint32_t w = 0, h = 0;
        double r = 0;
        ffEdidGetPreferredResolutionAndRefreshRate(edid, &w, &h, &r);
        ffEdidGetPhysicalResolution(edid, &w, &h);
        ffEdidGetPhysicalSize(edid, &w, &h);
        uint16_t y = 0, wk = 0;
        ffEdidGetManufactureDate(edid, &y, &wk);
        ffEdidGetHdrCompatible(edid, (uint32_t) size);
    }
    free(edid);
    return 0;
}
