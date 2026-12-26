// Motor de punteo: crea frases de 4 compases (motivo, variacion, motivo, cierre).
#pragma once
#include <array>
#include "Harmony.h"
#include "Params.h"
#include "Patterns.h"
#include "Voice.h"

namespace serna {
class LeadEngine {
public:
    void prepare(double r) { rate = r; for (auto& v : voices) v.prepare(r); reset(); }
    void reset() { for (auto& v : voices) v.kill(); last = 69; arp = 0; cur = 0; newMotif(); }
    void stop() { for (auto& v : voices) v.release(0.2f); }

    void step(long index, const Chord& chord, const Params& p, const SampleSet* samples,
              double stepSamples, Random& rng)
    {
        const int s = (int)(index % 16), bar = (int)((index / 16) % 4);
        if (index % 64 == 0) newMotif();
        const auto& style = leadStyles[p.style];
        char c = (bar % 2 == 0 ? style.a : style.b)[s];
        const bool closing = bar == 3 && s >= 12;
        if (closing) c = s == 12 ? 'a' : (s == 14 ? 's' : '-');
        if (c == '-') return;

        const int scale = scaleMask(chord, p.key, p.minorKey);
        int note;
        if (closing && s == 14)      note = nearest(last, bit(chord.root));       // resolucion
        else if (c == 'a') {                                                       // arpegio
            note = last + 1;
            while (!(chord.mask & bit(note))) ++note;
            if (++arp % 4 == 0 || note > 81) note = nearest(70, chord.mask);
        } else {
            int move = motif[(size_t)s];
            if (bar == 3) move = -move;                                            // variacion
            note = last;
            for (int i = 0; i < std::abs(move); ++i)
                do note += move > 0 ? 1 : -1; while (!(scale & bit(note)));
            if (s % 8 == 0) note = nearest(note, chord.mask);                      // tiempo fuerte
        }
        while (note > 83) note -= 12;
        while (note < 62) note += 12;

        const bool slide = c == 's', tied = c == 'h';
        const float from = (slide || tied) ? (float)last : -1.0f;
        voices[(size_t)cur].release(0.04f);
        cur ^= 1;
        const float vel = style.velocity * p.leadVelocity * (s % 4 == 0 ? 1.0f : 0.82f) * (tied ? 0.8f : 1.0f);
        voices[(size_t)cur].start(note, vel, p.brightness, p.sustain, false, samples, rng,
                                  from, slide ? 0.08f : 0.012f);
        // los estilos ritmicos cortan la nota; los melodicos la dejan sonar
        gate = (long)(stepSamples * ((p.style == 1 || p.style == 3) ? 1.7 : 6.0));
        last = note;
    }

    float process(float bend, Random& rng) {
        if (gate > 0 && --gate == 0) voices[(size_t)cur].release(0.15f);
        return (voices[0].process(bend, rng) + voices[1].process(bend, rng)) * 0.6f;
    }

private:
    static int nearest(int note, int mask) { return snap(note, mask); }
    void newMotif() {
        static const int moves[] = { -2, -1, -1, 0, 1, 1, 2 };
        for (auto& m : motif) m = moves[rng.below(7)];
    }
    double rate = 44100;
    std::array<Voice, 2> voices;
    std::array<int, 16> motif {};
    Random rng;
    long gate = 0;
    int last = 69, arp = 0, cur = 0;
};
}
