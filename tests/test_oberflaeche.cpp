#include "Button.h"
#include "Game.h"
#include "Spiel.h"

#include <QDir>
#include <QTemporaryDir>
#include <QTest>

// Bedient das echte Fenster mit Tastatur und Maus. Ist PACMAN_BILDER gesetzt, landen dort Bildschirmfotos.
class TestOberflaeche : public QObject {
    Q_OBJECT

private:
    QTemporaryDir m_ordner;
    std::unique_ptr<Game> m_game;

    void foto(const QString& name)
    {
        const QString ziel = qEnvironmentVariable("PACMAN_BILDER");
        if (!ziel.isEmpty())
            QVERIFY(m_game->grab().save(QDir(ziel).filePath(name + ".png")));
    }

    Button* button(int nummer)
    {
        QList<Button*> buttons;
        for (QGraphicsItem* item : m_game->scene()->items(Qt::AscendingOrder))
            if (auto* b = dynamic_cast<Button*>(item))
                buttons.append(b);
        return buttons.value(nummer);
    }

    void klicke(int nummer)
    {
        const QPoint ort = m_game->mapFromScene(button(nummer)->sceneBoundingRect().center());
        QTest::mouseClick(m_game->viewport(), Qt::LeftButton, {}, ort);
        QCoreApplication::processEvents();
    }

private slots:
    void init()
    {
        QList<Spielfeld> level;
        for (int i = 1; i <= 3; ++i)
            level.append(*Spielfeld::ausDatei(QStringLiteral(":/level/Level%1.txt").arg(i)));
        m_game = std::make_unique<Game>(level, Highscore(m_ordner.filePath("Highscore.txt")));
        m_game->resize(1200, 850);
        m_game->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_game.get()));
    }

    void cleanup() { m_game.reset(); }

    void menueMitMausUndTastatur()
    {
        foto("1-menue");
        klicke(1);                                      // Highscore
        QCOMPARE(m_game->scene()->items().size() > 0, true);
        QVERIFY(!m_game->spiel());
        QTest::keyClick(m_game.get(), Qt::Key_Escape);  // zurück ins Menü
        QTest::keyClick(m_game.get(), Qt::Key_Return);  // Spielen
        QTRY_VERIFY(m_game->spiel());
        QTest::qWait(50);
        klicke(2);                                      // Menü aus dem Spiel heraus
        QTRY_VERIFY(!m_game->spiel());
        klicke(0);                                      // Spielen
        QTRY_VERIFY(m_game->spiel());
    }

    void steuernUndPause()
    {
        QTest::keyClick(m_game.get(), Qt::Key_Return);
        QTRY_VERIFY(m_game->spiel());
        foto("2-bereit");
        QTRY_COMPARE_WITH_TIMEOUT(m_game->spiel()->phase(), Spiel::Phase::Laeuft, 5000);
        QTRY_VERIFY(m_game->spiel()->score() > 0);
        QTest::keyClick(m_game.get(), Qt::Key_Right);
        QTRY_COMPARE(m_game->spiel()->pacman().richtung(), Richtung::Rechts);
        QTest::qWait(600);
        foto("3-spiel");

        QTest::keyClick(m_game.get(), Qt::Key_P);
        QVERIFY(m_game->istPausiert());
        const QPointF ort = m_game->spiel()->pacman().position();
        QTest::qWait(200);
        QCOMPARE(m_game->spiel()->pacman().position(), ort);
        QTest::keyClick(m_game.get(), Qt::Key_P);
        QVERIFY(!m_game->istPausiert());

        // Wischen nach links
        const QPoint mitte = m_game->viewport()->rect().center();
        QTest::mousePress(m_game->viewport(), Qt::LeftButton, {}, mitte);
        QMouseEvent wisch(QEvent::MouseMove, mitte - QPoint(60, 5), m_game->mapToGlobal(mitte - QPoint(60, 5)),
                          Qt::NoButton, Qt::LeftButton, {});
        QCoreApplication::sendEvent(m_game->viewport(), &wisch);
        QTest::mouseRelease(m_game->viewport(), Qt::LeftButton, {}, mitte - QPoint(60, 5));
        QCOMPARE(m_game->spiel()->pacman().richtung(), Richtung::Links);
    }

    void gameOverUndHighscore()
    {
        QTest::keyClick(m_game.get(), Qt::Key_Return);
        QTRY_VERIFY(m_game->spiel());
        // Ohne Eingaben ist nach kurzer Zeit Schluss
        QTRY_VERIFY_WITH_TIMEOUT(!m_game->spiel(), 90000);
        QTest::keyClicks(m_game.get(), "Testp");
        QTest::keyClick(m_game.get(), Qt::Key_Backspace);
        foto("4-gameover");
        QTest::keyClick(m_game.get(), Qt::Key_Return);
        foto("5-highscore");

        const Highscore gespeichert(m_ordner.filePath("Highscore.txt"));
        QCOMPARE(gespeichert.eintraege().size(), 1);
        QCOMPARE(gespeichert.eintraege().first().name, "Test");
        QVERIFY(gespeichert.bester() > 0);
    }
};

QTEST_MAIN(TestOberflaeche)
#include "test_oberflaeche.moc"
