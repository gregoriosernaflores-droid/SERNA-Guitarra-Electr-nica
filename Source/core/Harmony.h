// Deteccion de acordes, escalas y digitacion de guitarra.
#pragma once
#include <array>
#include <cstdlib>
#include <vector>

namespace serna {
struct Chord { int root = 9; int mask = 0; bool minor = true; };

inline int bit(int pc) { return 1 << (((pc % 12) + 12) % 12); }
inline int intervals(std::initializer_list<int> list, int root) { int m = 0; for (int i : list) m |= bit(root + i); return m; }

inline Chord detectChord(const std::vector<int>& notes) {   // notas ordenadas de grave a aguda
    Chord best;
    if (notes.empty()) return best;
    int played = 0;
    for (int n : notes) played |= bit(n);
    const std::initializer_list<int> types[] = { {0,4,7}, {0,3,7}, {0,4,7,10}, {0,3,7,10}, {0,4,7,11}, {0,5,7}, {0,3,6} };
    int bestScore = -1000;
    for (int root = 0; root < 12; ++root) {
        int t = 0;
        for (const auto& type : types) {
            const int mask = intervals(type, root);
            int score = 0;
            for (int pc = 0; pc < 12; ++pc) {
                const bool a = (played >> pc) & 1, b = (mask >> pc) & 1;
                score += (a && b) ? 4 : (a ? -3 : (b ? -1 : 0));
            }
            if (root == notes.front() % 12) score += 2;
            score = score * 10 - t;                    // en empate gana el acorde mas simple
            if (score > bestScore) { bestScore = score; best = { root, mask, t == 1 || t == 3 || t == 6 }; }
            ++t;
        }
    }
    return best;
}

inline int scaleMask(const Chord& chord, int key, bool minorKey) {
    if (key > 0)
        return minorKey ? intervals({0,2,3,5,7,8,10}, key - 1) : intervals({0,2,4,5,7,9,11}, key - 1);
    const int base = chord.minor ? intervals({0,2,3,5,7,8,10}, chord.root) : intervals({0,2,4,5,7,9}, chord.root);
    return base | chord.mask;
}

// -1 = cuerda que no suena
inline std::array<int, 6> voiceChord(const Chord& c) {
    const int open[6] = { 40, 45, 50, 55, 59, 64 };
    std::array<int, 6> out { -1, -1, -1, -1, -1, -1 };
    int s = 0;
    for (; s < 3 && out[(size_t)s] < 0; ++s)
        for (int f = 0; f <= 4; ++f)
            if ((open[s] + f) % 12 == c.root) { out[(size_t)s] = open[s] + f; break; }
    for (; s < 6; ++s)
        for (int f = 0; f <= 5; ++f)
            if (c.mask & bit(open[s] + f)) { out[(size_t)s] = open[s] + f; break; }
    return out;
}

// nota de la mascara mas cercana a 'note'
inline int snap(int note, int mask) {
    for (int d = 0; d < 7; ++d) {
        if (mask & bit(note - d)) return note - d;
        if (mask & bit(note + d)) return note + d;
    }
    return note;
}
}
