#include "Highscore.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <utility>

Highscore::Highscore(QString datei)
    : m_datei(std::move(datei))
{
    laden();
}

QString Highscore::standardDatei()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/Highscore.txt");
}

bool Highscore::istPlatziert(int punkte) const
{
    return punkte > 0 && (m_eintraege.size() < maxEintraege || punkte > m_eintraege.last().punkte);
}

int Highscore::eintragen(const QString& name, int punkte)
{
    const int platz = einfuegen(name, punkte);
    if (!speichern())
        qWarning() << "Highscore konnte nicht gespeichert werden:" << m_datei;
    return platz;
}

int Highscore::einfuegen(const QString& name, int punkte)
{
    // Bei gleicher Punktzahl bleibt der ältere Eintrag vorne
    const auto stelle = std::find_if(m_eintraege.cbegin(), m_eintraege.cend(),
                                     [punkte](const Eintrag& e) { return e.punkte < punkte; });
    const int platz = int(stelle - m_eintraege.cbegin());
    m_eintraege.insert(platz, { punkte, name.simplified().left(maxNamenslaenge) });
    if (m_eintraege.size() > maxEintraege)
        m_eintraege.removeLast();
    return platz;
}

void Highscore::laden()
{
    QFile datei(m_datei);
    if (!datei.open(QIODevice::ReadOnly | QIODevice::Text))
        return;     // beim ersten Start gibt es noch keine

    const QStringList zeilen = QString::fromUtf8(datei.readAll()).split(u'\n', Qt::SkipEmptyParts);
    for (const QString& zeile : zeilen) {
        bool ok = false;
        const int punkte = zeile.section(u' ', 0, 0).toInt(&ok);
        if (ok && istPlatziert(punkte))
            einfuegen(zeile.section(u' ', 1), punkte);
    }
}

bool Highscore::speichern() const
{
    QDir().mkpath(QFileInfo(m_datei).absolutePath());
    QSaveFile datei(m_datei);
    if (!datei.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    for (const Eintrag& eintrag : m_eintraege)
        datei.write(QStringLiteral("%1 %2\n").arg(eintrag.punkte).arg(eintrag.name).toUtf8());
    return datei.commit();
}
