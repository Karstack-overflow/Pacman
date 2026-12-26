#include "Game.h"

#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QScreen>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Pacman"));

    // Alle Level der Reihe nach, bis es keine weitere Datei gibt
    QList<Spielfeld> level;
    for (int nummer = 1;; ++nummer) {
        const QString pfad = QStringLiteral(":/level/Level%1.txt").arg(nummer);
        if (!QFile::exists(pfad))
            break;
        QString fehler;
        const auto spielfeld = Spielfeld::ausDatei(pfad, &fehler);
        if (!spielfeld) {
            QMessageBox::critical(nullptr, QStringLiteral("Pacman"), fehler);
            return 1;
        }
        level.append(*spielfeld);
    }

    Game game(level, Highscore(Highscore::standardDatei()));
    const QSize platz = QApplication::primaryScreen()->availableSize() * 0.9;
    game.resize(QSize(1200, 850).scaled(platz, Qt::KeepAspectRatio).boundedTo(QSize(1200, 850)));
    game.show();
    return QApplication::exec();
}
