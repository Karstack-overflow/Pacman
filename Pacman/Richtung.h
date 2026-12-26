#pragma once

#include <QPoint>

enum class Richtung { Keine, Hoch, Links, Runter, Rechts };

// Reihenfolge entscheidet bei Gleichstand, wohin ein Geist abbiegt
inline constexpr Richtung alleRichtungen[] = { Richtung::Hoch, Richtung::Links, Richtung::Runter, Richtung::Rechts };

inline QPoint vektor(Richtung richtung)
{
    switch (richtung) {
    case Richtung::Hoch:   return { 0, -1 };
    case Richtung::Links:  return { -1, 0 };
    case Richtung::Runter: return { 0, 1 };
    case Richtung::Rechts: return { 1, 0 };
    case Richtung::Keine:  break;
    }
    return { 0, 0 };
}

inline Richtung umgekehrt(Richtung richtung)
{
    switch (richtung) {
    case Richtung::Hoch:   return Richtung::Runter;
    case Richtung::Links:  return Richtung::Rechts;
    case Richtung::Runter: return Richtung::Hoch;
    case Richtung::Rechts: return Richtung::Links;
    case Richtung::Keine:  break;
    }
    return Richtung::Keine;
}
