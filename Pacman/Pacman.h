#pragma once

#include "Figur.h"

class Pacman : public Figur {
public:
    void starten(QPoint feld);

    // Merkt sich die gewünschte Richtung; abgebogen wird, sobald es möglich ist
    void lenken(Richtung richtung);
    void schritt(const Spielfeld& spielfeld, double strecke);

private:
    Richtung waehleRichtung(const Spielfeld& spielfeld) override;

    Richtung m_wunsch = Richtung::Keine;
};
