#include "cloudseed_config.h"
#include <CloudSeed/ReverbController.h>
#include "Generator.h"

#ifdef ESP_PLATFORM
#include <driver/i2s_std.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif

// Configuration for I2S
#define I2S_CHAN I2S_NUM_0
#define I2S_BCK_IO GPIO_NUM_4
#define I2S_WS_IO GPIO_NUM_5
#define I2S_DO_IO GPIO_NUM_18
#define I2S_DI_IO GPIO_NUM_19 // If input is needed

// Global reverb controller
extern CloudSeed::ReverbController* reverb;
extern Generator* generator;

// Buffers
float inBuffer[CLOUDSEED_BUFFER_SIZE * 2]; // Stereo
float outBuffer[CLOUDSEED_BUFFER_SIZE * 2]; // Stereo
int16_t i2sReadBuffer[CLOUDSEED_BUFFER_SIZE * 2];
int16_t i2sWriteBuffer[CLOUDSEED_BUFFER_SIZE * 2];

#ifdef ESP_PLATFORM
i2s_chan_handle_t tx_handle = NULL;
i2s_chan_handle_t rx_handle = NULL;
#endif

void setup_i2s() {
#ifdef ESP_PLATFORM
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    i2s_new_channel(&chan_cfg, &tx_handle, &rx_handle);

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(CLOUDSEED_SAMPLERATE),
        .slot_cfg = I2S_STD_PCM_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bkt = I2S_BCK_IO,
            .ws = I2S_WS_IO,
            .dout = I2S_DO_IO,
            .din = I2S_DI_IO,
            .invert_flags = {
                .mclk_inv = false,
                .bkt_inv = false,
                .ws_inv = false,
            },
        },
    };

    i2s_channel_init_std_mode(tx_handle, &std_cfg);
    i2s_channel_init_std_mode(rx_handle, &std_cfg);

    i2s_channel_enable(tx_handle);
    i2s_channel_enable(rx_handle);
#endif
}

void audio_task(void *pvParameters) {
    size_t bytes_read = 0;
    size_t bytes_written = 0;

    while (1) {
#ifdef ESP_PLATFORM
        // Read from I2S (blocking)
        if (i2s_channel_read(rx_handle, i2sReadBuffer, sizeof(i2sReadBuffer), &bytes_read, 1000) == ESP_OK) {

            // Convert int16 to float
            for (int i = 0; i < CLOUDSEED_BUFFER_SIZE * 2; i++) {
                inBuffer[i] = (float)i2sReadBuffer[i] / 32768.0f;
            }

            // Mix Generator
            if (generator) {
                for (int i = 0; i < CLOUDSEED_BUFFER_SIZE; i++) {
                    float sample = generator->Process();
                    // Add to input (Simple Mix)
                    inBuffer[i*2] += sample;
                    inBuffer[i*2+1] += sample;
                }
            }

            // Process Reverb
            if (reverb) {
                reverb->Process(inBuffer, outBuffer, CLOUDSEED_BUFFER_SIZE);
            } else {
                 // Passthrough if reverb not ready
                for (int i=0; i<CLOUDSEED_BUFFER_SIZE*2; i++) outBuffer[i] = inBuffer[i];
            }

            // Convert float to int16
            for (int i = 0; i < CLOUDSEED_BUFFER_SIZE * 2; i++) {
                float sample = outBuffer[i];
                if (sample > 1.0f) sample = 1.0f;
                if (sample < -1.0f) sample = -1.0f;
                i2sWriteBuffer[i] = (int16_t)(sample * 32767.0f);
            }

            // Write to I2S
            i2s_channel_write(tx_handle, i2sWriteBuffer, sizeof(i2sWriteBuffer), &bytes_written, 1000);
        } else {
             vTaskDelay(1);
        }
#else
        // Simulation loop
        break;
#endif
    }
}

void init_audio() {
    setup_i2s();
#ifdef ESP_PLATFORM
    // Priority 20 is reasonably high (above standard tasks), typical for audio
    xTaskCreatePinnedToCore(audio_task, "audio_task", 8192, NULL, 20, NULL, 1);
#endif
}
