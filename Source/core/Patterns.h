// Patrones de rasgueo y punteo: 16 pasos = 1 compas de 4/4 (semicorcheas).
#pragma once

namespace serna {
// D/U = abajo/arriba fuerte, d/u = suave, X/x = golpe apagado (chasquido)
// B = bajo fundamental, F = bajo quinta, T = tremolo, 0..5 = cuerda suelta del acorde, . = dejar sonar
struct StrumPattern { const char* name; const char* steps; float gate; };

inline constexpr int numStrumPatterns = 13;
inline const StrumPattern strumPatterns[numStrumPatterns] = {
    { "Cumbia Sureña 1",          "B.x.U.u.F.x.U.u.", 1.0f },
    { "Cumbia Sureña 2",          "B.uuU.u.F.uuU.u.", 1.0f },
    { "Cumbia Sureña tradicional","B...U...F...U...", 1.0f },
    { "Cumbia Sureña moderna",    "D..uX.u..u.uX.uu", 1.0f },
    { "Normal",                   "D...D.U...U.D.U.", 1.0f },
    { "Acentuado",                "D.u.X.u.d.u.X.uu", 1.0f },
    { "Corto",                    "x.X.x.X.x.X.x.X.", 1.0f },
    { "Largo",                    "D.......D.......", 1.0f },
    { "Doble",                    "DU..DU..DU..DU..", 1.0f },
    { "Trémolo",                  "TTTTTTTTTTTTTTTT", 1.0f },
    { "Arpegio",                  "0.2.3.4.5.4.3.2.", 1.0f },
    { "Punteado",                 "B.3.4.3.F.3.4.5.", 1.0f },
    { "Rápido",                   "DuDuDuDuDuDuDuDu", 1.0f },
};

// x = nota picada, h = ligado (hammer-on / pull-off), s = slide, a = nota del acorde, - = silencio
struct LeadStyle { const char* name; const char* a; const char* b; float velocity; };

inline constexpr int numLeadStyles = 6;
inline const LeadStyle leadStyles[numLeadStyles] = {
    { "Melódico",    "x---x-h-x---s---", "x-x-h---x-s-----", 0.85f },
    { "Rítmico",     "x-xxx-x-x-xxx-x-", "x-xx-xx-x-xx-x-x", 0.90f },
    { "Suave",       "x-------s-------", "x-----h-x-------", 0.55f },
    { "Bailable",    "a-x-a-xhx-a-x-a-", "x-a-x-a-xhx-a-xx", 0.95f },
    { "Tradicional", "x-xhx---a-xhx---", "x-x-x-h-s---a---", 0.80f },
    { "Moderno",     "aaaax-s-h-x-aaaa", "x-shx-xhs-x-h-x-", 0.90f },
};
}
