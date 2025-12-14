#ifndef GENERATOR_H
#define GENERATOR_H

#include <cmath>
#include <vector>
#include <string>
#include <map>

class Generator {
public:
    Generator(float sampleRate);
    void Init();
    float Process();

    // Parameters 0-100
    void SetMelodyVolume(float val);
    void SetMelodySpeed(float val);
    void SetHarmonyVolume(float val);
    void SetHarmonySpeed(float val);
    void SetRootNote(float val); // 0-100 maps to note range

    float GetMelodyVolume() const { return melodyVolume * 100.0f; }
    float GetMelodySpeed() const { return melodySpeedVal; }
    float GetHarmonyVolume() const { return harmonyVolume * 100.0f; }
    float GetHarmonySpeed() const { return harmonySpeedVal; }
    float GetRootNote() const { return rootNoteVal; }

private:
    float sampleRate;

    // Melody
    float melodyVolume = 0.5f;
    float melodySpeedVal = 50.0f;
    float melodyPhase = 0.0f;
    float melodyFreq = 440.0f;
    int melodyNoteIndex = 0;
    int melodyCounter = 0;
    int melodyDuration = 0;
    bool melodyIsLongSection = false;
    int melodySectionCounter = 0;
    int melodySectionDuration = 0;

    // Harmony
    float harmonyVolume = 0.5f;
    float harmonySpeedVal = 20.0f;
    float harmonyPhase[3] = {0.0f, 0.0f, 0.0f};
    float harmonyFreq[3] = {220.0f, 261.63f, 329.63f};
    int harmonyChordIndex = 0;
    int harmonyCounter = 0;
    int harmonyDuration = 0;

    float rootNoteVal = 50.0f; // Default center
    float baseFreq = 440.0f; // A4

    // Helpers
    float Triangle(float phase);
    float MidiToFreq(int note);
    void UpdateMelodyLogic();
    void UpdateHarmonyLogic();
    void UpdateFrequencies();

    // Constants
    const int scaleOffsets[6] = {0, 3, 5, 7, 10, 12};
};

#endif
