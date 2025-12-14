#include <cstdio>
#include "cloudseed_config.h"
#include <CloudSeed/ReverbController.h>
#include <CloudSeed/AudioLib/ValueTables.h>
#include <CloudSeed/FastSin.h>

#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#endif

// Forward declaration
void init_audio();

// Global instance
CloudSeed::ReverbController* reverb = nullptr;

void app_main_setup() {
    printf("Initializing CloudSeed Reverb...\n");

    // Initialize lookups
    AudioLib::ValueTables::Init();
    CloudSeed::FastSin::Init();

    // Initialize Reverb
    // ReverbController allocates memory in constructor
    reverb = new CloudSeed::ReverbController(CLOUDSEED_SAMPLERATE);

    // Initialize Audio
    init_audio();

    printf("CloudSeed Reverb Started.\n");
}

#ifdef ESP_PLATFORM
extern "C" void app_main() {
    app_main_setup();
    while(1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
#else
int main() {
    app_main_setup();
    return 0;
}
#endif
