# CloudSeed Port for ESP32-S3

This project is a port of the CloudSeed algorithmic reverb to the ESP32-S3 microcontroller using the ESP-IDF framework (via PlatformIO).

## Hardware Requirements
- ESP32-S3 module with at least 2MB PSRAM (N16R8 or similar recommended).
- I2S Audio Codec (e.g., PCM5102, ES8388) connected to the I2S pins.

## Configuration
- **Sample Rate**: 48kHz (defined in `cloudseed_config.h`)
- **Buffer Size**: 256 samples (defined in `cloudseed_config.h`)
- **Memory**: Large delay buffers are allocated in PSRAM. Small working buffers are in internal SRAM.

## Pinout (Default in `audio_callback.cpp`)
- BCK: GPIO 4
- WS: GPIO 5
- DO: GPIO 18
- DI: GPIO 19 (Optional)

## Optimization Notes
- **Memory**: The `TotalLineCount` in `ReverbChannel.h` is set to 2 to save memory and CPU. This provides a "lighter" reverb. You can increase this to 4, 8, or 12 if performance allows.
- **CPU**: The audio processing runs on Core 1 (`audio_task`). Core 0 is free for Wi-Fi or other tasks.
- **FPU**: ESP32-S3 has single-precision FPU. The code uses `float`. Ensure `double` is avoided in critical paths.
- **Instruction Cache**: `custom_pool_allocate` uses `heap_caps_malloc` with `MALLOC_CAP_SPIRAM`. Ensure `CONFIG_SPIRAM_CACHE_WORKAROUND` is enabled if using older ESP-IDF versions, though S3 usually handles this well.

## Building
1. Install PlatformIO.
2. Run `pio run` to build.
3. Run `pio run --target upload` to flash.

## Credits
- Original CloudSeed by Valdemar Orn.
- DaisyCloudSeed port by Erwin Coumans.
