// Motor completo: MIDI, secuenciador, rasgueo, punteo, notas manuales y efectos.
#pragma once
#include <cmath>
#include <vector>
#include "Effects.h"
#include "LeadEngine.h"
#include "StrumEngine.h"

namespace serna {
class Engine {
public:
    Params params;

    void prepare(double r) {
        rate = r; strum.prepare(r); lead.prepare(r); fx.prepare(r);
        for (auto& v : manual) v.prepare(r);
        held.fill(false); down.fill(false);
        notes.reserve(128); reset();
    }
    void reset() {
        strum.reset(); lead.reset(); fx.reset();
        for (auto& v : manual) v.kill();
        held.fill(false); down.fill(false); pedal = false; running = false; stepPos = 0; lastStep = -1;
    }
    // Llamar solo con el audio detenido
    void setSamples(std::shared_ptr<const SampleSet> s) { reset(); samples = std::move(s); }

    void noteOn(int n, float velocity) {
        if (n < 0 || n > 127) return;
        bool any = false; for (bool d : down) any = any || d;
        if (params.hold && !any) held.fill(false);      // acorde nuevo reemplaza al retenido
        down[(size_t)n] = held[(size_t)n] = true;
        updateChord();
        if (params.mode != Mode::Manual) return;

        // ligado: si hay una nota muy cercana pulsada, hammer-on o pull-off
        float from = -1;
        for (auto& v : manual)
            if (v.active && !v.released && v.note != n && std::abs(v.note - n) <= 2) { from = (float)v.note; v.release(0.02f); break; }
        Voice* target = nullptr;
        for (auto& v : manual) if (!v.active) { target = &v; break; }
        if (target == nullptr) {
            target = &manual[0];
            for (auto& v : manual) if (v.age > target->age) target = &v;
        }
        target->start(n, velocity, params.brightness, params.sustain, false, samples.get(), rng, from, 0.015f);
    }
    void noteOff(int n) {
        if (n < 0 || n > 127) return;
        down[(size_t)n] = false;
        if (!params.hold && !pedal) held[(size_t)n] = false;
        if (!pedal) for (auto& v : manual) if (v.note == n) v.release(0.15f);
        updateChord();
    }
    void sustainPedal(bool on) {
        pedal = on;
        if (on) return;
        for (int n = 0; n < 128; ++n)
            if (!down[(size_t)n]) { if (!params.hold) held[(size_t)n] = false;
                for (auto& v : manual) if (v.note == n) v.release(0.15f); }
        updateChord();
    }
    void allNotesOff() { held.fill(false); down.fill(false); pedal = false; for (auto& v : manual) v.release(); updateChord(); }
    void pitchBend(float semis) { bend = semis; }
    void modWheel(float amount) { wheel = amount; }

    // llamar al inicio del bloque si el DAW esta reproduciendo
    void syncTo(double ppq) {
        const double pos = ppq * 4.0;
        if (std::abs(pos - stepPos) > 0.5) lastStep = -1;   // salto o bucle
        stepPos = pos;
    }

    void render(float* left, float* right, int count, bool hostPlaying) {
        if (!params.hold) for (int n = 0; n < 128; ++n) if (held[(size_t)n] && !down[(size_t)n] && !pedal) { held[(size_t)n] = false; updateChord(); }
        const double stepSamples = rate * 60.0 / std::max(40.0, params.bpm) / 4.0;
        const bool automatic = params.mode != Mode::Manual && !notes.empty();
        if (automatic && !running) { running = true; if (!hostPlaying) stepPos = 0; lastStep = -1; }
        if (!automatic && running) { running = false; strum.stop(); lead.stop(); }

        for (int i = 0; i < count; ++i) {
            if (running && stepPos >= 0) {
                const long idx = (long)std::floor(stepPos);
                if (idx > lastStep || lastStep - idx > 1) {
                    lastStep = idx;
                    if (params.mode != Mode::Punteo) strum.step((int)(idx % 16), chord, params, stepSamples, rng);
                    if (params.mode != Mode::Rasgueo) lead.step(idx, chord, params, samples.get(), stepSamples, rng);
                }
            }
            stepPos += 1.0 / stepSamples;

            vibPhase += 5.5 / rate; if (vibPhase >= 1) vibPhase -= 1;
            const float vib = (float)std::sin(6.283185307 * vibPhase);
            const float base = params.tuning + bend;
            const float leadBend = base + vib * (params.vibrato * 0.25f + wheel * 0.5f);

            float m = 0;
            for (auto& v : manual) m += v.process(leadBend, rng);
            const float x = strum.process(base, params, samples.get(), rng) * params.strumGain
                          + (lead.process(leadBend, rng) + m * 0.45f) * params.leadGain;
            float l = 0, r = 0;
            fx.process(x, l, r, params.drive, params.bassDb, params.midDb, params.trebleDb,
                       params.chorus, params.delay, params.bpm);
            left[i] = std::tanh(l * params.masterGain);       // limitador suave
            right[i] = std::tanh(r * params.masterGain);
        }
    }

private:
    void updateChord() {
        notes.clear();
        for (int n = 0; n < 128; ++n) if (held[(size_t)n]) notes.push_back(n);
        if (!notes.empty()) chord = detectChord(notes);
    }
    double rate = 44100, stepPos = 0, vibPhase = 0;
    long lastStep = -1;
    bool running = false, pedal = false;
    float bend = 0, wheel = 0;
    std::array<bool, 128> held {}, down {};
    std::vector<int> notes;
    Chord chord;
    StrumEngine strum;
    LeadEngine lead;
    Effects fx;
    std::array<Voice, 16> manual;
    std::shared_ptr<const SampleSet> samples;
    Random rng;
};
}
