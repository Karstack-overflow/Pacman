#include "Geist.h"

#include "Spielfeld.h"

#include <algorithm>

Geist::Geist(Charakter charakter, const Spielfeld& spielfeld, QPoint start, double wartezeit)
    : m_charakter(charakter)
    , m_start(start)
    , m_heimweg(spielfeld.entfernungenZu(start))
    , m_wartezeit(wartezeit)
    , m_wartetNoch(wartezeit)
{
    zuruecksetzen();
}

void Geist::zuruecksetzen()
{
    setzen(m_start, Richtung::Keine);
    m_wartetNoch = m_wartezeit;
    m_zustand = Zustand::Wartet;
}

void Geist::erschrecken()
{
    if (m_zustand == Zustand::Gefressen)
        return;
    if (m_zustand == Zustand::Unterwegs)
        umkehren();
    m_zustand = Zustand::Aengstlich;
}

void Geist::beruhigen()
{
    if (m_zustand == Zustand::Aengstlich)
        m_zustand = Zustand::Unterwegs;
}

void Geist::fressen()
{
    m_zustand = Zustand::Gefressen;
}

void Geist::wenden()
{
    if (m_zustand == Zustand::Unterwegs)
        umkehren();
}

void Geist::schritt(const Spielfeld& spielfeld, double strecke, double sekunden, std::mt19937& zufall)
{
    if (m_zustand == Zustand::Wartet) {
        m_wartetNoch -= sekunden;
        if (m_wartetNoch > 0)
            return;
        m_zustand = Zustand::Unterwegs;
    }
    m_zufall = &zufall;
    bewegen(spielfeld, strecke);
}

Richtung Geist::waehleRichtung(const Spielfeld& spielfeld)
{
    // Gefressene Geister laufen auf dem kürzesten Weg heim und dürfen dabei auch umdrehen
    if (m_zustand == Zustand::Gefressen && feld() == m_start)
        m_zustand = Zustand::Unterwegs;
    const bool heimwaerts = m_zustand == Zustand::Gefressen;

    QList<Richtung> moeglich;
    for (Richtung richtung : alleRichtungen) {
        const bool rueckwaerts = richtung == umgekehrt(this->richtung());
        if (spielfeld.nachbar(feld(), richtung) && (heimwaerts || !rueckwaerts))
            moeglich.append(richtung);
    }
    if (moeglich.isEmpty())
        return umgekehrt(richtung());     // Sackgasse

    if (m_zustand == Zustand::Aengstlich)
        return moeglich[std::uniform_int_distribution<qsizetype>(0, moeglich.size() - 1)(*m_zufall)];

    const auto bewertung = [&](Richtung richtung) {
        const QPoint feld = *spielfeld.nachbar(this->feld(), richtung);
        if (heimwaerts)
            return m_heimweg[spielfeld.index(feld)];
        const QPoint abstand = feld - m_ziel;
        return QPoint::dotProduct(abstand, abstand);
    };
    return *std::min_element(moeglich.cbegin(), moeglich.cend(),
                             [&](Richtung a, Richtung b) { return bewertung(a) < bewertung(b); });
}
