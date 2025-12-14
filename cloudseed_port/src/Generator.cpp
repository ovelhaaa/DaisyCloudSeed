#include "Generator.h"
#include <cstdlib>
#include <cstdio>

Generator::Generator(float sampleRate) : sampleRate(sampleRate) {
    Init();
}

void Generator::Init() {
    melodyCounter = 0;
    melodyDuration = 0;
    melodySectionCounter = 0;
    melodySectionDuration = 0;
    melodyIsLongSection = false;

    harmonyCounter = 0;
    harmonyDuration = 0;

    UpdateFrequencies();
}

float Generator::Triangle(float phase) {
    // 0..1 -> -1..1 triangle
    // y = 4 * |t - floor(t + 0.5)| - 1
    float t = phase;
    return 4.0f * std::abs(t - std::floor(t + 0.5f)) - 1.0f;
}

float Generator::MidiToFreq(int note) {
    return 440.0f * std::pow(2.0f, (note - 69) / 12.0f);
}

void Generator::UpdateFrequencies() {
    // Map rootNoteVal (0-100) to Midi Note (e.g. 36 C2 to 84 C6)
    int rootMidi = 36 + (int)(rootNoteVal * 0.48f);
    baseFreq = MidiToFreq(rootMidi);
}

void Generator::SetMelodyVolume(float val) {
    if (val < 0) val = 0; if (val > 100) val = 100;
    melodyVolume = val / 100.0f;
}

void Generator::SetMelodySpeed(float val) {
    if (val < 0) val = 0; if (val > 100) val = 100;
    melodySpeedVal = val;
}

void Generator::SetHarmonyVolume(float val) {
    if (val < 0) val = 0; if (val > 100) val = 100;
    harmonyVolume = val / 100.0f;
}

void Generator::SetHarmonySpeed(float val) {
    if (val < 0) val = 0; if (val > 100) val = 100;
    harmonySpeedVal = val;
}

void Generator::SetRootNote(float val) {
    if (val < 0) val = 0; if (val > 100) val = 100;
    rootNoteVal = val;
    UpdateFrequencies();
}

void Generator::UpdateMelodyLogic() {
    if (melodyCounter >= melodyDuration) {
        melodyCounter = 0;

        // Check section transition
        if (melodySectionCounter >= melodySectionDuration) {
            melodySectionCounter = 0;
            melodyIsLongSection = !melodyIsLongSection;
            // Short section: 8 notes, Long section: 4 notes
            melodySectionDuration = melodyIsLongSection ? 4 : 8;
        }

        melodySectionCounter++;

        // Determine note duration
        // Base tempo related to melodySpeedVal.
        // Higher speed -> shorter duration.
        // Map 0-100 to some BPM range or samples.
        // Let's say 0 -> 30BPM, 100 -> 300BPM.
        // 1/16 note at 120BPM is ~125ms -> 6000 samples at 48k.

        float speedFactor = 0.2f + (melodySpeedVal / 100.0f) * 1.8f; // 0.2 to 2.0
        int baseDuration = (int)(sampleRate * 0.25f / speedFactor); // Approx 1/4 note

        if (melodyIsLongSection) {
            melodyDuration = baseDuration; // Long note
        } else {
            melodyDuration = baseDuration / 4; // Short note (1/16)
        }

        // Pick a random note from Pentatonic Scale
        // Root Note is baseFreq.
        // Scale: 0, 3, 5, 7, 10, 12
        int offsetIndex = rand() % 6;
        int semitoneOffset = scaleOffsets[offsetIndex];

        // Maybe add octave variation?
        int octave = (rand() % 2);

        float noteFreq = baseFreq * std::pow(2.0f, (semitoneOffset + octave * 12) / 12.0f);
        melodyFreq = noteFreq;
    }
    melodyCounter++;
}

void Generator::UpdateHarmonyLogic() {
    if (harmonyCounter >= harmonyDuration) {
        harmonyCounter = 0;

        // Change chord slowly
        // Speed affects how fast chords change.
        float speedFactor = 0.2f + (harmonySpeedVal / 100.0f) * 1.8f;
        harmonyDuration = (int)(sampleRate * 2.0f / speedFactor); // Chords last ~2 seconds at normal speed

        // Cycle chords: I -> bIII -> V
        // I: 0, 3, 7 (Root, Min3, 5)
        // bIII: 3, 7, 10 (Min3, 5, b7)
        // V: 7, 10, 14 (5, b7, 9/2)

        int semitones[3];
        switch (harmonyChordIndex) {
            case 0: // Root (Min)
                semitones[0] = 0; semitones[1] = 3; semitones[2] = 7;
                break;
            case 1: // bIII (Maj)
                semitones[0] = 3; semitones[1] = 7; semitones[2] = 10;
                break;
            case 2: // V (Min)
                semitones[0] = 7; semitones[1] = 10; semitones[2] = 14;
                break;
        }

        for (int i=0; i<3; i++) {
             // Harmony lower octave
             harmonyFreq[i] = baseFreq * std::pow(2.0f, (semitones[i] - 12) / 12.0f);
        }

        harmonyChordIndex = (harmonyChordIndex + 1) % 3;
    }
    harmonyCounter++;
}

float Generator::Process() {
    UpdateMelodyLogic();
    UpdateHarmonyLogic();

    // Melody
    float melodyInc = melodyFreq / sampleRate;
    melodyPhase += melodyInc;
    if (melodyPhase >= 1.0f) melodyPhase -= 1.0f;
    float melodySample = Triangle(melodyPhase) * melodyVolume;

    // Harmony
    float harmonySample = 0.0f;
    for (int i=0; i<3; i++) {
        float inc = harmonyFreq[i] / sampleRate;
        harmonyPhase[i] += inc;
        if (harmonyPhase[i] >= 1.0f) harmonyPhase[i] -= 1.0f;
        harmonySample += Triangle(harmonyPhase[i]);
    }
    harmonySample = (harmonySample / 3.0f) * harmonyVolume;

    return melodySample + harmonySample;
}
