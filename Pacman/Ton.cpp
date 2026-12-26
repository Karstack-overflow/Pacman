#include "Ton.h"

#include <QDataStream>
#include <QIODevice>

#include <algorithm>
#include <cmath>
#include <initializer_list>

#ifdef Q_OS_WIN
#include <windows.h>

#include <mmsystem.h>
#endif

namespace {

struct Note {
    double von;         // Hz
    double bis;         // Hz, gleitet von "von" nach "bis"
    int millisekunden;
};

QByteArray wav(std::initializer_list<Note> noten)
{
    constexpr int rate = 22050;
    constexpr double lautstaerke = 28;      // von 127

    QByteArray daten;
    for (const Note& note : noten) {
        const int anzahl = rate * note.millisekunden / 1000;
        double phase = 0;
        for (int i = 0; i < anzahl; ++i) {
            const double anteil = double(i) / anzahl;
            phase += (note.von + (note.bis - note.von) * anteil) / rate;
            const double rechteck = std::fmod(phase, 1.0) < 0.5 ? 1 : -1;
            // Weich ein- und ausblenden, sonst knackt es
            const double huelle = std::min({ 1.0, i / 60.0, (anzahl - i) / 200.0 });
            daten.append(char(128 + rechteck * huelle * lautstaerke));
        }
    }
    if (daten.size() % 2)
        daten.append(char(128));

    QByteArray datei;
    QDataStream s(&datei, QIODevice::WriteOnly);
    s.setByteOrder(QDataStream::LittleEndian);
    s.writeRawData("RIFF", 4);
    s << quint32(36 + daten.size());
    s.writeRawData("WAVEfmt ", 8);
    s << quint32(16) << quint16(1) << quint16(1) << quint32(rate) << quint32(rate) << quint16(1) << quint16(8);
    s.writeRawData("data", 4);
    s << quint32(daten.size());
    s.writeRawData(daten.constData(), int(daten.size()));
    return datei;
}

}

Ton::Ton()
    : m_klaenge {
        wav({ { 392, 392, 130 }, { 523, 523, 130 }, { 659, 659, 130 }, { 523, 523, 130 }, { 784, 784, 300 } }),
        wav({ { 320, 560, 45 } }),
        wav({ { 200, 480, 110 }, { 200, 480, 110 }, { 200, 480, 110 } }),
        wav({ { 300, 1300, 260 } }),
        wav({ { 660, 660, 70 }, { 880, 880, 70 }, { 1100, 1100, 110 } }),
        wav({ { 1047, 1047, 90 }, { 1319, 1319, 90 }, { 1568, 1568, 90 }, { 2093, 2093, 180 } }),
        wav({ { 700, 500, 200 }, { 560, 360, 200 }, { 420, 240, 200 }, { 300, 90, 450 } }),
        wav({ { 523, 523, 110 }, { 659, 659, 110 }, { 784, 784, 110 }, { 1047, 1047, 330 } }),
    }
{
}

Ton::~Ton()
{
    stoppen();      // Windows spielt direkt aus unserem Speicher
}

void Ton::setzeAn(bool an)
{
    m_an = an;
    if (!an)
        stoppen();
}

void Ton::stoppen()
{
#ifdef Q_OS_WIN
    PlaySoundW(nullptr, nullptr, 0);
#endif
}

void Ton::spielen(Klang klang)
{
    if (!m_an)
        return;
#ifdef Q_OS_WIN
    DWORD optionen = SND_MEMORY | SND_ASYNC | SND_NODEFAULT;
    if (klang == Klang::Punkt)
        optionen |= SND_NOSTOP;     // wichtigere Töne nicht abschneiden
    PlaySoundW(reinterpret_cast<LPCWSTR>(m_klaenge[std::size_t(klang)].constData()), nullptr, optionen);
#else
    Q_UNUSED(klang);
#endif
}
