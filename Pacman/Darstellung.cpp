#include "Darstellung.h"

#include "Spiel.h"

#include <QFontDatabase>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionGraphicsItem>

#include <algorithm>
#include <cmath>
#include <numbers>

QFont schrift(int groesse)
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    font.setPixelSize(groesse);
    font.setBold(true);
    return font;
}

void zeichnePacman(QPainter* painter, QPointF mitte, double radius, double winkel, double mund)
{
    const QRectF kreis(mitte.x() - radius, mitte.y() - radius, 2 * radius, 2 * radius);
    painter->setPen(Qt::NoPen);
    painter->setBrush(farben::pacman);
    painter->drawPie(kreis, int((winkel + mund) * 16), int((360 - 2 * mund) * 16));
}

static QRectF feldRechteck(const Spielfeld& spielfeld)
{
    return { -0.5, -0.5, double(spielfeld.breite()), double(spielfeld.hoehe()) };
}

// --- Wände ---

WaendeItem::WaendeItem(const Spiel& spiel, QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , m_spiel(spiel)
{
    // Wände ändern sich im Level nicht, deshalb nur einmal zeichnen
    setCacheMode(DeviceCoordinateCache);
}

QRectF WaendeItem::boundingRect() const
{
    return feldRechteck(m_spiel.spielfeld());
}

void WaendeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    const Spielfeld& s = m_spiel.spielfeld();
    const auto wand = [&s](QPoint p) { return s.enthaelt(p) && s.istWand(p); };
    constexpr QPoint rechts(1, 0);
    constexpr QPoint unten(0, 1);

    // Benachbarte Wände werden zu möglichst langen Linien verbunden, dicke Blöcke zusätzlich gefüllt
    QPainterPath linien;
    QPainterPath flaechen;
    const auto linieAb = [&](QPoint anfang, QPoint schritt) {
        if (wand(anfang - schritt))
            return;
        QPoint ende = anfang;
        while (wand(ende + schritt))
            ende += schritt;
        if (ende != anfang) {
            linien.moveTo(anfang);
            linien.lineTo(ende);
        }
    };
    for (int y = 0; y < s.hoehe(); ++y) {
        for (int x = 0; x < s.breite(); ++x) {
            const QPoint p(x, y);
            if (!wand(p))
                continue;
            linieAb(p, rechts);
            linieAb(p, unten);
            if (wand(p + rechts) && wand(p + unten) && wand(p + rechts + unten))
                flaechen.addRect(QRectF(x, y, 1, 1));
            if (!wand(p - rechts) && !wand(p + rechts) && !wand(p - unten) && !wand(p + unten)) {
                // Einzelner Block: ein winziges Stück, das erst durch den breiten Stift sichtbar wird
                linien.moveTo(p);
                linien.lineTo(QPointF(p) + QPointF(0.01, 0));
            }
        }
    }

    // Erst breit in Blau, dann schmaler in dunkel: übrig bleibt ein leuchtender Rand
    const QColor innen(16, 20, 70);
    painter->strokePath(linien, QPen(farben::wand, 0.62, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->strokePath(linien, QPen(innen, 0.46, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->strokePath(flaechen, QPen(innen, 0.1));
    painter->fillPath(flaechen, innen);
}

// --- Punkte und Frucht ---

PunkteItem::PunkteItem(const Spiel& spiel, QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , m_spiel(spiel)
{
    setFlag(ItemUsesExtendedStyleOption);     // für exposedRect
}

QRectF PunkteItem::boundingRect() const
{
    return feldRechteck(m_spiel.spielfeld());
}

void PunkteItem::feldGeaendert(QPoint feld)
{
    update(QRectF(feld.x() - 0.5, feld.y() - 0.5, 1, 1));
}

void PunkteItem::aktualisieren(double zeit)
{
    const Spielfeld& s = m_spiel.spielfeld();
    const bool hell = std::fmod(zeit, 0.5) < 0.3;
    if (hell != m_hell) {
        m_hell = hell;
        for (int y = 0; y < s.hoehe(); ++y)
            for (int x = 0; x < s.breite(); ++x)
                if (s.feld({ x, y }) == Spielfeld::Feld::GehwegMitGeisterpunkt)
                    feldGeaendert({ x, y });
    }
    if (m_spiel.fruchtSichtbar() != m_frucht) {
        m_frucht = m_spiel.fruchtSichtbar();
        feldGeaendert(*s.fruchtFeld());
    }
}

static void zeichneKirsche(QPainter* painter, QPointF mitte)
{
    painter->save();
    painter->translate(mitte);
    painter->setPen(QPen(QColor(90, 200, 90), 0.06, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(QPointF(-0.16, 0.12), QPointF(0.12, -0.3));
    painter->drawLine(QPointF(0.18, 0.16), QPointF(0.12, -0.3));
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(230, 40, 60));
    painter->drawEllipse(QPointF(-0.17, 0.16), 0.16, 0.16);
    painter->drawEllipse(QPointF(0.18, 0.2), 0.16, 0.16);
    painter->setBrush(QColor(255, 255, 255, 170));
    painter->drawEllipse(QPointF(-0.22, 0.11), 0.04, 0.04);
    painter->drawEllipse(QPointF(0.13, 0.15), 0.04, 0.04);
    painter->restore();
}

void PunkteItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget*)
{
    const Spielfeld& s = m_spiel.spielfeld();
    const QRectF bereich = option->exposedRect;
    const int x1 = std::max(0, int(std::floor(bereich.left() + 0.5)));
    const int y1 = std::max(0, int(std::floor(bereich.top() + 0.5)));
    const int x2 = std::min(s.breite() - 1, int(std::floor(bereich.right() + 0.5)));
    const int y2 = std::min(s.hoehe() - 1, int(std::floor(bereich.bottom() + 0.5)));

    for (int y = y1; y <= y2; ++y) {
        for (int x = x1; x <= x2; ++x) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(farben::punkt);
            switch (s.feld({ x, y })) {
            case Spielfeld::Feld::GehwegMitPunkt:
                painter->drawEllipse(QPointF(x, y), 0.09, 0.09);
                break;
            case Spielfeld::Feld::GehwegMitGeisterpunkt:
                painter->drawEllipse(QPointF(x, y), m_hell ? 0.27 : 0.19, m_hell ? 0.27 : 0.19);
                break;
            case Spielfeld::Feld::GehwegMitFrucht:
                if (m_spiel.fruchtSichtbar())
                    zeichneKirsche(painter, QPointF(x, y));
                break;
            default:
                break;
            }
        }
    }
}

// --- Pacman ---

PacmanItem::PacmanItem(const Spiel& spiel, QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , m_spiel(spiel)
{
    setZValue(1);
}

void PacmanItem::aktualisieren(double zeit)
{
    using Phase = Spiel::Phase;
    setPos(m_spiel.pacman().position());
    setVisible(m_spiel.phase() != Phase::GameOver);

    if (m_spiel.phase() == Phase::Gestorben)
        m_mund = 180 * (1 - m_spiel.phasenRest());      // klappt auf, bis nichts mehr übrig ist
    else if (m_spiel.phase() == Phase::Laeuft && m_spiel.pacman().laeuft())
        m_mund = 4 + 21 * (1 + std::sin(zeit * 24));
    update();
}

void PacmanItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    double winkel = 0;
    switch (m_spiel.pacman().richtung()) {
    case Richtung::Hoch:   winkel = 90; break;
    case Richtung::Links:  winkel = 180; break;
    case Richtung::Runter: winkel = 270; break;
    default: break;
    }
    zeichnePacman(painter, {}, 0.42, winkel, m_mund);
}

// --- Geister ---

GeistItem::GeistItem(const Spiel& spiel, int nummer, QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , m_spiel(spiel)
    , m_nummer(nummer)
{
    setZValue(2);
}

void GeistItem::aktualisieren(double zeit)
{
    using Phase = Spiel::Phase;
    m_zeit = zeit;
    setPos(m_spiel.geister()[m_nummer].position());
    setVisible(m_spiel.phase() == Phase::Bereit || m_spiel.phase() == Phase::Laeuft);
    update();
}

void GeistItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    using Zustand = Geist::Zustand;
    using Charakter = Geist::Charakter;
    const Geist& geist = m_spiel.geister()[m_nummer];

    painter->setPen(Qt::NoPen);

    if (geist.zustand() != Zustand::Gefressen) {
        QColor farbe;
        switch (geist.charakter()) {
        case Charakter::Jaeger:        farbe = QColor(255, 50, 50); break;
        case Charakter::Abfaenger:     farbe = QColor(255, 150, 200); break;
        case Charakter::Flankierer:    farbe = QColor(60, 225, 235); break;
        case Charakter::Schuechterner: farbe = QColor(255, 165, 60); break;
        }
        const bool aengstlich = geist.zustand() == Zustand::Aengstlich;
        const bool blinkt = m_spiel.angstRest() < 2 && std::fmod(m_zeit, 0.4) < 0.2;
        if (aengstlich)
            farbe = blinkt ? QColor(240, 240, 255) : QColor(50, 60, 220);

        // Runder Kopf, unten ein wehender Saum
        QPainterPath koerper;
        koerper.moveTo(-0.4, 0.36);
        koerper.lineTo(-0.4, -0.02);
        koerper.arcTo(QRectF(-0.4, -0.42, 0.8, 0.8), 180, -180);
        koerper.lineTo(0.4, 0.36);
        constexpr int punkte = 24;
        for (int i = 1; i <= punkte; ++i) {
            const double anteil = double(i) / punkte;
            const double welle = std::sin(anteil * 6 * std::numbers::pi + m_zeit * 10);
            koerper.lineTo(0.4 - 0.8 * anteil, 0.36 + 0.06 * welle);
        }
        painter->setBrush(farbe);
        painter->drawPath(koerper);

        if (aengstlich) {
            const QColor gesicht = blinkt ? QColor(230, 40, 60) : farben::punkt;
            painter->setBrush(gesicht);
            painter->drawEllipse(QPointF(-0.14, -0.08), 0.05, 0.05);
            painter->drawEllipse(QPointF(0.14, -0.08), 0.05, 0.05);
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(gesicht, 0.05, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const QPointF mund[] = { { -0.24, 0.17 }, { -0.12, 0.09 }, { 0, 0.17 }, { 0.12, 0.09 }, { 0.24, 0.17 } };
            painter->drawPolyline(mund, 5);
            return;
        }
    }

    const QPointF blick = QPointF(vektor(geist.richtung())) * 0.05;
    for (double x : { -0.16, 0.16 }) {
        painter->setBrush(Qt::white);
        painter->drawEllipse(QPointF(x, -0.08) + blick, 0.115, 0.14);
        painter->setBrush(QColor(30, 40, 160));
        painter->drawEllipse(QPointF(x, -0.08) + blick * 2.2, 0.06, 0.07);
    }
}

// --- Titel und Anzeige ---

void TitelItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setFont(schrift(110));
    painter->setPen(farben::pacman);
    painter->drawText(QRectF(0, 0, 700, 120), Qt::AlignCenter, QStringLiteral("PACMAN"));

    zeichnePacman(painter, QPointF(110, 148), 20, 0, 35);
    painter->setBrush(farben::punkt);
    for (int x = 160; x <= 600; x += 40)
        painter->drawEllipse(QPointF(x, 148), 5, 5);
}

Anzeige::Anzeige(const Spiel& spiel, int highscore)
    : m_spiel(spiel)
    , m_highscore(highscore)
{
}

void Anzeige::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    const QLocale deutsch(QLocale::German);
    const auto zeile = [&](double y, const QString& titel, const QString& wert, const QColor& farbe) {
        painter->setFont(schrift(20));
        painter->setPen(farben::gedaempft);
        painter->drawText(QPointF(0, y + 20), titel);
        painter->setFont(schrift(40));
        painter->setPen(farbe);
        painter->drawText(QPointF(0, y + 62), wert);
    };
    zeile(0, QStringLiteral("Score"), deutsch.toString(m_spiel.score()), farben::text);
    zeile(100, QStringLiteral("Highscore"), deutsch.toString(std::max(m_highscore, m_spiel.score())), farben::pacman);
    zeile(200, QStringLiteral("Level"), deutsch.toString(m_spiel.level()), farben::text);

    painter->setFont(schrift(20));
    painter->setPen(farben::gedaempft);
    painter->drawText(QPointF(0, 320), QStringLiteral("Leben"));
    for (int i = 0; i < m_spiel.leben(); ++i)
        zeichnePacman(painter, QPointF(18 + i * 46, 352), 18, 0, 32);
}
