#include "Highscore.h"
#include "Spiel.h"

#include <QSet>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <cmath>

using Art = Spiel::Ereignis::Art;
using Feld = Spielfeld::Feld;
using Phase = Spiel::Phase;

static Spielfeld karte(const char* text)
{
    QString fehler;
    const auto spielfeld = Spielfeld::ausText(QString::fromUtf8(text), &fehler);
    if (!spielfeld)
        qFatal("%s", qPrintable(fehler));
    return *spielfeld;
}

static bool hat(const QList<Spiel::Ereignis>& ereignisse, Art art)
{
    return std::any_of(ereignisse.cbegin(), ereignisse.cend(), [art](const auto& e) { return e.art == art; });
}

// Läuft bis zum gesuchten Ereignis und liefert, ob es eingetreten ist
static bool laufeBis(Spiel& spiel, Art art, double sekunden)
{
    for (double t = 0; t < sekunden; t += 0.01) {
        spiel.aktualisieren(0.01);
        if (hat(spiel.ereignisseAbholen(), art))
            return true;
    }
    return false;
}

// Läuft zum nächsten Punkt, hält dabei Abstand zu gefährlichen Geistern und flieht sonst
static Richtung botRichtung(const Spiel& spiel)
{
    const Spielfeld& s = spiel.spielfeld();
    QList<int> gefahr(s.breite() * s.hoehe(), 1000);
    for (const Geist& geist : spiel.geister()) {
        if (geist.zustand() == Geist::Zustand::Aengstlich || geist.zustand() == Geist::Zustand::Gefressen)
            continue;
        const QList<int> abstand = s.entfernungenZu(geist.feld());
        for (qsizetype i = 0; i < gefahr.size(); ++i)
            gefahr[i] = std::min(gefahr[i], abstand[i]);
    }

    const QPoint start = spiel.pacman().feld();
    QList<Richtung> erste(gefahr.size(), Richtung::Keine);
    QList<int> schritte(gefahr.size(), -1);
    QList<QPoint> offen { start };
    schritte[s.index(start)] = 0;
    for (qsizetype i = 0; i < offen.size(); ++i) {
        const QPoint p = offen[i];
        const bool lohnt = s.feld(p) == Feld::GehwegMitPunkt || s.feld(p) == Feld::GehwegMitGeisterpunkt
            || (s.feld(p) == Feld::GehwegMitFrucht && spiel.fruchtSichtbar());
        if (lohnt && p != start)
            return erste[s.index(p)];
        for (Richtung richtung : alleRichtungen) {
            const auto weiter = s.nachbar(p, richtung);
            if (!weiter || schritte[s.index(*weiter)] >= 0)
                continue;
            const int n = schritte[s.index(p)] + 1;
            if (gefahr[s.index(*weiter)] <= n + 1)
                continue;
            schritte[s.index(*weiter)] = n;
            erste[s.index(*weiter)] = p == start ? richtung : erste[s.index(p)];
            offen.append(*weiter);
        }
    }

    Richtung beste = Richtung::Keine;
    int groessterAbstand = -1;
    for (Richtung richtung : alleRichtungen) {
        const auto weiter = s.nachbar(start, richtung);
        if (weiter && gefahr[s.index(*weiter)] > groessterAbstand) {
            groessterAbstand = gefahr[s.index(*weiter)];
            beste = richtung;
        }
    }
    return beste;
}

// Pacman läuft links in den Gang, der Geist sitzt hinter einer langen Strecke
static const char* const ruhigeKarte = "5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5\n"
                                       "5,1,1,1,7,2,2,2,2,2,2,2,2,2,8,5\n"
                                       "5,2,5,5,5,5,5,5,5,5,5,5,5,5,2,5\n"
                                       "5,2,2,2,2,2,2,2,2,2,2,2,2,2,2,5\n"
                                       "5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5\n";

class TestRegeln : public QObject {
    Q_OBJECT

private slots:
    void mitgelieferteLevelSindGueltig_data()
    {
        QTest::addColumn<QString>("pfad");
        for (int i = 1; i <= 3; ++i)
            QTest::addRow("Level %d", i) << QStringLiteral(":/level/Level%1.txt").arg(i);
    }

    void mitgelieferteLevelSindGueltig()
    {
        QFETCH(QString, pfad);
        QString fehler;
        const auto s = Spielfeld::ausDatei(pfad, &fehler);
        QVERIFY2(s, qPrintable(fehler));
        QCOMPARE(s->geisterStarts().size(), 4);
        QVERIFY(s->fruchtFeld());

        // Keine Sackgassen: jedes Feld hat mindestens zwei Ausgänge
        for (int y = 0; y < s->hoehe(); ++y) {
            for (int x = 0; x < s->breite(); ++x) {
                if (s->istWand({ x, y }))
                    continue;
                int ausgaenge = 0;
                for (Richtung richtung : alleRichtungen)
                    ausgaenge += s->nachbar({ x, y }, richtung).has_value();
                QVERIFY2(ausgaenge >= 2, qPrintable(QStringLiteral("Sackgasse bei %1,%2").arg(x).arg(y)));
            }
        }
    }

    void fehlerhafteKartenWerdenAbgelehnt_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("leer") << "";
        QTest::newRow("Zeilen ungleich lang") << "5,5,5\n5,5\n";
        QTest::newRow("unbekannter Wert") << "5,5,5\n5,9,5\n5,5,5\n";
        QTest::newRow("kein Pacman") << "5,5,5,5\n5,1,8,5\n5,5,5,5\n";
        QTest::newRow("zwei Pacmans") << "5,5,5,5,5,5\n5,7,7,1,8,5\n5,5,5,5,5,5\n";
        QTest::newRow("kein Geist") << "5,5,5,5\n5,1,7,5\n5,5,5,5\n";
        QTest::newRow("keine Punkte") << "5,5,5,5\n5,7,8,5\n5,5,5,5\n";
        QTest::newRow("Punkt nicht erreichbar") << "5,5,5,5,5,5\n5,7,8,5,1,5\n5,5,5,5,5,5\n";
        QTest::newRow("Loch im Rand") << "5,5,5,5\n1,7,8,5\n5,5,5,5\n";
        QTest::newRow("Teleporter innen") << "5,5,5,5,5\n5,7,6,8,5\n5,1,1,1,5\n5,5,5,5,5\n";
    }

    void fehlerhafteKartenWerdenAbgelehnt()
    {
        QFETCH(QString, text);
        QString fehler;
        QVERIFY(!Spielfeld::ausText(text, &fehler));
        QVERIFY(!fehler.isEmpty());
    }

    void teleporterFuehrtAufDieAndereSeite()
    {
        const Spielfeld s = karte("5,5,5,5,5\n6,7,1,8,6\n5,5,5,5,5\n");
        QCOMPARE(s.nachbar({ 0, 1 }, Richtung::Links), QPoint(4, 1));
        QCOMPARE(s.nachbar({ 4, 1 }, Richtung::Rechts), QPoint(0, 1));
        QVERIFY(!s.nachbar({ 0, 1 }, Richtung::Hoch));
    }

    void pacmanFrisstPunkteUndSchafftDasLevel()
    {
        Spiel spiel({ karte(ruhigeKarte) }, 1);
        QVERIFY(laufeBis(spiel, Art::PunktGefressen, 3));
        QCOMPARE(spiel.score(), 10);
        QVERIFY(laufeBis(spiel, Art::LevelGeschafft, 2));
        QCOMPARE(spiel.score(), 30);
        QVERIFY(laufeBis(spiel, Art::LevelGestartet, 3));
        QCOMPARE(spiel.level(), 2);
        QCOMPARE(spiel.spielfeld().punkteUebrig(), 3);
        QCOMPARE(spiel.leben(), 3);
    }

    void pacmanBiegtErstAbWennEsGeht()
    {
        // Der Wunsch "runter" wird unterwegs gemerkt und am ersten Abzweig ausgeführt
        Spiel spiel({ karte("5,5,5,5,5,5,5,5\n5,2,2,2,7,2,8,5\n5,2,5,5,5,5,2,5\n5,2,2,2,2,2,1,5\n5,5,5,5,5,5,5,5\n") }, 1);
        spiel.aktualisieren(2.05);
        spiel.lenken(Richtung::Runter);
        QCOMPARE(spiel.pacman().richtung(), Richtung::Links);
        spiel.aktualisieren(0.65);
        QCOMPARE(spiel.pacman().richtung(), Richtung::Runter);
        QCOMPARE(spiel.pacman().position().x(), 1.0);
    }

    void pacmanStehtVorDerWand()
    {
        Spiel spiel({ karte("5,5,5,5,5,5\n5,2,7,5,1,5\n5,2,5,5,2,5\n5,2,2,2,8,5\n5,5,5,5,5,5\n") }, 1);
        spiel.aktualisieren(2.3);
        QCOMPARE(spiel.pacman().position(), QPointF(1, 1));
        QVERIFY(!spiel.pacman().laeuft());
    }

    void beruehrungKostetLebenBisGameOver()
    {
        Spiel spiel({ karte("5,5,5,5,5,5\n5,2,7,2,8,5\n5,2,5,5,2,5\n5,2,2,1,2,5\n5,5,5,5,5,5\n") }, 1);
        spiel.lenken(Richtung::Rechts);
        for (int uebrig = 2; uebrig >= 0; --uebrig) {
            QVERIFY(laufeBis(spiel, Art::PacmanGestorben, 5));
            QCOMPARE(spiel.leben(), uebrig);
            spiel.aktualisieren(1.6);
            spiel.lenken(Richtung::Rechts);
        }
        QCOMPARE(spiel.phase(), Phase::GameOver);
        QVERIFY(hat(spiel.ereignisseAbholen(), Art::GameOver));
    }

    void geisterpunktMachtGeisterFressbar()
    {
        Spiel spiel({ karte("5,5,5,5,5,5,5\n5,2,7,4,2,8,5\n5,2,5,5,5,2,5\n5,2,2,1,2,2,5\n5,5,5,5,5,5,5\n") }, 1);
        spiel.lenken(Richtung::Rechts);
        QVERIFY(laufeBis(spiel, Art::GeisterpunktGefressen, 3));
        QVERIFY(spiel.angstRest() > 6);
        QCOMPARE(spiel.geister().first().zustand(), Geist::Zustand::Aengstlich);

        // Hinterherlaufen, bis der langsamere Geist erwischt ist
        bool gefressen = false;
        for (int i = 0; i < 600 && !gefressen; ++i) {
            const QList<int> weg = spiel.spielfeld().entfernungenZu(spiel.geister().first().feld());
            for (Richtung richtung : alleRichtungen) {
                const auto ziel = spiel.spielfeld().nachbar(spiel.pacman().feld(), richtung);
                if (ziel && weg[spiel.spielfeld().index(*ziel)] < weg[spiel.spielfeld().index(spiel.pacman().feld())])
                    spiel.lenken(richtung);
            }
            spiel.aktualisieren(0.01);
            gefressen = hat(spiel.ereignisseAbholen(), Art::GeistGefressen);
        }
        QVERIFY(gefressen);
        QCOMPARE(spiel.geister().first().zustand(), Geist::Zustand::Gefressen);
        QVERIFY(spiel.score() >= 250);
        QCOMPARE(spiel.leben(), 3);

        spiel.aktualisieren(1.5);
        QCOMPARE(spiel.geister().first().zustand(), Geist::Zustand::Unterwegs);
    }

    // Ein Bot spielt lange auf allen Karten. Jede muss schaffbar sein, und nie darf etwas Unmögliches passieren.
    void dauerlauf_data()
    {
        QTest::addColumn<int>("nummer");
        for (int i = 1; i <= 3; ++i)
            QTest::addRow("Level %d", i) << i;
    }

    void dauerlauf()
    {
        QFETCH(int, nummer);
        const QList<Spielfeld> level { *Spielfeld::ausDatei(QStringLiteral(":/level/Level%1.txt").arg(nummer)) };

        int geistGefressen = 0;
        int fruechte = 0;
        int geschafft = 0;
        int hoechstesLevel = 0;
        QSet<Richtung> geisterRichtungen;

        for (unsigned runde = 0; runde < 20; ++runde) {
            Spiel spiel(level, runde);
            for (int i = 0; i < 60 * 240 && spiel.phase() != Phase::GameOver; ++i) {
                if (i % 6 == 0)
                    spiel.lenken(botRichtung(spiel));
                spiel.aktualisieren(1.0 / 60);
                for (const auto& e : spiel.ereignisseAbholen()) {
                    geistGefressen += e.art == Art::GeistGefressen;
                    fruechte += e.art == Art::FruchtGefressen;
                    geschafft += e.art == Art::LevelGeschafft;
                }

                const Spielfeld& s = spiel.spielfeld();
                const auto gueltig = [&s](const Figur& figur) {
                    const QPointF p = figur.position();
                    const bool aufGitter = p.x() == std::round(p.x()) || p.y() == std::round(p.y());
                    return !s.istWand(figur.feld()) && aufGitter;
                };
                QVERIFY(gueltig(spiel.pacman()));
                for (const Geist& geist : spiel.geister()) {
                    QVERIFY(gueltig(geist));
                    geisterRichtungen.insert(geist.richtung());
                }
            }
            hoechstesLevel = std::max(hoechstesLevel, spiel.level());
        }
        qInfo("Level geschafft: %d (höchstes: %d), Geister gefressen: %d, Früchte: %d",
              geschafft, hoechstesLevel, geistGefressen, fruechte);
        QVERIFY(geschafft > 0);
        QVERIFY(geistGefressen > 0);
        QVERIFY(fruechte > 0);
        for (Richtung richtung : alleRichtungen)
            QVERIFY(geisterRichtungen.contains(richtung));
    }

    void highscoreWirdSortiertUndGespeichert()
    {
        QTemporaryDir ordner;
        const QString datei = ordner.filePath("unterordner/Highscore.txt");
        {
            Highscore h(datei);
            QVERIFY(h.eintraege().isEmpty());
            QVERIFY(!h.istPlatziert(0));
            QCOMPARE(h.eintragen("Jörg", 500), 0);
            QCOMPARE(h.eintragen("Anna Lena", 900), 0);
            QCOMPARE(h.eintragen("Kim", 500), 2);
            for (int i = 0; i < 7; ++i)
                h.eintragen("x", 1000 + i);
            QCOMPARE(h.eintraege().size(), 10);
            QVERIFY(!h.istPlatziert(500));
            QCOMPARE(h.eintragen("Neu", 600), 8);
            QCOMPARE(h.eintraege().size(), 10);
        }
        const Highscore h(datei);
        QCOMPARE(h.eintraege().size(), 10);
        QCOMPARE(h.bester(), 1006);
        QCOMPARE(h.eintraege()[7].name, "Anna Lena");
        QCOMPARE(h.eintraege()[9].name, "Jörg");
    }
};

QTEST_GUILESS_MAIN(TestRegeln)
#include "test_regeln.moc"
