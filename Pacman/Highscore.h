#pragma once

#include <QList>
#include <QString>

// Die zehn besten Ergebnisse, gespeichert als Textdatei mit einer Zeile "Punkte Name" pro Eintrag
class Highscore {
public:
    struct Eintrag {
        int punkte;
        QString name;
    };
    static constexpr int maxEintraege = 10;
    static constexpr int maxNamenslaenge = 12;

    explicit Highscore(QString datei);
    static QString standardDatei();

    const QList<Eintrag>& eintraege() const { return m_eintraege; }
    int bester() const { return m_eintraege.isEmpty() ? 0 : m_eintraege.first().punkte; }
    bool istPlatziert(int punkte) const;

    // Liefert den erreichten Platz (0 = erster) und speichert die Liste
    int eintragen(const QString& name, int punkte);

private:
    int einfuegen(const QString& name, int punkte);
    void laden();
    bool speichern() const;

    QString m_datei;
    QList<Eintrag> m_eintraege;
};
