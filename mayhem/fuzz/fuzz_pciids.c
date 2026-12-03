// pci.ids database: the GPU module looks up vendor/device/subclass names in
// /usr/share/hwdata/pci.ids via ffGPUParsePciIdsFile. Input: 1 byte subclass, 2 bytes vendor,
// 2 bytes device, then the file content.
#include "detection/gpu/gpu.h"

#include <stdint.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 5) return -1;
    uint8_t subclass = data[0];
    uint16_t vendor = (uint16_t) (data[1] | (data[2] << 8));
    uint16_t device = (uint16_t) (data[3] | (data[4] << 8));
    FFGPUResult gpu;
    memset(&gpu, 0, sizeof(gpu));
    ffStrbufInit(&gpu.vendor);
    ffStrbufInit(&gpu.name);
    ffStrbufInit(&gpu.driver);
    ffStrbufInit(&gpu.platformApi);
    ffStrbufInit(&gpu.memoryType);
    FF_STRBUF_AUTO_DESTROY content = ffStrbufCreateNS((uint32_t) (size - 5), (const char*) data + 5);
    ffGPUParsePciIdsFile(&content, subclass, vendor, device, &gpu);
    ffStrbufDestroy(&gpu.vendor);
    ffStrbufDestroy(&gpu.name);
    ffStrbufDestroy(&gpu.driver);
    ffStrbufDestroy(&gpu.platformApi);
    ffStrbufDestroy(&gpu.memoryType);
    return 0;
}
