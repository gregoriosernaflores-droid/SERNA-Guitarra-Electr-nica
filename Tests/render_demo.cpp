// Prueba del motor sin JUCE: genera demo_serna.wav y comprueba que no haya errores.
#include <cstdio>
#include <cstdint>
#include <cassert>
#include "../Source/core/Engine.h"
using namespace serna;

int main() {
    const int sr = 44100;
    Engine e; e.prepare(sr);
    std::vector<float> L, R;
    float l[256], r[256];
    auto play = [&](std::vector<int> ch, double seconds) {
        e.allNotesOff();
        for (int n : ch) e.noteOn(n, 0.9f);
        for (int done = 0; done < (int)(seconds * sr); done += 256) {
            e.render(l, r, 256, false);
            L.insert(L.end(), l, l + 256); R.insert(R.end(), r, r + 256);
        }
    };
    const std::vector<std::vector<int>> song = { {57,60,64}, {55,59,62}, {53,57,60}, {52,56,59} };
    for (int pass = 0; pass < 2; ++pass) {
        e.params.pattern = pass; e.params.style = pass == 0 ? 0 : 3;
        for (const auto& ch : song) play(ch, 2.5);
    }
    // recorre todos los patrones, estilos y modos
    float peak = 0; bool finite = true;
    const size_t demoLength = L.size();
    for (int m = 0; m < 4; ++m) for (int p = 0; p < numStrumPatterns; ++p) {
        e.params.mode = (Mode)m; e.params.pattern = p; e.params.style = p % numLeadStyles;
        play({45, 60, 64}, 0.8);
    }
    for (size_t i = 0; i < L.size(); ++i) { finite = finite && std::isfinite(L[i]) && std::isfinite(R[i]); peak = std::max(peak, std::abs(L[i])); }
    std::printf("muestras=%zu pico=%.3f finito=%d\n", L.size(), peak, (int)finite);

    FILE* f = std::fopen("demo_serna.wav", "wb");
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); u32(36 + (uint32_t)demoLength * 4); std::fwrite("WAVEfmt ", 1, 8, f);
    u32(16); u16(1); u16(2); u32(sr); u32(sr * 4); u16(4); u16(16);
    std::fwrite("data", 1, 4, f); u32((uint32_t)demoLength * 4);
    for (size_t i = 0; i < demoLength; ++i) { u16((uint16_t)(int16_t)(L[i] * 32000)); u16((uint16_t)(int16_t)(R[i] * 32000)); }
    std::fclose(f);
    return finite ? 0 : 1;
}
