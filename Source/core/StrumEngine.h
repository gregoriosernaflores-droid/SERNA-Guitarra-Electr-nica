// Motor de rasgueo: convierte un patron + acorde en golpes sobre 6 cuerdas.
#pragma once
#include <array>
#include "Harmony.h"
#include "Params.h"
#include "Patterns.h"
#include "Voice.h"

namespace serna {
class StrumEngine {
public:
    void prepare(double r) { rate = r; for (auto& v : voices) v.prepare(r); reset(); }
    void reset() { for (auto& v : voices) v.kill(); for (auto& p : pending) p.wait = -1; which.fill(0); }
    void stop() { for (auto& p : pending) p.wait = -1; for (auto& v : voices) v.release(0.2f); }

    void step(int index, const Chord& chord, const Params& p, double stepSamples, Random& rng) {
        const auto& pat = strumPatterns[p.pattern];
        const char c = pat.steps[index % 16];
        const auto frets = voiceChord(chord);
        const float v = p.intensity;
        const double spread = rate * 0.013 / std::max(0.25f, p.strumSpeed);
        switch (c) {
            case 'D': strum(frets, true,  v,         spread, false, 0); break;
            case 'd': strum(frets, true,  v * 0.6f,  spread, false, 0); break;
            case 'U': strum(frets, false, v * 0.9f,  spread * 0.6, false, 0); break;
            case 'u': strum(frets, false, v * 0.55f, spread * 0.6, false, 0); break;
            case 'X': strum(frets, true,  v,         spread * 0.4, true, 0); break;
            case 'x': strum(frets, false, v * 0.6f,  spread * 0.4, true, 0); break;
            case 'T': strum(frets, true,  v * 0.6f,  spread * 0.25, false, 0);
                      strum(frets, false, v * 0.45f, spread * 0.25, false, stepSamples * 0.5); break;
            case 'B': case 'F': {
                int s = 0; while (s < 5 && frets[(size_t)s] < 0) ++s;
                int note = frets[(size_t)s];
                if (c == 'F') { s = std::min(5, s + 1); note = frets[(size_t)s]; }
                if (note >= 0) push(s, note, v, false, rng.next() * rate * 0.002);
                break;
            }
            default:
                if (c >= '0' && c <= '5') {
                    int s = c - '0';
                    while (s < 5 && frets[(size_t)s] < 0) ++s;
                    if (frets[(size_t)s] >= 0) push(s, frets[(size_t)s], v * 0.85f, false, 0);
                }
        }
    }

    float process(float bend, const Params& p, const SampleSet* samples, Random& rng) {
        for (auto& e : pending) {
            if (e.wait < 0) continue;
            if (e.wait > 0) { --e.wait; continue; }
            auto& cur = which[(size_t)e.string];
            voices[(size_t)(e.string * 2 + cur)].release(0.03f);
            cur ^= 1;
            voices[(size_t)(e.string * 2 + cur)].start(e.note, e.velocity * (0.92f + 0.08f * rng.next()),
                p.brightness, p.sustain, e.muted, samples, rng);
            e.wait = -1;
        }
        float sum = 0;
        for (auto& v : voices) sum += v.process(bend, rng);
        return sum * 0.28f;
    }

private:
    struct Pending { long wait = -1; int string = 0, note = 0; float velocity = 0; bool muted = false; };

    void strum(const std::array<int, 6>& frets, bool down, float velocity, double spread, bool muted, double offset) {
        int order = 0;
        for (int i = 0; i < 6; ++i) {
            const int s = down ? i : 5 - i;
            if (frets[(size_t)s] < 0 || (!down && s < 2)) continue;    // hacia arriba: cuerdas agudas
            push(s, frets[(size_t)s], velocity, muted, offset + spread * order++);
        }
    }
    void push(int string, int note, float velocity, bool muted, double wait) {
        for (auto& e : pending)
            if (e.wait < 0) { e = { (long)wait, string, note, velocity, muted }; return; }
    }
    double rate = 44100;
    std::array<Voice, 12> voices;
    std::array<int, 6> which {};
    std::array<Pending, 48> pending;
};
}
