#include "Spiel.h"

#include <QLineF>

#include <algorithm>
#include <utility>

namespace {

// Geschwindigkeiten in Feldern pro Sekunde, Zeiten in Sekunden
constexpr double zeitschritt = 1.0 / 120;
constexpr double beruehrung = 0.6;          // so nah müssen sich Pacman und Geist kommen

constexpr double bereitDauer = 2.0;
constexpr double gestorbenDauer = 1.5;
constexpr double geschafftDauer = 2.0;
constexpr double fruchtDauer = 10.0;
constexpr double jagdDauer = 20.0;
constexpr double pausenDauer = 5.0;         // Geister ziehen sich in ihre Ecken zurück
constexpr double geisterAbstand = 2.5;      // so lange nacheinander laufen die Geister los

constexpr int punktWert = 10;
constexpr int geisterpunktWert = 50;
constexpr int geistWert = 200;              // verdoppelt sich mit jedem weiteren Geist
constexpr int fruchtWert = 100;             // mal Level
constexpr int extraLebenAb = 10000;

double pacmanTempo(int level) { return std::min(5.5 + 0.25 * (level - 1), 7.5); }
double geisterTempo(int level) { return pacmanTempo(level) * std::min(0.78 + 0.03 * (level - 1), 1.0); }
double angstDauer(int level) { return std::max(7.0 - 0.6 * (level - 1), 2.0); }

}

Spiel::Spiel(QList<Spielfeld> level, std::mt19937::result_type startwert)
    : m_levelListe(std::move(level))
    , m_zufall(startwert)
    , m_spielfeld(m_levelListe.first())
{
    starteLevel(1);
}

void Spiel::lenken(Richtung richtung)
{
    if (m_phase == Phase::Bereit || m_phase == Phase::Laeuft)
        m_pacman.lenken(richtung);
}

QList<Spiel::Ereignis> Spiel::ereignisseAbholen()
{
    return std::exchange(m_ereignisse, {});
}

void Spiel::starteLevel(int level)
{
    using Charakter = Geist::Charakter;
    constexpr Charakter charaktere[] = { Charakter::Jaeger, Charakter::Abfaenger, Charakter::Flankierer, Charakter::Schuechterner };

    m_level = level;
    m_spielfeld = m_levelListe[(level - 1) % m_levelListe.size()];
    m_punkteImLevel = m_spielfeld.punkteUebrig();
    m_fruchtRest = 0;

    m_geister.clear();
    const QList<QPoint>& starts = m_spielfeld.geisterStarts();
    for (qsizetype i = 0; i < starts.size(); ++i)
        m_geister.append(Geist(charaktere[i % std::size(charaktere)], m_spielfeld, starts[i], double(i) * geisterAbstand));

    melde(Ereignis::Art::LevelGestartet);
    starteRunde();
}

void Spiel::starteRunde()
{
    m_pacman.starten(m_spielfeld.pacmanStart());
    for (Geist& geist : m_geister)
        geist.zuruecksetzen();
    m_angstRest = 0;
    m_jagd = false;
    m_jagdZeit = pausenDauer;
    wechsle(Phase::Bereit, bereitDauer);
}

void Spiel::wechsle(Phase phase, double sekunden)
{
    m_phase = phase;
    m_phasenDauer = m_phasenZeit = sekunden;
    m_phasenRest = 1;
}

void Spiel::aktualisieren(double sekunden)
{
    // Immer gleich große Schritte, damit das Spiel auf jedem Rechner gleich schnell läuft
    m_zeitrest += sekunden;
    while (m_zeitrest >= zeitschritt) {
        m_zeitrest -= zeitschritt;
        if (m_phase == Phase::Laeuft) {
            schritt(zeitschritt);
        } else if (m_phase != Phase::GameOver) {
            m_phasenZeit -= zeitschritt;
            m_phasenRest = std::max(0.0, m_phasenZeit / m_phasenDauer);
            if (m_phasenZeit <= 0)
                phaseAbgelaufen();
        }
    }
}

void Spiel::phaseAbgelaufen()
{
    switch (m_phase) {
    case Phase::Bereit:
        m_phase = Phase::Laeuft;
        break;
    case Phase::Gestorben:
        if (m_leben > 0) {
            starteRunde();
        } else {
            m_phase = Phase::GameOver;
            melde(Ereignis::Art::GameOver);
        }
        break;
    case Phase::LevelGeschafft:
        starteLevel(m_level + 1);
        break;
    case Phase::Laeuft:
    case Phase::GameOver:
        break;
    }
}

void Spiel::schritt(double sekunden)
{
    if (m_angstRest > 0) {
        m_angstRest -= sekunden;
        if (m_angstRest <= 0) {
            m_angstRest = 0;
            for (Geist& geist : m_geister)
                geist.beruhigen();
        }
    } else {
        m_jagdZeit -= sekunden;
        if (m_jagdZeit <= 0) {
            m_jagd = !m_jagd;
            m_jagdZeit = m_jagd ? jagdDauer : pausenDauer;
            for (Geist& geist : m_geister)
                geist.wenden();
        }
    }
    m_fruchtRest = std::max(0.0, m_fruchtRest - sekunden);

    m_pacman.schritt(m_spielfeld, pacmanTempo(m_level) * sekunden);
    pruefeFeld();
    if (m_phase != Phase::Laeuft)
        return;

    bewegeGeister(sekunden);
    pruefeBeruehrungen();
}

void Spiel::bewegeGeister(double sekunden)
{
    for (Geist& geist : m_geister) {
        double tempo = geisterTempo(m_level);
        if (geist.zustand() == Geist::Zustand::Aengstlich)
            tempo *= 0.6;
        else if (geist.zustand() == Geist::Zustand::Gefressen)
            tempo *= 2.5;

        geist.zielen(zielFuer(geist));
        geist.schritt(m_spielfeld, tempo * sekunden, sekunden, m_zufall);
    }
}

QPoint Spiel::zielFuer(const Geist& geist) const
{
    using Charakter = Geist::Charakter;
    const QPoint pacman = m_pacman.feld();
    const QPoint blick = vektor(m_pacman.richtung());
    const int rechts = m_spielfeld.breite() - 1;
    const int unten = m_spielfeld.hoehe() - 1;

    switch (geist.charakter()) {
    case Charakter::Jaeger:
        return m_jagd ? pacman : QPoint(rechts, 0);
    case Charakter::Abfaenger:
        return m_jagd ? pacman + 4 * blick : QPoint(0, 0);
    case Charakter::Flankierer:
        // Spiegelbild des Jägers an einem Punkt kurz vor Pacman
        return m_jagd ? 2 * (pacman + 2 * blick) - m_geister.first().feld() : QPoint(rechts, unten);
    case Charakter::Schuechterner: {
        const QPoint abstand = geist.feld() - pacman;
        const bool weitWeg = QPoint::dotProduct(abstand, abstand) > 5 * 5;
        return m_jagd && weitWeg ? pacman : QPoint(0, unten);
    }
    }
    return pacman;
}

void Spiel::pruefeFeld()
{
    using Feld = Spielfeld::Feld;
    const QPoint feld = m_pacman.feld();

    switch (m_spielfeld.essen(feld)) {
    case Feld::GehwegMitPunkt:
        erhoehen(punktWert);
        melde(Ereignis::Art::PunktGefressen, feld, punktWert);
        break;
    case Feld::GehwegMitGeisterpunkt:
        erhoehen(geisterpunktWert);
        melde(Ereignis::Art::GeisterpunktGefressen, feld, geisterpunktWert);
        m_angstRest = angstDauer(m_level);
        m_gefresseneGeister = 0;
        for (Geist& geist : m_geister)
            geist.erschrecken();
        break;
    case Feld::GehwegMitFrucht:
        if (m_fruchtRest > 0) {
            m_fruchtRest = 0;
            erhoehen(fruchtWert * m_level);
            melde(Ereignis::Art::FruchtGefressen, feld, fruchtWert * m_level);
        }
        return;
    default:
        return;
    }

    const int uebrig = m_spielfeld.punkteUebrig();
    if (uebrig == 0) {
        melde(Ereignis::Art::LevelGeschafft);
        wechsle(Phase::LevelGeschafft, geschafftDauer);
    } else if (m_spielfeld.fruchtFeld() && (uebrig == m_punkteImLevel * 2 / 3 || uebrig == m_punkteImLevel / 3)) {
        m_fruchtRest = fruchtDauer;
    }
}

void Spiel::pruefeBeruehrungen()
{
    for (Geist& geist : m_geister) {
        if (geist.zustand() == Geist::Zustand::Gefressen
            || QLineF(geist.position(), m_pacman.position()).length() > beruehrung)
            continue;

        if (geist.zustand() == Geist::Zustand::Aengstlich) {
            const int punkte = geistWert << std::min(m_gefresseneGeister, 3);
            ++m_gefresseneGeister;
            geist.fressen();
            erhoehen(punkte);
            melde(Ereignis::Art::GeistGefressen, geist.feld(), punkte);
        } else {
            --m_leben;
            melde(Ereignis::Art::PacmanGestorben, m_pacman.feld());
            wechsle(Phase::Gestorben, gestorbenDauer);
            return;
        }
    }
}

void Spiel::erhoehen(int punkte)
{
    if (m_score < extraLebenAb && m_score + punkte >= extraLebenAb) {
        ++m_leben;
        melde(Ereignis::Art::ExtraLeben);
    }
    m_score += punkte;
}
