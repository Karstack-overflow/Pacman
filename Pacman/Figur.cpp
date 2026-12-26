#include "Figur.h"

#include "Spielfeld.h"

#include <utility>

void Figur::setzen(QPoint feld, Richtung richtung)
{
    m_von = m_nach = feld;
    m_fortschritt = 0;
    m_richtung = richtung;
    m_laeuft = false;
}

QPoint Figur::feld() const
{
    return m_fortschritt < 0.5 ? m_von : m_nach;
}

QPointF Figur::position() const
{
    // Vom näheren Feld aus rechnen, damit es auch beim Sprung durch einen Teleporter stimmt
    const QPointF schritt = vektor(m_richtung);
    if (m_fortschritt < 0.5)
        return QPointF(m_von) + schritt * m_fortschritt;
    return QPointF(m_nach) - schritt * (1 - m_fortschritt);
}

void Figur::bewegen(const Spielfeld& spielfeld, double strecke)
{
    while (strecke > 0) {
        if (m_fortschritt == 0) {
            const Richtung richtung = waehleRichtung(spielfeld);
            const auto ziel = spielfeld.nachbar(m_von, richtung);
            m_laeuft = ziel.has_value();
            if (!ziel)
                return;
            m_richtung = richtung;
            m_nach = *ziel;
        }

        const double rest = 1 - m_fortschritt;
        if (strecke < rest) {
            m_fortschritt += strecke;
            return;
        }
        strecke -= rest;
        m_von = m_nach;
        m_fortschritt = 0;
    }
}

void Figur::umkehren()
{
    m_richtung = umgekehrt(m_richtung);
    if (m_fortschritt > 0) {
        std::swap(m_von, m_nach);
        m_fortschritt = 1 - m_fortschritt;
    }
}
