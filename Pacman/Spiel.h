#pragma once

#include "Geist.h"
#include "Pacman.h"
#include "Spielfeld.h"

#include <QList>

#include <random>

// Die Spielregeln, ohne jede Oberfläche: Zeit läuft über aktualisieren(), Eingaben kommen über lenken()
class Spiel {
public:
    enum class Phase { Bereit, Laeuft, Gestorben, LevelGeschafft, GameOver };

    struct Ereignis {
        enum class Art {
            LevelGestartet,
            PunktGefressen,
            GeisterpunktGefressen,
            GeistGefressen,
            FruchtGefressen,
            ExtraLeben,
            PacmanGestorben,
            LevelGeschafft,
            GameOver,
        };
        Art art;
        QPoint feld;
        int punkte = 0;
    };

    Spiel(QList<Spielfeld> level, std::mt19937::result_type startwert);

    void lenken(Richtung richtung);
    void aktualisieren(double sekunden);
    QList<Ereignis> ereignisseAbholen();

    Phase phase() const { return m_phase; }
    double phasenRest() const { return m_phasenRest; }   // 1 = Phase beginnt gerade, 0 = vorbei
    int score() const { return m_score; }
    int leben() const { return m_leben; }
    int level() const { return m_level; }
    double angstRest() const { return m_angstRest; }     // Sekunden, die Geister noch Angst haben
    bool fruchtSichtbar() const { return m_fruchtRest > 0; }

    const Spielfeld& spielfeld() const { return m_spielfeld; }
    const Pacman& pacman() const { return m_pacman; }
    const QList<Geist>& geister() const { return m_geister; }

private:
    void starteLevel(int level);
    void starteRunde();
    void wechsle(Phase phase, double sekunden);
    void phaseAbgelaufen();
    void schritt(double sekunden);
    void bewegeGeister(double sekunden);
    void pruefeFeld();
    void pruefeBeruehrungen();
    void erhoehen(int punkte);
    QPoint zielFuer(const Geist& geist) const;
    void melde(Ereignis::Art art, QPoint feld = {}, int punkte = 0) { m_ereignisse.append({ art, feld, punkte }); }

    QList<Spielfeld> m_levelListe;
    std::mt19937 m_zufall;
    QList<Ereignis> m_ereignisse;

    Spielfeld m_spielfeld;
    Pacman m_pacman;
    QList<Geist> m_geister;

    Phase m_phase = Phase::Bereit;
    double m_phasenDauer = 0;
    double m_phasenZeit = 0;
    double m_phasenRest = 0;
    double m_zeitrest = 0;

    int m_score = 0;
    int m_leben = 3;
    int m_level = 1;
    int m_punkteImLevel = 0;
    int m_gefresseneGeister = 0;    // seit dem letzten Geisterpunkt
    double m_angstRest = 0;
    double m_fruchtRest = 0;
    double m_jagdZeit = 0;
    bool m_jagd = false;
};
