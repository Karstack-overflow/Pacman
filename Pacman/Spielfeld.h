#pragma once

#include "Richtung.h"

#include <QList>
#include <QString>

#include <optional>

// Das Labyrinth. Es wird aus einer Textdatei gelesen: eine Zeile pro Reihe, die Felder durch Kommas getrennt.
// Die Größe ergibt sich aus der Datei, im Code muss dafür nichts angepasst werden.
class Spielfeld {
public:
    // Die Zahlen sind die Werte in der Textdatei
    enum class Feld {
        GehwegMitPunkt = 1,
        GehwegOhnePunkt = 2,
        GehwegMitFrucht = 3,        // hier erscheint die Frucht
        GehwegMitGeisterpunkt = 4,  // danach kann Pacman Geister fressen
        Wand = 5,
        Teleporter = 6,             // offener Rand, führt zur gegenüberliegenden Seite
        PacmanStart = 7,
        GeisterStart = 8,
    };

    // Liefern bei einem Fehler nichts zurück und beschreiben ihn in "fehler"
    static std::optional<Spielfeld> ausDatei(const QString& pfad, QString* fehler = nullptr);
    static std::optional<Spielfeld> ausText(const QString& text, QString* fehler = nullptr);

    int breite() const { return m_breite; }
    int hoehe() const { return m_hoehe; }
    QPoint pacmanStart() const { return m_pacmanStart; }
    const QList<QPoint>& geisterStarts() const { return m_geisterStarts; }
    std::optional<QPoint> fruchtFeld() const { return m_fruchtFeld; }

    bool enthaelt(QPoint p) const;
    Feld feld(QPoint p) const;
    bool istWand(QPoint p) const;

    // Das Feld, auf dem man von p aus in dieser Richtung landet; nichts, wenn dort eine Wand ist
    std::optional<QPoint> nachbar(QPoint p, Richtung richtung) const;

    // Entfernt Punkt oder Geisterpunkt und liefert, was auf dem Feld lag
    Feld essen(QPoint p);
    int punkteUebrig() const { return m_punkteUebrig; }

    // Schritte von jedem Feld bis zum Ziel (-1 = nicht erreichbar), abzurufen mit index()
    QList<int> entfernungenZu(QPoint ziel) const;
    int index(QPoint p) const { return p.y() * m_breite + p.x(); }

private:
    Spielfeld() = default;
    QString pruefen() const;

    int m_breite = 0;
    int m_hoehe = 0;
    int m_punkteUebrig = 0;
    QList<Feld> m_felder;
    QPoint m_pacmanStart { -1, -1 };
    QList<QPoint> m_geisterStarts;
    std::optional<QPoint> m_fruchtFeld;
};
