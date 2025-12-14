#include <cstddef>
#include <cstdlib>

#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

void* custom_pool_allocate(size_t size) {
#ifdef ESP_PLATFORM
    // Allocate from PSRAM (SPIRAM)
    // MALLOC_CAP_SPIRAM: allocate from external SPI RAM
    // MALLOC_CAP_8BIT: memory must be byte-accessible
    // If SPIRAM is not available, it might fail, so we can try fallback or use logic.
    // Assuming ESP32-S3 with PSRAM enabled.
    void* ptr = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!ptr) {
        // Fallback to internal memory if PSRAM allocation fails or is full
        ptr = heap_caps_malloc(size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    }
    return ptr;
#else
    return malloc(size);
#endif
}
