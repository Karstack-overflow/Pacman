#pragma once

#include "Figur.h"

#include <QList>

#include <random>

class Geist : public Figur {
public:
    enum class Charakter {
        Jaeger,       // läuft Pacman direkt hinterher
        Abfaenger,    // zielt vor Pacman
        Flankierer,   // nimmt Pacman mit dem Jäger in die Zange
        Schuechterner // haut ab, sobald er Pacman zu nahe kommt
    };
    enum class Zustand { Wartet, Unterwegs, Aengstlich, Gefressen };

    Geist(Charakter charakter, const Spielfeld& spielfeld, QPoint start, double wartezeit);

    Charakter charakter() const { return m_charakter; }
    Zustand zustand() const { return m_zustand; }

    void zuruecksetzen();
    void erschrecken();
    void beruhigen();
    void fressen();
    void wenden();                         // beim Wechsel zwischen Jagd und Pause
    void zielen(QPoint ziel) { m_ziel = ziel; }

    void schritt(const Spielfeld& spielfeld, double strecke, double sekunden, std::mt19937& zufall);

private:
    Richtung waehleRichtung(const Spielfeld& spielfeld) override;

    Charakter m_charakter;
    Zustand m_zustand = Zustand::Wartet;
    QPoint m_start;
    QPoint m_ziel;
    QList<int> m_heimweg;                  // Entfernung jedes Feldes zum Start
    double m_wartezeit;
    double m_wartetNoch;
    std::mt19937* m_zufall = nullptr;
};
