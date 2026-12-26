// Una cuerda de guitarra: sintesis Karplus-Strong o reproduccion de muestra WAV.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace serna {

struct Sample { int root = 60; double sampleRate = 44100.0; std::vector<float> data; };
using SampleSet = std::vector<Sample>;

struct Random {
    std::uint32_t s = 0x1234abcd;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s & 0xffffff) / 16777216.0f; }
    float bipolar() { return next() * 2.0f - 1.0f; }
    int below(int n) { return (int)(next() * (float)n) % n; }
};

class Voice {
public:
    void prepare(double newRate) {
        rate = newRate;
        buffer.assign((size_t)(rate / 30.0) + 8, 0.0f);   // hasta ~30 Hz
        kill();
    }
    void kill() { active = false; note = -1; env = 0; std::fill(buffer.begin(), buffer.end(), 0.0f); }

    // glideFrom >= 0: slide / hammer-on / pull-off desde esa nota, sin nuevo golpe de pua
    void start(int midiNote, float velocity, float brightness, float sustainAmount,
               bool muted, const SampleSet* samples, Random& rng,
               float glideFrom = -1.0f, float glideSeconds = 0.0f)
    {
        kill();
        active = true; released = false; note = midiNote; age = 0;
        pitch = (float)midiNote;
        glide = 0.0f; glideStep = 0.0f;
        if (glideFrom >= 0.0f && glideSeconds > 0.0f) {
            glide = glideFrom - pitch;
            glideStep = -glide / (float)(glideSeconds * rate);
        }
        const bool legato = glideFrom >= 0.0f;
        t60 = muted ? 0.09f : 0.6f + 5.0f * sustainAmount;
        damp = 0.62f - 0.55f * brightness;
        gain = velocity;
        env = 1.0f; lp = 0.0f; write = 0;
        attack = 0.0f; attackStep = 1.0f / (float)(rate * (legato ? 0.008 : 0.001));
        pick = legato ? 0.0f : velocity * (0.10f + 0.20f * brightness);

        sample = nullptr;
        if (samples != nullptr)
            for (const auto& s : *samples)
                if (!s.data.empty() && (sample == nullptr || std::abs(s.root - midiNote) < std::abs(sample->root - midiNote)))
                    sample = &s;
        samplePos = 0.0;
        if (sample != nullptr) return;

        const double freq = 440.0 * std::pow(2.0, (pitch + glide - 69.0f) / 12.0);
        const int period = std::max(4, std::min((int)(rate / freq), (int)buffer.size() - 8));
        std::vector<float>& b = buffer;
        float smooth = 0.0f;
        const float colour = 0.25f + 0.7f * brightness * (0.5f + 0.5f * velocity);
        const int size = (int)b.size();
        const int pickOffset = std::max(1, period / 5);            // posicion de la pua
        for (int i = 0; i < period; ++i) {
            smooth += colour * (rng.bipolar() - smooth);
            b[(size_t)(size - period + i)] = smooth;
        }
        for (int i = period - 1; i >= pickOffset; --i)
            b[(size_t)(size - period + i)] -= 0.9f * b[(size_t)(size - period + i - pickOffset)];
        float mean = 0.0f;
        for (int i = 0; i < period; ++i) mean += b[(size_t)(size - period + i)];
        mean /= (float)period;
        for (int i = 0; i < period; ++i) b[(size_t)(size - period + i)] -= mean;
    }

    void release(float seconds = 0.12f) { if (active) { released = true; releaseCoef = std::exp(-6.9f / (float)(seconds * rate)); } }

    // bendSemis incluye afinacion, pitch bend y vibrato
    float process(float bendSemis, Random& rng) {
        if (!active) return 0.0f;
        if (glideStep != 0.0f) {
            glide += glideStep;
            if ((glideStep > 0 && glide >= 0) || (glideStep < 0 && glide <= 0)) { glide = 0; glideStep = 0; }
        }
        const float semis = pitch + glide + bendSemis;
        float out = 0.0f;

        if (sample != nullptr) {
            const int n = (int)sample->data.size();
            const int i = (int)samplePos;
            if (i >= n - 1) { active = false; return 0.0f; }
            const float f = (float)(samplePos - i);
            out = sample->data[(size_t)i] * (1.0f - f) + sample->data[(size_t)i + 1] * f;
            samplePos += std::pow(2.0, (semis - (float)sample->root) / 12.0) * sample->sampleRate / rate;
            if (t60 < 0.2f) env *= std::exp(-6.9f / (float)(t60 * rate));
        } else {
            const double freq = 440.0 * std::pow(2.0, (semis - 69.0f) / 12.0);
            const int size = (int)buffer.size();
            double length = rate / freq - damp / (1.0f - damp);   // compensa el retardo del filtro
            length = std::max(2.0, std::min(length, (double)size - 4.0));
            double read = (double)write - length;
            if (read < 0) read += size;
            const int i1 = (int)read;
            const float f = (float)(read - i1);
            const float y0 = buffer[(size_t)((i1 + size - 1) % size)], y1 = buffer[(size_t)(i1 % size)],
                        y2 = buffer[(size_t)((i1 + 1) % size)], y3 = buffer[(size_t)((i1 + 2) % size)];
            const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3,
                        c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            out = ((c3 * f + c2) * f + c1) * f + y1;
            lp = (1.0f - damp) * out + damp * lp;
            const float loss = (float)std::pow(10.0, -3.0 / (t60 * freq));
            buffer[(size_t)write] = lp * loss;
            write = (write + 1) % size;
        }

        if (pick > 0.0001f) { out += pick * rng.bipolar(); pick *= std::exp(-1.0f / (float)(0.0025 * rate)); }
        if (released) env *= releaseCoef;
        attack = std::min(1.0f, attack + attackStep);
        ++age;
        if ((released && env < 0.0005f) || env < 0.0005f || age > (long)(rate * (t60 * 1.3f + 0.2f))) active = false;
        return out * env * attack * gain;
    }

    bool active = false, released = false;
    int note = -1;
    long age = 0;

private:
    double rate = 44100.0, samplePos = 0.0;
    std::vector<float> buffer;
    const Sample* sample = nullptr;
    float pitch = 60, glide = 0, glideStep = 0, damp = 0.3f, t60 = 3, gain = 1, env = 0,
          lp = 0, attack = 0, attackStep = 1, pick = 0, releaseCoef = 0.999f;
    int write = 0;
};
}
