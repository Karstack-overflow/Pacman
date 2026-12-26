#pragma once

#include <QColor>
#include <QFont>
#include <QGraphicsItem>

class Spiel;

namespace farben {
inline constexpr QColor hintergrund { 8, 8, 24 };
inline constexpr QColor wand { 45, 85, 255 };
inline constexpr QColor punkt { 255, 200, 170 };
inline constexpr QColor pacman { 255, 220, 0 };
inline constexpr QColor text { 235, 235, 245 };
inline constexpr QColor gedaempft { 140, 145, 175 };
inline constexpr QColor warnung { 255, 90, 90 };
}

QFont schrift(int groesse);
void zeichnePacman(QPainter* painter, QPointF mitte, double radius, double winkel, double mund);

// Die folgenden Items zeichnen den Zustand eines Spiels. Ihre Einheit ist ein Feld (1.0 x 1.0),
// die Mitte von Feld (0, 0) liegt im Ursprung.

class WaendeItem : public QGraphicsItem {
public:
    WaendeItem(const Spiel& spiel, QGraphicsItem* parent);
    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

private:
    const Spiel& m_spiel;
};

class PunkteItem : public QGraphicsItem {
public:
    PunkteItem(const Spiel& spiel, QGraphicsItem* parent);
    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget*) override;

    void aktualisieren(double zeit);          // nur für das Blinken
    void feldGeaendert(QPoint feld);

private:
    const Spiel& m_spiel;
    bool m_hell = true;
    bool m_frucht = false;
};

class PacmanItem : public QGraphicsItem {
public:
    PacmanItem(const Spiel& spiel, QGraphicsItem* parent);
    QRectF boundingRect() const override { return { -0.5, -0.5, 1, 1 }; }
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

    void aktualisieren(double zeit);

private:
    const Spiel& m_spiel;
    double m_mund = 0;
};

class GeistItem : public QGraphicsItem {
public:
    GeistItem(const Spiel& spiel, int nummer, QGraphicsItem* parent);
    QRectF boundingRect() const override { return { -0.5, -0.5, 1, 1 }; }
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

    void aktualisieren(double zeit);

private:
    const Spiel& m_spiel;
    int m_nummer;
    double m_zeit = 0;
};

// Schriftzug für das Menü
class TitelItem : public QGraphicsItem {
public:
    using QGraphicsItem::QGraphicsItem;
    QRectF boundingRect() const override { return { 0, 0, 700, 170 }; }
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;
};

// Punktestand, Level und Leben neben dem Spielfeld
class Anzeige : public QGraphicsItem {
public:
    Anzeige(const Spiel& spiel, int highscore);
    QRectF boundingRect() const override { return { 0, 0, 320, 420 }; }
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

private:
    const Spiel& m_spiel;
    int m_highscore;
};
