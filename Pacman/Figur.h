#pragma once

#include "Richtung.h"

#include <QPointF>

class Spielfeld;

// Gemeinsame Bewegung von Pacman und Geistern. Eine Figur läuft immer von Feldmitte zu Feldmitte und
// entscheidet nur dort über die Richtung. Dadurch kann sie nie in einer Wand stecken.
class Figur {
public:
    virtual ~Figur() = default;

    void setzen(QPoint feld, Richtung richtung);

    QPoint feld() const;          // das Feld, auf dem die Figur überwiegend steht
    QPointF position() const;     // genaue Position, 1.0 = ein Feld
    Richtung richtung() const { return m_richtung; }
    bool laeuft() const { return m_laeuft; }

protected:
    void bewegen(const Spielfeld& spielfeld, double strecke);
    void umkehren();

    virtual Richtung waehleRichtung(const Spielfeld& spielfeld) = 0;

private:
    QPoint m_von;
    QPoint m_nach;
    double m_fortschritt = 0;     // 0 = auf m_von, 1 = auf m_nach
    Richtung m_richtung = Richtung::Keine;
    bool m_laeuft = false;
};
