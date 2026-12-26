#include "Game.h"

#include "Button.h"
#include "Darstellung.h"
#include "Spiel.h"

#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QRandomGenerator>

#include <algorithm>
#include <utility>

namespace {

constexpr QRectF fenster(0, 0, 1200, 850);
constexpr QRectF brettBereich(25, 25, 800, 800);
constexpr double spalteX = 860;             // rechts neben dem Spielfeld
constexpr int wischWeite = 30;              // Pixel, ab denen eine Wischgeste zählt

Richtung richtungFuer(int taste)
{
    switch (taste) {
    case Qt::Key_Up:    case Qt::Key_W: return Richtung::Hoch;
    case Qt::Key_Left:  case Qt::Key_A: return Richtung::Links;
    case Qt::Key_Down:  case Qt::Key_S: return Richtung::Runter;
    case Qt::Key_Right: case Qt::Key_D: return Richtung::Rechts;
    default: return Richtung::Keine;
    }
}

QString tonText(bool an)
{
    return an ? QStringLiteral("Ton: an") : QStringLiteral("Ton: aus");
}

}

Game::Game(QList<Spielfeld> level, Highscore highscore, QWidget* parent)
    : QGraphicsView(parent)
    , m_level(std::move(level))
    , m_highscore(std::move(highscore))
{
    setWindowTitle(QStringLiteral("Pacman"));
    setMinimumSize(600, 425);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setRenderHint(QPainter::Antialiasing);
    setBackgroundBrush(farben::hintergrund);

    m_szene.setSceneRect(fenster);
    setScene(&m_szene);

    m_takt.setTimerType(Qt::PreciseTimer);
    m_takt.setInterval(16);
    connect(&m_takt, &QTimer::timeout, this, &Game::takt);

    zeigeMenue();
}

Game::~Game() = default;

// --- Bildschirme ---

void Game::leeren(Bildschirm naechster)
{
    m_takt.stop();
    m_szene.clear();
    m_buttons.clear();
    m_geister.clear();
    m_punktetexte.clear();
    m_brett = nullptr;
    m_nameText = nullptr;
    m_tonButton = nullptr;
    m_pauseButton = nullptr;
    m_pausiert = false;
    m_spiel.reset();
    m_bildschirm = naechster;
}

Button* Game::neuerButton(const QString& text, QPointF position, Aktion aktion)
{
    auto* button = new Button(text);
    button->setPos(position);
    m_szene.addItem(button);
    // Verzögert ausführen: die Aktion löscht meist den Button, der sie gerade auslöst
    connect(button, &Button::clicked, this, aktion, Qt::QueuedConnection);

    const int nummer = int(m_buttons.size());
    connect(button, &Button::betreten, this, [this, nummer] { waehleButton(nummer); });
    m_buttons.append(button);
    return button;
}

QGraphicsSimpleTextItem* Game::neuerText(const QString& text, int groesse, const QColor& farbe, double mitteX, double y)
{
    auto* item = m_szene.addSimpleText(text, schrift(groesse));
    item->setBrush(farbe);
    item->setPos(mitteX - item->boundingRect().width() / 2, y);
    return item;
}

void Game::waehleButton(int nummer)
{
    m_auswahl = int((nummer + m_buttons.size()) % m_buttons.size());
    for (int i = 0; i < m_buttons.size(); ++i)
        m_buttons[i]->setzeAusgewaehlt(i == m_auswahl);
}

void Game::zeigeMenue()
{
    leeren(Bildschirm::Menue);

    auto* titel = new TitelItem;
    titel->setPos(fenster.center().x() - titel->boundingRect().width() / 2, 110);
    m_szene.addItem(titel);

    const double x = fenster.center().x() - 130;
    neuerButton(QStringLiteral("Spielen"), QPointF(x, 350), &Game::starteSpiel);
    neuerButton(QStringLiteral("Highscore"), QPointF(x, 425), &Game::zeigeHighscore);
    m_tonButton = neuerButton(tonText(m_ton.istAn()), QPointF(x, 500), &Game::wechsleTon);
    neuerButton(QStringLiteral("Beenden"), QPointF(x, 575), &Game::beenden);
    waehleButton(0);

    neuerText(QStringLiteral("Pfeiltasten, WASD oder Wischen: steuern     P: Pause     M: Ton     F11: Vollbild"),
              18, farben::gedaempft, fenster.center().x(), 740);
}

void Game::zeigeHighscore()
{
    zeigeHighscoreListe(-1);
}

void Game::zeigeHighscoreListe(int markierterPlatz)
{
    leeren(Bildschirm::Highscore);
    neuerText(QStringLiteral("Highscore"), 64, farben::pacman, fenster.center().x(), 60);

    const auto& eintraege = m_highscore.eintraege();
    if (eintraege.isEmpty())
        neuerText(QStringLiteral("Noch keine Einträge"), 28, farben::gedaempft, fenster.center().x(), 340);

    const QLocale deutsch(QLocale::German);
    for (int i = 0; i < eintraege.size(); ++i) {
        const QColor farbe = i == markierterPlatz ? farben::pacman : farben::text;
        const double y = 180 + i * 48;
        neuerText(QStringLiteral("%1.").arg(i + 1), 28, farbe, 390, y);
        neuerText(eintraege[i].name, 28, farbe, 0, y)->setX(450);
        auto* punkte = neuerText(deutsch.toString(eintraege[i].punkte), 28, farbe, 0, y);
        punkte->setX(840 - punkte->boundingRect().width());
    }

    neuerButton(QStringLiteral("Menü"), QPointF(320, 725), &Game::zeigeMenue);
    neuerButton(QStringLiteral("Spielen"), QPointF(620, 725), &Game::starteSpiel);
    waehleButton(markierterPlatz < 0 ? 0 : 1);
}

void Game::zeigeGameOver()
{
    m_endstand = m_spiel->score();
    leeren(Bildschirm::GameOver);

    const double mitte = fenster.center().x();
    neuerText(QStringLiteral("Game Over"), 80, farben::warnung, mitte, 140);
    neuerText(QStringLiteral("%1 Punkte").arg(QLocale(QLocale::German).toString(m_endstand)), 40, farben::text, mitte, 270);

    if (m_highscore.istPlatziert(m_endstand)) {
        neuerText(QStringLiteral("Neuer Highscore! Wie heißt du?"), 28, farben::gedaempft, mitte, 390);
        m_nameText = neuerText({}, 44, farben::pacman, mitte, 440);
        aktualisiereNamen();
        neuerButton(QStringLiteral("Speichern"), QPointF(mitte - 130, 560), &Game::speichereNamen);
    } else {
        neuerButton(QStringLiteral("Nochmal"), QPointF(320, 480), &Game::starteSpiel);
        neuerButton(QStringLiteral("Menü"), QPointF(620, 480), &Game::zeigeMenue);
    }
    waehleButton(0);
}

void Game::aktualisiereNamen()
{
    m_nameText->setText(m_name + u'_');
    m_nameText->setX(fenster.center().x() - m_nameText->boundingRect().width() / 2);
}

void Game::speichereNamen()
{
    if (!m_nameText)
        return;     // doppelt ausgelöst, schon gespeichert
    const QString name = m_name.trimmed().isEmpty() ? QStringLiteral("Spieler") : m_name;
    zeigeHighscoreListe(m_highscore.eintragen(name, m_endstand));
}

void Game::beenden()
{
    close();
}

void Game::wechsleTon()
{
    m_ton.setzeAn(!m_ton.istAn());
    if (m_tonButton)
        m_tonButton->setzeText(tonText(m_ton.istAn()));
}

// --- Laufendes Spiel ---

void Game::starteSpiel()
{
    leeren(Bildschirm::Spiel);
    m_spiel = std::make_unique<Spiel>(m_level, QRandomGenerator::global()->generate());

    m_anzeige = new Anzeige(*m_spiel, m_highscore.bester());
    m_anzeige->setPos(spalteX, 40);
    m_szene.addItem(m_anzeige);

    m_pauseButton = neuerButton(QStringLiteral("Pause"), QPointF(spalteX, 600), &Game::wechslePause);
    m_tonButton = neuerButton(tonText(m_ton.istAn()), QPointF(spalteX, 670), &Game::wechsleTon);
    neuerButton(QStringLiteral("Menü"), QPointF(spalteX, 740), &Game::zeigeMenue);

    m_meldung = m_szene.addSimpleText({}, schrift(60));
    m_meldung->setBrush(farben::pacman);
    m_meldung->setPen(QPen(farben::hintergrund, 10, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    m_meldung->setZValue(10);

    verarbeiteEreignisse();     // baut das Spielfeld für Level 1
    aktualisiereMeldung();
    m_uhr.start();
    m_takt.start();
}

void Game::baueSpielfeld()
{
    delete m_brett;
    m_geister.clear();

    const Spielfeld& s = m_spiel->spielfeld();
    const double feldGroesse = std::min(brettBereich.width() / s.breite(), brettBereich.height() / s.hoehe());

    m_brett = m_szene.addRect(QRectF(-0.5, -0.5, s.breite(), s.hoehe()), Qt::NoPen);
    m_brett->setFlag(QGraphicsItem::ItemClipsChildrenToShape);      // für den Weg durch die Teleporter
    m_brett->setScale(feldGroesse);
    m_brett->setPos(brettBereich.center() - m_brett->rect().center() * feldGroesse);

    new WaendeItem(*m_spiel, m_brett);
    m_punkte = new PunkteItem(*m_spiel, m_brett);
    m_pacman = new PacmanItem(*m_spiel, m_brett);
    for (int i = 0; i < m_spiel->geister().size(); ++i)
        m_geister.append(new GeistItem(*m_spiel, i, m_brett));
    aktualisiereItems();
}

void Game::aktualisiereItems()
{
    m_punkte->aktualisieren(m_zeit);
    m_pacman->aktualisieren(m_zeit);
    for (GeistItem* geist : std::as_const(m_geister))
        geist->aktualisieren(m_zeit);
}

void Game::takt()
{
    // Nach einem Hänger nicht die ganze verpasste Zeit auf einmal nachholen
    const double sekunden = std::min(m_uhr.restart() / 1000.0, 0.1);
    m_zeit += sekunden;

    m_spiel->aktualisieren(sekunden);
    verarbeiteEreignisse();
    if (m_bildschirm != Bildschirm::Spiel)
        return;

    aktualisiereItems();
    aktualisiereMeldung();

    for (Punktetext& text : m_punktetexte) {
        text.rest -= sekunden;
        text.item->moveBy(0, -30 * sekunden);
        if (text.rest <= 0)
            delete std::exchange(text.item, nullptr);
    }
    m_punktetexte.removeIf([](const Punktetext& text) { return !text.item; });
}

void Game::verarbeiteEreignisse()
{
    using Art = Spiel::Ereignis::Art;
    using Klang = Ton::Klang;

    const auto ereignisse = m_spiel->ereignisseAbholen();
    for (const Spiel::Ereignis& ereignis : ereignisse) {
        switch (ereignis.art) {
        case Art::LevelGestartet:
            baueSpielfeld();
            m_ton.spielen(Klang::Start);
            break;
        case Art::PunktGefressen:
            m_punkte->feldGeaendert(ereignis.feld);
            m_ton.spielen(Klang::Punkt);
            break;
        case Art::GeisterpunktGefressen:
            m_punkte->feldGeaendert(ereignis.feld);
            m_ton.spielen(Klang::Geisterpunkt);
            break;
        case Art::GeistGefressen:
            zeigePunkte(ereignis.feld, ereignis.punkte);
            m_ton.spielen(Klang::Geist);
            break;
        case Art::FruchtGefressen:
            zeigePunkte(ereignis.feld, ereignis.punkte);
            m_ton.spielen(Klang::Frucht);
            break;
        case Art::ExtraLeben:
            m_ton.spielen(Klang::ExtraLeben);
            break;
        case Art::PacmanGestorben:
            m_ton.spielen(Klang::Tod);
            break;
        case Art::LevelGeschafft:
            m_ton.spielen(Klang::LevelGeschafft);
            break;
        case Art::GameOver:
            zeigeGameOver();
            return;
        }
    }
    if (!ereignisse.isEmpty())
        m_anzeige->update();
}

void Game::zeigePunkte(QPoint feld, int punkte)
{
    const QPointF ort = m_brett->mapToScene(feld);
    auto* text = neuerText(QString::number(punkte), 26, QColor(90, 240, 240), ort.x(), ort.y() - 20);
    text->setZValue(5);
    m_punktetexte.append({ text, 0.9 });
}

void Game::aktualisiereMeldung()
{
    QString text;
    if (m_pausiert)
        text = QStringLiteral("Pause");
    else if (m_spiel->phase() == Spiel::Phase::Bereit)
        text = QStringLiteral("Bereit!");
    else if (m_spiel->phase() == Spiel::Phase::LevelGeschafft)
        text = QStringLiteral("Level geschafft!");

    if (text == m_meldung->text())
        return;
    m_meldung->setText(text);
    m_meldung->setPos(brettBereich.center() - m_meldung->boundingRect().center());
}

void Game::wechslePause()
{
    if (m_bildschirm != Bildschirm::Spiel)
        return;
    m_pausiert = !m_pausiert;
    m_pauseButton->setzeText(m_pausiert ? QStringLiteral("Weiter") : QStringLiteral("Pause"));
    aktualisiereMeldung();
    if (m_pausiert) {
        m_takt.stop();
    } else {
        m_uhr.restart();
        m_takt.start();
    }
}

// --- Eingaben ---

void Game::keyPressEvent(QKeyEvent* event)
{
    const int taste = event->key();
    const bool bestaetigen = taste == Qt::Key_Return || taste == Qt::Key_Enter;

    if (taste == Qt::Key_F11) {
        setWindowState(windowState() ^ Qt::WindowFullScreen);
        return;
    }

    if (m_nameText) {
        if (bestaetigen) {
            speichereNamen();
        } else if (taste == Qt::Key_Backspace) {
            m_name.chop(1);
            aktualisiereNamen();
        } else if (!event->text().isEmpty() && event->text().front().isPrint()) {
            m_name = (m_name + event->text()).left(Highscore::maxNamenslaenge);
            aktualisiereNamen();
        }
        return;
    }

    if (taste == Qt::Key_M && !event->isAutoRepeat()) {
        wechsleTon();
        return;
    }

    const Richtung richtung = richtungFuer(taste);
    if (m_bildschirm == Bildschirm::Spiel) {
        const bool pause = taste == Qt::Key_P || taste == Qt::Key_Escape || taste == Qt::Key_Space;
        if (richtung != Richtung::Keine && !m_pausiert)
            m_spiel->lenken(richtung);
        else if ((pause || (bestaetigen && m_pausiert)) && !event->isAutoRepeat())
            wechslePause();
        return;
    }

    if (bestaetigen || taste == Qt::Key_Space) {
        if (!event->isAutoRepeat())
            emit m_buttons[m_auswahl]->clicked();
    } else if (taste == Qt::Key_Escape) {
        if (m_bildschirm != Bildschirm::Menue)
            zeigeMenue();
    } else if (richtung == Richtung::Hoch || richtung == Richtung::Links) {
        waehleButton(m_auswahl - 1);
    } else if (richtung == Richtung::Runter || richtung == Richtung::Rechts) {
        waehleButton(m_auswahl + 1);
    }
}

void Game::mousePressEvent(QMouseEvent* event)
{
    m_wischStart = event->position().toPoint();
    QGraphicsView::mousePressEvent(event);
}

void Game::mouseMoveEvent(QMouseEvent* event)
{
    // Wischen mit Finger oder Maus, für Geräte ohne Tastatur
    if (m_bildschirm == Bildschirm::Spiel && !m_pausiert && (event->buttons() & Qt::LeftButton)) {
        const QPoint weg = event->position().toPoint() - m_wischStart;
        if (weg.manhattanLength() >= wischWeite) {
            if (qAbs(weg.x()) > qAbs(weg.y()))
                m_spiel->lenken(weg.x() > 0 ? Richtung::Rechts : Richtung::Links);
            else
                m_spiel->lenken(weg.y() > 0 ? Richtung::Runter : Richtung::Hoch);
            m_wischStart = event->position().toPoint();
        }
    }
    QGraphicsView::mouseMoveEvent(event);
}

void Game::resizeEvent(QResizeEvent* event)
{
    QGraphicsView::resizeEvent(event);
    fitInView(fenster, Qt::KeepAspectRatio);
}

void Game::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::ActivationChange && !isActiveWindow() && !m_pausiert)
        wechslePause();
    QGraphicsView::changeEvent(event);
}
