#include "Spielfeld.h"

#include <QFile>
#include <QStringList>

std::optional<Spielfeld> Spielfeld::ausDatei(const QString& pfad, QString* fehler)
{
    QFile datei(pfad);
    if (!datei.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (fehler)
            *fehler = QStringLiteral("%1: %2").arg(pfad, datei.errorString());
        return std::nullopt;
    }

    auto spielfeld = ausText(QString::fromUtf8(datei.readAll()), fehler);
    if (!spielfeld && fehler)
        *fehler = QStringLiteral("%1: %2").arg(pfad, *fehler);
    return spielfeld;
}

std::optional<Spielfeld> Spielfeld::ausText(const QString& text, QString* fehler)
{
    const auto abbruch = [fehler](const QString& grund) {
        if (fehler)
            *fehler = grund;
        return std::nullopt;
    };

    Spielfeld s;
    const QStringList zeilen = text.split(u'\n', Qt::SkipEmptyParts);
    for (const QString& zeile : zeilen) {
        if (zeile.trimmed().isEmpty())
            continue;

        const QStringList werte = zeile.split(u',');
        if (s.m_hoehe == 0)
            s.m_breite = int(werte.size());
        if (werte.size() != s.m_breite)
            return abbruch(QStringLiteral("Zeile %1 hat %2 statt %3 Felder").arg(s.m_hoehe + 1).arg(werte.size()).arg(s.m_breite));

        for (int x = 0; x < s.m_breite; ++x) {
            bool ok = false;
            const int wert = werte[x].trimmed().toInt(&ok);
            if (!ok || wert < int(Feld::GehwegMitPunkt) || wert > int(Feld::GeisterStart))
                return abbruch(QStringLiteral("Unbekannter Wert \"%1\" in Zeile %2").arg(werte[x].trimmed()).arg(s.m_hoehe + 1));

            const QPoint p(x, s.m_hoehe);
            Feld feld = Feld(wert);
            switch (feld) {
            case Feld::GehwegMitPunkt:
            case Feld::GehwegMitGeisterpunkt:
                ++s.m_punkteUebrig;
                break;
            case Feld::GehwegMitFrucht:
                s.m_fruchtFeld = p;
                break;
            case Feld::PacmanStart:
                if (s.m_pacmanStart != QPoint(-1, -1))
                    return abbruch(QStringLiteral("Mehr als ein Startfeld für Pacman"));
                s.m_pacmanStart = p;
                feld = Feld::GehwegOhnePunkt;
                break;
            case Feld::GeisterStart:
                s.m_geisterStarts.append(p);
                feld = Feld::GehwegOhnePunkt;
                break;
            case Feld::GehwegOhnePunkt:
            case Feld::Wand:
            case Feld::Teleporter:
                break;
            }
            s.m_felder.append(feld);
        }
        ++s.m_hoehe;
    }

    const QString problem = s.pruefen();
    if (!problem.isEmpty())
        return abbruch(problem);
    return s;
}

QString Spielfeld::pruefen() const
{
    if (m_felder.isEmpty())
        return QStringLiteral("Das Spielfeld ist leer");
    if (m_pacmanStart == QPoint(-1, -1))
        return QStringLiteral("Das Startfeld für Pacman fehlt");
    if (m_geisterStarts.isEmpty())
        return QStringLiteral("Das Startfeld für Geister fehlt");
    if (m_punkteUebrig == 0)
        return QStringLiteral("Es gibt keine Punkte zum Fressen");

    const QList<int> entfernung = entfernungenZu(m_pacmanStart);
    for (int y = 0; y < m_hoehe; ++y) {
        for (int x = 0; x < m_breite; ++x) {
            const QPoint p(x, y);
            if (istWand(p))
                continue;
            const QString ort = QStringLiteral("Zeile %1, Spalte %2").arg(y + 1).arg(x + 1);
            if (entfernung[index(p)] < 0)
                return QStringLiteral("Feld nicht erreichbar: %1").arg(ort);

            const bool amRand = x == 0 || y == 0 || x == m_breite - 1 || y == m_hoehe - 1;
            if (amRand != (feld(p) == Feld::Teleporter))
                return QStringLiteral("Am Rand sind nur Wände und Teleporter erlaubt, Teleporter nur am Rand: %1").arg(ort);
        }
    }
    return {};
}

bool Spielfeld::enthaelt(QPoint p) const
{
    return p.x() >= 0 && p.y() >= 0 && p.x() < m_breite && p.y() < m_hoehe;
}

Spielfeld::Feld Spielfeld::feld(QPoint p) const
{
    return enthaelt(p) ? m_felder[index(p)] : Feld::Wand;
}

bool Spielfeld::istWand(QPoint p) const
{
    return feld(p) == Feld::Wand;
}

std::optional<QPoint> Spielfeld::nachbar(QPoint p, Richtung richtung) const
{
    if (richtung == Richtung::Keine)
        return std::nullopt;

    QPoint ziel = p + vektor(richtung);
    if (!enthaelt(ziel) && feld(p) == Feld::Teleporter)
        ziel = QPoint((ziel.x() + m_breite) % m_breite, (ziel.y() + m_hoehe) % m_hoehe);
    if (istWand(ziel))
        return std::nullopt;
    return ziel;
}

Spielfeld::Feld Spielfeld::essen(QPoint p)
{
    const Feld inhalt = feld(p);
    if (inhalt == Feld::GehwegMitPunkt || inhalt == Feld::GehwegMitGeisterpunkt) {
        m_felder[index(p)] = Feld::GehwegOhnePunkt;
        --m_punkteUebrig;
    }
    return inhalt;
}

QList<int> Spielfeld::entfernungenZu(QPoint ziel) const
{
    QList<int> entfernung(m_felder.size(), -1);
    QList<QPoint> offen { ziel };
    entfernung[index(ziel)] = 0;

    for (qsizetype i = 0; i < offen.size(); ++i) {
        const QPoint p = offen[i];
        for (Richtung richtung : alleRichtungen) {
            const auto weiter = nachbar(p, richtung);
            if (weiter && entfernung[index(*weiter)] < 0) {
                entfernung[index(*weiter)] = entfernung[index(p)] + 1;
                offen.append(*weiter);
            }
        }
    }
    return entfernung;
}
