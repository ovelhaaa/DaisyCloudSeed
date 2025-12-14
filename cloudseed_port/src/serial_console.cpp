#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <sstream>
#include <iostream>
#include <algorithm>

#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_console.h"
#include "esp_vfs_dev.h"
#include "driver/uart.h"
#include "linenoise/linenoise.h"
#include "argtable3/argtable3.h"
#endif

#include "CloudSeed/ReverbController.h"
#include "CloudSeed/Parameter.h"
#include "Generator.h"

using CloudSeed::Parameter;

extern CloudSeed::ReverbController* reverb;
extern Generator* generator;

// Helper to split string
std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) {
        if (!token.empty())
            tokens.push_back(token);
    }
    return tokens;
}

// Parameter mapping
struct ParamEntry {
    std::string name;
    bool isReverb;
    Parameter reverbParam;
    int generatorParamID; // 0: MelVol, 1: MelSpd, 2: HarmVol, 3: HarmSpd, 4: Root
};

// Enum for generator params
enum GenParam {
    GEN_MEL_VOL = 0,
    GEN_MEL_SPD,
    GEN_HARM_VOL,
    GEN_HARM_SPD,
    GEN_ROOT
};

std::vector<ParamEntry> paramMap;

void init_param_map() {
    // Generators
    paramMap.push_back({"melody_vol", false, Parameter::Unused, GEN_MEL_VOL});
    paramMap.push_back({"melody_speed", false, Parameter::Unused, GEN_MEL_SPD});
    paramMap.push_back({"harmony_vol", false, Parameter::Unused, GEN_HARM_VOL});
    paramMap.push_back({"harmony_speed", false, Parameter::Unused, GEN_HARM_SPD});
    paramMap.push_back({"root_note", false, Parameter::Unused, GEN_ROOT});

    // Reverb Params
    // Helper macro to add reverb params
    #define ADD_REV_PARAM(str, enumVal) paramMap.push_back({str, true, Parameter::enumVal, -1})

    ADD_REV_PARAM("input_mix", InputMix);
    ADD_REV_PARAM("pre_delay", PreDelay);
    ADD_REV_PARAM("high_pass", HighPass);
    ADD_REV_PARAM("low_pass", LowPass);
    ADD_REV_PARAM("tap_count", TapCount);
    ADD_REV_PARAM("tap_length", TapLength);
    ADD_REV_PARAM("tap_gain", TapGain);
    ADD_REV_PARAM("tap_decay", TapDecay);
    ADD_REV_PARAM("diffusion_enabled", DiffusionEnabled);
    ADD_REV_PARAM("diffusion_stages", DiffusionStages);
    ADD_REV_PARAM("diffusion_delay", DiffusionDelay);
    ADD_REV_PARAM("diffusion_feedback", DiffusionFeedback);
    ADD_REV_PARAM("line_count", LineCount);
    ADD_REV_PARAM("line_delay", LineDelay);
    ADD_REV_PARAM("line_decay", LineDecay);
    ADD_REV_PARAM("late_diffusion_enabled", LateDiffusionEnabled);
    ADD_REV_PARAM("late_diffusion_stages", LateDiffusionStages);
    ADD_REV_PARAM("late_diffusion_delay", LateDiffusionDelay);
    ADD_REV_PARAM("late_diffusion_feedback", LateDiffusionFeedback);
    ADD_REV_PARAM("post_low_shelf_gain", PostLowShelfGain);
    ADD_REV_PARAM("post_low_shelf_freq", PostLowShelfFrequency);
    ADD_REV_PARAM("post_high_shelf_gain", PostHighShelfGain);
    ADD_REV_PARAM("post_high_shelf_freq", PostHighShelfFrequency);
    ADD_REV_PARAM("post_cutoff_freq", PostCutoffFrequency);
    ADD_REV_PARAM("early_diff_mod_amount", EarlyDiffusionModAmount);
    ADD_REV_PARAM("early_diff_mod_rate", EarlyDiffusionModRate);
    ADD_REV_PARAM("line_mod_amount", LineModAmount);
    ADD_REV_PARAM("line_mod_rate", LineModRate);
    ADD_REV_PARAM("late_diff_mod_amount", LateDiffusionModAmount);
    ADD_REV_PARAM("late_diff_mod_rate", LateDiffusionModRate);
    ADD_REV_PARAM("dry_out", DryOut);
    ADD_REV_PARAM("predelay_out", PredelayOut);
    ADD_REV_PARAM("early_out", EarlyOut);
    ADD_REV_PARAM("main_out", MainOut);
    ADD_REV_PARAM("hi_pass_enabled", HiPassEnabled);
    ADD_REV_PARAM("low_pass_enabled", LowPassEnabled);
    ADD_REV_PARAM("low_shelf_enabled", LowShelfEnabled);
    ADD_REV_PARAM("high_shelf_enabled", HighShelfEnabled);
    ADD_REV_PARAM("cutoff_enabled", CutoffEnabled);
    ADD_REV_PARAM("late_stage_tap", LateStageTap);
    ADD_REV_PARAM("interpolation", Interpolation);
}

void process_command(std::string cmd_line) {
    auto tokens = split(cmd_line, ' ');
    if (tokens.empty()) return;

    std::string cmd = tokens[0];

    if (cmd == "list") {
        printf("Available parameters (0-100):\n");
        for (const auto& entry : paramMap) {
            float val = 0.0f;
            if (entry.isReverb) {
                if (reverb) {
                    float raw = reverb->GetAllParameters()[(int)entry.reverbParam];
                    val = raw * 100.0f;
                }
            } else {
                if (generator) {
                    switch (entry.generatorParamID) {
                        case GEN_MEL_VOL: val = generator->GetMelodyVolume(); break;
                        case GEN_MEL_SPD: val = generator->GetMelodySpeed(); break;
                        case GEN_HARM_VOL: val = generator->GetHarmonyVolume(); break;
                        case GEN_HARM_SPD: val = generator->GetHarmonySpeed(); break;
                        case GEN_ROOT: val = generator->GetRootNote(); break;
                    }
                }
            }
            printf("  %s: %.2f\n", entry.name.c_str(), val);
        }
    } else if (cmd == "set") {
        if (tokens.size() < 3) {
            printf("Usage: set <param> <value>\n");
            return;
        }
        std::string paramName = tokens[1];
        float val = std::atof(tokens[2].c_str());

        // Find param
        bool found = false;
        for (const auto& entry : paramMap) {
            if (entry.name == paramName) {
                found = true;
                if (entry.isReverb) {
                    if (reverb) {
                        reverb->SetParameter(entry.reverbParam, val / 100.0f);
                        printf("Set reverb %s to %.2f\n", paramName.c_str(), val);
                    }
                } else {
                    if (generator) {
                        switch (entry.generatorParamID) {
                            case GEN_MEL_VOL: generator->SetMelodyVolume(val); break;
                            case GEN_MEL_SPD: generator->SetMelodySpeed(val); break;
                            case GEN_HARM_VOL: generator->SetHarmonyVolume(val); break;
                            case GEN_HARM_SPD: generator->SetHarmonySpeed(val); break;
                            case GEN_ROOT: generator->SetRootNote(val); break;
                        }
                        printf("Set generator %s to %.2f\n", paramName.c_str(), val);
                    }
                }
                break;
            }
        }
        if (!found) {
            printf("Parameter '%s' not found.\n", paramName.c_str());
        }
    } else {
        printf("Unknown command. Use 'list' or 'set <param> <value>'.\n");
    }
}

void serial_console_task(void* pvParameters) {
    init_param_map();

#ifdef ESP_PLATFORM
    // Configure stdin/stdout for serial
    esp_vfs_dev_uart_port_set_rx_line_endings(0, ESP_LINE_ENDINGS_CR);
    esp_vfs_dev_uart_port_set_tx_line_endings(0, ESP_LINE_ENDINGS_CRLF);

    // Install UART driver for stdin
    const uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };
    uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_0, &uart_config);
    esp_vfs_dev_uart_use_driver(UART_NUM_0);

    linenoiseSetMultiLine(1);
    linenoiseHistorySetMaxLen(20);
#endif

    printf("\n\nCloudSeed Serial Console Ready\n");
    printf("Type 'list' to see parameters.\n");

    while (true) {
#ifdef ESP_PLATFORM
        char* line = linenoise("cmd> ");
        if (line == NULL) {
            continue;
        }
        if (strlen(line) > 0) {
            linenoiseHistoryAdd(line);
            process_command(std::string(line));
        }
        linenoiseFree(line);
#else
        std::string line;
        std::cout << "cmd> ";
        if (std::getline(std::cin, line)) {
            process_command(line);
        }
#endif
    }
}
