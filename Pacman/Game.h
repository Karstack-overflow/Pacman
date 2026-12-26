#pragma once

#include "Highscore.h"
#include "Richtung.h"
#include "Spielfeld.h"
#include "Ton.h"

#include <QElapsedTimer>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QTimer>

#include <memory>

class Anzeige;
class Button;
class GeistItem;
class PacmanItem;
class PunkteItem;
class Spiel;

// Das Fenster: Menü, Highscore und das laufende Spiel
class Game : public QGraphicsView {
    Q_OBJECT

public:
    Game(QList<Spielfeld> level, Highscore highscore, QWidget* parent = nullptr);
    ~Game() override;

    const Spiel* spiel() const { return m_spiel.get(); }
    bool istPausiert() const { return m_pausiert; }

public slots:
    void zeigeMenue();
    void zeigeHighscore();
    void starteSpiel();
    void wechslePause();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    enum class Bildschirm { Menue, Highscore, Spiel, GameOver };
    using Aktion = void (Game::*)();

    void leeren(Bildschirm naechster);
    Button* neuerButton(const QString& text, QPointF position, Aktion aktion);
    QGraphicsSimpleTextItem* neuerText(const QString& text, int groesse, const QColor& farbe, double mitteX, double y);
    void waehleButton(int nummer);
    void wechsleTon();
    void beenden();
    void zeigeHighscoreListe(int markierterPlatz);

    void zeigeGameOver();
    void speichereNamen();
    void aktualisiereNamen();

    void takt();
    void baueSpielfeld();
    void aktualisiereItems();
    void verarbeiteEreignisse();
    void aktualisiereMeldung();
    void zeigePunkte(QPoint feld, int punkte);

    QList<Spielfeld> m_level;
    Highscore m_highscore;
    Ton m_ton;

    std::unique_ptr<Spiel> m_spiel;
    QGraphicsScene m_szene;             // nach m_spiel, weil die Items darauf verweisen
    Bildschirm m_bildschirm = Bildschirm::Menue;

    QList<Button*> m_buttons;
    int m_auswahl = 0;
    Button* m_tonButton = nullptr;
    Button* m_pauseButton = nullptr;

    QTimer m_takt;
    QElapsedTimer m_uhr;
    double m_zeit = 0;
    bool m_pausiert = false;
    QPoint m_wischStart;

    QGraphicsRectItem* m_brett = nullptr;
    PunkteItem* m_punkte = nullptr;
    PacmanItem* m_pacman = nullptr;
    QList<GeistItem*> m_geister;
    Anzeige* m_anzeige = nullptr;
    QGraphicsSimpleTextItem* m_meldung = nullptr;

    struct Punktetext {
        QGraphicsSimpleTextItem* item;
        double rest;
    };
    QList<Punktetext> m_punktetexte;

    int m_endstand = 0;
    QString m_name;
    QGraphicsSimpleTextItem* m_nameText = nullptr;
};
