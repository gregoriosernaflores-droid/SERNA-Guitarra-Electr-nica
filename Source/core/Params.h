#pragma once
namespace serna {
enum class Mode { Rasgueo, Punteo, Ambos, Manual };
struct Params {
    Mode mode = Mode::Ambos;
    int pattern = 0;          // 0..12 (ver Patterns.h)
    int style = 0;            // 0..5 : melodico, ritmico, suave, bailable, tradicional, moderno
    int key = 0;              // 0 = automatica (sigue el acorde), 1..12 = Do..Si
    bool minorKey = true;
    bool hold = false;
    float strumSpeed = 1.0f, intensity = 0.85f, brightness = 0.7f, tuning = 0.0f;
    float sustain = 0.7f, leadVelocity = 1.0f;
    float strumGain = 0.9f, leadGain = 0.9f, masterGain = 1.0f;
    float chorus = 0.3f, delay = 0.25f, drive = 0.15f, vibrato = 0.25f;
    float bassDb = 0.0f, midDb = 0.0f, trebleDb = 0.0f;
    double bpm = 96.0;
};
}
