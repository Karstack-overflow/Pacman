#include "Pacman.h"

#include "Spielfeld.h"

void Pacman::starten(QPoint feld)
{
    setzen(feld, Richtung::Links);
    m_wunsch = Richtung::Links;
}

void Pacman::lenken(Richtung richtung)
{
    m_wunsch = richtung;
    if (laeuft() && richtung == umgekehrt(this->richtung()))
        umkehren();
}

void Pacman::schritt(const Spielfeld& spielfeld, double strecke)
{
    bewegen(spielfeld, strecke);
}

Richtung Pacman::waehleRichtung(const Spielfeld& spielfeld)
{
    return spielfeld.nachbar(feld(), m_wunsch) ? m_wunsch : richtung();
}
