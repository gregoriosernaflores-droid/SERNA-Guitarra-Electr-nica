// Distorsion suave, ecualizador de 3 bandas, chorus y delay.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace serna {
class Effects {
public:
    void prepare(double r) {
        rate = r;
        chorusBuf.assign((size_t)(r * 0.05) + 4, 0.0f);
        for (auto& d : delayBuf) d.assign((size_t)(r * 2.0) + 4, 0.0f);
        reset();
    }
    void reset() {
        std::fill(chorusBuf.begin(), chorusBuf.end(), 0.0f);
        for (auto& d : delayBuf) std::fill(d.begin(), d.end(), 0.0f);
        low = high = dcX = dcY = 0; cw = dw = 0; phase = 0;
    }
    void process(float x, float& left, float& right, float drive, float bassDb, float midDb,
                 float trebleDb, float chorus, float delay, double bpm)
    {
        const float dc = x - dcX + 0.995f * dcY; dcX = x; dcY = dc; x = dc;
        if (drive > 0.001f) {
            const float k = 1.0f + 14.0f * drive;
            x = std::tanh(k * x) / std::tanh(k) * (1.0f - 0.45f * drive) ;
        }
        low  += coef(250.0f)  * (x - low);
        high += coef(2500.0f) * (x - high);
        x = db(bassDb) * low + db(midDb) * (high - low) + db(trebleDb) * (x - high);

        const int cs = (int)chorusBuf.size();
        chorusBuf[(size_t)cw] = x;
        phase += 0.8 / rate; if (phase >= 1.0) phase -= 1.0;
        const float w1 = tap(chorusBuf, cw, rate * (0.012 + 0.004 * std::sin(6.283185307 * phase)));
        const float w2 = tap(chorusBuf, cw, rate * (0.015 + 0.004 * std::cos(6.283185307 * phase)));
        cw = (cw + 1) % cs;
        left = x + chorus * 0.7f * w1;
        right = x + chorus * 0.7f * w2;

        const int ds = (int)delayBuf[0].size();
        const double time = std::min(1.9, 60.0 / std::max(40.0, bpm) * 0.75);   // corchea con puntillo
        const float eL = tap(delayBuf[0], dw, rate * time), eR = tap(delayBuf[1], dw, rate * time);
        delayBuf[0][(size_t)dw] = x * delay + eR * 0.35f;      // ping-pong
        delayBuf[1][(size_t)dw] = eL * 0.55f;
        dw = (dw + 1) % ds;
        left += eL * 0.6f; right += eR * 0.6f;
    }
private:
    static float db(float d) { return std::pow(10.0f, d / 20.0f); }
    float coef(float hz) const { return 1.0f - std::exp(-6.2831853f * hz / (float)rate); }
    static float tap(const std::vector<float>& b, int w, double delaySamples) {
        const int n = (int)b.size();
        double r = w - delaySamples; while (r < 0) r += n;
        const int i = (int)r; const float f = (float)(r - i);
        return b[(size_t)(i % n)] * (1 - f) + b[(size_t)((i + 1) % n)] * f;
    }
    double rate = 44100, phase = 0;
    std::vector<float> chorusBuf, delayBuf[2];
    float low = 0, high = 0, dcX = 0, dcY = 0;
    int cw = 0, dw = 0;
};
}
